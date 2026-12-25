#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <functional>
#include <string>
#include <vector>

// The connection as a game feels it: how long an answer takes, how much that moves, how often none comes. Without JUCE (tested in tests/filter_test.cpp)
namespace vv
{
struct Ping
{
    int ms = -1;     // the usual time there and back. -1: never an answer
    int shake = 0;   // how much it moves from one to the next, on average
    int lost = 0;    // % without an answer
};

inline Ping pingOf(const std::vector<float>& each)  // ms, -1 for one without an answer
{
    Ping p;
    std::vector<float> got;
    for (float v : each) if (v >= 0) got.push_back(v);
    if (got.empty()) return p;
    float moved = 0;
    for (size_t i = 1; i < got.size(); ++i) moved += std::abs(got[i] - got[i - 1]);
    p.shake = got.size() < 2 ? 0 : (int) std::lround(moved / (float) (got.size() - 1));
    p.lost = (int) std::lround(100.0 * (double) (each.size() - got.size()) / (double) each.size());
    std::nth_element(got.begin(), got.begin() + (long) (got.size() / 2), got.end());
    p.ms = (int) std::lround(got[got.size() / 2]);
    return p;
}

enum class Way { cable, wifi, vpn, unknown };
enum class Verdict { offline, vpn, wifi, box, line, far, good };

// home: the player's own box, which some never answer. near: the closest of the cities
inline Verdict verdictOf(Way way, const Ping& home, const Ping& near)
{
    if (near.ms < 0) return Verdict::offline;
    const bool bad = near.lost >= 5 || near.shake > 8 || near.ms > 70;
    if (way == Way::vpn && bad) return Verdict::vpn;
    if (home.ms >= 0 && (home.lost >= 5 || home.shake > 5 || home.ms > 15)) return way == Way::wifi ? Verdict::wifi : Verdict::box;
    if (near.lost >= 5 || near.shake > 8) return Verdict::line;
    return near.ms > 70 ? Verdict::far : Verdict::good;
}

constexpr int kPings = 24;
// Each host asked kPings times, 4 a second, all at once. host "": the box. said: from the threads, (which, ms or -1). Returns once all are done, or soon after quit
void ping(const std::vector<std::string>& hosts, int port, const std::function<void(size_t, float)>& said, const std::atomic<bool>& quit);
Way wayOut();  // how this PC goes on the internet
}
