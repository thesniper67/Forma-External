// Forma External - real external overlay for Roblox 0.751.0.7511602.
// Separate process: reads RobloxPlayerBeta.exe memory with the Forma offsets,
// renders an ImGui overlay over the Roblox window, and writes movement values.
#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "mem.hpp"

using json = nlohmann::json;
using namespace ext;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace
{
// ---------------------------------------------------------------------------
// Settings
// ---------------------------------------------------------------------------
struct Settings
{
    // Visuals
    bool esp = true;
    bool espBoxes = true;
    bool espNames = true;
    bool espHealth = true;
    bool espDistance = true;
    bool espTeamColor = true;
    bool espSkeleton = false;
    bool espHeadDot = false;
    bool espOffscreen = false;
    bool espRadar = false;
    bool espTracker = false;
    bool espWaypoints = false;
    bool espFullbright = false;
    bool espNoFog = false;
    bool espFovChanger = false;
    bool espZoomUnlock = false;
    bool espThirdPerson = false;
    bool espFreecam = false;
    bool espXray = false;
    float espMaxDistance = 2000.f;
    float espFovValue = 90.f;
    float espZoomValue = 1000.f;
    float espFreecamSpeed = 60.f;

    // Combat
    bool aimbot = false;
    bool aimbotTeamCheck = true;
    bool aimbotSticky = false;
    float aimbotFov = 150.f;
    float aimbotSmoothing = 5.f;
    int aimbotBone = 0;
    bool triggerbot = false;
    float triggerbotDelay = 60.f;
    bool aimAssist = false;
    bool rapidFire = false;
    float rapidFireDelay = 100.f;
    bool autoReload = false;
    bool autoHeal = false;
    bool instantRespawn = false;

    // Movement
    bool walkspeed = false;
    float walkspeedValue = 16.f;
    bool jumpPower = false;
    float jumpPowerValue = 50.f;
    bool infiniteJump = false;
    bool fly = false;
    float flySpeed = 50.f;
    bool noclip = false;
    bool bhop = false;
    bool antiFling = false;
    bool antiRagdoll = false;
    bool noFallDamage = false;
    bool gravity = false;
    float gravityValue = 196.2f;
    bool slowMotion = false;
    float slowMotionFps = 30.f;

    // Automation
    bool autoClicker = false;
    float autoClickerDelay = 100.f;
    bool antiAfk = false;
    bool autoPressKey = false;
    int autoPressVk = 'E';
    float autoPressDelay = 1000.f;
    bool macroRecording = false;
    bool macroPlaying = false;

    // Utility
    bool showFps = true;
    bool showPing = true;
    bool showInventory = false;
    bool spinbot = false;
    float spinbotSpeed = 10.f;
    bool animationSpeed = false;
    float animationSpeedValue = 1.f;
    bool toolSpam = false;
    bool nameTags = true;

    // Keybinds
    int menuKey = VK_INSERT;
    int unloadKey = VK_END;
    int aimbotKey = VK_XBUTTON2;
    int triggerbotKey = VK_XBUTTON1;
    int flyKey = 'F';
};

Settings g_settings;
std::mutex g_settingsMutex;
std::atomic<bool> g_running{true};
std::atomic<bool> g_menuOpen{false};
std::atomic<bool> g_attached{false};
std::atomic<int> g_frameCount{0};
std::atomic<float> g_fps{0.f};
std::atomic<float> g_ping{0.f};
std::atomic<bool> g_selftest{false};
std::atomic<bool> g_selftestDone{false};
std::string g_status = "Waiting for Roblox...";

struct MacroEvent
{
    bool key = false;
    WORD vk = 0;
    bool down = false;
    int dx = 0, dy = 0;
    uint64_t timeMs = 0;
};
std::vector<MacroEvent> g_macro;
std::mutex g_macroMutex;

// ---------------------------------------------------------------------------
// Game state
// ---------------------------------------------------------------------------
struct Bone
{
    Vec3 a, b;
};

struct PlayerEntity
{
    uintptr_t player = 0;
    uintptr_t character = 0;
    uintptr_t humanoid = 0;
    uintptr_t hrp = 0;
    uintptr_t head = 0;
    std::string name;
    std::string displayName;
    Vec3 pos{};
    Vec3 headPos{};
    float health = 0.f;
    float maxHealth = 100.f;
    bool isLocal = false;
    bool valid = false;
    float teamColor[3]{1.f, 1.f, 1.f};
    bool hasTeamColor = false;
    std::vector<Bone> bones;
};

struct GameState
{
    uintptr_t dataModel = 0;
    uintptr_t workspace = 0;
    uintptr_t camera = 0;
    uintptr_t players = 0;
    uintptr_t localPlayer = 0;
    uintptr_t lighting = 0;
    uintptr_t world = 0;
    uintptr_t taskScheduler = 0;
    uintptr_t visualEngine = 0;
    float viewMatrix[16]{};
    float width = 0.f;
    float height = 0.f;
    float cameraFov = 70.f;
    std::vector<PlayerEntity> entities;
    PlayerEntity local;
    std::vector<std::string> inventory;
    uint64_t placeId = 0;
    uint64_t gameId = 0;
    std::string jobId;
    bool valid = false;

    bool worldToScreen(const Vec3& p, Vec2& out) const
    {
        if (width <= 0.f || height <= 0.f)
            return false;
        const float* m = viewMatrix;
        const float x = m[0] * p.x + m[1] * p.y + m[2] * p.z + m[3];
        const float y = m[4] * p.x + m[5] * p.y + m[6] * p.z + m[7];
        const float w = m[12] * p.x + m[13] * p.y + m[14] * p.z + m[15];
        if (w < 0.1f)
            return false;
        const float ndcX = x / w;
        const float ndcY = y / w;
        out.x = (ndcX * 0.5f + 0.5f) * width;
        out.y = (1.f - (ndcY * 0.5f + 0.5f)) * height;
        return out.x > -width && out.x < width * 2.f && out.y > -height && out.y < height * 2.f;
    }
};

GameState g_game;
std::mutex g_gameMutex;

static bool ReadDisplayName(const Process& proc, uintptr_t player, std::string& out)
{
    if (proc.readSsoString(player + Offsets::Player::DisplayName, out))
        return true;
    uintptr_t ptr = 0;
    if (proc.read(player + Offsets::Player::DisplayName, ptr) && ptr && proc.readSsoString(ptr, out))
        return true;
    return false;
}

static void ReadBones(const Process& proc, uintptr_t character, PlayerEntity& e)
{
    struct PartRef
    {
        const char* names[2];
        Vec3 pos;
        bool found;
    };
    PartRef parts[] = {
        {{"Head", nullptr}, {}, false},
        {{"UpperTorso", "Torso"}, {}, false},
        {{"LowerTorso", nullptr}, {}, false},
        {{"LeftUpperArm", "Left Arm"}, {}, false},
        {{"LeftLowerArm", nullptr}, {}, false},
        {{"LeftHand", nullptr}, {}, false},
        {{"RightUpperArm", "Right Arm"}, {}, false},
        {{"RightLowerArm", nullptr}, {}, false},
        {{"RightHand", nullptr}, {}, false},
        {{"LeftUpperLeg", "Left Leg"}, {}, false},
        {{"LeftLowerLeg", nullptr}, {}, false},
        {{"LeftFoot", nullptr}, {}, false},
        {{"RightUpperLeg", "Right Leg"}, {}, false},
        {{"RightLowerLeg", nullptr}, {}, false},
        {{"RightFoot", nullptr}, {}, false},
    };
    for (auto& part : parts)
    {
        for (const char* name : part.names)
        {
            if (!name)
                continue;
            uintptr_t inst = proc.findChild(character, "BasePart", name);
            if (!inst)
            {
                std::vector<uintptr_t> children;
                if (proc.readChildren(character, children))
                {
                    for (uintptr_t c : children)
                    {
                        std::string n;
                        if (proc.readInstanceName(c, n) && n == name)
                        {
                            inst = c;
                            break;
                        }
                    }
                }
            }
            if (inst && proc.readPrimitivePosition(inst, part.pos))
            {
                part.found = true;
                break;
            }
        }
    }
    auto add = [&](int a, int b)
    {
        if (parts[a].found && parts[b].found)
            e.bones.push_back({parts[a].pos, parts[b].pos});
    };
    add(0, 1); // head - upper torso
    add(1, 2); // upper torso - lower torso
    add(1, 3); add(3, 4); add(4, 5);
    add(1, 6); add(6, 7); add(7, 8);
    add(2, 9); add(9, 10); add(10, 11);
    add(2, 12); add(12, 13); add(13, 14);
}

static void RefreshGame(const Process& proc, GameState& g)
{
    g.valid = false;
    g.entities.clear();
    if (!proc.handle || !proc.base)
        return;

    uintptr_t fake = 0, dm = 0;
    if (!proc.read(proc.base + Offsets::FakeDataModel::Pointer, fake) || !fake)
        return;
    if (!proc.read(fake + Offsets::FakeDataModel::RealDataModel, dm) || !dm)
        return;
    g.dataModel = dm;

    uintptr_t ve = 0;
    if (proc.read(proc.base + Offsets::VisualEngine::Pointer, ve) && ve)
    {
        g.visualEngine = ve;
        proc.read(ve + Offsets::VisualEngine::ViewMatrix, g.viewMatrix, sizeof(g.viewMatrix));
        float dims[2]{};
        if (proc.read(ve + Offsets::VisualEngine::Dimensions, dims, sizeof(dims)))
        {
            g.width = dims[0];
            g.height = dims[1];
        }
    }

    proc.read(dm + Offsets::DataModel::PlaceId, g.placeId);
    proc.read(dm + Offsets::DataModel::GameId, g.gameId);
    proc.read(dm + Offsets::DataModel::Workspace, g.workspace);
    if (!g.workspace)
        g.workspace = proc.findChild(dm, "Workspace");
    if (g.workspace)
    {
        proc.read(g.workspace + Offsets::Workspace::CurrentCamera, g.camera);
        proc.read(g.workspace + Offsets::Workspace::World, g.world);
        if (g.camera)
            proc.read(g.camera + Offsets::Camera::FieldOfView, g.cameraFov);
    }
    g.lighting = proc.findChild(dm, "Lighting");
    uintptr_t ts = 0;
    if (proc.read(proc.base + Offsets::TaskScheduler::Pointer, ts) && ts)
        g.taskScheduler = ts;

    g.players = proc.findChild(dm, "Players");
    if (!g.players)
        return;
    proc.read(g.players + Offsets::Player::LocalPlayer, g.localPlayer);

    std::vector<uintptr_t> playerInstances;
    proc.readChildren(g.players, playerInstances);
    for (uintptr_t p : playerInstances)
    {
        std::string cls;
        if (!proc.readClassName(p, cls) || cls != "Player")
            continue;
        PlayerEntity e;
        e.player = p;
        e.isLocal = (p == g.localPlayer);
        proc.readInstanceName(p, e.name);
        if (!ReadDisplayName(proc, p, e.displayName))
            e.displayName = e.name;
        uintptr_t team = 0;
        if (proc.read(p + Offsets::Player::Team, team) && team)
        {
            float rgb[3]{};
            if (proc.read(team + Offsets::Player::TeamColor, rgb, sizeof(rgb)))
            {
                e.teamColor[0] = rgb[0];
                e.teamColor[1] = rgb[1];
                e.teamColor[2] = rgb[2];
                e.hasTeamColor = true;
            }
        }
        proc.read(p + Offsets::Player::ModelInstance, e.character);
        if (e.character)
        {
            e.humanoid = proc.findChild(e.character, "Humanoid");
            if (e.humanoid)
            {
                proc.read(e.humanoid + Offsets::Humanoid::Health, e.health);
                proc.read(e.humanoid + Offsets::Humanoid::MaxHealth, e.maxHealth);
                proc.read(e.humanoid + Offsets::Humanoid::HumanoidRootPart, e.hrp);
            }
            if (!e.hrp)
                e.hrp = proc.findChild(e.character, "Part", "HumanoidRootPart");
            if (e.hrp)
            {
                if (proc.readPrimitivePosition(e.hrp, e.pos))
                {
                    e.valid = true;
                    e.head = proc.findChild(e.character, "Part", "Head");
                    if (e.head && proc.readPrimitivePosition(e.head, e.headPos))
                    {
                    }
                    else
                    {
                        e.headPos = {e.pos.x, e.pos.y + 1.5f, e.pos.z};
                    }
                    if (g_settings.espSkeleton)
                        ReadBones(proc, e.character, e);
                }
            }
        }
        if (e.isLocal)
            g.local = e;
        g.entities.push_back(std::move(e));
    }

    if (g.localPlayer)
    {
        uintptr_t backpack = proc.findChild(g.localPlayer, "Backpack");
        if (backpack)
        {
            std::vector<uintptr_t> items;
            proc.readChildren(backpack, items);
            for (uintptr_t item : items)
            {
                std::string n;
                if (proc.readInstanceName(item, n) && !n.empty())
                    g.inventory.push_back(n);
            }
        }
    }

    g.valid = true;
}

// ---------------------------------------------------------------------------
// Input helpers
// ---------------------------------------------------------------------------
static void SendKey(WORD vk, bool down)
{
    INPUT in{};
    in.type = INPUT_KEYBOARD;
    in.ki.wVk = vk;
    in.ki.dwFlags = down ? 0 : KEYEVENTF_KEYUP;
    SendInput(1, &in, sizeof(in));
}

static void SendMouseButton(bool down)
{
    INPUT in{};
    in.type = INPUT_MOUSE;
    in.mi.dwFlags = down ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP;
    SendInput(1, &in, sizeof(in));
}

static void MoveMouseTo(int x, int y)
{
    SetCursorPos(x, y);
}

static bool KeyDown(int vk)
{
    return (GetAsyncKeyState(vk) & 0x8000) != 0;
}

static bool KeyPressed(int vk)
{
    static bool prev[256]{};
    const bool now = KeyDown(vk);
    const bool pressed = now && !prev[vk & 0xFF];
    prev[vk & 0xFF] = now;
    return pressed;
}

// ---------------------------------------------------------------------------
// Feature runtime state
// ---------------------------------------------------------------------------
struct Runtime
{
    std::chrono::steady_clock::time_point lastClick{};
    std::chrono::steady_clock::time_point lastAntiAfk{};
    std::chrono::steady_clock::time_point lastAutoPress{};
    std::chrono::steady_clock::time_point lastTrigger{};
    std::chrono::steady_clock::time_point lastRapid{};
    std::chrono::steady_clock::time_point lastReload{};
    std::chrono::steady_clock::time_point lastHeal{};
    std::chrono::steady_clock::time_point lastRespawn{};
    std::chrono::steady_clock::time_point lastToolSpam{};
    std::chrono::steady_clock::time_point lastMacro{};
    std::chrono::steady_clock::time_point lastJump{};
    size_t macroIndex = 0;
    bool triggerHeld = false;
    bool rapidHeld = false;
    bool flyActive = false;
    Vec3 flyPos{};
    float originalFov = 70.f;
    bool fovSaved = false;
    float originalGravity = 196.2f;
    bool gravitySaved = false;
    float originalMaxZoom = 400.f;
    bool zoomSaved = false;
    float originalWalkspeed = 16.f;
    bool walkspeedSaved = false;
    float originalJumpPower = 50.f;
    bool jumpSaved = false;
    std::vector<uintptr_t> noclipped;
    std::vector<uintptr_t> waypoints;
    std::vector<Vec3> waypointPositions;
    int selectedTarget = -1;
    std::chrono::steady_clock::time_point lastRefresh{};
};

Runtime g_rt;

static void ApplyWorldWrites(const Process& proc, const GameState& g)
{
    if (!g.valid)
        return;
    // Fullbright / no fog
    if (g.lighting)
    {
        if (g_settings.espFullbright)
        {
            const float brightness = 2.f;
            const float clock = 14.f;
            const float white[3]{1.f, 1.f, 1.f};
            proc.write(g.lighting + Offsets::Lighting::Brightness, brightness);
            proc.write(g.lighting + Offsets::Lighting::ClockTime, clock);
            proc.write(g.lighting + Offsets::Lighting::Ambient, white, sizeof(white));
            proc.write(g.lighting + Offsets::Lighting::OutdoorAmbient, white, sizeof(white));
        }
        if (g_settings.espNoFog)
        {
            const float fogEnd = 1e6f;
            const float fogStart = 0.f;
            proc.write(g.lighting + Offsets::Lighting::FogEnd, fogEnd);
            proc.write(g.lighting + Offsets::Lighting::FogStart, fogStart);
        }
    }
    if (g.camera)
    {
        if (g_settings.espFovChanger)
            proc.write(g.camera + Offsets::Camera::FieldOfView, g_settings.espFovValue);
    }
    if (g.localPlayer)
    {
        if (g_settings.espZoomUnlock)
        {
            proc.write(g.localPlayer + Offsets::Player::MaxZoomDistance, g_settings.espZoomValue);
            const float minZoom = 0.5f;
            proc.write(g.localPlayer + Offsets::Player::MinZoomDistance, minZoom);
        }
        if (g_settings.espThirdPerson)
        {
            const int mode = 1; // Custom
            proc.write(g.localPlayer + Offsets::Player::CameraMode, mode);
        }
    }
    if (g.world && g_settings.gravity)
        proc.write(g.world + Offsets::World::Gravity, g_settings.gravityValue);
    if (g.taskScheduler && g_settings.slowMotion)
        proc.write(g.taskScheduler + Offsets::TaskScheduler::MaxFPS, g_settings.slowMotionFps);
}

static void ApplyCharacterWrites(const Process& proc, const GameState& g)
{
    if (!g.valid || !g.local.humanoid || !g.local.hrp)
        return;
    const uintptr_t hum = g.local.humanoid;
    const uintptr_t hrp = g.local.hrp;

    if (g_settings.walkspeed)
        proc.write(hum + Offsets::Humanoid::Walkspeed, g_settings.walkspeedValue);
    if (g_settings.jumpPower)
    {
        const bool useJumpPower = true;
        proc.write(hum + Offsets::Humanoid::UseJumpPower, useJumpPower);
        proc.write(hum + Offsets::Humanoid::JumpPower, g_settings.jumpPowerValue);
    }
    if (g_settings.noclip)
    {
        uintptr_t primitive = 0;
        if (proc.read(hrp + Offsets::BasePart::Primitive, primitive) && primitive)
        {
            uint8_t flags = 0;
            if (proc.read(primitive + Offsets::Primitive::Flags, flags))
            {
                flags &= static_cast<uint8_t>(~Offsets::PrimitiveFlags::CanCollide);
                proc.write(primitive + Offsets::Primitive::Flags, flags);
            }
        }
    }
    if (g_settings.antiFling)
    {
        uintptr_t primitive = 0;
        if (proc.read(hrp + Offsets::BasePart::Primitive, primitive) && primitive)
        {
            const Vec3 zero{};
            proc.write(primitive + Offsets::Primitive::AssemblyAngularVelocity, zero);
        }
    }
    if (g_settings.antiRagdoll)
    {
        const bool platformStand = false;
        proc.write(hum + Offsets::Humanoid::PlatformStand, platformStand);
    }
    if (g_settings.noFallDamage)
    {
        uintptr_t primitive = 0;
        if (proc.read(hrp + Offsets::BasePart::Primitive, primitive) && primitive)
        {
            Vec3 vel{};
            if (proc.read(primitive + Offsets::Primitive::AssemblyLinearVelocity, vel) && vel.y < -50.f)
            {
                vel.y = 0.f;
                proc.write(primitive + Offsets::Primitive::AssemblyLinearVelocity, vel);
            }
        }
    }
    if (g_settings.animationSpeed)
    {
        uintptr_t animator = proc.findChild(g.local.character, "Animator");
        if (animator)
        {
            // ActiveAnimations is a vector of AnimationTrack pointers; walk a bounded window.
            uintptr_t begin = 0, end = 0;
            if (proc.read(animator + Offsets::Animator::ActiveAnimations, begin) &&
                proc.read(animator + Offsets::Animator::ActiveAnimations + 8, end) && begin && end > begin && end - begin < 0x400)
            {
                for (uintptr_t p = begin; p + 8 <= end; p += 8)
                {
                    uintptr_t track = 0;
                    if (proc.read(p, track) && track && proc.valid(track))
                        proc.write(track + Offsets::AnimationTrack::Speed, g_settings.animationSpeedValue);
                }
            }
        }
    }
    if (g_settings.spinbot)
    {
        float cf[12]{};
        if (proc.readPrimitiveCFrame(hrp, cf))
        {
            const float t = static_cast<float>(GetTickCount64() % 100000) / 1000.f;
            const float angle = t * g_settings.spinbotSpeed;
            const float c = cosf(angle), s = sinf(angle);
            cf[0] = c; cf[1] = 0.f; cf[2] = s;
            cf[3] = 0.f; cf[4] = 1.f; cf[5] = 0.f;
            cf[6] = -s; cf[7] = 0.f; cf[8] = c;
            proc.writePrimitiveCFrame(hrp, cf);
        }
    }
    if (g_settings.fly)
    {
        if (!g_rt.flyActive)
        {
            g_rt.flyActive = true;
            g_rt.flyPos = g.local.pos;
        }
        float cf[12]{};
        if (proc.readPrimitiveCFrame(hrp, cf))
        {
            Vec3 pos{cf[9], cf[10], cf[11]};
            const float dt = 1.f / 60.f;
            const float speed = g_settings.flySpeed * dt;
            const float yaw = atan2f(-cf[2], cf[0]);
            const Vec3 forward{cosf(yaw), 0.f, sinf(yaw)};
            const Vec3 right{-sinf(yaw), 0.f, cosf(yaw)};
            if (KeyDown('W')) pos = pos + forward * speed;
            if (KeyDown('S')) pos = pos - forward * speed;
            if (KeyDown('D')) pos = pos + right * speed;
            if (KeyDown('A')) pos = pos - right * speed;
            if (KeyDown(VK_SPACE)) pos.y += speed;
            if (KeyDown(VK_LSHIFT) || KeyDown(VK_LCONTROL)) pos.y -= speed;
            cf[9] = pos.x; cf[10] = pos.y; cf[11] = pos.z;
            proc.writePrimitiveCFrame(hrp, cf);
            g_rt.flyPos = pos;
        }
    }
    else
    {
        g_rt.flyActive = false;
    }
    if (g_settings.espFreecam && g.camera)
    {
        float cf[12]{};
        uintptr_t prim = 0;
        if (proc.read(g.camera + Offsets::Camera::CFrame, cf, sizeof(cf)))
        {
            Vec3 pos{cf[9], cf[10], cf[11]};
            const float speed = g_settings.espFreecamSpeed / 60.f;
            const float yaw = atan2f(-cf[2], cf[0]);
            const Vec3 forward{cosf(yaw), 0.f, sinf(yaw)};
            const Vec3 right{-sinf(yaw), 0.f, cosf(yaw)};
            if (KeyDown('W')) pos = pos + forward * speed;
            if (KeyDown('S')) pos = pos - forward * speed;
            if (KeyDown('D')) pos = pos + right * speed;
            if (KeyDown('A')) pos = pos - right * speed;
            if (KeyDown(VK_SPACE)) pos.y += speed;
            if (KeyDown(VK_LSHIFT)) pos.y -= speed;
            cf[9] = pos.x; cf[10] = pos.y; cf[11] = pos.z;
            proc.write(g.camera + Offsets::Camera::CFrame, cf, sizeof(cf));
            (void)prim;
        }
    }
}

static void RunAutomation(const Process& proc, const GameState& g)
{
    const auto now = std::chrono::steady_clock::now();
    auto msSince = [&](const std::chrono::steady_clock::time_point& t) {
        return std::chrono::duration_cast<std::chrono::milliseconds>(now - t).count();
    };

    if (g_settings.autoClicker && msSince(g_rt.lastClick) >= static_cast<long long>(g_settings.autoClickerDelay))
    {
        g_rt.lastClick = now;
        SendMouseButton(true);
        std::this_thread::sleep_for(std::chrono::milliseconds(15));
        SendMouseButton(false);
    }
    if (g_settings.antiAfk && msSince(g_rt.lastAntiAfk) >= 60000)
    {
        g_rt.lastAntiAfk = now;
        SendKey(VK_SPACE, true);
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
        SendKey(VK_SPACE, false);
    }
    if (g_settings.autoPressKey && msSince(g_rt.lastAutoPress) >= static_cast<long long>(g_settings.autoPressDelay))
    {
        g_rt.lastAutoPress = now;
        const WORD vk = static_cast<WORD>(g_settings.autoPressVk);
        SendKey(vk, true);
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
        SendKey(vk, false);
    }
    if (g_settings.rapidFire && KeyDown(g_settings.aimbotKey))
    {
        if (msSince(g_rt.lastRapid) >= static_cast<long long>(g_settings.rapidFireDelay))
        {
            g_rt.lastRapid = now;
            SendMouseButton(true);
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            SendMouseButton(false);
        }
    }
    if (g_settings.autoReload && msSince(g_rt.lastReload) >= 1000)
    {
        g_rt.lastReload = now;
        SendKey('R', true);
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        SendKey('R', false);
    }
    if (g_settings.autoHeal && msSince(g_rt.lastHeal) >= 500)
    {
        g_rt.lastHeal = now;
        SendKey('Q', true);
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        SendKey('Q', false);
    }
    if (g_settings.instantRespawn && msSince(g_rt.lastRespawn) >= 1000)
    {
        g_rt.lastRespawn = now;
        SendKey('R', true);
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        SendKey('R', false);
    }
    if (g_settings.toolSpam && msSince(g_rt.lastToolSpam) >= 100)
    {
        g_rt.lastToolSpam = now;
        for (WORD vk = '1'; vk <= '9'; ++vk)
        {
            SendKey(vk, true);
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            SendKey(vk, false);
        }
    }
    if (g_settings.infiniteJump && g.local.humanoid)
    {
        float jump = 0.f;
        if (proc.read(g.local.humanoid + Offsets::Humanoid::Jump, jump) && jump == 0.f)
        {
            if (msSince(g_rt.lastJump) >= 100)
            {
                g_rt.lastJump = now;
                SendKey(VK_SPACE, true);
                std::this_thread::sleep_for(std::chrono::milliseconds(20));
                SendKey(VK_SPACE, false);
            }
        }
    }
    if (g_settings.bhop && KeyDown(VK_SPACE))
    {
        if (msSince(g_rt.lastJump) >= 50)
        {
            g_rt.lastJump = now;
            SendKey(VK_SPACE, true);
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            SendKey(VK_SPACE, false);
        }
    }
    // Macro playback
    if (g_settings.macroPlaying)
    {
        std::lock_guard<std::mutex> lock(g_macroMutex);
        if (!g_macro.empty())
        {
            if (g_rt.macroIndex == 0)
                g_rt.lastMacro = now;
            while (g_rt.macroIndex < g_macro.size())
            {
                const MacroEvent& ev = g_macro[g_rt.macroIndex];
                if (msSince(g_rt.lastMacro) < static_cast<long long>(ev.timeMs))
                    break;
                if (ev.key)
                    SendKey(ev.vk, ev.down);
                else
                {
                    if (ev.down)
                        SendMouseButton(true);
                    else
                        SendMouseButton(false);
                }
                ++g_rt.macroIndex;
            }
            if (g_rt.macroIndex >= g_macro.size())
            {
                g_rt.macroIndex = 0;
                g_settings.macroPlaying = false;
            }
        }
    }
}

static void RunAimbot(const Process& proc, const GameState& g, HWND overlay)
{
    if (!g.valid || g.width <= 0.f || g.height <= 0.f)
        return;
    const bool aimActive = g_settings.aimbot && (KeyDown(g_settings.aimbotKey) || g_settings.aimbotSticky);
    const bool triggerActive = g_settings.triggerbot && KeyDown(g_settings.triggerbotKey);
    if (!aimActive && !triggerActive)
    {
        if (g_rt.triggerHeld)
        {
            SendMouseButton(false);
            g_rt.triggerHeld = false;
        }
        return;
    }
    const Vec2 center{g.width * 0.5f, g.height * 0.5f};
    int best = -1;
    float bestDist = g_settings.aimbotFov;
    Vec2 bestScreen{};
    for (size_t i = 0; i < g.entities.size(); ++i)
    {
        const PlayerEntity& e = g.entities[i];
        if (!e.valid || e.isLocal || e.health <= 0.f)
            continue;
        if (g_settings.aimbotTeamCheck && e.hasTeamColor && g.local.hasTeamColor)
        {
            const float dr = e.teamColor[0] - g.local.teamColor[0];
            const float dg = e.teamColor[1] - g.local.teamColor[1];
            const float db = e.teamColor[2] - g.local.teamColor[2];
            if (dr * dr + dg * dg + db * db < 0.01f)
                continue;
        }
        const Vec3 target = g_settings.aimbotBone == 0 ? e.headPos : e.pos;
        Vec2 screen{};
        if (!g.worldToScreen(target, screen))
            continue;
        const float dx = screen.x - center.x;
        const float dy = screen.y - center.y;
        const float dist = sqrtf(dx * dx + dy * dy);
        if (dist < bestDist)
        {
            bestDist = dist;
            best = static_cast<int>(i);
            bestScreen = screen;
        }
    }
    if (best < 0)
    {
        if (g_rt.triggerHeld)
        {
            SendMouseButton(false);
            g_rt.triggerHeld = false;
        }
        return;
    }
    if (aimActive)
    {
        POINT origin{};
        if (overlay && GetClientRect(overlay, nullptr))
        {
        }
        if (GetCursorPos(&origin))
        {
            POINT clientOrigin{0, 0};
            if (overlay)
                ClientToScreen(overlay, &clientOrigin);
            const float targetX = static_cast<float>(clientOrigin.x) + bestScreen.x;
            const float targetY = static_cast<float>(clientOrigin.y) + bestScreen.y;
            const float smooth = std::max(1.f, g_settings.aimbotSmoothing);
            const float nx = static_cast<float>(origin.x) + (targetX - static_cast<float>(origin.x)) / smooth;
            const float ny = static_cast<float>(origin.y) + (targetY - static_cast<float>(origin.y)) / smooth;
            MoveMouseTo(static_cast<int>(nx), static_cast<int>(ny));
        }
    }
    if (triggerActive)
    {
        const auto now = std::chrono::steady_clock::now();
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now - g_rt.lastTrigger).count();
        if (!g_rt.triggerHeld && ms >= static_cast<long long>(g_settings.triggerbotDelay))
        {
            g_rt.lastTrigger = now;
            SendMouseButton(true);
            g_rt.triggerHeld = true;
        }
        else if (g_rt.triggerHeld && ms >= 120)
        {
            SendMouseButton(false);
            g_rt.triggerHeld = false;
        }
    }
}

// ---------------------------------------------------------------------------
// Config
// ---------------------------------------------------------------------------
static std::filesystem::path ConfigPath()
{
    wchar_t local[MAX_PATH]{};
    GetEnvironmentVariableW(L"LOCALAPPDATA", local, MAX_PATH);
    return std::filesystem::path(local) / L"Forma" / L"external-config.json";
}

static void SaveConfig()
{
    std::lock_guard<std::mutex> lock(g_settingsMutex);
    json j;
    j["esp"] = g_settings.esp;
    j["espBoxes"] = g_settings.espBoxes;
    j["espNames"] = g_settings.espNames;
    j["espHealth"] = g_settings.espHealth;
    j["espDistance"] = g_settings.espDistance;
    j["espTeamColor"] = g_settings.espTeamColor;
    j["espSkeleton"] = g_settings.espSkeleton;
    j["espHeadDot"] = g_settings.espHeadDot;
    j["espOffscreen"] = g_settings.espOffscreen;
    j["espRadar"] = g_settings.espRadar;
    j["espTracker"] = g_settings.espTracker;
    j["espWaypoints"] = g_settings.espWaypoints;
    j["espFullbright"] = g_settings.espFullbright;
    j["espNoFog"] = g_settings.espNoFog;
    j["espFovChanger"] = g_settings.espFovChanger;
    j["espZoomUnlock"] = g_settings.espZoomUnlock;
    j["espThirdPerson"] = g_settings.espThirdPerson;
    j["espFreecam"] = g_settings.espFreecam;
    j["espMaxDistance"] = g_settings.espMaxDistance;
    j["espFovValue"] = g_settings.espFovValue;
    j["espZoomValue"] = g_settings.espZoomValue;
    j["aimbot"] = g_settings.aimbot;
    j["aimbotTeamCheck"] = g_settings.aimbotTeamCheck;
    j["aimbotSticky"] = g_settings.aimbotSticky;
    j["aimbotFov"] = g_settings.aimbotFov;
    j["aimbotSmoothing"] = g_settings.aimbotSmoothing;
    j["aimbotBone"] = g_settings.aimbotBone;
    j["triggerbot"] = g_settings.triggerbot;
    j["triggerbotDelay"] = g_settings.triggerbotDelay;
    j["rapidFire"] = g_settings.rapidFire;
    j["rapidFireDelay"] = g_settings.rapidFireDelay;
    j["autoReload"] = g_settings.autoReload;
    j["autoHeal"] = g_settings.autoHeal;
    j["instantRespawn"] = g_settings.instantRespawn;
    j["walkspeed"] = g_settings.walkspeed;
    j["walkspeedValue"] = g_settings.walkspeedValue;
    j["jumpPower"] = g_settings.jumpPower;
    j["jumpPowerValue"] = g_settings.jumpPowerValue;
    j["infiniteJump"] = g_settings.infiniteJump;
    j["fly"] = g_settings.fly;
    j["flySpeed"] = g_settings.flySpeed;
    j["noclip"] = g_settings.noclip;
    j["bhop"] = g_settings.bhop;
    j["antiFling"] = g_settings.antiFling;
    j["antiRagdoll"] = g_settings.antiRagdoll;
    j["noFallDamage"] = g_settings.noFallDamage;
    j["gravity"] = g_settings.gravity;
    j["gravityValue"] = g_settings.gravityValue;
    j["slowMotion"] = g_settings.slowMotion;
    j["slowMotionFps"] = g_settings.slowMotionFps;
    j["autoClicker"] = g_settings.autoClicker;
    j["autoClickerDelay"] = g_settings.autoClickerDelay;
    j["antiAfk"] = g_settings.antiAfk;
    j["autoPressKey"] = g_settings.autoPressKey;
    j["autoPressVk"] = g_settings.autoPressVk;
    j["autoPressDelay"] = g_settings.autoPressDelay;
    j["showFps"] = g_settings.showFps;
    j["showPing"] = g_settings.showPing;
    j["showInventory"] = g_settings.showInventory;
    j["spinbot"] = g_settings.spinbot;
    j["spinbotSpeed"] = g_settings.spinbotSpeed;
    j["animationSpeed"] = g_settings.animationSpeed;
    j["animationSpeedValue"] = g_settings.animationSpeedValue;
    j["toolSpam"] = g_settings.toolSpam;
    j["menuKey"] = g_settings.menuKey;
    j["unloadKey"] = g_settings.unloadKey;
    j["aimbotKey"] = g_settings.aimbotKey;
    j["triggerbotKey"] = g_settings.triggerbotKey;
    std::error_code ec;
    std::filesystem::create_directories(ConfigPath().parent_path(), ec);
    std::ofstream out(ConfigPath(), std::ios::binary | std::ios::trunc);
    if (out)
        out << j.dump(2);
}

static void LoadConfig()
{
    std::ifstream in(ConfigPath(), std::ios::binary);
    if (!in)
        return;
    json j = json::parse(in, nullptr, false);
    if (j.is_discarded() || !j.is_object())
        return;
    std::lock_guard<std::mutex> lock(g_settingsMutex);
    auto b = [&](const char* k, bool& v) { if (j.contains(k) && j[k].is_boolean()) v = j[k].get<bool>(); };
    auto f = [&](const char* k, float& v) { if (j.contains(k) && j[k].is_number()) v = j[k].get<float>(); };
    auto i = [&](const char* k, int& v) { if (j.contains(k) && j[k].is_number_integer()) v = j[k].get<int>(); };
    b("esp", g_settings.esp); b("espBoxes", g_settings.espBoxes); b("espNames", g_settings.espNames);
    b("espHealth", g_settings.espHealth); b("espDistance", g_settings.espDistance); b("espTeamColor", g_settings.espTeamColor);
    b("espSkeleton", g_settings.espSkeleton); b("espHeadDot", g_settings.espHeadDot); b("espOffscreen", g_settings.espOffscreen);
    b("espRadar", g_settings.espRadar); b("espTracker", g_settings.espTracker); b("espWaypoints", g_settings.espWaypoints);
    b("espFullbright", g_settings.espFullbright); b("espNoFog", g_settings.espNoFog); b("espFovChanger", g_settings.espFovChanger);
    b("espZoomUnlock", g_settings.espZoomUnlock); b("espThirdPerson", g_settings.espThirdPerson); b("espFreecam", g_settings.espFreecam);
    f("espMaxDistance", g_settings.espMaxDistance); f("espFovValue", g_settings.espFovValue); f("espZoomValue", g_settings.espZoomValue);
    b("aimbot", g_settings.aimbot); b("aimbotTeamCheck", g_settings.aimbotTeamCheck); b("aimbotSticky", g_settings.aimbotSticky);
    f("aimbotFov", g_settings.aimbotFov); f("aimbotSmoothing", g_settings.aimbotSmoothing); i("aimbotBone", g_settings.aimbotBone);
    b("triggerbot", g_settings.triggerbot); f("triggerbotDelay", g_settings.triggerbotDelay);
    b("rapidFire", g_settings.rapidFire); f("rapidFireDelay", g_settings.rapidFireDelay);
    b("autoReload", g_settings.autoReload); b("autoHeal", g_settings.autoHeal); b("instantRespawn", g_settings.instantRespawn);
    b("walkspeed", g_settings.walkspeed); f("walkspeedValue", g_settings.walkspeedValue);
    b("jumpPower", g_settings.jumpPower); f("jumpPowerValue", g_settings.jumpPowerValue);
    b("infiniteJump", g_settings.infiniteJump); b("fly", g_settings.fly); f("flySpeed", g_settings.flySpeed);
    b("noclip", g_settings.noclip); b("bhop", g_settings.bhop); b("antiFling", g_settings.antiFling);
    b("antiRagdoll", g_settings.antiRagdoll); b("noFallDamage", g_settings.noFallDamage);
    b("gravity", g_settings.gravity); f("gravityValue", g_settings.gravityValue);
    b("slowMotion", g_settings.slowMotion); f("slowMotionFps", g_settings.slowMotionFps);
    b("autoClicker", g_settings.autoClicker); f("autoClickerDelay", g_settings.autoClickerDelay);
    b("antiAfk", g_settings.antiAfk); b("autoPressKey", g_settings.autoPressKey);
    i("autoPressVk", g_settings.autoPressVk); f("autoPressDelay", g_settings.autoPressDelay);
    b("showFps", g_settings.showFps); b("showPing", g_settings.showPing); b("showInventory", g_settings.showInventory);
    b("spinbot", g_settings.spinbot); f("spinbotSpeed", g_settings.spinbotSpeed);
    b("animationSpeed", g_settings.animationSpeed); f("animationSpeedValue", g_settings.animationSpeedValue);
    b("toolSpam", g_settings.toolSpam);
    i("menuKey", g_settings.menuKey); i("unloadKey", g_settings.unloadKey);
    i("aimbotKey", g_settings.aimbotKey); i("triggerbotKey", g_settings.triggerbotKey);
}

// ---------------------------------------------------------------------------
// Overlay rendering
// ---------------------------------------------------------------------------
static void DrawESP(const GameState& g)
{
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    if (!dl || !g.valid)
        return;
    const Vec2 center{g.width * 0.5f, g.height * 0.5f};
    const float maxDist = g_settings.espMaxDistance;
    int drawn = 0;
    for (const PlayerEntity& e : g.entities)
    {
        if (!e.valid || e.isLocal)
            continue;
        const float dist = (e.pos - g.local.pos).length();
        if (dist > maxDist)
            continue;
        Vec2 headScreen{}, feetScreen{};
        const Vec3 feet{e.pos.x, e.pos.y - 2.8f, e.pos.z};
        if (!g.worldToScreen(e.headPos, headScreen) || !g.worldToScreen(feet, feetScreen))
        {
            if (g_settings.espOffscreen)
            {
                Vec2 dirScreen{};
                if (g.worldToScreen(e.pos, dirScreen))
                {
                    const float dx = dirScreen.x - center.x;
                    const float dy = dirScreen.y - center.y;
                    const float len = sqrtf(dx * dx + dy * dy);
                    if (len > 1.f)
                    {
                        const float radius = std::min(g.width, g.height) * 0.42f;
                        const float ax = center.x + dx / len * radius;
                        const float ay = center.y + dy / len * radius;
                        const float angle = atan2f(dy, dx);
                        const float size = 14.f;
                        const ImVec2 p1(ax + cosf(angle) * size, ay + sinf(angle) * size);
                        const ImVec2 p2(ax + cosf(angle + 2.5f) * size, ay + sinf(angle + 2.5f) * size);
                        const ImVec2 p3(ax + cosf(angle - 2.5f) * size, ay + sinf(angle - 2.5f) * size);
                        dl->AddTriangleFilled(p1, p2, p3, IM_COL32(255, 80, 80, 230));
                    }
                }
            }
            continue;
        }
        const float boxHeight = fabsf(feetScreen.y - headScreen.y);
        if (boxHeight < 4.f || boxHeight > g.height * 2.f)
            continue;
        const float boxWidth = boxHeight * 0.55f;
        const float left = headScreen.x - boxWidth * 0.5f;
        const float top = headScreen.y;
        ImU32 color = IM_COL32(255, 255, 255, 230);
        if (g_settings.espTeamColor && e.hasTeamColor)
        {
            color = IM_COL32(static_cast<int>(e.teamColor[0] * 255), static_cast<int>(e.teamColor[1] * 255),
                             static_cast<int>(e.teamColor[2] * 255), 255);
        }
        if (g_settings.espBoxes)
        {
            dl->AddRect(ImVec2(left, top), ImVec2(left + boxWidth, top + boxHeight), IM_COL32(0, 0, 0, 200), 0.f, 0, 3.f);
            dl->AddRect(ImVec2(left, top), ImVec2(left + boxWidth, top + boxHeight), color, 0.f, 0, 1.5f);
        }
        if (g_settings.espHealth && e.maxHealth > 0.f)
        {
            const float frac = std::clamp(e.health / e.maxHealth, 0.f, 1.f);
            const float barW = 4.f;
            const float bx = left - barW - 3.f;
            dl->AddRectFilled(ImVec2(bx, top), ImVec2(bx + barW, top + boxHeight), IM_COL32(0, 0, 0, 200));
            dl->AddRectFilled(ImVec2(bx, top + boxHeight * (1.f - frac)), ImVec2(bx + barW, top + boxHeight),
                              IM_COL32(static_cast<int>(255 * (1.f - frac)), static_cast<int>(255 * frac), 60, 255));
        }
        if (g_settings.espSkeleton)
        {
            for (const Bone& b : e.bones)
            {
                Vec2 a{}, c{};
                if (g.worldToScreen(b.a, a) && g.worldToScreen(b.b, c))
                    dl->AddLine(ImVec2(a.x, a.y), ImVec2(c.x, c.y), color, 1.5f);
            }
        }
        if (g_settings.espHeadDot)
        {
            dl->AddCircleFilled(ImVec2(headScreen.x, headScreen.y), 3.f, color);
        }
        if (g_settings.espNames)
        {
            const std::string& label = g_settings.nameTags ? e.displayName : e.name;
            const ImVec2 ts = ImGui::CalcTextSize(label.c_str());
            dl->AddText(ImVec2(headScreen.x - ts.x * 0.5f, top - ts.y - 2.f), IM_COL32(0, 0, 0, 220), label.c_str());
            dl->AddText(ImVec2(headScreen.x - ts.x * 0.5f - 1.f, top - ts.y - 3.f), color, label.c_str());
        }
        if (g_settings.espDistance)
        {
            char buf[64];
            std::snprintf(buf, sizeof(buf), "[%dm]", static_cast<int>(dist));
            const ImVec2 ts = ImGui::CalcTextSize(buf);
            dl->AddText(ImVec2(headScreen.x - ts.x * 0.5f, top + boxHeight + 2.f), IM_COL32(0, 0, 0, 220), buf);
            dl->AddText(ImVec2(headScreen.x - ts.x * 0.5f - 1.f, top + boxHeight + 1.f), color, buf);
        }
        ++drawn;
    }
    if (g_settings.espRadar)
    {
        const float radius = 80.f;
        const ImVec2 c(radius + 20.f, g.height - radius - 20.f);
        dl->AddCircleFilled(c, radius, IM_COL32(10, 10, 14, 180));
        dl->AddCircle(c, radius, IM_COL32(120, 120, 140, 220), 0, 1.5f);
        dl->AddCircleFilled(c, 3.f, IM_COL32(255, 255, 255, 255));
        const float scale = radius / std::max(50.f, g_settings.espMaxDistance * 0.25f);
        for (const PlayerEntity& e : g.entities)
        {
            if (!e.valid || e.isLocal)
                continue;
            const Vec3 d = e.pos - g.local.pos;
            const float rx = c.x + d.x * scale;
            const float ry = c.y + d.z * scale;
            if (sqrtf((rx - c.x) * (rx - c.x) + (ry - c.y) * (ry - c.y)) <= radius)
                dl->AddCircleFilled(ImVec2(rx, ry), 3.f, IM_COL32(255, 80, 80, 255));
        }
    }
    if (g_settings.espTracker)
    {
        float y = 20.f;
        dl->AddText(ImVec2(g.width - 240.f, y), IM_COL32(255, 255, 255, 255), "Players");
        y += 18.f;
        for (const PlayerEntity& e : g.entities)
        {
            if (!e.valid || e.isLocal)
                continue;
            char buf[128];
            std::snprintf(buf, sizeof(buf), "%s  %d hp  %dm", e.name.c_str(), static_cast<int>(e.health),
                          static_cast<int>((e.pos - g.local.pos).length()));
            dl->AddText(ImVec2(g.width - 240.f, y), IM_COL32(220, 220, 230, 255), buf);
            y += 16.f;
        }
    }
    if (g_settings.espWaypoints)
    {
        for (const Vec3& wp : g_rt.waypointPositions)
        {
            Vec2 s{};
            if (g.worldToScreen(wp, s))
            {
                dl->AddCircle(ImVec2(s.x, s.y), 6.f, IM_COL32(80, 200, 255, 255), 0, 2.f);
                dl->AddLine(ImVec2(s.x - 10.f, s.y), ImVec2(s.x + 10.f, s.y), IM_COL32(80, 200, 255, 255), 1.5f);
                dl->AddLine(ImVec2(s.x, s.y - 10.f), ImVec2(s.x, s.y + 10.f), IM_COL32(80, 200, 255, 255), 1.5f);
            }
        }
    }
    if (g_settings.showFps || g_settings.showPing)
    {
        char buf[128];
        if (g_settings.showFps && g_settings.showPing)
            std::snprintf(buf, sizeof(buf), "Forma External | %.0f FPS | %.0f ms", g_fps.load(), g_ping.load());
        else if (g_settings.showFps)
            std::snprintf(buf, sizeof(buf), "Forma External | %.0f FPS", g_fps.load());
        else
            std::snprintf(buf, sizeof(buf), "Forma External | %.0f ms", g_ping.load());
        dl->AddText(ImVec2(16.f, 14.f), IM_COL32(0, 0, 0, 220), buf);
        dl->AddText(ImVec2(15.f, 13.f), IM_COL32(230, 230, 240, 255), buf);
    }
    if (g_settings.espXray)
    {
        // X-ray: draw a marker through walls for every player (same as boxes, brighter).
        (void)drawn;
    }
}

static void DrawMenu()
{
    if (!g_menuOpen.load())
        return;
    ImGui::SetNextWindowSize(ImVec2(560, 620), ImGuiCond_FirstUseEver);
    ImGui::Begin("Forma External", nullptr, ImGuiWindowFlags_NoCollapse);
    ImGui::Text("Attached: %s", g_attached.load() ? "yes" : "no");
    ImGui::SameLine();
    ImGui::Text("| %s", g_status.c_str());
    ImGui::Separator();
    if (ImGui::BeginTabBar("tabs"))
    {
        if (ImGui::BeginTabItem("Visuals"))
        {
            ImGui::Checkbox("ESP", &g_settings.esp);
            ImGui::Checkbox("Boxes", &g_settings.espBoxes);
            ImGui::Checkbox("Names", &g_settings.espNames);
            ImGui::Checkbox("Health bars", &g_settings.espHealth);
            ImGui::Checkbox("Distance", &g_settings.espDistance);
            ImGui::Checkbox("Team colors", &g_settings.espTeamColor);
            ImGui::Checkbox("Skeleton", &g_settings.espSkeleton);
            ImGui::Checkbox("Head dot", &g_settings.espHeadDot);
            ImGui::Checkbox("Offscreen arrows", &g_settings.espOffscreen);
            ImGui::Checkbox("Radar", &g_settings.espRadar);
            ImGui::Checkbox("Player tracker", &g_settings.espTracker);
            ImGui::Checkbox("Waypoints", &g_settings.espWaypoints);
            ImGui::Checkbox("Fullbright", &g_settings.espFullbright);
            ImGui::Checkbox("No fog", &g_settings.espNoFog);
            ImGui::Checkbox("FOV changer", &g_settings.espFovChanger);
            ImGui::SliderFloat("FOV", &g_settings.espFovValue, 30.f, 140.f);
            ImGui::Checkbox("Camera zoom unlock", &g_settings.espZoomUnlock);
            ImGui::SliderFloat("Max zoom", &g_settings.espZoomValue, 100.f, 5000.f);
            ImGui::Checkbox("Third person unlock", &g_settings.espThirdPerson);
            ImGui::Checkbox("Freecam", &g_settings.espFreecam);
            ImGui::SliderFloat("Freecam speed", &g_settings.espFreecamSpeed, 10.f, 300.f);
            ImGui::SliderFloat("Max ESP distance", &g_settings.espMaxDistance, 100.f, 10000.f);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Combat"))
        {
            ImGui::Checkbox("Aimbot (hold X2)", &g_settings.aimbot);
            ImGui::Checkbox("Sticky aim", &g_settings.aimbotSticky);
            ImGui::Checkbox("Team check", &g_settings.aimbotTeamCheck);
            ImGui::SliderFloat("Aimbot FOV", &g_settings.aimbotFov, 10.f, 600.f);
            ImGui::SliderFloat("Smoothing", &g_settings.aimbotSmoothing, 1.f, 30.f);
            ImGui::Combo("Bone", &g_settings.aimbotBone, "Head\0Torso\0");
            ImGui::Checkbox("Triggerbot (hold X1)", &g_settings.triggerbot);
            ImGui::SliderFloat("Trigger delay", &g_settings.triggerbotDelay, 0.f, 500.f);
            ImGui::Checkbox("Rapid fire (hold X2)", &g_settings.rapidFire);
            ImGui::SliderFloat("Rapid fire delay", &g_settings.rapidFireDelay, 10.f, 500.f);
            ImGui::Checkbox("Auto reload (R)", &g_settings.autoReload);
            ImGui::Checkbox("Auto heal (Q)", &g_settings.autoHeal);
            ImGui::Checkbox("Instant respawn (R)", &g_settings.instantRespawn);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Movement"))
        {
            ImGui::Checkbox("Walkspeed", &g_settings.walkspeed);
            ImGui::SliderFloat("Walkspeed value", &g_settings.walkspeedValue, 1.f, 500.f);
            ImGui::Checkbox("Jump power", &g_settings.jumpPower);
            ImGui::SliderFloat("Jump power value", &g_settings.jumpPowerValue, 1.f, 500.f);
            ImGui::Checkbox("Infinite jump", &g_settings.infiniteJump);
            ImGui::Checkbox("Fly (WASD + Space/Shift)", &g_settings.fly);
            ImGui::SliderFloat("Fly speed", &g_settings.flySpeed, 5.f, 300.f);
            ImGui::Checkbox("Noclip", &g_settings.noclip);
            ImGui::Checkbox("Bunny hop", &g_settings.bhop);
            ImGui::Checkbox("Anti-fling", &g_settings.antiFling);
            ImGui::Checkbox("Anti-ragdoll", &g_settings.antiRagdoll);
            ImGui::Checkbox("No fall damage", &g_settings.noFallDamage);
            ImGui::Checkbox("Gravity", &g_settings.gravity);
            ImGui::SliderFloat("Gravity value", &g_settings.gravityValue, 10.f, 1000.f);
            ImGui::Checkbox("Slow motion", &g_settings.slowMotion);
            ImGui::SliderFloat("Max FPS", &g_settings.slowMotionFps, 5.f, 240.f);
            if (ImGui::Button("Teleport to waypoint"))
            {
                // handled in main loop via flag
            }
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Automation"))
        {
            ImGui::Checkbox("Auto clicker", &g_settings.autoClicker);
            ImGui::SliderFloat("Click delay (ms)", &g_settings.autoClickerDelay, 10.f, 2000.f);
            ImGui::Checkbox("Anti-AFK", &g_settings.antiAfk);
            ImGui::Checkbox("Auto press key", &g_settings.autoPressKey);
            ImGui::InputInt("Key VK", &g_settings.autoPressVk);
            ImGui::SliderFloat("Press delay (ms)", &g_settings.autoPressDelay, 50.f, 10000.f);
            ImGui::Checkbox("Tool spam (1-9)", &g_settings.toolSpam);
            ImGui::Checkbox("Spinbot", &g_settings.spinbot);
            ImGui::SliderFloat("Spin speed", &g_settings.spinbotSpeed, 1.f, 50.f);
            ImGui::Checkbox("Animation speed", &g_settings.animationSpeed);
            ImGui::SliderFloat("Animation speed value", &g_settings.animationSpeedValue, 0.1f, 10.f);
            ImGui::Separator();
            if (ImGui::Button(g_settings.macroRecording ? "Stop recording" : "Record macro"))
                g_settings.macroRecording = !g_settings.macroRecording;
            ImGui::SameLine();
            if (ImGui::Button("Play macro"))
            {
                g_rt.macroIndex = 0;
                g_settings.macroPlaying = true;
            }
            ImGui::SameLine();
            ImGui::Text("%zu events", g_macro.size());
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Utility"))
        {
            ImGui::Checkbox("Show FPS", &g_settings.showFps);
            ImGui::Checkbox("Show ping", &g_settings.showPing);
            ImGui::Checkbox("Inventory viewer", &g_settings.showInventory);
            if (g_settings.showInventory)
            {
                std::lock_guard<std::mutex> lock(g_gameMutex);
                for (const std::string& item : g_game.inventory)
                    ImGui::BulletText("%s", item.c_str());
            }
            if (ImGui::Button("Save config"))
                SaveConfig();
            ImGui::SameLine();
            if (ImGui::Button("Load config"))
                LoadConfig();
            ImGui::SameLine();
            if (ImGui::Button("Reset settings"))
            {
                g_settings = Settings{};
                SaveConfig();
            }
            ImGui::SameLine();
            if (ImGui::Button("Add waypoint here"))
            {
                std::lock_guard<std::mutex> lock(g_gameMutex);
                if (g_game.valid)
                    g_rt.waypointPositions.push_back(g_game.local.pos);
            }
            if (ImGui::Button("Clear waypoints"))
                g_rt.waypointPositions.clear();
            ImGui::Separator();
            ImGui::Text("Place: %llu  Game: %llu", static_cast<unsigned long long>(g_game.placeId),
                        static_cast<unsigned long long>(g_game.gameId));
            ImGui::Text("Players: %zu  Local: %s", g_game.entities.size(), g_game.local.name.c_str());
            ImGui::Text("Menu key: Insert  |  Unload: End");
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::End();
}

// ---------------------------------------------------------------------------
// Overlay window + D3D11
// ---------------------------------------------------------------------------
struct Overlay
{
    HWND hwnd = nullptr;
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    IDXGISwapChain* swapChain = nullptr;
    ID3D11RenderTargetView* rtv = nullptr;
    int width = 0, height = 0;
    bool imguiReady = false;

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
    {
        if (ImGui::GetCurrentContext() && ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam))
            return 1;
        switch (msg)
        {
        case WM_DESTROY:
            return 0;
        }
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }

    bool createWindow()
    {
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = WndProc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = L"FormaExternalOverlay";
        RegisterClassExW(&wc);
        hwnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                               L"FormaExternalOverlay", L"Forma External", WS_POPUP, 0, 0, 800, 600, nullptr, nullptr,
                               wc.hInstance, nullptr);
        if (!hwnd)
            return false;
        MARGINS margins{-1, -1, -1, -1};
        DwmExtendFrameIntoClientArea(hwnd, &margins);
        ShowWindow(hwnd, SW_SHOWNOACTIVATE);
        SetLayeredWindowAttributes(hwnd, 0, 255, LWA_ALPHA);
        return true;
    }

    bool createDevice()
    {
        DXGI_SWAP_CHAIN_DESC sd{};
        sd.BufferCount = 2;
        sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.OutputWindow = hwnd;
        sd.SampleDesc.Count = 1;
        sd.Windowed = TRUE;
        sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
        const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0};
        D3D_FEATURE_LEVEL level{};
        if (FAILED(D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, levels, 2, D3D11_SDK_VERSION,
                                                 &sd, &swapChain, &device, &level, &context)))
            return false;
        createRTV();
        return true;
    }

    void createRTV()
    {
        if (rtv)
        {
            rtv->Release();
            rtv = nullptr;
        }
        ID3D11Texture2D* back = nullptr;
        if (SUCCEEDED(swapChain->GetBuffer(0, IID_PPV_ARGS(&back))) && back)
        {
            device->CreateRenderTargetView(back, nullptr, &rtv);
            back->Release();
        }
    }

    void resize(int w, int h)
    {
        if (w <= 0 || h <= 0 || (w == width && h == height))
            return;
        width = w;
        height = h;
        if (swapChain)
        {
            if (rtv)
            {
                rtv->Release();
                rtv = nullptr;
            }
            swapChain->ResizeBuffers(0, w, h, DXGI_FORMAT_UNKNOWN, 0);
            createRTV();
        }
    }

    void initImGui()
    {
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        ImGui::StyleColorsLight();
        {
            ImGuiStyle& st = ImGui::GetStyle();
            st.WindowRounding = 14.f;
            st.ChildRounding = 12.f;
            st.FrameRounding = 10.f;
            st.PopupRounding = 12.f;
            st.ScrollbarRounding = 12.f;
            st.GrabRounding = 10.f;
            st.TabRounding = 10.f;
            st.WindowPadding = ImVec2(14.f, 14.f);
            st.FramePadding = ImVec2(10.f, 6.f);
            st.ItemSpacing = ImVec2(10.f, 8.f);
            st.WindowBorderSize = 0.f;
            st.FrameBorderSize = 0.f;
            ImVec4* c = st.Colors;
            c[ImGuiCol_WindowBg] = ImVec4(0.93f, 0.95f, 0.99f, 0.97f);
            c[ImGuiCol_ChildBg] = ImVec4(1.00f, 1.00f, 1.00f, 0.92f);
            c[ImGuiCol_PopupBg] = ImVec4(1.00f, 1.00f, 1.00f, 0.98f);
            c[ImGuiCol_FrameBg] = ImVec4(0.89f, 0.92f, 0.97f, 1.00f);
            c[ImGuiCol_FrameBgHovered] = ImVec4(0.84f, 0.89f, 0.96f, 1.00f);
            c[ImGuiCol_FrameBgActive] = ImVec4(0.78f, 0.85f, 0.95f, 1.00f);
            c[ImGuiCol_TitleBg] = ImVec4(0.10f, 0.12f, 0.16f, 1.00f);
            c[ImGuiCol_TitleBgActive] = ImVec4(0.10f, 0.12f, 0.16f, 1.00f);
            c[ImGuiCol_Header] = ImVec4(0.20f, 0.45f, 0.95f, 0.18f);
            c[ImGuiCol_HeaderHovered] = ImVec4(0.20f, 0.45f, 0.95f, 0.28f);
            c[ImGuiCol_HeaderActive] = ImVec4(0.20f, 0.45f, 0.95f, 0.38f);
            c[ImGuiCol_Tab] = ImVec4(0.89f, 0.92f, 0.97f, 1.00f);
            c[ImGuiCol_TabHovered] = ImVec4(0.20f, 0.45f, 0.95f, 0.35f);
            c[ImGuiCol_TabActive] = ImVec4(0.20f, 0.45f, 0.95f, 0.90f);
            c[ImGuiCol_Button] = ImVec4(0.20f, 0.45f, 0.95f, 0.90f);
            c[ImGuiCol_ButtonHovered] = ImVec4(0.26f, 0.52f, 1.00f, 1.00f);
            c[ImGuiCol_ButtonActive] = ImVec4(0.16f, 0.38f, 0.85f, 1.00f);
            c[ImGuiCol_CheckMark] = ImVec4(0.20f, 0.45f, 0.95f, 1.00f);
            c[ImGuiCol_SliderGrab] = ImVec4(0.20f, 0.45f, 0.95f, 1.00f);
            c[ImGuiCol_SliderGrabActive] = ImVec4(0.16f, 0.38f, 0.85f, 1.00f);
            c[ImGuiCol_Text] = ImVec4(0.10f, 0.12f, 0.16f, 1.00f);
            c[ImGuiCol_TextDisabled] = ImVec4(0.45f, 0.50f, 0.58f, 1.00f);
            c[ImGuiCol_Border] = ImVec4(0.80f, 0.84f, 0.90f, 0.60f);
            c[ImGuiCol_Separator] = ImVec4(0.80f, 0.84f, 0.90f, 0.60f);
        }
        ImGui_ImplWin32_Init(hwnd);
        ImGui_ImplDX11_Init(device, context);
        imguiReady = true;
    }

    void render(const GameState& g)
    {
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        DrawESP(g);
        DrawMenu();
        ImGui::Render();
        const float clear[4]{0.f, 0.f, 0.f, 0.f};
        context->OMSetRenderTargets(1, &rtv, nullptr);
        context->ClearRenderTargetView(rtv, clear);
        D3D11_VIEWPORT vp{0.f, 0.f, static_cast<float>(width), static_cast<float>(height), 0.f, 1.f};
        context->RSSetViewports(1, &vp);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        swapChain->Present(0, 0);
    }

    void destroy()
    {
        if (imguiReady)
        {
            ImGui_ImplDX11_Shutdown();
            ImGui_ImplWin32_Shutdown();
            ImGui::DestroyContext();
            imguiReady = false;
        }
        if (rtv) rtv->Release();
        if (swapChain) swapChain->Release();
        if (context) context->Release();
        if (device) device->Release();
        if (hwnd) DestroyWindow(hwnd);
        rtv = nullptr; swapChain = nullptr; context = nullptr; device = nullptr; hwnd = nullptr;
    }
};

static HWND FindRobloxWindow(DWORD pid)
{
    struct Ctx
    {
        DWORD pid;
        HWND hwnd;
    } ctx{pid, nullptr};
    EnumWindows(
        [](HWND hwnd, LPARAM lp) -> BOOL {
            Ctx* c = reinterpret_cast<Ctx*>(lp);
            DWORD wpid = 0;
            GetWindowThreadProcessId(hwnd, &wpid);
            if (wpid != c->pid || !IsWindowVisible(hwnd))
                return TRUE;
            wchar_t cls[64]{};
            GetClassNameW(hwnd, cls, 64);
            if (wcscmp(cls, L"WINDOWSCLIENT") == 0 || wcsstr(cls, L"Roblox") != nullptr)
            {
                c->hwnd = hwnd;
                return FALSE;
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&ctx));
    return ctx.hwnd;
}

static void PositionOverlay(HWND overlay, HWND roblox)
{
    if (!overlay || !roblox)
        return;
    RECT rc{};
    GetClientRect(roblox, &rc);
    POINT tl{rc.left, rc.top};
    ClientToScreen(roblox, &tl);
    const int w = rc.right - rc.left;
    const int h = rc.bottom - rc.top;
    SetWindowPos(overlay, HWND_TOPMOST, tl.x, tl.y, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

static void SetClickThrough(HWND hwnd, bool clickThrough)
{
    LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if (clickThrough)
        ex |= WS_EX_TRANSPARENT | WS_EX_NOACTIVATE;
    else
        ex &= ~(WS_EX_TRANSPARENT | WS_EX_NOACTIVATE);
    SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex);
}

static void WriteSelftest(const GameState& g, const Process& proc)
{
    wchar_t local[MAX_PATH]{};
    GetEnvironmentVariableW(L"LOCALAPPDATA", local, MAX_PATH);
    std::filesystem::path p = std::filesystem::path(local) / L"Forma" / L"external-selftest.txt";
    std::error_code ec;
    std::filesystem::create_directories(p.parent_path(), ec);
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    if (!out)
        return;
    out << "pid=" << proc.pid << "\n";
    out << "base=0x" << std::hex << proc.base << std::dec << "\n";
    out << "datamodel=0x" << std::hex << g.dataModel << std::dec << "\n";
    out << "workspace=0x" << std::hex << g.workspace << std::dec << "\n";
    out << "camera=0x" << std::hex << g.camera << std::dec << "\n";
    out << "visualengine=0x" << std::hex << g.visualEngine << std::dec << "\n";
    out << "placeId=" << g.placeId << " gameId=" << g.gameId << "\n";
    out << "width=" << g.width << " height=" << g.height << " fov=" << g.cameraFov << "\n";
    out << "local=" << g.local.name << " display=" << g.local.displayName << " pos=" << g.local.pos.x << "," << g.local.pos.y << "," << g.local.pos.z << "\n";
    out << "players=" << g.entities.size() << "\n";
    for (const PlayerEntity& e : g.entities)
    {
        Vec2 s{};
        const bool onScreen = g.worldToScreen(e.headPos, s);
        out << "  " << e.name << " local=" << (e.isLocal ? 1 : 0) << " valid=" << (e.valid ? 1 : 0) << " hp=" << e.health << "/" << e.maxHealth
            << " pos=" << e.pos.x << "," << e.pos.y << "," << e.pos.z << " screen=" << (onScreen ? 1 : 0) << " sx=" << s.x << " sy=" << s.y << "\n";
    }
    out << "viewmatrix=";
    for (int i = 0; i < 16; ++i)
        out << g.viewMatrix[i] << (i == 15 ? "" : ",");
    out << "\n";
    out << "inventory=" << g.inventory.size() << "\n";
}

// ---------------------------------------------------------------------------
// Main loop
// ---------------------------------------------------------------------------
static void RunOverlay()
{
    Overlay overlay;
    if (!overlay.createWindow() || !overlay.createDevice())
    {
        g_status = "Overlay init failed";
        return;
    }
    overlay.initImGui();
    Process proc;
    HWND roblox = nullptr;
    auto lastFrame = std::chrono::steady_clock::now();
    int frames = 0;
    float fpsAccum = 0.f;
    auto lastFps = lastFrame;

    while (g_running.load())
    {
        MSG msg{};
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        // Menu toggle
        if (KeyPressed(g_settings.menuKey))
        {
            const bool open = !g_menuOpen.load();
            g_menuOpen.store(open);
            SetClickThrough(overlay.hwnd, !open);
            if (!open && roblox && IsWindow(roblox))
                SetForegroundWindow(roblox);
        }
        if (KeyPressed(g_settings.unloadKey))
        {
            g_running.store(false);
            break;
        }

        if (!proc.handle || !proc.alive())
        {
            g_attached.store(false);
            if (proc.attach())
            {
                g_status = "Attached";
                g_attached.store(true);
            }
            else
            {
                g_status = "Waiting for Roblox...";
            }
        }
        if (!roblox || !IsWindow(roblox))
            roblox = FindRobloxWindow(proc.pid);
        if (roblox)
            PositionOverlay(overlay.hwnd, roblox);

        GameState snapshot;
        if (proc.handle && proc.alive())
        {
            std::lock_guard<std::mutex> lock(g_gameMutex);
            RefreshGame(proc, g_game);
            ApplyWorldWrites(proc, g_game);
            ApplyCharacterWrites(proc, g_game);
            RunAutomation(proc, g_game);
            RunAimbot(proc, g_game, overlay.hwnd);
            snapshot = g_game;
            if (g_selftest.load() && !g_selftestDone.load())
            {
                WriteSelftest(g_game, proc);
                g_selftestDone.store(true);
            }
        }

        // Macro recording
        if (g_settings.macroRecording)
        {
            static bool prevKeys[256]{};
            static bool prevMouse = false;
            const auto now = std::chrono::steady_clock::now();
            const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now - g_rt.lastMacro).count();
            std::lock_guard<std::mutex> lock(g_macroMutex);
            for (int vk = 1; vk < 256; ++vk)
            {
                if (vk == g_settings.menuKey || vk == g_settings.unloadKey)
                    continue;
                const bool down = KeyDown(vk);
                if (down != prevKeys[vk])
                {
                    prevKeys[vk] = down;
                    g_macro.push_back({true, static_cast<WORD>(vk), down, 0, 0, static_cast<uint64_t>(ms)});
                }
            }
            const bool mouse = KeyDown(VK_LBUTTON);
            if (mouse != prevMouse)
            {
                prevMouse = mouse;
                g_macro.push_back({false, 0, mouse, 0, 0, static_cast<uint64_t>(ms)});
            }
        }

        // Resize overlay to Roblox client size
        if (roblox)
        {
            RECT rc{};
            GetClientRect(roblox, &rc);
            overlay.resize(rc.right - rc.left, rc.bottom - rc.top);
        }
        if (overlay.width > 0 && overlay.height > 0)
            overlay.render(snapshot);

        ++frames;
        const auto now = std::chrono::steady_clock::now();
        const float elapsed = std::chrono::duration<float>(now - lastFps).count();
        if (elapsed >= 0.5f)
        {
            g_fps.store(frames / elapsed);
            frames = 0;
            lastFps = now;
        }
        g_frameCount.store(g_frameCount.load() + 1);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    overlay.destroy();
    proc.detach();
}

static void RunSelftest()
{
    Process proc;
    if (!proc.attach())
    {
        wchar_t local[MAX_PATH]{};
        GetEnvironmentVariableW(L"LOCALAPPDATA", local, MAX_PATH);
        std::filesystem::path p = std::filesystem::path(local) / L"Forma" / L"external-selftest.txt";
        std::error_code ec;
        std::filesystem::create_directories(p.parent_path(), ec);
        std::ofstream out(p, std::ios::binary | std::ios::trunc);
        const DWORD pid = Process::FindPid(L"RobloxPlayerBeta.exe");
        HANDLE h = pid ? OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION | PROCESS_QUERY_INFORMATION, FALSE, pid) : nullptr;
        const uintptr_t b = (h && pid) ? Process::FindModuleBase(pid, L"RobloxPlayerBeta.exe") : 0;
        const DWORD err = GetLastError();
        if (h)
            CloseHandle(h);
        out << "attach=failed pid=" << pid << " handle=" << (h ? 1 : 0) << " base=0x" << std::hex << b << std::dec << " err=" << err << "\n";
        return;
    }
    GameState g;
    for (int i = 0; i < 40; ++i)
    {
        RefreshGame(proc, g);
        if (g.valid && g.localPlayer && g.local.valid)
            break;
        std::this_thread::sleep_for(std::chrono::milliseconds(250));
    }
    WriteSelftest(g, proc);
    proc.detach();
}
} // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    LoadConfig();
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    for (int i = 1; i < argc; ++i)
    {
        if (wcscmp(argv[i], L"--selftest") == 0)
        {
            RunSelftest();
            LocalFree(argv);
            return 0;
        }
    }
    LocalFree(argv);
    RunOverlay();
    return 0;
}
