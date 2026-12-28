#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

// Screen resolutions, without JUCE (tested in tests/filter_test.cpp)
namespace vv
{
struct Mode
{
    int w = 0, h = 0, hz = 0;
    bool operator==(const Mode& o) const { return w == o.w && h == o.h && hz == o.hz; }
};

struct Ratio { const char* name; float value; };
inline const Ratio ratios[] { { "5:4", 1.25f }, { "4:3", 4 / 3.0f }, { "16:10", 1.6f }, { "16:9", 16 / 9.0f }, { "21:9", 2.38f }, { "32:9", 32 / 9.0f } };

// Shape of a resolution, to 1.5 % (1366x768 is sold as 16:9); a portrait screen is named like the same one laid flat
inline const char* ratioOf(int w, int h)
{
    if (w <= 0 || h <= 0) return "Autres";
    const float r = (float) std::max(w, h) / (float) std::min(w, h);
    for (auto& a : ratios)
        if (std::abs(r / a.value - 1) < 0.015f) return a.name;
    return "Autres";
}

// One entry per size with its highest refresh rate, largest first; sizes too small to use Windows in are dropped
inline std::vector<Mode> usable(const std::vector<Mode>& all)
{
    std::vector<Mode> out;
    for (auto& m : all)
    {
        if (std::min(m.w, m.h) < 600) continue;
        auto same = std::find_if(out.begin(), out.end(), [&](const Mode& o) { return o.w == m.w && o.h == m.h; });
        if (same == out.end()) out.push_back(m);
        else same->hz = std::max(same->hz, m.hz);
    }
    std::sort(out.begin(), out.end(), [](const Mode& a, const Mode& b) { return a.w * a.h != b.w * b.h ? a.w * a.h > b.w * b.h : a.w > b.w; });
    return out;
}
}
