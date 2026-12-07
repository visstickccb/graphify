#pragma once
// Port of mixer/dsp.py and mixer/effects.py (gate, compressor, limiter, 6-band EQ). Same formulas, same defaults.
// Parameters are atomics written by the UI thread and read by the audio thread: no locks in the audio path.
#include <juce_core/juce_core.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <complex>
#include <limits>

namespace vx {

constexpr int kBands = 6;
constexpr int kStrips = 2;

struct BandDef { int kind; double hz; };  // kind: 0 low shelf, 1 peak, 2 high shelf
inline constexpr BandDef kBandDefs[kBands] = { {0, 80.0}, {1, 250.0}, {1, 800.0}, {1, 2500.0}, {1, 6000.0}, {2, 12000.0} };

inline double dbToLin(double db) { return std::pow(10.0, db / 20.0); }

// RBJ cookbook biquad, transposed direct form II (same as scipy sosfilt).
struct Biquad {
    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0, z1 = 0.0, z2 = 0.0;

    void set(int kind, double f0, double gainDb, double fs, double q = 1.0)
    {
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = 2.0 * juce::MathConstants<double>::pi * f0 / fs;
        const double cw = std::cos(w0), sw = std::sin(w0);
        double b[3], a[3];
        if (kind == 1) {
            const double al = sw / (2.0 * q);
            b[0] = 1 + al * A; b[1] = -2 * cw; b[2] = 1 - al * A;
            a[0] = 1 + al / A; a[1] = -2 * cw; a[2] = 1 - al / A;
        } else {
            const double al = sw / 2.0 * std::sqrt(2.0);  // shelf slope S = 1
            const double sa = 2.0 * std::sqrt(A) * al;
            if (kind == 0) {
                b[0] = A * ((A + 1) - (A - 1) * cw + sa); b[1] = 2 * A * ((A - 1) - (A + 1) * cw); b[2] = A * ((A + 1) - (A - 1) * cw - sa);
                a[0] = (A + 1) + (A - 1) * cw + sa; a[1] = -2 * ((A - 1) + (A + 1) * cw); a[2] = (A + 1) + (A - 1) * cw - sa;
            } else {
                b[0] = A * ((A + 1) + (A - 1) * cw + sa); b[1] = -2 * A * ((A - 1) + (A + 1) * cw); b[2] = A * ((A + 1) + (A - 1) * cw - sa);
                a[0] = (A + 1) - (A - 1) * cw + sa; a[1] = 2 * ((A - 1) - (A + 1) * cw); a[2] = (A + 1) - (A - 1) * cw - sa;
            }
        }
        b0 = b[0] / a[0]; b1 = b[1] / a[0]; b2 = b[2] / a[0];
        a1 = a[1] / a[0]; a2 = a[2] / a[0];
    }

    double process(double x)
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    // Response in dB at one frequency, for drawing the EQ curve
    double magnitudeDb(double hz, double fs) const
    {
        const double w = 2.0 * juce::MathConstants<double>::pi * hz / fs;
        const std::complex<double> z = std::polar(1.0, -w), z2 = z * z;
        const auto h = (b0 + b1 * z + b2 * z2) / (1.0 + a1 * z + a2 * z2);
        return 20.0 * std::log10(std::abs(h) + 1e-12);
    }
};

// One-pole smoother: y = (1-a)x + a*y, like effects.py _pole
struct Pole {
    double a = 0.0, y = 0.0;
    void set(double ms, double fs) { a = std::exp(-1.0 / (fs * ms / 1000.0)); }
    double step(double x) { y = (1.0 - a) * x + a * y; return y; }
};

// Peak envelope in dB: fast attack (2 ms), slow release
struct Detector {
    double fs = 48000.0, lastRel = -1.0;
    Pole fast, slow;
    void prepare(double f) { fs = f; fast.set(2.0, fs); lastRel = -1.0; }
    double levelDb(double x, double relMs)
    {
        if (relMs != lastRel) { slow.set(relMs, fs); lastRel = relMs; }
        const double r = std::abs(x);
        const double env = std::max(fast.step(r), slow.step(r));
        return 20.0 * std::log10(env + 1e-9);
    }
};

// Gain computer for the compressor and the limiter
struct Comp {
    Detector det;
    Pole red;
    void prepare(double fs) { det.prepare(fs); red.set(10.0, fs); }
    double gain(double x, double thr, double ratio, double makeup, double relMs)
    {
        const double lvl = det.levelDb(x, relMs);
        const double over = std::max(lvl - thr, 0.0) * (1.0 - 1.0 / ratio);
        return dbToLin(makeup - red.step(over));
    }
};

// 1 while the level is above threshold, smoothed over 5 ms so it never clicks
struct Gate {
    Detector det;
    Pole pole;
    void prepare(double fs) { det.prepare(fs); pole.set(5.0, fs); }
    double gain(double x, double thr, double relMs) { return pole.step(det.levelDb(x, relMs) > thr ? 1.0 : 0.0); }
};

// One input channel: gate, compressor, EQ, gain. Pan and mixing happen in Mixer.
struct Strip {
    std::atomic<float> gainDb { 0.0f }, pan { 0.0f }, peak { 0.0f };
    std::atomic<bool> mute { false }, gateOn { false }, compOn { false };
    std::atomic<float> gateThr { -45.0f }, gateRel { 120.0f };
    std::atomic<float> compThr { -20.0f }, compRatio { 3.0f }, compMakeup { 0.0f };
    std::array<std::atomic<float>, kBands> eq;

    Strip()
    {
        for (auto& e : eq) e.store(0.0f);
        cachedEq.fill(std::numeric_limits<double>::quiet_NaN());
    }

    void prepare(double f)
    {
        fs = f;
        gate.prepare(f);
        comp.prepare(f);
        cachedEq.fill(std::numeric_limits<double>::quiet_NaN());
    }

    // Recomputes only the bands whose gain changed since the last block
    void updateEq()
    {
        for (int b = 0; b < kBands; ++b) {
            const double db = eq[(size_t) b].load();
            if (db != cachedEq[(size_t) b]) {
                cachedEq[(size_t) b] = db;
                bq[(size_t) b].set(kBandDefs[b].kind, kBandDefs[b].hz, db, fs);
            }
        }
    }

    double process(double x)
    {
        if (mute.load()) return 0.0;
        if (gateOn.load()) x *= gate.gain(x, gateThr.load(), gateRel.load());
        if (compOn.load()) x *= comp.gain(x, compThr.load(), compRatio.load(), compMakeup.load(), 120.0);
        for (auto& b : bq) x = b.process(x);
        return x * dbToLin(gainDb.load());
    }

    double fs = 48000.0;
    std::array<Biquad, kBands> bq;
    std::array<double, kBands> cachedEq;
    Gate gate;
    Comp comp;
};

// The whole mix: strips -> pan -> master gain -> limiter -> output. Input channel s feeds strip s.
struct Mixer {
    Strip strips[kStrips];
    Comp limiter;
    std::atomic<float> masterDb { 0.0f }, ceiling { -1.0f }, masterPeak { 0.0f };
    std::atomic<bool> limiterOn { false };

    void prepare(double fs)
    {
        for (auto& s : strips) s.prepare(fs);
        limiter.prepare(fs);
    }

    // Processes samples [start, start + n) in place: input channels are read, output channels 0 and 1 written
    void process(juce::AudioBuffer<float>& buf, int start, int n)
    {
        const int inCh = buf.getNumChannels();
        const double mg = dbToLin(masterDb.load());
        const bool lim = limiterOn.load();
        const double ceil = ceiling.load();
        for (auto& s : strips) s.updateEq();

        float stripPk[kStrips] {};
        float mpk = 0.0f;
        for (int i = start; i < start + n; ++i) {
            double L = 0.0, R = 0.0;
            for (int s = 0; s < kStrips; ++s) {
                const double x = s < inCh ? (double) buf.getSample(s, i) : 0.0;
                const double m = strips[s].process(x);
                stripPk[s] = std::max(stripPk[s], (float) std::abs(m));
                const double ang = ((double) strips[s].pan.load() + 1.0) * juce::MathConstants<double>::pi / 4.0;
                L += m * std::cos(ang);
                R += m * std::sin(ang);
            }
            L *= mg;
            R *= mg;
            if (lim) {
                const double g = limiter.gain(std::max(std::abs(L), std::abs(R)), ceil, 20.0, 0.0, 60.0);
                L *= g;
                R *= g;
            }
            L = juce::jlimit(-1.0, 1.0, L);
            R = juce::jlimit(-1.0, 1.0, R);
            mpk = std::max(mpk, (float) std::max(std::abs(L), std::abs(R)));
            buf.setSample(0, i, (float) L);
            buf.setSample(1, i, (float) R);
        }
        for (int s = 0; s < kStrips; ++s) strips[s].peak.store(stripPk[s]);
        masterPeak.store(mpk);
    }
};

} // namespace vx
