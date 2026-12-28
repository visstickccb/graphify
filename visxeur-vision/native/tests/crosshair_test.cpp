// Crosshair settings and sizes:  g++ -std=c++17 -I.. crosshair_test.cpp && ./a.out
#include "../Crosshair.h"
#include <cassert>
#include <cstdio>

int main()
{
    const auto d = aim::defaults();
    for (int i = 0; i < aim::count; ++i) assert(d[i] >= aim::params[i].lo && d[i] <= aim::params[i].hi);

    // Presets: unused slots keep the defaults, a shape set by the preset is not reset by them
    for (auto& p : aim::presets)
    {
        const auto v = aim::presetValues(p);
        for (int i = 0; i < aim::count; ++i) assert(v[i] >= aim::params[i].lo && v[i] <= aim::params[i].hi);
    }
    assert(aim::presetValues(aim::presets[1])[aim::shape] == 1);   // Point rouge
    assert(aim::presetValues(aim::presets[1])[aim::hue] == 0);     // a 0 value is kept (red)
    assert(aim::presetValues(aim::presets[0]) == d);              // Croix verte = defaults

    // The window holds the whole crosshair: arms + gap + outline for a cross, the ring for a circle
    auto v = d;
    v[aim::size] = 120; v[aim::gap] = 60; v[aim::thickness] = 16; v[aim::outline] = 6;
    assert(aim::radius(v) >= 120 + 60 + 6);
    v[aim::shape] = 2;
    assert(aim::radius(v) >= 120 + 8 + 6);
    v = d; v[aim::shape] = 1; v[aim::dot] = 24;
    assert(aim::radius(v) >= 12);
    // Spread: the window already holds the widest spread, so it never moves while the crosshair opens
    v = d; v[aim::spread] = 40;
    assert(aim::radius(v) >= aim::radius(d) + 40);

    // Share code: round trip, older shorter codes, and anything else refused
    v = aim::presetValues(aim::presets[2]); v[aim::offsetX] = -12; v[aim::spread] = 9;
    aim::Values back {};
    assert(aim::fromCode(aim::toCode(v), back) && back == v);
    assert(aim::fromCode("  VXC1-1.8  ", back) && back[aim::shape] == 1 && back[aim::size] == 8 && back[aim::hue] == d[aim::hue]);
    assert(aim::fromCode("VXC1-99.9999", back) && back[aim::shape] == 8 && back[aim::size] == 120);  // clamped
    for (const char* bad : { "", "VXC1-", "VXC1-1..2", "VXC1-a", "VXC1--", "VXC2-1", "VXC1-1.2;3", "VXC1-1234567" }) assert(!aim::fromCode(bad, back));
    std::string longCode = "VXC1-0";
    for (int i = 0; i < aim::count; ++i) longCode += ".0";
    assert(!aim::fromCode(longCode, back));  // more fields than settings
    assert(aim::toCode(d) == "VXC1-0.12.2.4.0.100.130.100.100.1.80.0.0.0.0.1.1.5");  // without outer lines, what every version reads
    v = d; v[aim::outSize] = 5; v[aim::outTall] = 0;
    assert(aim::fromCode(aim::toCode(v), back) && back == v);

    // The outer lines: the window holds them, and only a cross or a T has them
    v = d; v[aim::outSize] = 10; v[aim::outGap] = 40;
    assert(aim::radius(v) >= 50 && aim::outer(v));
    v[aim::shape] = 2;
    assert(!aim::outer(v) && aim::radius(v) == aim::radius([&] { auto w = d; w[aim::shape] = 2; return w; }()));
    v = d; v[aim::tall] = 90;
    assert(aim::radius(v) >= 94);
    assert(aim::shapeTier(0) == 0 && aim::shapeTier(6) == 1 && aim::shapeTier(7) == 1 && aim::shapeTier(aim::imageShape) == 2);

    // Valorant: only what differs from its defaults is written
    auto is = [&](std::initializer_list<std::pair<aim::Id, float>> want)
    {
        for (auto& [id, value] : want)
            if (std::abs(back[id] - value) > 0.01f) { std::printf("%s: %g, not %g\n", aim::params[id].key, back[id], value); return false; }
        return true;
    };
    auto from = [&](const char* code, float screen = 1080) { const char* f = aim::readCode(code, screen, back); return std::string(f != nullptr ? f : ""); };
    assert(from("0;P;c;5;h;0;0l;4;0o;2;0a;1;0f;0;1b;0") == "Valorant");
    assert(is({ { aim::shape, 0 }, { aim::size, 4 }, { aim::thickness, 2 }, { aim::gap, 2 }, { aim::opacity, 100 }, { aim::outline, 0 }, { aim::dot, 0 }, { aim::hue, 180 }, { aim::saturation, 100 } }));
    assert(from("Mon viseur : <https://x.dev/visxeur/reticule?c=VXC1-2.14.3>") == "VX" && is({ { aim::shape, 2 }, { aim::size, 14 }, { aim::thickness, 3 } }));
    assert(from("https://x.dev/visxeur/crosshair?c=VXC1-0.9&utm=1") == "VX" && is({ { aim::shape, 0 }, { aim::size, 9 } }));
    assert(from("https://x.dev/visxeur/reticule?c=").empty());
    assert(from(" 0;s;1;P;c;8;u;FF8000FF;o;1;d;1;z;3;0b;0;1t;1;1l;5;1o;1;1a;0.5;S;c;1;o;0 \n") == "Valorant");  // outer lines alone, own colour, the sniper part left out
    assert(is({ { aim::size, 5 }, { aim::thickness, 1 }, { aim::gap, 1 }, { aim::opacity, 50 }, { aim::outline, 1 }, { aim::outlineOpacity, 100 }, { aim::dot, 3 }, { aim::hue, 30 }, { aim::brightness, 100 } }));
    assert(from("0;P;h;0;d;1;z;4;0b;0;1b;0") == "Valorant" && is({ { aim::shape, 1 }, { aim::size, 8 }, { aim::saturation, 0 } }));  // a dot, white
    assert(from("0;P;c;1;h;0;0t;4;0l;2;0v;0;0g;1;0o;2;0a;1;0f;0;1t;10;1o;6;1a;0.5;1m;0;1f;0") == "Valorant");  // both sets, the inner one without its top and bottom
    assert(is({ { aim::size, 2 }, { aim::tall, 0 }, { aim::thickness, 4 }, { aim::gap, 2 }, { aim::outSize, 2 }, { aim::outTall, -1 }, { aim::outThickness, 10 }, { aim::outGap, 6 }, { aim::outOpacity, 50 } }));
    assert(from("0;P;h;0;0l;3;0v;9;0o;0;1b;0") == "Valorant" && is({ { aim::size, 3 }, { aim::tall, -1 }, { aim::outSize, 0 } }));  // 0v is only read once 0g sets it apart
    for (auto& r : aim::gallery) assert(from(r.code) == "Valorant" && r.ground >= 0 && r.ground < 4 && back[aim::shape] < 2);
    for (const char* bad : { "0", "0;P", "0;S;c;1;o;1", "0;P;0b;0;1b;0", "1;P;c;5;h;0", "0;P;0l;1e99;0o;2" }) assert(from(bad).empty());

    // Counter-Strike 2: codes made and read by the public libraries csgo-sharecode and @setposgg/cs2-crosshair
    assert(from("CSyAqUtN69wWNvDFi89hfa9qHCnj5JURoPsvD99oC8V6wL") == "CS2");
    assert(is({ { aim::shape, 0 }, { aim::size, 8 }, { aim::thickness, 3 }, { aim::gap, 3 }, { aim::outline, 0 }, { aim::dot, 0 }, { aim::opacity, 100 }, { aim::hue, 152 } }));
    assert(from("CStjQxaVZjDKWA7vTiHBq8N6PXJpqLZTssAsTWaPLneU8m") == "CS2");  // made at 1440, shown at 1080
    assert(is({ { aim::shape, 3 }, { aim::size, 6 }, { aim::thickness, 2 }, { aim::gap, 3 }, { aim::dot, 2 }, { aim::outline, 1 }, { aim::opacity, 50 }, { aim::hue, 180 } }));
    assert(from("CS2mtVaqqSwDmoFddYh5d3uEmnyEEK8S9rJifWcCQGWRoN") == "CS2" && is({ { aim::shape, 2 }, { aim::size, 11 }, { aim::thickness, 2 }, { aim::hue, 0 } }));
    assert(from("CSW6DoQZOnp6rEQhiqGJWChA7i4PGFOAPW7Oyr7WOXVfYD") == "CS2" && is({ { aim::shape, 1 }, { aim::size, 8 }, { aim::outline, 0 } }));
    assert(from("CSGO-94fXZ-RZrO4-NsB4B-nepKt-fjmwG") == "CS2");  // from before 2026
    assert(is({ { aim::shape, 3 }, { aim::size, 5 }, { aim::thickness, 1 }, { aim::gap, 1 }, { aim::dot, 1 }, { aim::outline, 1 }, { aim::opacity, 78 }, { aim::hue, 193 } }));
    for (const char* bad : { "CSyAqUtN69wWNvDFi89hfa9qHCnj5JURoPsvD99oC8V6wM", "CSGO-94fXZ-RZrO4-NsB4B-nepKt-fjmwH", "CSGO-94fXZ", "CS999999999999999999999999999999999999999999991", "CS99999999999999999999999999999999999999999999", "bonjour" }) assert(from(bad).empty());
    assert(from("VXC1-1.8") == "VX");
    assert(from(std::string(5000, ';').c_str()).empty());
    std::printf("crosshair ok\n");
}
