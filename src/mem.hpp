#pragma once
#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "offsets.hpp"

namespace ext
{
struct Vec2
{
    float x = 0.f, y = 0.f;
};

struct Vec3
{
    float x = 0.f, y = 0.f, z = 0.f;
    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
    float length() const { return sqrtf(x * x + y * y + z * z); }
};

struct Mat4
{
    float m[16]{};
};

class Process
{
public:
    HANDLE handle = nullptr;
    DWORD pid = 0;
    uintptr_t base = 0;

    bool attach(const wchar_t* exeName = L"RobloxPlayerBeta.exe")
    {
        detach();
        std::vector<DWORD> pids;
        FindPids(exeName, pids);
        DWORD chosen = 0;
        for (DWORD candidate : pids)
        {
            if (HasLiveDataModel(candidate) && HasGameWindow(candidate))
            {
                chosen = candidate;
                break;
            }
        }
        if (!chosen)
        {
            for (DWORD candidate : pids)
            {
                if (HasLiveDataModel(candidate))
                {
                    chosen = candidate;
                    break;
                }
            }
        }
        if (!chosen && !pids.empty())
            chosen = pids.front();
        pid = chosen;
        if (!pid)
            return false;
        handle = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION | PROCESS_QUERY_INFORMATION, FALSE, pid);
        if (!handle)
            return false;
        base = FindModuleBase(pid, L"RobloxPlayerBeta.exe");
        if (!base)
        {
            detach();
            return false;
        }
        return true;
    }

    void detach()
    {
        if (handle)
            CloseHandle(handle);
        handle = nullptr;
        pid = 0;
        base = 0;
    }

    bool alive() const
    {
        if (!handle)
            return false;
        DWORD code = 0;
        return GetExitCodeProcess(handle, &code) && code == STILL_ACTIVE;
    }

    bool read(uintptr_t address, void* out, size_t size) const
    {
        if (!handle || !address || !out || !size)
            return false;
        SIZE_T got = 0;
        return ReadProcessMemory(handle, reinterpret_cast<LPCVOID>(address), out, size, &got) && got == size;
    }

    template <typename T> bool read(uintptr_t address, T& out) const
    {
        return read(address, &out, sizeof(T));
    }

    bool write(uintptr_t address, const void* data, size_t size) const
    {
        if (!handle || !address || !data || !size)
            return false;
        SIZE_T put = 0;
        return WriteProcessMemory(handle, reinterpret_cast<LPVOID>(address), data, size, &put) && put == size;
    }

    template <typename T> bool write(uintptr_t address, const T& value) const
    {
        return write(address, &value, sizeof(T));
    }

    bool valid(uintptr_t address) const
    {
        if (!handle || address < 0x10000 || address > 0x7FFFFFFFFFFFULL)
            return false;
        MEMORY_BASIC_INFORMATION mbi{};
        if (VirtualQueryEx(handle, reinterpret_cast<LPCVOID>(address), &mbi, sizeof(mbi)) != sizeof(mbi))
            return false;
        return mbi.State == MEM_COMMIT && (mbi.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0;
    }

    // MSVC std::string (SSO): size at +0x10, capacity at +0x18, heap pointer at +0 when capacity >= 16.
    bool readSsoString(uintptr_t address, std::string& out) const
    {
        unsigned char buf[0x20]{};
        if (!read(address, buf, sizeof(buf)))
            return false;
        uint64_t length = 0, capacity = 0;
        std::memcpy(&length, buf + 0x10, sizeof(length));
        std::memcpy(&capacity, buf + 0x18, sizeof(capacity));
        if (length == 0 || length > 256 || capacity < length || capacity > 0x4000)
            return false;
        char text[257]{};
        if (capacity >= 16)
        {
            uintptr_t data = 0;
            std::memcpy(&data, buf, sizeof(data));
            if (!data || !read(data, text, static_cast<size_t>(length)))
                return false;
        }
        else
        {
            std::memcpy(text, buf, static_cast<size_t>(length));
        }
        for (uint64_t i = 0; i < length; ++i)
        {
            const unsigned char c = static_cast<unsigned char>(text[i]);
            if (c < 0x20 || c == 0x7F)
                return false;
        }
        out.assign(text, static_cast<size_t>(length));
        return true;
    }

    bool readClassName(uintptr_t instance, std::string& out) const
    {
        uintptr_t descriptor = 0;
        if (!read(instance + Offsets::Instance::ClassDescriptor, descriptor) || !descriptor)
            return false;
        uintptr_t nameObject = 0;
        if (read(descriptor + Offsets::Instance::ClassName, nameObject) && nameObject && readSsoString(nameObject, out))
            return true;
        return readSsoString(descriptor + Offsets::Instance::ClassName, out);
    }

    bool readInstanceName(uintptr_t instance, std::string& out) const
    {
        uintptr_t container = 0;
        if (read(instance + Offsets::Instance::NameContainer, container) && container)
        {
            if (readSsoString(container + Offsets::Instance::Name, out))
                return true;
            if (readSsoString(container + 0x8, out))
                return true;
        }
        return false;
    }

    bool readChildren(uintptr_t instance, std::vector<uintptr_t>& out, size_t maxCount = 4096) const
    {
        out.clear();
        uintptr_t container = 0;
        if (!read(instance + Offsets::Instance::ChildrenStart, container) || !container)
            return false;
        uintptr_t first = 0, last = 0;
        if (!read(container, first) || !first)
            return false;
        if (!read(container + Offsets::Instance::ChildrenEnd, last))
            return false;
        if (last <= first)
            return false;
        const uintptr_t stride = Offsets::Instance::ChildrenStride;
        uint64_t bytes = static_cast<uint64_t>(last - first);
        if (bytes > stride * maxCount)
            bytes = stride * maxCount;
        const size_t count = static_cast<size_t>(bytes / stride);
        out.reserve(count);
        for (size_t i = 0; i < count; ++i)
        {
            uintptr_t child = 0;
            if (!read(first + i * stride, child) || !child)
                break;
            out.push_back(child);
        }
        return !out.empty();
    }

    uintptr_t findChild(uintptr_t instance, const char* className, const char* name = nullptr) const
    {
        std::vector<uintptr_t> children;
        if (!readChildren(instance, children))
            return 0;
        for (uintptr_t child : children)
        {
            std::string cls;
            if (!readClassName(child, cls) || cls != className)
                continue;
            if (name)
            {
                std::string n;
                if (!readInstanceName(child, n) || n != name)
                    continue;
            }
            return child;
        }
        return 0;
    }

    bool readPrimitivePosition(uintptr_t part, Vec3& out) const
    {
        uintptr_t primitive = 0;
        if (!read(part + Offsets::BasePart::Primitive, primitive) || !primitive)
            return false;
        return read(primitive + Offsets::Primitive::Position, out);
    }

    bool readPrimitiveSize(uintptr_t part, Vec3& out) const
    {
        uintptr_t primitive = 0;
        if (!read(part + Offsets::BasePart::Primitive, primitive) || !primitive)
            return false;
        return read(primitive + Offsets::Primitive::Size, out);
    }

    bool readPrimitiveCFrame(uintptr_t part, float out[12]) const
    {
        uintptr_t primitive = 0;
        if (!read(part + Offsets::BasePart::Primitive, primitive) || !primitive)
            return false;
        return read(primitive + Offsets::Primitive::CFrame, out, sizeof(float) * 12);
    }

    bool writePrimitiveCFrame(uintptr_t part, const float in[12]) const
    {
        uintptr_t primitive = 0;
        if (!read(part + Offsets::BasePart::Primitive, primitive) || !primitive)
            return false;
        return write(primitive + Offsets::Primitive::CFrame, in, sizeof(float) * 12);
    }

    bool writePrimitivePosition(uintptr_t part, const Vec3& pos) const
    {
        uintptr_t primitive = 0;
        if (!read(part + Offsets::BasePart::Primitive, primitive) || !primitive)
            return false;
        return write(primitive + Offsets::Primitive::Position, pos);
    }

public:
    static void FindPids(const wchar_t* exeName, std::vector<DWORD>& out)
    {
        out.clear();
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE)
            return;
        PROCESSENTRY32W entry{};
        entry.dwSize = sizeof(entry);
        if (Process32FirstW(snap, &entry))
        {
            do
            {
                if (_wcsicmp(entry.szExeFile, exeName) == 0)
                    out.push_back(entry.th32ProcessID);
            } while (Process32NextW(snap, &entry));
        }
        CloseHandle(snap);
    }

    static bool HasGameWindow(DWORD pid)
    {
        struct Ctx
        {
            DWORD pid;
            bool found;
        } ctx{pid, false};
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
                    c->found = true;
                    return FALSE;
                }
                return TRUE;
            },
            reinterpret_cast<LPARAM>(&ctx));
        return ctx.found;
    }

    static bool HasLiveDataModel(DWORD pid)
    {
        HANDLE h = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, pid);
        if (!h)
            return false;
        bool ok = false;
        const uintptr_t base = FindModuleBase(pid, L"RobloxPlayerBeta.exe");
        if (base)
        {
            uintptr_t fake = 0, real = 0;
            SIZE_T got = 0;
            if (ReadProcessMemory(h, reinterpret_cast<LPCVOID>(base + Offsets::FakeDataModel::Pointer), &fake,
                                  sizeof(fake), &got) &&
                fake &&
                ReadProcessMemory(h, reinterpret_cast<LPCVOID>(fake + Offsets::FakeDataModel::RealDataModel), &real,
                                  sizeof(real), &got) &&
                real)
                ok = true;
        }
        CloseHandle(h);
        return ok;
    }

    static DWORD FindPid(const wchar_t* exeName)
    {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE)
            return 0;
        PROCESSENTRY32W entry{};
        entry.dwSize = sizeof(entry);
        DWORD found = 0;
        if (Process32FirstW(snap, &entry))
        {
            do
            {
                if (_wcsicmp(entry.szExeFile, exeName) == 0)
                {
                    found = entry.th32ProcessID;
                    break;
                }
            } while (Process32NextW(snap, &entry));
        }
        CloseHandle(snap);
        return found;
    }

    static uintptr_t FindModuleBase(DWORD pid, const wchar_t* moduleName)
    {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
        if (snap != INVALID_HANDLE_VALUE)
        {
            MODULEENTRY32W entry{};
            entry.dwSize = sizeof(entry);
            uintptr_t found = 0;
            if (Module32FirstW(snap, &entry))
            {
                do
                {
                    if (_wcsicmp(entry.szModule, moduleName) == 0)
                    {
                        found = reinterpret_cast<uintptr_t>(entry.modBaseAddr);
                        break;
                    }
                } while (Module32NextW(snap, &entry));
            }
            CloseHandle(snap);
            if (found)
                return found;
        }
        // Stealth modules (Forma emulator) are hidden from the PEB loader list;
        // fall back to walking MEM_IMAGE mappings and matching the mapped file name.
        HANDLE h = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid);
        if (!h)
            return 0;
        uintptr_t found = 0;
        uintptr_t addr = 0x10000;
        MEMORY_BASIC_INFORMATION mbi{};
        wchar_t path[MAX_PATH]{};
        while (VirtualQueryEx(h, reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi)) == sizeof(mbi))
        {
            if (mbi.Type == MEM_IMAGE && mbi.State == MEM_COMMIT && mbi.AllocationBase)
            {
                const DWORD len = GetMappedFileNameW(h, mbi.AllocationBase, path, MAX_PATH);
                if (len > 0)
                {
                    const wchar_t* slash = wcsrchr(path, L'\\');
                    const wchar_t* name = slash ? slash + 1 : path;
                    if (_wcsicmp(name, moduleName) == 0)
                    {
                        found = reinterpret_cast<uintptr_t>(mbi.AllocationBase);
                        break;
                    }
                }
            }
            const uintptr_t next = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
            if (next <= addr)
                break;
            addr = next;
        }
        CloseHandle(h);
        return found;
    }
};
} // namespace ext
