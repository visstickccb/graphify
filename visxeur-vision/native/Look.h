#pragma once
#include "Filter.h"
#include <algorithm>
#include <utility>
#include <vector>

// "Copier un look": the settings that give one picture the light and the colours of another. Without JUCE (tested in tests/filter_test.cpp)
namespace vv
{
using Pixels = std::vector<std::array<unsigned char, 3>>;  // a small sample of a picture

struct Look
{
    std::array<float, 16> light {};  // from the darkest sixteenth of the picture to the brightest, 0..1
    float colour = 0;                // how colourful, 0..1
    std::array<float, 4> cast {};    // red and blue against green, in the dark half then in the bright one
    float burnt = 0;                 // how much of it is too bright to show anything
};

inline Look lookOf(const Pixels& px, const Matrix& m, const Ramp& r)
{
    const Table t(m, r);
    std::array<int, 256> level {};
    Pixels out(px.size());
    float strong = 0, bright = 0;
    Look k;
    for (size_t i = 0; i < px.size(); ++i)
    {
        const int R = px[i][0], G = px[i][1], B = px[i][2];
        const auto& o = out[i] = { t(0, R, G, B), t(1, R, G, B), t(2, R, G, B) };
        ++level[(size_t) ((o[0] * 54 + o[1] * 183 + o[2] * 19) >> 8)];
        const int hi = std::max({ o[0], o[1], o[2] });
        strong += (float) (hi - std::min({ o[0], o[1], o[2] }));
        bright += (float) hi;
        k.burnt += hi >= 252 ? 1.0f / (float) px.size() : 0.0f;
    }
    k.colour = strong / std::max(1.0f, bright);
    const float all = (float) std::max<size_t>(1, px.size());
    float below = 0, middle = 0;
    for (size_t v = 0, q = 0; v < 256; ++v)
    {
        const float n = (float) level[v];
        for (; q < k.light.size() && below + n >= ((float) q + 0.5f) / 16.0f * all; ++q)
            k.light[q] = ((float) v + (((float) q + 0.5f) / 16.0f * all - below) / std::max(1.0f, n)) / 256.0f;
        if (below <= all / 2) middle = (float) v;
        below += n;
    }
    std::array<float, 6> sum {};
    for (auto& o : out)
    {
        const size_t half = (float) ((o[0] * 54 + o[1] * 183 + o[2] * 19) >> 8) > middle ? 3 : 0;
        for (size_t c = 0; c < 3; ++c) sum[half + c] += o[c];
    }
    for (size_t h = 0; h < 2; ++h)
    {
        const float grey = std::max(1.0f, sum[h * 3] + sum[h * 3 + 1] + sum[h * 3 + 2]);
        k.cast[h * 2] = 3.0f * (sum[h * 3] - sum[h * 3 + 1]) / grey;
        k.cast[h * 2 + 1] = 3.0f * (sum[h * 3 + 2] - sum[h * 3 + 1]) / grey;
    }
    return k;
}
inline Look lookOf(const Pixels& px, const Values& v = defaults()) { return lookOf(px, matrix(v), ramp(v)); }

// 0: the same. The tint of a picture depends on what is in it as much as on its look: it counts less
inline float apart(const Look& a, const Look& b)
{
    float light = 0, cast = 0;
    for (size_t i = 0; i < a.light.size(); ++i) light += (a.light[i] - b.light[i]) * (a.light[i] - b.light[i]);
    for (size_t i = 0; i < a.cast.size(); ++i) cast += (a.cast[i] - b.cast[i]) * (a.cast[i] - b.cast[i]);
    return light / 16.0f + 0.35f * (a.colour - b.colour) * (a.colour - b.colour) + 0.04f * cast + 0.03f * std::max(0.0f, a.burnt - b.burnt);
}

// The settings that bring mine closest to that look. Only the ones this account has, no further than it may go
inline Values copyLook(const Pixels& mine, const Look& look, bool premium, float colourCap)
{
    const std::vector<int> free { exposure, contrast, gamma, brightness, saturation, vibrance, red, green, blue },
                           more { exposure, contrast, gamma, shadows, highlights, blacks, whites, saturation, vibrance, temperature, tint };
    // A look is a tint and a contrast, not a black or a white screen: no setting goes to its end
    auto limits = [&](int i) -> std::pair<float, float>
    {
        if (i == gamma) return { 0.75f, 1.7f };
        if (i == saturation || i == vibrance) return { params[(size_t) i].lo, std::min(params[(size_t) i].hi, colourCap) };
        if (i == exposure) return { -35.0f, 60.0f };
        return { -50.0f, 50.0f };
    };
    // A strong setting has to be worth it: two pictures are never of the same thing
    auto score = [&](const Values& w)
    {
        float far = 0;
        for (int i = 0; i < count; ++i) { const float d = i == gamma ? std::log2(w[(size_t) i]) : (w[(size_t) i] - params[(size_t) i].def) / 100.0f; far += d * d * ((i == saturation || i == vibrance) && d < 0 ? 12.0f : 1.0f); }  // losing the game's own colours costs more
        return apart(lookOf(mine, w), look) + 0.0012f * far;
    };
    auto search = [&](const std::vector<int>& ids)
    {
        auto v = defaults();
        float best = score(v);
        for (float step : { 32.0f, 16.0f, 8.0f, 4.0f, 2.0f, 1.0f })
            for (bool moved = true; moved;)
            {
                moved = false;
                for (int i : ids)
                    for (float way : { step, -step })
                    {
                        auto w = v;
                        const auto [lo, hi] = limits(i);
                        w[(size_t) i] = std::clamp(v[(size_t) i] + (i == gamma ? way * 0.01f : way), lo, hi);
                        if (const float s = score(w); s < best - 1e-7f) { best = s; v = w; moved = true; }
                    }
            }
        return std::pair { best, v };
    };
    auto found = search(free);
    if (premium) found = std::min(found, search(more));
    auto v = found.second;
    v[gamma] = std::round(v[gamma] * 100.0f) / 100.0f;
    return v;
}

// How strongly a profile is applied: 0 not at all, 1 as it is
inline Values faded(Values v, float k)
{
    for (int i = 0; i < count; ++i)
    {
        const float def = params[(size_t) i].def;
        if (i == hue) { const float turn = v[hue] > 180 ? v[hue] - 360 : v[hue]; v[hue] = turn * k < 0 ? turn * k + 360 : turn * k; }  // by the shorter way round
        else v[(size_t) i] = k >= 1 ? v[(size_t) i] : def + (v[(size_t) i] - def) * k;
    }
    return v;
}
} // namespace vv
