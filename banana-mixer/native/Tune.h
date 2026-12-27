#pragma once
#include "Biquad.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

// The scale of the music that plays, found by listening: the Autotune brings the voice onto its notes. Without JUCE (tested in tests/key_test.cpp)
namespace vx
{
class KeyEar
{
public:
    static constexpr int kSize = 8192, kHop = 4096;  // at 12 kHz: 0.68 s heard, three times a second

    KeyEar() : ring((size_t) kSize, 0.0f), re((size_t) kSize), im((size_t) kSize), size((size_t) kSize / 2)
    {
        for (auto& b : low) b.set(4, 4000.0, 0.0, 48000.0, 0.707);
    }

    // The program's thread: 48 kHz, left and right in turn
    void push(const float* x, int n)
    {
        if (!on.load(std::memory_order_relaxed) || busy.test_and_set()) return;  // busy: two programs' threads for a moment, when one takes over from the other
        for (int i = 0; i < n; ++i)
        {
            const double v = low[1].process(low[0].process(0.5 * (x[2 * i] + x[2 * i + 1])));
            if (++skipped < 4) continue;
            skipped = 0;
            ring[(size_t) at] = (float) v;
            at = (at + 1) % kSize;
            if (++fresh == kHop) { fresh = 0; listen(); }
        }
        busy.clear();
    }
    void open(bool o) { if (o && !on.load()) forget(); on.store(o); }
    // Another song may be anything
    void forget() { wanted.store(true); }

    // 0..11: its major scale starts on C, C sharp, D… (its minor one three notes lower); -1: not heard enough yet
    int key() const { return found.load(std::memory_order_relaxed); }
    bool isMinor() const { return sad.load(std::memory_order_relaxed); }
    float off() const { return shift.load(std::memory_order_relaxed); }  // how far the instruments are from A 440, in semitones

    bool hears() const { return music.load(std::memory_order_relaxed); }
    const std::array<double, 12>& heard() const { return notes; }  // for the test

private:
    void listen()
    {
        if (wanted.exchange(false)) { notes.fill(0.0); time = lead = 0.0; found.store(-1); music.store(false); turnX = turnY = 0.0; }
        double e = 0.0;
        for (int i = 0; i < kSize; ++i)
        {
            const float v = ring[(size_t) ((at + i) % kSize)];
            e += v * v;
            re[(size_t) reversed(i)] = v * (float) (0.5 - 0.5 * std::cos(2.0 * kPi * i / kSize));
        }
        std::fill(im.begin(), im.end(), 0.0f);
        if (e < kSize * 1e-6) { if ((quiet += kStep) > 0.7) wanted.store(true); return; }  // more than a second of silence: the next song
        quiet = 0.0;
        fourier();
        for (int k = 0; k < kSize / 2; ++k) size[(size_t) k] = std::sqrt(std::hypot(re[(size_t) k], im[(size_t) k]));

        // The notes stand out of what is around them; drums do not
        std::array<double, 12> now {};
        double all = 0.0, x = 0.0, y = 0.0, around = 0.0;
        constexpr int kFrom = 60, kTo = 1100, kAround = 24;  // 88 Hz to 1.6 kHz
        for (int k = kFrom - kAround; k < kFrom + kAround; ++k) around += size[(size_t) k];
        for (int k = kFrom; k < kTo; ++k)
        {
            around += size[(size_t) (k + kAround)] - size[(size_t) (k - kAround)];
            const double a = size[(size_t) k - 1], b = size[(size_t) k], c = size[(size_t) k + 1], over = b - 1.6 * around / (2 * kAround);
            if (over <= 0.0 || b < a || b <= c) continue;
            const double note = 69.0 + 12.0 * std::log2((k + 0.5 * (a - c) / (a - 2.0 * b + c)) * 12000.0 / kSize / 440.0);
            x += over * std::cos(2.0 * kPi * note);
            y += over * std::sin(2.0 * kPi * note);
            const double n = note - shift.load(), step = std::floor(n + 0.5), w = over * std::pow(std::cos(kPi * (n - step)), 2.0);
            now[(size_t) (((int) step % 12 + 12) % 12)] += w;
            all += w;
        }
        if (all <= 0.0) return;
        turnX = turnX * kFade + x / all;
        turnY = turnY * kFade + y / all;
        shift.store((float) (std::atan2(turnY, turnX) / (2.0 * kPi)));
        for (size_t i = 0; i < 12; ++i) notes[i] = notes[i] * kFade + now[i] / all;
        time += kStep;
        music.store(true);
        decide();
    }

    void decide()
    {
        // How much each note is heard in a major and in a minor song, from the first note of the scale (Temperley)
        static constexpr double kMajor[] { .748, .060, .488, .082, .670, .460, .096, .715, .104, .366, .057, .400 }, kMinor[] { .712, .084, .474, .618, .049, .460, .105, .747, .404, .067, .133, .330 };
        std::array<double, 12> n;
        for (size_t i = 0; i < 12; ++i) n[i] = std::sqrt(notes[i]);  // one note held all along does not decide alone
        double best = -2.0, second = -2.0;
        int who = 0;
        bool low = false;
        for (int k = 0; k < 12; ++k)
        {
            const double a = alike(n, kMajor, k), b = alike(n, kMinor, k + 9), s = std::max(a, b);
            if (s > best) { second = best; best = s; who = k; low = b > a; }
            else second = std::max(second, s);
        }
        const int is = found.load();
        if (who == is) { sad.store(low); lead = 0.0; return; }
        if (who != next) lead = 0.0;
        next = who;
        lead += kStep;
        if (time > 3.0 && best - second > 0.03 && (is < 0 || lead > 4.0)) { found.store(who); sad.store(low); lead = 0.0; }
    }
    static double alike(const std::array<double, 12>& n, const double* p, int from)
    {
        double a = 0.0, b = 0.0, ab = 0.0, aa = 0.0, bb = 0.0;
        for (int i = 0; i < 12; ++i) { a += n[(size_t) i] / 12.0; b += p[i] / 12.0; }
        for (int i = 0; i < 12; ++i) { const double u = n[(size_t) ((from + i) % 12)] - a, v = p[i] - b; ab += u * v; aa += u * u; bb += v * v; }
        return ab / std::sqrt(aa * bb + 1e-12);
    }

    static int reversed(int i) { int r = 0; for (int b = 1; b < kSize; b *= 2) { r = r * 2 + (i & 1); i >>= 1; } return r; }
    void fourier()
    {
        for (int len = 2; len <= kSize; len *= 2)
        {
            const double wr = std::cos(2.0 * kPi / len), wi = -std::sin(2.0 * kPi / len);
            double cr = 1.0, ci = 0.0;
            for (int k = 0; k < len / 2; ++k)
            {
                for (int a = k; a < kSize; a += len)
                {
                    const size_t p = (size_t) a, q = p + (size_t) len / 2;
                    const float r = (float) (re[q] * cr - im[q] * ci), i = (float) (re[q] * ci + im[q] * cr);
                    re[q] = re[p] - r; im[q] = im[p] - i; re[p] += r; im[p] += i;
                }
                const double r = cr * wr - ci * wi;
                ci = cr * wi + ci * wr;
                cr = r;
            }
        }
    }

    static constexpr double kStep = kHop / 12000.0, kFade = 0.965;  // what was heard 10 s ago counts for a third
    Biquad low[2];
    std::vector<float> ring, re, im, size;
    std::array<double, 12> notes {};
    int skipped = 0, at = 0, fresh = 0, next = -1;
    double time = 0.0, quiet = 0.0, lead = 0.0, turnX = 0.0, turnY = 0.0;
    std::atomic_flag busy = ATOMIC_FLAG_INIT;
    std::atomic<bool> on { false }, wanted { false }, sad { false }, music { false };
    std::atomic<int> found { -1 };
    std::atomic<float> shift { 0.0f };
};
} // namespace vx
