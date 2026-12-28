#include "Culprit.h"
#include "Clips.h"
#if JUCE_WINDOWS
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <unordered_map>
#define NOMINMAX
#include <windows.h>
#include <winternl.h>
#include <tlhelp32.h>
#include <iphlpapi.h>
#include <ipexport.h>
#include <icmpapi.h>
#include <pdh.h>
#include <pdhmsg.h>

namespace vv
{
// What Windows answers about every program at once (the first fields of winternl.h's SYSTEM_PROCESS_INFORMATION, those it leaves unnamed too)
struct ProgramRow
{
    ULONG next, threads;
    LARGE_INTEGER ownMemory;
    ULONG faults, mostThreads;
    ULONGLONG cycles;
    LARGE_INTEGER born, user, kernel;
    UNICODE_STRING name;
    LONG priority;
    HANDLE id, parent;
    ULONG handles, session;
    ULONG_PTR key;
    SIZE_T peakVirtual, virtual_;
    ULONG pageFaults;
    SIZE_T peakSet, set, peakPaged, paged, peakOther, other, pageFile, peakPageFile, privatePages;
    LARGE_INTEGER reads, writes, others, readBytes, writtenBytes, otherBytes;
};

static long long whole(const FILETIME& f) { return (long long) (((ULONGLONG) f.dwHighDateTime << 32) | f.dwLowDateTime); }

struct MatchWatch::Impl
{
    // What both threads use. The one that asks may be waiting for an answer when the match ends: it is left to end by itself
    struct Shared
    {
        std::mutex lock;
        std::condition_variable wake;
        bool quit = false;
        std::atomic<bool> resting { false };
        std::atomic<float> box { -2.0f }, net { -2.0f };
        bool pause(int ms) { std::unique_lock<std::mutex> l(lock); wake.wait_for(l, std::chrono::milliseconds(ms), [this] { return quit; }); return !quit; }
    };
    Impl(std::string g, Recorder& r) : game(std::move(g)), pictures(r)
    {
        for (auto& c : game) c = (char) std::tolower((unsigned char) c);
        worker = std::thread([this] { run(); });
        std::thread([s = shared] { ask(*s); }).detach();
    }
    ~Impl() { stop(); }
    void stop()
    {
        { const std::lock_guard<std::mutex> l(shared->lock); shared->quit = true; }
        shared->wake.notify_all();
        if (worker.joinable()) worker.join();
    }

    void run()
    {
        using Query = NTSTATUS(NTAPI*)(ULONG, void*, ULONG, ULONG*);
        const auto query = (Query) (void*) GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQuerySystemInformation");
        if (query == nullptr) return;
        PDH_HQUERY counters = nullptr;
        PDH_HCOUNTER speed = nullptr;
        if (PdhOpenQueryW(nullptr, 0, &counters) != ERROR_SUCCESS || PdhAddEnglishCounterW(counters, L"\\Processor Information(_Total)\\% Processor Performance", 0, &speed) != ERROR_SUCCESS) speed = nullptr;
        struct Was { long long born = 0, time = 0, bytes = 0; std::string name; };
        std::unordered_map<ULONG_PTR, Was> was, now;
        std::vector<uint8_t> room(1 << 20);
        const double cores = (double) std::max<DWORD>(1, GetActiveProcessorCount(ALL_PROCESSOR_GROUPS));
        long long idleWas = 0, allWas = 0;
        auto at = std::chrono::steady_clock::now();
        auto used = [] { FILETIME a, b, k, u; return GetThreadTimes(GetCurrentThread(), &a, &b, &k, &u) ? (double) (whole(k) + whole(u)) / 1.0e4 : 0.0; };
        do
        {
            const auto t = std::chrono::steady_clock::now();
            const double since = std::chrono::duration<double>(t - at).count();
            at = t;
            if (shared->resting) { was.clear(); (void) pictures.froze(); continue; }
            ULONG size = 0;
            NTSTATUS st = query(5, room.data(), (ULONG) room.size(), &size);
            while (st == (NTSTATUS) 0xC0000004L && room.size() < (1u << 26)) { room.resize(room.size() * 2); st = query(5, room.data(), (ULONG) room.size(), &size); }
            if (st < 0) continue;

            Second s;
            const bool first = was.empty();
            std::unordered_map<std::string, Use> all;
            now.clear();
            for (size_t o = 0;;)
            {
                const auto& p = *(const ProgramRow*) (room.data() + o);
                if (const auto id = (ULONG_PTR) p.id; id != 0)  // 0: nobody uses the processor
                {
                    auto it = was.find(id);
                    Was w;
                    w.born = p.born.QuadPart;
                    w.time = p.user.QuadPart + p.kernel.QuadPart;
                    w.bytes = p.readBytes.QuadPart + p.writtenBytes.QuadPart;
                    const bool same = it != was.end() && it->second.born == w.born;
                    w.name = same ? std::move(it->second.name) : p.name.Buffer == nullptr ? std::string("System") : std::string(juce::String(p.name.Buffer, (size_t) p.name.Length / sizeof(wchar_t)).toLowerCase().toRawUTF8());
                    if (w.name != game)
                    {
                        auto& u = all[w.name];
                        const long long t0 = same ? it->second.time : first ? w.time : 0, b0 = same ? it->second.bytes : first ? w.bytes : 0;  // one that has just begun: all it did is of this second
                        u.cpu += (float) ((double) (w.time - t0) / 1.0e5 / std::max(0.2, since) / cores);
                        u.disk += (float) ((double) (w.bytes - b0) / 1048576.0 / std::max(0.2, since));
                        u.ram += (float) p.ownMemory.QuadPart / 1048576.0f;
                    }
                    now[id] = std::move(w);
                }
                if (p.next == 0) break;
                o += p.next;
            }
            was.swap(now);

            FILETIME i, k, u;
            GetSystemTimes(&i, &k, &u);
            const auto idle = whole(i), total = whole(k) + whole(u);  // the kernel time includes the idle time
            s.cpu = total > allWas ? (float) (100.0 - 100.0 * (double) (idle - idleWas) / (double) (total - allWas)) : 0.0f;
            idleWas = idle;
            allWas = total;
            MEMORYSTATUSEX m {};
            m.dwLength = sizeof(m);
            if (GlobalMemoryStatusEx(&m)) s.ram = (float) m.dwMemoryLoad;
            SYSTEM_POWER_STATUS power {};
            s.battery = GetSystemPowerStatus(&power) && power.ACLineStatus == 0;
            PDH_FMT_COUNTERVALUE v {};
            if (speed != nullptr && PdhCollectQueryData(counters) == ERROR_SUCCESS && PdhGetFormattedCounterValue(speed, PDH_FMT_DOUBLE | PDH_FMT_NOCAP100, nullptr, &v) == ERROR_SUCCESS) s.speed = (float) v.doubleValue;
            s.frozen = (float) pictures.froze();
            s.box = shared->box.exchange(-2.0f);
            s.net = shared->net.exchange(-2.0f);
            if (first) began = used();
            if (first || since > 8.0) continue;  // nothing to compare with yet, or the PC slept
            for (auto& [name, use] : all)
                if (use.cpu >= 2.0f || use.disk >= 8.0f || use.ram >= 700.0f) { use.name = name; s.others.push_back(use); }
            fastest = std::max(fastest, s.speed);
            log.add(s);
            for (int more = std::min(7, (int) std::lround(since) - 1); more > 0; --more) { s.box = s.net = -2; s.frozen = 0; log.add(s); }  // the processor was so busy that this came late: those seconds count too
        }
        while (shared->pause(1000));
        if (counters != nullptr) PdhCloseQuery(counters);
        spent = used() - began;
    }

    // One small question to the internet and one to the player's box, every other second
    static void ask(Shared& shared)
    {
        const HANDLE echo = IcmpCreateFile();
        if (echo == INVALID_HANDLE_VALUE) return;
        auto one = [&](IPAddr to)
        {
            char word[32] {}, answer[sizeof(ICMP_ECHO_REPLY) + sizeof(word) + 8];
            const auto t = std::chrono::steady_clock::now();
            const auto n = IcmpSendEcho(echo, to, word, sizeof(word), nullptr, answer, sizeof(answer), 500);
            return n > 0 && ((ICMP_ECHO_REPLY*) answer)->Status == IP_SUCCESS ? std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t).count() : -1.0f;
        };
        do
        {
            if (shared.resting) continue;
            constexpr IPAddr cloudflare = 0x01010101;  // 1.1.1.1
            MIB_IPFORWARDROW row {};
            const bool out = GetBestRoute(cloudflare, 0, &row) == NO_ERROR;
            shared.box = out && row.dwForwardNextHop != 0 ? one(row.dwForwardNextHop) : -1.0f;
            shared.net = out ? one(cloudflare) : -1.0f;
        }
        while (shared.pause(2000));
        IcmpCloseHandle(echo);
    }

    std::string game;
    Recorder& pictures;
    MatchLog log;
    const std::shared_ptr<Shared> shared = std::make_shared<Shared>();
    float fastest = 0;
    double began = 0, spent = 0;  // ms of processor: once at the start of the match (Windows' counters are slow to open), then over all its seconds
    std::thread worker;  // last: it uses all the rest
};

MatchWatch::MatchWatch(std::string game, Recorder& pictures) : impl(std::make_unique<Impl>(std::move(game), pictures)) {}
MatchWatch::~MatchWatch() = default;
void MatchWatch::rest(bool on) { impl->shared->resting = on; }
MatchLine MatchWatch::finish() { impl->stop(); return impl->log.finish(); }

std::string programTitle(const std::string& exe)
{
    const auto wanted = juce::String::fromUTF8(exe.c_str());
    juce::String title;
    const HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32W e {};
    e.dwSize = sizeof(e);
    if (snap != INVALID_HANDLE_VALUE)
    {
        for (BOOL ok = Process32FirstW(snap, &e); ok && title.isEmpty(); ok = Process32NextW(snap, &e))
        {
            if (!wanted.equalsIgnoreCase(juce::String(e.szExeFile))) continue;
            const HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, e.th32ProcessID);
            if (h == nullptr) break;
            wchar_t path[MAX_PATH * 2] {};
            DWORD n = MAX_PATH * 2, none = 0;
            const bool known = QueryFullProcessImageNameW(h, 0, path, &n);
            CloseHandle(h);
            if (!known) break;
            std::vector<uint8_t> info(GetFileVersionInfoSizeW(path, &none));
            struct { WORD language, page; }* way = nullptr;
            UINT size = 0;
            if (info.empty() || !GetFileVersionInfoW(path, 0, (DWORD) info.size(), info.data()) || !VerQueryValueW(info.data(), L"\\VarFileInfo\\Translation", (void**) &way, &size) || size < 4) break;
            wchar_t* said = nullptr;
            const auto what = "\\StringFileInfo\\" + juce::String::toHexString((int) way->language).paddedLeft('0', 4) + juce::String::toHexString((int) way->page).paddedLeft('0', 4) + "\\FileDescription";
            if (VerQueryValueW(info.data(), what.toWideCharPointer(), (void**) &said, &size) && size > 1) title = juce::String(said).trim();
            break;
        }
        CloseHandle(snap);
    }
    return title.toRawUTF8();
}

// The build machine: a program that takes the whole processor while a "game" runs must be found, by its name, and the watch itself must cost next to nothing
juce::String culpritSelfTest()
{
    juce::ScopedJuceInitialiser_GUI gui;
    Recorder none;
    MatchWatch quiet("game.exe", none);
    Sleep(8000);
    quiet.impl->stop();
    const double cost = quiet.impl->spent / 70.0;  // % of one core, over the seven seconds after the first one
    MatchWatch w("game.exe", none);
    Sleep((MatchLog::kSettle + 3) * 1000);
    juce::OwnedArray<juce::ChildProcess> busy;
    for (DWORD i = 0; i < GetActiveProcessorCount(ALL_PROCESSOR_GROUPS); ++i) busy.add(new juce::ChildProcess())->start("powershell -NoProfile -Command \"while ($true) {}\"");
    Sleep(14000);
    const auto title = programTitle("powershell.exe");
    for (auto* p : busy) p->kill();
    const auto m = w.finish();
    juce::String out;
    for (auto& c : m.culprits) out << ", " << (int) c.what << " " << c.name.c_str() << " " << c.seconds << " s, worst " << c.worst;
    const bool found = !m.culprits.empty() && m.culprits[0].name == "powershell.exe" && m.culprits[0].seconds >= 8 && m.culprits[0].worst > 60.0f && title.find("PowerShell") != std::string::npos;
    return juce::String(found && cost < 3.0 ? "ok" : "FAILED") + ": " + juce::String(m.seconds) + " s watched for " + juce::String(cost, 2) + " % of one core (" + juce::String(quiet.impl->began, 0) + " ms to begin), processor at " + juce::String(w.impl->fastest, 0)
           + " % of its speed, \"" + juce::String::fromUTF8(title.c_str()) + "\"" + out;
}
}
#else
namespace vv
{
// For testing only: VXOPTIC_FAKE_MATCH=1, a match with everything in it
struct MatchWatch::Impl {};
MatchWatch::MatchWatch(std::string, Recorder&) : impl(std::make_unique<Impl>()) {}
MatchWatch::~MatchWatch() = default;
void MatchWatch::rest(bool) {}
MatchLine MatchWatch::finish()
{
    if (juce::SystemStats::getEnvironmentVariable("VXOPTIC_FAKE_MATCH", {}).isEmpty()) return {};
    MatchLog l;
    for (int i = 0; i < 4320; ++i)
    {
        Second s;
        s.cpu = 62;
        s.ram = 71;
        s.speed = 118;
        s.others = { { "chrome.exe", 5, 1, 2900 }, { "discord.exe", 2, 0, 410 }, { "msmpeng.exe", 1, 2, 240 } };
        if (i % 2 == 0) { s.box = 2; s.net = 13; }
        if ((i > 1500 && i < 1720) || (i > 2600 && i < 2660)) { s.cpu = 98; s.others[0].cpu = i == 1600 ? 38.0f : 24.0f; }
        if (i == 1555 || i == 1610 || i == 2630 || i == 900) s.frozen = 420;
        if (i > 3300 && i < 3312 && i % 2 == 0) s.net = -1;
        if (i > 420 && i < 500) s.others[2].disk = 130;
        l.add(s);
    }
    return l.finish();
}
std::string programTitle(const std::string& exe) { return exe == "chrome.exe" ? "Google Chrome" : ""; }
juce::String culpritSelfTest() { return "nothing to test here"; }
}
#endif
