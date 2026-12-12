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
    std::printf("crosshair ok\n");
}
