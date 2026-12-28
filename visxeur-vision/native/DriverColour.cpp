// The graphics driver's own saturation, set per monitor in the display hardware: it reaches every full screen
// game, where Windows' colour effect may not go, and costs the graphics card nothing. Nothing is touched in the game itself.
// Both drivers' libraries are loaded at run time from System32; anything unexpected means "not available" and the caller falls back.
#include "Display.h"
#include "Tuning.h"

#if JUCE_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>
#include <mutex>
// AMD's own library, headers only (MIT, see LICENCES.txt): its part of the driver is loaded at run time like the others
#include "SDK/Include/ADLX.h"
#include "SDK/Include/IGPUManualGFXTuning.h"
#include "SDK/Include/IGPUManualVRAMTuning.h"
#include "SDK/Include/IGPUTuning.h"
#include "SDK/Include/IPerformanceMonitoring.h"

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
        // The panel's "3D settings" (NvAPI_DRS_...)
        open = (decltype(open)) query(0x0694D52E);          // CreateSession
        close = (decltype(close)) query(0xDAD9CFF8);        // DestroySession
        fetch = (decltype(fetch)) query(0x375DBD6B);         // LoadSettings
        store = (decltype(store)) query(0xFCBC7E14);        // SaveSettings
        base = (decltype(base)) query(0xDA8466A0);          // GetBaseProfile: the settings of every game
        read3d = (decltype(read3d)) query(0x73BF8338);      // GetSetting
        write3d = (decltype(write3d)) query(0x577DD202);    // SetSetting
        remove3d = (decltype(remove3d)) query(0xE4A26362);  // DeleteProfileSetting
        cards = (decltype(cards)) query(0xE5AC921F);          // NvAPI_EnumPhysicalGPUs
        fullName = (decltype(fullName)) query(0xCEEE8E9F);    // NvAPI_GPU_GetFullName
        states = (decltype(states)) query(0x6FF81213);        // NvAPI_GPU_GetPstates20
        setStates = (decltype(setStates)) query(0x0F4DAE6B);  // NvAPI_GPU_SetPstates20
        clocks = (decltype(clocks)) query(0xDCB616C3);        // NvAPI_GPU_GetAllClockFrequencies
        loads = (decltype(loads)) query(0x60DED2ED);          // NvAPI_GPU_GetDynamicPstatesInfoEx
        heats = (decltype(heats)) query(0xE3640A56);          // NvAPI_GPU_GetThermalSettings
    }

    struct Pairs { uint32_t version, flags; struct { uint32_t present, value; } at[32]; };  // NV_GPU_CLOCK_FREQUENCIES: kHz, 0 the core, 4 the memory
    struct Loads { uint32_t version, flags; struct { uint32_t present, value; } at[8]; };   // NV_GPU_DYNAMIC_PSTATES_INFO_EX: %, 0 the core
    struct Heats { uint32_t version, count; struct { int32_t maker, lo, hi, now, target; } at[3]; };  // NV_GPU_THERMAL_SETTINGS
    int (__cdecl* cards)(void**, uint32_t*) = nullptr;
    int (__cdecl* fullName)(void*, char*) = nullptr;
    int (__cdecl* states)(void*, Pstates20*) = nullptr;
    int (__cdecl* setStates)(void*, const Pstates20*) = nullptr;
    int (__cdecl* clocks)(void*, Pairs*) = nullptr;
    int (__cdecl* loads)(void*, Loads*) = nullptr;
    int (__cdecl* heats)(void*, uint32_t, Heats*) = nullptr;

    // The first card that can be tuned, else the first one
    void* tune(CardTune& out, uint32_t& version)
    {
        void* all[64] {};
        uint32_t n = 0;
        void* best = nullptr;
        if (cards == nullptr || states == nullptr || cards(all, &n) != 0) return nullptr;
        for (uint32_t i = 0; i < juce::jmin(n, 64u); ++i)
        {
            CardTune t;
            auto p = std::make_unique<Pstates20>();
            uint32_t v = 0;
            for (auto [number, size] : { std::pair { 3u, 7416u }, { 2u, 7416u }, { 1u, 7316u } })  // an older driver only knows the older ones
            {
                *p = {};
                p->version = size | (number << 16);
                if (states(all[i], p.get()) == 0) { v = size | (number << 16); break; }
            }
            if (v == 0) continue;
            readTune(*p, t);
            t.found = true;
            char full[64] {};
            if (fullName != nullptr && fullName(all[i], full) == 0) std::memcpy(t.name, full, sizeof(full) - 1);
            Pairs c {};
            c.version = (uint32_t) sizeof(Pairs) | (3u << 16);
            if (clocks != nullptr && clocks(all[i], &c) == 0) { t.coreNow = (int) (c.at[0].value / 1000); t.memoryNow = (int) (c.at[4].value / 1000); }
            Loads l {};
            l.version = (uint32_t) sizeof(Loads) | (1u << 16);
            if (loads != nullptr && loads(all[i], &l) == 0) t.load = (int) l.at[0].value;
            Heats h {};
            h.version = (uint32_t) sizeof(Heats) | (2u << 16);
            if (heats != nullptr && heats(all[i], 0, &h) == 0 && h.count > 0) t.heat = h.at[0].now;
            if (best != nullptr && t.coreMax <= 0) continue;
            best = all[i];
            out = t;
            version = v;
            if (t.coreMax > 0) break;
        }
        return best;
    }

    struct Setting  // NVDRS_SETTING_V1, docs.nvidia.com/nvapi
    {
        uint32_t version;
        uint16_t name[2048];
        uint32_t id, type, location, isPredefined, hasPredefined;
        union { uint32_t predefined; uint8_t room1[4100]; };
        union { uint32_t current; uint8_t room2[4100]; };
    };
    static_assert(sizeof(Setting) == 12320, "the driver checks this size");
    int (__cdecl* open)(void**) = nullptr;
    int (__cdecl* close)(void*) = nullptr;
    int (__cdecl* fetch)(void*) = nullptr;
    int (__cdecl* store)(void*) = nullptr;
    int (__cdecl* base)(void*, void**) = nullptr;
    int (__cdecl* read3d)(void*, void*, uint32_t, Setting*) = nullptr;
    int (__cdecl* write3d)(void*, void*, Setting*) = nullptr;
    int (__cdecl* remove3d)(void*, void*, uint32_t) = nullptr;

    // Runs fn with the global settings as the driver has them now
    bool with3d(const std::function<bool(void* session, void* profile)>& fn)
    {
        void *session = nullptr, *profile = nullptr;
        if (open == nullptr || close == nullptr || fetch == nullptr || store == nullptr || base == nullptr || read3d == nullptr || write3d == nullptr || remove3d == nullptr
            || open(&session) != 0) return false;
        const bool ok = fetch(session) == 0 && base(session, &profile) == 0 && fn(session, profile);
        close(session);
        return ok;
    }

    std::vector<DriverValue> get3d(const std::vector<uint32_t>& ids)  // all from one session: opening one is the slow part
    {
        std::vector<DriverValue> out(ids.size());
        with3d([&](void* session, void* profile)
        {
            auto s = std::make_unique<Setting>();
            for (size_t i = 0; i < ids.size(); ++i)
            {
                *s = {};
                s->version = (uint32_t) sizeof(Setting) | (1u << 16);
                const int e = read3d(session, profile, ids[i], s.get());
                if (e == 0 && s->id == ids[i] && s->type == 0) out[i] = { s->isPredefined != 0 ? Panel::notSet : Panel::set, s->current };
                else if (e == -160) out[i].panel = Panel::notSet;  // NVAPI_SETTING_NOT_FOUND
            }
            return true;
        });
        return out;
    }

    bool set3d(uint32_t id, const uint32_t* value)
    {
        const bool saved = with3d([&](void* session, void* profile)
        {
            if (value == nullptr) return remove3d(session, profile, id) == 0 && store(session) == 0;
            auto s = std::make_unique<Setting>();
            *s = {};
            s->version = (uint32_t) sizeof(Setting) | (1u << 16);
            s->id = id;
            s->current = *value;
            return write3d(session, profile, s.get()) == 0 && store(session) == 0;
        });
        const auto now = saved ? get3d({ id })[0] : DriverValue();  // from a new session, so really from the driver
        return value == nullptr ? now.panel == Panel::notSet : now.panel != Panel::missing && now.value == *value;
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
    int (*scaleGet)(int, int, int*, int*, int*) = nullptr;
    int (*scaleSet)(int, int, int) = nullptr;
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
        load(dll, "ADL_DFP_GPUScalingEnable_Get", scaleGet);
        load(dll, "ADL_DFP_GPUScalingEnable_Set", scaleSet);
        ready = create != nullptr && count != nullptr && adapters != nullptr && screens != nullptr && get != nullptr && set != nullptr && create(alloc, 1) == 0;
    }

    // Calls fn(adapter, screen) for the screens in use, only those of `device` unless nullptr, until it returns true
    bool each(const char* device, const std::function<bool(int, int)>& fn)
    {
        int n = 0;
        if (!ready || count(&n) != 0 || n <= 0) return false;
        std::vector<Adapter> list((size_t) n);
        if (adapters(list.data(), (int) (sizeof(Adapter) * list.size())) != 0) return false;
        for (auto& a : list)
        {
            if (device != nullptr && strncmp(a.display, device, sizeof(a.display)) != 0) continue;
            int found = 0;
            Screen* all = nullptr;
            if (screens(a.index, &found, &all, 0) != 0 || all == nullptr) continue;
            bool ok = false;
            for (int k = 0; k < found && !ok; ++k)
                if (all[k].adapter == a.index && (all[k].value & 3) == 3)  // connected and in use
                    ok = fn(a.index, all[k].index);
            std::free(all);
            if (ok) return true;
        }
        return false;
    }

    bool saturation(const char* device, float& s, bool write)
    {
        return each(device, [&](int adapter, int screen) { return one(adapter, screen, s, write); });
    }

    Panel gpuScaling(bool& on, bool write)
    {
        bool found = false, all = true, good = true;
        if (scaleGet == nullptr || scaleSet == nullptr) return Panel::missing;
        each(nullptr, [&](int adapter, int screen)
        {
            int can = 0, now = 0, def = 0;
            if (scaleGet(adapter, screen, &can, &now, &def) != 0 || can == 0) return false;
            found = true;
            if (write && (now != 0) != on)
                good = scaleSet(adapter, screen, on ? 1 : 0) == 0 && scaleGet(adapter, screen, &can, &now, &def) == 0 && (now != 0) == on && good;
            all = all && now != 0;
            return false;  // every screen
        });
        if (!found || !good) return Panel::missing;
        on = all;
        return Panel::set;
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

// AMD's clocks (ADLX): RX 5000 and later. An older card says its name and stays as it is
struct AmdTuning
{
    adlx::IADLXSystem* system = nullptr;
    adlx::IADLXGPUTuningServicesPtr tuning;
    adlx::IADLXPerformanceMonitoringServicesPtr watch;

    AmdTuning()
    {
        ADLXInitialize_Fn init = nullptr;
        ADLXQueryFullVersion_Fn version = nullptr;
        const auto dll = LoadLibraryExW(ADLX_DLL_NAMEW, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        load(dll, ADLX_INIT_FUNCTION_NAME, init);
        load(dll, ADLX_QUERY_FULL_VERSION_FUNCTION_NAME, version);
        adlx_uint64 theirs = 0;
        if (init == nullptr || version == nullptr || ADLX_FAILED(version(&theirs))) return;
        // An older driver may refuse a library newer than itself; what is used here is in every version
        if (ADLX_FAILED(init(juce::jmin(theirs, (adlx_uint64) ADLX_FULL_VERSION), &system)) || system == nullptr) { system = nullptr; return; }
        system->GetGPUTuningServices(&tuning);
        system->GetPerformanceMonitoringServices(&watch);
    }

    struct Card
    {
        adlx::IADLXGPUPtr gpu;
        adlx::IADLXManualGraphicsTuning2Ptr core;
        adlx::IADLXManualVRAMTuning2Ptr memory;
        AmdClock coreClock, memoryClock;
        CardTune says;
    };

    void read(Card& c)
    {
        adlx_bool can = false, own = false;
        adlx::IADLXInterfacePtr any;
        tuning->IsAtFactory(c.gpu, &own);
        // The factory's number: as the driver says it, or the present one while nothing has been changed
        auto number = [&](AmdClock& k, const ADLX_IntRange& r, bool said) { k.lo = r.minValue; k.hi = r.maxValue; k.step = r.step; if (!said) k.factory = k.now; return said || own; };
        ADLX_IntRange range {};
        if (ADLX_SUCCEEDED(tuning->IsSupportedManualGFXTuning(c.gpu, &can)) && can && ADLX_SUCCEEDED(tuning->GetManualGFXTuning(c.gpu, &any)))
            if (c.core = adlx::IADLXManualGraphicsTuning2Ptr(any); c.core != nullptr && ADLX_SUCCEEDED(c.core->GetGPUMaxFrequencyRange(&range)) && ADLX_SUCCEEDED(c.core->GetGPUMaxFrequency(&c.coreClock.now)))
            {
                const adlx::IADLXManualGraphicsTuning2_1Ptr more(any);
                if (number(c.coreClock, range, more != nullptr && ADLX_SUCCEEDED(more->GetGPUMaxFrequencyDefault(&c.coreClock.factory))))
                    readAmd(c.coreClock, kCoreMost, c.says.core, c.says.coreMax, c.says.coreMin);
            }
        any.Release();
        can = false;
        if (ADLX_SUCCEEDED(tuning->IsSupportedManualVRAMTuning(c.gpu, &can)) && can && ADLX_SUCCEEDED(tuning->GetManualVRAMTuning(c.gpu, &any)))
            if (c.memory = adlx::IADLXManualVRAMTuning2Ptr(any); c.memory != nullptr && ADLX_SUCCEEDED(c.memory->GetMaxVRAMFrequencyRange(&range)) && ADLX_SUCCEEDED(c.memory->GetMaxVRAMFrequency(&c.memoryClock.now)))
            {
                const adlx::IADLXManualVRAMTuning2_1Ptr more(any);
                if (number(c.memoryClock, range, more != nullptr && ADLX_SUCCEEDED(more->GetMaxVRAMFrequencyDefault(&c.memoryClock.factory))))
                    readAmd(c.memoryClock, kMemoryMost, c.says.memory, c.says.memoryMax, c.says.memoryMin);
            }
        const char* name = nullptr;
        c.says.found = c.says.amd = true;
        if (ADLX_SUCCEEDED(c.gpu->Name(&name)) && name != nullptr) juce::String::fromUTF8(name).copyToUTF8(c.says.name, sizeof(c.says.name));
        adlx::IADLXGPUMetricsPtr m;
        if (watch == nullptr || ADLX_FAILED(watch->GetCurrentGPUMetrics(c.gpu, &m)) || m == nullptr) return;
        adlx_double heat = 0, busy = 0;
        m->GPUTemperature(&heat);
        m->GPUUsage(&busy);
        m->GPUClockSpeed(&c.says.coreNow);
        m->GPUVRAMClockSpeed(&c.says.memoryNow);
        c.says.heat = juce::roundToInt(heat);
        c.says.load = juce::roundToInt(busy);
    }

    // The first card that can be tuned, else the first one
    Card find()
    {
        Card best;
        adlx::IADLXGPUListPtr all;
        if (system == nullptr || tuning == nullptr || ADLX_FAILED(system->GetGPUs(&all)) || all == nullptr) return best;
        for (adlx_uint i = all->Begin(); i != all->End(); ++i)
        {
            Card c;
            if (ADLX_FAILED(all->At(i, &c.gpu)) || c.gpu == nullptr) continue;
            read(c);
            if (!best.says.found || c.says.coreMax > 0) best = c;
            if (best.says.coreMax > 0) break;
        }
        return best;
    }

    int tune(int core, int memory, bool giveBack)
    {
        auto c = find();
        if (!c.says.found) return -3;
        if (c.says.coreMax + c.says.memoryMax <= 0) return -104;
        auto done = [](ADLX_RESULT r) { return ADLX_SUCCEEDED(r) ? 0 : -kAmdError - (int) r; };
        if (c.says.coreMax > 0)
            if (const int e = done(c.core->SetGPUMaxFrequency(amdValue(c.coreClock, coreFor(c.says, core, giveBack)))); e != 0) return e;
        if (c.says.memoryMax > 0)
            if (const int e = done(c.memory->SetMaxVRAMFrequency(amdValue(c.memoryClock, memoryFor(c.says, memory, giveBack)))); e != 0) return e;
        return tuned(find().says, core, memory, giveBack) ? 0 : -kAmdError;
    }
};

std::mutex oneAtATime;  // the filter asks from the window's thread, the Performance page from its own
Nvidia& nvidia() { static Nvidia n; return n; }
Amd& amd() { static Amd a; return a; }
AmdTuning& amdTuning() { static auto& a = *new AmdTuning; return a; }  // never undone: the driver's library may be gone first when the app closes
}

const char* driverSaturation(const juce::String& device, float& s, bool write, juce::String* note)
{
    driverNote.clear();
    const juce::ScopeGuard tell { [&] { if (note != nullptr) *note = driverNote; } };
    if (nvidia().saturation(device.toRawUTF8(), s, write)) return "NVIDIA";
    return amd().saturation(device.toRawUTF8(), s, write) ? "AMD" : nullptr;
}

std::vector<DriverValue> nvidiaRead(const std::vector<uint32_t>& ids) { std::lock_guard l(oneAtATime); return nvidia().get3d(ids); }
bool nvidiaWrite(uint32_t id, const uint32_t* value) { std::lock_guard l(oneAtATime); return nvidia().set3d(id, value); }
CardTune cardTune()
{
    std::lock_guard l(oneAtATime);
    CardTune t;
    uint32_t v = 0;
    return nvidia().tune(t, v) != nullptr ? t : amdTuning().find().says;
}

int tuneCard(int core, int memory, bool giveBack)
{
    std::lock_guard l(oneAtATime);
    CardTune t;
    uint32_t v = 0;
    void* card = nvidia().tune(t, v);
    if (card == nullptr) return amdTuning().tune(core, memory, giveBack);
    if (nvidia().setStates == nullptr) return -3;  // NVAPI_NO_IMPLEMENTATION
    auto p = std::make_unique<Pstates20>(wantedTune(t, core, memory, giveBack));
    if (p->numClocks == 0) return -104;  // NVAPI_NOT_SUPPORTED: nothing can be changed on this one
    p->version = v;
    if (const int e = nvidia().setStates(card, p.get()); e != 0) return e;
    nvidia().tune(t, v);
    return tuned(t, core, memory, giveBack) ? 0 : -1;
}

Panel amdScaling(bool& on, bool write) { std::lock_guard l(oneAtATime); return amd().gpuScaling(on, write); }
}
#endif
