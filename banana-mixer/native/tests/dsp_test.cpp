// Self-check for Dsp.h, no JUCE needed. RNNoise v0.1.1 (VLAs patched as in CMakeLists.txt) built into R:
//   gcc -c -O2 -IR/include R/src/*.c && g++ -std=c++17 -O2 -I.. -IR/include dsp_test.cpp *.o -lm && ./a.out
#include "../Apo.h"
#include "../Balance.h"
#include "../Dsp.h"
#include "../Magic.h"
#include "../Qr.h"
#include "../Tube.h"
#include <cassert>
#include <cstdio>
#include <memory>
#include <vector>

static const double FS = 48000.0;

// A sung "a": pulses at the pitch of the voice, in a mouth that rings at 700, 1200 and 2600 Hz
static std::vector<float> sung(double hz, double seconds = 1.5)
{
    vx::Biquad mouth[3];
    mouth[0].set(1, 700.0, 24.0, FS, 5.0);
    mouth[1].set(1, 1200.0, 20.0, FS, 6.0);
    mouth[2].set(1, 2600.0, 18.0, FS, 7.0);
    std::vector<float> x((size_t) (FS * seconds));
    double phase = 0.0;
    for (float& v : x) {
        phase += hz / FS;
        double p = 0.0;
        if (phase >= 1.0) { phase -= 1.0; p = 0.4; }
        for (auto& m : mouth) p = m.process(p);
        v = (float) p;
    }
    return x;
}

static std::vector<float> through(std::vector<float> x, const char* who, double semis, double timbre)
{
    vx::Voice v;
    v.prepare(FS);
    for (size_t i = 0; i < x.size(); ++i) {
        if (i % 480 == 0) v.set(vx::characterOf(who), semis, timbre);
        x[i] = (float) v.process(x[i]);
    }
    return x;
}

// The pitch (the lag where the sound repeats best) over the last 200 ms
static double pitchOf(const std::vector<float>& x)
{
    const int n = 9600, from = (int) x.size() - n;
    std::vector<double> alike(1300);
    double top = 0.0;
    for (int lag = 60; lag < 1300; ++lag) {
        double s = 0.0, a = 1e-12, b = 1e-12;
        for (int i = 0; i < n - 1300; ++i) { const double p = x[from + i], q = x[from + i + lag]; s += p * q; a += p * p; b += q * q; }
        top = std::max(top, alike[lag] = s / std::sqrt(a * b));
    }
    int lag = 60;
    while (alike[lag] <= top * 0.88) ++lag;
    return FS / (double) (std::max_element(alike.begin() + lag, alike.begin() + std::min(1300, lag * 5 / 4)) - alike.begin());
}

// Where the weight of the sound lies, whatever the note: the size of the mouth
static double mouthOf(const std::vector<float>& x)
{
    double sum = 0.0, weight = 0.0;
    for (double hz = 200.0; hz < 5000.0; hz *= 1.12) {
        vx::Biquad low, high;
        low.set(3, hz / 1.06, 0.0, FS, 1.2);
        high.set(4, hz * 1.06, 0.0, FS, 1.2);
        double e = 0.0;
        for (size_t i = x.size() / 2; i < x.size(); ++i) { const double y = high.process(low.process(x[i])); e += y * y; }
        sum += std::log2(hz) * e;
        weight += e;
    }
    return std::pow(2.0, sum / weight);
}

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);  // everything printed is seen when an assert stops the run
    // The voice changer: the note moves as asked and the mouth stays, or the other way round; nothing ever rings out of hand
    {
        const auto man = sung(110.0), woman = sung(220.0);
        for (double semis : { -12.0, -5.0, 4.0, 8.0, 12.0 })
            for (const auto* x : { &man, &woman }) {
                const auto y = through(*x, "normal", semis, 0.0);
                const double off = 12.0 * std::log2(pitchOf(y) / pitchOf(*x)) - semis;
                std::printf("pitch %+5.1f from %.0f Hz: off by %+.2f, mouth %.0f -> %.0f Hz\n", semis, pitchOf(*x), off, mouthOf(*x), mouthOf(y));
                assert(std::abs(off) < 0.3);
            }
        const auto still = through(man, "normal", 7.0, 0.0), big = through(man, "normal", 0.0, -5.0);
        std::printf("timbre -5: pitch %.1f, mouth %.0f -> %.0f Hz; pitch +7: mouth %.0f Hz\n", pitchOf(big), mouthOf(man), mouthOf(big), mouthOf(still));
        assert(std::abs(mouthOf(still) / mouthOf(man) - 1.0) < 0.15);
        assert(std::abs(pitchOf(big) / 110.0 - 1.0) < 0.02 && mouthOf(big) < mouthOf(man) * 0.92);
        std::printf("tuned: 225 Hz -> %.1f, 250 Hz -> %.1f\n", pitchOf(through(sung(225.0), "autotune", 0.0, 0.0)), pitchOf(through(sung(250.0), "autotune", 0.0, 0.0)));
        assert(std::abs(pitchOf(through(man, "robot", 0.0, 0.0)) - 110.0) < 2.0 && std::abs(pitchOf(through(sung(140.0), "robot", 0.0, 0.0)) - 110.0) < 2.0);
        assert(std::abs(pitchOf(through(sung(225.0), "autotune", 0.0, 0.0)) - 220.0) < 1.5);  // A3
        {   // the same voice in the scale of a song: 250 Hz is B in C major, and B flat or C in E flat major; and on instruments 30 cents higher
            auto inKey = [](double hz, int key, double off) { vx::Strip s; s.prepare(FS); s.voiceOn = true; s.voiceKind = (float) vx::characterOf("autotune"); s.voiceKey = (float) key; s.voiceOff = (float) off; s.beginBlock();
                auto x = sung(hz); for (auto& v : x) v = (float) s.process(v); return pitchOf(x); };
            const double c = inKey(250.0, 0, 0.0), flat = inKey(240.0, 3, 0.0), high = inKey(225.0, 0, 0.3);
            std::printf("in C: 250 -> %.1f, in E flat: 240 -> %.1f, 30 cents up: 225 -> %.1f\n", c, flat, high);
            assert(std::abs(c - 246.9) < 1.5 && std::abs(flat - 233.1) < 1.5 && std::abs(high - 223.8) < 1.5);
        }
        auto quiet = man;
        quiet.resize(quiet.size() + 48000 * 7, 0.0f);
        for (const auto& c : vx::characters()) {
            const auto y = through(quiet, c.id, c.semis, c.timbre);
            float top = 0.0f, tail = 0.0f;
            for (size_t i = 0; i < y.size(); ++i) { assert(std::isfinite(y[i])); (i < man.size() ? top : tail) = std::max(i < man.size() ? top : tail, std::abs(y[i])); if (i == y.size() - 4800) tail = 0.0f; }
            if (!(top > 0.01f && top < 1.6f && tail < 0.002f)) std::printf("%s: top %.3f, tail %.5f\n", c.id, top, tail);
            assert(top > 0.01f && top < 1.6f && tail < 0.002f);  // heard, never huge, and silent again after the last echo
        }
    }

    vx::Mixer m;
    m.prepare(FS);
    const int n = 4800;
    std::vector<float> in(n), outL(n), outR(n), monL(n), monR(n);
    for (int i = 0; i < n; ++i) in[i] = (float) (0.5 * std::sin(2 * vx::kPi * 1000.0 * i / FS));
    const float* ins[1] = { in.data() };

    // 0 dB EQ, centre pan: each side is 0.5 * sqrt(1/2)
    m.process(ins, 1, outL.data(), outR.data(), monL.data(), monR.data(), nullptr, nullptr, nullptr, nullptr, n);
    float pk = 0;
    for (int i = 960; i < n; ++i) pk = std::max(pk, std::abs(outL[i]));  // after the rumble filter's 20 ms start-up
    std::printf("centre pan peak %.4f (expect 0.3536)\n", pk);
    assert(std::abs(pk - 0.3536f) < 0.002f);
    // Monitor is silent while "S'écouter" is off and nothing plays on the soundboard
    for (float v : monL) assert(v == 0.0f);

    // Limiter at -6 dB with +12 dB master: output must settle under the ceiling
    m.masterDb = 12.0f; m.limiterOn = true; m.ceiling = -6.0f; m.monitorOn = true;
    for (int rep = 0; rep < 5; ++rep)
        m.process(ins, 1, outL.data(), outR.data(), monL.data(), monR.data(), nullptr, nullptr, nullptr, nullptr, n);
    pk = 0;
    for (int i = n / 2; i < n; ++i) pk = std::max(pk, std::abs(outL[i]));
    std::printf("limited peak %.3f (ceiling %.3f)\n", pk, vx::dbToLin(-6.0));
    std::fflush(stdout);
    assert(pk <= vx::dbToLin(-6.0) + 1e-6);
    assert(monL[n - 1] == outL[n - 1]);  // monitor follows the output when on

    // The magic setting: a weak microphone with a hiss comes out loud and clean, a silent one is refused
    {
        std::vector<float> mic(48000 * 9);
        unsigned seed = 7;
        for (size_t i = 0; i < mic.size(); ++i) {
            seed = seed * 1664525u + 1013904223u;
            mic[i] = (float) (((seed >> 8) / 8388608.0 - 1.0) * 0.0012);  // -63 dB
        }
        assert(!vx::tune(mic, FS, 3.0, vx::Strip(), true, false).heard);
        const auto words = sung(130.0, 6.0);
        for (size_t i = 0; i < words.size() && i + 144000 < mic.size(); ++i) if (i % 48000 < 28800) mic[i + 144000] += words[i] * 0.3f;
        const auto t = vx::tune(mic, FS, 3.0, vx::Strip(), true, false);
        std::printf("magic: voice %.1f -> %.1f dB, noise %.0f -> %.0f dB below, gate at %.0f\n", t.before, t.after, t.noiseBefore, t.noiseAfter, t.gateThr);
        assert(t.heard && t.nr && t.gate && t.comp && !t.weak && std::abs(t.after + 19.0) < 1.5 && t.noiseAfter > t.noiseBefore + 10.0);
    }

    // Music goes to Discord and never to the headphones, which already have it; four times lower while someone talks
    {
        auto x = std::make_unique<vx::Mixer>();
        x->prepare(FS);
        x->musicDb = 0.0f;
        std::vector<float> music(n), quiet(n, 0.0f);
        for (int i = 0; i < n; ++i) { music[i] = (float) (0.2 * std::sin(2 * vx::kPi * 3000.0 * i / FS)); }
        const float* none[1] = { quiet.data() };
        const float* talks[1] = { in.data() };
        auto tone = [&] { double s = 0.0, c = 0.0; for (int i = 0; i < n; ++i) { s += outL[i] * std::sin(2 * vx::kPi * 3000.0 * i / FS); c += outL[i] * std::cos(2 * vx::kPi * 3000.0 * i / FS); } return 2.0 * std::sqrt(s * s + c * c) / n; };
        for (int r = 0; r < 10; ++r) x->process(none, 1, outL.data(), outR.data(), monL.data(), monR.data(), nullptr, nullptr, nullptr, nullptr, n, music.data(), music.data());
        const double alone = tone();
        for (float v : monL) assert(v == 0.0f);
        for (int r = 0; r < 10; ++r) x->process(talks, 1, outL.data(), outR.data(), monL.data(), monR.data(), nullptr, nullptr, nullptr, nullptr, n, music.data(), music.data());
        const double under = tone();
        for (int r = 0; r < 30; ++r) x->process(none, 1, outL.data(), outR.data(), monL.data(), monR.data(), nullptr, nullptr, nullptr, nullptr, n, music.data(), music.data());
        std::printf("music: %.3f alone, %.3f under the voice, %.3f after\n", alone, under, tone());
        assert(std::abs(alone - 0.2) < 0.005 && std::abs(under - 0.05) < 0.01 && std::abs(tone() - 0.2) < 0.01);
    }

    // Muted strip gives silence
    m.strips[0].mute = true;
    m.process(ins, 1, outL.data(), outR.data(), monL.data(), monR.data(), nullptr, nullptr, nullptr, nullptr, n);
    for (float v : outL) assert(v == 0.0f);

    // Push-to-mute key: silence while held, voice back on release, without touching the Muet button
    m.strips[0].mute = false;
    m.strips[0].holdMute = true;
    m.process(ins, 1, outL.data(), outR.data(), monL.data(), monR.data(), nullptr, nullptr, nullptr, nullptr, n);
    for (float v : outL) assert(v == 0.0f);
    m.strips[0].holdMute = false;
    for (int rep = 0; rep < 5; ++rep)
        m.process(ins, 1, outL.data(), outR.data(), monL.data(), monR.data(), nullptr, nullptr, nullptr, nullptr, n);
    pk = 0;
    for (float v : outL) pk = std::max(pk, std::abs(v));
    assert(pk > 0.0f);

    // Intellipan VOICE: Hi side boosts a 6 kHz tone, Lo side cuts it; top adds an echo tail after the input stops
    auto ipPeak = [&](float x, float y, double hz, bool silenceAfter) {
        vx::Strip s;
        s.prepare(FS);
        s.ipVoice = true; s.ipX = x; s.ipY = y;
        s.beginBlock();
        double p = 0;
        for (int i = 0; i < 24000; ++i) {
            const double in = silenceAfter && i >= 4800 ? 0.0 : 0.5 * std::sin(2 * vx::kPi * hz * i / FS);
            const double o = s.process(in);
            if (i >= (silenceAfter ? 4800 + 7680 : 12000)) p = std::max(p, std::abs(o));
        }
        return p;
    };
    const double hi = ipPeak(1.0f, 0.0f, 6000.0, false), lo = ipPeak(-1.0f, 0.0f, 6000.0, false);
    std::printf("intellipan 6 kHz: Hi %.3f  Lo %.3f\n", hi, lo);
    assert(hi > 0.5 * 1.8 && lo < 0.5 * 0.6);
    const double tail = ipPeak(0.0f, 1.0f, 440.0, true), dry = ipPeak(0.0f, 0.0f, 440.0, true);
    std::printf("intellipan echo tail %.3f (dry %.3f)\n", tail, dry);
    assert(tail > 0.05 && dry < 1e-3);
    // Antibruit (RNNoise): steady white noise is mostly removed after the network settles
    {
        vx::Strip s;
        s.prepare(FS);
        s.nrOn = true;
        s.beginBlock();
        unsigned seed = 1;
        double inE = 0, outE = 0;
        for (int i = 0; i < 48000 * 4; ++i) {
            seed = seed * 1664525u + 1013904223u;
            const double nz = 0.05 * (((seed >> 8) & 0xffff) / 32768.0 - 1.0);
            const double y = s.process(nz);
            if (i >= 48000 * 3) { inE += nz * nz; outE += y * y; }
        }
        std::printf("antibruit: noise %.1f dB lower\n", 10 * std::log10(inE / (outE + 1e-12)));
        assert(outE < inE * 0.1);
    }
    // The same at the rate of any microphone: the noise goes, the voice stays, and the cleaned and the dry one arrive together (or a mix of both sounds metallic)
    for (double fs : { 48000.0, 44100.0, 96000.0, 192000.0, 32000.0, 16000.0 }) {
        const int n = (int) (fs * 3);
        std::vector<double> voice((size_t) n), y((size_t) n);
        double late[2] {}, alike[2] {}, left = 0.0, came = 0.0;
        for (int dry = 0; dry < 2; ++dry) {
            vx::Denoise d;
            d.prepare(fs);
            unsigned seed = 1;
            double turn = 0.0;
            for (int i = 0; i < n; ++i) {
                const double t = i / fs, f = 130.0 + 20.0 * std::sin(2 * vx::kPi * 2.3 * t), loud = std::max(0.0, std::sin(2 * vx::kPi * 1.7 * t));
                turn += f / fs;
                double v = 0.0;
                for (int h = 1; h < 20; ++h) v += std::sin(2 * vx::kPi * h * turn) / h;
                voice[(size_t) i] = 0.12 * v * loud;
                seed = seed * 1664525u + 1013904223u;
                const double nz = 0.004 * (((seed >> 8) & 0xffff) / 32768.0 - 1.0);
                y[(size_t) i] = d.process(voice[(size_t) i] + nz, dry == 1 ? 0.0 : 1.0);
                const double said = std::fmod(1.7 * (t - 0.022), 1.0);
                if (dry == 0 && i > n / 2 && said > 0.8 && said < 0.95) { left += y[(size_t) i] * y[(size_t) i]; came += nz * nz; }  // between two words
            }
            for (int lag = 0; lag < (int) (fs * 0.03); ++lag) {
                double s = 0.0, a = 0.0, b = 0.0;
                for (int i = n / 2; i < n; i += 3) { const double v = voice[(size_t) (i - lag)]; s += v * y[(size_t) i]; a += v * v; b += y[(size_t) i] * y[(size_t) i]; }
                if (const double c = s / std::sqrt(a * b); c > alike[dry]) { alike[dry] = c; late[dry] = lag / fs * 1000.0; }
            }
        }
        std::printf("antibruit at %6.0f Hz: noise %.1f dB lower, voice alike %.3f, %.2f ms late (dry %.2f, alike %.4f)\n", fs, 10 * std::log10(came / (left + 1e-12)), alike[0], late[0], late[1], alike[1]);
        assert(left < came * 0.1 && alike[0] > 0.97 && alike[1] > 0.998 && std::abs(late[0] - late[1]) < 0.1 && late[0] < 25.0);
    }
    // UHQ: quiet noise is gated to silence, loud voice is clipped hard but never past 0.6
    {
        vx::Strip s;
        s.prepare(FS);
        s.voiceOn = true;
        s.uhq = true;
        s.beginBlock();
        double pkQuiet = 0, pkLoud = 0;
        unsigned seed = 7;
        for (int i = 0; i < 48000 * 2; ++i) {
            seed = seed * 1664525u + 1013904223u;
            const double nz = 0.0005 * (((seed >> 8) & 0xffff) / 32768.0 - 1.0);
            const double y = s.process(nz);
            if (i > 48000) pkQuiet = std::max(pkQuiet, std::abs(y));
        }
        for (int i = 0; i < 48000; ++i) pkLoud = std::max(pkLoud, std::abs(s.process(0.9 * std::sin(2 * vx::kPi * 300.0 * i / FS))));
        std::printf("uhq: quiet peak %.5f, loud peak %.3f\n", pkQuiet, pkLoud);
        std::fflush(stdout);
        assert(pkQuiet < 0.002 && pkLoud <= 0.6);  // tanh caps at 0.55, the tone shelf adds a little overshoot
    }
    // Rumble filter: DC offset is removed, a 1 kHz voice tone passes untouched
    {
        vx::Strip s;
        s.prepare(FS);
        s.beginBlock();
        double dc = 0, pk = 0;
        for (int i = 0; i < 48000; ++i) dc = s.process(0.3);
        for (int i = 0; i < 48000; ++i) {
            const double y = s.process(0.5 * std::sin(2 * vx::kPi * 1000.0 * i / FS));
            if (i > 960) pk = std::max(pk, std::abs(y));
        }
        std::printf("rumble: dc left %.5f, 1 kHz peak %.3f\n", dc, pk);
        std::fflush(stdout);
        assert(std::abs(dc) < 1e-3 && pk > 0.49 && pk < 0.51);
    }
    // The locked app: the bare microphone, as loud as through an untouched mixer, in place, and still muted when it was
    {
        auto m = std::make_unique<vx::Mixer>();
        m->prepare(FS);
        const int n = 48000;
        std::vector<float> a((size_t) n), b((size_t) n), L((size_t) n), R((size_t) n), mL((size_t) n), mR((size_t) n);
        for (int i = 0; i < n; ++i) a[(size_t) i] = b[(size_t) i] = (float) (0.3 * std::sin(2 * vx::kPi * 1000.0 * i / FS));
        const float* in[2] { a.data(), b.data() };
        m->process(in, 2, L.data(), R.data(), mL.data(), mR.data(), nullptr, nullptr, nullptr, nullptr, n);
        vx::bareMic(in, 2, a.data(), b.data(), n);
        float mixed = 0, bare = 0;
        for (int i = 4800; i < n; ++i) { mixed = std::max(mixed, std::abs(L[(size_t) i])); bare = std::max(bare, std::abs(a[(size_t) i])); }
        std::printf("bare microphone: %.3f, through the mixer %.3f\n", bare, mixed);
        assert(std::abs(bare - mixed) < 0.01f && a == b);
        const float* none[2] { nullptr, nullptr };
        vx::bareMic(none, 2, a.data(), b.data(), n);
        assert(*std::max_element(a.begin(), a.end()) == 0.0f);
    }
    // The big equalizer, with a real setting from Peace: the numbers below come from the same bells worked out with scipy
    {
        const float dbs[vx::kBoost] { 25.4f, 17.4f, 13.7f, 4.5f, -0.6f, -2.1f, -3.6f, -3.6f, -0.6f, 4.9f, 12.2f, 17.8f, 26.7f };
        auto m = std::make_unique<vx::Mixer>();
        m->boost.pre = 12.8f;
        for (size_t b = 0; b < vx::kBoost; ++b) m->boost.db[b] = dbs[b];
        const int n = 480;
        std::vector<float> a((size_t) n), L((size_t) n), R((size_t) n), mL((size_t) n), mR((size_t) n), all;
        int both = 1;
        auto hear = [&](double hz, double loud, bool on, bool safe, double fs = FS) {  // one second of a note, the end of what leaves
            m->boost.on = on; m->boost.safe = safe;
            m->prepare(fs);
            all.clear();
            const float* in[2] { a.data(), a.data() };
            for (int i = 0; i < (int) fs; i += n) {
                for (int k = 0; k < n; ++k) a[(size_t) k] = (float) (loud * std::sin(2 * vx::kPi * hz * (i + k) / fs));
                m->process(in, both, L.data(), R.data(), mL.data(), mR.data(), nullptr, nullptr, nullptr, nullptr, n);
                if (i > fs * 0.7) all.insert(all.end(), L.begin(), L.end());
            }
            float top = 0.0f;
            for (float v : all) { assert(std::isfinite(v)); top = std::max(top, std::abs(v)); }
            return top / 0.70710678;
        };
        for (auto [hz, db] : { std::pair { 60.0, 29.46 }, { 100.0, 21.45 }, { 300.0, 10.03 }, { 1000.0, 7.90 }, { 3000.0, 18.05 }, { 8000.0, 31.20 }, { 14000.0, 35.06 } }) {
            hear(hz, 1e-4, true, false);
            double e = 0.0;
            for (float v : all) e += (double) v * v;  // not the highest sample: there are six in a turn at 8 kHz
            const double got = 20.0 * std::log10(2.0 * std::sqrt(e / (double) all.size()) / 1e-4);
            std::printf("bass boost %5.0f Hz: %+.2f dB (expect %+.2f)\n", hz, got, db);
            assert(std::abs(got - db) < 0.1);
        }
        const double flat = hear(100.0, 0.5, true, false), held = hear(100.0, 0.5, true, true), off = hear(1000.0, 0.5, false, false);
        int cut = 0;
        hear(100.0, 0.5, true, false);
        for (float v : all) cut += std::abs(v) > 0.7071f;
        std::printf("loud voice: %.3f cut flat (%d %% of the time), %.3f held back, %.3f when off; peak seen %.1f\n", flat, cut * 100 / (int) all.size(), held, off, (double) m->strips[0].boost.peak.load());
        assert(std::abs(flat - 1.0) < 0.001 && cut > (int) all.size() / 2 && held < 0.8901 && held > 0.6 && std::abs(off - 0.5) < 0.005 && m->strips[0].boost.peak.load() > 1.5f);
        both = 2;  // the usual microphone, the same voice on its two channels
        assert(hear(100.0, 0.5, true, true) * 0.70710678 < 0.8901 && hear(100.0, 0.5, true, false) * 0.70710678 == 1.0);
        for (double fs : { 16000.0, 44100.0, 96000.0 }) {  // a headset at 16 kHz: no filter runs away once the voice stops
            vx::Strip s;
            s.like(m->strips[0]);
            assert(s.boost.on && s.boost.db[3] == 4.5f && s.boost.hz[3] == 83.0f);
            for (auto& d : s.boost.db) d = 30.0f;
            s.prepare(fs);
            s.beginBlock();
            double said = 0.0, left = 0.0;
            for (int i = 0; i < (int) fs * 5; ++i) {
                const double y = s.process(i < (int) fs ? 0.2 * std::sin(2 * vx::kPi * 300.0 * i / fs) : 0.0);
                assert(std::isfinite(y));
                if (i < (int) fs) said = std::max(said, std::abs(y));
                if (i >= (int) fs * 4) left = std::max(left, std::abs(y));
            }
            assert(said == 1.0 && left < 1e-3);
        }
    }
    {   // The game's side: what is written for Equalizer APO, and only our own lines of config.txt move
        using namespace vx::apo;
        vx::Boost b;
        b.db[3] = 4.5f;
        b.pre = 12.8f;
        const std::string off = text(b, false), on = text(b, true);
        assert(off.find("Filter") == std::string::npos && off.find("Preamp") == std::string::npos);
        assert(on == off + "Stage: post-mix\r\nIf: sizeof(regexSearch(\"CABLE\", connectionName)) == 0\r\nPreamp: 12.8 dB\r\nFilter: ON PK Fc 83 Hz Gain 4.5 dB Q 1\r\nEndIf:\r\n");
        const std::string line = "Include: visxeur.txt\r\n", peace = "Device: all\nInclude: peace.txt\nPreamp: -1 dB", bom = "\xEF\xBB\xBF";
        assert(joined("") == line && joined(peace) == line + peace && joined(line + peace) == line + peace && joined(" include :  VISXEUR.txt") == " include :  VISXEUR.txt");
        assert(joined("# " + line) == line + "# " + line && joined(bom + peace) == bom + "\r\n" + line + peace);
        assert(joined("Preamp: -6 dB\r\nInclude: example.txt\r\nGraphicEQ: 25 0; 40 0; 63 0; 100 0; 160 0; 250 0; 400 0; 630 0; 1000 0; 1600 0; 2500 0; 4000 0; 6300 0; 10000 0; 16000 0\r\n") == line);
        assert(joined("Preamp: -6 dB\r\n") == line + "Preamp: -6 dB\r\n");  // someone's own line stays
        const std::string cut = withPeace(line + peace, false);
        assert(cut == line + "Device: all\n#VX Include: peace.txt\nPreamp: -1 dB" && withPeace(cut, true) == line + peace && withPeace(cut, false) == cut);
        assert(peaceIsCut(cut) && !peaceIsCut(line + peace) && withPeace(line, true) == line);
        assert(peaceIsOn(peace, "Filter 1: ON PK Fc 10 Hz Gain 12 dB Q 1") && !peaceIsOn(peace, "Filter 1: OFF PK Fc 10 Hz") && !peaceIsOn(cut, "Filter 1: ON PK") && !peaceIsOn(line, "Filter 1: ON PK"));
        std::puts("equalizer files ok");
    }
    {
        // A quiet sound, a loud one and one with a long silence end up as loud; nothing is turned up past the top
        auto level = [](double amp, double hz, double silence) { vx::Loudness l(FS); for (int i = 0; i < (int) FS; ++i) l.add(i < FS * silence ? 0.0 : amp * std::sin(2.0 * vx::kPi * hz * i / FS)); return (double) l.gain(); };
        assert(std::abs(level(0.1, 1000.0, 0.0) * 0.1 - level(0.8, 1000.0, 0.0) * 0.8) < 0.01);
        assert(std::abs(level(0.1, 1000.0, 0.0) - level(0.1, 1000.0, 0.7)) < 0.15);
        assert(level(0.8, 50.0, 0.0) > level(0.8, 1000.0, 0.0) * 1.5);  // bass
        assert(level(0.0, 1000.0, 0.0) == 1.0 && level(0.001, 1000.0, 0.0) == 1.0 && vx::Loudness(FS).gain() == 1.0f);
        vx::Loudness click(FS);
        for (int i = 0; i < (int) FS; ++i) click.add(i % 4800 == 0 ? 0.9 : 0.02 * std::sin(i * 0.1));
        assert(click.gain() * 0.9 < 0.98 && click.gain() >= 1.0f);
        std::puts("loudness ok");
    }
    {
        // "Jeu ou potes": in the middle nothing moves, and nobody is ever silenced
        assert(vx::isVoiceChat("Discord.exe") && vx::isVoiceChat("DISCORDPTB.EXE") && !vx::isVoiceChat("cs2.exe") && !vx::isVoiceChat("discord"));
        assert(vx::shareOf(0, true) == 1.0f && vx::shareOf(0, false) == 1.0f && vx::shareOf(-0.5f, false) == 1.0f && vx::shareOf(0.5f, true) == 1.0f);
        assert(std::abs(vx::shareOf(-1, true) - 0.1f) < 1e-6f && std::abs(vx::shareOf(1, false) - 0.1f) < 1e-6f && vx::shareOf(0.5f, false) < 0.4f && vx::shareOf(9, false) > 0.09f);
        // Down in a quarter of a second, still down between two words, back at exactly the same volume
        vx::Duck d;
        for (int i = 0; i < 40; ++i) assert(!d.step(0.0f) && d.gain == 1.0f);
        for (int i = 0; i < 5; ++i) assert(d.step(0.2f));
        assert(d.gain < 0.35f);
        for (int i = 0; i < 12; ++i) assert(d.step(0.0f));
        int t = 0;
        while (d.gain < 1.0f && t < 200) { d.step(0.0f); ++t; }
        assert(d.gain == 1.0f && t > 10 && t < 40);
        // What was put can always be taken back, and a volume moved by hand in Windows becomes the program's own
        vx::Share s;
        s.own = 0.6f;
        assert(std::abs(s.next(0.6f, 0.3f) - 0.18f) < 1e-6f && s.next(0.18f, 1.0f) == 0.6f && s.next(0.605f, 1.0f) == 0.6f);
        s.next(0.6f, 0.5f);
        assert(std::abs(s.next(0.2f, 0.5f) - 0.2f) < 1e-6f && std::abs(s.next(0.2f, 1.0f) - 0.4f) < 1e-6f);
        const vx::Owned kept { { "{0.0.0}|\\\\Device\\é jeu.exe%b{0}", 0.6f }, { "b", 1.0f }, { "c", 0.0f } };
        const auto back = vx::ownedFrom(vx::textOf(kept));
        assert(back.size() == 3 && back.count("b") == 1 && back.at("b") == 1.0f && back.at("c") == 0.0f && std::abs(back.begin()->second) <= 1.0f && back == vx::ownedFrom(vx::textOf(back)));
        for (auto& [who, own] : kept) assert(std::abs(back.at(who) - own) < 0.0002f);
        assert(vx::ownedFrom("").empty() && vx::ownedFrom("\n\nabc\n12\t\n").empty() && vx::ownedFrom("99999\tx").at("x") == 1.0f);
        std::puts("game and friends ok");
    }
    {   // A sentence becomes a song: five syllables with a knock on the desk at the end, in the three styles. Silence, noise or one click: no song
        const double fs = 44100.0;
        std::vector<float> x((size_t) (fs * 3.0), 0.0f);
        uint32_t dice = 7;
        const auto noise = [&] { dice = dice * 1664525u + 1013904223u; return (float) ((double) dice / 4294967296.0 * 2.0 - 1.0); };
        for (int k = 0; k < 5; ++k)
        {
            const int from = (int) (fs * (0.5 + 0.26 * k)), breath = (int) (fs * 0.06), vowel = (int) (fs * 0.16);
            const double hz = 180.0 - 9.0 * k;
            for (int i = 0; i < breath; ++i) x[(size_t) (from + i)] = 0.02f * noise();
            for (int i = 0; i < vowel; ++i)
                for (int h = 1; h < 14; ++h) x[(size_t) (from + breath + i)] += (float) (0.05 / h * std::sin(vx::kPi * i / vowel) * std::sin(2.0 * vx::kPi * hz * h * i / fs));
        }
        for (int i = 0; i < 700; ++i) x[(size_t) (fs * 2.6) + (size_t) i] = 0.9f * noise() * std::exp(-i / 150.0f);
        const auto said = vx::tube::ready(x, fs);
        assert(said.size() > (size_t) (fs * 1.3) && said.size() < x.size());
        for (int style = 0; style < 3; ++style)
        {
            const auto song = vx::tube::make(said.data(), (int) said.size(), fs, style);
            int who = 0;
            float top = 0.0f;
            for (auto& n : song.notes) who = std::max(who, n.who + 1);
            for (auto* side : { &song.left, &song.right }) for (float v : *side) { assert(std::isfinite(v)); top = std::max(top, std::abs(v)); }
            std::printf("song %s: %d syllables, %d notes, %.1f s, peak %.2f\n", vx::tube::styles()[(size_t) style].id, who, (int) song.notes.size(), song.left.size() / fs, top);
            assert(who >= 4 && who <= 7 && song.left.size() == song.right.size() && song.last > song.drop && song.left.size() / fs < 40.0 && top > 0.3f && top < 1.6f);
        }
        std::vector<float> hiss((size_t) fs, 0.0f), click((size_t) fs, 0.0f);
        for (auto& v : hiss) v = 0.002f * noise();
        click[9000] = 1.0f;
        assert(vx::tube::ready({}, fs).empty() && vx::tube::ready(hiss, fs).empty() && vx::tube::ready(click, fs).empty() && vx::tube::make(nullptr, 0, fs, 0).left.empty());
        std::puts("song ok");
    }
    {   // The code of the phone: this very picture was read by another program (OpenCV), like 200 others made the same way
        vx::QrCode q;
        assert(vx::qrCode("http://192.168.1.20:47800/#ABCDEFGHJKLMNPQRSTUVWX", q) && !vx::qrCode(std::string(79, 'x'), q));
        vx::qrCode("http://192.168.1.20:47800/#ABCDEFGHJKLMNPQRSTUVWX", q);
        uint64_t sum = 1469598103934665603u;
        for (auto& row : q) for (bool dot : row) sum = (sum ^ (uint64_t) dot) * 1099511628211u;
        assert(sum == 3837803781393457577u);
        std::puts("phone code ok");
    }
    std::puts("dsp ok");
}
