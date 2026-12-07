// Self-check for Dsp.h, no JUCE needed: g++ -std=c++17 -O2 -I.. dsp_test.cpp && ./a.out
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
    for (float v : outL) pk = std::max(pk, std::abs(v));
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
    std::puts("dsp ok");
}
