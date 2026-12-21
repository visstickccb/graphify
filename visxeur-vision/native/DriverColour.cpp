// The graphics driver's own saturation, set per monitor in the display hardware: it reaches every full screen
// game, where Windows' colour effect may not go, and costs the graphics card nothing. Nothing is touched in the game itself.
// Both drivers' libraries are loaded at run time from System32; anything unexpected means "not available" and the caller falls back.
#include "Display.h"

#if JUCE_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdlib>
#include <cstring>

namespace vv
{
namespace
{
juce::String driverNote;  // what the driver answered, for ecrans.txt

template <typename F> void load(HMODULE dll, const char* name, F& f) { f = dll != nullptr ? (F) (void*) GetProcAddress(dll, name) : nullptr; }

// NVIDIA "digital vibrance"
struct Nvidia
{
    struct Info { uint32_t version; int32_t now, lo, hi, def; };
    struct OldInfo { uint32_t version; int32_t now, lo, hi; };  // older call: 0..63, neutral at 0
    int (__cdecl* find)(const char*, void**) = nullptr;
    int (__cdecl* get)(void*, uint32_t, Info*) = nullptr;
    int (__cdecl* set)(void*, uint32_t, Info*) = nullptr;
    int (__cdecl* getOld)(void*, uint32_t, OldInfo*) = nullptr;
    int (__cdecl* setOld)(void*, uint32_t, int) = nullptr;

    Nvidia()
    {
        void* (__cdecl* query)(uint32_t) = nullptr;
        load(LoadLibraryExW(L"nvapi64.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32), "nvapi_QueryInterface", query);
        if (query == nullptr) return;
        auto init = (int (__cdecl*)()) query(0x0150E828);
        if (init == nullptr || init() != 0) return;
        find = (decltype(find)) query(0x35C29134);      // NvAPI_GetAssociatedNvidiaDisplayHandle
        get = (decltype(get)) query(0x0E45002D);        // NvAPI_GetDVCInfoEx
        set = (decltype(set)) query(0x4A82C2B1);        // NvAPI_SetDVCLevelEx
        getOld = (decltype(getOld)) query(0x4085DE45);  // NvAPI_GetDVCInfo
        setOld = (decltype(setOld)) query(0x172409B4);  // NvAPI_SetDVCLevel
    }

    bool saturation(const char* device, float& s, bool write)
    {
        void* screen = nullptr;
        if (find == nullptr) { driverNote << " [nvidia absent]"; return false; }
        if (const int e = find(device, &screen); e != 0) { driverNote << " [nvidia ecran " << e << "]"; return false; }
        return recent(screen, s, write) || old(screen, s, write);
    }

    bool recent(void* screen, float& s, bool write)
    {
        if (get == nullptr || set == nullptr) return false;
        Info i;
        auto read = [&] { i = {}; i.version = (uint32_t) sizeof(Info) | (1u << 16); return get(screen, 0, &i); };
        if (const int e = read(); e != 0) { driverNote << " [nvidia lecture " << e << "]"; return false; }
        driverNote << " [nvidia " << i.now << " : " << i.lo << "/" << i.def << "/" << i.hi << "]";
        if (!driverCan(write ? s : 1.0f, i.lo, i.def, i.hi)) return false;
        if (!write) { s = driverFactor(i.now, i.lo, i.def, i.hi); return true; }
        const int want = i.now = driverLevel(s, i.lo, i.def, i.hi), e = set(screen, 0, &i);
        const bool ok = e == 0 && read() == 0 && std::abs(i.now - want) <= 1;
        driverNote << " -> " << want << (ok ? " ok" : " refuse ") << (ok ? juce::String() : juce::String(e));
        return ok;
    }

    bool old(void* screen, float& s, bool write)
    {
        if (getOld == nullptr || setOld == nullptr) return false;
        OldInfo i;
        auto read = [&] { i = {}; i.version = (uint32_t) sizeof(OldInfo) | (1u << 16); return getOld(screen, 0, &i); };
        if (const int e = read(); e != 0) { driverNote << " [nvidia ancien " << e << "]"; return false; }
        if (!driverCan(write ? s : 1.0f, i.lo, i.lo, i.hi)) return false;
        if (!write) { s = driverFactor(i.now, i.lo, i.lo, i.hi); return true; }
        const int want = driverLevel(s, i.lo, i.lo, i.hi), e = setOld(screen, 0, want);
        const bool ok = e == 0 && read() == 0 && std::abs(i.now - want) <= 1;
        driverNote << " [nvidia ancien " << want << "/" << i.hi << (ok ? " ok]" : " refuse]");
        return ok;
    }
};

// AMD: the "saturation" of the custom colours (ADL)
struct Amd
{
    struct Adapter
    {
        int size, index;
        char udid[256];
        int bus, device, function, vendor;
        char name[256], display[256];
        int present, exist;
        char path[256], pathExt[256], pnp[256];
        int osIndex;
    };
    struct Screen { int index, physical, adapter, physicalAdapter, controller; char name[256], maker[256]; int type, output, connector, mask, value; };
    static void* __stdcall alloc(int n) { return std::malloc((size_t) n); }

    int (*create)(void* (__stdcall*)(int), int) = nullptr;
    int (*count)(int*) = nullptr;
    int (*adapters)(Adapter*, int) = nullptr;
    int (*screens)(int, int*, Screen**, int) = nullptr;
    int (*get)(int, int, int, int*, int*, int*, int*, int*) = nullptr;
    int (*set)(int, int, int, int) = nullptr;
    bool ready = false;

    Amd()
    {
        auto dll = LoadLibraryExW(L"atiadlxx.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        load(dll, "ADL_Main_Control_Create", create);
        load(dll, "ADL_Adapter_NumberOfAdapters_Get", count);
        load(dll, "ADL_Adapter_AdapterInfo_Get", adapters);
        load(dll, "ADL_Display_DisplayInfo_Get", screens);
        load(dll, "ADL_Display_Color_Get", get);
        load(dll, "ADL_Display_Color_Set", set);
        ready = create != nullptr && count != nullptr && adapters != nullptr && screens != nullptr && get != nullptr && set != nullptr && create(alloc, 1) == 0;
    }

    bool saturation(const char* device, float& s, bool write)
    {
        int n = 0;
        if (!ready || count(&n) != 0 || n <= 0) return false;
        std::vector<Adapter> list((size_t) n);
        if (adapters(list.data(), (int) (sizeof(Adapter) * list.size())) != 0) return false;
        for (auto& a : list)
        {
            if (strncmp(a.display, device, sizeof(a.display)) != 0) continue;
            int found = 0;
            Screen* all = nullptr;
            if (screens(a.index, &found, &all, 0) != 0 || all == nullptr) continue;
            bool ok = false;
            for (int k = 0; k < found && !ok; ++k)
                if (all[k].adapter == a.index && (all[k].value & 3) == 3)  // connected and in use
                    ok = one(a.index, all[k].index, s, write);
            std::free(all);
            if (ok) return true;
        }
        return false;
    }

    bool one(int adapter, int screen, float& s, bool write)
    {
        constexpr int kSaturation = 4;
        int now = 0, def = 0, lo = 0, hi = 0, step = 0;
        auto read = [&] { return get(adapter, screen, kSaturation, &now, &def, &lo, &hi, &step) == 0 && driverCan(write ? s : 1.0f, lo, def, hi); };
        const bool usable = read();
        driverNote << " [amd " << now << " : " << lo << "/" << def << "/" << hi << "]";
        if (!usable) return false;
        if (!write) { s = driverFactor(now, lo, def, hi); return true; }
        const int want = driverLevel(s, lo, def, hi);
        return set(adapter, screen, kSaturation, want) == 0 && read() && std::abs(now - want) <= juce::jmax(1, step);
    }
};
}

const char* driverSaturation(const juce::String& device, float& s, bool write, juce::String* note)
{
    driverNote.clear();
    const juce::ScopeGuard tell { [&] { if (note != nullptr) *note = driverNote; } };
    static Nvidia nvidia;
    if (nvidia.saturation(device.toRawUTF8(), s, write)) return "NVIDIA";
    static Amd amd;
    return amd.saturation(device.toRawUTF8(), s, write) ? "AMD" : nullptr;
}
}
#endif
