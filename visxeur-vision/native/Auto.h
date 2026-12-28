#pragma once
#include <cstdint>
#include "Filter.h"

// Vision auto, without JUCE (tested in tests/filter_test.cpp): how bright the game's picture is, and what the filter does about it
namespace vv
{
using Histogram = std::array<uint32_t, 256>;

// Levels of the picture, 0..255: half of the pixels are darker than `middle`, 85 % are darker than `bright`
struct Light { int middle = 128, bright = 200; };

inline Light light(const Histogram& h)
{
    uint64_t all = 0, sum = 0;
    for (auto n : h) all += n;
    if (all == 0) return {};
    Light l { -1, 255 };
    for (int i = 0; i < 256; ++i)
    {
        sum += h[(size_t) i];
        if (l.middle < 0 && sum * 2 >= all) l.middle = i;
        if (sum * 100 >= all * 85) { l.bright = i; break; }
    }
    return l;
}

// The lines of the screen that are looked at: 18, away from the top and the bottom where games put their texts and bars
constexpr int kEyeLines = 18;
inline int eyeLine(int i, int height) { return std::clamp((int) ((float) height * (0.1f + 0.8f * ((float) i + 0.5f) / (float) kEyeLines)), 0, height - 1); }

inline int luma(int r, int g, int b) { return (54 * r + 183 * g + 19 * b) >> 8; }

// What the filter has to do: 1 in the dark, 0 when all is well, -1 when it dazzles (snow, desert)
inline float need(const Light& l)
{
    auto ease = [](float x) { x = clamp01(x); return x * x * (3 - 2 * x); };
    if (l.middle >= 72) return -ease((float) (l.middle - 170) / 60.0f);
    const float stops = std::log2(80.0f / (float) (l.middle + 8));  // 0 at 72, 2.5 at 6
    return ease(stops / 2.5f) * (1 - 0.6f * ease((float) (l.bright - 120) / 100.0f));  // less when part of the picture is well lit (a base, a torch)
}

// Where the filter is, following the need like an eye: gently into the dark, quickly back into the light
struct Adapt
{
    float level = 0, target = 0;

    void look(float n) { if (std::abs(n - target) > 0.06f || (n == 0) != (target == 0)) target = n; }  // a scene that barely moves changes nothing

    bool step(float seconds)  // true: the level moved
    {
        if (level == target) return false;
        level += (target - level) * (1 - std::exp(-seconds / (target > level ? 0.7f : 0.22f)));
        if (std::abs(target - level) < 0.01f) level = target;
        return true;
    }
};

// The settings Vision auto takes over
inline constexpr std::array<int, 5> autoParams { brightness, gamma, shadows, darks, blacks };

// The profile with its light handed over to Vision auto; its colours stay as they are. force: 0..1.
// All the way was picked by trying curves on dark Rust pictures: the one that leaves the most detail to see, black staying black
inline Values seen(Values v, float level, float force)
{
    for (int id : autoParams) v[(size_t) id] = params[(size_t) id].def;
    const float k = std::clamp(level, -1.0f, 1.0f) * clamp01(force);
    auto add = [&](int id, float by) { v[(size_t) id] = std::clamp(v[(size_t) id] + by, params[(size_t) id].lo, params[(size_t) id].hi); };
    if (k > 0) { add(shadows, 60 * k); add(darks, 100 * k); add(gamma, 0.25f * k); }
    if (k < 0) { add(highlights, 45 * k); add(whites, 25 * k); add(exposure, 10 * k); }
    return v;
}

// A step of the way from one filter to another: the light by the part k of what is left, the colours (which the graphics driver holds) at once
inline Values toward(const Values& from, const Values& to, float k)
{
    Values v = to;
    for (int i = 0; i < count; ++i)
        if (i != hue && i != saturation && i != vibrance)
            if (const float left = (to[(size_t) i] - from[(size_t) i]) * (1 - k); std::abs(left) > 0.004f * (params[(size_t) i].hi - params[(size_t) i].lo)) v[(size_t) i] = to[(size_t) i] - left;
    return v;
}

// The first start's questions: what is hard to see, and whether the game's players want colours that stand out.
// Only profiles that every account has. "Vif" is for daylight only: its contrast closes the darkest corners, even under Vision auto
enum class Trouble { night, day, both };
struct Start { const char* profile; bool vision; };
inline Start startWith(bool colourful, Trouble t) { return { colourful && t == Trouble::day ? "Vif" : "Jeu", t != Trouble::day }; }
}
