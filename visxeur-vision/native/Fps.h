#pragma once
#include <algorithm>
#include <atomic>
#include <numeric>
#include <vector>

// What a player calls "FPS", from the waits between the pictures of a game. Without JUCE (tested in tests/filter_test.cpp)
namespace vv
{
struct Fps
{
    int mean = 0;            // pictures a second
    int low = 0;             // the same, in the slowest 1 % of them: what is felt as stutter
    int freeze = 0;          // the longest wait, ms
    int hz = 0;              // what the screen can show at most
    std::vector<int> curve;  // pictures a second, slice of time after slice of time
};

// Several pictures since the last look, and one time for all of them: they kept the pace of the last ones, and what is
// left over is the wait of the one that was late. Shared out equally, a freeze followed by a quick picture looked half as long
inline void shareOut(std::vector<double>& waits, double time /* ms */, unsigned pictures)
{
    std::vector<double> recent(waits.end() - (long) std::min<size_t>(9, waits.size()), waits.end());
    double usual = time / pictures;
    if (!recent.empty())
    {
        const auto middle = recent.begin() + (long) (recent.size() / 2);
        std::nth_element(recent.begin(), middle, recent.end());
        usual = std::min(usual, *middle);
    }
    waits.push_back(time - usual * (pictures - 1));
    waits.insert(waits.end(), pictures - 1, usual);
}

constexpr int kFpsPoints = 40;
inline Fps fpsOf(std::vector<double> waits /* ms */, int hz)
{
    Fps f;
    f.hz = hz;
    const double total = std::accumulate(waits.begin(), waits.end(), 0.0);
    if (waits.size() < 40 || total < 1000.0) return f;  // a picture that does not move, or nothing at all: not a measure
    std::vector<double> slices((size_t) kFpsPoints);
    double t = 0;
    for (double w : waits)  // a picture counts in each slice for the part of its wait spent there
        for (double left = w; left > 1e-9;)
        {
            const auto i = std::min((size_t) (t / total * kFpsPoints), (size_t) kFpsPoints - 1);
            const double part = i + 1 == (size_t) kFpsPoints ? left : std::min(left, std::max(1e-6, total * (double) (i + 1) / kFpsPoints - t));
            slices[i] += part / w;
            t += part;
            left -= part;
        }
    for (double n : slices) f.curve.push_back((int) (n * kFpsPoints * 1000.0 / total + 0.5));
    f.mean = (int) ((double) waits.size() * 1000.0 / total + 0.5);
    std::sort(waits.begin(), waits.end(), std::greater<>());
    const auto worst = std::max<size_t>(1, waits.size() / 100);
    f.low = (int) ((double) worst * 1000.0 / std::accumulate(waits.begin(), waits.begin() + (long) worst, 0.0) + 0.5);
    f.freeze = (int) (waits[0] + 0.5);
    return f;
}

// The gain between two measures, in %. onLow: the screen was already full before, only the slowest pictures can tell.
// Two runs of the same game never give the same number: 0 under 3 %
struct Gain { int percent = 0; bool onLow = false; };
inline Gain gainOf(const Fps& before, const Fps& after)
{
    Gain g;
    g.onLow = before.hz > 0 && before.mean * 100 >= before.hz * 97 && after.mean * 100 >= before.hz * 97;
    const int a = g.onLow ? before.low : before.mean, b = g.onLow ? after.low : after.mean;
    if (a > 0) g.percent = (int) ((double) (b - a) * 100.0 / a + (b >= a ? 0.5 : -0.5));
    if (g.percent > -3 && g.percent < 3) g.percent = 0;
    return g;
}
}
