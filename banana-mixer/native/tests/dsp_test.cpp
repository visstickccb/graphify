// Self-check for Dsp.h, no JUCE needed. RNNoise v0.1.1 (VLAs patched as in CMakeLists.txt) built into R:
//   gcc -c -O2 -IR/include R/src/*.c && g++ -std=c++17 -O2 -I.. -IR/include dsp_test.cpp *.o -lm && ./a.out
#include "../Dsp.h"
#include <cassert>
#include <cstdio>
#include <vector>

static const double FS = 48000.0;

// Frequency by counting rising zero crossings over the second half of the signal
static double freqOf(const std::vector<float>& x)
{
    int crossings = 0;
    const size_t start = x.size() / 2;
    for (size_t i = start + 1; i < x.size(); ++i)
        if (x[i - 1] < 0.0f && x[i] >= 0.0f) ++crossings;
    return crossings * FS / (double) (x.size() - start);
}

static std::vector<float> shifted(double semis)
{
    vx::PitchShift p;
    p.prepare(FS);
    std::vector<float> y(48000);
    for (size_t i = 0; i < y.size(); ++i)
        y[i] = (float) p.process(std::sin(2 * vx::kPi * 220.0 * i / FS), std::pow(2.0, semis / 12.0));
    return y;
}

int main()
{
    const double up = freqOf(shifted(12)), down = freqOf(shifted(-12));
    std::printf("pitch +12: %.1f Hz, -12: %.1f Hz (from 220)\n", up, down);
    assert(up > 400 && up < 480);
    assert(down > 100 && down < 125);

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
    std::puts("dsp ok");
}
