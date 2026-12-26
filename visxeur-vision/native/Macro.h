#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <utility>
#include <vector>

// Key macros, without JUCE or Windows (tested in tests/filter_test.cpp): the player's keys go in, the keys to send come out
namespace vv
{
// The slice of the quick wheel the mouse is pushed to: 0 on top, then clockwise. -1: not pushed far enough
inline int sliceAt(float dx, float dy, int n, float dead)
{
    if (dx * dx + dy * dy < dead * dead) return -1;
    const float turn = std::atan2(dx, -dy) / 6.2831853f;  // -0.5 .. 0.5
    return ((int) std::lround(turn * (float) n) + n) % n;
}

struct Macro
{
    enum Mode { times, held, toggle };
    int trigger = 0;                           // virtual key or mouse side button that starts it, 0 = not chosen yet
    std::vector<int> keys;                     // virtual keys sent, one after the other
    int mode = times, count = 5, delay = 80;   // rounds (mode times), ms from one press to the next
    bool on = true;

    static constexpr int minDelay = 20, maxDelay = 5000, maxCount = 999, maxKeys = 8;
    bool ready() const { return on && trigger > 0 && !keys.empty(); }
    int presses() const { return mode == times ? count * (int) keys.size() : -1; }  // -1: until it is stopped
    // Long enough for a game to see it (one picture lasts 17 ms at 60 images/s), short enough to leave a gap
    int press() const { return std::clamp(delay / 2, 10, 40); }
    int length() const { return std::max(0, presses() - 1) * delay + press(); }
};

class MacroEngine
{
public:
    std::vector<Macro> macros;
    std::function<void(int vk, bool down)> send;
    std::function<bool()> allowed;  // asked when a macro is about to start

    // One of the player's keys went down or up (never the ones we send), t in ms
    void key(int vk, bool down, int64_t t)
    {
        if (vk <= 0 || vk > 255 || std::exchange(pressed[(size_t) vk], down) == down) return;  // Windows repeats a key that is held
        if (down && vk == 0x1b) return stopAll();  // Escape
        for (int i = 0; i < (int) macros.size(); ++i)
        {
            const auto& m = macros[(size_t) i];
            if (!m.ready() || m.trigger != vk) continue;
            const auto r = std::find_if(runs.begin(), runs.end(), [i](auto& x) { return x.macro == i; });
            if (!down) { if (m.mode == Macro::held && r != runs.end()) stop(r); }
            else if (r != runs.end()) { if (m.mode == Macro::toggle) stop(r); }
            else if (!allowed || allowed()) runs.push_back({ i, 0, false, t });
        }
    }

    // Sends what is due. Returns when to call again, or -1 when nothing runs
    int64_t play(int64_t t)
    {
        int64_t next = -1;
        for (auto r = runs.begin(); r != runs.end();)
        {
            const auto& m = macros[(size_t) r->macro];
            const int key = m.keys[(size_t) r->n % m.keys.size()];
            if (t >= r->next)
            {
                if (r->down) { send(key, false); r->down = false; r->next += m.delay - m.press(); ++r->n; }
                else
                {
                    // The trigger is also the first key: the player has just pressed it
                    if (r->n > 0 || key != m.trigger) send(key, true);
                    r->down = true;
                    r->next += m.press();
                }
                r->next = std::max(r->next, t + 5);  // late (busy PC): no burst to catch up
                if (!r->down && r->n == m.presses()) { r = runs.erase(r); continue; }
            }
            next = next < 0 ? r->next : std::min(next, r->next);
            ++r;
        }
        return next;
    }

    void stopAll() { while (!runs.empty()) stop(runs.begin()); }
    // Presses done by this macro, -1 when it does not run
    int progress(int macro) const
    {
        for (auto& r : runs) if (r.macro == macro) return r.n + (r.down ? 1 : 0);
        return -1;
    }
    bool running() const { return !runs.empty(); }

private:
    struct Run { int macro, n; bool down; int64_t next; };
    // Never leaves a key down
    void stop(std::vector<Run>::iterator r)
    {
        const auto& k = macros[(size_t) r->macro].keys;
        if (r->down) send(k[(size_t) r->n % k.size()], false);
        runs.erase(r);
    }
    std::vector<Run> runs;
    std::array<bool, 256> pressed {};
};
}
