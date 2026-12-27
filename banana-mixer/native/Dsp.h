#pragma once
// Port of mixer/dsp.py and mixer/effects.py (gate, compressor, limiter, 6-band EQ, voice pitch shift).
// No JUCE here, so tests/dsp_test.cpp can build it with a plain compiler.
// Parameters are atomics written by the UI thread; the audio thread reads them once per block.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <initializer_list>
#include <limits>
#include <utility>
#include <vector>
#include "rnnoise.h"
#include "Voice.h"

namespace vx {

constexpr int kBands = 6;
constexpr int kStrips = 2;

struct BandDef { int kind; double hz; };  // kind: 0 low shelf, 1 peak, 2 high shelf
inline constexpr BandDef kBandDefs[kBands] = { {0, 80.0}, {1, 250.0}, {1, 800.0}, {1, 2500.0}, {1, 6000.0}, {2, 12000.0} };

inline double dbToLin(double db) { return std::pow(10.0, db / 20.0); }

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

// RNNoise (Xiph, BSD): a small neural network trained to keep speech and drop everything else (fans, keyboard,
// street). Works on 480-sample frames at 48 kHz, and gives back the frame before: 20 ms late. mix blends with the dry signal, as late.
// A microphone at another rate (44.1 or 96 kHz over USB, 16 kHz over Bluetooth) goes to 48 kHz and back around it, 21 to 24 ms in all.
struct Denoise {
    static constexpr int N = 480;
    DenoiseState* st = nullptr;
    float in[N] {}, out[N] {}, dry[2 * N] {};
    int pos = 0;
    bool ok = false, other = false;  // other: not a 48 kHz device

    Denoise() = default;
    Denoise(const Denoise&) = delete;
    Denoise& operator=(const Denoise&) = delete;
    ~Denoise() { if (st) rnnoise_destroy(st); }

    void prepare(double fs)
    {
        other = std::abs(fs - 48000.0) >= 1.0;
        if (st == nullptr) st = rnnoise_create(nullptr);
        ok = st != nullptr && fs >= 8000.0 && fs <= 192000.0;
        pos = 0;
        if (other && ok) {
            step = fs / 48000.0;
            up.design(std::min(1.0, 1.0 / step));
            down.design(std::min(1.0, step));
            // Late enough for the filters and a whole frame, and by a round number of samples: the dry signal lines up exactly
            late = (long long) std::ceil((up.half / step + 2 * N + down.half + 4) * step);
            came = made = 0;
            for (auto* r : { &heard, &clean }) std::fill(r->begin(), r->end(), 0.0f);
        }
        std::fill(std::begin(out), std::end(out), 0.0f);
        std::fill(std::begin(dry), std::end(dry), 0.0f);
    }

    double process(double x, double mix)
    {
        if (!ok) return x;
        if (other) return around(x, mix);
        const double y = out[pos % N] * mix + dry[pos] * (1.0 - mix);
        in[pos % N] = (float) (x * 32768.0);  // RNNoise works on 16-bit sample values
        dry[pos] = (float) x;                 // overwritten only after its delayed copy was read above
        pos = (pos + 1) % (2 * N);
        if (pos % N == 0) {
            rnnoise_process_frame(st, out, in);
            for (float& v : out) v *= 1.0f / 32768.0f;
        }
        return y;
    }

private:
    static constexpr long long kRing = 8192;  // a power of two, more than the delay (4110 at 192 kHz) and the longest filter
    static constexpr long long kMore = 512;   // its start again after its end, so that a filter reads straight ahead
    using Ring = std::array<float, (size_t) (kRing + kMore)>;
    static void put(Ring& r, long long at, float v)
    {
        const auto i = at & (kRing - 1);
        r[(size_t) i] = v;
        if (i < kMore) r[(size_t) (i + kRing)] = v;
    }

    // The value of a sampled sound between two samples: a windowed sine, 64 points long (more when it also has to cut the highs)
    struct Between {
        static constexpr int kPhases = 128;
        int half = 0;
        std::vector<float> w;
        void design(double cut)
        {
            half = 2 * (int) std::ceil(16.0 / cut);
            w.assign((size_t) ((kPhases + 1) * 2 * half), 0.0f);
            for (int p = 0; p <= kPhases; ++p) {
                float* row = &w[(size_t) (p * 2 * half)];
                double sum = 0.0;
                for (int k = 0; k < 2 * half; ++k) {
                    const double t = k - half + 1 - (double) p / kPhases, a = kPi * t * cut * 0.94, u = kPi * t / half;
                    const double v = (std::abs(a) < 1e-9 ? 1.0 : std::sin(a) / a) * (std::abs(t) >= half ? 0.0 : 0.42 + 0.5 * std::cos(u) + 0.08 * std::cos(2.0 * u));
                    row[k] = (float) v;
                    sum += v;
                }
                for (int k = 0; k < 2 * half; ++k) row[k] = (float) (row[k] / sum);
            }
        }
        double at(const Ring& r, double t) const
        {
            const double whole = std::floor(t), p = (t - whole) * kPhases;
            const int i = std::min((int) p, kPhases - 1);
            const float f = (float) (p - i), *a = &w[(size_t) (i * 2 * half)], *b = a + 2 * half, *x = &r[(size_t) (((long long) whole - half + 1) & (kRing - 1))];
            float y[4] {};  // four sums side by side: the compiler does them at once
            for (int k = 0; k < 2 * half; k += 4)
                for (int j = 0; j < 4; ++j) y[j] += x[k + j] * (a[k + j] + f * (b[k + j] - a[k + j]));
            return y[0] + y[1] + y[2] + y[3];
        }
    };

    double around(double x, double mix)
    {
        put(heard, came, (float) x);
        for (double t = (double) made * step; t + up.half < (double) came; t = (double) made * step) {
            in[made % N] = (float) (up.at(heard, t) * 32768.0);
            if (++made % N != 0) continue;
            rnnoise_process_frame(st, out, in);
            for (int i = 0; i < N; ++i) put(clean, made + i, out[i] * (1.0f / 32768.0f));
        }
        const long long then = came++ - late;
        return down.at(clean, (double) then / step + 2 * N) * mix + heard[(size_t) (then & (kRing - 1))] * (1.0 - mix);
    }

    Between up, down;
    Ring heard {}, clean {};
    double step = 1.0;                      // samples of the device for one at 48 kHz
    long long came = 0, made = 0, late = 0;  // samples of the device, samples at 48 kHz, delay in samples of the device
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

// The big equalizer: a level, then 13 bells of 30 dB at most, the way Equalizer APO and Peace do it. What goes over the top is cut flat, which
// is the bass boost sound, or held back (safe)
inline constexpr int kBoost = 13;
inline constexpr float kBoostHz[kBoost] { 10, 21, 42, 83, 166, 333, 577, 1000, 2000, 4000, 8000, 16000, 20000 };
struct Boost {
    std::atomic<bool> on { false }, safe { false };
    std::atomic<float> pre { 0.0f }, peak { 0.0f };  // peak: before the cut, for the screen
    std::array<std::atomic<float>, kBoost> hz, db, q;

    Boost()
    {
        for (size_t b = 0; b < kBoost; ++b) { hz[b].store(kBoostHz[b]); db[b].store(0.0f); q[b].store(1.0f); }
    }
    void like(const Boost& o)
    {
        on.store(o.on.load(std::memory_order_relaxed), std::memory_order_relaxed);
        safe.store(o.safe.load(std::memory_order_relaxed), std::memory_order_relaxed);
        pre.store(o.pre.load(std::memory_order_relaxed), std::memory_order_relaxed);
        for (auto [a, c] : { std::pair { &hz, &o.hz }, { &db, &o.db }, { &q, &o.q } })
            for (size_t b = 0; b < kBoost; ++b) (*a)[b].store((*c)[b].load(std::memory_order_relaxed), std::memory_order_relaxed);
    }
};

// How much to turn a sound up or down so that all of them are as loud: only its loud parts say it (not its silences), and its deep bass counts less, as for the ear
class Loudness {
public:
    explicit Loudness(double fs) : size(std::max(1, (int) (fs * 0.05))), k(1.0 - std::exp(-2.0 * kPi * 120.0 / fs)) {}
    void add(double x)
    {
        peak = std::max(peak, std::abs(x));
        low += (x - low) * k;
        sum += (x - low) * (x - low);
        if (++n == size) { parts.push_back(sum / size); sum = 0.0; n = 0; }
    }
    float gain()
    {
        if (parts.empty() && n > 0) parts.push_back(sum / n);
        auto mean = [this](double above) { double t = 0.0; int c = 0; for (double p : parts) if (p > above) { t += p; ++c; } return c > 0 ? t / c : 0.0; };
        const double loud = mean(mean(1e-5) * 0.1);
        if (loud < 1e-5) return 1.0f;
        const double g = std::clamp(0.2 / std::sqrt(loud), 0.25, 4.0);  // -14 dB, within 12 dB of the file
        return (float) (g > 1.0 ? std::clamp(0.97 / peak, 1.0, g) : g);  // never turned up into distortion
    }

private:
    const int size;
    const double k;
    double low = 0.0, sum = 0.0, peak = 1e-9;
    int n = 0;
    std::vector<double> parts;
};

// One input channel: gate, compressor, EQ, voice, big equalizer, gain. Pan and mixing happen in Mixer.
struct Strip {
    std::atomic<float> gainDb { 0.0f }, pan { 0.0f }, peak { 0.0f };
    std::atomic<bool> mute { false }, holdMute { false }, gateOn { false }, compOn { false }, voiceOn { false };
    std::atomic<float> gateThr { -45.0f }, gateRel { 120.0f };
    std::atomic<float> compThr { -20.0f }, compRatio { 3.0f }, compMakeup { 0.0f };
    std::atomic<float> voiceSemis { 0.0f }, voiceTimbre { 0.0f }, voiceKind { 0.0f };  // voiceKind: place in characters()
    std::atomic<float> voiceKey { 0.0f }, voiceOff { 0.0f };  // the scale of the Autotune (0..11), and how far the music is from A 440
    std::atomic<bool> nrOn { false }, uhq { false };  // antibruit; "UHQ" voice = no noise at all + saturated voice
    std::atomic<float> nrAmount { 1.0f };
    std::array<std::atomic<float>, kBands> eq;
    Boost boost;
    // Intellipan, VOICE mode: x -1..1 = tone tilt (Lo..Hi), y 0..1 = brightness + echo. PAN mode only moves `pan`.
    std::atomic<bool> ipVoice { false };
    std::atomic<float> ipX { 0.0f }, ipY { 0.0f };
    // For the picture of the voice, only while it is on screen (watched): the note that comes in, the one that goes out (Hz, 0: none), how loud
    std::atomic<bool> watched { false };
    std::atomic<float> hzIn { 0.0f }, hzOut { 0.0f }, seen { 0.0f };

    Strip()
    {
        for (auto& e : eq) e.store(0.0f);
        cachedEq.fill(std::numeric_limits<double>::quiet_NaN());
    }

    // The settings of another one, to replay a sentence through the same chain
    void like(const Strip& o)
    {
        for (auto [a, b] : std::initializer_list<std::pair<std::atomic<float>*, const std::atomic<float>*>> {
                 { &gainDb, &o.gainDb }, { &gateThr, &o.gateThr }, { &gateRel, &o.gateRel }, { &compThr, &o.compThr }, { &compRatio, &o.compRatio }, { &compMakeup, &o.compMakeup },
                 { &voiceSemis, &o.voiceSemis }, { &voiceTimbre, &o.voiceTimbre }, { &voiceKind, &o.voiceKind }, { &voiceKey, &o.voiceKey }, { &voiceOff, &o.voiceOff }, { &nrAmount, &o.nrAmount }, { &ipX, &o.ipX }, { &ipY, &o.ipY } })
            a->store(b->load());
        for (auto [a, b] : std::initializer_list<std::pair<std::atomic<bool>*, const std::atomic<bool>*>> {
                 { &gateOn, &o.gateOn }, { &compOn, &o.compOn }, { &voiceOn, &o.voiceOn }, { &nrOn, &o.nrOn }, { &uhq, &o.uhq }, { &ipVoice, &o.ipVoice } })
            a->store(b->load());
        for (int i = 0; i < kBands; ++i) eq[(size_t) i].store(o.eq[(size_t) i].load());
        boost.like(o.boost);
    }

    void prepare(double f)
    {
        fs = f;
        gate.prepare(f);
        comp.prepare(f);
        voice.prepare(f);
        denoise.prepare(f);
        rumble.set(3, 70.0, 0.0, f, 0.707);  // always on: DC, desk thumps and fan hum never reach the mix
        useBoost = false;
        boostLimit.prepare(f);
        for (auto& c : boostSet) c.fill(std::numeric_limits<float>::quiet_NaN());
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
        const int kind = (int) voiceKind.load(std::memory_order_relaxed);
        const float semis = voiceSemis.load(std::memory_order_relaxed), timbre = voiceTimbre.load(std::memory_order_relaxed);
        useVoice = voiceOn.load(std::memory_order_relaxed) && (kind != 0 || semis != 0.0f || timbre != 0.0f);
        if (useVoice) voice.set(kind, semis, timbre, (int) voiceKey.load(std::memory_order_relaxed), voiceOff.load(std::memory_order_relaxed));
        else voice.rest();
        look = watched.load(std::memory_order_relaxed);
        if (look) {
            const bool moves = voice.moves();
            const double T = voice.shifter.tracker.period;
            hzIn.store((float) (moves ? voice.shifter.hzIn : T > 0.0 ? fs / T : 0.0), std::memory_order_relaxed);
            hzOut.store(moves ? (float) voice.shifter.hzOut : hzIn.load(std::memory_order_relaxed), std::memory_order_relaxed);
        }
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
        const bool was = std::exchange(useBoost, boost.on.load(std::memory_order_relaxed));
        if (useBoost != was) rumble.set(3, useBoost ? 20.0 : 70.0, 0.0, fs, 0.707);  // the lows are what it is for
        if (useBoost) {
            holdPeak(boost.peak, std::exchange(boostTop, 0.0f));
            boostLin = dbToLin(boost.pre.load(std::memory_order_relaxed));
            boostSafe = boost.safe.load(std::memory_order_relaxed);
            nBoost = 0;
            for (size_t b = 0; b < kBoost; ++b) {
                const std::array<float, 3> now { boost.hz[b].load(std::memory_order_relaxed), boost.db[b].load(std::memory_order_relaxed), boost.q[b].load(std::memory_order_relaxed) };
                if (now != boostSet[b]) boostBq[b].set(1, now[0], now[1], fs, now[2]);
                boostSet[b] = now;
                if (now[1] == 0.0f || !was) boostBq[b].z1 = boostBq[b].z2 = 0.0;
                if (now[1] != 0.0f) boostActive[(size_t) nBoost++] = b;
            }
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
        if (look && !voice.moves()) voice.shifter.tracker.push(x);
        if (useVoice) x = voice.process(x);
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
        if (useBoost) {
            x *= boostLin;
            for (int k = 0; k < nBoost; ++k) x = boostBq[boostActive[(size_t) k]].process(x);
            const double top = std::abs(x);
            boostTop = std::max(boostTop, (float) top);
            x = boostSafe ? x * boostLimit.gain(top, 0.89) : std::clamp(x, -1.0, 1.0);
        }
        return x * lin;
    }

    double fs = 48000.0, lin = 1.0, panL = std::sqrt(0.5), panR = std::sqrt(0.5);
    double gThr = -45.0, cThr = -20.0, cRatio = 3.0, cMakeup = 0.0;
    bool muted = false, useGate = false, useComp = false, useVoice = false, useIp = false;
    bool useNr = false, useUhq = false, look = false;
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
    bool useBoost = false, boostSafe = false;
    double boostLin = 1.0;
    float boostTop = 0.0f;
    std::array<Biquad, kBoost> boostBq;
    std::array<std::array<float, 3>, kBoost> boostSet;  // what boostBq was made for
    std::array<size_t, kBoost> boostActive {};
    int nBoost = 0;
    Limiter boostLimit;
    Gate gate;
    Comp comp;
    Voice voice;
};

// The mix: strips -> pan -> + soundboard -> master gain -> limiter -> output (Discord).
// Monitor (headphones): the output when "S'écouter" is on, else only the soundboard; plus monitor-only sounds.
// The microphone as it comes in, as loud as an untouched mixer gives it. in[s] may be null, in[] may alias out
inline void bareMic(const float* const* in, int numIn, float* outL, float* outR, int n)
{
    for (int i = 0; i < n; ++i) {
        float x = 0.0f;
        for (int s = 0; s < numIn; ++s)
            if (in[s] != nullptr) x += in[s][i];
        outL[i] = outR[i] = std::clamp(x * 0.70710678f, -1.0f, 1.0f);
    }
}

struct Mixer {
    Strip strips[kStrips];
    Limiter limiter;
    std::atomic<float> masterDb { 0.0f }, ceiling { -1.0f }, masterPeak { 0.0f };
    std::atomic<bool> limiterOn { false }, monitorOn { false };
    // Voice and antibruit act on every input: a stereo mic feeds the same voice into both, and an untreated
    // copy in the second one would cover the effect (the "voice changer does nothing" bug).
    std::atomic<bool> voiceOn { false }, uhq { false }, nrOn { false };
    Boost boost;                             // same reason
    std::atomic<float> musicDb { -12.0f };   // another program's music, for Discord only
    std::atomic<bool> musicDuck { true };    // a quarter of it while someone talks
    std::atomic<float> voiceSemis { 0.0f }, voiceTimbre { 0.0f }, voiceKind { 0.0f }, nrAmount { 1.0f };
    std::atomic<float> voiceKey { 0.0f }, voiceOff { 0.0f };  // see Strip

    void prepare(double fs)
    {
        for (auto& s : strips) s.prepare(fs);
        limiter.prepare(fs);
        talk = 0.0;
        duck = 1.0;
        talkRel = std::exp(-1.0 / (fs * 0.25));
        duckDown = 1.0 - std::exp(-1.0 / (fs * 0.05));
        duckUp = 1.0 - std::exp(-1.0 / (fs * 0.45));
    }

    // in[s] may be null (no such input). board/extra may be null. in[] may alias out (processed per sample).
    void process(const float* const* in, int numIn, float* outL, float* outR, float* monL, float* monR,
                 const float* boardL, const float* boardR, const float* extraL, const float* extraR, int n, const float* musicL = nullptr, const float* musicR = nullptr)
    {
        const double mg = dbToLin(masterDb.load(std::memory_order_relaxed));
        const bool own = limiterOn.load(std::memory_order_relaxed);
        const bool lim = own || (boost.on.load(std::memory_order_relaxed) && boost.safe.load(std::memory_order_relaxed));  // both inputs add up after their own
        const bool mon = monitorOn.load(std::memory_order_relaxed);
        const double ceil = own ? dbToLin(ceiling.load(std::memory_order_relaxed)) : 0.89;
        const double mus = dbToLin(musicDb.load(std::memory_order_relaxed)), ducked = musicDuck.load(std::memory_order_relaxed) ? 0.25 : 1.0;
        for (auto& s : strips) {
            s.voiceOn.store(voiceOn.load(std::memory_order_relaxed), std::memory_order_relaxed);
            s.uhq.store(uhq.load(std::memory_order_relaxed), std::memory_order_relaxed);
            s.voiceSemis.store(voiceSemis.load(std::memory_order_relaxed), std::memory_order_relaxed);
            s.voiceTimbre.store(voiceTimbre.load(std::memory_order_relaxed), std::memory_order_relaxed);
            s.voiceKind.store(voiceKind.load(std::memory_order_relaxed), std::memory_order_relaxed);
            s.voiceKey.store(voiceKey.load(std::memory_order_relaxed), std::memory_order_relaxed);
            s.voiceOff.store(voiceOff.load(std::memory_order_relaxed), std::memory_order_relaxed);
            s.nrOn.store(nrOn.load(std::memory_order_relaxed), std::memory_order_relaxed);
            s.nrAmount.store(nrAmount.load(std::memory_order_relaxed), std::memory_order_relaxed);
            if (boost.on.load(std::memory_order_relaxed)) s.boost.like(boost);
            else s.boost.on.store(false, std::memory_order_relaxed);
            s.beginBlock();
        }

        float stripPk[kStrips] {};
        float mpk = 0.0f;
        for (int i = 0; i < n; ++i) {
            double L = 0.0, R = 0.0, said = 0.0;
            for (int s = 0; s < kStrips; ++s) {
                const double x = (s < numIn && in[s] != nullptr) ? (double) in[s][i] : 0.0;
                const double m = strips[s].process(x);
                stripPk[s] = std::max(stripPk[s], (float) std::abs(m));
                said = std::max(said, std::abs(m));
                L += m * strips[s].panL;
                R += m * strips[s].panR;
            }
            const double bL = boardL ? boardL[i] : 0.0, bR = boardR ? boardR[i] : 0.0;
            L = (L + bL) * mg;
            R = (R + bR) * mg;
            double sL = L, sR = R;  // what leaves for Discord: the music on top
            if (musicL != nullptr) {
                talk = std::max(said, talk * talkRel);
                const double to = talk > 0.03 ? ducked : 1.0;
                duck += (to - duck) * (to < duck ? duckDown : duckUp);
                sL += musicL[i] * mus * duck;
                sR += musicR[i] * mus * duck;
            }
            if (lim) {
                const double g = limiter.gain(std::max(std::abs(sL), std::abs(sR)), ceil);
                L *= g;
                R *= g;
                sL *= g;
                sR *= g;
            }
            L = std::clamp(L, -1.0, 1.0);
            R = std::clamp(R, -1.0, 1.0);
            sL = std::clamp(sL, -1.0, 1.0);
            sR = std::clamp(sR, -1.0, 1.0);
            mpk = std::max(mpk, (float) std::max(std::abs(sL), std::abs(sR)));
            const double xL = extraL ? extraL[i] : 0.0, xR = extraR ? extraR[i] : 0.0;
            const double mL = (mon ? L : bL * mg) + xL, mR = (mon ? R : bR * mg) + xR;
            outL[i] = (float) sL;
            outR[i] = (float) sR;
            monL[i] = (float) std::clamp(mL, -1.0, 1.0);
            monR[i] = (float) std::clamp(mR, -1.0, 1.0);
        }
        for (int s = 0; s < kStrips; ++s) {
            holdPeak(strips[s].peak, stripPk[s]);
            holdPeak(strips[s].seen, stripPk[s]);
        }
        holdPeak(masterPeak, mpk);
    }

private:
    double talk = 0.0, duck = 1.0, talkRel = 0.0, duckDown = 0.0, duckUp = 0.0;
};

} // namespace vx
