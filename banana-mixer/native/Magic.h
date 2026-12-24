#pragma once
#include "Dsp.h"

// The magic setting: a few seconds of silence then of voice, and every effect of the channel is set for that microphone. No JUCE (see tests)
namespace vx {

struct Tuned {
    bool heard = false;                 // nobody spoke, or far too low: nothing below counts
    float gainDb = 0.0f, gateThr = -45.0f, nrAmount = 1.0f, compThr = -20.0f, compRatio = 3.0f, compMakeup = 0.0f;
    bool gate = false, nr = false, comp = false;
    std::array<float, kBands> eq {};
    double before = 0.0, after = 0.0;   // the voice, in dB, as it left the channel and as it leaves it now
    double noiseBefore = 0.0, noiseAfter = 0.0;  // the noise under it, in dB below the voice
    bool weak = false;                  // still too low with everything at its highest: the level of Windows is to be raised

    void apply(Strip& s) const
    {
        s.gainDb.store(gainDb);
        s.gateOn.store(gate);
        s.gateThr.store(gateThr);
        s.gateRel.store(250.0f);
        s.compOn.store(comp);
        s.compThr.store(compThr);
        s.compRatio.store(compRatio);
        s.compMakeup.store(compMakeup);
        for (int b = 0; b < kBands; ++b) s.eq[(size_t) b].store(eq[(size_t) b]);
    }
};

namespace magic {
constexpr double kGoal = -19.0;  // where Discord expects a voice, in dB (RMS while speaking)

// How strong each band of the equalizer is in a voice: the average of many people, all languages (Byrne et al., 1994), third octaves added up
constexpr double kNatural[kBands] = { 54.7, 64.6, 62.7, 52.7, 49.0, 45.5 };
constexpr double kClear[kBands] = { 0.0, -1.0, 0.0, 1.5, 1.5, 0.5 };  // and a little more presence than nature: it is heard through Discord
constexpr double kEdges[kBands][2] = { { 60, 113 }, { 178, 355 }, { 561, 1122 }, { 1780, 3550 }, { 4490, 8980 }, { 8980, 14100 } };

inline std::vector<double> levels(const std::vector<float>& x, int block)  // dB of each block
{
    std::vector<double> l(x.size() / (size_t) block);
    for (size_t b = 0; b < l.size(); ++b) {
        double e = 1e-12;
        for (int i = 0; i < block; ++i) { const double v = x[b * (size_t) block + (size_t) i]; e += v * v; }
        l[b] = 10.0 * std::log10(e / block);
    }
    return l;
}
inline double part(std::vector<double> v, double at)  // 0.5: the middle one. Zeros are a microphone that has not started, or that shuts itself: no noise to measure
{
    v.erase(std::remove_if(v.begin(), v.end(), [](double d) { return d < -110.0; }), v.end());
    if (v.empty()) return -120.0;
    const auto k = v.begin() + (long) (at * (double) (v.size() - 1));
    std::nth_element(v.begin(), k, v.end());
    return *k;
}
inline double middleOf(const std::vector<double>& db, const std::vector<char>& which, char wanted)  // a cough or the end of a word does not count
{
    std::vector<double> v;
    for (size_t i = 0; i < db.size() && i < which.size(); ++i) if (which[i] == wanted) v.push_back(db[i]);
    return part(v, 0.5);
}
inline double mean(const std::vector<double>& db, const std::vector<char>& which, char wanted)
{
    double e = 0.0;
    int n = 0;
    for (size_t i = 0; i < db.size() && i < which.size(); ++i) if (which[i] == wanted) { e += std::pow(10.0, db[i] / 10.0); ++n; }
    return n > 0 ? 10.0 * std::log10(e / n) : -120.0;
}
inline std::vector<float> run(Strip& s, const std::vector<float>& x, double fs)
{
    s.prepare(fs);
    std::vector<float> y(x.size());
    for (size_t i = 0; i < x.size(); ++i) {
        if (i % 480 == 0) s.beginBlock();
        y[i] = (float) s.process(x[i]);
    }
    return y;
}
} // namespace magic

// x: the microphone as it comes in, silent for the first "quiet" seconds. now: the channel as it is set. both: the same voice comes in both channels
// Takes about a second: not on the UI thread
inline Tuned tune(const std::vector<float>& x, double fs, double quiet, const Strip& now, bool compressor, bool both)
{
    using namespace magic;
    Tuned t;
    const int block = (int) (fs / 50.0);
    const double sum = both ? 3.0 : -3.0;  // the two channels add up in the middle; a single one loses 3 dB there
    std::vector<char> what;                // 1: voice, 2: silence, 0: neither
    const auto listen = [&](const std::vector<float>& y, double& voice, double& noise) {
        const auto l = levels(y, block);
        voice = mean(l, what, 1);
        noise = middleOf(l, what, 2);
    };

    // Who speaks when
    Strip plain;
    const auto dry = run(plain, x, fs);
    const auto l = levels(dry, block);
    const size_t start = (size_t) (quiet * 50.0);
    if (l.size() < start + 50) return t;
    const std::vector<double> calm(l.begin() + 15, l.begin() + (long) start), talk(l.begin() + (long) start, l.end());
    const double floor = std::min(part(calm, 0.5), part(l, 0.1)), top = part(talk, 0.95);  // the 10th: someone who spoke during the silence
    if (top < -72.0 || top - floor < 8.0) return t;
    t.heard = true;
    what.assign(l.size(), 0);
    for (size_t b = 15; b < l.size(); ++b)
        what[b] = b >= start && l[b] > std::max(top - 25.0, floor + 5.0) ? 1 : l[b] < floor + 3.0 ? 2 : 0;
    double voice = 0.0, noise = 0.0;
    listen(dry, voice, noise);

    // As it is now, without the voice changer
    {
        Strip s;
        s.like(now);
        s.voiceOn.store(false);
        double v = 0.0, n = 0.0;
        listen(run(s, x, fs), v, n);
        t.before = v + sum;
        t.noiseBefore = v - n;
    }

    // Noise
    Strip s;
    t.nr = voice - noise < 48.0 && std::abs(fs - 48000.0) < 1.0;
    t.nrAmount = voice - noise < 28.0 ? 1.0f : 0.85f;
    s.nrOn.store(t.nr);
    s.nrAmount.store(t.nrAmount);
    auto y = run(s, x, fs);
    listen(y, voice, noise);
    t.gate = voice - noise < 55.0;
    t.gateThr = (float) std::clamp(std::round(std::min(std::max(noise + 14.0, voice - 34.0), voice - 14.0)), -80.0, -10.0);

    // Tone: towards the average voice, two thirds of the way; never up where the microphone only gives noise
    double off[kBands], weight = 0.0, middle = 0.0;
    bool hiss[kBands];
    for (int b = 0; b < kBands; ++b) {
        Biquad up[2], down[2];
        for (int k = 0; k < 2; ++k) { up[k].set(3, kEdges[b][0], 0.0, fs, k == 0 ? 0.541 : 1.307); down[k].set(4, std::min(kEdges[b][1], fs * 0.45), 0.0, fs, k == 0 ? 0.541 : 1.307); }
        std::vector<float> band(y.size());
        for (size_t i = 0; i < y.size(); ++i) band[i] = (float) down[1].process(down[0].process(up[1].process(up[0].process(y[i]))));
        double v = 0.0, n = 0.0;
        listen(band, v, n);
        hiss[b] = v - n < 9.0;
        off[b] = kNatural[b] - v;
        if (b >= 1 && b <= 3) { const double w = b == 3 ? 0.5 : 1.0; middle += off[b] * w; weight += w; }
    }
    for (int b = 0; b < kBands; ++b) {
        const double most = hiss[b] ? 0.0 : std::initializer_list<double> { 1.5, 5.0, 5.0, 5.0, 4.0, 2.0 }.begin()[b];
        t.eq[(size_t) b] = (float) (std::round(2.0 * std::clamp((off[b] - middle / weight) * 0.65 + kClear[b], b == 0 ? -8.0 : -6.0, most)) / 2.0);
    }

    // Level: shouts held back first, if the compressor is allowed, then all of it to where Discord expects it
    t.comp = compressor;
    t.compThr = (float) std::clamp(std::round(voice - 1.0), -40.0, 0.0);
    t.apply(s);
    s.gainDb.store(0.0f);
    y = run(s, x, fs);
    listen(y, voice, noise);
    const double need = kGoal - (voice + sum);
    t.compMakeup = t.comp ? (float) std::round(std::clamp(need - 12.0, 0.0, 24.0)) : 0.0f;
    t.gainDb = (float) (std::round(2.0 * std::clamp(need - t.compMakeup, -30.0, 12.0)) / 2.0);
    t.weak = need - t.compMakeup - t.gainDb > 4.0;
    t.after = voice + sum + t.compMakeup + t.gainDb;
    t.noiseAfter = voice - noise;
    return t;
}
} // namespace vx
