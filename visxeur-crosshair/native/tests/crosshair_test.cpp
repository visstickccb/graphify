// Crosshair settings and sizes:  g++ -std=c++17 -I.. crosshair_test.cpp && ./a.out
#include "../Crosshair.h"
#include <cassert>
#include <cstdio>

int main()
{
    const auto d = vv::defaults();
    for (int i = 0; i < vv::count; ++i) assert(d[i] >= vv::params[i].lo && d[i] <= vv::params[i].hi);

    // Presets: unused slots keep the defaults, a shape set by the preset is not reset by them
    for (auto& p : vv::presets)
    {
        const auto v = vv::presetValues(p);
        for (int i = 0; i < vv::count; ++i) assert(v[i] >= vv::params[i].lo && v[i] <= vv::params[i].hi);
    }
    assert(vv::presetValues(vv::presets[1])[vv::shape] == 1);   // Point rouge
    assert(vv::presetValues(vv::presets[1])[vv::hue] == 0);     // a 0 value is kept (red)
    assert(vv::presetValues(vv::presets[0]) == d);              // Croix verte = defaults

    // The window holds the whole crosshair: arms + gap + outline for a cross, the ring for a circle
    auto v = d;
    v[vv::size] = 120; v[vv::gap] = 60; v[vv::thickness] = 16; v[vv::outline] = 6;
    assert(vv::radius(v) >= 120 + 60 + 6);
    v[vv::shape] = 2;
    assert(vv::radius(v) >= 120 + 8 + 6);
    v = d; v[vv::shape] = 1; v[vv::dot] = 24;
    assert(vv::radius(v) >= 12);
    // Spread: the window already holds the widest spread, so it never moves while the crosshair opens
    v = d; v[vv::spread] = 40;
    assert(vv::radius(v) >= vv::radius(d) + 40);

    // Share code: round trip, older shorter codes, and anything else refused
    v = vv::presetValues(vv::presets[2]); v[vv::offsetX] = -12; v[vv::spread] = 9;
    vv::Values back {};
    assert(vv::fromCode(vv::toCode(v), back) && back == v);
    assert(vv::fromCode("  VXC1-1.8  ", back) && back[vv::shape] == 1 && back[vv::size] == 8 && back[vv::hue] == d[vv::hue]);
    assert(vv::fromCode("VXC1-99.9999", back) && back[vv::shape] == 8 && back[vv::size] == 120);  // clamped
    for (const char* bad : { "", "VXC1-", "VXC1-1..2", "VXC1-a", "VXC1--", "VXC2-1", "VXC1-1.2;3", "VXC1-1234567" }) assert(!vv::fromCode(bad, back));
    std::string longCode = "VXC1-0";
    for (int i = 0; i < vv::count; ++i) longCode += ".0";
    assert(!vv::fromCode(longCode, back));  // more fields than settings
    assert(vv::shapeTier(0) == 0 && vv::shapeTier(6) == 1 && vv::shapeTier(7) == 1 && vv::shapeTier(vv::imageShape) == 2);
    std::printf("crosshair ok\n");
}
