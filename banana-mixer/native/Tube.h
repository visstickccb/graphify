#pragma once
#include "Voice.h"
#include <array>
#include <functional>

// A sentence becomes a song: its syllables fall on the beat, each one on a note, over our own music written in the speaker's key.
// Used by the web page "Tube" (site/tube.cpp) and by the app. Without JUCE (tested in tests/dsp_test.cpp)
namespace vx::tube
{
struct Syllable { double lead = 0, vowel = 0, end = 0, loud = 0; };          // samples of the sentence: its first consonant, its vowel, where it is over
struct Note { double at = 0, lasts = 0; double pitch = 0; int who = 0; };    // seconds of the song, MIDI, which syllable
struct Style { const char* id; double bpm; int bars[4], minor[4]; int first[16], second[16]; };  // the chords, in semitones from the key; the two tunes, one note per eighth
struct Song { double fs = 48000, beat = 0, drop = 0, last = 0; std::vector<float> left, right; std::vector<Note> notes; };  // drop: when it starts to sing; last: when the last word is over

inline const std::array<Style, 3>& styles()
{
    static const std::array<Style, 3> all { {
        { "club",   124, { -3, 5, 0, 7 },  { 1, 0, 0, 0 }, { 7, 7, 9, 7, 4, 2, 4, 4, 7, 7, 9, 7, 4, 2, 0, 0 },     { 9, 9, 7, 4, 7, 7, 4, 2, 4, 4, 2, 0, 2, 4, 2, 0 } },
        { "trap",   142, { -3, -3, 5, 7 }, { 1, 1, 0, 0 }, { 4, 4, 2, 4, 0, 0, -3, 0, 2, 2, 0, 2, -3, -3, -5, -3 }, { 7, 7, 4, 7, 4, 4, 2, 0, 4, 4, 2, 0, 2, 0, -3, -3 } },
        { "triste", 84,  { -3, 5, 0, 7 },  { 1, 0, 0, 0 }, { 0, 2, 4, 4, 7, 4, 4, 2, 0, 2, 4, 2, 0, 0, -3, -3 },    { 7, 9, 7, 4, 7, 7, 4, 4, 4, 2, 4, 2, 0, -3, 0, 0 } } } };
    return all;
}

// The sentence, cut into periods (to change its notes) and into syllables (to put them on the beat)
class Phrase
{
public:
    std::vector<Syllable> syllables;
    double middle = 57.0;  // the note the person speaks on

    Phrase(const float* sound, int n, double rate) : fs(rate), x(sound, sound + n), soft((size_t) n)
    {
        if (n < (int) (fs * 0.2)) return;
        hop = fs * 0.005;
        Tracker t;
        t.prepare(fs);
        std::vector<double> late;
        double next = hop;
        for (int i = 0; i < n + (int) (fs * 0.05); ++i)
        {
            const double y = t.push(i < n ? x[(size_t) i] : 0.0);
            if (i < n) soft[(size_t) i] = (float) y;
            if (i + 1 >= next) { late.push_back(t.period); next += hop; }
        }
        period.assign((size_t) (n / hop) + 1, 0.0);
        for (size_t f = 0; f < period.size(); ++f) period[f] = f + 3 < late.size() ? late[f + 3] : 0.0;  // the tracker looks 15 ms back
        cut();
        mark();
        std::vector<double> said;
        for (double p : period) if (p > 0.0) said.push_back(noteOf(fs / p));
        if (said.empty()) { syllables.clear(); return; }
        std::nth_element(said.begin(), said.begin() + (long) said.size() / 2, said.end());
        middle = said[said.size() / 2];
    }

    // One syllable, sung: `at` is when its vowel starts, `until` when it stops, `pitch` the note at each moment
    void sing(std::vector<float>& out, int who, double at, double until, const std::function<double(double)>& pitch, double gain) const
    {
        const auto& s = syllables[(size_t) who];
        gain *= std::pow(0.12 / std::max(0.01, s.loud), 0.7);
        const double lead = std::min(s.vowel - s.lead, fs * 0.13), from = at * fs - lead, to = until * fs, vowel = s.end - s.vowel, room = to - at * fs;
        const double edge = std::min({ fs * 0.045, vowel * 0.3, room * 0.3 });  // the start and the end of the vowel are said, its middle is held
        auto source = [&](double t)
        {
            const double v = t - at * fs;
            if (v < edge) return s.vowel + v;
            if (v > room - edge) return s.end - (room - v);
            return s.vowel + edge + (v - edge) * (vowel - 2 * edge) / std::max(1.0, room - 2 * edge);
        };
        const bool held = room > vowel * 1.5;
        for (double t = from; t < to;)
        {
            double p = source(t);
            auto m = std::lower_bound(marks.begin(), marks.end(), p, [](const Mark& a, double b) { return a.at < b; });
            if (m == marks.end() || (m != marks.begin() && p - (m - 1)->at < m->at - p)) --m;
            const double T = m->T;
            double step = T, middleOf = p, half = T, loud = 1.0;
            if (m->note)
            {
                middleOf = m->at;
                step = fs / hzOf(pitch(t / fs));
                loud = std::sqrt(step / T) * std::min(1.0, 0.25 + step / T);  // as loud whatever the note
            }
            else if (held) middleOf += (random() - 0.5) * fs * 0.008;  // a stretched "s" must not buzz
            const double fade = std::min({ 1.0, (t - from) / (fs * 0.006) + 0.15, (to - t) / (fs * 0.02) });
            grain(out, t, middleOf, half, gain * loud * fade);
            t += std::max(8.0, step);
        }
    }

private:
    struct Mark { double at, T; bool note; };

    void grain(std::vector<float>& out, double at, double middleOf, double half, double gain) const
    {
        const auto first = (long) std::ceil(at - half), last = (long) std::floor(at + half);
        for (long i = std::max(0L, first); i <= last && i < (long) out.size(); ++i)
        {
            const double d = i - at, r = middleOf + d, k = std::floor(r), f = r - k;
            if (k < 0 || k + 1 >= (double) x.size()) continue;
            out[(size_t) i] += (float) (gain * (0.5 + 0.5 * std::cos(kPi * d / half)) * (x[(size_t) k] * (1.0 - f) + x[(size_t) k + 1] * f));
        }
    }

    void cut()
    {
        // How loud the vowels are, every 5 ms, in dB
        Biquad low, high;
        low.set(3, 280.0, 0.0, fs, 0.707);
        high.set(4, 3200.0, 0.0, fs, 0.707);
        const int frames = (int) period.size();
        std::vector<double> e((size_t) frames, 0.0), level((size_t) frames);
        for (size_t i = 0; i < x.size(); ++i) { const double y = high.process(low.process(x[i])); const auto f = (size_t) (i / hop); if (f < e.size()) e[f] += y * y / hop; }
        double top = -200.0;
        for (int f = 0; f < frames; ++f)
        {
            double s = 0.0, w = 0.0;
            for (int k = -5; k <= 5; ++k) if (f + k >= 0 && f + k < frames) { const double g = 6 - std::abs(k); s += g * e[(size_t) (f + k)]; w += g; }
            level[(size_t) f] = 10.0 * std::log10(s / w + 1e-10);
            top = std::max(top, level[(size_t) f]);
        }
        auto L = [&](int f) { return level[(size_t) std::clamp(f, 0, frames - 1)]; };
        auto voiced = [&](int f) { return period[(size_t) std::clamp(f, 0, frames - 1)] > 0.0; };
        std::vector<int> peaks;
        for (int f = 1; f + 1 < frames; ++f)
            if (L(f) >= L(f - 1) && L(f) > L(f + 1) && L(f) > top - 24.0 && (voiced(f) || voiced(f - 2) || voiced(f + 2))) peaks.push_back(f);
        auto valley = [&](int a, int b) { int v = a; for (int f = a; f <= b; ++f) if (L(f) < L(v)) v = f; return v; };
        while (peaks.size() > 1)  // two peaks without a real hollow between them are one syllable
        {
            size_t worst = 0;
            double least = 1e9;
            for (size_t i = 0; i + 1 < peaks.size(); ++i)
            {
                const double hollow = std::min(L(peaks[i]), L(peaks[i + 1])) - L(valley(peaks[i], peaks[i + 1])) + (peaks[i + 1] - peaks[i] < 18 ? -3.0 : 0.0);
                if (hollow < least) { least = hollow; worst = i; }
            }
            if (least > 2.0) break;
            peaks.erase(peaks.begin() + (long) (L(peaks[worst]) < L(peaks[worst + 1]) ? worst : worst + 1));
        }
        for (size_t i = 0; i < peaks.size(); ++i)
        {
            const int p = peaks[i];
            const int before = i == 0 ? std::max(0, p - 60) : valley(peaks[i - 1], p), after = i + 1 == peaks.size() ? std::min(frames - 1, p + 120) : valley(p, peaks[i + 1]);
            int vowel = p, end = p, lead = p;
            while (vowel > before && L(vowel - 1) > L(p) - 6.0 && voiced(vowel - 1)) --vowel;
            while (lead > before && L(lead - 1) > top - 42.0) --lead;
            while (end < after && L(end + 1) > L(p) - 20.0) ++end;
            if (end - vowel < 8) end = std::min(frames - 1, vowel + 8);
            double loud = 0.0;
            for (int f = vowel; f <= end; ++f) loud += e[(size_t) f] / (end - vowel + 1);
            syllables.push_back({ lead * hop, vowel * hop, end * hop, std::sqrt(loud) });
        }
    }

    // One mark per period, where the sound looks most like it did one period before; every 5 ms where there is no note
    void mark()
    {
        const double n = (double) x.size();
        for (double t = hop; t < n - hop;)
        {
            const double T = period[(size_t) (t / hop)];
            if (T <= 0.0) { marks.push_back({ t, hop, false }); t += hop; continue; }
            if (marks.empty() || !marks.back().note)
            {
                double best = t;
                for (double i = t; i < std::min(n - 1, t + T); ++i) if (soft[(size_t) i] > soft[(size_t) best]) best = i;
                marks.push_back({ best, T, true });
            }
            else
            {
                const auto was = (long) marks.back().at;
                long best = 0;
                double score = -1e9;
                for (auto lag = (long) (T * 0.82); lag <= (long) (T * 1.18); ++lag)
                {
                    double both = 0.0, power = 1e-9;
                    for (long i = (long) (-T / 2); i < (long) (T / 2); i += 2)
                    {
                        const long a = was + i, b = a + lag;
                        if (a < 0 || b >= (long) n) continue;
                        both += soft[(size_t) a] * soft[(size_t) b];
                        power += soft[(size_t) b] * soft[(size_t) b];
                    }
                    if (const double s = both / std::sqrt(power); s > score) { score = s; best = lag; }
                }
                marks.push_back({ (double) (was + best), T, true });
            }
            t = marks.back().at + T * 0.6;
            if (t / hop < (double) period.size() && period[(size_t) (t / hop)] <= 0.0) t = marks.back().at + T;
        }
        std::sort(marks.begin(), marks.end(), [](const Mark& a, const Mark& b) { return a.at < b.at; });
        if (marks.empty()) marks.push_back({ 0.0, hop, false });
    }

    double random() const { seed = seed * 1664525u + 1013904223u; return (double) (seed >> 8) / 16777216.0; }

    double fs, hop = 240.0;
    std::vector<float> x, soft;
    std::vector<double> period;
    std::vector<Mark> marks;
    mutable unsigned seed = 1;
};

// The instruments. All made here: nobody's samples, nobody's rights
class Band
{
public:
    Band(double rate, double seconds, double bpm) : L((size_t) (rate * seconds), 0.0f), R(L), fs(rate), beat(60.0 / bpm) {}
    std::vector<float> L, R;

    void add(double at, double lasts, double gain, double side, const std::function<double(double)>& f)
    {
        const double l = gain * std::cos((side + 1.0) * kPi / 4.0) * std::sqrt(2.0), r = gain * std::sin((side + 1.0) * kPi / 4.0) * std::sqrt(2.0);
        const auto from = (long) (at * fs);
        for (long i = std::max(0L, -from); i < (long) (lasts * fs) && from + i < (long) L.size(); ++i)
        {
            const double v = f(i / fs) * std::min(1.0, (lasts - i / fs) / 0.004);
            L[(size_t) (from + i)] += (float) (v * l);
            R[(size_t) (from + i)] += (float) (v * r);
        }
    }
    void kick(double at, double g) { add(at, 0.42, g, 0, [](double t) { return std::sin(2 * kPi * (47 * t + 5.2 * (1 - std::exp(-t * 34)))) * std::exp(-t * 7.5) + (t < 0.004 ? 0.4 : 0.0); }); }
    void clap(double at, double g)
    {
        Biquad b, h; b.set(3, 900, 0, fs, 0.8); h.set(4, 7500, 0, fs, 0.7);
        add(at, 0.26, g, 0, [this, b, h](double t) mutable { const double e = t < 0.027 ? std::exp(-std::fmod(t, 0.009) * 260) : std::exp(-(t - 0.027) * 21); return h.process(b.process(noise())) * e; });
    }
    void hat(double at, double g, double lasts, double side)
    {
        Biquad b; b.set(3, 7800, 0, fs, 0.9);
        add(at, lasts * 5, g, side, [this, b, lasts](double t) mutable { return b.process(noise()) * std::exp(-t / lasts); });
    }
    void riser(double at, double lasts, double g)
    {
        double lp = 0.0, prev = 0.0;
        add(at, lasts, g, 0, [this, lasts, lp, prev](double t) mutable { const double k = t / lasts, n = noise(); lp += (n - lp) * (0.05 + 0.75 * k * k); const double y = lp - prev * (1 - k); prev = lp; return y * k * k; });
    }
    void crash(double at, double g) { for (double s : { -0.6, 0.6 }) hat(at, g, 0.42, s); }
    void bass(double at, double lasts, double note, double g, bool deep)
    {
        const double hz = hzOf(note);
        Biquad b; b.set(4, deep ? 700 : 520, 0, fs, 0.9);
        add(at, lasts, g, 0, [=](double t) mutable
        {
            const double p = 2 * kPi * hz * (t + (deep ? 0.012 * (1 - std::exp(-t * 60)) : 0.0));
            const double y = deep ? std::tanh(2.2 * std::sin(p)) * std::exp(-t * 1.5) : (std::sin(p) + 0.6 * std::sin(2 * p) + 0.35 * std::sin(3 * p) + 0.22 * std::sin(4 * p)) * 0.6;
            return b.process(y) * std::min(1.0, t / 0.004);
        });
    }
    void saws(double at, double lasts, double note, double g, double bright, double closes)
    {
        for (int k = 0; k < 4; ++k)
        {
            const double hz = hzOf(note + (k - 1.5) * 0.09), side = (k - 1.5) / 1.9;
            double ph = k * 0.37, a = 0.0, b = 0.0;
            add(at, lasts, g, side, [=](double t) mutable
            {
                ph += hz / fs;
                ph -= std::floor(ph);
                const double dt = hz / fs;
                double s = 2 * ph - 1;  // its corner is rounded, or high notes would whistle
                if (ph < dt) { const double u = ph / dt; s -= u + u - u * u - 1; }
                else if (ph > 1 - dt) { const double u = (ph - 1) / dt; s -= u * u + u + u + 1; }
                const double cut = std::min(0.9, 2 * kPi * bright * (0.25 + 0.75 * std::exp(-t * closes)) / fs);
                a += (s - a) * cut;
                b += (a - b) * cut;
                return b * std::min(1.0, t / 0.005);
            });
        }
    }
    void bell(double at, double note, double g, double side)
    {
        const double hz = hzOf(note);
        add(at, 1.1, g, side, [=](double t) { return std::sin(2 * kPi * hz * t + 1.6 * std::exp(-t * 6) * std::sin(2 * kPi * hz * 3.01 * t)) * std::exp(-t * 4.2) * std::min(1.0, t / 0.002); });
    }
    void piano(double at, double lasts, double note, double g, double side)
    {
        struct { double a, b, now, was, loud; } wave[7];  // seven dying sines, each from its two last samples
        for (int h = 1; h <= 7; ++h)
        {
            const double w = 2 * kPi * hzOf(note) * h * std::sqrt(1 + 0.0004 * h * h) / fs, r = std::exp(-(0.9 + 0.75 * h) / fs);
            wave[h - 1] = { 2 * r * std::cos(w), r * r, -std::sin(w) / r, -std::sin(2 * w) / (r * r), std::pow(h, -1.35) };
        }
        add(at, lasts, g, side, [wave](double t) mutable
        {
            double y = 0.0;
            for (auto& s : wave) { const double v = s.a * s.now - s.b * s.was; s.was = s.now; s.now = v; y += v * s.loud; }
            return y * std::min(1.0, t / 0.003);
        });
    }
    double noise() { seed = seed * 1664525u + 1013904223u; return (double) (seed >> 8) / 8388608.0 - 1.0; }

    double fs, beat;
    unsigned seed = 7;
};

// Which sixteenths of a bar are sung, for 1 to 8 syllables
inline const std::vector<int>& rhythm(int n)
{
    static const std::vector<int> all[] { { 0 }, { 0, 6 }, { 0, 4, 8 }, { 0, 3, 6, 10 }, { 0, 3, 6, 8, 12 }, { 0, 2, 4, 6, 10, 12 }, { 0, 2, 4, 6, 8, 10, 12 }, { 0, 2, 4, 6, 8, 10, 12, 14 } };
    return all[std::clamp(n, 1, 8) - 1];
}

// Empty when nothing is said
inline Song make(const float* sound, int n, double fs, int style)
{
    Song song;
    song.fs = fs;
    const auto& st = styles()[(size_t) std::clamp(style, 0, 2)];
    const Phrase said(sound, n, fs);
    const int all = std::min<int>((int) said.syllables.size(), 28);
    if (all == 0) return song;
    const bool slow = st.bpm < 100;
    const double beat = 60.0 / st.bpm, bar = 4 * beat, six = beat / 4;
    song.beat = beat;

    // The key puts the tune a little above the voice that speaks: everybody can sing it
    const int key = (int) std::lround(said.middle - (slow ? 1.0 : 0.5));
    int low = key % 12 + 24;
    if (low < 28) low += 12;  // the bass, from E1 to D sharp 2
    const int high = key % 12 + (key % 12 < 6 ? 60 : 48);  // the chords, around middle C

    // The plan: the sentence as it was said, the tune, the tune answered higher, its last word in pieces, the tune with everybody. A long sentence is sung twice only
    const int line = all <= 14 ? 2 : 4, intro = std::max(1, (int) std::ceil((n / fs + 0.15) / bar)), hook = slow ? 0 : 2;
    const int chops = 4, end = chops + hook, bars = end + line;
    song.drop = intro * bar;
    song.last = song.drop + bars * bar;
    const double seconds = song.last + (slow ? 2.6 : 2.0);
    std::vector<float> lead((size_t) (seconds * fs), 0.0f), left(lead), right(lead);
    auto chord = [&](double at) { return std::clamp((int) std::floor((at - song.drop) / bar + 1e-6), 0, bars - 1) % 4; };
    auto other = [&](double at, double pitch, int way)  // the note of the chord just above or below: the second voice
    {
        const int c = chord(at), root = key + st.bars[c], third = root + (st.minor[c] ? 3 : 4), fifth = root + 7;
        double best = pitch + way * 4;
        for (double d = 2.5; d < 10; d += 0.5)
            for (int r : { root, third, fifth }) if (const double v = pitch + way * d; std::abs(std::remainder(v - r, 12.0)) < 0.01) return v;
        return best;
    };

    struct Sung { double at, until, pitch; int who; bool all; };
    std::vector<Sung> sung;
    auto tune = [&](int from, const int* notes, bool everybody)
    {
        for (int i = 0, b = 0; b < line; ++b)
        {
            if (all <= 4) i = 0;  // a few syllables: all of them in each bar
            const int rest = all - i, here = all <= 4 ? all : std::min(rest, (rest + line - b - 1) / (line - b));
            if (here <= 0) break;
            const auto& r = rhythm(here);
            for (int k = 0; k < here; ++k, ++i)
            {
                const double at = song.drop + (from + b) * bar + r[(size_t) k] * six, stop = k + 1 < here ? at + (r[(size_t) k + 1] - r[(size_t) k]) * six : song.drop + (from + b + 1) * bar;
                sung.push_back({ at, stop, (double) key + notes[(b % 2) * 8 + r[(size_t) k] / 2], i, everybody });
            }
        }
    };
    tune(0, st.first, false);
    if (line == 2) tune(line, st.second, false);
    if (hook > 0)
    {
        const int a = std::max(0, all - 2), z = all - 1;
        static const int when[] { 0, 3, 6, 8, 11, 14, 16, 19, 22, 24, 26, 28, 29, 30, 31 }, how[] { 7, 7, 4, 7, 7, 9, 4, 4, 2, 4, 2, 0, 4, 7, 9 };
        for (int k = 0; k < 15; ++k)
        {
            const double at = song.drop + chops * bar + when[k] * six;
            sung.push_back({ at, at + (k < 14 ? when[k + 1] - when[k] : 1) * six * (k < 11 ? 0.85 : 0.95), (double) key + how[k], k < 11 && k % 3 == 2 ? z : a == z ? z : k >= 11 ? z : a, k < 11 });
        }
    }
    tune(end, line == 2 ? st.first : st.second, true);

    // Sung: a short slide from one note to the next, and the long ones shake a little
    for (size_t i = 0; i < sung.size(); ++i)
    {
        auto& s = sung[i];
        const auto& y = said.syllables[(size_t) s.who];
        const double natural = (y.end - y.vowel) / fs, next = i + 1 < sung.size() ? sung[i + 1].at : song.last;
        const double cons = i + 1 < sung.size() ? std::min(0.13, (said.syllables[(size_t) sung[i + 1].who].vowel - said.syllables[(size_t) sung[i + 1].who].lead) / fs) : 0.0;
        double until = std::min({ s.until, next - cons * 0.8, s.at + std::max(natural * 3.2, 0.22) });
        if (until < s.at + 0.05) until = s.at + 0.05;
        const double was = i > 0 && s.at - sung[i - 1].until < 0.05 ? sung[i - 1].pitch : s.pitch - 1.0, at = s.at, note = s.pitch;
        auto pitch = [=](double t) { const double d = t - at; return note + (was - note) * std::exp(-std::max(0.0, d + 0.03) / 0.018) + (d > 0.22 ? 0.22 * std::min(1.0, (d - 0.22) / 0.2) * std::sin(2 * kPi * 5.4 * d) : 0.0); };
        said.sing(lead, s.who, at, until, pitch, 1.0);
        if (s.all)
        {
            const double up = other(at, note, 1) - note, down = other(at, note, -1) - note;
            said.sing(left, s.who, at + 0.011, until, [=](double t) { return pitch(t - 0.011) + up; }, 0.62);
            said.sing(right, s.who, at + 0.017, until, [=](double t) { return pitch(t - 0.017) + down; }, 0.66);
        }
        else
        {
            said.sing(left, s.who, at + 0.013, until, [=](double t) { return pitch(t - 0.013) + 0.09; }, 0.26);
            said.sing(right, s.who, at + 0.019, until, [=](double t) { return pitch(t - 0.019) - 0.09; }, 0.26);
        }
        song.notes.push_back({ at, until - at, note, s.who });
    }

    // The band
    Band band(fs, seconds, st.bpm);
    auto root = [&](int b) { return st.bars[b % 4]; };
    auto triad = [&](int b, int k) { const int v[] { 0, st.minor[b % 4] ? 3 : 4, 7, 12 }; int p = high + root(b) + v[k]; while (p > high + 10) p -= 12; return p; };
    for (int b = -intro; b < bars; ++b)
    {
        const double t = song.drop + b * bar;
        const bool in = b < 0, chop = b >= chops && b < end, full = b >= end, lastOfAll = b == bars - 1;
        const int c = ((b % 4) + 4) % 4;
        if (style == 0)
        {
            for (int k = 0; k < 3; ++k)
                if (in) band.saws(t, bar, triad(c, k), 0.016, 700, 0.0);
                else for (int s : { 0, 3, 6, 8, 11, 14 }) band.saws(t + s * six, six * 1.9, triad(c, k), full ? 0.05 : 0.042, full ? 5200 : 3600, 9);
            if (in) continue;
            for (int q = 0; q < 4; ++q)
            {
                if (!(chop && b == end - 1 && q == 3)) band.kick(t + q * beat, 0.72);
                if (q % 2 == 1) band.clap(t + q * beat, 0.42);
                band.hat(t + (q + 0.5) * beat, 0.17, 0.05, 0.25);
                for (int s : { 1, 3 }) band.hat(t + q * beat + s * six, 0.06, 0.018, -0.3);
                for (int s : { 1, 2, 3 }) band.bass(t + q * beat + s * six, six * 0.92, low + root(c), 0.3, false);
            }
        }
        else if (style == 1)
        {
            static const int arp[] { 0, 1, 2, 3, 2, 1, 2, 1 };
            for (int s = 0; s < 8; ++s) band.bell(t + s * 2 * six, triad(c, arp[s] % 3) + (arp[s] == 3 ? 24 : 12), in ? 0.045 : 0.06, s % 2 ? 0.45 : -0.45);
            if (in) continue;
            for (int s : { 0, 7, 10 }) band.kick(t + s * six, s == 0 ? 0.75 : 0.55);
            band.clap(t + 2 * beat, 0.55);
            for (int s = 0; s < 16; ++s) if (s % 2 == 0 || (b % 2 == 1 && s > 11)) band.hat(t + s * six, s % 4 == 0 ? 0.13 : 0.085, 0.02, 0.2);
            if (b % 2 == 1) for (int s = 0; s < 6; ++s) band.hat(t + 12 * six + s * six * 2 / 3, 0.07 + 0.01 * s, 0.014, -0.35);
            band.bass(t, 6.6 * six, low + root(c), 0.5, true);
            band.bass(t + 7 * six, 2.7 * six, low + root(c), 0.42, true);
            band.bass(t + 10 * six, 5.6 * six, low + root(c) + (b % 2 ? 0 : 12), 0.4, true);
        }
        else
        {
            for (int s = 0; s < 8; ++s) band.piano(t + s * 2 * six, 1.6, triad(c, (s * 2) % 3) + (s % 4 == 3 ? 12 : 0), in ? 0.075 : 0.1, (s % 3 - 1) * 0.3);
            band.piano(t, bar * 1.05, low + 12 + root(c), 0.16, 0);
            for (int k = 0; k < 3; ++k) band.saws(t, bar * 1.02, triad(c, k), in ? 0.006 : full ? 0.017 : 0.011, 900, 0.0);
            if (in) continue;
            if (b >= 2) { band.kick(t, 0.5); band.kick(t + 10 * six, 0.36); band.clap(t + beat, 0.2); band.clap(t + 3 * beat, 0.22); }
            if (b >= 2) for (int s = 0; s < 8; ++s) band.hat(t + s * 2 * six, 0.05, 0.02, 0.3);
            band.bass(t, bar * 0.95, low + root(c), 0.2, true);
        }
        if (lastOfAll) for (int k = 0; k < 4; ++k)
        {
            if (style == 2) band.piano(song.last, 2.4, high + (k == 3 ? 12 : k == 2 ? 7 : k == 1 ? 4 : 0), 0.13, 0);
            else if (k < 3) band.saws(song.last, 1.6, high + (k == 2 ? 7 : k == 1 ? 4 : 0), 0.05, 4000, 2.2);
        }
    }
    if (!slow) { band.riser(song.drop - std::min(bar, song.drop), std::min(bar, song.drop), 0.22); band.crash(song.drop, 0.17); band.riser(song.drop + (end - 1) * bar, bar, 0.2); }
    band.crash(song.drop + end * bar, slow ? 0.07 : 0.17);
    if (!slow) { band.kick(song.last, 0.75); band.crash(song.last, 0.14); }
    band.bass(song.last, 1.5, low, slow ? 0.2 : 0.4, true);

    // The mix: the voice in front, its echo on the beat, a room; the band steps back at each kick and under the voice
    Biquad thin[3], bright[3], echoDull;
    for (auto& f : thin) f.set(3, 130.0, 0.0, fs, 0.707);
    for (auto& f : bright) f.set(2, 4200.0, 4.0, fs);
    echoDull.set(4, 2600.0, 0.0, fs, 0.707);
    Room room;
    room.prepare(fs);
    room.set(slow ? 2.4 : 1.3);
    std::vector<float> echo((size_t) (beat * 0.75 * fs) + 1, 0.0f);
    size_t turn = 0;
    double loud = 0.0, squeeze = 1.0;
    song.left.assign(lead.size(), 0.0f);
    song.right = song.left;
    float top = 1e-6f;
    for (size_t i = 0; i < lead.size(); ++i)
    {
        const double t = i / fs;
        double v = bright[0].process(thin[0].process(lead[i])), a = bright[1].process(thin[1].process(left[i])), b = bright[2].process(thin[2].process(right[i]));
        const double level = std::abs(v);
        loud += (level - loud) * (level > loud ? 0.004 : 0.0002);
        squeeze += ((loud > 0.07 ? std::pow(0.07 / loud, 0.55) : 1.0) - squeeze) * 0.002;
        v = std::tanh(v * squeeze * 2.6) * 1.1;
        a *= 2.5 * squeeze;
        b *= 2.5 * squeeze;
        const double e = echo[turn];
        echo[turn] = (float) echoDull.process(v * 0.5 + e * 0.34);
        turn = (turn + 1) % echo.size();
        const double space = room.process(v * 0.3 + (a + b) * 0.2 + e * 0.2);
#ifdef TUBE_VOICE  // to measure the voice alone
        band.L[i] = band.R[i] = 0.0f;
#endif
        double pump = 1.0;
        if (style == 0 && t >= song.drop && t < song.last) { const double p = std::fmod(t - song.drop, beat) / beat; pump = 0.35 + 0.65 * std::min(1.0, p * 1.7); }
        const double under = 1.0 / (1.0 + loud * 1.6);
        double plain = 0.0;
        if (i < (size_t) n) plain = sound[i] * 0.95;  // as it was said
        const double l = band.L[i] * pump * under + v + a + e * 0.2 + space * (slow ? 0.3 : 0.17) + plain, r = band.R[i] * pump * under + v + b + e * 0.2 - space * (slow ? 0.3 : 0.17) + plain;
        song.left[i] = (float) std::tanh(l * 0.92);
        song.right[i] = (float) std::tanh(r * 0.92);
        const double close = std::min(1.0, (seconds - t) / 0.6);
        song.left[i] *= (float) close;
        song.right[i] *= (float) close;
        top = std::max({ top, std::abs(song.left[i]), std::abs(song.right[i]) });
    }
    for (auto* c : { &song.left, &song.right }) for (auto& v : *c) v *= 0.94f / top;
    return song;
}

// A recording made ready to be sung: without the silences around it, 7 seconds at most, as strong as the music expects. Empty: nobody speaks in there
inline std::vector<float> ready(const std::vector<float>& x, double fs)
{
    const size_t step = (size_t) (fs / 50.0), blocks = x.size() / step;
    if (blocks < 8) return {};
    std::vector<float> loud(blocks);
    for (size_t b = 0; b < blocks; ++b)
    {
        double e = 0.0;
        for (size_t i = b * step; i < (b + 1) * step; ++i) e += (double) x[i] * x[i];
        loud[b] = (float) std::sqrt(e / (double) step);
    }
    auto sorted = loud;
    std::sort(sorted.begin(), sorted.end());
    const float speech = sorted[(size_t) ((double) blocks * 0.96)], floor = std::max(0.004f, speech * 0.08f);  // the strength of the voice, not of a knock on the desk
    size_t first = 0, last = blocks;
    while (first < blocks && loud[first] <= floor) ++first;
    while (last > first && loud[last - 1] <= floor) --last;
    if (last < first + 8) return {};
    const size_t from = first * step - std::min(first * step, (size_t) (fs * 0.1)), to = std::min({ x.size(), last * step + (size_t) (fs * 0.2), from + (size_t) (fs * 7.0) });
    std::vector<float> y(x.begin() + (std::ptrdiff_t) from, x.begin() + (std::ptrdiff_t) to);
    for (auto& v : y) v = std::clamp(v / speech * 0.27f, -0.9f, 0.9f);
    return y;
}
} // namespace vx::tube
