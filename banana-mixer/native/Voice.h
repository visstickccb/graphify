#pragma once
// The voice changer. Each period of the voice is cut out on its own and laid down again (pitch-synchronous overlap-add), so
// the pitch and the timbre (the size of the throat and the mouth) move apart: a deeper voice stays a voice.
// About 15 ms late on a man's voice. No JUCE here: tests/dsp_test.cpp builds it with a plain compiler.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <string_view>
#include <vector>
#include "Biquad.h"

namespace vx {

// What decides the note: the voice itself, one held note, a held chord, the closest note of a scale, or no note at all
enum class Sing { follow, robot, tune, whisper };

struct Character {
    const char* id;            // saved in the settings: never renamed
    float semis, timbre;       // where the two knobs go, in semitones
    Sing sing = Sing::follow;
    int more = 0;              // other voices singing along
    float also[2] {};          // how far from the first one, in semitones
    float drive = 0.0f;        // grit, 0..1
    float low = 0.0f, high = 0.0f;  // the band that is kept, in Hz (0: everything)
    float ring = 0.0f;         // metal: multiplied by a tone of that many Hz
    float wobble = 0.0f, depth = 0.0f;  // swaying: times a second, and how far (ms)
    float echo = 0.0f, echoMix = 0.0f;  // seconds, 0..1
    float room = 0.0f, roomMix = 0.0f;  // seconds until the walls are silent, 0..1
    bool radio = false;        // hiss under the words, and "kssh" at the end
};

// The order is the one of the saved setting "voiceKind": new ones go at the end
inline const std::vector<Character>& characters()
{
    using S = Sing;
    static const std::vector<Character> all {
        { "normal", 0, 0 },
        { "grave", -5, -3 },
        { "monstre", -10, -7, S::follow, 1, { 0.25f }, 0.45f },
        { "aigu", 5, 3 },
        { "chipmunk", 10, 9 },
        { "uhq", 0, 0 },  // its own chain, in Strip
        { "femme", 8, 3 },
        { "homme", -8, -3 },
        { "enfant", 11, 5.5f },
        { "geant", -5, -9, S::follow, 0, {}, 0.1f, 0, 0, 0, 0, 0, 0, 0, 1.0f, 0.12f },
        { "demon", -12, -5, S::follow, 2, { 0.35f, -7.0f }, 0.6f, 0, 0, 0, 0, 0, 0, 0, 1.6f, 0.2f },
        { "robot", 0, 0, S::robot, 0, {}, 0.2f, 0, 0, 0, 0, 0, 0.012f, 0.35f },
        { "androide", 0, 0, S::robot, 2, { 7.0f, 15.0f }, 0.25f, 0, 0, 0, 0, 0, 0, 0, 0.8f, 0.12f },
        { "autotune", 0, 0, S::tune, 0, {}, 0, 0, 0, 0, 0, 0, 0.25f, 0.12f, 0.9f, 0.12f },
        { "chorale", 0, 0, S::tune, 2, { 4.0f, -5.0f }, 0, 0, 0, 0, 0, 0, 0, 0, 2.2f, 0.22f },
        { "chuchote", 0, 0, S::whisper },
        { "talkie", 0, 0, S::follow, 0, {}, 0.55f, 500, 2700, 0, 0, 0, 0, 0, 0, 0, true },
        { "telephone", 0, 0, S::follow, 0, {}, 0.15f, 320, 3300 },
        { "megaphone", 0, 0, S::follow, 0, {}, 0.8f, 550, 4200, 0, 0, 0, 0.09f, 0.18f },
        { "cathedrale", 0, 0, S::follow, 0, {}, 0, 0, 0, 0, 0, 0, 0, 0, 4.5f, 0.38f },
        { "stade", 0, 0, S::follow, 0, {}, 0.25f, 180, 5200, 0, 0, 0, 0.34f, 0.42f, 2.4f, 0.2f },
        { "eau", -2, -2, S::follow, 0, {}, 0, 0, 620, 0, 2.6f, 2.2f, 0, 0, 0.9f, 0.25f },
        { "alien", 4, -3, S::follow, 1, { 6.0f }, 0, 0, 0, 58, 5.5f, 0.5f, 0.03f, 0.25f },
        { "fantome", 3, 1, S::whisper, 1, { 0.0f }, 0, 250, 0, 0, 0.7f, 4.0f, 0.42f, 0.35f, 5.0f, 0.5f } };
    return all;
}
inline int characterOf(const char* id)
{
    const auto& all = characters();
    for (size_t i = 0; i < all.size(); ++i) if (std::string_view(all[i].id) == id) return (int) i;
    return 0;
}

// The pitch of the voice, looked for 190 times a second (YIN, on a quarter of the samples)
struct Tracker {
    double period = 0.0;  // in samples of the device; 0: no note (silence, s, f, ch...)

    void prepare(double fs)
    {
        down = std::max(1, (int) std::lround(fs / 12000.0));
        const double slow = fs / down;
        shortest = (int) (slow / 620.0);
        longest = (int) (slow / 62.0);
        window = (int) (slow * 0.025);
        smooth[0].set(4, 1500.0, 0.0, fs, 0.54);
        smooth[1].set(4, 1500.0, 0.0, fs, 1.31);
        past.assign((size_t) (window + longest + 2) * 2, 0.0f);
        diff.assign((size_t) longest + 2, 0.0f);
        at = count = wait = 0;
        period = 0.0;
        std::fill(std::begin(seen), std::end(seen), 0.0);
    }

    // Returns the softened voice, which the shifter uses to find the start of each period
    double push(double x)
    {
        const double y = smooth[1].process(smooth[0].process(x));
        if (++count < down) return y;
        count = 0;
        // Written twice, so the last window + longest values are always in one piece
        const int n = (int) past.size() / 2;
        past[(size_t) at] = past[(size_t) (at + n)] = (float) y;
        at = (at + 1) % n;
        if (++wait >= 64) { wait = 0; look(); }
        return y;
    }

private:
    void look()
    {
        const int n = (int) past.size() / 2;
        const float* newest = past.data() + at + n - 1;
        double power = 0.0;
        for (int i = 0; i < window; ++i) power += newest[-i] * newest[-i];
        double found = 0.0;
        if (power > window * 1e-6) {  // -60 dB
            double sum = 0.0;
            for (int lag = 1; lag <= longest; ++lag) {
                float d = 0.0f;
                const float *a = newest - window + 1, *b = a - lag;
                for (int i = 0; i < window; ++i) { const float e = a[i] - b[i]; d += e * e; }
                sum += d;
                diff[(size_t) lag] = sum > 0.0 ? (float) (d * lag / sum) : 1.0f;
            }
            const float enough = period > 0.0 ? 0.38f : 0.26f;  // harder to start a note than to hold it
            int best = 0;
            for (int lag = shortest; lag < longest; ++lag)
                // The first dip is the note, unless a later one is far deeper: that was the mouth ringing (an open "a")
                if (diff[(size_t) lag] < (best == 0 ? enough : diff[(size_t) best] * 0.45f - 0.03f)) {
                    while (lag + 1 < longest && diff[(size_t) lag + 1] < diff[(size_t) lag]) ++lag;
                    best = lag;
                }
            if (best > 1) {
                const double l = diff[(size_t) best - 1], m = diff[(size_t) best], r = diff[(size_t) best + 1], bend = l - 2 * m + r;
                found = (best + (bend > 1e-9 ? 0.5 * (l - r) / bend : 0.0)) * down;
            }
        }
        // The middle one of three: a single wrong octave never gets through
        seen[2] = seen[1]; seen[1] = seen[0]; seen[0] = found;
        period = std::max(std::min(seen[0], seen[1]), std::min(std::max(seen[0], seen[1]), seen[2]));
    }

    Biquad smooth[2];
    std::vector<float> past, diff;
    double seen[3] {};
    int down = 4, shortest = 19, longest = 193, window = 300, at = 0, count = 0, wait = 0;
};

inline double noteOf(double hz) { return 69.0 + 12.0 * std::log2(hz / 440.0); }
inline double hzOf(double note) { return 440.0 * std::pow(2.0, (note - 69.0) / 12.0); }

// The closest note of a scale (0: C major and A minor, 1: a semitone up…), held until the voice is clearly on another one
inline double tuned(double note, double held, int key)
{
    double best = 0.0, off = 1e9;
    for (int n = (int) std::floor(note) - 2; n <= (int) std::floor(note) + 3; ++n) {
        if ((0b101010110101 >> ((n - key + 120) % 12) & 1) == 0) continue;  // C D E F G A B
        const double d = std::abs(note - n) - (n == held ? 0.35 : 0.0);
        if (d < off) { off = d; best = n; }
    }
    return best;
}

struct Shifter {
    Tracker tracker;
    double hzIn = 0.0, hzOut = 0.0;  // for the picture
    int key = 0;       // the scale the Autotune and the Choir sing in
    double off = 0.0;  // how far the music is from A 440, in semitones

    void prepare(double f)
    {
        fs = f;
        size_t size = 1;
        while (size < (size_t) (fs / 62.0 * 6.0)) size <<= 1;
        in.assign(size, 0.0f);
        soft.assign(size, 0.0f);
        mask = (int64_t) size - 1;
        tracker.prepare(fs);
        now = 0;
        mark = 0.0;
        singing = false;
        for (auto& s : singers) s = {};
    }

    void set(const Character& c, double semis, double timbre)
    {
        who = &c;
        shift = semis;
        form = std::clamp(std::pow(2.0, timbre / 12.0), 0.5, 1.9);  // under 2: a period is never read before it has been heard
    }

    double process(double x)
    {
        in[(size_t) (now & mask)] = (float) x;
        soft[(size_t) (now & mask)] = (float) tracker.push(x);
        follow();
        double y = 0.0;
        for (int i = 0; i <= who->more; ++i) y += sing(singers[i], i);
        ++now;
        return y * (who->more == 0 ? 1.0 : who->more == 1 ? 0.72 : 0.52);
    }

private:
    struct Grain { double middle = 0.0, half = 0.0, age = 0.0, end = 0.0, gain = 0.0; };  // end: length in output samples, 0 when free
    struct Singer { double next = 0.0, held = -1.0; Grain grains[16]; };

    // One mark per period: that is where the pieces are cut. The first one on the highest point of its period, the next ones
    // where the sound looks most like it did one period before
    void follow()
    {
        const double heard = tracker.period, t = (double) now;
        if (heard <= 0.0) { singing = false; return; }
        if (!singing) { singing = true; T = heard; mark = highest(t - T, t - 1.0); return; }
        if (std::abs(heard - T) > 0.2 * T) T = heard;  // the tracker is late but never lost
        if (t < mark + T * 1.2 + 2.0) return;
        const double was = mark, next = alike(T);
        const double step = next - was;
        mark = next + std::clamp(highest(next - T * 0.1, next + T * 0.1) - next, -0.004 * T, 0.004 * T);  // drifts back to the top
        T += (step - T) * 0.5;
    }

    double alike(double period) const
    {
        const auto m = (int64_t) std::lround(mark), far = (int64_t) (period * 0.2), about = (int64_t) std::lround(period);
        const auto length = (int64_t) (period * 0.95);
        auto score = [&](int64_t lag)
        {
            float both = 0.0f, power = 1e-9f;
            for (int64_t i = 0; i < length; i += 3) {
                const float a = soft[(size_t) ((m - i) & mask)], b = soft[(size_t) ((m - i + lag) & mask)];
                both += a * b;
                power += b * b;
            }
            return both / std::sqrt(power);
        };
        int64_t best = about;
        float top = -1e9f;
        for (auto lag = about - far; lag <= about + far; lag += 2) if (const float s = score(lag); s > top) { top = s; best = lag; }
        const double l = score(best - 1), c = score(best), r = score(best + 1), bend = 2 * c - l - r;
        return mark + (double) best + (bend > 1e-12 ? std::clamp(0.5 * (r - l) / bend, -1.0, 1.0) : 0.0);
    }

    double highest(double from, double to) const
    {
        auto best = std::max<int64_t>(0, (int64_t) from);
        for (auto i = best; i <= (int64_t) to; ++i) if (soft[(size_t) (i & mask)] > soft[(size_t) (best & mask)]) best = i;
        const double l = soft[(size_t) ((best - 1) & mask)], m = soft[(size_t) (best & mask)], r = soft[(size_t) ((best + 1) & mask)], bend = 2 * m - l - r;
        return (double) best + (bend > 1e-12 ? std::clamp(0.5 * (r - l) / bend, -0.5, 0.5) : 0.0);
    }

    double random() { seed = seed * 1664525u + 1013904223u; return (double) (seed >> 8) / 16777216.0; }

    double sing(Singer& s, int index)
    {
        while ((double) now >= s.next) start(s, index);
        double y = 0.0;
        for (auto& g : s.grains) {
            if (g.end <= 0.0) continue;
            const double part = g.age / g.end;  // 0..1 along the piece
            y += g.gain * (0.5 - 0.5 * std::cos(2.0 * kPi * part)) * read(g.middle + (2.0 * part - 1.0) * g.half);
            if ((g.age += 1.0) >= g.end) g.end = 0.0;
        }
        return y;
    }

    double read(double at) const
    {
        const auto i = (int64_t) std::floor(at);
        const double f = at - (double) i, a = in[(size_t) ((i - 1) & mask)], b = in[(size_t) (i & mask)], c = in[(size_t) ((i + 1) & mask)], d = in[(size_t) ((i + 2) & mask)];
        return b + 0.5 * f * (c - a + f * (2.0 * a - 5.0 * b + 4.0 * c - d + f * (3.0 * (b - c) + d - a)));
    }

    void start(Singer& s, int index)
    {
        const bool whisper = who->sing == Sing::whisper && index == 0, note = singing && !whisper;
        const double T = singing ? this->T : fs * 0.005;
        const double also = shift + (index > 0 ? who->also[index - 1] : 0.0);
        if ((double) now > s.next + 2.0) s.next = (double) now;  // the first piece of all, or back from another voice
        Grain g;
        g.age = (double) now - s.next;  // begins between two samples: rounding it is heard as grit on high notes
        g.half = T;
        g.end = 2.0 * T / form;
        g.middle = (singing ? mark : (double) now) - 3.0;
        double step = T / form;  // no note: the pieces follow each other and give the sound back as it was
        g.gain = 1.0;
        if (note) {
            double hz = fs / T * std::pow(2.0, also / 12.0);
            if (index == 0) hzIn = fs / T;
            if (who->sing == Sing::robot) hz = hzOf(45.0 + also);
            if (who->sing == Sing::tune) hz = hzOf((s.held = tuned(noteOf(hz) - off, s.held, key)) + off);
            if (index == 0) hzOut = hz;
            step = fs / std::clamp(hz, 40.0, 1400.0);
            g.gain = std::sqrt(step * form / T);  // as loud whatever the note
        }
        else {
            s.held = -1.0;
            if (index == 0) hzIn = hzOut = 0.0;
            if (index > 0) g.gain = 0.0;  // one voice alone says the s and the f
            if (whisper) {  // the same mouth, but pieces thrown at random: no note left
                g.half = std::min(T, fs * 0.006);
                g.end = 2.0 * g.half / form;
                step = g.half / form * (0.15 + 0.5 * random());
                g.middle -= random() * (singing ? 6.0 : fs * 0.004);
                g.gain = (random() < 0.5 ? -1.0 : 1.0) * (singing ? 0.65 : 0.75);
            }
        }
        s.next += std::max(step, 1.0);
        if (g.gain == 0.0) return;
        for (auto& slot : s.grains) if (slot.end <= 0.0) { slot = g; return; }
    }

    const Character* who = &characters()[0];
    double fs = 48000.0, shift = 0.0, form = 1.0, mark = 0.0, T = 0.0;  // T: the period now
    bool singing = false;
    std::vector<float> in, soft;
    int64_t now = 0, mask = 0;
    unsigned seed = 1;
    Singer singers[3];
};

// Walls: eight echoes that feed each other, darker at each turn
struct Room {
    void prepare(double f)
    {
        fs = f;
        static const double ms[8] { 29.7, 37.1, 41.1, 43.7, 53.3, 61.9, 71.3, 83.1 };
        for (int i = 0; i < 8; ++i) lines[i].assign((size_t) (fs * ms[i] / 1000.0) + 1, 0.0f);
        clear();
    }
    void clear()
    {
        for (auto& l : lines) std::fill(l.begin(), l.end(), 0.0f);
        std::fill(std::begin(dull), std::end(dull), 0.0);
        std::fill(std::begin(at), std::end(at), 0);
    }
    void set(double seconds) { for (int i = 0; i < 8; ++i) keep[i] = std::pow(10.0, -3.0 * (double) lines[i].size() / fs / seconds); }
    double process(double x)
    {
        double v[8], sum = 0.0, y = 0.0;
        for (int i = 0; i < 8; ++i) {
            const double o = lines[i][(size_t) at[i]];
            dull[i] += (o - dull[i]) * 0.45;
            v[i] = dull[i] * keep[i];
            sum += v[i];
            y += i & 1 ? -v[i] : v[i];
        }
        for (int i = 0; i < 8; ++i) {
            lines[i][(size_t) at[i]] = (float) (x + v[i] - sum * 0.25);
            if (++at[i] >= (int) lines[i].size()) at[i] = 0;
        }
        return y * 0.5;
    }

private:
    double fs = 48000.0, dull[8] {}, keep[8] {};
    std::vector<float> lines[8];
    int at[8] {};
};

struct Voice {
    Shifter shifter;

    void prepare(double f)
    {
        fs = f;
        shifter.prepare(f);
        room.prepare(f);
        echo.assign((size_t) (fs * 0.5), 0.0f);
        sway.assign((size_t) (fs * 0.012) + 4, 0.0f);
        clear();
        who = nullptr;
    }

    // Once per block
    void set(int kind, double semis, double timbre, int key = 0, double off = 0.0)
    {
        shifter.key = key;
        shifter.off = off;
        const auto& all = characters();
        const auto* c = &all[(size_t) std::clamp(kind, 0, (int) all.size() - 1)];
        shifter.set(*c, semis, timbre);
        moved = c->sing != Sing::follow || c->more > 0 || semis != 0.0 || timbre != 0.0;
        if (who == c) return;
        who = c;
        clear();
        fresh = 0.0;
        if (c->low > 0) for (auto& b : lows) b.set(3, c->low, 0.0, fs, 0.707);
        if (c->high > 0) for (auto& b : highs) b.set(4, std::min((double) c->high, fs * 0.45), 0.0, fs, 0.707);
        if (c->room > 0) room.set(c->room);
    }

    void rest() { who = nullptr; moved = false; }  // the next voice starts afresh
    bool moves() const { return moved; }  // the pitch is being followed

    double process(double x)
    {
        const auto& c = *who;
        loud += (std::abs(x) - loud) * (std::abs(x) > loud ? 0.02 : 0.0004);
        if (moved) x = shifter.process(x);
        if (c.ring > 0) x *= std::sin(2.0 * kPi * turn(ringAt, c.ring)) * 1.3;
        if (c.low > 0) x = lows[1].process(lows[0].process(x));
        if (c.drive > 0) {
            const double k = 1.0 + c.drive * 14.0;
            x = x * (1.0 - c.drive) + std::tanh(x * k) * (0.4 * c.drive);
        }
        if (c.radio) x += hiss();
        if (c.high > 0) x = highs[1].process(highs[0].process(x));
        if (c.depth > 0) {
            sway[(size_t) swayAt] = (float) x;
            const double back = 1.0 + (0.5 + 0.5 * std::sin(2.0 * kPi * turn(wobbleAt, c.wobble))) * c.depth * fs / 1000.0;
            const int n = (int) sway.size(), i = (int) back;
            const float a = sway[(size_t) ((swayAt - i + n) % n)], b = sway[(size_t) ((swayAt - i - 1 + n) % n)];
            x = a + (b - a) * (back - i);
            swayAt = (swayAt + 1) % n;
        }
        if (c.echoMix > 0) {
            const int n = std::min((int) echo.size(), std::max(1, (int) (c.echo * fs)));
            const double d = echo[(size_t) echoAt];
            echo[(size_t) echoAt] = (float) (x + d * 0.42);
            echoAt = (echoAt + 1) % n;
            x += d * c.echoMix;
        }
        if (c.roomMix > 0) x = x * (1.0 - 0.5 * c.roomMix) + room.process(x) * c.roomMix;
        fresh = std::min(1.0, fresh + 100.0 / fs);  // a new voice comes in within 10 ms, without a click
        return x * fresh;
    }

private:
    double turn(double& at, double hz) { at += hz / fs; at -= std::floor(at); return at; }

    // Radio: hiss while someone talks, and a burst when they let go
    double hiss()
    {
        seed = seed * 1664525u + 1013904223u;
        const double noise = (double) (seed >> 8) / 8388608.0 - 1.0;
        const bool on = loud > (talking ? 0.004 : 0.012);
        if (talking && !on) burst = fs * 0.16;
        talking = on;
        if (burst > 0) { burst -= 1.0; return noise * 0.22; }
        return on ? noise * 0.02 : 0.0;
    }

    void clear()
    {
        std::fill(echo.begin(), echo.end(), 0.0f);
        std::fill(sway.begin(), sway.end(), 0.0f);
        room.clear();
        for (auto* set : { lows, highs }) for (int i = 0; i < 2; ++i) set[i].z1 = set[i].z2 = 0.0;
        echoAt = swayAt = 0;
        ringAt = wobbleAt = burst = 0.0;
        talking = false;
    }

    const Character* who = nullptr;
    double fs = 48000.0, fresh = 1.0, ringAt = 0.0, wobbleAt = 0.0, loud = 0.0, burst = 0.0;
    bool moved = false, talking = false;
    Biquad lows[2], highs[2];
    std::vector<float> echo, sway;
    int echoAt = 0, swayAt = 0;
    unsigned seed = 5;
    Room room;
};

} // namespace vx
