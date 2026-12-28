#pragma once
#include <algorithm>
#include <array>
#include <cmath>

// The vision test, without JUCE (tested with made-up players in tests/filter_test.cpp): silhouettes to find in the dark,
// first without the filter, then with the filter going up and down around what the player just manages to see, then with that setting
namespace vv
{
class SightTest
{
public:
    enum Phase { without, searching, with, over };
    static constexpr int kRound = 6, kSearch = 10, kTotal = 2 * kRound + kSearch;
    static constexpr float kLimit = 4.0f;  // seconds to find one

    explicit SightTest(float strongest) : most(strongest) {}  // what the player's account allows, 0..100

    int trial() const { return n; }
    Phase phase() const { return n < kRound ? without : n < kRound + kSearch ? searching : n < kTotal ? with : over; }
    // 0 dusk .. 2 pitch black: the same six in both rounds, so that they compare
    int dark() const { constexpr int six[] { 0, 2, 1, 2, 0, 1 }; return phase() == searching ? 2 : six[(n < kRound ? n : n - kRound - kSearch) % kRound]; }
    float force() const { return phase() == without ? 0.0f : phase() == searching ? probe : kept(); }

    void answer(bool seen, float seconds)
    {
        const auto p = phase();
        if (p == over) return;
        if (p != searching)
        {
            auto& r = rounds[p == with];
            r.found += seen;
            r.seconds += (seen ? std::min(seconds, kLimit) : kLimit) / kRound;
        }
        else
        {
            const int k = n - kRound;
            if (k > 0 && seen != before) step = std::max(7.0f, step * 0.6f);  // went past it: smaller steps
            before = seen;
            // Down less than up: it settles where most are found, not one out of two. A slow find was a hard one
            probe = std::clamp(probe + (seen ? (seconds > kLimit * 0.6f ? -0.15f : -0.4f) : 1.0f) * step, 0.0f, 100.0f);
            if (k >= kSearch - 5) sum += probe;
            if (k == kSearch - 1) best = std::round(std::clamp(sum / 5.0f + 5.0f, 10.0f, 100.0f));
        }
        ++n;
    }

    struct Round { int found = 0; float seconds = 0; };  // seconds: on average, a missed one counts for the whole time
    const Round& round(bool filtered) const { return rounds[filtered]; }
    float ideal() const { return best; }
    float kept() const { return std::min(best, most); }

private:
    std::array<Round, 2> rounds {};
    float most, probe = 40, step = 26, sum = 0, best = 0;
    bool before = false;
    int n = 0;
};
}
