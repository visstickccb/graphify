#pragma once
#include "ClipBuffer.h"
#include <bitset>
#include <cmath>

// The editing of a clip and the ear that saves one by itself, without JUCE or Windows (tested in tests/filter_test.cpp)
namespace vv
{
// What is kept of a clip, in seconds of the clip: from start to end, with one slowed part inside (none when speed is 1)
struct Cut
{
    double start = 0, end = 0;
    double slowFrom = 0, slowTo = 0, speed = 1;

    double from() const { return std::clamp(slowFrom, start, end); }
    double to() const { return speed < 1 ? std::clamp(slowTo, from(), end) : from(); }
    double length() const { return end - start + (to() - from()) * (1 / speed - 1); }
    // Seconds of the made video <-> seconds of the clip
    double source(double t) const
    {
        const double a = from() - start, b = a + (to() - from()) / speed;
        return t < a ? start + t : t < b ? from() + (t - a) * speed : to() + t - b;
    }
    double made(double t) const { return t - start + (std::clamp(t, from(), to()) - from()) * (1 / speed - 1); }
};

// The sound of the kept part (16-bit stereo); slowed, it goes deeper, like a tape
inline std::vector<int16_t> cutSound(const std::vector<int16_t>& pcm, const Cut& c)
{
    const auto frames = (int64_t) pcm.size() / 2, n = (int64_t) std::max(0.0, c.length() * kRate);
    std::vector<int16_t> out((size_t) n * 2, 0);
    for (int64_t i = 0; i < n; ++i)
    {
        const double at = c.source((double) i / kRate) * kRate;
        const auto k = (int64_t) at;
        if (k < 0 || k + 1 >= frames) continue;
        const double f = at - (double) k;
        for (int ch = 0; ch < 2; ++ch) out[(size_t) (i * 2 + ch)] = (int16_t) std::lround(pcm[(size_t) (k * 2 + ch)] * (1 - f) + pcm[(size_t) (k * 2 + 2 + ch)] * f);
    }
    return out;
}

// How loud the sound is along the clip, in n steps from 0 to 1, for the timeline
inline std::vector<float> peaks(const std::vector<int16_t>& pcm, int n)
{
    std::vector<float> out((size_t) n, 0.0f);
    const auto frames = pcm.size() / 2;
    for (size_t i = 0; i < frames; i += 4) { auto& o = out[i * (size_t) n / frames]; o = std::max(o, std::abs(pcm[i * 2] / 32768.0f)); }
    return out;
}

// Hears a strong moment: well above what this game (or this voice) usually sounds like, and for longer than one knock.
// Fed with 16-bit stereo; needs five seconds of sound to know what "usual" is
struct Loud
{
    float margin = 9.0f, floor = -26.0f;  // dB above the usual level, and never below this one
    size_t enough = 4;                    // tenths of a second, out of the last fifteen
    float usual = -34.0f;

    bool feed(const std::vector<int16_t>& pcm)
    {
        bool hit = false;
        for (size_t i = 0; i + 1 < pcm.size(); i += 2)
        {
            const double x = (pcm[i] + pcm[i + 1]) / 65536.0;
            sum += x * x;
            if (++n < kRate / 10) continue;
            const float db = 10.0f * (float) std::log10(sum / n + 1e-9);
            sum = n = 0;
            const bool strong = db > std::max(floor, usual + margin), known = heard >= 50;
            last = (last << 1) | (strong && known ? 1u : 0u);
            if (db > -55.0f)
            {
                ++heard;
                usual += (db - usual) * (!known ? 0.1f : strong ? 0.003f : 0.01f);  // about ten seconds, longer in the heat of it
            }
            if (std::bitset<15>(last).count() >= enough) { hit = true; last = 0; }
        }
        return hit;
    }

private:
    double sum = 0;
    int n = 0, heard = 0;
    uint32_t last = 0;
};

// How easily a clip saves itself: 1 rarely, 2 normal, 3 often
inline Loud earFor(int level, bool voice)
{
    Loud l;
    l.margin = (level <= 1 ? 13.0f : level == 2 ? 10.0f : 7.0f) + (voice ? 1.0f : 0.0f);
    l.floor = level <= 1 ? -18.0f : level == 2 ? -22.0f : -26.0f;
    l.enough = voice ? 4 : 6;
    return l;
}
}
