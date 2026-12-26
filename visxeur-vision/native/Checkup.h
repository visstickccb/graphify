#pragma once
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

// "Bilan du PC": what holds the games back on this PC, and how much of it can be put right.
// Without JUCE nor Windows (tested in tests/filter_test.cpp); readPc() is in Checkup.cpp
namespace vv
{
struct Stick { int mb = 0, rated = 0, runs = 0, ddr = 0; bool desktop = false, soldered = false; };  // rated, runs: MT/s, 0 when the PC does not say

// The memory sticks in the tables the BIOS hands to Windows (SMBIOS, "memory device" structures)
inline std::vector<Stick> sticksOf(const std::vector<uint8_t>& t)
{
    std::vector<Stick> out;
    for (size_t at = 0; at + 4 <= t.size();)
    {
        const size_t size = t[at + 1];
        if (size < 4 || at + size > t.size()) break;
        auto word = [&](size_t o) { return o + 2 <= size ? (int) t[at + o] | (int) t[at + o + 1] << 8 : 0; };
        if (t[at] == 17 && size >= 0x17)
        {
            Stick s;
            const int mb = word(0x0C);
            s.mb = mb == 0x7FFF && size >= 0x20 ? word(0x1C) | (word(0x1E) & 0x7FFF) << 16 : mb == 0xFFFF ? 0 : (mb & 0x8000) != 0 ? (mb & 0x7FFF) / 1024 : mb;
            s.desktop = t[at + 0x0E] == 0x09;                               // DIMM
            s.soldered = t[at + 0x0E] == 0x0B || t[at + 0x0E] == 0x05;      // row of chips, chip
            s.ddr = t[at + 0x12] == 0x18 ? 3 : t[at + 0x12] == 0x1A ? 4 : t[at + 0x12] == 0x22 ? 5 : 0;
            s.rated = word(0x15);
            s.runs = word(0x20);
            if (s.rated == 0xFFFF) s.rated = 0;
            if (s.runs == 0xFFFF) s.runs = 0;
            if (s.mb > 0) out.push_back(s);
        }
        at += size;
        while (at + 1 < t.size() && (t[at] != 0 || t[at + 1] != 0)) ++at;  // its texts, up to two zeros
        at += 2;
    }
    return out;
}

struct PcFacts
{
    int hz = 0, bestHz = 0;           // the slowest screen against what it can do; bestHz 0: every screen is at its best
    bool otherCard = false, wrongPort = false;  // two graphics cards; the main screen is plugged in the small one
    std::vector<Stick> sticks;
    int ramGb = 0, ramUsed = 0;       // %
    double freeGb = -1.0, diskGb = 0.0;
    int hdd = -1;                     // Windows' disk: 1 a hard drive, 0 an SSD, -1 unknown
    int driverDays = -1, upDays = 0;
    bool onBattery = false, laptop = false;
    int windowsOff = 0;               // the switches of the "PC" side that are off
    std::string card;                 // the big one
};

enum class Check { port, screen, stick, ram, speed, baseSpeed, battery, disk, hdd, windows, full, driver, restart };
struct Checked { Check what; int lost; };  // lost: points out of 100; 0 when it is as it should be

// What could be read only, the worst first
inline std::vector<Checked> checkup(const PcFacts& p)
{
    std::vector<Checked> all;
    auto add = [&](Check c, bool wrong, int points) { all.push_back({ c, wrong ? points : 0 }); };
    if (p.otherCard && !p.laptop) add(Check::port, p.wrongPort, 40);
    if (p.hz > 0) add(Check::screen, p.bestHz > p.hz + 1, 20);
    if (p.ramGb > 0) add(Check::ram, p.ramGb < 12, p.ramGb < 7 ? 25 : 15);
    if (!p.sticks.empty() && std::none_of(p.sticks.begin(), p.sticks.end(), [](auto& s) { return s.soldered; })) add(Check::stick, p.sticks.size() == 1, 12);
    if (!p.sticks.empty() && p.sticks[0].runs > 0)
    {
        const auto& s = p.sticks[0];
        const bool slow = s.rated > s.runs + 100;
        // Many boards only tell the speed in use: a desktop left at the first speed of its kind has likely never been set up in the BIOS
        const bool base = !slow && s.desktop && ((s.ddr == 4 && s.runs <= 2400) || (s.ddr == 5 && s.runs <= 4800));
        if (base) add(Check::baseSpeed, true, 6);
        else if (!slow || s.desktop) add(Check::speed, slow, 12);  // a laptop held back by its maker: nothing to be done, nothing said
    }
    if (p.laptop) add(Check::battery, p.onBattery, 20);
    if (p.freeGb >= 0.0 && p.diskGb > 0.0) add(Check::disk, p.freeGb < 15.0 || p.freeGb < p.diskGb * 0.07, p.freeGb < 5.0 ? 15 : 8);
    if (p.hdd >= 0) add(Check::hdd, p.hdd == 1, 12);
    add(Check::windows, p.windowsOff > 0, std::min(10, 2 * p.windowsOff));
    if (p.ramUsed > 0) add(Check::full, p.ramUsed >= 85, 6);
    if (p.driverDays >= 0) add(Check::driver, p.driverDays > 270, 6);
    add(Check::restart, p.upDays >= 7, 4);
    std::stable_sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.lost > b.lost; });
    return all;
}

inline int scoreOf(const std::vector<Checked>& all)
{
    int score = 100;
    for (auto& c : all) score -= c.lost;
    return std::max(5, score);
}

PcFacts readPc();  // not the screens nor windowsOff. A few ms, not on the window's thread
}
