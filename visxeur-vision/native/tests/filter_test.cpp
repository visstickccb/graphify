#include <string>
// g++ -std=c++17 -I.. tests/filter_test.cpp -o filter_test && ./filter_test
#include "Moments.h"
#include "Filter.h"
#include "Auto.h"
#include "Modes.h"
#include "ClipBuffer.h"
#include "Macro.h"
#include "Reel.h"
#include "Sight.h"
#include "Chime.h"
#include "Cut.h"
#include "Look.h"
#include "Games.h"
#include "LiveOrder.h"
#include "Sens.h"
#include "Fps.h"
#include "Pointer.h"
#include "Mouse.h"
#include "fake_mice.h"
#include "Overclock.h"
#include "Ping.h"
#include "Checkup.h"
#include "Culprit.h"
#include "Montage.h"
#include "../../../banana-mixer/native/Match.h"
#include <memory>
#include <random>
#include <sstream>
#include <tuple>
#include <cassert>
#include <cstdio>

int main()
{
    using namespace vv;
    // Razer mouse: 90 bytes, their sum, and what comes back
    {
        const auto b = mouseBytes(giveDpi(1600));
        assert(b[1] == 0x1f && b[5] == 7 && b[6] == 4 && b[7] == 5 && b[8] == 1 && dpiIn(b) == 1600 && b[11] == 6 && b[12] == 0x40);
        assert(b[88] == (7 ^ 4 ^ 5 ^ 1) && b[89] == 0);  // both axes alike: they cancel out
        auto back = mouseBytes(askBattery());
        back[0] = 2; back[9] = 255; back[88] = mouseSum(back);
        assert(mouseSaid(askBattery(), back) == MouseSaid::done && batteryIn(back) == 100);
        assert(mouseSaid(askDpi(), back) == MouseSaid::notOurs);
        back[0] = 4; assert(mouseSaid(askBattery(), back) == MouseSaid::asleep);  // the first byte is not in the sum
        back[9] = 3; assert(mouseSaid(askBattery(), back) == MouseSaid::notOurs);
        assert(dpiFrom(813) == 800 && dpiFrom(5) == 100 && dpiFrom(99999) == 30000);
        for (const int hz : { 125, 500, 1000 }) assert(hzIn(mouseBytes(giveHz(hz))) == hz);
        for (const int hz : { 125, 500, 1000, 2000, 4000, 8000 }) assert(fastHzIn(mouseBytes(giveFastHz(hz, 1))) == hz);
        assert(razerTop(0xb7) == 30000 && razerTop(0x6e) == 6400 && razerTop(0x1234) == 0);
    }
    // Whole conversations with make-believe mice, one after the other: found, read, set, read again
    {
        FakeRazer pro, essential, viper, sleeper;
        essential.number = 0xff; essential.battery = 0;  // an older one, by cable: it answers to another number
        viper.fast = true;
        sleeper.asleep = true;
        Razer a(0xb7, std::ref(pro)), c(0x6e, std::ref(essential)), d(0xb2, std::ref(viper)), e(0x7d, std::ref(sleeper));
        MouseNow n;
        assert(a.meet() == MouseNow::here); a.tell(n);
        assert(n.dpi == 1600 && n.dpiHigh == 30000 && n.hz == 1000 && n.battery == 73 && n.rates.size() == 3 && n.keeps);
        assert(a.putDpi(813) == 800 && pro.dpi == 800 && a.putHz(500) && pro.rate == 2);
        n = {}; assert(c.meet() == MouseNow::here); c.tell(n);
        assert(n.dpiHigh == 6400 && n.battery == -1 && c.putDpi(20000) && essential.dpi == 6400);
        n = {}; assert(d.meet() == MouseNow::here); d.tell(n);
        assert(n.hz == 8000 && n.rates.size() == 6 && d.putHz(4000) && viper.rate == 2);
        assert(e.meet() == MouseNow::asleep);

        FakeLogi g305, light;
        g305.at = 3;  // behind two other devices of the same receiver
        light.recent = true; light.title = "PRO X SUPERLIGHT 2 DEX"; light.at = 0xff;
        Logi g(0xc539, std::ref(g305)), l(0xc09b, std::ref(light));
        n = {}; assert(g.meet() == MouseNow::here); g.tell(n);
        assert(n.name == "G305 Lightspeed" && n.dpi == 800 && n.dpiLow == 200 && n.dpiHigh == 12000 && n.hz == 1000 && n.battery == 50 && !n.keeps && !n.profile);
        assert((n.rates == std::vector<int> { 125, 250, 500, 1000 }));
        assert(g.putDpi(1620) == 1600 && g305.dpi == 1600 && g.putHz(250) && g305.rate == 4 && !g.lead(true));
        n = {}; assert(l.meet() == MouseNow::here); l.tell(n);
        assert(n.name == light.title && n.dpiHigh == 44000 && n.hz == 125 && n.rates.size() == 7 && n.battery == 12 && n.profile);
        assert(!l.putDpi(1600) && light.dpi == 800);  // its own profile keeps us out, and we say so
        assert(l.lead(true) && l.putDpi(1613) && light.dpi == 1600 && l.putHz(8000) && light.rate == 6 && l.lead(false) && light.mode == 1);
        g305.asleep = true; assert(Logi(0xc539, std::ref(g305)).meet() == MouseNow::asleep);
        assert(dpiRuns({ 1, 0x90, 3, 0x20, 0, 0 }).size() == 2 && dpiNear(dpiRuns({ 1, 0x90, 3, 0x20, 0, 0 }), 700) == 800 && dpiRuns({ 0xe0, 50, 0, 0 }).empty() && dpiNear({}, 800) == 0);
        assert(chargeAt(3000) == 0 && chargeAt(3811) == 50 && chargeAt(4300) == 100);
    }
    // Defaults change nothing: identity ramp and matrix
    const auto r0 = ramp(defaults());
    for (int c = 0; c < 3; ++c)
        for (int i = 0; i < 256; ++i) assert(std::abs(r0[c][i] - i / 255.0f) < 1e-4f);
    assert(isIdentity(matrix(defaults())));

    // The culprit: who took what from the game, and when
    {
        auto match = [](int length, auto&& at) { MatchLog l; for (int i = 0; i < length; ++i) { Second s; s.cpu = 60; s.ram = 50; s.speed = 110; s.others = { { "chrome.exe", 4, 1, 900 }, { "discord.exe", 2, 0, 300 } }; if (i % 2 == 0) { s.box = 2; s.net = 14; } at(i, s); l.add(s); } return l.finish(); };
        assert(match(600, [](int, Second&) {}).culprits.empty());                                   // a quiet match accuses nobody
        assert(match(600, [](int, Second& s) { s.others[0].cpu = 30; }).culprits.empty());          // nor does a program that had room
        auto m = match(960, [](int i, Second& s) { if (i >= 480 && i < 560) { s.cpu = 97; s.others[0].cpu = i == 500 ? 41.0f : 25.0f; } if (i == 520) s.frozen = 400; });
        assert(m.seconds == 960 && m.freezes == 1 && m.culprits.size() == 1 && m.culprits[0].name == "chrome.exe" && m.culprits[0].seconds == 80 && m.culprits[0].worst == 41.0f && m.culprits[0].freezes == 1);
        assert(m.line[47] == -1 && m.line[48] == 0 && m.line[55] == 0 && m.line[56] == -1);
        m = match(600, [](int i, Second& s) { if (i < 29) { s.cpu = 100; s.others[0].cpu = 50; s.frozen = 900; } });
        assert(m.culprits.empty() && m.freezes == 0);                                                // the loading does not count
        m = match(600, [](int i, Second& s) { if (i == 300) s.others = { { "msmpeng.exe", 22, 80, 200 } }; if (i == 301) s.frozen = 250; });
        assert(m.culprits.size() == 1 && m.culprits[0].name == "msmpeng.exe" && m.culprits[0].freezes == 1);  // seen in the second before the picture came back
        m = match(600, [](int i, Second& s) { if (i == 300) s.net = -1; });
        assert(m.culprits.empty());                                                                  // one question lost on the way
        m = match(600, [](int i, Second& s) { if (i >= 300 && i < 312 && i % 2 == 0) s.net = -1; });
        assert(m.culprits.size() == 1 && m.culprits[0].what == Blame::internet && m.culprits[0].worst == 0 && m.culprits[0].seconds == 12);
        m = match(600, [](int i, Second& s) { if (i >= 300 && i < 312 && i % 2 == 0) s.net = 160, s.box = 140; });
        assert(m.culprits.size() == 1 && m.culprits[0].what == Blame::box && m.culprits[0].worst == 160);
        assert(match(600, [](int, Second& s) { s.box = s.net = -1; }).culprits.empty());              // a network that never answers
        m = match(600, [](int i, Second& s) { if (i > 200) s.ram = 97; if (i > 300) { s.speed = 55; s.battery = true; } });
        assert(m.culprits.size() == 2 && m.culprits[0].what == Blame::battery && m.culprits[0].worst == 55 && m.culprits[1].what == Blame::memory && m.culprits[1].name == "chrome.exe");
        m = match(20, [](int, Second& s) { s.frozen = 300; });
        assert(m.culprits.empty() && (int) m.line.size() == kSlices);
        MatchLog none;
        assert(none.finish().seconds == 0);
        assert(remedyFor("Chrome.exe") == Remedy::calm && remedyFor("MsMpEng.exe") == Remedy::antivirus && remedyFor("svchost.exe") == Remedy::windows && remedyFor("System") == Remedy::windows
               && remedyFor("BEService.exe") == Remedy::cheat && remedyFor("Discord.exe") == Remedy::voice && remedyFor("VX Optic.exe") == Remedy::ours && remedyFor("TiWorker.exe") == Remedy::update);
    }

    // Overclocking: only the clocks the card lets change, never under the factory setting nor over its own limits
    {
        Pstates20 p {};
        p.numStates = 2;
        p.numClocks = 2;
        p.states[0].id = 8;
        p.states[0].clocks[0] = { 0, 1, 1, { 90000, 0, 90000 }, {} };
        p.states[1].id = 0;
        p.states[1].clocks[0] = { 4, 0, 1, { 300000, -1000000, 900000 }, {} };
        p.states[1].clocks[1] = { 0, 1, 1, { 45000, -1000000, 1000000 }, {} };
        CardTune t;
        readTune(p, t);
        assert(t.core == 45 && t.memory == 300 && t.coreMax == kCoreMost && t.memoryMax == 900);
        const auto w = wantedTune(t, 5000, -50);
        assert(w.numStates == 1 && w.numClocks == 2 && w.states[0].id == 0 && w.states[0].clocks[0].domain == 0 && w.states[0].clocks[0].delta.value == kCoreMost * 1000);
        assert(w.states[0].clocks[1].domain == 4 && w.states[0].clocks[1].delta.value == 0 && w.numVoltages == 0);
        assert(tuned(t, 60, 300) && !tuned(t, 120, 300) && !tuned(t, 45, 800));
        assert(wantedTune(t, -100, -300, true).states[0].clocks[0].delta.value == -100000 && wantedTune(t, -5000, 0, true).states[0].clocks[0].delta.value == -1000000);  // given back as it was
        p.states[1].clocks[0].editable = p.states[1].clocks[1].editable = 0;  // a locked laptop
        CardTune locked;
        readTune(p, locked);
        assert(locked.coreMax == 0 && locked.memoryMax == 0 && wantedTune(locked, 100, 100).numClocks == 0);
        // AMD: a clock (RX 6000) or an offset (RX 9000), the same MHz added
        CardTune a;
        a.amd = true;
        const AmdClock clock { 2561, 2561, 500, 2800, 5 }, shift { -150, 0, -500, 1000, 5 }, stuck { 2000, 2000, 2000, 2000, 0 };
        readAmd(clock, kCoreMost, a.core, a.coreMax, a.coreMin);
        assert(a.core == 0 && a.coreMax == 239 && a.coreMin == -2061);
        assert(amdValue(clock, 0) == 2561 && amdValue(clock, 62) == 2621 && amdValue(clock, coreFor(a, 9999, false)) == 2796 && amdValue(clock, 9999) == 2800);
        readAmd(shift, kCoreMost, a.core, a.coreMax, a.coreMin);
        assert(a.core == -150 && a.coreMax == kCoreMost && amdValue(shift, coreFor(a, 60, false)) == 60);
        assert(amdValue(shift, coreFor(a, -150, false)) == 0 && amdValue(shift, coreFor(a, -150, true)) == -150);  // slower than the factory: only to give it back
        readAmd(stuck, kMemoryMost, a.memory, a.memoryMax, a.memoryMin);
        assert(a.memoryMax == 0 && amdValue(stuck, 100) == 2000);
    }
    // The mouse pointer's file: two sizes of a ring's corner, white and see-through
    {
        std::vector<uint32_t> small(32 * 32, 0), large(40 * 40, 0xffffffffu);
        small[1] = 0xffff0000u;  // top row, second pixel
        const auto f = cursorFile({ { 32, small }, { 40, large } }, 0.5f);
        auto at = [&](size_t i, int bytes) { uint32_t v = 0; for (int b = 0; b < bytes; ++b) v |= (uint32_t) (uint8_t) f[i + (size_t) b] << (8 * b); return v; };
        const size_t first = 6 + 2 * 16, one = 40 + 32 * 32 * 4 + 32 * 4, two = 40 + 40 * 40 * 4 + 40 * 8;
        assert(f.size() == first + one + two && at(2, 2) == 2 && at(4, 2) == 2);
        assert(at(6, 1) == 32 && at(10, 2) == 16 && at(12, 2) == 16 && at(14, 4) == one && at(18, 4) == first);
        assert(at(22, 1) == 40 && at(26, 2) == 20 && at(30, 4) == two && at(34, 4) == first + one);
        assert(at(first, 4) == 40 && at(first + 8, 4) == 64 && at(first + 14, 2) == 32);
        const size_t lastRow = first + 40 + 31 * 32 * 4, mask = first + 40 + 32 * 32 * 4;  // the top row comes last
        assert(at(lastRow, 4) == 0 && at(lastRow + 4, 4) == 0xffff0000u);
        assert((uint8_t) f[mask] == 0xff && (uint8_t) f[mask + 31 * 4] == 0xbf && (uint8_t) f[first + one + 40 + 40 * 40 * 4] == 0);  // 1: see-through
    }
    // FPS: 20 s at 100 a second with one freeze of half a second
    {
        std::vector<double> waits(1950, 10.0);
        waits[700] = 510.0;
        const auto f = fpsOf(waits, 144);
        assert(f.mean == 98 && f.freeze == 510 && f.hz == 144);  // 1950 pictures in 20 s
        assert(f.low == 28);  // the 19 slowest: one of 510 ms and 18 of 10, so 19 in 0.69 s
        assert((int) f.curve.size() == kFpsPoints && f.curve[0] == 100 && f.curve[14] < 15 && f.curve.back() == 100);  // the freeze is seen, where it was
        // A freeze of 400 ms and the quick picture after it, seen in one look: still 400 ms. At a steady pace, two are just two
        std::vector<double> seen(20, 33.0);
        shareOut(seen, 433.0, 2);
        assert(seen.size() == 22 && std::abs(seen[20] - 400) < 0.01 && std::abs(seen[21] - 33) < 0.01);
        shareOut(seen, 20.0, 2);
        assert(seen.size() == 24 && seen[22] == 10 && seen[23] == 10);
        std::vector<double> first;
        shareOut(first, 30.0, 3);
        assert(first == std::vector<double>(3, 10.0));
        // The clock moves in the middle of a freeze: it is not a picture of the game. The screen lost for a while is not a freeze
        std::vector<Shown> screen;
        for (int i = 0; i < 20; ++i) screen.push_back({ i * 10.0, 1000.0, 1 });
        screen.push_back({ 430.0, 40.0, 1 });
        screen.push_back({ 590.0, 1000.0, 1 });
        screen.push_back({ 0, 0, 0 });
        screen.push_back({ 5000.0, 1000.0, 1 });
        screen.push_back({ 5010.0, 1000.0, 1 });
        const auto game = waitsOf(screen);
        assert(game.size() == 21 && game[18] == 10 && game[19] == 400 && game[20] == 10 && waitsOf({}).empty());
        assert(fpsOf({}, 60).mean == 0 && fpsOf(std::vector<double>(30, 100.0), 60).mean == 0);  // a still picture is not a measure
        auto is = [](int mean, int low, int hz) { Fps r; r.mean = mean; r.low = low; r.hz = hz; return r; };
        assert(gainOf(is(80, 40, 144), is(100, 41, 144)).percent == 25 && gainOf(is(100, 40, 144), is(80, 40, 144)).percent == -20);
        assert(gainOf(is(100, 40, 144), is(102, 60, 144)).percent == 0);  // too close to say
        const auto full = gainOf(is(60, 30, 60), is(60, 45, 60));  // the screen shows no more than 60
        assert(full.onLow && full.percent == 50 && !gainOf(is(50, 30, 60), is(60, 45, 60)).onLow);
        assert(gainOf({}, is(60, 45, 60)).percent == 0);
    }

    // Hue 360 is a full turn
    auto v = defaults();
    v[hue] = 360;
    assert(isIdentity(matrix(v)));

    // Saturation -100: every colour becomes its grey (all three rows equal)
    v = defaults();
    v[saturation] = -100;
    const auto m = matrix(v);
    for (int j = 0; j < 3; ++j) assert(std::abs(m[j] - m[3 + j]) < 1e-5f && std::abs(m[j] - m[6 + j]) < 1e-5f);

    // Colour blindness: greys stay grey, and two colours that eye mixes up end up further apart for it
    assert(isIdentity(helpBlind(seesAll)));
    {
        auto see = [](const Matrix& m, std::array<float, 3> c)
        {
            std::array<float, 3> o {};
            for (size_t i = 0; i < 3; ++i) o[i] = clamp01(m[i * 3] * c[0] + m[i * 3 + 1] * c[1] + m[i * 3 + 2] * c[2]);
            return o;
        };
        auto apart = [](auto a, auto b) { return std::hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]); };
        const std::array<float, 3> grey { 0.5f, 0.5f, 0.5f }, pairs[][2] { {}, { { 0.7f, 0.2f, 0.2f }, { 0.35f, 0.3f, 0.2f } }, { { 0.75f, 0.3f, 0.2f }, { 0.4f, 0.5f, 0.2f } }, { { 0.3f, 0.5f, 0.8f }, { 0.3f, 0.62f, 0.5f } } };
        for (int k : { noRed, noGreen, noBlue })
        {
            assert(apart(see(helpBlind(k), grey), grey) < 1e-3f);
            const auto eye = blindEye(k);
            const float before = apart(see(eye, pairs[k][0]), see(eye, pairs[k][1])), after = apart(see(eye, see(helpBlind(k), pairs[k][0])), see(eye, see(helpBlind(k), pairs[k][1])));
            std::printf("colour blind %d: %.3f apart, then %.3f\n", k, before, after);
            assert(after > 1.3f * before);
        }
    }

    for (auto* t : { "VX-7K2M", " vx 7k2m ", "7k2m", "vx7K2M", "Mon réglage : VX-7K2M, à coller dans VX Optic !" }) assert(profileCode(t) == "VX-7K2M");
    for (auto* t : { "", "VX Optic", "VX-7K2", "VX-7K2MM", "bonjour", "VX-1O0I" }) assert(profileCode(t).empty());

    // The table for OBS, read back as OBS does (between its points): the same colours as on the screen
    for (const int n : { 33, 64 })
    {
        auto v = presetValues(presets.back());
        v[saturation] = 150;
        std::istringstream file(cube(matrix(v), ramp(v), n));
        std::string word;
        std::getline(file, word);
        int size = 0;
        file >> word >> size;
        assert(word == "LUT_3D_SIZE" && size == n);
        std::vector<float> t;
        for (float f; file >> f;) t.push_back(f);
        assert(t.size() == (size_t) (n * n * n * 3));
        float worst = 0, sum = 0;
        int seenColours = 0;
        for (int R = 0; R < 256; R += 5)
            for (int G = 0; G < 256; G += 5)
                for (int B = 0; B < 256; B += 5, ++seenColours)
                {
                    unsigned char o[] { (unsigned char) R, (unsigned char) G, (unsigned char) B };
                    pixel(matrix(v), ramp(v), o[0], o[1], o[2]);
                    float got[3] {};
                    const float p[] { R * (n - 1) / 255.0f, G * (n - 1) / 255.0f, B * (n - 1) / 255.0f };
                    for (int k = 0; k < 8; ++k)
                    {
                        float w = 1;
                        int at = 0;
                        for (int a = 0, step = 1; a < 3; ++a, step *= n)
                        {
                            const int i = std::min(n - 2, (int) p[a]);
                            w *= k >> a & 1 ? p[a] - i : 1 - p[a] + i;
                            at += (i + (k >> a & 1)) * step;
                        }
                        for (int c = 0; c < 3; ++c) got[c] += w * t[(size_t) (at * 3 + c)];
                    }
                    for (int c = 0; c < 3; ++c) { const float e = std::abs(got[c] * 255.0f - o[c]); worst = std::max(worst, e); sum += e; }
                }
        std::printf("obs %d: %.2f off on average, %.1f at worst (of 255)\n", n, sum / (float) (seenColours * 3), worst);
        assert(sum / (float) (seenColours * 3) < 2.0f);
    }

    // Every slider at both ends, then all at their low or high end: ramps stay in 0..1 and never decrease
    auto check = [](const Values& values)
    {
        for (auto& ch : ramp(values))
            for (int i = 0; i < 256; ++i) assert(ch[i] >= 0 && ch[i] <= 1 && (i == 0 || ch[i] >= ch[i - 1]));
    };
    Values lo = defaults(), hi = defaults();
    for (int id = 0; id < count; ++id)
    {
        v = defaults();
        v[id] = lo[id] = params[id].lo;
        check(v);
        v[id] = hi[id] = params[id].hi;
        check(v);
    }
    check(lo);
    check(hi);
    for (auto& p : presets) { const auto r = ramp(presetValues(p)); assert(r[0][255] > 0.5f); }
    // Basic account: free values pass untouched, Premium ones are dropped, colour capped at +50
    assert(basic(defaults()) == defaults());
    { auto v = defaults(); v[saturation] = 90; v[vibrance] = 55; assert(basic(v, 62)[saturation] == 62 && basic(v, 62)[vibrance] == 55 && basic(v)[vibrance] == 50); }
    { auto v = defaults(); v[saturation] = 80; v[vibrance] = -100; v[red] = 40; v[brightness] = 30;
      const auto b = basic(v); assert(b[saturation] == 50 && b[vibrance] == -100 && b[red] == 40 && b[brightness] == 30); }
    for (auto& p : presets)
        if (premiumPreset(p.name)) { const auto v = presetValues(p); assert(basic(v) != v); }
    for (int i = 0; i < count; ++i) { auto v = defaults(); v[i] = params[i].hi; assert((basic(v) != v) == (premiumParam(i) || i == saturation || i == vibrance)); }

    // Staff and Streamer: everything Premium has, with a lower colour limit
    v = defaults();
    v[saturation] = 150; v[vibrance] = 110; v[shadows] = 40;
    { const auto c = capped(v, 120); assert(c[saturation] == 120 && c[vibrance] == 110 && c[shadows] == 40 && capped(v, 150) == v); }

    // Premium: saturation and vibrance go to 150, and greys still stay grey there
    for (int id : { saturation, vibrance }) assert(params[id].hi == 150);
    v = defaults();
    v[saturation] = v[vibrance] = 150;
    assert(std::abs(saturationFactor(v) - 3.25f) < 1e-5f && basic(v)[saturation] == 50 && basic(v, 62)[vibrance] == 62);
    { unsigned char a = 90, b = 90, c = 90; pixel(matrix(v), ramp(v), a, b, c); assert(a == 90 && b == 90 && c == 90); }

    // Shadows +100 lifts the dark end, darks of a game stay visible
    v = defaults();
    v[shadows] = 100;
    assert(ramp(v)[1][64] > 64 / 255.0f + 0.05f);

    // Preview pixel: grey stays grey with saturation changes
    v = defaults();
    v[saturation] = 80;
    unsigned char R = 120, G = 120, B = 120;
    pixel(matrix(v), ramp(v), R, G, B);
    assert(R == 120 && G == 120 && B == 120);

    // Driver saturation: NVIDIA (0/50/100) and AMD (0/100/200) scales, there and back, never out of range
    for (auto [lo2, def2, hi2] : { std::array<int, 3> { 0, 50, 100 }, std::array<int, 3> { 0, 100, 200 } })
    {
        assert(driverLevel(1, lo2, def2, hi2) == def2 && driverLevel(0, lo2, def2, hi2) == lo2 && driverLevel(2.5f, lo2, def2, hi2) == hi2);
        for (int l = lo2; l <= hi2; ++l) assert(driverLevel(driverFactor(l, lo2, def2, hi2), lo2, def2, hi2) == l);
    }

    // NVIDIA's older scale (0..63, neutral 0): full colour at the top, no way to go grey
    assert(driverLevel(2, 0, 0, 63) == 63 && driverLevel(1, 0, 0, 63) == 0 && driverFactor(63, 0, 0, 63) == 2 && driverFactor(0, 0, 0, 63) == 1);
    assert(driverCan(2, 0, 0, 63) && !driverCan(0.5f, 0, 0, 63) && driverCan(0.5f, 0, 50, 100) && !driverCan(2, 0, 0, 0));

    // The fast table gives the same picture as pixel(), to one level
    v = presetValues(presets[1]);
    v[saturation] = 150; v[vibrance] = 150; v[hue] = 40;
    const Table table(matrix(v), ramp(v));
    for (int i = 0; i < 4096; ++i)
    {
        const int in[3] = { (i & 15) * 17, (i >> 4 & 15) * 17, (i >> 8) * 17 };
        unsigned char o[3] = { (unsigned char) in[0], (unsigned char) in[1], (unsigned char) in[2] };
        pixel(matrix(v), ramp(v), o[0], o[1], o[2]);
        for (int c = 0; c < 3; ++c) assert(std::abs((int) table(c, in[0], in[1], in[2]) - (int) o[c]) <= 1);
    }
    // Its sums stay inside their 13 bits with the strongest colours of all
    for (int kind = 0; kind < 4; ++kind)
        for (float strong : { -100.0f, 150.0f })
            for (int turn = -180; turn <= 180; turn += 5)
            {
                auto w = defaults();
                w[saturation] = strong; w[vibrance] = strong; w[hue] = (float) turn;
                const auto m = times(helpBlind(kind), matrix(w));
                for (size_t c = 0; c < 9; c += 3)
                {
                    float low = 0, high = 0;
                    for (size_t k = 0; k < 3; ++k) (m[c + k] < 0 ? low : high) += m[c + k] * 255.0f;
                    assert(low > -Table::kZero && high < Table::kSize - Table::kZero - 1);
                }
            }

    // Resolutions: shapes named as sold, one entry per size at its highest rate, unusable sizes dropped
    for (auto [w, h, n] : { std::tuple<int, int, const char*> { 1920, 1080, "16:9" }, { 1366, 768, "16:9" }, { 1440, 1080, "4:3" }, { 1280, 1024, "5:4" }, { 1680, 1050, "16:10" },
                            { 1728, 1080, "16:10" }, { 3440, 1440, "21:9" }, { 2560, 1080, "21:9" }, { 5120, 1440, "32:9" }, { 1080, 1920, "16:9" }, { 1280, 768, "Autres" }, { 0, 0, "Autres" } })
        assert(std::string(ratioOf(w, h)) == n);
    const auto kept = usable({ { 1280, 960, 60 }, { 1920, 1080, 60 }, { 1920, 1080, 144 }, { 1920, 1080, 120 }, { 640, 480, 60 } });
    assert(kept.size() == 2 && kept[0] == (Mode { 1920, 1080, 144 }) && kept[1] == (Mode { 1280, 960, 60 }));

    // Clip buffer: starts on a full picture, keeps at least the asked time and at most one group (2 s) more
    ClipBuffer b;
    b.keep = 10 * kSecond;
    auto bytes = std::make_shared<std::vector<uint8_t>>(1);
    auto piece = std::make_shared<std::vector<int16_t>>((size_t) kRate / 60 * 2, (int16_t) 100);
    b.push({ 0, false, bytes });
    assert(b.video.empty());
    for (int i = 0; i < 60 * 60; ++i)
    {
        b.game.push_back({ i * kSecond / 60, piece });
        b.push({ i * kSecond / 60, i % 120 == 0, bytes });
        assert(b.video.front().key);
        const auto held = b.video.back().t - b.video.front().t;
        if (i > 13 * 60) assert(held >= 10 * kSecond && held < 12 * kSecond + kSecond / 10);
    }
    assert(b.game.size() < 60 * 14);
    b.drop(b.video.back().t - 4 * kSecond);  // a part of it only
    assert(b.video.front().key && b.video.back().t - b.video.front().t >= 4 * kSecond && b.video.back().t - b.video.front().t < 7 * kSecond && b.game.size() < 60 * 8);

    // Sound: pieces that wobble by a few ms are joined without a hole, real silence stays, two sources add up without wrapping
    std::deque<Sound> one { { 0, piece }, { kSecond / 60 + 20000, piece }, { kSecond / 2, piece } }, loud;
    auto t = mixdown({ &one, &loud }, 0, kSecond);
    assert(t.size() == (size_t) kRate * 2 && t[0] == 100 && t[1600] == 100 && t[3198] == 100 && t[3300] == 0 && t[kRate] == 100);
    loud.push_back({ 0, std::make_shared<std::vector<int16_t>>(200, (int16_t) 32760) });
    assert(mixdown({ &one, &loud }, 0, kSecond)[0] == 32767);
    assert(mixdown({ &one }, kSecond / 120, kSecond)[0] == 100 && mixdown({ &one }, kSecond, 0).empty());

    // H.264 header: SPS and PPS only, whatever the start code length, and nothing on a picture without them
    const std::vector<uint8_t> frame { 0, 0, 0, 1, 0x67, 1, 2, 0, 0, 0, 1, 0x68, 3, 0, 0, 1, 0x65, 9, 9, 9 };
    assert((sequenceHeader(frame) == std::vector<uint8_t> { 0, 0, 0, 1, 0x67, 1, 2, 0, 0, 0, 1, 0x68, 3 }));
    // Copy for Discord: video and sound together stay under the size, whatever the length
    for (double secs : { 1.0, 15.0, 30.0, 60.0, 120.0 })
        assert((shareBitrate(secs, 8500000) + 96000.0) * secs / 8 < 8500000 && shareBitrate(secs, 8500000) > 400000);
    assert(shareHeight(30) == 720 && shareHeight(60) == 540 && shareHeight(120) == 432);
    assert(sequenceHeader({ 0, 0, 1, 0x65, 9 }).empty() && sequenceHeader({}).empty());

    // Macros: the keys sent and when, with a made-up clock
    {
        MacroEngine e;
        std::string out;
        int64_t t = 0, firstT = -1, lastT = 0;
        int depth = 0;
        e.send = [&](int k, bool down) { out += down ? (char) k : (char) (k + 32); depth += down ? 1 : -1; if (firstT < 0) firstT = t; lastT = t; assert(depth >= -1 && depth <= 1); };
        auto go = [&](int64_t ms) { for (const auto end = t + ms; t < end; ++t) e.play(t); };
        auto fresh = [&] { out.clear(); depth = 0; firstT = -1; };
        e.macros = { { 0x75, { 'E' }, Macro::times, 3, 80 }, { 0x76, { 'A', 'B' }, Macro::held, 1, 50 }, { 0x77, { 'C' }, Macro::toggle, 1, 20 }, { 'F', { 'F' }, Macro::times, 4, 40 } };
        assert(e.play(t) == -1);
        e.key(0x75, true, t); e.key(0x75, true, t);  // a held key repeats: once only
        assert(e.running() && e.progress(0) == 0);
        go(1000);
        assert(out == "EeEeEe" && depth == 0 && lastT - firstT == e.macros[0].length() && !e.running() && e.progress(0) == -1);
        fresh(); e.key(0x76, true, t); go(210); e.key(0x76, false, t); assert(!e.running() && out == "AaBbAaBbAa" && depth == 0);
        fresh(); e.key(0x77, true, t); e.key(0x77, false, t); go(200); assert(out.size() >= 18); e.key(0x77, true, t); assert(!e.running() && depth == 0);
        e.key(0x77, false, t); e.key(0x77, true, t); go(45); fresh(); depth = e.running(); e.key(0x1b, true, t); assert(!e.running() && depth <= 1);  // Escape, never a key left down
        fresh(); e.key('F', true, t); go(400); assert(out == "fFfFfFf");  // the player's own press is the first of the 4
        e.allowed = [] { return false; };
        e.key(0x75, false, t); e.key(0x75, true, t); assert(!e.running());
        assert((Macro { 1, { 'E' }, Macro::times, 1, 20 }).press() == 10 && !(Macro { 0, { 'E' } }).ready() && (Macro { 1, { 'E' } }).presses() == 5);
    }

    // Vision auto: the levels of a picture, what they ask for, and the way there
    {
        Histogram h {};
        assert(light(h).middle == 128);  // nothing seen yet: nothing to do
        h[10] = 50; h[20] = 35; h[200] = 15;
        assert(light(h).middle == 10 && light(h).bright == 20);
        assert(need({ 107, 204 }) == 0 && need({ 72, 80 }) == 0 && need({ 4, 10 }) == 1 && need({ 240, 250 }) == -1);  // Rust by day, black, snow
        assert(need({ 19, 33 }) > 0.5f && need({ 12, 36 }) > need({ 19, 33 }));   // Rust at night, a tunnel
        assert(need({ 12, 230 }) < need({ 12, 36 }) * 0.5f);                      // night outside, seen from a lit base
        for (int m = 1; m < 256; ++m) assert(need({ m, m }) <= need({ m - 1, m - 1 }) + 1e-5f);
        Adapt a;
        assert(!a.step(0.05f));
        a.look(0.04f); assert(a.target == 0.04f); a.look(0.0f); a.look(0.9f);
        float t = 0; for (; a.level < 0.8f; t += 0.05f) assert(a.step(0.05f));
        assert(t > 0.8f && t < 2.5f);
        a.look(0.87f); assert(a.target == 0.9f);
        for (int i = 0; i < 200 && a.step(0.05f); ++i) {}
        assert(a.level == 0.9f && !a.step(0.05f));
        a.look(0); for (t = 0; a.level > 0.1f; t += 0.05f) a.step(0.05f);
        assert(t < 0.7f);  // out of a cave: at once
        auto v = presetValues(presets[1]);
        assert(seen(v, 0, 1)[shadows] == 0 && seen(v, 0, 1)[vibrance] == v[vibrance]);
        assert(seen(v, 1, 1)[shadows] == 60 && seen(v, 1, 0.5f)[shadows] == 30 && seen(v, 1, 5)[vv::gamma] == 1.25f);
        assert(ramp(seen(defaults(), 1, 1))[0][20] > ramp(defaults())[0][20] * 3 && ramp(seen(defaults(), 1, 1))[0][0] == 0 && ramp(seen(defaults(), -1, 1))[0][230] < 0.85f);
        // From one profile to another: closer at every step, there in a few, colours at once
        Values way = defaults();
        const auto end = presetValues(presets[7]);
        int steps = 0;
        for (float before = 1e9f; way != end; ++steps)
        {
            way = toward(way, end, 0.25f);
            assert(way[vibrance] == end[vibrance] && std::abs(end[shadows] - way[shadows]) < before);
            before = std::abs(end[shadows] - way[shadows]) + 1e-6f;
        }
        assert(steps > 5 && steps < 25);
        for (float l = -1; l <= 1; l += 0.05f) check(seen(hi, l, 1)), check(seen(lo, l, 1));
    }

    // The vision test: players who see the darkest silhouettes from a given force up. It must land a little above, whoever they are
    for (float sees : { 5.0f, 25.0f, 50.0f, 75.0f, 90.0f })
    {
        SightTest t(60);
        for (int i = 0; t.phase() != SightTest::over; ++i)
        {
            assert(i < SightTest::kTotal && t.trial() == i && t.force() >= 0 && t.force() <= 100);
            const bool seen = t.force() + (float) (2 - t.dark()) * 28.0f > sees;
            t.answer(seen, seen ? 1.5f : 4.0f);
        }
        assert(t.ideal() > sees && t.ideal() < sees + 25 && t.kept() == std::min(60.0f, t.ideal()));
        assert(t.round(true).found >= t.round(false).found && (t.ideal() > 60 || t.round(true).found == 6));
        t.answer(true, 1);  // once over, nothing moves
        assert(t.phase() == SightTest::over && t.trial() == SightTest::kTotal);
    }
    // A clip's picture through the filter: the same colours as on the screen, the middle of it kept, the picture itself untouched without a filter
    {
        constexpr int w = 64, h = 36, W = 36, H = 64, pitch = 80;
        std::vector<uint8_t> in((size_t) pitch * h * 3 / 2, 128), out((size_t) W * H * 3 / 2, 0);
        auto fill709 = [&](int R, int G, int B)
        {
            for (int i = 0; i < pitch * h; ++i) in[(size_t) i] = (uint8_t) std::lround(16 + 0.18259f * R + 0.61423f * G + 0.06201f * B);
            for (int i = 0; i < pitch * h / 4; ++i)
            {
                in[(size_t) (pitch * h + 2 * i)] = (uint8_t) std::lround(128 - 0.10064f * R - 0.33857f * G + 0.43922f * B);
                in[(size_t) (pitch * h + 2 * i + 1)] = (uint8_t) std::lround(128 + 0.43922f * R - 0.39894f * G - 0.04027f * B);
            }
        };
        const Nv12 pic { in.data(), in.data() + pitch * h, pitch, w, h };
        Values v = presetValues(presets[7]);
        v[saturation] = 40;
        const Table t(matrix(v), ramp(v));
        for (auto [R, G, B] : { std::array<int, 3> { 30, 34, 42 }, { 120, 90, 60 }, { 200, 210, 220 }, { 0, 0, 0 }, { 255, 255, 255 } })
        {
            fill709(R, G, B);
            draw(pic, fill(0, 0, W, H / 2, w, h, nullptr), out.data(), W, H, 0, 20);  // in two goes, like two threads
            draw(pic, fill(0, 0, W, H / 2, w, h, nullptr), out.data(), W, H, 20, H);
            draw(pic, fill(0, H / 2, W, H / 2, w, h, &t), out.data(), W, H, 0, H);
            assert(out[0] == in[0] && out[(size_t) (W * (H / 2) - 1)] == in[0] && out[(size_t) (W * H)] == in[(size_t) (pitch * h)]);
            const size_t y = (size_t) (W * (H - 1) + 5), c = (size_t) (W * H + W * (H / 2 - 1) + 4);
            const float Y = 1.16438f * ((float) out[y] - 16), U = (float) out[c] - 128, V = (float) out[c + 1] - 128;
            const float got[] { Y + 1.79274f * V, Y - 0.21325f * U - 0.53291f * V, Y + 2.11240f * U };
            for (int i = 0; i < 3; ++i) assert(std::abs(clamp01(got[i] / 255) * 255 - (float) t(i, R, G, B)) < 9);  // whole numbers all along, on a steep curve
        }
        assert(lightOf(pic).middle > 250);
        // The middle is kept: a white column in the centre stays in the centre, one on the edge is cut off
        std::fill(in.begin(), in.begin() + pitch * h, (uint8_t) 16);
        for (int y = 0; y < h; ++y) in[(size_t) (y * pitch + 31)] = in[(size_t) (y * pitch + 32)] = in[(size_t) (y * pitch)] = 235;
        draw(pic, fill(0, 0, W, H, w, h, nullptr), out.data(), W, H, 0, H);
        assert(out[W / 2] > 200 && out[W / 2 - 1] > 200 && out[0] == 16 && out[W - 1] == 16);
        // A drawing over it: solid, half and nothing
        std::vector<uint8_t> ink(4 * 4 * 4, 0);
        for (int i = 0; i < 4; ++i) { for (int k = 0; k < 2; ++k) for (int b = 0; b < 4; ++b) ink[(size_t) (i * 16 + k * 4 + b)] = 255; }
        stamp(ink.data(), 16, 4, 4, out.data(), W, H, 0, 0);
        assert(out[0] == 235 && out[2] == 16 && out[(size_t) (W * H)] == 128 && out[(size_t) (W * H + 1)] == 128);
    }
    // The quick wheel: up, right, down, left, the edge between two slices, and a mouse that hardly moved
    assert(sliceAt(0, -50, 8, 45) == 0 && sliceAt(50, 0, 8, 45) == 2 && sliceAt(0, 50, 8, 45) == 4 && sliceAt(-50, 0, 8, 45) == 6 && sliceAt(-40, -40, 8, 45) == 7);
    assert(sliceAt(-18, -50, 8, 45) == 0 && sliceAt(-24, -50, 8, 45) == 7 && sliceAt(20, 30, 8, 45) == -1 && sliceAt(0, 0, 8, 45) == -1);

    // The little sounds: soft, short, from silence to silence, no two alike; and the .wav around them is well formed
    {
        std::vector<std::vector<float>> all;
        for (auto c : { Chime::hover, Chime::tap, Chime::on, Chime::off, Chime::start, Chime::stop }) all.push_back(chimeWave(c));
        for (int i = 0; i < 12; ++i) all.push_back(chimeWave(Chime::page, i));
        for (size_t i = 0; i < all.size(); ++i)
        {
            float peak = 0.0f, jump = 0.0f;
            for (size_t k = 0; k < all[i].size(); ++k)
            {
                peak = std::max(peak, std::abs(all[i][k]));
                if (k > 0) jump = std::max(jump, std::abs(all[i][k] - all[i][k - 1]));
            }
            assert(peak > 0.015f && peak < 0.3f && jump < 0.05f);
            assert(all[i].size() < 60000 && std::abs(all[i].front()) < 0.001f && all[i].back() == 0.0f);
            for (size_t k = 0; k < i; ++k) assert(all[i] != all[k]);
        }
        const auto wav = chimeWav(all[1]);
        uint32_t size = 0;
        std::memcpy(&size, wav.data() + 40, 4);
        assert(wav.size() == 44 + size && size == all[1].size() * 2 && std::memcmp(wav.data(), "RIFF", 4) == 0);
    }

    // A cut with a slowed part: lengths, and both ways of the time
    {
        const Cut whole { 2, 10 }, slow { 2, 10, 4, 6, 0.5 }, out { 2, 10, 1, 3, 0.25 }, away { 2, 10, 12, 14, 0.5 };
        assert(whole.length() == 8 && slow.length() == 10 && out.length() == 11 && away.length() == 8);
        assert(slow.source(0) == 2 && slow.source(2) == 4 && slow.source(4) == 5 && slow.source(6) == 6 && slow.source(10) == 10);
        for (auto& c : { whole, slow, out, away })
            for (double t = 0; t <= c.length(); t += 0.37) assert(std::abs(c.made(c.source(t)) - t) < 1e-9);
        std::vector<int16_t> ramp_((size_t) kRate * 12 * 2);
        for (size_t i = 0; i < ramp_.size() / 2; ++i) ramp_[i * 2] = ramp_[i * 2 + 1] = (int16_t) (i / 24);
        const auto s = cutSound(ramp_, slow);
        assert(s.size() == (size_t) kRate * 10 * 2 && s[0] == 4000);
        assert(std::abs(s[(size_t) kRate * 4 * 2] - 10000) <= 1 && std::abs(s[(size_t) kRate * 8 * 2] - 16000) <= 1);
        assert(cutSound({}, slow).size() == s.size() && peaks({}, 10).size() == 10);
        std::vector<int16_t> beep((size_t) kRate * 2, 0);
        beep[(size_t) kRate] = 16384;
        const auto p = peaks(beep, 10);
        assert(p[5] == 0.5f && p[4] == 0 && p[6] == 0);
    }
    // The blurred bands: half as bright, same colour, no edge; and the picture for the editor
    {
        std::vector<uint8_t> grey((size_t) (64 * 36 * 3 / 2), 128);
        const Nv12 g { grey.data(), grey.data() + 64 * 36, 64, 64, 36 };
        const auto h = haze(g, 18, 32, nullptr);
        assert(h.size() == 18 * 32 * 3 / 2);
        for (size_t i = 0; i < h.size(); ++i) assert(h[i] == (i < 18 * 32 ? 72 : 128));
        // A night lit up by the filter stays smooth: no step between neighbours, no stain of colour
        std::mt19937 rnd(2);
        std::vector<uint8_t> dark((size_t) (640 * 360 * 3 / 2));
        for (int i = 0; i < 640 * 360; ++i) dark[(size_t) i] = (uint8_t) (18 + i / 640 / 60 + (rnd() & 1));
        for (int i = 640 * 360; i < 640 * 540; ++i) dark[(size_t) i] = (uint8_t) (126 + rnd() % 5);
        auto lit = defaults();
        lit[shadows] = 60; lit[darks] = 85; lit[vv::gamma] = 1.25f;
        const Table filter(matrix(lit), ramp(lit));
        const auto night = haze({ dark.data(), dark.data() + 640 * 360, 640, 640, 360 }, 54, 96, &filter);
        for (int i = 54; i < 54 * 96; ++i) assert(std::abs(night[(size_t) i] - night[(size_t) i - 54]) <= 2);
        for (int i = 54 * 96; i < 54 * 144; ++i) assert(std::abs(night[(size_t) i] - 128) <= 3);
        std::vector<uint8_t> bgr(64 * 36 * 3);
        toBgr(g, nullptr, bgr.data(), 64 * 3, 3);
        for (auto x : bgr) assert(x == 130);
    }
    // The clip that saves itself: neither talking, nor a knock, nor steady music; a shout and a gunfight, once each
    {
        std::mt19937 rnd(1);
        std::normal_distribution<float> noise;
        auto play = [&](Loud& l, float db, double seconds)
        {
            int hits = 0;
            for (int k = 0; k < (int) std::lround(seconds * 100); ++k)
            {
                std::vector<int16_t> b((size_t) kRate / 50);
                for (size_t i = 0; i < b.size(); i += 2) b[i] = b[i + 1] = (int16_t) std::clamp(noise(rnd) * std::pow(10.0f, db / 20) * 32768, -32767.0f, 32767.0f);
                hits += l.feed(b);
            }
            return hits;
        };
        for (int level = 1; level <= 3; ++level)
        {
            auto voice = earFor(level, true), game = earFor(level, false);
            int talk = 0;
            for (int i = 0; i < 20; ++i) talk += play(voice, -32, 1.5) + play(voice, -70, 1);
            assert(talk == 0 && play(voice, -10, 0.2) == 0 && play(voice, -70, 2) == 0);
            assert(play(voice, -10, 0.7) == 1 && play(voice, -32, 5) == 0);
            assert(play(game, -36, 20) == 0 && play(game, -12, 0.8) == 1 && play(game, -36, 5) == 0);
            auto music = earFor(level, false);
            assert(play(music, -14, 60) == 0);
        }
        auto calm = earFor(1, true), keen = earFor(3, true);
        assert(play(calm, -30, 10) == 0 && play(keen, -30, 10) == 0 && play(calm, -20, 0.7) == 0 && play(keen, -20, 0.7) == 1);
    }

    // The first start: every answer leads to a built-in profile that is free, and changes something
    for (const bool colourful : { false, true })
        for (const auto t : { Trouble::night, Trouble::day, Trouble::both })
        {
            const auto s = startWith(colourful, t);
            const auto p = std::find_if(presets.begin(), presets.end(), [&](auto& q) { return std::string(q.name) == s.profile; });
            assert(p != presets.end() && !premiumPreset(s.profile) && presetValues(*p) != defaults());
            assert(s.vision == (t != Trouble::day));
            if (s.vision) assert(ramp(seen(presetValues(*p), 1.0f, 0.5f))[1][8] > 1.5f * 8 / 255.0f);  // the darkest corners do open
        }

    // Copy a look: from a made-up scene, the look of a profile is found again, inside what the account may use
    {
        std::mt19937 rnd(3);
        Pixels scene;
        for (int i = 0; i < 2304; ++i)  // sky, grass, stone, in every light
        {
            const float l = 20.0f + (float) (rnd() % 200), tone[3][3] { { 0.8f, 0.9f, 1.1f }, { 0.8f, 1.0f, 0.5f }, { 1.0f, 0.85f, 0.75f } };
            const auto& c = tone[i % 3];
            scene.push_back({ (unsigned char) std::min(255.0f, l * c[0]), (unsigned char) std::min(255.0f, l * c[1]), (unsigned char) std::min(255.0f, l * c[2]) });
        }
        assert(apart(lookOf(scene, copyLook(scene, lookOf(scene), true, 150)), lookOf(scene)) < 1e-6f);  // already the same: nothing moves
        for (auto& p : presets)
            for (const bool premium : { false, true })
            {
                const auto want = lookOf(scene, presetValues(p));
                const float cap = premium ? 150.0f : 50.0f;
                const auto v = copyLook(scene, want, premium, cap);
                assert(v == (premium ? capped(v, cap) : basic(v, cap)));
                assert(apart(lookOf(scene, v), want) < 0.3f * apart(lookOf(scene), want) + 0.0004f);
                for (int i = 0; i < count; ++i) assert(v[(size_t) i] >= params[(size_t) i].lo && v[(size_t) i] <= params[(size_t) i].hi);
            }
    }

    // The strength of a profile: nothing at 0, itself at 1, half way in between, the hue by its shorter way
    for (auto& p : presets) assert(faded(presetValues(p), 0) == defaults() && faded(presetValues(p), 1) == presetValues(p));
    {
        auto v = defaults();
        v[saturation] = 40; v[vv::gamma] = 1.5f; v[hue] = 340;
        const auto h = faded(v, 0.5f);
        assert(h[saturation] == 20 && h[vv::gamma] == 1.25f && h[hue] == 350);
    }

    // Games, by their program or by the window of their engine; a browser or a video in full screen is not one
    assert(gameOf("RustClient.exe", "UnityWndClass") == "Rust" && gameOf("VALORANT-Win64-Shipping.exe", "VALORANTUnrealWindow") == "Valorant" && gameOf("FiveM_b2802_GTAProcess.exe", "grcWindow") == "FiveM");
    assert(gameOf("javaw.exe", "GLFW30") == "Minecraft" && gameOf("javaw.exe", "SunAwtFrame").empty() && gameOf("chrome.exe", "Chrome_WidgetWin_1").empty() && gameOf("", "").empty());
    assert(gameOf("Palworld-Win64-Shipping.exe", "UnrealWindow") == "Palworld" && gameOf("hollow_knight.exe", "UnityWndClass") == "Hollow_knight");
    // By where it is installed: a known program, else the store's folder with its capitals, else its file
    assert(gameNamed("D:\\Jeux\\RustClient.exe") == "Rust" && gameNamed("C:\\Program Files (x86)\\Steam\\steamapps\\common\\Hollow Knight\\hollow_knight.exe") == "Hollow Knight");
    assert(gameNamed("D:/SteamLibrary/steamapps/common/PEAK/bin/x64/a.exe") == "PEAK" && gameNamed("E:\\Jeux\\Subnautica-Win64-Shipping.exe") == "Subnautica" && gameNamed("rust.exe") == "Rust" && gameNamed("").empty());
    assert(gameNamed("C:\\steamapps\\common\\seul.exe") == "Seul");  // no folder of its own
    assert(notAGame("Chrome.exe") && notAGame("Discord.exe") && notAGame("vxoptic.exe") && !notAGame("bravely.exe") && !notAGame("operation.exe") && !notAGame("cs2.exe"));
    // The same game after an update of FiveM, and two games that only look alike
    assert(programOf("fivem_b2802_gtaprocess.exe") == programOf("fivem_b3258_gtaprocess.exe") && programOf("fivem.exe") == "fivem" && programOf(programOf("fivem.exe")) == "fivem");
    assert(programOf("gta5.exe") == "gta5.exe" && programOf("gta5_enhanced.exe") == "gta5_enhanced.exe" && programOf("valorant-win64-shipping.exe") == "valorant-win64-shipping.exe");

    // On a copy of the screen, what Windows has done and what is left make the whole; the driver's share is not in it
    {
        auto near = [](const Matrix& a, const Matrix& b) { for (size_t i = 0; i < 9; ++i) if (std::abs(a[i] - b[i]) > 0.004f) return false; return true; };
        auto v = defaults();
        v[saturation] = 150; v[vibrance] = 150; v[hue] = 40; v[vv::gamma] = 1.5f;
        auto windows = v;                                                     // all of it, or beyond what the driver can do
        auto beyond = v;
        beyond[saturation] = 62.5f; beyond[vibrance] = 0;
        for (auto& there : { windows, beyond, defaults() })
        {
            const auto rest = uncopied(v, there);
            assert(near(times(matrix(rest), matrix(there)), matrix(v)) && rest[vv::gamma] == 1.5f);
        }
        assert(isIdentity(matrix(uncopied(v, windows))) && uncopied(defaults(), defaults()) == defaults());
    }

    // The mouse pointer of a live: Windows' three kinds of shapes, 8 x 1
    {
        const uint8_t mono[] { 0b01010000, 0b00110000 };  // black, seen through, white, inverted, black...
        int h = 2;
        const auto m = pointerPixels(1, 8, h, 1, mono);
        assert(h == 1 && m.size() == 8 && m[0] == 0xff000000u && m[1] == 0 && m[2] == 0xffffffffu && m[3] == 0xffffffffu && m[4] == 0xff000000u);
        const uint8_t colour[] { 1, 2, 3, 128, 0, 0, 0, 0 };
        assert(pointerPixels(2, 2, h, 8, colour) == (std::vector<uint32_t> { 0x80030201u, 0 }));
        const uint8_t masked[] { 1, 2, 3, 0, 0, 0, 0, 255, 9, 9, 9, 255 };
        assert(pointerPixels(4, 3, h, 12, masked) == (std::vector<uint32_t> { 0xff030201u, 0, 0xff090909u }));
    }

    // The games' own settings files: lowered, never raised, and given back to the byte
    {
        const auto& games = gameTunes();
        const std::string files[] {
            "effects.ao \"True\"\r\ngraphics.fov \"75\"\r\ngraphics.shadowdistance \"0\"\r\ngraphics.shadowquality \"2\"\r\ngraphics.drawdistance \"2500\"\r\nxgrass.quality \"100\"\r\ngrass.quality \"100\"\r\n",
            "<Settings>\r\n  <graphics>\r\n    <LodScale value=\"1.000000\" />\r\n    <MaxLodScale value=\"0.500000\" />\r\n    <ShadowQuality value=\"3\" />\r\n    <DoF value=\"true\" />\r\n    <DX_Version value=\"2\" />\r\n  </graphics>\r\n</Settings>\r\n",
            "\xEF\xBB\xBF" "bMotionBlur=True\n[ScalabilityGroups]\nsg.ResolutionQuality=100\nsg.ShadowQuality=3\nsg.TextureQuality=0\nFrameRateLimit=240.000000",
            "<Properties>\n\t<int name=\"FramerateCap\">-1</int>\n\t<token name=\"SavedQualityLevel\">0</token>\n\t<bool name=\"MaxQualityEnabled\">false</bool>\n</Properties>\n",
            "\"video.cfg\"\n{\n\t\"Version\"\t\t\"15\"\n\t\"setting.msaa_samples\"\t\t\"4\"\n\t\"setting.videocfg_shadow_quality\"\t\t\"2\"\n\t\"setting.videocfg_texture_detail\"\t\t\"1\"\n\t\"setting.shaderquality\"\t\t\"0\"\n}\n",
            "<Settings>\r\n  <graphics>\r\n    <GrassQuality value=\"2\" />\r\n    <DX_Version value=\"2\" />\r\n  </graphics>\r\n</Settings>\r\n",
            "version:4325\r\nao:true\r\nbiomeBlendRadius:2\r\nentityShadows:true\r\nmaxFps:120\r\nparticles:0\r\nrenderDistance:6\r\nsimulationDistance:12\r\nfov:0.0" };
        const char* wanted[] { "graphics.shadowquality,grass.quality,effects.ao,", "LodScale,ShadowQuality,DoF,MaxLodScale,", "sg.ShadowQuality,bMotionBlur,", "SavedQualityLevel,", "videocfg_texture_detail,msaa_samples,", "GrassQuality,", "simulationDistance,biomeBlendRadius,entityShadows,particles,ao," };
        assert(games.size() == std::size(files) && games.size() == std::size(wanted));
        for (size_t i = 0; i < games.size(); ++i)
        {
            std::vector<Given> given, again, none;
            const auto low = tune(files[i], games[i].format, games[i].potato, given);
            std::string keys;
            for (auto& g : given) keys += g.key + ",";
            assert(keys == wanted[i]);
            assert(tune(low, games[i].format, games[i].potato, again) == low && again.empty());
            assert(giveBack(low, games[i].format, given) == files[i]);
            if (*games[i].choice == 0 || games[i].choiceFormat != games[i].format) continue;
            const auto wide = tune(low, games[i].choiceFormat, { { games[i].choice, "90", true } }, none);
            assert(none.size() == 1 && giveBack(giveBack(wide, games[i].format, given), games[i].format, none) == files[i]);  // one after the other, in any order
        }
        assert(tune(files[0], Format::rust, games[0].potato, *std::make_unique<std::vector<Given>>()).find("xgrass.quality \"100\"") != std::string::npos);

        {
            std::vector<Given> old;  // Minecraft 1.8: numbers where new versions have words
            assert(tune("ao:2\nfancyGraphics:true\n", Format::minecraft, games.back().potato, old) == "ao:0\nfancyGraphics:false\n" && old.size() == 2);
        }

        // The game wrote our 0 its own way: still ours. The player chose 2 since then: theirs
        std::vector<Given> g { { "LodScale", "1.000000", "0" }, { "ShadowQuality", "3", "1" } };
        assert(giveBack("\n<LodScale value=\"0.000000\" />\n<ShadowQuality value=\"2\" />", Format::gta, g) == "\n<LodScale value=\"1.000000\" />\n<ShadowQuality value=\"2\" />");

        // fivem.cfg: a line added then taken away, or one changed then put back
        for (const std::string cfg : { "// generated by CitizenFX\nseta \"cl_drawFPS\" \"true\"\n", "", "seta \"profile_fpsFieldOfView\" \"45\"\nseta \"a\" \"b\"\n" })
        {
            std::vector<Given> v;
            const auto wide = tune(cfg, Format::fivem, { { "profile_fpsFieldOfView", "90", true } }, v);
            assert(wide.find("seta \"profile_fpsFieldOfView\" \"90\"\n") != std::string::npos && giveBack(wide, Format::fivem, v) == cfg);
        }

        // The same aim from one game to another, with the numbers the site gives (banana-mixer/site/test-visxeur.mjs)
        const auto& aims = sensGames();
        auto as = [&](size_t from, double value, size_t to, double fov) { return sameAim(aims[from], value, aims[to], fov); };
        assert(as(1, 0.4, 2, 90) == 1.27 && as(1, 0.4, 0, 90) == 0.207 && as(1, 0.4, 0, 75) == 0.249 && as(1, 0.4, 4, 90) == 5.0 && as(0, 0.5, 3, 90) == 3.07 && as(2, 1.27, 1, 90) == 0.399);
        assert(as(1, 0.0001, 7, 90) == 1);  // never 0
        assert(sensOf("r5apex_dx12.exe") == &aims[3] && sensOf("fortniteclient") == &aims[4] && sensOf("robloxplayer") == nullptr);
        {
            const std::string cs2 = "\"config\"\n{\n\t\"convars\"\n\t{\n\t\t\"joy_yaw_sensitivity\"\t\t\"-1.500000\"\n\t\t\"sensitivity\"\t\t\"1.250000\"\n";
            const std::string valorant = "[/Script/ShooterGame.ShooterGameUserSettings]\r\nEAresFloatSettingName::MouseSensitivityZoomed=0.875000\r\nEAresFloatSettingName::MouseSensitivity=0.144999996\r\n";
            const std::string apex = "mouse_sensitivity_zoomed \"1.0\"\nmouse_sensitivity \"1.6\"\n";
            size_t at = 0, length = 0;
            assert(findValue(cs2, aims[2].format, aims[2].key, at, length) && cs2.substr(at, length) == "1.250000");
            assert(findValue(valorant, aims[1].format, aims[1].key, at, length) && rounded(aims[1], std::stod(valorant.substr(at, length))) == 0.145);
            std::vector<Given> v;
            const auto same = tune(apex, aims[3].format, { { aims[3].key, "2.31", true } }, v);
            assert(same == "mouse_sensitivity_zoomed \"1.0\"\nmouse_sensitivity \"2.31\"\n" && giveBack(same, aims[3].format, v) == apex);
        }

        assert((steamLibraries("\"libraryfolders\"\n{\n\t\"0\"\n\t{\n\t\t\"path\"\t\t\"C:\\\\Program Files (x86)\\\\Steam\"\n\t}\n\t\"1\"\n\t{\n\t\t\"path\"\t\t\"D:\\\\Jeux\"\n") == std::vector<std::string> { "C:\\Program Files (x86)\\Steam", "D:\\Jeux" }));
        assert(steamLibraries("\"path\" \"C:").empty());
    }

    // The connection: the usual time, not the worst; what is lost; and whose fault it is
    {
        const auto p = pingOf({ 20, 21, 20, -1, 22, 180, 20, 21 });
        assert(p.ms == 21 && p.lost == 13 && p.shake > 40);
        assert(pingOf({}).ms == -1 && pingOf({ -1, -1 }).ms == -1 && pingOf({ 12.4f }).ms == 12);
        const Ping none, quick { 2, 1, 0 }, slowBox { 40, 20, 0 }, near { 18, 2, 0 }, rough { 18, 30, 0 }, lossy { 18, 2, 8 }, away { 95, 3, 0 };
        assert(verdictOf(Way::wifi, quick, none) == Verdict::offline);
        assert(verdictOf(Way::wifi, slowBox, rough) == Verdict::wifi && verdictOf(Way::cable, slowBox, rough) == Verdict::box);
        assert(verdictOf(Way::wifi, quick, rough) == Verdict::line && verdictOf(Way::cable, none, lossy) == Verdict::line);
        assert(verdictOf(Way::cable, quick, away) == Verdict::far && verdictOf(Way::vpn, none, away) == Verdict::vpn);
        assert(verdictOf(Way::cable, none, near) == Verdict::good && verdictOf(Way::vpn, none, near) == Verdict::good);
    }

    // The search: the start of a name first, then inside it, then a slip of the finger, then its other words
    {
        using W = std::vector<std::string>;
        const W saturation { "saturation" }, clip { "sauver", "le", "clip" }, network { "test", "reseau" }, none {};
        auto on = [](const W& typed, const W& name, const W& others = {}) { return ui::match(typed, name, others); };
        assert(on({ "satu" }, saturation) == 0 && on({}, saturation) == 0);
        assert(on({ "satu" }, saturation) < on({ "ration" }, saturation) && on({ "ration" }, saturation) < on({ "staur" }, saturation));
        assert(on({ "resaeu" }, network) > 0 && on({ "cilp" }, clip) > 0 && on({ "seraue" }, network) < 0 && on({ "cil" }, clip) < 0);
        assert(on({ "clip", "sauv" }, clip) >= 0 && on({ "clip", "zzz" }, clip) < 0);  // every word, in any order
        assert(on({ "ping" }, network, { "ping", "lag" }) > on({ "rese" }, network) && on({ "xy" }, network) < 0);
        assert(ui::slips("saturaton", "saturation") == 1 && ui::slips("abc", "abcdef") == 0);
    }

    {
        // The check-up: the BIOS tables, cut anywhere, never read past their end
        std::vector<uint8_t> t { 0, 24, 0, 0 };
        t.resize(24, 0);
        for (char c : std::string("Maker\0BIOS\0\0", 12)) t.push_back((uint8_t) c);
        auto stick = [&t](int mb, int form, int kind, int rated, int runs, bool texts)
        {
            const size_t at = t.size();
            t.resize(at + 40, 0);
            t[at] = 17; t[at + 1] = 40;
            auto word = [&](size_t o, int v) { t[at + o] = (uint8_t) v; t[at + o + 1] = (uint8_t) (v >> 8); };
            word(0x0C, mb >= 0x7FFF ? 0x7FFF : mb); t[at + 0x0E] = (uint8_t) form; t[at + 0x12] = (uint8_t) kind; word(0x15, rated); word(0x20, runs);
            if (mb >= 0x7FFF) { word(0x1C, mb); word(0x1E, mb >> 16); }
            if (texts) for (char c : std::string("DIMM A\0", 7)) t.push_back((uint8_t) c); else t.push_back(0);
            t.push_back(0);
        };
        stick(8192, 9, 0x1A, 3200, 2133, true);
        stick(0, 9, 2, 0, 0, false);  // an empty slot
        stick(32768, 13, 0x22, 5600, 5600, false);
        const auto s = sticksOf(t);
        assert(s.size() == 2 && s[0].mb == 8192 && s[0].ddr == 4 && s[0].desktop && s[0].rated == 3200 && s[0].runs == 2133 && !s[0].soldered);
        assert(s[1].mb == 32768 && s[1].ddr == 5 && !s[1].desktop && s[1].runs == 5600);
        for (size_t n = 0; n <= t.size(); ++n) assert(sticksOf({ t.begin(), t.begin() + (std::ptrdiff_t) n }).size() <= 2);
        std::mt19937 dice(7);
        for (int i = 0; i < 3000; ++i) { auto x = t; for (int k = 0; k < 6; ++k) x[dice() % x.size()] = (uint8_t) dice(); (void) sticksOf(x); }

        auto lost = [](const PcFacts& p, Check c) { for (auto& x : checkup(p)) if (x.what == c) return x.lost; return -1; };
        PcFacts p;  // nothing could be read: nothing is said against it
        assert(scoreOf(checkup(p)) == 100 && checkup(p).size() == 2);
        p.hz = p.bestHz = 144; p.ramGb = 16; p.freeGb = 200; p.diskGb = 931; p.hdd = 0; p.driverDays = 30; p.ramUsed = 50; p.otherCard = true;
        p.sticks = { { 8192, 3200, 3200, 4, true, false }, { 8192, 3200, 3200, 4, true, false } };
        assert(scoreOf(checkup(p)) == 100 && checkup(p).size() == 11);
        p.hz = 60;
        assert(checkup(p)[0].what == Check::screen && scoreOf(checkup(p)) == 80);
        p.sticks[0].runs = 2133;
        assert(lost(p, Check::speed) == 12 && lost(p, Check::baseSpeed) == -1);
        p.sticks[0].rated = 2133;
        assert(lost(p, Check::speed) == -1 && lost(p, Check::baseSpeed) == 6);
        p.sticks[0].desktop = false;  // a laptop has no such setting
        assert(lost(p, Check::speed) == 0);
        p.sticks[0].rated = 5600;
        assert(lost(p, Check::speed) == -1);
        p.sticks.pop_back();
        assert(lost(p, Check::stick) == 12);
        p.sticks[0].soldered = true;
        assert(lost(p, Check::stick) == -1);
        p.wrongPort = true;
        assert(checkup(p)[0].what == Check::port);
        p.laptop = p.onBattery = true;  // there it is how they are built
        assert(lost(p, Check::port) == -1 && lost(p, Check::battery) == 20);
        p.freeGb = 3; p.hdd = 1; p.windowsOff = 6; p.ramGb = 4; p.ramUsed = 99; p.driverDays = 999; p.upDays = 90;
        assert(scoreOf(checkup(p)) == 5 && lost(p, Check::disk) == 15 && lost(p, Check::windows) == 10);
    }

    // The best-of: where the action is, the beat, what is shown when
    {
        std::mt19937 dice(5);
        auto quiet = [&](double seconds) { std::vector<int16_t> x((size_t) (seconds * kRate) * 2); for (auto& v : x) v = (int16_t) ((int) (dice() % 401) - 200); return x; };
        auto shoot = [&](std::vector<int16_t>& x, double at, double seconds, int level) { for (auto i = (size_t) (at * kRate) * 2; i < (size_t) ((at + seconds) * kRate) * 2 && i < x.size(); ++i) x[i] = (int16_t) ((int) (dice() % (unsigned) (2 * level)) - level); };
        auto clip = quiet(30);
        shoot(clip, 8, 0.6, 6000);
        shoot(clip, 21, 1.0, 15000);
        auto m = moments(clip, 30);
        assert(m.size() >= 2 && std::abs(m[0].at - 21) < 0.3 && std::abs(m[1].at - 8) < 0.3 && m[0].force > m[1].force);
        assert(moments(quiet(30), 30).size() == 1 && moments({}, 12)[0].at == 8 && moments({}, 2)[0].at == 0);  // nothing stands out: just before the end

        const auto kill = killCut(clip, 30);  // the shots at 21 s, not the weaker ones at 8 s: before, slowed, and a little after
        assert(std::abs(kill.start - 17.5) < 0.3 && std::abs(kill.end - 23) < 0.3 && kill.source(kill.length() / 2) > 19 && std::abs(kill.length() - (5.5 + 1.4 / 0.35 - 1.4)) < 0.01);
        auto twice = quiet(20);  // two fights as loud as each other: the last one killed
        shoot(twice, 9, 0.6, 9000);
        shoot(twice, 16, 0.6, 8000);
        assert(std::abs(killCut(twice, 20).slowFrom - 15.3) < 0.3);
        for (double s : { 0.0, 1.0, 4.0, 20.0 }) { const auto c = killCut({}, s); assert(c.start >= 0 && c.end <= s && c.end >= c.start && c.length() < 9); }

        const auto own = ownMusic(60);
        assert(std::abs(beatOf(own).length - kOwnBeat) < 0.0005);
        auto rock = quiet(40);  // a kick on the first and third beats, a snare on the others, at 110 a minute, from 0.3 s on
        for (int k = 0; 0.3 + k * 60.0 / 110 < 39; ++k)
            for (size_t i = 0; i < kRate / 5; ++i)
            {
                const double t = (double) i / kRate, fade = std::exp(-t * 25);
                const auto v = (int16_t) (k % 2 == 0 ? 16000 * fade * std::sin(2 * 3.14159265 * 55 * t) : fade * ((int) (dice() % 16001) - 8000));
                const auto at = ((size_t) ((0.3 + k * 60.0 / 110) * kRate) + i) * 2;
                rock[at] = rock[at + 1] = (int16_t) (rock[at] + v);
            }
        const auto b = beatOf(rock);
        assert(std::abs(b.length - 60.0 / 110) < 0.0005 && std::abs(std::remainder(b.first - 0.3, 120.0 / 110)) < 0.03);
        assert(beatOf({}).length > 0.3 && beatOf(quiet(9)).length > 0.3);
        auto rising = own;  // softly for sixteen bars, then all of it: the video begins there
        for (size_t i = 0; i < rising.size(); ++i) if (i < (size_t) (kOwnBeat * 64 * kRate) * 2) rising[i] = (int16_t) (rising[i] / 6);
        assert(std::abs(dropOf(rising, { kOwnBeat, 0 }, 15) - kOwnBeat * 64) < 0.1);
        assert(dropOf(own, { kOwnBeat, 0 }, 70) == 0);  // shorter than the video

        std::vector<std::vector<Moment>> found { m, { { 20, 90 }, { 5, 8 } }, {}, { { 2, 7 } } };
        const std::vector<double> lengths { 30, 30, 1, 30 };
        for (const double beat : { 0.34, kOwnBeat, 0.9 })
            for (const double seconds : { 15.0, 30.0, 60.0 })
            {
                const auto shots = planBestOf(found, lengths, beat, seconds);
                assert(shots.size() >= 2 && shots.front().clip == 1 && shots.front().cut.speed == 0.5);
                double t = 0;
                for (auto& s : shots)
                {
                    assert(s.cut.start >= 0 && s.cut.end <= lengths[(size_t) s.clip] + 1e-9 && s.cut.end > s.cut.start && s.clip != 2);
                    t += s.cut.length();
                    assert(std::abs(std::remainder(t, beat * 4)) < 1e-6);  // each cut opens a bar
                }
                assert(t < seconds * 1.4);
            }
        assert(planBestOf({ {}, {} }, { 0, 0 }, 0.5, 30).empty() && planBestOf({ { { 0.5, 9 } } }, { 1.2 }, 0.5, 30).empty());

        // The second clip was saved seven seconds and a bit after the first one, its sound a little changed: the burst at 21 s is in both. Another burst alike is not the same
        std::vector<int16_t> later(clip.begin() + (int64_t) (7.123 * kRate) * 2, clip.end());
        auto rest = quiet(7.123);
        shoot(rest, 3, 1.0, 15000);
        later.insert(later.end(), rest.begin(), rest.end());
        for (auto& x : later) x = (int16_t) (x * 0.8 + (int) (dice() % 121) - 60);
        // The very same shot heard at two moments of the game: two scenes
        auto here = quiet(12), there = quiet(12);
        for (int i = 0; i < kRate / 2; ++i) for (int k = 0; k < 2; ++k) for (auto& [x, at] : { std::pair { &here, 5.0 }, std::pair { &there, 6.3 } }) (*x)[((size_t) (at * kRate) + (size_t) i) * 2 + (size_t) k] = (int16_t) (20000 * std::sin(i * 0.31) * std::exp(-i / 6000.0));
        assert(!sameScene(moments(here, 12)[0], moments(there, 12)[0]) && sameScene(moments(here, 12)[0], moments(here, 12)[0]));
        std::vector<std::vector<Moment>> twins { m, moments(later, 30), moments(quiet(30), 30), moments({}, 30) };
        assert(twins[1].size() >= 3);
        const auto had = twins[1].size();
        dropTwins(twins);
        assert(twins[0].size() == m.size() && twins[1].size() == had - 2 && std::abs(twins[1][0].at - (30 - 7.123 + 3)) < 0.3 && twins[2].size() == 1 && twins[3].size() == 1);

        const auto mix = mixBestOf({ cutSound(clip, { 20, 22 }), cutSound(clip, { 1, 3 }) }, own);
        assert(mix.size() == (size_t) (4 * kRate) * 2 && std::abs(mix.back()) < 40);
        assert(mixBestOf({ cutSound(clip, { 20, 22 }) }, {}).size() == (size_t) (2 * kRate) * 2 && mixBestOf({}, own).empty());

        std::vector<uint8_t> in(64 * 36 * 3 / 2, 100), out(36 * 64 * 3 / 2, 0);
        const Nv12 pic { in.data(), in.data() + 64 * 36, 64, 64, 36 };
        for (const bool bands : { false, true })
        {
            Scene s;
            s.bands = bands;
            paintBestOf(pic, s, out.data(), 36, 64, [&](const std::vector<std::pair<Nv12, Pane>>& panes) { for (auto& [n, p] : panes) draw(n, p, out.data(), 36, 64, 0, 64); });
            assert(out[32 * 36 + 18] == 100 && (bands ? out[0] < 70 : out[0] == 100));
            s.sinceCut = 0;
            paintBestOf(pic, s, out.data(), 36, 64, [&](const std::vector<std::pair<Nv12, Pane>>& panes) { for (auto& [n, p] : panes) draw(n, p, out.data(), 36, 64, 0, 64); });
            assert(out[32 * 36 + 18] > 165);  // the flash
        }
    }

    // The moments of a round of CS2
    {
        const vv::GameSays live { true, true, true, 0 };
        auto kills = [&](int k) { auto b = live; b.kills = k; return b; };
        vv::Moments m;
        assert(m.hear(live, 0).back && !m.hear(live, 1).back);
        assert(m.hear(kills(1), 10).kills == 0 && m.hear(kills(2), 12).kills == 0 && m.quiet(30) == 0);  // two: not a streak
        assert(m.hear(kills(3), 31).kills == 0 && m.quiet(33) == 0 && m.quiet(36.1) == 3 && m.quiet(40) == 0);  // once
        assert(m.hear(kills(4), 50).kills == 0);
        auto out = m.hear({ true, false, true, 4 }, 52);  // dead two seconds later: the clip does not wait
        assert(out.kills == 4 && out.died && !out.back && m.quiet(60) == 0);
        out = m.hear({ false, true, true, 2 }, 61);  // now watching someone else: their kills are not ours
        assert(!out.died && !out.back && out.kills == 0);
        out = m.hear(live, 80);  // next round
        assert(out.back && out.kills == 0);
        out = m.hear({ false, true, true, 0 }, 90);  // death missed between two messages: already watching someone
        assert(out.died && !m.hear({ false, true, true, 0 }, 91).died);
        m.hear(live, 100);
        m.hear(kills(5), 110);
        assert(m.hear(live, 112).kills == 5 && m.quiet(200) == 0);  // the round ended right after the ace
        // Deathmatch, warm-up: the count never goes back and one comes back at once
        vv::Moments d;
        assert(d.hear({ true, true, false, 9 }, 0).kills == 0 && !d.hear({ true, false, false, 9 }, 1).died && d.quiet(100) == 0);
    }

    std::puts("filter ok");
}
