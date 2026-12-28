#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

// "Le coupable": what was taken away from a game while it ran, second after second, and by whom.
// Without JUCE nor Windows (tested in tests/filter_test.cpp); MatchWatch is in Culprit.cpp
namespace juce { class String; }
namespace vv
{
struct Use { std::string name; float cpu = 0, disk = 0, ram = 0; };  // a program: % of the whole processor, MB/s read and written, MB
struct Second
{
    float cpu = 0, ram = 0;        // %, all programs together
    float speed = 0;               // % of the processor's own speed, 0 when Windows does not say
    float box = -2, net = -2;      // ms to the player's box and to the internet; -1: no answer, -2: not asked
    float frozen = 0;              // ms, the longest wait for a picture that ended in this second; only known while the clips record
    bool battery = false;
    std::vector<Use> others;       // every program but the game
};

enum class Blame { program, memory, box, internet, heat, battery };
struct Culprit
{
    Blame what = Blame::program;
    std::string name;   // the program; for the memory, the one that holds the most of it
    int seconds = 0;    // how long it lasted, all moments together
    float worst = 0;    // program: % of the processor, or MB/s with disk; memory: %; box and internet: ms, 0 when it was cut; heat: % of the speed left
    int freezes = 0;    // those of the game at the same moment
    bool disk = false;  // it was the disk alone, not the processor
};
constexpr int kSlices = 96;
struct MatchLine { int seconds = 0, freezes = 0; std::vector<Culprit> culprits; std::vector<int> line; };  // the worst first. line: for each slice of the match, a culprit's place or -1

// How much each one weighs against the others: a cut of the internet is felt more than a busy processor
inline float weight(const Culprit& c)
{
    const float each = c.what == Blame::box || c.what == Blame::internet ? 3.0f : c.what == Blame::memory || c.disk ? 0.5f : 1.0f;
    return each * (float) c.seconds + 5.0f * (float) c.freezes;
}

class MatchLog
{
public:
    void add(const Second& s)
    {
        const int at = seconds++;
        net.push_back(s.net);
        box.push_back(s.box);
        if (s.frozen > 0) frozen.push_back(at);
        if (seconds > kSettle)
        {
            // Processor and disk: only when the game was short of them, or froze right then
            const bool tight = s.cpu >= 85.0f, stuck = s.frozen > 0;
            auto look = [&](const std::vector<Use>& list, int when)
            {
                if (const auto* u = most(list, &Use::cpu); u != nullptr && u->cpu >= (tight ? 10.0f : 15.0f)) blame({ Blame::program, u->name, 0, u->cpu, 0, false }, when);
                else if (const auto* d = most(list, &Use::disk); d != nullptr && d->disk >= 40.0f) blame({ Blame::program, d->name, 0, d->disk, 0, true }, when);
            };
            if (tight || stuck) look(s.others, at);
            else if (const auto* d = most(s.others, &Use::disk); d != nullptr && d->disk >= 40.0f) blame({ Blame::program, d->name, 0, d->disk, 0, true }, at);
            if (stuck && at > 0) look(before, at - 1);  // the wait may have begun in the second before
            if (s.ram >= 95.0f) { const auto* m = most(s.others, &Use::ram); blame({ Blame::memory, m != nullptr ? m->name : std::string(), 0, s.ram, 0, false }, at); }
            slow = s.speed > 0 && s.speed < 75.0f && s.cpu >= 35.0f ? slow + 1 : 0;
            if (slow >= 5) blame({ s.battery ? Blame::battery : Blame::heat, {}, 0, s.speed, 0, false }, at);
        }
        before = s.others;
    }

    MatchLine finish() const
    {
        MatchLine m;
        m.seconds = seconds;
        m.freezes = (int) std::count_if(frozen.begin(), frozen.end(), [](int at) { return at >= kSettle; });
        auto all = said;
        connection(all);
        for (auto& c : all)
        {
            c.is.seconds = (int) c.when.size();
            for (int f : frozen) c.is.freezes += f >= kSettle && std::any_of(c.when.begin(), c.when.end(), [f](int w) { return std::abs(w - f) <= 1; });
        }
        // What lasted a few seconds in an hour is not worth a word, unless the game froze with it
        all.erase(std::remove_if(all.begin(), all.end(), [&](auto& c) { return c.is.freezes == 0 && weight(c.is) < std::max(6.0f, (float) seconds * 0.004f); }), all.end());
        std::stable_sort(all.begin(), all.end(), [](auto& a, auto& b) { return weight(a.is) > weight(b.is); });
        if (all.size() > 5) all.resize(5);
        m.line.assign(kSlices, -1);
        for (size_t i = all.size(); i-- > 0;)  // the worst last: it is the one that shows
        {
            m.culprits.insert(m.culprits.begin(), all[i].is);
            for (int w : all[i].when) m.line[(size_t) std::min<int64_t>(kSlices - 1, (int64_t) w * kSlices / std::max(1, seconds))] = (int) i;
        }
        return m;
    }

    static constexpr int kSettle = 30;  // the first seconds of a game are its loading

private:
    struct Said { Culprit is; std::vector<int> when; };
    static const Use* most(const std::vector<Use>& list, float Use::* what)
    {
        const auto it = std::max_element(list.begin(), list.end(), [what](auto& a, auto& b) { return a.*what < b.*what; });
        return it == list.end() ? nullptr : &*it;
    }
    static void put(std::vector<Said>& list, const Culprit& c, int at)
    {
        auto it = std::find_if(list.begin(), list.end(), [&](auto& s) { return s.is.what == c.what && (s.is.name == c.name || c.what == Blame::memory); });
        if (it == list.end()) it = list.insert(list.end(), { c, {} });
        const bool lower = c.what == Blame::heat || c.what == Blame::battery;
        const bool cut = (c.what == Blame::box || c.what == Blame::internet) && (c.worst == 0 || it->is.worst == 0);
        if (cut) it->is.worst = 0;
        else if (it->is.disk != c.disk) { if (it->is.disk) it->is = c; }  // a program that took both: its processor is what is told
        else if (lower ? c.worst < it->is.worst : c.worst > it->is.worst) { it->is.worst = c.worst; it->is.name = c.name; }
        const auto recent = it->when.end() - std::min<long>(3, (long) it->when.size());  // a second can be told twice, right after
        if (std::find(recent, it->when.end(), at) == it->when.end()) it->when.push_back(at);
    }
    void blame(const Culprit& c, int at) { put(said, c, at); }

    // Once the match is over: what is slow for this line is only known then
    void connection(std::vector<Said>& all) const
    {
        const float usual = middle(net), home = middle(box);
        if (usual < 0) return;  // it never answers here: some networks keep these questions out
        int missed = 0, last = 0;
        for (int i = kSettle; i < seconds; ++i)
        {
            const float n = net[(size_t) i], b = box[(size_t) i];
            if (n < -1.5f) continue;
            const bool athome = home >= 0 && (b < 0 || b > home + 60.0f);
            // Asked every other second: an answer speaks for the two
            auto tell = [&, who = athome ? Blame::box : Blame::internet](int at) { for (int k : { at, at + 1 }) if (k < seconds) put(all, { who, {}, 0, std::max(0.0f, n), 0, false }, k); };
            missed = n < 0 ? missed + 1 : 0;
            if (missed == 2) tell(last);  // one lost on the way is nothing
            if (missed >= 2 || n > usual + 80.0f) tell(i);
            last = i;
        }
    }
    static float middle(const std::vector<float>& list)
    {
        std::vector<float> got;
        for (float v : list) if (v >= 0) got.push_back(v);
        if (got.size() < 5) return -1;
        std::nth_element(got.begin(), got.begin() + (long) (got.size() / 2), got.end());
        return got[got.size() / 2];
    }

    int seconds = 0, slow = 0;
    std::vector<int> frozen;
    std::vector<float> net, box;
    std::vector<Use> before;
    std::vector<Said> said;
};

// What can be done about a program. calm: VX Optic can put it behind the game
enum class Remedy { calm, antivirus, update, windows, cheat, voice, ours };
inline Remedy remedyFor(std::string exe)
{
    for (auto& c : exe) c = (char) std::tolower((unsigned char) c);
    const auto is = [&](std::initializer_list<const char*> list) { return std::any_of(list.begin(), list.end(), [&](const char* n) { return exe.rfind(n, 0) == 0; }); };  // how it begins
    if (is({ "vxoptic", "vx optic" })) return Remedy::ours;
    if (is({ "msmpeng", "mssense", "nissrv", "mpcmdrun", "avast", "avg", "bdservice", "mcshield", "ekrn", "avp.", "mbam", "nortonsec" })) return Remedy::antivirus;
    if (is({ "tiworker", "trustedinstaller", "mousocore", "usoclient", "wuauclt", "wudfhost", "compattelrunner" })) return Remedy::update;
    if (is({ "easyanticheat", "beservice", "vgc.", "vgtray", "faceit" })) return Remedy::cheat;
    if (is({ "discord", "ts3client", "teamspeak", "obs64", "obs32", "streamlabs", "tiktok live", "visxeur" })) return Remedy::voice;
    if (exe.find(".exe") == std::string::npos  // "System", "Registry", "Memory Compression"
        || is({ "svchost", "dwm.", "csrss", "searchindexer", "searchprotocolhost", "audiodg", "wmiprvse", "runtimebroker", "explorer.", "services.", "lsass", "conhost", "taskmgr", "sppsvc", "dllhost" })) return Remedy::windows;
    return Remedy::calm;
}

class Recorder;
juce::String culpritSelfTest();
// Once a second on its own thread: what the Task Manager shows, and one ping. The game itself is never opened nor read
class MatchWatch
{
public:
    MatchWatch(std::string game, Recorder& pictures);  // game: its program, "rust.exe"
    ~MatchWatch();
    void rest(bool on);  // Alt + Tab: what happens there is not the game's trouble
    MatchLine finish();

private:
    friend juce::String culpritSelfTest();
    struct Impl;
    std::unique_ptr<Impl> impl;
};
std::string programTitle(const std::string& exe);  // "Google Chrome" for a "chrome.exe" that runs; the program's own name else
}
