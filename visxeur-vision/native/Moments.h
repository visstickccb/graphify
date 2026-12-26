#pragma once
#include <string>

// The moments of a round worth keeping, from what the game itself says. Without JUCE (tested in tests/filter_test.cpp)
namespace vv
{
// One message of the game. mine: about the player themselves, not the one they watch once dead; rounds: a real round, where nobody comes back before the next one
struct GameSays
{
    bool mine = false, alive = false, rounds = false;
    int kills = 0;  // in this round
};

class Moments
{
public:
    struct Out { int kills = 0; bool died = false, back = false; };  // kills: that many in a row, now over

    static constexpr int kStreak = 3;
    static constexpr double kQuiet = 5;  // seconds without another kill: the streak is over

    Out hear(const GameSays& b, double now)
    {
        Out out;
        if (b.mine && b.rounds)
        {
            if (b.kills < kills) out.kills = over();
            if (b.kills > kills) last = now;
            if (b.kills < kills) told = 0;
            kills = b.kills;
        }
        const bool here = b.mine && b.alive;
        out.back = here && !alive;
        out.died = alive && !here && b.rounds;
        if (out.died || !b.rounds) if (const int k = over()) out.kills = k;
        if (!b.rounds) kills = told = 0;
        alive = here;
        return out;
    }

    // Nothing said for a while
    int quiet(double now) { return now - last >= kQuiet ? over() : 0; }

private:
    int over()
    {
        if (kills < kStreak || kills <= told) return 0;
        return told = kills;
    }
    int kills = 0, told = 0;
    double last = 0;
    bool alive = false;
};
} // namespace vv
