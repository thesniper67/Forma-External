// Forma External v1.4.2 - real external overlay for Roblox 0.751.0.7511608.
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
#include <iterator>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "mem.hpp"
#include "bridge.hpp"
#include "lua_agent.hpp"

using json = nlohmann::json;
using namespace ext;

inline constexpr const char* kVersion = "1.4.2";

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
    bool espArmor = false;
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
    bool espChams = false;
    bool espSoundEsp = false;
    bool espFootstepEsp = false;
    bool espProjectileEsp = false;
    bool espItemEsp = false;
    bool espNpcEsp = false;
    bool espBossEsp = false;
    bool espNoFlash = false;
    bool espMapReveal = false;
    bool espSpectate = false;
    int spectateIndex = 0;
    float espMaxDistance = 2000.f;
    float espFovValue = 90.f;
    float espZoomValue = 1000.f;
    float espFreecamSpeed = 60.f;

    // Combat
    bool aimbot = false;
    bool aimbotTeamCheck = true;
    bool aimbotSticky = false;
    bool aimbotVisibility = false;
    bool aimbotPrediction = false;
    float aimbotPredictionFactor = 1.f;
    bool projectileAim = false;
    float projectileSpeed = 300.f;
    float aimbotFov = 150.f;
    float aimbotSmoothing = 5.f;
    int aimbotBone = 0;
    bool triggerbot = false;
    float triggerbotDelay = 60.f;
    bool aimAssist = false;
    float aimAssistStrength = 0.25f;
    bool rapidFire = false;
    float rapidFireDelay = 100.f;
    bool autoReload = false;
    bool autoHeal = false;
    bool autoPotion = false;
    int autoPotionVk = 'E';
    float autoPotionThreshold = 50.f;
    bool instantRespawn = false;
    bool silentAim = false;
    float silentRange = 500.f;
    bool hitboxExpander = false;
    float hitboxSize = 10.f;
    bool meleeReach = false;
    float meleeReachValue = 20.f;
    bool killAura = false;
    float killAuraRange = 20.f;
    bool autoBlock = false;
    bool autoParry = false;
    bool autoDodge = false;
    bool noRecoil = false;
    bool autoEquipBest = false;

    // Movement
    bool walkspeed = false;
    float walkspeedValue = 16.f;
    bool jumpPower = false;
    float jumpPowerValue = 50.f;
    bool highJump = false;
    float highJumpValue = 150.f;
    bool moonJump = false;
    float moonJumpGravity = 30.f;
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
    bool ladderSpeed = false;
    float ladderSpeedValue = 60.f;
    bool desync = false;
    float desyncDelay = 100.f;
    bool antiKick = false;
    float teleportOffset = 4.f;

    // Automation
    bool autoClicker = false;
    float autoClickerDelay = 100.f;
    bool antiAfk = false;
    bool autoPressKey = false;
    int autoPressVk = 'E';
    float autoPressDelay = 1000.f;
    bool macroRecording = false;
    bool macroPlaying = false;
    bool autoFarm = false;
    float farmRange = 150.f;
    float farmSpeed = 40.f;
    bool autoCollect = false;
    float collectRange = 120.f;
    bool itemMagnet = false;
    float magnetRange = 30.f;
    bool autoInteract = false;
    float interactRange = 15.f;
    bool autoQuest = false;
    bool autoClaim = false;
    bool autoBuy = false;
    bool autoUpgrade = false;
    bool autoRoll = false;
    bool autoHatch = false;
    bool autoRebirth = false;
    bool autoSell = false;
    bool autoTrade = false;
    bool autoParkour = false;
    bool emoteSpam = false;
    std::string emoteName = "wave";

    // State / economy
    bool godMode = false;
    bool statEditor = false;
    float statValue = 999999.f;
    bool nameSpoof = false;
    std::string spoofName;
    bool skinChanger = false;
    int skinR = 255, skinG = 0, skinB = 255;
    bool remoteSpy = false;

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

    // Overlay extras
    bool espSnaplines = false;
    bool espBoxFill = false;
    bool espCornerBox = false;
    bool espTargetHighlight = true;
    bool showFovCircle = true;
    bool showCrosshair = false;
    bool showWatermark = true;
    bool hideUnfocused = false;
    bool streamProof = false;
    bool darkTheme = true;
    bool showNotifications = true;

    // Keybinds
    int menuKey = VK_RCONTROL;
    int unloadKey = VK_END;
    int aimbotKey = VK_XBUTTON2;
    int triggerbotKey = VK_XBUTTON1;
    int flyKey = 'F';
    int espKey = 0;
    int silentKey = 0;
    int killAuraKey = 0;
    int farmKey = 0;
    int teleportKey = 0;
};

Settings g_settings;
std::mutex g_settingsMutex;
std::atomic<bool> g_running{true};
std::atomic<bool> g_menuOpen{false};
std::atomic<bool> g_attached{false};
std::atomic<DWORD> g_attachedPid{0};
std::atomic<int> g_frameCount{0};
std::atomic<float> g_fps{0.f};
std::atomic<float> g_ping{0.f};
bool g_lastDarkTheme = false;
bool g_lastStreamProof = false;
bool g_overlayHidden = false;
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
    Vec3 velocity{};
    float health = 0.f;
    float maxHealth = 100.f;
    float armor = 0.f;
    float maxArmor = 0.f;
    bool isLocal = false;
    bool valid = false;
    float teamColor[3]{1.f, 1.f, 1.f};
    bool hasTeamColor = false;
    std::vector<Bone> bones;
};

struct WorldMarker
{
    std::string name;
    Vec3 pos{};
    float health = 0.f;
    float maxHealth = 0.f;
    bool boss = false;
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
    std::vector<WorldMarker> items;
    std::vector<WorldMarker> npcs;
    std::vector<WorldMarker> bosses;
    std::vector<WorldMarker> projectiles;
    std::vector<WorldMarker> sounds;
    std::vector<uintptr_t> flashParts;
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

static bool NameContainsAny(const std::string& name, const char* const* keys, size_t count)
{
    for (size_t i = 0; i < count; ++i)
    {
        if (name.find(keys[i]) != std::string::npos)
            return true;
    }
    return false;
}

static std::string ToLower(std::string s)
{
    for (char& c : s)
        c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
    return s;
}

static void ScanWorld(const Process& proc, GameState& g)
{
    g.items.clear();
    g.npcs.clear();
    g.bosses.clear();
    g.projectiles.clear();
    g.sounds.clear();
    g.flashParts.clear();
    if (!g.workspace)
        return;
    static const char* const itemKeys[] = {"coin", "cash", "gem", "diamond", "item", "drop", "pickup", "collectible",
                                           "egg", "fruit", "chest", "crate", "money", "seed", "ore", "wood", "stone",
                                           "crystal", "star", "token", "orb", "shard", "apple", "banana", "berry",
                                           "gold", "bag", "loot", "prize"};
    static const char* const projKeys[] = {"projectile", "bullet", "arrow", "fireball", "rocket", "missile", "grenade",
                                           "bomb", "snowball", "knife", "dart", "ball", "shot"};
    static const char* const flashKeys[] = {"flash", "smoke", "explosion", "fire", "spark", "muzzle"};
    std::vector<uintptr_t> top;
    if (!proc.readChildren(g.workspace, top))
        return;
    std::unordered_map<uintptr_t, bool> playerChars;
    for (const PlayerEntity& e : g.entities)
    {
        if (e.character)
            playerChars[e.character] = true;
    }
    int visited = 0;
    for (uintptr_t child : top)
    {
        if (++visited > 600)
            break;
        std::string cls, name;
        if (!proc.readClassName(child, cls) || !proc.readInstanceName(child, name))
            continue;
        const std::string lname = ToLower(name);
        if (cls == "Model")
        {
            if (playerChars.count(child) || (!g_settings.espNpcEsp && !g_settings.espBossEsp))
                continue;
            uintptr_t hum = proc.findChild(child, "Humanoid");
            if (hum)
            {
                WorldMarker m;
                m.name = name;
                uintptr_t root = 0;
                proc.read(hum + Offsets::Humanoid::HumanoidRootPart, root);
                if (!root)
                    root = proc.findChild(child, "Part", "HumanoidRootPart");
                if (root && proc.readPrimitivePosition(root, m.pos))
                {
                    proc.read(hum + Offsets::Humanoid::Health, m.health);
                    proc.read(hum + Offsets::Humanoid::MaxHealth, m.maxHealth);
                    m.boss = lname.find("boss") != std::string::npos || m.maxHealth >= 500.f;
                    if (m.boss)
                        g.bosses.push_back(m);
                    g.npcs.push_back(m);
                }
            }
            continue;
        }
        if (cls == "Sound")
        {
            if (!g_settings.espSoundEsp && !g_settings.espFootstepEsp)
                continue;
            bool playing = false;
            proc.read(child + Offsets::Sound::IsPlaying, playing);
            if (!playing)
                continue;
            std::string id;
            proc.readSsoString(child + Offsets::Sound::SoundId, id);
            uintptr_t parent = 0;
            proc.read(child + Offsets::Instance::Parent, parent);
            WorldMarker m;
            m.name = name + " " + id;
            if (parent && proc.readPrimitivePosition(parent, m.pos))
                g.sounds.push_back(m);
            continue;
        }
        if (cls == "Part" || cls == "MeshPart" || cls == "WedgePart" || cls == "SpawnLocation" || cls == "UnionOperation")
        {
            if (!g_settings.espItemEsp && !g_settings.espProjectileEsp && !g_settings.espNoFlash)
                continue;
            Vec3 pos{};
            if (!proc.readPrimitivePosition(child, pos))
                continue;
            if (g_settings.espItemEsp && NameContainsAny(lname, itemKeys, sizeof(itemKeys) / sizeof(itemKeys[0])))
            {
                WorldMarker m;
                m.name = name;
                m.pos = pos;
                g.items.push_back(m);
            }
            if (g_settings.espProjectileEsp && NameContainsAny(lname, projKeys, sizeof(projKeys) / sizeof(projKeys[0])))
            {
                Vec3 vel{};
                uintptr_t prim = 0;
                if (proc.read(child + Offsets::BasePart::Primitive, prim) && prim &&
                    proc.read(prim + Offsets::Primitive::AssemblyLinearVelocity, vel) && vel.length() > 25.f)
                {
                    WorldMarker m;
                    m.name = name;
                    m.pos = pos;
                    g.projectiles.push_back(m);
                }
            }
            if (g_settings.espNoFlash && NameContainsAny(lname, flashKeys, sizeof(flashKeys) / sizeof(flashKeys[0])))
                g.flashParts.push_back(child);
        }
    }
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
    struct PlayerCacheEntry
    {
        uintptr_t character = 0, humanoid = 0, hrp = 0, head = 0;
        std::string name, displayName;
        std::chrono::steady_clock::time_point resolved{};
    };
    static std::unordered_map<uintptr_t, PlayerCacheEntry> playerCache;
    const auto cacheNow = std::chrono::steady_clock::now();
    for (uintptr_t p : playerInstances)
    {
        PlayerCacheEntry* ce = nullptr;
        auto cacheIt = playerCache.find(p);
        if (cacheIt != playerCache.end())
            ce = &cacheIt->second;
        uintptr_t model = 0;
        const bool haveModel = proc.read(p + Offsets::Player::ModelInstance, model);
        const bool cacheFresh = ce && std::chrono::duration_cast<std::chrono::milliseconds>(cacheNow - ce->resolved).count() < 3000;
        if (!cacheFresh || !haveModel || model != ce->character || (ce->character && !ce->humanoid))
        {
            std::string cls;
            if (!proc.readClassName(p, cls) || cls != "Player")
                continue;
            PlayerCacheEntry fresh;
            proc.readInstanceName(p, fresh.name);
            if (!ReadDisplayName(proc, p, fresh.displayName))
                fresh.displayName = fresh.name;
            fresh.character = model;
            if (fresh.character)
            {
                fresh.humanoid = proc.findChild(fresh.character, "Humanoid");
                fresh.hrp = proc.findChild(fresh.character, "Part", "HumanoidRootPart");
                fresh.head = proc.findChild(fresh.character, "Part", "Head");
            }
            fresh.resolved = cacheNow;
            ce = &playerCache[p];
            *ce = std::move(fresh);
        }

        PlayerEntity e;
        e.player = p;
        e.isLocal = (p == g.localPlayer);
        e.name = ce->name;
        e.displayName = ce->displayName;
        e.character = ce->character;
        e.humanoid = ce->humanoid;
        e.hrp = ce->hrp;
        e.head = ce->head;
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
        if (e.humanoid)
        {
            if (!proc.read(e.humanoid + Offsets::Humanoid::Health, e.health) ||
                !proc.read(e.humanoid + Offsets::Humanoid::MaxHealth, e.maxHealth))
            {
                ce->resolved = {};
            }
        }
        if (e.hrp && proc.readPrimitivePosition(e.hrp, e.pos))
        {
            e.valid = true;
            if (g_settings.aimbotPrediction || g_settings.projectileAim)
            {
                uintptr_t prim = 0;
                if (proc.read(e.hrp + Offsets::BasePart::Primitive, prim) && prim)
                    proc.read(prim + Offsets::Primitive::AssemblyLinearVelocity, e.velocity);
            }
            if (g_settings.espArmor && e.character)
            {
                for (const char* armorName : {"Armor", "Shield", "Defense", "Mana"})
                {
                    uintptr_t armorInst = proc.findChild(e.character, armorName);
                    if (armorInst)
                    {
                        float v = 0.f;
                        if (proc.read(armorInst + Offsets::Value::Value, v))
                        {
                            e.armor = v;
                            e.maxArmor = 100.f;
                            break;
                        }
                    }
                }
            }
            if (e.head && proc.readPrimitivePosition(e.head, e.headPos))
            {
            }
            else
            {
                e.headPos = {e.pos.x, e.pos.y + 1.5f, e.pos.z};
            }
            if (g_settings.espSkeleton && e.character)
            {
                static std::unordered_map<uintptr_t, std::pair<std::chrono::steady_clock::time_point, std::vector<Bone>>> boneCache;
                const auto now = std::chrono::steady_clock::now();
                auto it = boneCache.find(e.character);
                if (it != boneCache.end() &&
                    std::chrono::duration_cast<std::chrono::milliseconds>(now - it->second.first).count() < 250)
                {
                    e.bones = it->second.second;
                }
                else
                {
                    ReadBones(proc, e.character, e);
                    boneCache[e.character] = {now, e.bones};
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

    if (g_settings.espItemEsp || g_settings.espNpcEsp || g_settings.espBossEsp || g_settings.espProjectileEsp ||
        g_settings.espSoundEsp || g_settings.espFootstepEsp || g_settings.espNoFlash)
    {
        static auto lastScan = std::chrono::steady_clock::now();
        const auto now = std::chrono::steady_clock::now();
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastScan).count();
        if (ms >= 250)
        {
            lastScan = now;
            ScanWorld(proc, g);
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
    std::chrono::steady_clock::time_point lastBridgeSync{};
    std::chrono::steady_clock::time_point lastPotion{};
    std::chrono::steady_clock::time_point lastBlock{};
    std::chrono::steady_clock::time_point lastTeleport{};
    std::string lastBridgeConfig;
    bool agentInstalled = false;
    bool bridgeOk = false;
    std::string bridgeStatus = "module bridge: waiting";
    std::string pendingAction;
    std::string chatMessage;
    std::string adminCommand;
    std::string scriptBox;
    std::string scriptResult;
    std::string lastOutput;
    std::vector<uintptr_t> chamsParts;
    float chamsSavedColor[3]{};
    bool chamsActive = false;
    bool xrayActive = false;
    bool mapRevealActive = false;
    bool moonJumpActive = false;
    float savedGravity = 196.2f;
    bool spectateActive = false;
    bool blockHeld = false;
    DWORD bridgePid = 0;
    Vec3 tpDest{};
};

Runtime g_rt;

static void ApplyWorldWrites(const Process& proc, const GameState& g)
{
    if (!g.valid)
        return;
    // Fullbright / no fog / map reveal
    if (g.lighting)
    {
        if (g_settings.espFullbright || g_settings.espMapReveal)
        {
            const float brightness = g_settings.espMapReveal ? 3.f : 2.f;
            const float clock = 14.f;
            const float white[3]{1.f, 1.f, 1.f};
            proc.write(g.lighting + Offsets::Lighting::Brightness, brightness);
            proc.write(g.lighting + Offsets::Lighting::ClockTime, clock);
            proc.write(g.lighting + Offsets::Lighting::Ambient, white, sizeof(white));
            proc.write(g.lighting + Offsets::Lighting::OutdoorAmbient, white, sizeof(white));
        }
        if (g_settings.espNoFog || g_settings.espMapReveal)
        {
            const float fogEnd = 1e6f;
            const float fogStart = 0.f;
            proc.write(g.lighting + Offsets::Lighting::FogEnd, fogEnd);
            proc.write(g.lighting + Offsets::Lighting::FogStart, fogStart);
        }
        if (g_settings.espMapReveal)
        {
            const bool shadows = false;
            proc.write(g.lighting + Offsets::Lighting::GlobalShadows, shadows);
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
    if (g.world)
    {
        if (g_settings.moonJump)
        {
            if (!g_rt.moonJumpActive)
            {
                g_rt.moonJumpActive = true;
                proc.read(g.world + Offsets::World::Gravity, g_rt.savedGravity);
            }
            proc.write(g.world + Offsets::World::Gravity, g_settings.moonJumpGravity);
        }
        else if (g_rt.moonJumpActive)
        {
            g_rt.moonJumpActive = false;
            proc.write(g.world + Offsets::World::Gravity, g_rt.savedGravity);
        }
        if (g_settings.gravity)
            proc.write(g.world + Offsets::World::Gravity, g_settings.gravityValue);
    }
    if (g.taskScheduler && g_settings.slowMotion)
        proc.write(g.taskScheduler + Offsets::TaskScheduler::MaxFPS, g_settings.slowMotionFps);

    // Chams: paint enemy character parts and restore when off.
    static auto lastPartWrite = std::chrono::steady_clock::now();
    const auto partNow = std::chrono::steady_clock::now();
    const bool partTick = std::chrono::duration_cast<std::chrono::milliseconds>(partNow - lastPartWrite).count() >= 250;
    if (partTick)
        lastPartWrite = partNow;
    if (g_settings.espChams && partTick)
    {
        for (const PlayerEntity& e : g.entities)
        {
            if (!e.valid || e.isLocal || !e.character)
                continue;
            std::vector<uintptr_t> parts;
            if (!proc.readChildren(e.character, parts))
                continue;
            for (uintptr_t part : parts)
            {
                std::string cls;
                if (!proc.readClassName(part, cls) || cls.find("Part") == std::string::npos)
                    continue;
                float color[3]{1.f, 0.1f, 1.f};
                proc.write(part + Offsets::BasePart::Color3, color, sizeof(color));
                const float reflectance = 0.6f;
                proc.write(part + Offsets::BasePart::Reflectance, reflectance);
            }
        }
        g_rt.chamsActive = true;
    }
    else if (g_rt.chamsActive)
    {
        g_rt.chamsActive = false;
        for (const PlayerEntity& e : g.entities)
        {
            if (!e.valid || e.isLocal || !e.character)
                continue;
            std::vector<uintptr_t> parts;
            if (!proc.readChildren(e.character, parts))
                continue;
            for (uintptr_t part : parts)
            {
                std::string cls;
                if (!proc.readClassName(part, cls) || cls.find("Part") == std::string::npos)
                    continue;
                const float reflectance = 0.f;
                proc.write(part + Offsets::BasePart::Reflectance, reflectance);
            }
        }
    }

    // X-ray: make the local character translucent so the camera sees through it.
    if (g.local.character && partTick)
    {
        if (g_settings.espXray && !g_rt.xrayActive)
        {
            g_rt.xrayActive = true;
            std::vector<uintptr_t> parts;
            if (proc.readChildren(g.local.character, parts))
            {
                for (uintptr_t part : parts)
                {
                    std::string cls;
                    if (!proc.readClassName(part, cls) || cls.find("Part") == std::string::npos)
                        continue;
                    const float t = 0.6f;
                    proc.write(part + Offsets::BasePart::LocalTransparencyModifier, t);
                }
            }
        }
        else if (!g_settings.espXray && g_rt.xrayActive)
        {
            g_rt.xrayActive = false;
            std::vector<uintptr_t> parts;
            if (proc.readChildren(g.local.character, parts))
            {
                for (uintptr_t part : parts)
                {
                    std::string cls;
                    if (!proc.readClassName(part, cls) || cls.find("Part") == std::string::npos)
                        continue;
                    const float t = 0.f;
                    proc.write(part + Offsets::BasePart::LocalTransparencyModifier, t);
                }
            }
        }
    }

    // No flash / smoke: hide matching parts.
    if (g_settings.espNoFlash && partTick)
    {
        for (uintptr_t part : g.flashParts)
        {
            const float t = 1.f;
            proc.write(part + Offsets::BasePart::Transparency, t);
        }
    }

    // Spectate: drive the camera behind the selected player.
    if (g_settings.espSpectate && g.camera)
    {
        const PlayerEntity* target = nullptr;
        int index = 0;
        for (const PlayerEntity& e : g.entities)
        {
            if (!e.valid || e.isLocal)
                continue;
            if (index == g_settings.spectateIndex)
            {
                target = &e;
                break;
            }
            ++index;
        }
        if (target)
        {
            const Vec3 camPos{target->pos.x, target->pos.y + 6.f, target->pos.z + 12.f};
            Vec3 look{target->pos.x - camPos.x, target->pos.y + 1.f - camPos.y, target->pos.z - camPos.z};
            const float len = look.length();
            if (len > 0.001f)
            {
                look = look * (1.f / len);
                const Vec3 up{0.f, 1.f, 0.f};
                Vec3 right{up.y * look.z - up.z * look.y, up.z * look.x - up.x * look.z, up.x * look.y - up.y * look.x};
                const float rlen = right.length();
                if (rlen > 0.001f)
                {
                    right = right * (1.f / rlen);
                    const Vec3 trueUp{look.y * right.z - look.z * right.y, look.z * right.x - look.x * right.z,
                                      look.x * right.y - look.y * right.x};
                    float cf[12]{};
                    cf[0] = right.x; cf[1] = trueUp.x; cf[2] = -look.x;
                    cf[3] = right.y; cf[4] = trueUp.y; cf[5] = -look.y;
                    cf[6] = right.z; cf[7] = trueUp.z; cf[8] = -look.z;
                    cf[9] = camPos.x; cf[10] = camPos.y; cf[11] = camPos.z;
                    const int camType = 6; // Scriptable
                    proc.write(g.camera + Offsets::Camera::CameraType, camType);
                    proc.write(g.camera + Offsets::Camera::CFrame, cf, sizeof(cf));
                    g_rt.spectateActive = true;
                }
            }
        }
    }
    else if (g_rt.spectateActive && g.camera)
    {
        g_rt.spectateActive = false;
        const int camType = 5; // Custom
        proc.write(g.camera + Offsets::Camera::CameraType, camType);
    }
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
    if (g_settings.highJump)
    {
        const bool useJumpPower = true;
        proc.write(hum + Offsets::Humanoid::UseJumpPower, useJumpPower);
        proc.write(hum + Offsets::Humanoid::JumpPower, g_settings.highJumpValue);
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
            const Vec3 spinPos{cf[9], cf[10], cf[11]};
            proc.writePrimitivePosition(hrp, spinPos);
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
            proc.writePrimitivePosition(hrp, pos);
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

    // Teleport actions (one-shot, set by the menu buttons).
    if (g_rt.pendingAction.rfind("tp_", 0) == 0 && g_rt.pendingAction != "tp_pos")
    {
        const std::string action = g_rt.pendingAction;
        g_rt.pendingAction.clear();
        Vec3 dest{};
        bool haveDest = false;
        if (action == "tp_waypoint" && !g_rt.waypointPositions.empty())
        {
            dest = g_rt.waypointPositions.front();
            haveDest = true;
        }
        else if (action == "tp_player")
        {
            int index = 0;
            for (const PlayerEntity& e : g.entities)
            {
                if (!e.valid || e.isLocal)
                    continue;
                if (index == g_settings.spectateIndex)
                {
                    dest = {e.pos.x, e.pos.y + g_settings.teleportOffset, e.pos.z};
                    haveDest = true;
                    break;
                }
                ++index;
            }
        }
        else if (action == "tp_cursor" && g.camera)
        {
            float cf[12]{};
            if (proc.read(g.camera + Offsets::Camera::CFrame, cf, sizeof(cf)))
            {
                const Vec3 forward{-cf[2], -cf[5], -cf[8]};
                const float dist = 50.f;
                dest = {cf[9] + forward.x * dist, cf[10] + forward.y * dist, cf[11] + forward.z * dist};
                haveDest = true;
            }
        }
        if (haveDest)
        {
            g_rt.tpDest = dest;
            g_rt.pendingAction = "tp_pos";
            g_rt.lastTeleport = std::chrono::steady_clock::now();
        }
    }

    // Auto block / parry / dodge (input driven).
    const auto now = std::chrono::steady_clock::now();
    auto msSince = [&](const std::chrono::steady_clock::time_point& t) {
        return std::chrono::duration_cast<std::chrono::milliseconds>(now - t).count();
    };
    float nearestEnemy = 1e9f;
    for (const PlayerEntity& e : g.entities)
    {
        if (!e.valid || e.isLocal || e.health <= 0.f)
            continue;
        const float d = (e.pos - g.local.pos).length();
        if (d < nearestEnemy)
            nearestEnemy = d;
    }
    if (g_settings.autoBlock)
    {
        if (nearestEnemy < 15.f && !g_rt.blockHeld)
        {
            SendKey('F', true);
            g_rt.blockHeld = true;
        }
        else if (nearestEnemy >= 15.f && g_rt.blockHeld)
        {
            SendKey('F', false);
            g_rt.blockHeld = false;
        }
    }
    else if (g_rt.blockHeld)
    {
        SendKey('F', false);
        g_rt.blockHeld = false;
    }
    if (g_settings.autoParry && nearestEnemy < 8.f && msSince(g_rt.lastBlock) >= 300)
    {
        g_rt.lastBlock = now;
        SendKey('F', true);
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        SendKey('F', false);
    }
    if (g_settings.autoDodge && nearestEnemy < 12.f && msSince(g_rt.lastBlock) >= 500)
    {
        g_rt.lastBlock = now;
        SendKey(VK_SPACE, true);
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        SendKey(VK_SPACE, false);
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
        const bool hurt = g.local.maxHealth <= 0.f || g.local.health < g.local.maxHealth * 0.9f;
        if (hurt)
        {
            g_rt.lastHeal = now;
            SendKey('Q', true);
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            SendKey('Q', false);
        }
    }
    if (g_settings.autoPotion && msSince(g_rt.lastPotion) >= 400)
    {
        const bool hurt = g.local.maxHealth > 0.f && g.local.health < g.local.maxHealth * (g_settings.autoPotionThreshold / 100.f);
        if (hurt)
        {
            g_rt.lastPotion = now;
            const WORD vk = static_cast<WORD>(g_settings.autoPotionVk);
            SendKey(vk, true);
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            SendKey(vk, false);
        }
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
    const bool assistActive = g_settings.aimAssist && KeyDown(VK_LBUTTON);
    const bool triggerActive = g_settings.triggerbot && KeyDown(g_settings.triggerbotKey);
    if (!aimActive && !assistActive && !triggerActive)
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
        Vec3 target = g_settings.aimbotBone == 0 ? e.headPos : e.pos;
        if (g_settings.aimbotPrediction || g_settings.projectileAim)
        {
            const float dist = (target - g.local.pos).length();
            const float speed = g_settings.projectileAim ? std::max(1.f, g_settings.projectileSpeed) : 1000.f;
            const float lead = (dist / speed) * g_settings.aimbotPredictionFactor;
            target = target + e.velocity * lead;
        }
        Vec2 screen{};
        if (!g.worldToScreen(target, screen))
            continue;
        if (g_settings.aimbotVisibility)
        {
            if (screen.x < 0.f || screen.x > g.width || screen.y < 0.f || screen.y > g.height)
                continue;
        }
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
    if (aimActive || assistActive)
    {
        POINT origin{};
        if (GetCursorPos(&origin))
        {
            POINT clientOrigin{0, 0};
            if (overlay)
                ClientToScreen(overlay, &clientOrigin);
            const float targetX = static_cast<float>(clientOrigin.x) + bestScreen.x;
            const float targetY = static_cast<float>(clientOrigin.y) + bestScreen.y;
            float smooth = std::max(1.f, g_settings.aimbotSmoothing);
            if (!aimActive && assistActive)
                smooth = std::max(1.f, 1.f / std::clamp(g_settings.aimAssistStrength, 0.02f, 1.f));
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
// Module bridge (Lua agent)
// ---------------------------------------------------------------------------
static std::string LuaEscape(const std::string& s)
{
    std::string out;
    out.reserve(s.size() + 8);
    for (char c : s)
    {
        if (c == '\\' || c == '"')
            out.push_back('\\');
        if (c == '\n')
        {
            out += "\\n";
            continue;
        }
        out.push_back(c);
    }
    return out;
}

static std::string BuildLuaConfig()
{
    const Settings& s = g_settings;
    auto b = [](bool v) { return v ? "true" : "false"; };
    std::string c = "{";
    c += "silentAim=" + std::string(b(s.silentAim)) + ",";
    c += "silentRange=" + std::to_string(s.silentRange) + ",";
    c += "hitboxExpander=" + std::string(b(s.hitboxExpander)) + ",";
    c += "hitboxSize=" + std::to_string(s.hitboxSize) + ",";
    c += "meleeReach=" + std::string(b(s.meleeReach)) + ",";
    c += "meleeReachValue=" + std::to_string(s.meleeReachValue) + ",";
    c += "killAura=" + std::string(b(s.killAura)) + ",";
    c += "killAuraRange=" + std::to_string(s.killAuraRange) + ",";
    c += "autoEquipBest=" + std::string(b(s.autoEquipBest)) + ",";
    c += "noRecoil=" + std::string(b(s.noRecoil)) + ",";
    c += "ladderSpeed=" + std::string(b(s.ladderSpeed)) + ",";
    c += "ladderSpeedValue=" + std::to_string(s.ladderSpeedValue) + ",";
    c += "desync=" + std::string(b(s.desync)) + ",";
    c += "desyncDelay=" + std::to_string(s.desyncDelay) + ",";
    c += "antiKick=" + std::string(b(s.antiKick)) + ",";
    c += "autoFarm=" + std::string(b(s.autoFarm)) + ",";
    c += "farmRange=" + std::to_string(s.farmRange) + ",";
    c += "farmSpeed=" + std::to_string(s.farmSpeed) + ",";
    c += "autoCollect=" + std::string(b(s.autoCollect)) + ",";
    c += "collectRange=" + std::to_string(s.collectRange) + ",";
    c += "itemMagnet=" + std::string(b(s.itemMagnet)) + ",";
    c += "magnetRange=" + std::to_string(s.magnetRange) + ",";
    c += "autoInteract=" + std::string(b(s.autoInteract)) + ",";
    c += "interactRange=" + std::to_string(s.interactRange) + ",";
    c += "autoQuest=" + std::string(b(s.autoQuest)) + ",";
    c += "autoClaim=" + std::string(b(s.autoClaim)) + ",";
    c += "autoBuy=" + std::string(b(s.autoBuy)) + ",";
    c += "autoUpgrade=" + std::string(b(s.autoUpgrade)) + ",";
    c += "autoRoll=" + std::string(b(s.autoRoll)) + ",";
    c += "autoHatch=" + std::string(b(s.autoHatch)) + ",";
    c += "autoRebirth=" + std::string(b(s.autoRebirth)) + ",";
    c += "autoSell=" + std::string(b(s.autoSell)) + ",";
    c += "autoTrade=" + std::string(b(s.autoTrade)) + ",";
    c += "autoParkour=" + std::string(b(s.autoParkour)) + ",";
    c += "emoteSpam=" + std::string(b(s.emoteSpam)) + ",";
    c += "emoteName=\"" + LuaEscape(s.emoteName) + "\",";
    c += "godMode=" + std::string(b(s.godMode)) + ",";
    c += "statEditor=" + std::string(b(s.statEditor)) + ",";
    c += "statValue=" + std::to_string(s.statValue) + ",";
    c += "skinChanger=" + std::string(b(s.skinChanger)) + ",";
    c += "skinR=" + std::to_string(s.skinR) + ",";
    c += "skinG=" + std::to_string(s.skinG) + ",";
    c += "skinB=" + std::to_string(s.skinB) + ",";
    c += "nameSpoof=" + std::string(b(s.nameSpoof)) + ",";
    c += "spoofName=\"" + LuaEscape(s.spoofName) + "\",";
    c += "remoteSpy=" + std::string(b(s.remoteSpy)) + ",";
    if (!g_rt.pendingAction.empty())
    {
        c += "action=\"" + LuaEscape(g_rt.pendingAction) + "\",";
        c += "chatMessage=\"" + LuaEscape(g_rt.chatMessage) + "\",";
        if (g_rt.pendingAction == "tp_pos")
        {
            c += "tpX=" + std::to_string(g_rt.tpDest.x) + ",";
            c += "tpY=" + std::to_string(g_rt.tpDest.y) + ",";
            c += "tpZ=" + std::to_string(g_rt.tpDest.z) + ",";
        }
    }
    c += "}";
    return c;
}

static std::filesystem::path WorkspaceFolder()
{
    wchar_t local[MAX_PATH]{};
    GetEnvironmentVariableW(L"LOCALAPPDATA", local, MAX_PATH);
    return std::filesystem::path(local) / L"Roblox" / L"Versions" / L"Forma" / L"Workspace" / L"forma_external";
}

static std::string ReadWorkspaceFile(const wchar_t* name)
{
    std::ifstream in(WorkspaceFolder() / name, std::ios::binary);
    if (!in)
        return {};
    std::string data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    return data;
}

static void RunBridgeSync(const Process& proc)
{
    const auto now = std::chrono::steady_clock::now();
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now - g_rt.lastBridgeSync).count();
    if (ms < 250)
        return;
    static std::chrono::steady_clock::time_point bridgeBackoff{};
    if (now < bridgeBackoff)
        return;
    g_rt.lastBridgeSync = now;
    if (!proc.pid)
    {
        g_rt.bridgeOk = false;
        g_rt.bridgePid = 0;
        g_rt.bridgeStatus = "module bridge: no process";
        return;
    }
    g_rt.bridgePid = proc.pid;
    static BridgeClient bridge;
    if (!bridge.discover(proc.pid))
    {
        g_rt.bridgeOk = false;
        g_rt.agentInstalled = false;
        g_rt.bridgeStatus = "module bridge: not found";
        return;
    }
    if (!g_rt.agentInstalled)
    {
        json result;
        std::string error;
        if (bridge.exec(kLuaAgent, result, error))
        {
            g_rt.agentInstalled = true;
            g_rt.bridgeOk = true;
            g_rt.bridgeStatus = "module bridge: agent installed";
        }
        else
        {
            g_rt.bridgeOk = false;
            g_rt.bridgeStatus = "module bridge: " + error;
            bridgeBackoff = now + std::chrono::seconds(3);
            return;
        }
    }
    std::string cfg = BuildLuaConfig();
    if (cfg != g_rt.lastBridgeConfig || !g_rt.pendingAction.empty())
    {
        json result;
        std::string error;
        const std::string code = "getgenv().__forma_cfg = " + cfg + " return \"ok\"";
        if (bridge.exec(code, result, error))
        {
            g_rt.lastBridgeConfig = cfg;
            g_rt.bridgeOk = true;
            g_rt.bridgeStatus = "module bridge: synced";
            if (!g_rt.pendingAction.empty())
            {
                g_rt.pendingAction.clear();
                g_rt.lastBridgeConfig.clear();
            }
        }
        else
        {
            g_rt.bridgeOk = false;
            g_rt.bridgeStatus = "module bridge: " + error;
            bridgeBackoff = now + std::chrono::seconds(3);
        }
    }
    // Pull agent outputs written into the module workspace.
    static std::string lastRemotes;
    const std::string remotes = ReadWorkspaceFile(L"remotes.txt");
    if (remotes != lastRemotes)
    {
        lastRemotes = remotes;
        g_rt.lastOutput = remotes;
    }
    for (const wchar_t* name : {L"grab.txt", L"fuzz.txt", L"dupe.txt", L"spawn.txt"})
    {
        const std::string data = ReadWorkspaceFile(name);
        if (!data.empty() && data != g_rt.lastOutput)
            g_rt.lastOutput = data;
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
    j["espSnaplines"] = g_settings.espSnaplines;
    j["espBoxFill"] = g_settings.espBoxFill;
    j["espCornerBox"] = g_settings.espCornerBox;
    j["espTargetHighlight"] = g_settings.espTargetHighlight;
    j["showFovCircle"] = g_settings.showFovCircle;
    j["showCrosshair"] = g_settings.showCrosshair;
    j["showWatermark"] = g_settings.showWatermark;
    j["hideUnfocused"] = g_settings.hideUnfocused;
    j["streamProof"] = g_settings.streamProof;
    j["darkTheme"] = g_settings.darkTheme;
    j["showNotifications"] = g_settings.showNotifications;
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
    j["espArmor"] = g_settings.espArmor;
    j["espXray"] = g_settings.espXray;
    j["espChams"] = g_settings.espChams;
    j["espSoundEsp"] = g_settings.espSoundEsp;
    j["espFootstepEsp"] = g_settings.espFootstepEsp;
    j["espProjectileEsp"] = g_settings.espProjectileEsp;
    j["espItemEsp"] = g_settings.espItemEsp;
    j["espNpcEsp"] = g_settings.espNpcEsp;
    j["espBossEsp"] = g_settings.espBossEsp;
    j["espNoFlash"] = g_settings.espNoFlash;
    j["espMapReveal"] = g_settings.espMapReveal;
    j["espSpectate"] = g_settings.espSpectate;
    j["spectateIndex"] = g_settings.spectateIndex;
    j["aimbotVisibility"] = g_settings.aimbotVisibility;
    j["aimbotPrediction"] = g_settings.aimbotPrediction;
    j["aimbotPredictionFactor"] = g_settings.aimbotPredictionFactor;
    j["projectileAim"] = g_settings.projectileAim;
    j["projectileSpeed"] = g_settings.projectileSpeed;
    j["aimAssist"] = g_settings.aimAssist;
    j["aimAssistStrength"] = g_settings.aimAssistStrength;
    j["autoPotion"] = g_settings.autoPotion;
    j["autoPotionVk"] = g_settings.autoPotionVk;
    j["autoPotionThreshold"] = g_settings.autoPotionThreshold;
    j["silentAim"] = g_settings.silentAim;
    j["silentRange"] = g_settings.silentRange;
    j["hitboxExpander"] = g_settings.hitboxExpander;
    j["hitboxSize"] = g_settings.hitboxSize;
    j["meleeReach"] = g_settings.meleeReach;
    j["meleeReachValue"] = g_settings.meleeReachValue;
    j["killAura"] = g_settings.killAura;
    j["killAuraRange"] = g_settings.killAuraRange;
    j["autoBlock"] = g_settings.autoBlock;
    j["autoParry"] = g_settings.autoParry;
    j["autoDodge"] = g_settings.autoDodge;
    j["noRecoil"] = g_settings.noRecoil;
    j["autoEquipBest"] = g_settings.autoEquipBest;
    j["highJump"] = g_settings.highJump;
    j["highJumpValue"] = g_settings.highJumpValue;
    j["moonJump"] = g_settings.moonJump;
    j["moonJumpGravity"] = g_settings.moonJumpGravity;
    j["ladderSpeed"] = g_settings.ladderSpeed;
    j["ladderSpeedValue"] = g_settings.ladderSpeedValue;
    j["desync"] = g_settings.desync;
    j["desyncDelay"] = g_settings.desyncDelay;
    j["antiKick"] = g_settings.antiKick;
    j["teleportOffset"] = g_settings.teleportOffset;
    j["autoFarm"] = g_settings.autoFarm;
    j["farmRange"] = g_settings.farmRange;
    j["farmSpeed"] = g_settings.farmSpeed;
    j["autoCollect"] = g_settings.autoCollect;
    j["collectRange"] = g_settings.collectRange;
    j["itemMagnet"] = g_settings.itemMagnet;
    j["magnetRange"] = g_settings.magnetRange;
    j["autoInteract"] = g_settings.autoInteract;
    j["interactRange"] = g_settings.interactRange;
    j["autoQuest"] = g_settings.autoQuest;
    j["autoClaim"] = g_settings.autoClaim;
    j["autoBuy"] = g_settings.autoBuy;
    j["autoUpgrade"] = g_settings.autoUpgrade;
    j["autoRoll"] = g_settings.autoRoll;
    j["autoHatch"] = g_settings.autoHatch;
    j["autoRebirth"] = g_settings.autoRebirth;
    j["autoSell"] = g_settings.autoSell;
    j["autoTrade"] = g_settings.autoTrade;
    j["autoParkour"] = g_settings.autoParkour;
    j["emoteSpam"] = g_settings.emoteSpam;
    j["emoteName"] = g_settings.emoteName;
    j["godMode"] = g_settings.godMode;
    j["statEditor"] = g_settings.statEditor;
    j["statValue"] = g_settings.statValue;
    j["nameSpoof"] = g_settings.nameSpoof;
    j["spoofName"] = g_settings.spoofName;
    j["skinChanger"] = g_settings.skinChanger;
    j["skinR"] = g_settings.skinR;
    j["skinG"] = g_settings.skinG;
    j["skinB"] = g_settings.skinB;
    j["remoteSpy"] = g_settings.remoteSpy;
    j["espKey"] = g_settings.espKey;
    j["silentKey"] = g_settings.silentKey;
    j["killAuraKey"] = g_settings.killAuraKey;
    j["farmKey"] = g_settings.farmKey;
    j["teleportKey"] = g_settings.teleportKey;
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
    auto str = [&](const char* k, std::string& v) { if (j.contains(k) && j[k].is_string()) v = j[k].get<std::string>(); };
    b("espArmor", g_settings.espArmor); b("espXray", g_settings.espXray); b("espChams", g_settings.espChams);
    b("espSoundEsp", g_settings.espSoundEsp); b("espFootstepEsp", g_settings.espFootstepEsp);
    b("espProjectileEsp", g_settings.espProjectileEsp); b("espItemEsp", g_settings.espItemEsp);
    b("espNpcEsp", g_settings.espNpcEsp); b("espBossEsp", g_settings.espBossEsp); b("espNoFlash", g_settings.espNoFlash);
    b("espMapReveal", g_settings.espMapReveal); b("espSpectate", g_settings.espSpectate);
    i("spectateIndex", g_settings.spectateIndex);
    b("aimbotVisibility", g_settings.aimbotVisibility); b("aimbotPrediction", g_settings.aimbotPrediction);
    f("aimbotPredictionFactor", g_settings.aimbotPredictionFactor); b("projectileAim", g_settings.projectileAim);
    f("projectileSpeed", g_settings.projectileSpeed); b("aimAssist", g_settings.aimAssist);
    f("aimAssistStrength", g_settings.aimAssistStrength); b("autoPotion", g_settings.autoPotion);
    i("autoPotionVk", g_settings.autoPotionVk); f("autoPotionThreshold", g_settings.autoPotionThreshold);
    b("silentAim", g_settings.silentAim); f("silentRange", g_settings.silentRange);
    b("hitboxExpander", g_settings.hitboxExpander); f("hitboxSize", g_settings.hitboxSize);
    b("meleeReach", g_settings.meleeReach); f("meleeReachValue", g_settings.meleeReachValue);
    b("killAura", g_settings.killAura); f("killAuraRange", g_settings.killAuraRange);
    b("autoBlock", g_settings.autoBlock); b("autoParry", g_settings.autoParry); b("autoDodge", g_settings.autoDodge);
    b("noRecoil", g_settings.noRecoil); b("autoEquipBest", g_settings.autoEquipBest);
    b("highJump", g_settings.highJump); f("highJumpValue", g_settings.highJumpValue);
    b("moonJump", g_settings.moonJump); f("moonJumpGravity", g_settings.moonJumpGravity);
    b("ladderSpeed", g_settings.ladderSpeed); f("ladderSpeedValue", g_settings.ladderSpeedValue);
    b("desync", g_settings.desync); f("desyncDelay", g_settings.desyncDelay); b("antiKick", g_settings.antiKick);
    f("teleportOffset", g_settings.teleportOffset);
    b("autoFarm", g_settings.autoFarm); f("farmRange", g_settings.farmRange); f("farmSpeed", g_settings.farmSpeed);
    b("autoCollect", g_settings.autoCollect); f("collectRange", g_settings.collectRange);
    b("itemMagnet", g_settings.itemMagnet); f("magnetRange", g_settings.magnetRange);
    b("autoInteract", g_settings.autoInteract); f("interactRange", g_settings.interactRange);
    b("autoQuest", g_settings.autoQuest); b("autoClaim", g_settings.autoClaim); b("autoBuy", g_settings.autoBuy);
    b("autoUpgrade", g_settings.autoUpgrade); b("autoRoll", g_settings.autoRoll); b("autoHatch", g_settings.autoHatch);
    b("autoRebirth", g_settings.autoRebirth); b("autoSell", g_settings.autoSell); b("autoTrade", g_settings.autoTrade);
    b("autoParkour", g_settings.autoParkour); b("emoteSpam", g_settings.emoteSpam); str("emoteName", g_settings.emoteName);
    b("godMode", g_settings.godMode); b("statEditor", g_settings.statEditor); f("statValue", g_settings.statValue);
    b("nameSpoof", g_settings.nameSpoof); str("spoofName", g_settings.spoofName);
    b("skinChanger", g_settings.skinChanger); i("skinR", g_settings.skinR); i("skinG", g_settings.skinG); i("skinB", g_settings.skinB);
    b("remoteSpy", g_settings.remoteSpy);
    i("espKey", g_settings.espKey); i("silentKey", g_settings.silentKey); i("killAuraKey", g_settings.killAuraKey);
    i("farmKey", g_settings.farmKey); i("teleportKey", g_settings.teleportKey);
    b("espSnaplines", g_settings.espSnaplines); b("espBoxFill", g_settings.espBoxFill);
    b("espCornerBox", g_settings.espCornerBox); b("espTargetHighlight", g_settings.espTargetHighlight);
    b("showFovCircle", g_settings.showFovCircle); b("showCrosshair", g_settings.showCrosshair);
    b("showWatermark", g_settings.showWatermark); b("hideUnfocused", g_settings.hideUnfocused);
    b("streamProof", g_settings.streamProof); b("darkTheme", g_settings.darkTheme);
    b("showNotifications", g_settings.showNotifications);
    if (g_settings.menuKey == VK_INSERT)
        g_settings.menuKey = VK_RCONTROL;
}

// ---------------------------------------------------------------------------
// Overlay rendering
// ---------------------------------------------------------------------------
// ---------------------------------------------------------------------------
// Theme, notifications, key names and keybind capture
// ---------------------------------------------------------------------------
// ---------------------------------------------------------------------------
// Theme, fonts and custom widgets
// ---------------------------------------------------------------------------
struct UiTheme
{
    ImU32 windowBg, sideBg, cardBg, cardBorder, rowLine, frameBg, frameHover;
    ImU32 text, dim, faint, navHover, navActive, navAccent;
    ImU32 accent, toggleOff, knobOff, knobOn, pillBg, pillHover, pillActive;
    ImU32 headerLine, okDot, warnDot, footerBg;
    ImVec4 textV, dimV, accentV;
};
static UiTheme g_th;
static ImFont* g_fontBody = nullptr;
static ImFont* g_fontBold = nullptr;
static ImFont* g_fontSmall = nullptr;
static ImFont* g_fontTitle = nullptr;
static ImFont* g_fontBrand = nullptr;
static HWND g_overlayHwnd = nullptr;
static HWND g_robloxHwnd = nullptr;
static int g_page = 0;
static bool g_centerMenu = true;
static float g_rowW = 600.f;
static float g_rowX = 0.f, g_rowY = 0.f, g_rowH = 0.f;
static ImVec2 g_rowNext(0.f, 0.f);
static bool g_cardFirst = true;
static std::unordered_map<unsigned int, float> g_anim;

static void SetClickThrough(HWND hwnd, bool clickThrough);

static ImU32 MixCol(ImU32 a, ImU32 b, float t)
{
    t = std::clamp(t, 0.f, 1.f);
    const float ar = static_cast<float>((a >> 0) & 0xFF), ag = static_cast<float>((a >> 8) & 0xFF), ab = static_cast<float>((a >> 16) & 0xFF), aa = static_cast<float>((a >> 24) & 0xFF);
    const float br = static_cast<float>((b >> 0) & 0xFF), bg = static_cast<float>((b >> 8) & 0xFF), bb = static_cast<float>((b >> 16) & 0xFF), ba = static_cast<float>((b >> 24) & 0xFF);
    const ImU32 r = static_cast<ImU32>(ar + (br - ar) * t);
    const ImU32 g = static_cast<ImU32>(ag + (bg - ag) * t);
    const ImU32 bl = static_cast<ImU32>(ab + (bb - ab) * t);
    const ImU32 al = static_cast<ImU32>(aa + (ba - aa) * t);
    return (al << 24) | (bl << 16) | (g << 8) | r;
}

static ImU32 Rgb(int r, int g, int b, int a = 255)
{
    return IM_COL32(r, g, b, a);
}

static void LoadFonts()
{
    ImGuiIO& io = ImGui::GetIO();
    ImFont* body = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 16.5f);
    if (!body)
        body = io.Fonts->AddFontDefault();
    g_fontBody = body;
    g_fontBold = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\seguisb.ttf", 16.5f);
    if (!g_fontBold)
        g_fontBold = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeuib.ttf", 16.5f);
    if (!g_fontBold)
        g_fontBold = body;
    g_fontSmall = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 13.5f);
    if (!g_fontSmall)
        g_fontSmall = body;
    g_fontTitle = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\seguisb.ttf", 26.f);
    if (!g_fontTitle)
        g_fontTitle = g_fontBold;
    g_fontBrand = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeuib.ttf", 18.f);
    if (!g_fontBrand)
        g_fontBrand = g_fontBold;
    io.FontDefault = body;
}

static void ApplyTheme(bool dark)
{
    ImGuiStyle& st = ImGui::GetStyle();
    if (dark)
        ImGui::StyleColorsDark();
    else
        ImGui::StyleColorsLight();
    st.WindowRounding = 16.f;
    st.ChildRounding = 12.f;
    st.FrameRounding = 9.f;
    st.PopupRounding = 12.f;
    st.ScrollbarRounding = 12.f;
    st.GrabRounding = 8.f;
    st.TabRounding = 10.f;
    st.WindowPadding = ImVec2(14.f, 14.f);
    st.FramePadding = ImVec2(10.f, 5.f);
    st.ItemSpacing = ImVec2(10.f, 8.f);
    st.WindowBorderSize = 0.f;
    st.FrameBorderSize = 0.f;
    st.ScrollbarSize = 8.f;
    ImVec4* c = st.Colors;
    if (dark)
    {
        g_th.windowBg = Rgb(18, 18, 21);
        g_th.sideBg = Rgb(15, 15, 17);
        g_th.footerBg = Rgb(15, 15, 17);
        g_th.cardBg = Rgb(24, 24, 28);
        g_th.cardBorder = Rgb(38, 38, 44);
        g_th.rowLine = Rgb(34, 34, 39);
        g_th.frameBg = Rgb(32, 32, 37);
        g_th.frameHover = Rgb(42, 42, 48);
        g_th.text = Rgb(238, 238, 242);
        g_th.dim = Rgb(122, 122, 132);
        g_th.faint = Rgb(86, 86, 96);
        g_th.navHover = Rgb(28, 28, 32);
        g_th.navActive = Rgb(38, 38, 43);
        g_th.navAccent = Rgb(238, 238, 242);
        g_th.accent = Rgb(232, 232, 236);
        g_th.toggleOff = Rgb(44, 44, 50);
        g_th.knobOff = Rgb(118, 118, 128);
        g_th.knobOn = Rgb(18, 18, 21);
        g_th.pillBg = Rgb(36, 36, 42);
        g_th.pillHover = Rgb(48, 48, 56);
        g_th.pillActive = Rgb(60, 60, 70);
        g_th.headerLine = Rgb(30, 30, 35);
        g_th.okDot = Rgb(240, 240, 244);
        g_th.warnDot = Rgb(232, 92, 72);
        g_th.textV = ImVec4(0.93f, 0.93f, 0.95f, 1.f);
        g_th.dimV = ImVec4(0.48f, 0.48f, 0.52f, 1.f);
        g_th.accentV = ImVec4(0.91f, 0.91f, 0.93f, 1.f);
        c[ImGuiCol_Text] = g_th.textV;
        c[ImGuiCol_TextDisabled] = g_th.dimV;
        c[ImGuiCol_WindowBg] = ImVec4(0.071f, 0.071f, 0.082f, 1.f);
        c[ImGuiCol_ChildBg] = ImVec4(0, 0, 0, 0);
        c[ImGuiCol_PopupBg] = ImVec4(0.09f, 0.09f, 0.10f, 0.99f);
        c[ImGuiCol_Border] = ImVec4(0.15f, 0.15f, 0.17f, 1.f);
        c[ImGuiCol_Separator] = ImVec4(0.15f, 0.15f, 0.17f, 1.f);
        c[ImGuiCol_FrameBg] = ImVec4(0.125f, 0.125f, 0.145f, 1.f);
        c[ImGuiCol_FrameBgHovered] = ImVec4(0.165f, 0.165f, 0.19f, 1.f);
        c[ImGuiCol_FrameBgActive] = ImVec4(0.20f, 0.20f, 0.23f, 1.f);
        c[ImGuiCol_Button] = ImVec4(0.14f, 0.14f, 0.16f, 1.f);
        c[ImGuiCol_ButtonHovered] = ImVec4(0.19f, 0.19f, 0.22f, 1.f);
        c[ImGuiCol_ButtonActive] = ImVec4(0.24f, 0.24f, 0.28f, 1.f);
        c[ImGuiCol_CheckMark] = g_th.accentV;
        c[ImGuiCol_SliderGrab] = ImVec4(0.80f, 0.80f, 0.84f, 1.f);
        c[ImGuiCol_SliderGrabActive] = ImVec4(0.92f, 0.92f, 0.95f, 1.f);
        c[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0);
        c[ImGuiCol_ScrollbarGrab] = ImVec4(0.24f, 0.24f, 0.27f, 1.f);
        c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.32f, 0.32f, 0.36f, 1.f);
        c[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.40f, 0.40f, 0.45f, 1.f);
        c[ImGuiCol_Header] = ImVec4(0.16f, 0.16f, 0.19f, 1.f);
        c[ImGuiCol_HeaderHovered] = ImVec4(0.20f, 0.20f, 0.24f, 1.f);
        c[ImGuiCol_HeaderActive] = ImVec4(0.24f, 0.24f, 0.28f, 1.f);
        c[ImGuiCol_TextSelectedBg] = ImVec4(0.35f, 0.35f, 0.42f, 0.6f);
        c[ImGuiCol_Tab] = ImVec4(0.10f, 0.10f, 0.12f, 1.f);
        c[ImGuiCol_TabHovered] = ImVec4(0.20f, 0.20f, 0.24f, 1.f);
        c[ImGuiCol_TabActive] = ImVec4(0.24f, 0.24f, 0.28f, 1.f);
        return;
    }
    g_th.windowBg = Rgb(248, 248, 250);
    g_th.sideBg = Rgb(240, 240, 244);
    g_th.footerBg = Rgb(240, 240, 244);
    g_th.cardBg = Rgb(255, 255, 255);
    g_th.cardBorder = Rgb(226, 226, 232);
    g_th.rowLine = Rgb(236, 236, 240);
    g_th.frameBg = Rgb(236, 236, 240);
    g_th.frameHover = Rgb(226, 226, 232);
    g_th.text = Rgb(22, 22, 26);
    g_th.dim = Rgb(112, 112, 124);
    g_th.faint = Rgb(150, 150, 160);
    g_th.navHover = Rgb(230, 230, 236);
    g_th.navActive = Rgb(222, 222, 230);
    g_th.navAccent = Rgb(22, 22, 26);
    g_th.accent = Rgb(28, 28, 34);
    g_th.toggleOff = Rgb(208, 208, 216);
    g_th.knobOff = Rgb(150, 150, 160);
    g_th.knobOn = Rgb(255, 255, 255);
    g_th.pillBg = Rgb(232, 232, 238);
    g_th.pillHover = Rgb(222, 222, 230);
    g_th.pillActive = Rgb(210, 210, 220);
    g_th.headerLine = Rgb(230, 230, 235);
    g_th.okDot = Rgb(40, 160, 90);
    g_th.warnDot = Rgb(220, 80, 60);
    g_th.textV = ImVec4(0.09f, 0.09f, 0.10f, 1.f);
    g_th.dimV = ImVec4(0.44f, 0.44f, 0.49f, 1.f);
    g_th.accentV = ImVec4(0.11f, 0.11f, 0.13f, 1.f);
    c[ImGuiCol_Text] = g_th.textV;
    c[ImGuiCol_TextDisabled] = g_th.dimV;
    c[ImGuiCol_WindowBg] = ImVec4(0.973f, 0.973f, 0.98f, 1.f);
    c[ImGuiCol_ChildBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_PopupBg] = ImVec4(1.f, 1.f, 1.f, 0.99f);
    c[ImGuiCol_Border] = ImVec4(0.86f, 0.86f, 0.88f, 1.f);
    c[ImGuiCol_Separator] = ImVec4(0.88f, 0.88f, 0.90f, 1.f);
    c[ImGuiCol_FrameBg] = ImVec4(0.925f, 0.925f, 0.94f, 1.f);
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.89f, 0.89f, 0.91f, 1.f);
    c[ImGuiCol_FrameBgActive] = ImVec4(0.86f, 0.86f, 0.89f, 1.f);
    c[ImGuiCol_Button] = ImVec4(0.91f, 0.91f, 0.93f, 1.f);
    c[ImGuiCol_ButtonHovered] = ImVec4(0.87f, 0.87f, 0.90f, 1.f);
    c[ImGuiCol_ButtonActive] = ImVec4(0.82f, 0.82f, 0.86f, 1.f);
    c[ImGuiCol_CheckMark] = g_th.accentV;
    c[ImGuiCol_SliderGrab] = ImVec4(0.20f, 0.20f, 0.24f, 1.f);
    c[ImGuiCol_SliderGrabActive] = ImVec4(0.10f, 0.10f, 0.13f, 1.f);
    c[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ScrollbarGrab] = ImVec4(0.78f, 0.78f, 0.82f, 1.f);
    c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.70f, 0.70f, 0.75f, 1.f);
    c[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.62f, 0.62f, 0.68f, 1.f);
    c[ImGuiCol_Header] = ImVec4(0.90f, 0.90f, 0.92f, 1.f);
    c[ImGuiCol_HeaderHovered] = ImVec4(0.86f, 0.86f, 0.89f, 1.f);
    c[ImGuiCol_HeaderActive] = ImVec4(0.82f, 0.82f, 0.86f, 1.f);
    c[ImGuiCol_TextSelectedBg] = ImVec4(0.60f, 0.60f, 0.68f, 0.5f);
    c[ImGuiCol_Tab] = ImVec4(0.92f, 0.92f, 0.94f, 1.f);
    c[ImGuiCol_TabHovered] = ImVec4(0.86f, 0.86f, 0.89f, 1.f);
    c[ImGuiCol_TabActive] = ImVec4(0.82f, 0.82f, 0.86f, 1.f);
}

static void DrawSpaced(ImDrawList* dl, ImFont* font, float size, ImVec2 pos, ImU32 col, const char* text, float spacing)
{
    const ImVec2 ts = font->CalcTextSizeA(size, 1e30f, 0.f, text);
    dl->AddText(font, size, pos, col, text);
    (void)ts;
    if (spacing <= 0.f)
        return;
    // Re-draw glyph by glyph for letter spacing.
    float x = pos.x;
    for (const char* p = text; *p; ++p)
    {
        char ch[2]{*p, 0};
        dl->AddText(font, size, ImVec2(x, pos.y), col, ch);
        x += font->CalcTextSizeA(size, 1e30f, 0.f, ch).x + spacing;
    }
}

static void SpacedText(ImDrawList* dl, ImFont* font, float size, ImVec2 pos, ImU32 col, const char* text, float spacing)
{
    float x = pos.x;
    for (const char* p = text; *p; ++p)
    {
        char ch[2]{*p, 0};
        dl->AddText(font, size, ImVec2(x, pos.y), col, ch);
        x += font->CalcTextSizeA(size, 1e30f, 0.f, ch).x + spacing;
    }
}

enum UiIcon
{
    IC_HOME, IC_AIM, IC_EYE, IC_BOLT, IC_MOVE, IC_AUTO, IC_FARM, IC_STATE, IC_TERMINAL, IC_CODE, IC_KEY, IC_GEAR
};

static void DrawIcon(ImDrawList* dl, int icon, ImVec2 c, ImU32 col)
{
    const float t = 1.7f;
    switch (icon)
    {
    case IC_HOME:
        dl->AddLine(ImVec2(c.x - 8.5f, c.y - 0.5f), ImVec2(c.x, c.y - 8.5f), col, t);
        dl->AddLine(ImVec2(c.x, c.y - 8.5f), ImVec2(c.x + 8.5f, c.y - 0.5f), col, t);
        dl->AddRect(ImVec2(c.x - 6.f, c.y - 0.5f), ImVec2(c.x + 6.f, c.y + 8.5f), col, 1.5f, 0, t);
        break;
    case IC_AIM:
        dl->AddCircle(c, 6.5f, col, 28, t);
        dl->AddCircleFilled(c, 1.6f, col);
        dl->AddLine(ImVec2(c.x - 10.5f, c.y), ImVec2(c.x - 4.f, c.y), col, t);
        dl->AddLine(ImVec2(c.x + 4.f, c.y), ImVec2(c.x + 10.5f, c.y), col, t);
        dl->AddLine(ImVec2(c.x, c.y - 10.5f), ImVec2(c.x, c.y - 4.f), col, t);
        dl->AddLine(ImVec2(c.x, c.y + 4.f), ImVec2(c.x, c.y + 10.5f), col, t);
        break;
    case IC_EYE:
        dl->AddBezierQuadratic(ImVec2(c.x - 10.f, c.y), ImVec2(c.x, c.y - 10.f), ImVec2(c.x + 10.f, c.y), col, t);
        dl->AddBezierQuadratic(ImVec2(c.x - 10.f, c.y), ImVec2(c.x, c.y + 10.f), ImVec2(c.x + 10.f, c.y), col, t);
        dl->AddCircleFilled(c, 2.8f, col);
        break;
    case IC_BOLT:
    {
        const ImVec2 pts[7] = {{c.x + 2.f, c.y - 10.f}, {c.x - 6.f, c.y + 1.f}, {c.x - 1.f, c.y + 1.f},
                               {c.x - 3.f, c.y + 10.f}, {c.x + 6.f, c.y - 2.f}, {c.x + 1.f, c.y - 2.f}, {c.x + 2.f, c.y - 10.f}};
        dl->AddPolyline(pts, 7, col, 0, t);
        break;
    }
    case IC_MOVE:
        dl->AddLine(ImVec2(c.x - 9.f, c.y), ImVec2(c.x + 9.f, c.y), col, t);
        dl->AddLine(ImVec2(c.x, c.y - 9.f), ImVec2(c.x, c.y + 9.f), col, t);
        dl->AddLine(ImVec2(c.x - 9.f, c.y), ImVec2(c.x - 5.f, c.y - 3.5f), col, t);
        dl->AddLine(ImVec2(c.x - 9.f, c.y), ImVec2(c.x - 5.f, c.y + 3.5f), col, t);
        dl->AddLine(ImVec2(c.x + 9.f, c.y), ImVec2(c.x + 5.f, c.y - 3.5f), col, t);
        dl->AddLine(ImVec2(c.x + 9.f, c.y), ImVec2(c.x + 5.f, c.y + 3.5f), col, t);
        dl->AddLine(ImVec2(c.x, c.y - 9.f), ImVec2(c.x - 3.5f, c.y - 5.f), col, t);
        dl->AddLine(ImVec2(c.x, c.y - 9.f), ImVec2(c.x + 3.5f, c.y - 5.f), col, t);
        dl->AddLine(ImVec2(c.x, c.y + 9.f), ImVec2(c.x - 3.5f, c.y + 5.f), col, t);
        dl->AddLine(ImVec2(c.x, c.y + 9.f), ImVec2(c.x + 3.5f, c.y + 5.f), col, t);
        break;
    case IC_AUTO:
        dl->AddLine(ImVec2(c.x - 9.f, c.y - 4.f), ImVec2(c.x + 9.f, c.y - 4.f), col, t);
        dl->AddCircleFilled(ImVec2(c.x - 2.f, c.y - 4.f), 2.6f, col);
        dl->AddLine(ImVec2(c.x - 9.f, c.y + 4.f), ImVec2(c.x + 9.f, c.y + 4.f), col, t);
        dl->AddCircleFilled(ImVec2(c.x + 3.f, c.y + 4.f), 2.6f, col);
        break;
    case IC_FARM:
        dl->AddCircle(c, 8.f, col, 24, t);
        dl->AddLine(ImVec2(c.x, c.y - 4.f), ImVec2(c.x, c.y + 4.f), col, t);
        dl->AddLine(ImVec2(c.x - 3.f, c.y), ImVec2(c.x + 3.f, c.y), col, t);
        break;
    case IC_STATE:
    {
        const ImVec2 pts[6] = {{c.x, c.y - 9.f}, {c.x + 8.f, c.y - 5.5f}, {c.x + 7.f, c.y + 3.f},
                               {c.x, c.y + 9.f}, {c.x - 7.f, c.y + 3.f}, {c.x - 8.f, c.y - 5.5f}};
        dl->AddPolyline(pts, 6, col, ImDrawFlags_Closed, t);
        break;
    }
    case IC_TERMINAL:
        dl->AddLine(ImVec2(c.x - 8.f, c.y - 5.f), ImVec2(c.x - 3.f, c.y), col, t);
        dl->AddLine(ImVec2(c.x - 3.f, c.y), ImVec2(c.x - 8.f, c.y + 5.f), col, t);
        dl->AddLine(ImVec2(c.x, c.y + 5.f), ImVec2(c.x + 8.f, c.y + 5.f), col, t);
        break;
    case IC_CODE:
        dl->AddLine(ImVec2(c.x - 3.f, c.y - 6.f), ImVec2(c.x - 8.f, c.y), col, t);
        dl->AddLine(ImVec2(c.x - 8.f, c.y), ImVec2(c.x - 3.f, c.y + 6.f), col, t);
        dl->AddLine(ImVec2(c.x + 3.f, c.y - 6.f), ImVec2(c.x + 8.f, c.y), col, t);
        dl->AddLine(ImVec2(c.x + 8.f, c.y), ImVec2(c.x + 3.f, c.y + 6.f), col, t);
        break;
    case IC_KEY:
        dl->AddRect(ImVec2(c.x - 10.f, c.y - 6.f), ImVec2(c.x + 10.f, c.y + 6.f), col, 2.f, 0, t);
        dl->AddCircleFilled(ImVec2(c.x - 5.f, c.y - 1.5f), 1.2f, col);
        dl->AddCircleFilled(ImVec2(c.x, c.y - 1.5f), 1.2f, col);
        dl->AddCircleFilled(ImVec2(c.x + 5.f, c.y - 1.5f), 1.2f, col);
        dl->AddLine(ImVec2(c.x - 5.f, c.y + 2.5f), ImVec2(c.x + 5.f, c.y + 2.5f), col, t);
        break;
    case IC_GEAR:
        dl->AddCircle(c, 5.f, col, 20, t);
        for (int i = 0; i < 8; ++i)
        {
            const float a = i * 0.785398f;
            dl->AddLine(ImVec2(c.x + cosf(a) * 6.5f, c.y + sinf(a) * 6.5f), ImVec2(c.x + cosf(a) * 9.5f, c.y + sinf(a) * 9.5f), col, t);
        }
        break;
    default:
        break;
    }
}

static bool RowBegin(const char* label, const char* desc, float h)
{
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float w = g_rowW;
    ImGui::PushID(label);
    ImGui::InvisibleButton("##row", ImVec2(w, h));
    const bool hovered = ImGui::IsItemHovered();
    const bool clicked = ImGui::IsItemClicked();
    if (!g_cardFirst)
        dl->AddLine(ImVec2(p.x, p.y), ImVec2(p.x + w, p.y), g_th.rowLine, 1.f);
    g_cardFirst = false;
    if (hovered)
        dl->AddRectFilled(ImVec2(p.x - 8.f, p.y + 1.f), ImVec2(p.x + w + 8.f, p.y + h - 1.f), g_th.navHover, 8.f);
    if (desc)
    {
        const float ty = p.y + (h - 42.f) * 0.5f;
        dl->AddText(g_fontBold, 16.5f, ImVec2(p.x + 2.f, ty), g_th.text, label);
        dl->AddText(g_fontSmall, 13.5f, ImVec2(p.x + 2.f, ty + 22.f), g_th.dim, desc);
    }
    else
    {
        dl->AddText(g_fontBold, 16.5f, ImVec2(p.x + 2.f, p.y + (h - 21.f) * 0.5f), g_th.text, label);
    }
    g_rowX = p.x + w;
    g_rowY = p.y;
    g_rowH = h;
    g_rowNext = ImVec2(p.x, p.y + h);
    return clicked;
}

static void RowPlace(float w, float h)
{
    ImGui::SetCursorScreenPos(ImVec2(g_rowX - w, g_rowY + (g_rowH - h) * 0.5f));
}

static void RowEnd()
{
    ImGui::PopID();
    ImGui::SetCursorScreenPos(g_rowNext);
}

static bool ToggleSwitch(const char* id, bool* v, float w = 44.f, float h = 24.f)
{
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton(id, ImVec2(w, h));
    const bool clicked = ImGui::IsItemClicked();
    if (clicked)
        *v = !*v;
    const ImGuiID uid = ImGui::GetID(id);
    float& a = g_anim[uid];
    const float target = *v ? 1.f : 0.f;
    const float dt = std::min(ImGui::GetIO().DeltaTime, 0.05f);
    a += (target - a) * std::min(1.f, dt * 20.f);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImU32 track = MixCol(g_th.toggleOff, g_th.accent, a);
    dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), track, h * 0.5f);
    const float r = h * 0.5f - 3.f;
    const float kx = p.x + h * 0.5f + (w - h) * a;
    dl->AddCircleFilled(ImVec2(kx, p.y + h * 0.5f), r, MixCol(g_th.knobOff, g_th.knobOn, a));
    return clicked;
}

static void ToggleRow(const char* label, const char* desc, bool* v)
{
    const float h = desc ? 58.f : 44.f;
    const bool clicked = RowBegin(label, desc, h);
    RowPlace(44.f, 24.f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
    const bool tg = ToggleSwitch("##tg", v);
    ImGui::PopStyleVar();
    if (!tg && clicked)
        *v = !*v;
    RowEnd();
}

static void SliderRow(const char* label, const char* desc, float* v, float mn, float mx, const char* fmt = "%.1f")
{
    const float h = desc ? 58.f : 46.f;
    RowBegin(label, desc, h);
    const float sw = 210.f;
    RowPlace(sw, 24.f);
    ImGui::SetNextItemWidth(sw);
    ImGui::SliderFloat("##s", v, mn, mx, fmt, ImGuiSliderFlags_AlwaysClamp);
    RowEnd();
}

static void IntSliderRow(const char* label, const char* desc, int* v, int mn, int mx)
{
    const float h = desc ? 58.f : 46.f;
    RowBegin(label, desc, h);
    const float sw = 210.f;
    RowPlace(sw, 24.f);
    ImGui::SetNextItemWidth(sw);
    ImGui::SliderInt("##s", v, mn, mx, "%d", ImGuiSliderFlags_AlwaysClamp);
    RowEnd();
}

static void ComboRow(const char* label, const char* desc, int* v, const char* items)
{
    const float h = desc ? 58.f : 46.f;
    RowBegin(label, desc, h);
    const float sw = 210.f;
    RowPlace(sw, 26.f);
    ImGui::SetNextItemWidth(sw);
    ImGui::Combo("##c", v, items);
    RowEnd();
}

static void TextInputRow(const char* label, const char* desc, char* buf, size_t n, bool* changed)
{
    const float h = desc ? 58.f : 46.f;
    RowBegin(label, desc, h);
    const float sw = 230.f;
    RowPlace(sw, 26.f);
    ImGui::SetNextItemWidth(sw);
    if (ImGui::InputText("##t", buf, n))
        *changed = true;
    RowEnd();
}

static void IntInputRow(const char* label, const char* desc, int* v)
{
    const float h = desc ? 58.f : 46.f;
    RowBegin(label, desc, h);
    const float sw = 120.f;
    RowPlace(sw, 26.f);
    ImGui::SetNextItemWidth(sw);
    ImGui::InputInt("##i", v);
    RowEnd();
}

static bool PillButton(const char* label, float w = 0.f)
{
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 9.f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(14.f, 6.f));
    ImGui::PushStyleColor(ImGuiCol_Button, g_th.pillBg);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, g_th.pillHover);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, g_th.pillActive);
    const bool r = ImGui::Button(label, ImVec2(w, 30.f));
    ImGui::PopStyleColor(3);
    ImGui::PopStyleVar(2);
    return r;
}

static bool ActionRow(const char* label, const char* desc, const char* btnLabel)
{
    const float h = desc ? 58.f : 46.f;
    RowBegin(label, desc, h);
    const ImVec2 ts = ImGui::CalcTextSize(btnLabel);
    const float bw = ts.x + 30.f;
    RowPlace(bw, 30.f);
    const bool r = PillButton(btnLabel, bw);
    RowEnd();
    return r;
}

struct CardScope
{
    ImVec2 start;
    float w;
    float bodyY;
};

static CardScope CardBegin(const char* title, const char* desc)
{
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float w = ImGui::GetContentRegionAvail().x;
    dl->ChannelsSplit(2);
    dl->ChannelsSetCurrent(1);
    dl->AddText(g_fontBold, 17.5f, ImVec2(p.x + 22.f, p.y + 18.f), g_th.text, title);
    float y = p.y + 18.f + 25.f;
    if (desc)
    {
        dl->AddText(g_fontSmall, 13.5f, ImVec2(p.x + 22.f, y), g_th.dim, desc);
        y += 21.f;
    }
    y += 10.f;
    dl->AddLine(ImVec2(p.x + 22.f, y), ImVec2(p.x + w - 22.f, y), g_th.rowLine, 1.f);
    y += 8.f;
    ImGui::SetCursorScreenPos(ImVec2(p.x + 22.f, y));
    ImGui::BeginGroup();
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8, 0));
    g_rowW = w - 44.f;
    g_cardFirst = true;
    return {p, w, y};
}

static void CardEnd(CardScope cs)
{
    ImGui::PopStyleVar();
    ImGui::EndGroup();
    const ImVec2 sz = ImGui::GetItemRectSize();
    const float totalH = (cs.bodyY - cs.start.y) + sz.y + 16.f;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->ChannelsSetCurrent(0);
    dl->AddRectFilled(cs.start, ImVec2(cs.start.x + cs.w, cs.start.y + totalH), g_th.cardBg, 14.f);
    dl->AddRect(cs.start, ImVec2(cs.start.x + cs.w, cs.start.y + totalH), g_th.cardBorder, 14.f, 0, 1.f);
    dl->ChannelsMerge();
    ImGui::SetCursorScreenPos(cs.start);
    ImGui::Dummy(ImVec2(cs.w, totalH));
    ImGui::Dummy(ImVec2(1.f, 14.f));
}

static void CardNote(const char* text)
{
    RowBegin("##note", nullptr, 40.f);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    (void)p;
    dl->AddText(g_fontSmall, 13.5f, ImVec2(g_rowX - g_rowW + 2.f, g_rowY + 12.f), g_th.dim, text);
    RowEnd();
}

static void InfoRow(const char* label, const char* desc, const char* value)
{
    const float h = desc ? 58.f : 44.f;
    RowBegin(label, desc, h);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 ts = g_fontBold->CalcTextSizeA(15.5f, 1e30f, 0.f, value);
    dl->AddText(g_fontBold, 15.5f, ImVec2(g_rowX - ts.x, g_rowY + (h - 21.f) * 0.5f), g_th.text, value);
    RowEnd();
}

struct Toast
{
    std::string text;
    std::chrono::steady_clock::time_point until;
};
std::vector<Toast> g_toasts;

static void Notify(const std::string& text)
{
    if (!g_settings.showNotifications)
        return;
    g_toasts.push_back({text, std::chrono::steady_clock::now() + std::chrono::milliseconds(1600)});
    if (g_toasts.size() > 6)
        g_toasts.erase(g_toasts.begin());
}

static const char* VkName(int vk)
{
    switch (vk)
    {
    case 0: return "None";
    case VK_LBUTTON: return "Mouse 1";
    case VK_RBUTTON: return "Mouse 2";
    case VK_MBUTTON: return "Mouse 3";
    case VK_XBUTTON1: return "Mouse 4";
    case VK_XBUTTON2: return "Mouse 5";
    case VK_RCONTROL: return "Right Ctrl";
    case VK_LCONTROL: return "Left Ctrl";
    case VK_RMENU: return "Right Alt";
    case VK_LMENU: return "Left Alt";
    case VK_RSHIFT: return "Right Shift";
    case VK_LSHIFT: return "Left Shift";
    case VK_INSERT: return "Insert";
    case VK_DELETE: return "Delete";
    case VK_HOME: return "Home";
    case VK_END: return "End";
    case VK_PRIOR: return "Page Up";
    case VK_NEXT: return "Page Down";
    case VK_SPACE: return "Space";
    case VK_TAB: return "Tab";
    case VK_CAPITAL: return "Caps Lock";
    case VK_RETURN: return "Enter";
    case VK_ESCAPE: return "Escape";
    case VK_UP: return "Up";
    case VK_DOWN: return "Down";
    case VK_LEFT: return "Left";
    case VK_RIGHT: return "Right";
    default: break;
    }
    static char buf[16];
    if (vk >= '0' && vk <= '9') { std::snprintf(buf, sizeof(buf), "%c", static_cast<char>(vk)); return buf; }
    if (vk >= 'A' && vk <= 'Z') { std::snprintf(buf, sizeof(buf), "%c", static_cast<char>(vk)); return buf; }
    if (vk >= VK_F1 && vk <= VK_F24) { std::snprintf(buf, sizeof(buf), "F%d", vk - VK_F1 + 1); return buf; }
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) { std::snprintf(buf, sizeof(buf), "Num %d", vk - VK_NUMPAD0); return buf; }
    std::snprintf(buf, sizeof(buf), "VK 0x%02X", vk & 0xFF);
    return buf;
}

int* g_captureTarget = nullptr;

static void DrawToasts()
{
    if (g_toasts.empty())
        return;
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    const auto now = std::chrono::steady_clock::now();
    g_toasts.erase(std::remove_if(g_toasts.begin(), g_toasts.end(),
                                  [&](const Toast& t) { return t.until <= now; }),
                   g_toasts.end());
    if (!dl)
        return;
    const ImGuiIO& io = ImGui::GetIO();
    float y = 64.f;
    for (const Toast& t : g_toasts)
    {
        const ImVec2 ts = ImGui::CalcTextSize(t.text.c_str());
        const float x = io.DisplaySize.x - ts.x - 34.f;
        dl->AddRectFilled(ImVec2(x - 10.f, y - 4.f), ImVec2(x + ts.x + 10.f, y + ts.y + 4.f),
                          IM_COL32(16, 18, 24, 210), 8.f);
        dl->AddRect(ImVec2(x - 10.f, y - 4.f), ImVec2(x + ts.x + 10.f, y + ts.y + 4.f),
                    IM_COL32(80, 140, 255, 200), 8.f, 0, 1.2f);
        dl->AddText(ImVec2(x, y), IM_COL32(240, 244, 255, 240), t.text.c_str());
        y += ts.y + 14.f;
    }
}

static void DrawESP(const GameState& g)
{
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    if (!dl || !g.valid)
        return;
    const Vec2 center{g.width * 0.5f, g.height * 0.5f};
    const float maxDist = g_settings.espXray ? 5000.f : g_settings.espMaxDistance;
    int drawn = 0;
    int aimIndex = -1;
    if (g_settings.espTargetHighlight && (g_settings.aimbot || g_settings.aimAssist || g_settings.triggerbot))
    {
        float bestDist = g_settings.aimbotFov;
        for (size_t ai = 0; ai < g.entities.size(); ++ai)
        {
            const PlayerEntity& ae = g.entities[ai];
            if (!ae.valid || ae.isLocal || ae.health <= 0.f)
                continue;
            Vec2 sc{};
            if (!g.worldToScreen(g_settings.aimbotBone == 0 ? ae.headPos : ae.pos, sc))
                continue;
            const float ddx = sc.x - center.x;
            const float ddy = sc.y - center.y;
            const float d = sqrtf(ddx * ddx + ddy * ddy);
            if (d < bestDist)
            {
                bestDist = d;
                aimIndex = static_cast<int>(ai);
            }
        }
    }
    for (size_t ei = 0; ei < g.entities.size(); ++ei)
    {
        const PlayerEntity& e = g.entities[ei];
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
        const bool isTarget = static_cast<int>(ei) == aimIndex;
        const float bx0 = left;
        const float by0 = top;
        const float bx1 = left + boxWidth;
        const float by1 = top + boxHeight;
        if (g_settings.espSnaplines)
            dl->AddLine(ImVec2(center.x, g.height), ImVec2(headScreen.x, by1), color, 1.2f);
        if (g_settings.espBoxFill)
            dl->AddRectFilled(ImVec2(bx0, by0), ImVec2(bx1, by1), (color & 0x00FFFFFFu) | 0x2E000000u);
        if (g_settings.espBoxes)
        {
            if (g_settings.espCornerBox)
            {
                const float cw = std::max(3.f, boxWidth * 0.28f);
                const float ch = std::max(3.f, boxHeight * 0.16f);
                const float th = isTarget ? 2.4f : 1.8f;
                const ImU32 shadow = IM_COL32(0, 0, 0, 190);
                auto corner = [&](float cx, float cy, float sx, float sy) {
                    dl->AddLine(ImVec2(cx, cy), ImVec2(cx + cw * sx, cy), shadow, th + 2.f);
                    dl->AddLine(ImVec2(cx, cy), ImVec2(cx, cy + ch * sy), shadow, th + 2.f);
                    dl->AddLine(ImVec2(cx, cy), ImVec2(cx + cw * sx, cy), color, th);
                    dl->AddLine(ImVec2(cx, cy), ImVec2(cx, cy + ch * sy), color, th);
                };
                corner(bx0, by0, 1.f, 1.f);
                corner(bx1, by0, -1.f, 1.f);
                corner(bx0, by1, 1.f, -1.f);
                corner(bx1, by1, -1.f, -1.f);
            }
            else
            {
                dl->AddRect(ImVec2(bx0, by0), ImVec2(bx1, by1), IM_COL32(0, 0, 0, 200), 0.f, 0, 3.f);
                dl->AddRect(ImVec2(bx0, by0), ImVec2(bx1, by1), color, 0.f, 0, isTarget ? 2.4f : 1.5f);
            }
            if (isTarget)
            {
                const float m = 5.f;
                dl->AddRect(ImVec2(bx0 - m, by0 - m), ImVec2(bx1 + m, by1 + m), IM_COL32(255, 210, 70, 230), 0.f, 0, 1.5f);
                const float tri = 6.f;
                const float ty = by0 - m - 4.f;
                dl->AddTriangleFilled(ImVec2(headScreen.x, ty), ImVec2(headScreen.x - tri, ty - tri * 1.6f),
                                      ImVec2(headScreen.x + tri, ty - tri * 1.6f), IM_COL32(255, 210, 70, 235));
            }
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
        if (g_settings.espArmor && e.maxArmor > 0.f)
        {
            const float frac = std::clamp(e.armor / e.maxArmor, 0.f, 1.f);
            const float barW = 4.f;
            const float bx = left - barW * 2.f - 6.f;
            dl->AddRectFilled(ImVec2(bx, top), ImVec2(bx + barW, top + boxHeight), IM_COL32(0, 0, 0, 200));
            dl->AddRectFilled(ImVec2(bx, top + boxHeight * (1.f - frac)), ImVec2(bx + barW, top + boxHeight),
                              IM_COL32(80, 160, 255, 255));
        }
        if (g_settings.espXray)
        {
            dl->AddRect(ImVec2(left - 2.f, top - 2.f), ImVec2(left + boxWidth + 2.f, top + boxHeight + 2.f),
                        IM_COL32(0, 255, 255, 220), 0.f, 0, 1.5f);
            dl->AddLine(ImVec2(center.x, center.y), ImVec2(headScreen.x, headScreen.y), IM_COL32(0, 255, 255, 90), 1.f);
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
    if (g_settings.espItemEsp)
    {
        for (const WorldMarker& m : g.items)
        {
            Vec2 s{};
            if (!g.worldToScreen(m.pos, s))
                continue;
            const float dist = (m.pos - g.local.pos).length();
            if (dist > maxDist)
                continue;
            dl->AddCircleFilled(ImVec2(s.x, s.y), 4.f, IM_COL32(255, 220, 60, 230));
            dl->AddCircle(ImVec2(s.x, s.y), 6.f, IM_COL32(0, 0, 0, 200), 0, 1.5f);
            char buf[96];
            std::snprintf(buf, sizeof(buf), "%s [%dm]", m.name.c_str(), static_cast<int>(dist));
            dl->AddText(ImVec2(s.x + 8.f, s.y - 6.f), IM_COL32(255, 240, 160, 230), buf);
        }
    }
    if (g_settings.espNpcEsp)
    {
        for (const WorldMarker& m : g.npcs)
        {
            Vec2 s{};
            if (!g.worldToScreen(m.pos, s))
                continue;
            const float dist = (m.pos - g.local.pos).length();
            if (dist > maxDist)
                continue;
            dl->AddCircle(ImVec2(s.x, s.y), 5.f, IM_COL32(255, 150, 40, 230), 0, 1.5f);
            char buf[128];
            std::snprintf(buf, sizeof(buf), "%s %d/%d [%dm]", m.name.c_str(), static_cast<int>(m.health),
                          static_cast<int>(m.maxHealth), static_cast<int>(dist));
            dl->AddText(ImVec2(s.x + 8.f, s.y - 6.f), IM_COL32(255, 190, 120, 230), buf);
        }
    }
    if (g_settings.espBossEsp)
    {
        for (const WorldMarker& m : g.bosses)
        {
            Vec2 s{};
            if (!g.worldToScreen(m.pos, s))
                continue;
            const float dist = (m.pos - g.local.pos).length();
            dl->AddCircle(ImVec2(s.x, s.y), 10.f, IM_COL32(255, 60, 60, 240), 0, 2.f);
            char buf[128];
            std::snprintf(buf, sizeof(buf), "BOSS %s %d/%d [%dm]", m.name.c_str(), static_cast<int>(m.health),
                          static_cast<int>(m.maxHealth), static_cast<int>(dist));
            dl->AddText(ImVec2(s.x + 12.f, s.y - 8.f), IM_COL32(255, 90, 90, 240), buf);
            if (m.maxHealth > 0.f)
            {
                const float frac = std::clamp(m.health / m.maxHealth, 0.f, 1.f);
                dl->AddRectFilled(ImVec2(s.x - 30.f, s.y + 14.f), ImVec2(s.x + 30.f, s.y + 18.f), IM_COL32(0, 0, 0, 200));
                dl->AddRectFilled(ImVec2(s.x - 30.f, s.y + 14.f), ImVec2(s.x - 30.f + 60.f * frac, s.y + 18.f),
                                  IM_COL32(255, 60, 60, 240));
            }
        }
    }
    if (g_settings.espProjectileEsp)
    {
        for (const WorldMarker& m : g.projectiles)
        {
            Vec2 s{};
            if (!g.worldToScreen(m.pos, s))
                continue;
            dl->AddCircleFilled(ImVec2(s.x, s.y), 5.f, IM_COL32(255, 60, 60, 240));
            dl->AddText(ImVec2(s.x + 8.f, s.y - 6.f), IM_COL32(255, 120, 120, 230), m.name.c_str());
        }
    }
    if (g_settings.espSoundEsp || g_settings.espFootstepEsp)
    {
        for (const WorldMarker& m : g.sounds)
        {
            const std::string lower = ToLower(m.name);
            const bool footstep = lower.find("step") != std::string::npos || lower.find("foot") != std::string::npos;
            if (g_settings.espFootstepEsp && !g_settings.espSoundEsp && !footstep)
                continue;
            if (g_settings.espSoundEsp && !g_settings.espFootstepEsp && footstep)
                continue;
            Vec2 s{};
            if (!g.worldToScreen(m.pos, s))
                continue;
            const float dist = (m.pos - g.local.pos).length();
            if (dist > maxDist)
                continue;
            dl->AddCircle(ImVec2(s.x, s.y), 8.f, IM_COL32(240, 240, 255, 220), 0, 1.5f);
            dl->AddCircleFilled(ImVec2(s.x, s.y), 2.f, IM_COL32(240, 240, 255, 220));
            char buf[128];
            std::snprintf(buf, sizeof(buf), "%s [%dm]", m.name.c_str(), static_cast<int>(dist));
            dl->AddText(ImVec2(s.x + 10.f, s.y - 6.f), IM_COL32(230, 230, 250, 220), buf);
        }
    }
    if (g_settings.espSpectate)
    {
        int index = 0;
        for (const PlayerEntity& e : g.entities)
        {
            if (!e.valid || e.isLocal)
                continue;
            if (index == g_settings.spectateIndex)
            {
                char buf[128];
                std::snprintf(buf, sizeof(buf), "Spectating: %s", e.name.c_str());
                const ImVec2 ts = ImGui::CalcTextSize(buf);
                dl->AddText(ImVec2(center.x - ts.x * 0.5f, 40.f), IM_COL32(0, 0, 0, 220), buf);
                dl->AddText(ImVec2(center.x - ts.x * 0.5f - 1.f, 39.f), IM_COL32(120, 220, 255, 255), buf);
                break;
            }
            ++index;
        }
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
    if (g_settings.showFovCircle && (g_settings.aimbot || g_settings.aimAssist || g_settings.triggerbot))
    {
        const float r = g_settings.aimbotFov;
        dl->AddCircle(ImVec2(center.x, center.y), r, IM_COL32(0, 0, 0, 120), 96, 3.f);
        dl->AddCircle(ImVec2(center.x, center.y), r, IM_COL32(90, 160, 255, 200), 96, 1.4f);
    }
    if (g_settings.showCrosshair)
    {
        const float len = 6.f, gap = 3.f;
        const ImU32 cc = IM_COL32(240, 244, 255, 220);
        const ImU32 cs = IM_COL32(0, 0, 0, 180);
        dl->AddLine(ImVec2(center.x - gap - len, center.y), ImVec2(center.x - gap, center.y), cs, 3.f);
        dl->AddLine(ImVec2(center.x + gap, center.y), ImVec2(center.x + gap + len, center.y), cs, 3.f);
        dl->AddLine(ImVec2(center.x, center.y - gap - len), ImVec2(center.x, center.y - gap), cs, 3.f);
        dl->AddLine(ImVec2(center.x, center.y + gap), ImVec2(center.x, center.y + gap + len), cs, 3.f);
        dl->AddLine(ImVec2(center.x - gap - len, center.y), ImVec2(center.x - gap, center.y), cc, 1.5f);
        dl->AddLine(ImVec2(center.x + gap, center.y), ImVec2(center.x + gap + len, center.y), cc, 1.5f);
        dl->AddLine(ImVec2(center.x, center.y - gap - len), ImVec2(center.x, center.y - gap), cc, 1.5f);
        dl->AddLine(ImVec2(center.x, center.y + gap), ImVec2(center.x, center.y + gap + len), cc, 1.5f);
    }
    if (g_settings.showWatermark)
    {
        char wm[160];
        std::snprintf(wm, sizeof(wm), "Forma External v%s  |  %.0f FPS  |  %zu players  |  place %llu", kVersion,
                      g_fps.load(), g.entities.size(), static_cast<unsigned long long>(g.placeId));
        const ImVec2 ts = ImGui::CalcTextSize(wm);
        const ImVec2 p(g.width - ts.x - 16.f, 14.f);
        dl->AddRectFilled(ImVec2(p.x - 8.f, p.y - 4.f), ImVec2(p.x + ts.x + 8.f, p.y + ts.y + 4.f),
                          IM_COL32(12, 14, 20, 170), 7.f);
        dl->AddText(ImVec2(p.x + 1.f, p.y + 1.f), IM_COL32(0, 0, 0, 200), wm);
        dl->AddText(p, IM_COL32(232, 238, 250, 240), wm);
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

static void KeyRow(const char* label, const char* desc, int& vk)
{
    const float h = desc ? 58.f : 46.f;
    RowBegin(label, desc, h);
    const bool capturing = g_captureTarget == &vk;
    const char* name = capturing ? "press a key..." : VkName(vk);
    const ImVec2 ts = ImGui::CalcTextSize(name);
    const float bw = std::max(132.f, ts.x + 30.f);
    RowPlace(bw, 30.f);
    char id[160];
    std::snprintf(id, sizeof(id), "%s##key", name);
    if (PillButton(id, bw))
        g_captureTarget = capturing ? nullptr : &vk;
    if (ImGui::IsItemClicked(ImGuiMouseButton_Right))
    {
        vk = 0;
        if (g_captureTarget == &vk)
            g_captureTarget = nullptr;
    }
    RowEnd();
}

static void CloseMenuUi()
{
    g_menuOpen.store(false);
    SaveConfig();
    if (g_overlayHwnd)
        SetClickThrough(g_overlayHwnd, true);
    if (g_robloxHwnd && IsWindow(g_robloxHwnd))
        SetForegroundWindow(g_robloxHwnd);
}

static void PageHeader(const char* title, const char* sub)
{
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    dl->AddText(g_fontTitle, 26.f, p, g_th.text, title);
    dl->AddText(g_fontSmall, 14.f, ImVec2(p.x + 1.f, p.y + 37.f), g_th.dim, sub);
    ImGui::Dummy(ImVec2(1.f, 70.f));
}

static void DrawMenu()
{
    if (!g_menuOpen.load())
        return;
    ImGuiIO& io = ImGui::GetIO();
    const float menuW = std::min(960.f, std::max(520.f, io.DisplaySize.x - 24.f));
    const float menuH = std::min(640.f, std::max(360.f, io.DisplaySize.y - 24.f));
    ImGui::SetNextWindowSize(ImVec2(menuW, menuH), ImGuiCond_Always);
    if (g_centerMenu)
    {
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        g_centerMenu = false;
    }
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 16.f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImGui::ColorConvertU32ToFloat4(g_th.windowBg));
    ImGui::Begin("##forma", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    {
        const ImVec2 wpos = ImGui::GetWindowPos();
        const ImVec2 wsz = ImGui::GetWindowSize();
        if (wpos.x < 0.f || wpos.y < 0.f || wpos.x + wsz.x > io.DisplaySize.x + 0.5f || wpos.y + wsz.y > io.DisplaySize.y + 0.5f)
            ImGui::SetWindowPos(ImVec2(std::max(0.f, (io.DisplaySize.x - wsz.x) * 0.5f), std::max(0.f, (io.DisplaySize.y - wsz.y) * 0.5f)));
    }
    const ImVec2 wp = ImGui::GetWindowPos();
    const ImVec2 ws = ImGui::GetWindowSize();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float headerH = 64.f, footerH = 56.f, sideW = 212.f;
    const float bodyH = ws.y - headerH - footerH;

    // ---- title bar ----
    ImGui::SetCursorPos(ImVec2(0, 0));
    ImGui::InvisibleButton("##titlebar", ImVec2(ws.x, headerH));
    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left))
        ImGui::SetWindowPos(ImVec2(wp.x + io.MouseDelta.x, wp.y + io.MouseDelta.y));
    const float midY = wp.y + headerH * 0.5f;
    const ImVec2 brandP(wp.x + 28.f, midY);
    dl->AddRectFilled(ImVec2(brandP.x - 14.f, brandP.y - 14.f), ImVec2(brandP.x + 14.f, brandP.y + 14.f), g_th.accent, 8.f);
    dl->AddText(g_fontBrand, 18.f, ImVec2(brandP.x - 5.f, brandP.y - 12.f), g_th.windowBg, "F");
    SpacedText(dl, g_fontBrand, 15.5f, ImVec2(brandP.x + 24.f, brandP.y - 11.f), g_th.text, "FORMA", 2.6f);
    {
        const bool attached = g_attached.load();
        const char* stTxt = attached ? "Attached" : "Waiting";
        const float stW = g_fontSmall->CalcTextSizeA(13.5f, 1e30f, 0.f, stTxt).x;
        const float stX = wp.x + ws.x - 104.f - stW;
        dl->AddCircleFilled(ImVec2(stX - 13.f, midY), 4.f, attached ? g_th.okDot : g_th.warnDot);
        dl->AddText(g_fontSmall, 13.5f, ImVec2(stX, midY - 9.f), g_th.dim, stTxt);
        ImGui::SetCursorPos(ImVec2(ws.x - 46.f, headerH * 0.5f - 16.f));
        ImGui::InvisibleButton("##close", ImVec2(32.f, 32.f));
        const bool ch = ImGui::IsItemHovered();
        const ImVec2 ca = ImGui::GetItemRectMin(), cb = ImGui::GetItemRectMax();
        if (ch)
            dl->AddRectFilled(ca, cb, g_th.navActive, 8.f);
        const ImVec2 cc((ca.x + cb.x) * 0.5f, (ca.y + cb.y) * 0.5f);
        dl->AddLine(ImVec2(cc.x - 5.f, cc.y - 5.f), ImVec2(cc.x + 5.f, cc.y + 5.f), g_th.text, 1.8f);
        dl->AddLine(ImVec2(cc.x + 5.f, cc.y - 5.f), ImVec2(cc.x - 5.f, cc.y + 5.f), g_th.text, 1.8f);
        if (ImGui::IsItemClicked())
            CloseMenuUi();
    }
    dl->AddLine(ImVec2(wp.x, wp.y + headerH), ImVec2(wp.x + ws.x, wp.y + headerH), g_th.headerLine, 1.f);

    // ---- sidebar ----
    ImGui::SetCursorPos(ImVec2(0, headerH));
    ImGui::BeginChild("##side", ImVec2(sideW, bodyH), false, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    {
        ImDrawList* sdl = ImGui::GetWindowDrawList();
        const ImVec2 sp = ImGui::GetWindowPos();
        sdl->AddRectFilled(sp, ImVec2(sp.x + sideW, sp.y + bodyH), g_th.sideBg);
        sdl->AddLine(ImVec2(sp.x + sideW - 1.f, sp.y), ImVec2(sp.x + sideW - 1.f, sp.y + bodyH), g_th.headerLine, 1.f);
        static const char* kNav[] = {"Home", "Aimbot", "Visuals", "Movement", "Automation", "Farming", "State", "Scripts", "Dev", "Keybinds", "Settings"};
        static const int kNavIcon[] = {IC_HOME, IC_AIM, IC_EYE, IC_MOVE, IC_AUTO, IC_FARM, IC_STATE, IC_TERMINAL, IC_CODE, IC_KEY, IC_GEAR};
        float ny = 8.f;
        for (int i = 0; i < 11; ++i)
        {
            ImGui::SetCursorPos(ImVec2(12.f, ny));
            ImGui::PushID(i);
            const bool clicked = ImGui::InvisibleButton("##nav", ImVec2(sideW - 24.f, 40.f));
            const bool hovered = ImGui::IsItemHovered();
            const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
            const bool active = g_page == i;
            if (active)
                sdl->AddRectFilled(a, b, g_th.navActive, 10.f);
            else if (hovered)
                sdl->AddRectFilled(a, b, g_th.navHover, 10.f);
            if (active)
                sdl->AddRectFilled(ImVec2(sp.x + 4.f, a.y + 11.f), ImVec2(sp.x + 7.f, b.y - 11.f), g_th.navAccent, 1.5f);
            const ImU32 ic = active ? g_th.text : g_th.dim;
            DrawIcon(sdl, kNavIcon[i], ImVec2(a.x + 26.f, a.y + 20.f), ic);
            sdl->AddText(g_fontBold, 16.f, ImVec2(a.x + 50.f, a.y + 9.f), active ? g_th.text : g_th.dim, kNav[i]);
            if (clicked)
                g_page = i;
            ImGui::PopID();
            ny += 42.f;
        }
    }
    ImGui::EndChild();

    // ---- content ----
    ImGui::SetCursorPos(ImVec2(sideW, headerH));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(30.f, 24.f));
    ImGui::BeginChild("##content", ImVec2(ws.x - sideW, bodyH), false);
    ImGui::PopStyleVar();
    {
        ImGui::PushStyleColor(ImGuiCol_Text, g_th.textV);
        if (g_page == 0)
        {
            PageHeader("Home", "Quick controls and session status");
            CardScope c = CardBegin("Quick toggles", "Most used switches in one place");
            ToggleRow("ESP", "Player boxes, names and health bars", &g_settings.esp);
            ToggleRow("Aimbot", "Hold X2 to lock onto the nearest target", &g_settings.aimbot);
            ToggleRow("Triggerbot", "Hold X1 to fire when a target is under the crosshair", &g_settings.triggerbot);
            ToggleRow("Silent aim", "Lua aim assist through the module", &g_settings.silentAim);
            ToggleRow("Kill aura", "Damage players within range", &g_settings.killAura);
            ToggleRow("Auto farm", "Collect and repeat nearby objectives", &g_settings.autoFarm);
            ToggleRow("Fly", "WASD to move, Space and Shift for up and down", &g_settings.fly);
            ToggleRow("Noclip", "Walk through walls and parts", &g_settings.noclip);
            ToggleRow("Anti-AFK", "Keep the session alive while idle", &g_settings.antiAfk);
            ToggleRow("God mode", "Lua health lock through the module", &g_settings.godMode);
            ToggleRow("Remote spy", "Log remote calls in the Dev tab", &g_settings.remoteSpy);
            ToggleRow("Stream proof", "Hide the overlay from screen capture", &g_settings.streamProof);
            CardEnd(c);

            CardScope c2 = CardBegin("Session", "Attached client and local player");
            {
                char pidBuf[32]{};
                std::snprintf(pidBuf, sizeof(pidBuf), "%lu", static_cast<unsigned long>(g_attachedPid.load()));
                char fpsBuf[32]{};
                std::snprintf(fpsBuf, sizeof(fpsBuf), "%.0f FPS", g_fps.load());
                InfoRow("Process", "Attached Roblox client", g_attached.load() ? pidBuf : "not attached");
                InfoRow("Frame rate", "Overlay render rate", fpsBuf);
                std::string pname = "-", pp = "-", ph = "-";
                {
                    std::lock_guard<std::mutex> lock(g_gameMutex);
                    if (g_game.valid)
                    {
                        pname = g_game.local.name;
                        char b[64];
                        std::snprintf(b, sizeof(b), "%.1f, %.1f, %.1f", g_game.local.pos.x, g_game.local.pos.y, g_game.local.pos.z);
                        pp = b;
                        std::snprintf(b, sizeof(b), "%.0f / %.0f", g_game.local.health, g_game.local.maxHealth);
                        ph = b;
                    }
                }
                InfoRow("Local player", "Display name in the game", pname.c_str());
                InfoRow("Position", "World coordinates", pp.c_str());
                InfoRow("Health", "Current and maximum", ph.c_str());
            }
            if (ActionRow("Copy position", "Put the local position on the clipboard", "Copy"))
            {
                std::lock_guard<std::mutex> lock(g_gameMutex);
                if (g_game.valid)
                {
                    char buf[128];
                    std::snprintf(buf, sizeof(buf), "%.2f, %.2f, %.2f", g_game.local.pos.x, g_game.local.pos.y, g_game.local.pos.z);
                    g_rt.scriptResult = buf;
                    Notify(std::string("Position copied: ") + buf);
                }
            }
            if (ActionRow("Rejoin", "Reconnect to the same server", "Rejoin"))
                g_rt.pendingAction = "rejoin";
            if (ActionRow("Unload", "Close the overlay and exit", "Unload"))
                g_running.store(false);
            CardEnd(c2);
        }
        else if (g_page == 1)
        {
            PageHeader("Aimbot", "Aim, trigger and combat helpers");
            CardScope c = CardBegin("Aim", "Target selection and movement");
            ToggleRow("Aimbot", "Hold X2 to aim at the selected bone", &g_settings.aimbot);
            ToggleRow("Sticky aim", "Keep the current target until it leaves FOV", &g_settings.aimbotSticky);
            ToggleRow("Team check", "Skip players on your own team", &g_settings.aimbotTeamCheck);
            ToggleRow("Visibility check", "Only target players you can see", &g_settings.aimbotVisibility);
            ToggleRow("Prediction", "Lead moving targets", &g_settings.aimbotPrediction);
            SliderRow("Prediction factor", "How far ahead to lead the target", &g_settings.aimbotPredictionFactor, 0.f, 3.f, "%.2f");
            ToggleRow("Projectile aim", "Compensate for projectile travel", &g_settings.projectileAim);
            SliderRow("Projectile speed", "Speed used for the lead calculation", &g_settings.projectileSpeed, 50.f, 2000.f, "%.0f");
            SliderRow("Aimbot FOV", "Radius in pixels around the crosshair", &g_settings.aimbotFov, 10.f, 600.f, "%.0f");
            SliderRow("Smoothing", "Higher is slower and smoother", &g_settings.aimbotSmoothing, 1.f, 30.f, "%.1f");
            ComboRow("Bone", "Body part the aimbot locks onto", &g_settings.aimbotBone, "Head\0Torso\0");
            CardEnd(c);
            CardScope c2 = CardBegin("Assist", "Soft aim and triggerbot");
            ToggleRow("Aim assist", "Hold LMB for a gentle pull toward the target", &g_settings.aimAssist);
            SliderRow("Aim assist strength", "How hard the assist pulls", &g_settings.aimAssistStrength, 0.05f, 1.f, "%.2f");
            ToggleRow("Triggerbot", "Hold X1 to fire when a target is under the crosshair", &g_settings.triggerbot);
            SliderRow("Trigger delay", "Milliseconds before the shot fires", &g_settings.triggerbotDelay, 0.f, 500.f, "%.0f ms");
            ToggleRow("Rapid fire", "Hold X2 to repeat clicks", &g_settings.rapidFire);
            SliderRow("Rapid fire delay", "Milliseconds between clicks", &g_settings.rapidFireDelay, 10.f, 500.f, "%.0f ms");
            CardEnd(c2);
            CardScope c3 = CardBegin("Lua combat", "Sent through the Forma module bridge");
            ToggleRow("Silent aim", "Redirect shots toward the nearest target", &g_settings.silentAim);
            SliderRow("Silent range", "Maximum target distance", &g_settings.silentRange, 50.f, 2000.f, "%.0f");
            ToggleRow("Hitbox expander", "Enlarge enemy hitboxes", &g_settings.hitboxExpander);
            SliderRow("Hitbox size", "Multiplier applied to the hitbox", &g_settings.hitboxSize, 2.f, 40.f, "%.0f");
            ToggleRow("Melee reach", "Extend melee range", &g_settings.meleeReach);
            SliderRow("Melee reach size", "Extended reach value", &g_settings.meleeReachValue, 5.f, 80.f, "%.0f");
            ToggleRow("Kill aura", "Damage players within range", &g_settings.killAura);
            SliderRow("Kill aura range", "Radius around the local player", &g_settings.killAuraRange, 5.f, 80.f, "%.0f");
            ToggleRow("Auto block", "Hold F to block incoming attacks", &g_settings.autoBlock);
            ToggleRow("Auto parry", "Tap F when an attack lands", &g_settings.autoParry);
            ToggleRow("Auto dodge", "Tap Space when an attack lands", &g_settings.autoDodge);
            ToggleRow("No recoil", "Remove weapon recoil", &g_settings.noRecoil);
            ToggleRow("Auto equip best", "Equip the strongest tool in the inventory", &g_settings.autoEquipBest);
            ToggleRow("Auto reload", "Reload when the magazine is low", &g_settings.autoReload);
            ToggleRow("Auto heal", "Use healing items at low health", &g_settings.autoHeal);
            ToggleRow("Auto potion", "Drink a potion under the threshold", &g_settings.autoPotion);
            IntInputRow("Potion key VK", "Virtual key code used for potions", &g_settings.autoPotionVk);
            SliderRow("Potion threshold", "Health percent that triggers a potion", &g_settings.autoPotionThreshold, 5.f, 95.f, "%.0f%%");
            ToggleRow("Instant respawn", "Respawn without the delay", &g_settings.instantRespawn);
            CardEnd(c3);
        }
        else if (g_page == 2)
        {
            PageHeader("Visuals", "ESP, overlays and world modifiers");
            CardScope c = CardBegin("ESP", "Player markers drawn over the game");
            ToggleRow("ESP", "Master switch for player markers", &g_settings.esp);
            ToggleRow("Boxes", "Draw a box around each player", &g_settings.espBoxes);
            ToggleRow("Corner boxes", "Bracket style boxes instead of full outlines", &g_settings.espCornerBox);
            ToggleRow("Box fill", "Translucent fill inside the box", &g_settings.espBoxFill);
            ToggleRow("Snaplines", "Line from the bottom of the screen to each player", &g_settings.espSnaplines);
            ToggleRow("Highlight aim target", "Yellow bracket and arrow on the current target", &g_settings.espTargetHighlight);
            ToggleRow("Names", "Show player names above the box", &g_settings.espNames);
            ToggleRow("Health bars", "Vertical bar beside the box", &g_settings.espHealth);
            ToggleRow("Armor bars", "Second bar for armor", &g_settings.espArmor);
            ToggleRow("Distance", "Distance in meters under the box", &g_settings.espDistance);
            ToggleRow("Team colors", "Tint markers with the player team color", &g_settings.espTeamColor);
            ToggleRow("Skeleton", "Bone lines for each player", &g_settings.espSkeleton);
            ToggleRow("Head dot", "Dot on the head position", &g_settings.espHeadDot);
            ToggleRow("Offscreen arrows", "Arrow pointing to players outside the view", &g_settings.espOffscreen);
            ToggleRow("X-ray", "Brighter markers through walls", &g_settings.espXray);
            ToggleRow("Chams", "Highlight character parts", &g_settings.espChams);
            SliderRow("Max ESP distance", "Players beyond this are ignored", &g_settings.espMaxDistance, 100.f, 10000.f, "%.0f");
            CardEnd(c);
            CardScope c2 = CardBegin("Overlay", "Screen overlays and tracking");
            ToggleRow("Aimbot FOV circle", "Show the aimbot radius around the crosshair", &g_settings.showFovCircle);
            ToggleRow("Crosshair", "Static crosshair at screen center", &g_settings.showCrosshair);
            ToggleRow("Watermark", "Version, FPS, players and place", &g_settings.showWatermark);
            ToggleRow("Radar", "Circular radar in the bottom left", &g_settings.espRadar);
            ToggleRow("Player tracker", "List of players and distances", &g_settings.espTracker);
            ToggleRow("Waypoints", "Mark waypoints in the world", &g_settings.espWaypoints);
            ToggleRow("Spectate player", "Follow another player", &g_settings.espSpectate);
            IntSliderRow("Spectate index", "Player index in the entity list", &g_settings.spectateIndex, 0, 32);
            CardEnd(c2);
            CardScope c3 = CardBegin("World", "Environment and camera modifiers");
            ToggleRow("Fullbright", "Brighten the whole map", &g_settings.espFullbright);
            ToggleRow("No fog", "Remove distance fog", &g_settings.espNoFog);
            ToggleRow("No flash / smoke", "Remove flash and smoke effects", &g_settings.espNoFlash);
            ToggleRow("Full map reveal", "Reveal the map and hidden markers", &g_settings.espMapReveal);
            ToggleRow("FOV changer", "Override the camera field of view", &g_settings.espFovChanger);
            SliderRow("FOV", "Field of view in degrees", &g_settings.espFovValue, 30.f, 140.f, "%.0f");
            ToggleRow("Camera zoom unlock", "Remove the zoom limit", &g_settings.espZoomUnlock);
            SliderRow("Max zoom", "Maximum zoom distance", &g_settings.espZoomValue, 100.f, 5000.f, "%.0f");
            ToggleRow("Third person unlock", "Allow third person anywhere", &g_settings.espThirdPerson);
            ToggleRow("Freecam", "Detached camera", &g_settings.espFreecam);
            SliderRow("Freecam speed", "Camera movement speed", &g_settings.espFreecamSpeed, 10.f, 300.f, "%.0f");
            CardEnd(c3);
            CardScope c4 = CardBegin("World markers", "Items, NPCs, bosses and sounds");
            ToggleRow("Sound ESP", "Ring markers on sound events", &g_settings.espSoundEsp);
            ToggleRow("Footstep ESP", "Ring markers on footsteps", &g_settings.espFootstepEsp);
            ToggleRow("Projectile ESP", "Mark incoming projectiles", &g_settings.espProjectileEsp);
            ToggleRow("Dropped item ESP", "Mark dropped items with names", &g_settings.espItemEsp);
            ToggleRow("NPC ESP", "Mark NPCs with health", &g_settings.espNpcEsp);
            ToggleRow("Boss ESP / timer", "Mark bosses with a health bar", &g_settings.espBossEsp);
            CardEnd(c4);
        }
        else if (g_page == 3)
        {
            PageHeader("Movement", "Speed, jump and flight modifiers");
            CardScope c = CardBegin("Ground", "Walking, jumping and simulation pace");
            ToggleRow("Walkspeed", "Override walk speed", &g_settings.walkspeed);
            SliderRow("Walkspeed value", "Studs per second", &g_settings.walkspeedValue, 1.f, 500.f, "%.0f");
            ToggleRow("Jump power", "Override jump power", &g_settings.jumpPower);
            SliderRow("Jump power value", "Jump strength", &g_settings.jumpPowerValue, 1.f, 500.f, "%.0f");
            ToggleRow("High jump", "Boosted jump for one press", &g_settings.highJump);
            SliderRow("High jump power", "Jump strength used for high jump", &g_settings.highJumpValue, 50.f, 1000.f, "%.0f");
            ToggleRow("Infinite jump", "Remove the jump cooldown", &g_settings.infiniteJump);
            ToggleRow("Bunny hop", "Auto jump while moving", &g_settings.bhop);
            ToggleRow("Ladder speed", "Faster ladder climbing", &g_settings.ladderSpeed);
            SliderRow("Ladder speed value", "Climb speed", &g_settings.ladderSpeedValue, 10.f, 300.f, "%.0f");
            ToggleRow("Anti-fling", "Cancel fling velocity", &g_settings.antiFling);
            ToggleRow("Anti-ragdoll", "Ignore ragdoll states", &g_settings.antiRagdoll);
            ToggleRow("No fall damage", "Remove fall damage", &g_settings.noFallDamage);
            ToggleRow("Slow motion", "Cap the frame rate to slow the game", &g_settings.slowMotion);
            SliderRow("Max FPS", "Frame cap used for slow motion", &g_settings.slowMotionFps, 5.f, 240.f, "%.0f");
            CardEnd(c);
            CardScope c2 = CardBegin("Air", "Flight and gravity");
            ToggleRow("Fly", "WASD to move, Space and Shift for up and down", &g_settings.fly);
            SliderRow("Fly speed", "Movement speed while flying", &g_settings.flySpeed, 5.f, 300.f, "%.0f");
            ToggleRow("Moon jump", "Low gravity jumps", &g_settings.moonJump);
            SliderRow("Moon gravity", "Gravity used for moon jump", &g_settings.moonJumpGravity, 1.f, 196.f, "%.1f");
            ToggleRow("Gravity", "Override world gravity", &g_settings.gravity);
            SliderRow("Gravity value", "Gravity in studs per second squared", &g_settings.gravityValue, 10.f, 1000.f, "%.0f");
            ToggleRow("Noclip", "Walk through walls and parts", &g_settings.noclip);
            CardEnd(c2);
            CardScope c3 = CardBegin("Network", "Latency tricks and teleports");
            ToggleRow("Desync / fake lag", "Delay outgoing packets", &g_settings.desync);
            SliderRow("Desync delay", "Delay in milliseconds", &g_settings.desyncDelay, 10.f, 1000.f, "%.0f ms");
            ToggleRow("Anti-kick", "Swallow kick requests", &g_settings.antiKick);
            SliderRow("Teleport offset", "Vertical offset added to teleports", &g_settings.teleportOffset, 0.f, 20.f, "%.1f");
            if (ActionRow("Teleport to waypoint", "Move to the newest waypoint", "Go"))
                g_rt.pendingAction = "tp_waypoint";
            if (ActionRow("Teleport to player", "Move to the selected player", "Go"))
                g_rt.pendingAction = "tp_player";
            if (ActionRow("Teleport to cursor", "Move to the cursor world position", "Go"))
                g_rt.pendingAction = "tp_cursor";
            CardEnd(c3);
        }
        else if (g_page == 4)
        {
            PageHeader("Automation", "Clickers, macros and loops");
            CardScope c = CardBegin("Input", "Automatic input and anti-idle");
            ToggleRow("Auto clicker", "Repeat left clicks", &g_settings.autoClicker);
            SliderRow("Click delay", "Milliseconds between clicks", &g_settings.autoClickerDelay, 10.f, 2000.f, "%.0f ms");
            ToggleRow("Anti-AFK", "Keep the session alive while idle", &g_settings.antiAfk);
            ToggleRow("Auto press key", "Press a key on a timer", &g_settings.autoPressKey);
            IntInputRow("Key VK", "Virtual key code to press", &g_settings.autoPressVk);
            SliderRow("Press delay", "Milliseconds between presses", &g_settings.autoPressDelay, 50.f, 10000.f, "%.0f ms");
            ToggleRow("Tool spam", "Cycle tools 1 to 9", &g_settings.toolSpam);
            ToggleRow("Spinbot", "Rotate the character", &g_settings.spinbot);
            SliderRow("Spin speed", "Rotation speed", &g_settings.spinbotSpeed, 1.f, 50.f, "%.1f");
            ToggleRow("Animation speed", "Override animation speed", &g_settings.animationSpeed);
            SliderRow("Animation speed value", "Playback multiplier", &g_settings.animationSpeedValue, 0.1f, 10.f, "%.2f");
            ToggleRow("Emote spam", "Repeat an emote", &g_settings.emoteSpam);
            {
                static char emoteBuf[64]{};
                if (emoteBuf[0] == '\0')
                    std::snprintf(emoteBuf, sizeof(emoteBuf), "%s", g_settings.emoteName.c_str());
                bool ch = false;
                TextInputRow("Emote name", "Emote text sent through the bridge", emoteBuf, sizeof(emoteBuf), &ch);
                if (ch)
                    g_settings.emoteName = emoteBuf;
            }
            ToggleRow("Auto parkour", "Chain jumps and climbs", &g_settings.autoParkour);
            CardEnd(c);
            CardScope c2 = CardBegin("Macros", "Record and replay input");
            if (ActionRow("Record macro", "Capture keys and mouse input", g_settings.macroRecording ? "Stop" : "Record"))
                g_settings.macroRecording = !g_settings.macroRecording;
            if (ActionRow("Play macro", "Replay the recorded events", "Play"))
            {
                g_rt.macroIndex = 0;
                g_settings.macroPlaying = true;
            }
            {
                char b[32];
                std::snprintf(b, sizeof(b), "%zu events", g_macro.size());
                InfoRow("Recorded input", "Events stored in the current macro", b);
            }
            CardEnd(c2);
        }
        else if (g_page == 5)
        {
            PageHeader("Farming", "Collection, quests and economy helpers");
            CardScope c = CardBegin("Farming", "Automatic collection and movement");
            ToggleRow("Auto farm", "Collect and repeat nearby objectives", &g_settings.autoFarm);
            SliderRow("Farm range", "Radius searched for objectives", &g_settings.farmRange, 10.f, 500.f, "%.0f");
            SliderRow("Farm speed", "Movement speed while farming", &g_settings.farmSpeed, 5.f, 200.f, "%.0f");
            ToggleRow("Auto collect", "Pick up nearby drops", &g_settings.autoCollect);
            SliderRow("Collect range", "Radius for auto collect", &g_settings.collectRange, 10.f, 500.f, "%.0f");
            ToggleRow("Item magnet", "Pull items toward the player", &g_settings.itemMagnet);
            SliderRow("Magnet range", "Radius for the item magnet", &g_settings.magnetRange, 5.f, 200.f, "%.0f");
            ToggleRow("Auto interact", "Trigger prompts automatically", &g_settings.autoInteract);
            SliderRow("Interact range", "Radius for prompt interaction", &g_settings.interactRange, 5.f, 100.f, "%.0f");
            CardEnd(c);
            CardScope c2 = CardBegin("Economy", "Quests, upgrades and rolls");
            ToggleRow("Auto quest", "Accept and finish quests", &g_settings.autoQuest);
            ToggleRow("Auto claim daily", "Claim daily rewards", &g_settings.autoClaim);
            ToggleRow("Auto buy", "Buy configured items", &g_settings.autoBuy);
            ToggleRow("Auto upgrade", "Buy upgrades when affordable", &g_settings.autoUpgrade);
            ToggleRow("Auto roll", "Roll gacha or rewards", &g_settings.autoRoll);
            ToggleRow("Auto hatch eggs", "Hatch eggs automatically", &g_settings.autoHatch);
            ToggleRow("Auto rebirth", "Rebirth when possible", &g_settings.autoRebirth);
            ToggleRow("Auto sell", "Sell items at a vendor", &g_settings.autoSell);
            ToggleRow("Auto trade", "Accept trade requests", &g_settings.autoTrade);
            CardEnd(c2);
            CardScope c3 = CardBegin("Server", "Session actions");
            if (ActionRow("Rejoin server", "Reconnect to the same server", "Rejoin"))
                g_rt.pendingAction = "rejoin";
            if (ActionRow("Server hop", "Join a different server", "Hop"))
                g_rt.pendingAction = "server_hop";
            CardEnd(c3);
        }
        else if (g_page == 6)
        {
            PageHeader("State", "Character, inventory and chat tools");
            CardScope c = CardBegin("Character", "Appearance and stats");
            ToggleRow("God mode", "Health lock through the module", &g_settings.godMode);
            ToggleRow("Stat editor", "Write a stat value", &g_settings.statEditor);
            SliderRow("Stat value", "Value written to the stat", &g_settings.statValue, 0.f, 10000000.f, "%.0f");
            ToggleRow("Name spoof", "Display a different name", &g_settings.nameSpoof);
            {
                static char spoofBuf[64]{};
                if (spoofBuf[0] == '\0')
                    std::snprintf(spoofBuf, sizeof(spoofBuf), "%s", g_settings.spoofName.c_str());
                bool ch = false;
                TextInputRow("Spoof name", "Name shown to other players", spoofBuf, sizeof(spoofBuf), &ch);
                if (ch)
                    g_settings.spoofName = spoofBuf;
            }
            ToggleRow("Skin changer", "Tint character parts", &g_settings.skinChanger);
            IntSliderRow("Skin R", "Red channel", &g_settings.skinR, 0, 255);
            IntSliderRow("Skin G", "Green channel", &g_settings.skinG, 0, 255);
            IntSliderRow("Skin B", "Blue channel", &g_settings.skinB, 0, 255);
            CardEnd(c);
            CardScope c2 = CardBegin("Inventory", "Tools and copies");
            if (ActionRow("Dupe held tool", "Duplicate the currently held tool", "Run"))
                g_rt.pendingAction = "dupe";
            if (ActionRow("Spawn tool copy", "Spawn a copy of the held tool", "Run"))
                g_rt.pendingAction = "spawn_item";
            CardEnd(c2);
            CardScope c3 = CardBegin("Chat", "Send a message or command");
            {
                static char chatBuf[256]{};
                bool ch = false;
                TextInputRow("Message", "Text sent to the game chat", chatBuf, sizeof(chatBuf), &ch);
                if (ch)
                    g_rt.chatMessage = chatBuf;
            }
            if (ActionRow("Send chat", "Send the message above", "Send"))
                g_rt.pendingAction = "chat";
            CardEnd(c3);
        }
        else if (g_page == 7)
        {
            PageHeader("Scripts", "Run Lua in the attached Roblox");
            CardScope c = CardBegin("Executor", "Sent through the Forma module bridge");
            ToggleRow("Remote spy", "Log remote calls in the Dev tab", &g_settings.remoteSpy);
            {
                static char scriptBuf[8192]{};
                if (ImGui::InputTextMultiline("##script", scriptBuf, sizeof(scriptBuf), ImVec2(g_rowW, 150.f)))
                    g_rt.scriptBox = scriptBuf;
            }
            ImGui::Dummy(ImVec2(1.f, 10.f));
            if (ActionRow("Run script", "Queue the script for execution", "Run"))
            {
                static BridgeClient scriptBridge;
                if (scriptBridge.discover(g_rt.bridgePid))
                {
                    json result;
                    std::string error;
                    if (scriptBridge.exec(g_rt.scriptBox, result, error))
                        g_rt.scriptResult = "queued";
                    else
                        g_rt.scriptResult = error;
                }
                else
                {
                    g_rt.scriptResult = "module bridge not found";
                }
            }
            if (ActionRow("Rejoin", "Reconnect to the same server", "Rejoin"))
                g_rt.pendingAction = "rejoin";
            if (ActionRow("Server hop", "Join a different server", "Hop"))
                g_rt.pendingAction = "server_hop";
            if (ActionRow("Copy position", "Put the local position on the clipboard", "Copy"))
            {
                std::lock_guard<std::mutex> lock(g_gameMutex);
                if (g_game.valid)
                {
                    char buf[128];
                    std::snprintf(buf, sizeof(buf), "%.2f, %.2f, %.2f", g_game.local.pos.x, g_game.local.pos.y, g_game.local.pos.z);
                    g_rt.scriptResult = buf;
                }
            }
            CardNote(g_rt.scriptResult.c_str());
            CardEnd(c);
        }
        else if (g_page == 8)
        {
            PageHeader("Dev", "Bridge tools and instance dumps");
            CardScope c = CardBegin("Bridge", "Module bridge status and actions");
            ToggleRow("Remote spy", "Log remote calls", &g_settings.remoteSpy);
            if (ActionRow("Fuzz logged remotes", "Send malformed arguments to logged remotes", "Fuzz"))
                g_rt.pendingAction = "fuzz_remotes";
            if (ActionRow("Clear remotes", "Clear the remote log", "Clear"))
                g_rt.pendingAction = "clear_remotes";
            if (ActionRow("Dump scripts", "Write every script to the workspace", "Dump"))
                g_rt.pendingAction = "dump_scripts";
            if (ActionRow("Save instance", "Save the whole DataModel", "Save"))
                g_rt.pendingAction = "dump_instance";
            if (ActionRow("Grab model", "Save the model under the cursor", "Grab"))
                g_rt.pendingAction = "grab_model";
            if (ActionRow("Refresh output", "Reload remotes.txt from the workspace", "Refresh"))
                g_rt.lastOutput = ReadWorkspaceFile(L"remotes.txt");
            CardNote(g_rt.bridgeStatus.c_str());
            CardEnd(c);
            CardScope c2 = CardBegin("Output", "Contents of remotes.txt");
            ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 10.f);
            ImGui::PushStyleColor(ImGuiCol_ChildBg, g_th.frameBg);
            ImGui::BeginChild("##output", ImVec2(g_rowW, 170.f), false, ImGuiWindowFlags_AlwaysVerticalScrollbar);
            ImGui::PushStyleColor(ImGuiCol_Text, g_th.dimV);
            ImGui::TextUnformatted(g_rt.lastOutput.c_str());
            ImGui::PopStyleColor();
            ImGui::EndChild();
            ImGui::PopStyleColor();
            ImGui::PopStyleVar();
            ImGui::Dummy(ImVec2(1.f, 8.f));
            CardEnd(c2);
        }
        else if (g_page == 9)
        {
            PageHeader("Keybinds", "Click a bind, then press a key. Right-click clears it.");
            CardScope c = CardBegin("Keys", "Menu and toggle binds");
            KeyRow("Menu toggle", "Opens and closes this menu", g_settings.menuKey);
            KeyRow("Unload", "Exits the overlay", g_settings.unloadKey);
            KeyRow("Aimbot", "Hold to aim", g_settings.aimbotKey);
            KeyRow("Triggerbot", "Hold to trigger", g_settings.triggerbotKey);
            CardEnd(c);
            CardScope c2 = CardBegin("Toggles", "Press to switch on and off");
            KeyRow("ESP toggle", "Switch ESP on and off", g_settings.espKey);
            KeyRow("Silent aim toggle", "Switch silent aim on and off", g_settings.silentKey);
            KeyRow("Kill aura toggle", "Switch kill aura on and off", g_settings.killAuraKey);
            KeyRow("Auto farm toggle", "Switch auto farm on and off", g_settings.farmKey);
            KeyRow("Teleport to cursor", "Teleport to the cursor position", g_settings.teleportKey);
            CardEnd(c2);
        }
        else
        {
            PageHeader("Settings", "Appearance, overlay and config");
            CardScope c = CardBegin("Appearance", "Look and feel of the overlay");
            ToggleRow("Dark theme", "Use the dark palette", &g_settings.darkTheme);
            ToggleRow("Notifications", "Show toast messages for hotkey changes", &g_settings.showNotifications);
            ToggleRow("Hide when Roblox unfocused", "Hide the overlay while another window is active", &g_settings.hideUnfocused);
            ToggleRow("Stream proof", "Hide the overlay from screen capture", &g_settings.streamProof);
            ToggleRow("Show FPS", "Frame rate readout in the corner", &g_settings.showFps);
            ToggleRow("Show ping", "Ping readout in the corner", &g_settings.showPing);
            CardEnd(c);
            CardScope c2 = CardBegin("Inventory", "Items read from the client");
            ToggleRow("Inventory viewer", "List items in the session card", &g_settings.showInventory);
            if (g_settings.showInventory)
            {
                std::lock_guard<std::mutex> lock(g_gameMutex);
                for (const std::string& item : g_game.inventory)
                    InfoRow(item.c_str(), nullptr, "");
            }
            CardEnd(c2);
            CardScope c3 = CardBegin("Config", "Saved to external-config.json");
            if (ActionRow("Save config", "Write the current settings", "Save"))
                SaveConfig();
            if (ActionRow("Load config", "Reload the saved settings", "Load"))
                LoadConfig();
            if (ActionRow("Reset settings", "Return every option to its default", "Reset"))
            {
                g_settings = Settings{};
                SaveConfig();
            }
            if (ActionRow("Add waypoint here", "Store the local position as a waypoint", "Add"))
            {
                std::lock_guard<std::mutex> lock(g_gameMutex);
                if (g_game.valid)
                    g_rt.waypointPositions.push_back(g_game.local.pos);
            }
            if (ActionRow("Clear waypoints", "Remove every stored waypoint", "Clear"))
                g_rt.waypointPositions.clear();
            CardEnd(c3);
            CardScope c4 = CardBegin("About", "Session and version");
            {
                char b[128];
                std::snprintf(b, sizeof(b), "%llu", static_cast<unsigned long long>(g_game.placeId));
                InfoRow("Place", "Current place id", b);
                std::snprintf(b, sizeof(b), "%llu", static_cast<unsigned long long>(g_game.gameId));
                InfoRow("Game", "Current game id", b);
                std::snprintf(b, sizeof(b), "%zu", g_game.entities.size());
                InfoRow("Players", "Entities in the player list", b);
                InfoRow("Menu key", "Opens and closes this menu", VkName(g_settings.menuKey));
                InfoRow("Version", "Forma External build", kVersion);
            }
            CardNote(g_rt.bridgeStatus.c_str());
            CardEnd(c4);
        }
        ImGui::PopStyleColor();
    }
    ImGui::EndChild();

    // ---- footer ----
    ImGui::SetCursorPos(ImVec2(0, headerH + bodyH));
    ImGui::BeginChild("##footer", ImVec2(ws.x, footerH), false, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    {
        ImDrawList* fdl = ImGui::GetWindowDrawList();
        const ImVec2 fp = ImGui::GetWindowPos();
        fdl->AddRectFilled(fp, ImVec2(fp.x + ws.x, fp.y + footerH), g_th.footerBg);
        fdl->AddLine(fp, ImVec2(fp.x + ws.x, fp.y), g_th.headerLine, 1.f);
        std::string pname = "Not attached";
        std::string psub = "waiting for Roblox";
        {
            std::lock_guard<std::mutex> lock(g_gameMutex);
            if (g_attached.load() && g_game.valid && !g_game.local.name.empty())
            {
                pname = g_game.local.name;
                char b[96];
                std::snprintf(b, sizeof(b), "place %llu  |  %zu players", static_cast<unsigned long long>(g_game.placeId), g_game.entities.size());
                psub = b;
            }
        }
        const ImVec2 ac(fp.x + 38.f, fp.y + footerH * 0.5f);
        fdl->AddCircleFilled(ac, 16.f, g_th.navActive);
        if (!pname.empty())
        {
            char in[2]{pname[0], 0};
            if (in[0] >= 'a' && in[0] <= 'z')
                in[0] = static_cast<char>(in[0] - 32);
            const ImVec2 is = g_fontBold->CalcTextSizeA(15.f, 1e30f, 0.f, in);
            fdl->AddText(g_fontBold, 15.f, ImVec2(ac.x - is.x * 0.5f, ac.y - is.y * 0.5f), g_th.text, in);
        }
        fdl->AddText(g_fontBold, 15.f, ImVec2(fp.x + 64.f, fp.y + 11.f), g_th.text, pname.c_str());
        fdl->AddText(g_fontSmall, 12.5f, ImVec2(fp.x + 64.f, fp.y + 31.f), g_th.dim, psub.c_str());
        const char* key = VkName(g_settings.menuKey);
        const char* tail = "to close";
        const float kw = g_fontSmall->CalcTextSizeA(12.5f, 1e30f, 0.f, key).x;
        const float tw = g_fontSmall->CalcTextSizeA(12.5f, 1e30f, 0.f, tail).x;
        float rx = fp.x + ws.x - 26.f;
        fdl->AddText(g_fontSmall, 12.5f, ImVec2(rx - tw, fp.y + footerH * 0.5f - 9.f), g_th.dim, tail);
        rx -= tw + 10.f;
        const ImVec2 kp(rx - kw - 20.f, fp.y + footerH * 0.5f - 13.f);
        fdl->AddRect(kp, ImVec2(kp.x + kw + 20.f, kp.y + 26.f), g_th.cardBorder, 7.f, 0, 1.2f);
        fdl->AddText(g_fontSmall, 12.5f, ImVec2(kp.x + 10.f, kp.y + 4.f), g_th.text, key);
    }
    ImGui::EndChild();

    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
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
        case WM_NCHITTEST:
            // The DWM-extended frame would otherwise hand every click to the
            // caption; the overlay is a client surface, ImGui draws its own
            // title bar and handles dragging.
            return HTCLIENT;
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
        LoadFonts();
        ApplyTheme(g_settings.darkTheme);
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
        DrawToasts();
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
    static HWND lastTarget = nullptr;
    static int lastX = 0, lastY = 0, lastW = 0, lastH = 0;
    if (overlay == lastTarget && tl.x == lastX && tl.y == lastY && w == lastW && h == lastH)
        return;
    lastTarget = overlay;
    lastX = tl.x;
    lastY = tl.y;
    lastW = w;
    lastH = h;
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
    // A layered window keeps the old hit-test state until the frame is
    // re-evaluated, so push it through or the menu stays click-through.
    SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    if (!clickThrough)
    {
        SetForegroundWindow(hwnd);
        SetFocus(hwnd);
    }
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
    g_overlayHwnd = overlay.hwnd;
    Process proc;
    HWND roblox = nullptr;
    auto lastFrame = std::chrono::steady_clock::now();
    int frames = 0;
    float fpsAccum = 0.f;
    auto lastFps = lastFrame;

    GameState snapshot;
    auto lastRefresh = std::chrono::steady_clock::now() - std::chrono::milliseconds(100);
    while (g_running.load())
    {
        const auto frameStart = std::chrono::steady_clock::now();
        MSG msg{};
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        // Keybind capture swallows the next key press
        if (g_captureTarget)
        {
            for (int vk = 1; vk < 255; ++vk)
            {
                if (!KeyPressed(vk))
                    continue;
                *g_captureTarget = vk == VK_ESCAPE ? 0 : vk;
                Notify(std::string("Bound: ") + VkName(*g_captureTarget));
                g_captureTarget = nullptr;
                break;
            }
        }
        else
        {
            // Menu toggle
            if (KeyPressed(g_settings.menuKey))
            {
                const bool open = !g_menuOpen.load();
                g_menuOpen.store(open);
                if (open)
                    g_centerMenu = true;
                SetClickThrough(overlay.hwnd, !open);
                if (!open)
                {
                    SaveConfig();
                    if (roblox && IsWindow(roblox))
                        SetForegroundWindow(roblox);
                }
            }
            if (KeyPressed(g_settings.unloadKey))
            {
                g_running.store(false);
                break;
            }
        }
    if (g_settings.espKey && KeyPressed(g_settings.espKey))
        {
            g_settings.esp = !g_settings.esp;
            Notify(g_settings.esp ? "ESP on" : "ESP off");
        }
        if (g_settings.silentKey && KeyPressed(g_settings.silentKey))
        {
            g_settings.silentAim = !g_settings.silentAim;
            Notify(g_settings.silentAim ? "Silent aim on" : "Silent aim off");
        }
        if (g_settings.killAuraKey && KeyPressed(g_settings.killAuraKey))
        {
            g_settings.killAura = !g_settings.killAura;
            Notify(g_settings.killAura ? "Kill aura on" : "Kill aura off");
        }
        if (g_settings.farmKey && KeyPressed(g_settings.farmKey))
        {
            g_settings.autoFarm = !g_settings.autoFarm;
            Notify(g_settings.autoFarm ? "Auto farm on" : "Auto farm off");
        }
        if (g_settings.teleportKey && KeyPressed(g_settings.teleportKey))
        {
            g_rt.pendingAction = "tp_cursor";
            Notify("Teleport to cursor");
        }
        if (g_settings.darkTheme != g_lastDarkTheme)
        {
            g_lastDarkTheme = g_settings.darkTheme;
            ApplyTheme(g_lastDarkTheme);
        }
        if (g_settings.streamProof != g_lastStreamProof)
        {
            g_lastStreamProof = g_settings.streamProof;
            SetWindowDisplayAffinity(overlay.hwnd, g_lastStreamProof ? 0x00000011u : 0u);
        }

        if (!proc.handle || !proc.alive())
        {
            g_attached.store(false);
            if (proc.attach())
            {
                g_status = "Attached";
                g_attached.store(true);
                g_attachedPid.store(proc.pid);
            }
            else
            {
                g_status = "Waiting for Roblox...";
            }
        }
        if (!roblox || !IsWindow(roblox))
            roblox = FindRobloxWindow(proc.pid);
        g_robloxHwnd = roblox;
        if (roblox)
        {
            PositionOverlay(overlay.hwnd, roblox);
            const bool unfocused = g_settings.hideUnfocused && !g_menuOpen.load() && GetForegroundWindow() != roblox;
            if (unfocused != g_overlayHidden)
            {
                g_overlayHidden = unfocused;
                ShowWindow(overlay.hwnd, unfocused ? SW_HIDE : SW_SHOWNOACTIVATE);
            }
        }

        const bool refreshDue =
            std::chrono::duration_cast<std::chrono::milliseconds>(frameStart - lastRefresh).count() >= 33;
        if (proc.handle && proc.alive() && (refreshDue || (g_selftest.load() && !g_selftestDone.load())))
        {
            lastRefresh = frameStart;
            std::lock_guard<std::mutex> lock(g_gameMutex);
            RefreshGame(proc, g_game);
            ApplyWorldWrites(proc, g_game);
            ApplyCharacterWrites(proc, g_game);
            RunAutomation(proc, g_game);
            RunAimbot(proc, g_game, overlay.hwnd);
            RunBridgeSync(proc);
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
        const auto spentMs = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - frameStart).count();
        const long long targetMs = g_menuOpen.load() ? 15 : 30;
        if (spentMs < targetMs)
            std::this_thread::sleep_for(std::chrono::milliseconds(targetMs - spentMs));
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
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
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
