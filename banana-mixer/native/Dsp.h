#pragma once
// Port of mixer/dsp.py and mixer/effects.py (gate, compressor, limiter, 6-band EQ, voice pitch shift).
// No JUCE here, so tests/dsp_test.cpp can build it with a plain compiler.
// Parameters are atomics written by the UI thread; the audio thread reads them once per block.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <complex>
#include <limits>
#include <vector>
#include "rnnoise.h"

namespace vx {

constexpr int kBands = 6;
constexpr int kStrips = 2;
constexpr double kPi = 3.14159265358979323846;

struct BandDef { int kind; double hz; };  // kind: 0 low shelf, 1 peak, 2 high shelf
inline constexpr BandDef kBandDefs[kBands] = { {0, 80.0}, {1, 250.0}, {1, 800.0}, {1, 2500.0}, {1, 6000.0}, {2, 12000.0} };

inline double dbToLin(double db) { return std::pow(10.0, db / 20.0); }

// RBJ cookbook biquad, transposed direct form II (same as scipy sosfilt).
struct Biquad {
    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0, z1 = 0.0, z2 = 0.0;

    void set(int kind, double f0, double gainDb, double fs, double q = 1.0)
    {
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = 2.0 * kPi * f0 / fs;
        const double cw = std::cos(w0), sw = std::sin(w0);
        double b[3], a[3];
        if (kind == 3) {  // high-pass (gain ignored)
            const double al = sw / (2.0 * q);
            b[0] = (1 + cw) / 2; b[1] = -(1 + cw); b[2] = (1 + cw) / 2;
            a[0] = 1 + al; a[1] = -2 * cw; a[2] = 1 - al;
        } else if (kind == 1) {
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
        const double w = 2.0 * kPi * hz / fs;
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
    void setRelease(double relMs) { if (relMs != lastRel) { slow.set(relMs, fs); lastRel = relMs; } }
    double levelDb(double x)
    {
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
    double gain(double x, double thr, double ratio, double makeup)
    {
        const double over = std::max(det.levelDb(x) - thr, 0.0) * (1.0 - 1.0 / ratio);
        return dbToLin(makeup - red.step(over));
    }
};

// 1 while the level is above threshold, smoothed over 5 ms so it never clicks
struct Gate {
    Detector det;
    Pole pole;
    void prepare(double fs) { det.prepare(fs); pole.set(5.0, fs); }
    bool open = false;
    // 6 dB hysteresis: a level hovering at the threshold no longer flutters the gate (crackle)
    double gain(double x, double thr)
    {
        const double lv = det.levelDb(x);
        open = open ? lv > thr - 6.0 : lv > thr;
        return pole.step(open ? 1.0 : 0.0);
    }
};

// Delay-line pitch shifter: two taps sweep a 50 ms window half a period apart, Hann crossfade.
// shortcut: no formant correction, voices sound "chipmunk"/"monster" at large shifts; add PSOLA if that matters.
struct PitchShift {
    std::vector<float> buf;
    int mask = 0, w = 0;
    double window = 2400.0, phase = 0.0;

    void prepare(double fs)
    {
        window = fs * 0.05;
        int size = 1;
        while (size < (int) window + 4) size <<= 1;
        buf.assign((size_t) size, 0.0f);
        mask = size - 1;
        w = 0;
        phase = 0.0;
    }

    double read(double delay) const
    {
        const double p = (double) w - delay;
        const int i = (int) std::floor(p);
        const double f = p - i;
        const float a = buf[(size_t) (i & mask)], b = buf[(size_t) ((i + 1) & mask)];
        return a + (b - a) * f;
    }

    double process(double x, double ratio)
    {
        buf[(size_t) w] = (float) x;
        phase += (1.0 - ratio) / window;
        phase -= std::floor(phase);
        double y = 0.0;
        for (double off : { 0.0, 0.5 }) {
            double p = phase + off;
            p -= std::floor(p);
            y += read(1.0 + p * window) * (0.5 - 0.5 * std::cos(2.0 * kPi * p));
        }
        w = (w + 1) & mask;
        return y;
    }
};

// RNNoise (Xiph, BSD): a small neural network trained to keep speech and drop everything else (fans, keyboard,
// street). Works on 480-sample frames at 48 kHz, so the output lags 10 ms. mix blends with the aligned dry signal.
// shortcut: bypassed when the device does not run at 48 kHz; resample around it if 44.1 kHz devices matter.
struct Denoise {
    static constexpr int N = 480;
    DenoiseState* st = nullptr;
    float in[N] {}, out[N] {}, dry[N] {};
    int pos = 0;
    bool ok = false;

    Denoise() = default;
    Denoise(const Denoise&) = delete;
    Denoise& operator=(const Denoise&) = delete;
    ~Denoise() { if (st) rnnoise_destroy(st); }

    void prepare(double fs)
    {
        ok = std::abs(fs - 48000.0) < 1.0;
        if (ok && st == nullptr) st = rnnoise_create(nullptr);
        ok = ok && st != nullptr;
        pos = 0;
        std::fill(std::begin(out), std::end(out), 0.0f);
        std::fill(std::begin(dry), std::end(dry), 0.0f);
    }

    double process(double x, double mix)
    {
        if (!ok) return x;
        const double y = out[pos] * mix + dry[pos] * (1.0 - mix);
        in[pos] = (float) (x * 32768.0);  // RNNoise works on 16-bit sample values
        dry[pos] = (float) x;             // overwritten only after its delayed copy was read above
        if (++pos == N) {
            pos = 0;
            rnnoise_process_frame(st, out, in);
            for (float& v : out) v *= 1.0f / 32768.0f;
        }
        return y;
    }
};

// One input channel: gate, compressor, EQ, voice, gain. Pan and mixing happen in Mixer.
struct Strip {
    std::atomic<float> gainDb { 0.0f }, pan { 0.0f }, peak { 0.0f };
    std::atomic<bool> mute { false }, holdMute { false }, gateOn { false }, compOn { false }, voiceOn { false };
    std::atomic<float> gateThr { -45.0f }, gateRel { 120.0f };
    std::atomic<float> compThr { -20.0f }, compRatio { 3.0f }, compMakeup { 0.0f };
    std::atomic<float> voiceSemis { 0.0f };
    std::atomic<bool> nrOn { false }, uhq { false };  // antibruit; "UHQ" voice = no noise at all + saturated voice
    std::atomic<float> nrAmount { 1.0f };
    std::array<std::atomic<float>, kBands> eq;
    // Intellipan, VOICE mode: x -1..1 = tone tilt (Lo..Hi), y 0..1 = brightness + echo. PAN mode only moves `pan`.
    std::atomic<bool> ipVoice { false };
    std::atomic<float> ipX { 0.0f }, ipY { 0.0f };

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
        shifter.prepare(f);
        denoise.prepare(f);
        rumble.set(3, 70.0, 0.0, f, 0.707);  // always on: DC, desk thumps and fan hum never reach the mix
        uhqHp.set(0, 200.0, -9.0, f);          // thin the low end before the drive
        uhqPresence.set(1, 2800.0, 6.0, f, 0.9);
        uhqTone.set(2, 9000.0, -10.0, f);       // tame the fizz the clipping makes
        echo.assign((size_t) (f * 0.16), 0.0f);
        echoPos = 0;
        ipCacheX = ipCacheY = std::numeric_limits<double>::quiet_NaN();
        cachedEq.fill(std::numeric_limits<double>::quiet_NaN());
    }

    // Reads every parameter once, so the per-sample loop touches no atomics
    void beginBlock()
    {
        nActive = 0;
        for (int b = 0; b < kBands; ++b) {
            const double db = eq[(size_t) b].load(std::memory_order_relaxed);
            if (db != cachedEq[(size_t) b]) {
                cachedEq[(size_t) b] = db;
                bq[(size_t) b].set(kBandDefs[b].kind, kBandDefs[b].hz, db, fs);
            }
            if (db != 0.0) active[nActive++] = b;  // a 0 dB band is the identity: skip it
        }
        muted = mute.load(std::memory_order_relaxed) || holdMute.load(std::memory_order_relaxed);  // holdMute: the push-to-mute key, never saved
        useUhq = voiceOn.load(std::memory_order_relaxed) && uhq.load(std::memory_order_relaxed);
        useNr = nrOn.load(std::memory_order_relaxed) || useUhq;
        nrMix = useUhq ? 1.0 : std::clamp((double) nrAmount.load(std::memory_order_relaxed), 0.0, 1.0);
        useGate = gateOn.load(std::memory_order_relaxed) || useUhq;
        useComp = compOn.load(std::memory_order_relaxed);
        gThr = gateThr.load(std::memory_order_relaxed);
        if (useUhq && !gateOn.load(std::memory_order_relaxed)) gThr = -50.0;  // UHQ: silence between words
        cThr = compThr.load(std::memory_order_relaxed);
        cRatio = std::max(1.0f, compRatio.load(std::memory_order_relaxed));
        cMakeup = compMakeup.load(std::memory_order_relaxed);
        gate.det.setRelease(gateRel.load(std::memory_order_relaxed));
        comp.det.setRelease(120.0);
        const float semis = voiceSemis.load(std::memory_order_relaxed);
        useVoice = voiceOn.load(std::memory_order_relaxed) && semis != 0.0f;
        ratio = std::pow(2.0, semis / 12.0);
        monsterDrive = useVoice && semis <= -8.0f;  // "Monstre": a bit of grit on top of the drop
        lin = dbToLin(gainDb.load(std::memory_order_relaxed));
        useIp = ipVoice.load(std::memory_order_relaxed);
        if (useIp) {
            const double x = ipX.load(std::memory_order_relaxed), y = ipY.load(std::memory_order_relaxed);
            if (x != ipCacheX || y != ipCacheY) {
                ipCacheX = x;
                ipCacheY = y;
                tiltLo.set(0, 250.0, -x * 7.0, fs);
                tiltHi.set(2, 3500.0, x * 7.0, fs);
                air.set(2, 9000.0, y * 6.0, fs);
            }
            echoMix = y * 0.3;
        }
        const double ang = ((double) pan.load(std::memory_order_relaxed) + 1.0) * kPi / 4.0;
        panL = std::cos(ang);
        panR = std::sin(ang);
    }

    double process(double x)
    {
        if (muted) return 0.0;
        x = rumble.process(x);
        if (useNr) x = denoise.process(x, nrMix);
        if (useGate) x *= gate.gain(x, gThr);
        if (useComp) x *= comp.gain(x, cThr, cRatio, cMakeup);
        for (int k = 0; k < nActive; ++k) x = bq[(size_t) active[k]].process(x);
        if (useVoice) x = shifter.process(x, ratio);
        if (monsterDrive) x = std::tanh(x * 3.0) * 0.6;
        if (useUhq) x = uhqTone.process(std::tanh(uhqPresence.process(uhqHp.process(x)) * 24.0) * 0.55);
        if (useIp) {
            x = air.process(tiltHi.process(tiltLo.process(x)));
            if (echoMix > 0.0 && !echo.empty()) {
                const double d = echo[(size_t) echoPos];
                echo[(size_t) echoPos] = (float) (x + d * 0.35);
                echoPos = (echoPos + 1) % (int) echo.size();
                x += d * echoMix;
            }
        }
        return x * lin;
    }

    double fs = 48000.0, lin = 1.0, panL = std::sqrt(0.5), panR = std::sqrt(0.5), ratio = 1.0;
    double gThr = -45.0, cThr = -20.0, cRatio = 3.0, cMakeup = 0.0;
    bool muted = false, useGate = false, useComp = false, useVoice = false, useIp = false;
    bool useNr = false, useUhq = false, monsterDrive = false;
    double nrMix = 1.0;
    Denoise denoise;
    Biquad rumble, uhqHp, uhqPresence, uhqTone;
    Biquad tiltLo, tiltHi, air;
    double ipCacheX = 0.0, ipCacheY = 0.0, echoMix = 0.0;
    std::vector<float> echo;
    int echoPos = 0;
    std::array<Biquad, kBands> bq;
    std::array<double, kBands> cachedEq;
    std::array<int, kBands> active {};
    int nActive = 0;
    Gate gate;
    Comp comp;
    PitchShift shifter;
};

// Peak limiter: instant attack on the sample peak, 60 ms release, so the output never exceeds the ceiling.
// (The Python version reused the compressor detector, which let ~4 dB through on a sine.)
struct Limiter {
    double rel = 0.0, env = 0.0;
    void prepare(double fs) { rel = std::exp(-1.0 / (fs * 0.06)); env = 0.0; }
    double gain(double peak, double ceilLin)
    {
        env = std::max(peak, env * rel);
        return env > ceilLin ? ceilLin / env : 1.0;
    }
};

// Keeps the highest value written since the UI last read it, so short peaks are never missed
inline void holdPeak(std::atomic<float>& a, float v)
{
    float cur = a.load(std::memory_order_relaxed);
    while (v > cur && !a.compare_exchange_weak(cur, v)) {}
}

// The mix: strips -> pan -> + soundboard -> master gain -> limiter -> output (Discord).
// Monitor (headphones): the output when "S'écouter" is on, else only the soundboard; plus monitor-only sounds.
struct Mixer {
    Strip strips[kStrips];
    Limiter limiter;
    std::atomic<float> masterDb { 0.0f }, ceiling { -1.0f }, masterPeak { 0.0f };
    std::atomic<bool> limiterOn { false }, monitorOn { false };
    // Voice and antibruit act on every input: a stereo mic feeds the same voice into both, and an untreated
    // copy in the second one would cover the effect (the "voice changer does nothing" bug).
    std::atomic<bool> voiceOn { false }, uhq { false }, nrOn { false };
    std::atomic<float> voiceSemis { 0.0f }, nrAmount { 1.0f };

    void prepare(double fs)
    {
        for (auto& s : strips) s.prepare(fs);
        limiter.prepare(fs);
    }

    // in[s] may be null (no such input). board/extra may be null. in[] may alias out (processed per sample).
    void process(const float* const* in, int numIn, float* outL, float* outR, float* monL, float* monR,
                 const float* boardL, const float* boardR, const float* extraL, const float* extraR, int n)
    {
        const double mg = dbToLin(masterDb.load(std::memory_order_relaxed));
        const bool lim = limiterOn.load(std::memory_order_relaxed);
        const bool mon = monitorOn.load(std::memory_order_relaxed);
        const double ceil = dbToLin(ceiling.load(std::memory_order_relaxed));
        for (auto& s : strips) {
            s.voiceOn.store(voiceOn.load(std::memory_order_relaxed), std::memory_order_relaxed);
            s.uhq.store(uhq.load(std::memory_order_relaxed), std::memory_order_relaxed);
            s.voiceSemis.store(voiceSemis.load(std::memory_order_relaxed), std::memory_order_relaxed);
            s.nrOn.store(nrOn.load(std::memory_order_relaxed), std::memory_order_relaxed);
            s.nrAmount.store(nrAmount.load(std::memory_order_relaxed), std::memory_order_relaxed);
            s.beginBlock();
        }

        float stripPk[kStrips] {};
        float mpk = 0.0f;
        for (int i = 0; i < n; ++i) {
            double L = 0.0, R = 0.0;
            for (int s = 0; s < kStrips; ++s) {
                const double x = (s < numIn && in[s] != nullptr) ? (double) in[s][i] : 0.0;
                const double m = strips[s].process(x);
                stripPk[s] = std::max(stripPk[s], (float) std::abs(m));
                L += m * strips[s].panL;
                R += m * strips[s].panR;
            }
            const double bL = boardL ? boardL[i] : 0.0, bR = boardR ? boardR[i] : 0.0;
            L = (L + bL) * mg;
            R = (R + bR) * mg;
            if (lim) {
                const double g = limiter.gain(std::max(std::abs(L), std::abs(R)), ceil);
                L *= g;
                R *= g;
            }
            L = std::clamp(L, -1.0, 1.0);
            R = std::clamp(R, -1.0, 1.0);
            mpk = std::max(mpk, (float) std::max(std::abs(L), std::abs(R)));
            const double xL = extraL ? extraL[i] : 0.0, xR = extraR ? extraR[i] : 0.0;
            const double mL = (mon ? L : bL * mg) + xL, mR = (mon ? R : bR * mg) + xR;
            outL[i] = (float) L;
            outR[i] = (float) R;
            monL[i] = (float) std::clamp(mL, -1.0, 1.0);
            monR[i] = (float) std::clamp(mR, -1.0, 1.0);
        }
        for (int s = 0; s < kStrips; ++s) holdPeak(strips[s].peak, stripPk[s]);
        holdPeak(masterPeak, mpk);
    }
};

} // namespace vx
