#pragma once
#include "Cut.h"
#include "Reel.h"
#include <functional>
#include <numeric>

// A best-of made by itself, without JUCE or Windows (tested in tests/filter_test.cpp): where the action is in each clip, the beat of the
// music, and what is shown when, so that each cut and each shot falls on a beat
namespace vv
{
struct Moment
{
    double at = 0;    // seconds of the clip
    float force = 0;  // dB above what this clip usually sounds like
    std::vector<float> loud {}, wave {};  // the three seconds around it: how loud, 100 times a second, and the sound itself, 6000 times a second, each hundredth as loud as the others
};

// The strong moments of a clip, strongest first, at least 3 s apart. The player saves a clip just after the action: at equal strength the later one wins
inline std::vector<Moment> moments(const std::vector<int16_t>& pcm, double seconds)
{
    const size_t step = kRate / 20, n = pcm.size() / 2 / step;
    std::vector<float> db(n);
    for (size_t i = 0; i < n; ++i)
    {
        double sum = 0;
        for (size_t k = i * step; k < (i + 1) * step; ++k) { const double x = (pcm[k * 2] + pcm[k * 2 + 1]) / 65536.0; sum += x * x; }
        db[i] = (float) std::max(-60.0, 10 * std::log10(sum / (double) step + 1e-9));
    }
    std::vector<Moment> all, out;
    if (n > 20)
    {
        auto sorted = db;
        std::nth_element(sorted.begin(), sorted.begin() + (int64_t) n / 2, sorted.end());
        const float usual = sorted[n / 2];
        for (size_t i = 0; i + 8 < n; ++i)
        {
            const float after = std::accumulate(db.begin() + (int64_t) i, db.begin() + (int64_t) i + 8, 0.0f) / 8, before = i < 4 ? usual : std::accumulate(db.begin() + (int64_t) i - 4, db.begin() + (int64_t) i, 0.0f) / 4;
            const float force = after - usual + 0.5f * std::max(0.0f, after - before) + 2.0f * (float) i / (float) n;
            if (db[i] > usual + 4 && after > usual + 3) all.push_back({ (double) i / 20, force });
        }
        std::sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.force > b.force; });
        for (auto& m : all)
            if (std::none_of(out.begin(), out.end(), [&](auto& o) { return std::abs(o.at - m.at) < 3; })) out.push_back(m);
    }
    for (auto& m : out)
    {
        const auto from = (size_t) (std::max(0.0, m.at - 1.5) * kRate), to = std::min(pcm.size() / 2, from + 3 * kRate);
        float mean = 0;
        for (size_t i = from; i + 480 <= to; i += 480)
        {
            float sum = 0;
            for (size_t k = i; k < i + 480; k += 8)
            {
                float x = 0;
                for (size_t j = k; j < k + 8; ++j) x += (float) (pcm[j * 2] + pcm[j * 2 + 1]);
                m.wave.push_back(x / 8);
                sum += x * x;
            }
            for (size_t j = m.wave.size() - 60; j < m.wave.size(); ++j) m.wave[j] /= std::sqrt(sum / 60) + 20;  // 20: silence stays silence
            m.loud.push_back(std::log10(sum + 1));
            mean += m.loud.back();
        }
        for (auto& x : m.loud) x -= mean / (float) m.loud.size();
    }
    if (out.empty()) out.push_back({ std::max(0.0, seconds - 4), 0 });  // nothing stands out, or no sound: just before the key was pressed
    return out;
}

// What a player just killed wants to see again: the last strong moment of the last seconds, about as strong as the strongest, slowed
inline Cut killCut(const std::vector<int16_t>& pcm, double seconds)
{
    const auto all = moments(pcm, seconds);
    double at = std::max(0.0, seconds - 2.5);
    float strongest = 0;
    for (auto& m : all)
        if (m.force > 0 && m.at > seconds - 14 && (strongest == 0 || (m.at > at && m.force > strongest - 5))) { at = m.at; strongest = std::max(strongest, m.force); }
    return { std::max(0.0, at - 3.5), std::min(seconds, at + 2), at - 0.7, at + 0.7, 0.35 };
}

// ---------------------------------------------------------------- The music

struct Beat { double length = 0.46, first = 0; };  // seconds from one beat to the next, and the first beat of a bar

// How suddenly the music gets louder, a hundred times a second: the low notes (kick, bass) apart from the rest (snare, hats, voices)
struct Onsets { std::vector<float> low, high; };
inline Onsets onsets(const std::vector<int16_t>& pcm)
{
    const size_t hop = kRate / 100, n = pcm.size() / 2 / hop;
    Onsets o { std::vector<float>(n, 0.0f), std::vector<float>(n, 0.0f) };
    double low = 0, low2 = 0, mid = 0, last[3] {};
    const double kLow = 1 - std::exp(-2 * 3.14159265 * 140 / kRate), kMid = 1 - std::exp(-2 * 3.14159265 * 3000 / kRate);
    for (size_t i = 0; i < n; ++i)
    {
        double e[3] {};
        for (size_t k = i * hop; k < (i + 1) * hop; ++k)
        {
            const double x = (pcm[k * 2] + pcm[k * 2 + 1]) / 65536.0;
            low += (x - low) * kLow; low2 += (low - low2) * kLow; mid += (x - mid) * kMid;
            const double b[] { low2, mid - low, x - mid };
            for (int j = 0; j < 3; ++j) e[j] += b[j] * b[j];
        }
        for (int j = 0; j < 3; ++j)
        {
            const double v = std::pow(e[j] / (double) hop, 0.25), up = i > 0 ? std::max(0.0, v - last[j]) : 0.0;
            (j == 0 ? o.low : o.high)[i] += (float) up;
            last[j] = v;
        }
    }
    for (auto* v : { &o.low, &o.high })
        if (const float mean = std::accumulate(v->begin(), v->end(), 0.0f) / (float) std::max<size_t>(1, n); mean > 0) for (auto& x : *v) x = x / mean - 1;
    return o;
}

// The beat of a music, taken as steady from beginning to end
inline Beat beatOf(const std::vector<int16_t>& pcm)
{
    const auto o = onsets(pcm);
    const int n = (int) o.low.size();
    Beat b;
    if (n < 800) return b;
    std::vector<float> on(o.low);
    for (int i = 0; i < n; ++i) on[(size_t) i] += o.high[(size_t) i];
    std::vector<double> same((size_t) std::min(n / 2, 402), 0.0);
    for (int l = 25; l < (int) same.size(); ++l) { double s = 0; for (int i = l; i < n; ++i) s += on[(size_t) i] * on[(size_t) (i - l)]; same[(size_t) l] = s / (n - l); }
    auto usual = [](double lag) { const double far = std::log2(6000.0 / lag / 122) / 0.6; return std::exp(-0.5 * far * far); };  // most musics are near 122 beats a minute
    double best = -1e9;
    int lag = 46;
    for (int l = 33; l <= 100; ++l)  // 60 to 180 beats a minute
    {
        double s = 0;
        for (int k = 1; k <= 4; ++k)
            if (l * k + 1 < (int) same.size()) s += std::max({ same[(size_t) (l * k - 1)], same[(size_t) (l * k)], same[(size_t) (l * k + 1)] }) / k;
        if (s *= usual(l); s > best) { best = s; lag = l; }
    }
    auto value = [&](const std::vector<float>& v, double t) { const int i = (int) t; const float f = (float) (t - i); return i + 1 < n ? v[(size_t) i] * (1 - f) + v[(size_t) i + 1] * f : 0.0f; };

    // That may be one beat and a half, or two thirds of one: the music is folded on a bar of sixteen steps, and only its true bar comes out sharp.
    // In that bar, the kick likes the first beat and the snare the second and the fourth: this tells where the bar begins
    // (weights tuned on 120 made-up mixes of ten styles: house, rock, trap, phonk, drum and bass, reggaeton, boom bap, drill, techno, pop)
    const double kick[] { 1, 0, 0, 0, 0.2, 0, 0.3, 0, 0.3, 0, 0.3, 0, 0.2, 0, 0, 0 }, snare[] { -0.3, 0, 0, 0, 0.45, 0, 0, 0, 0.45, 0, 0, 0, 0.45, 0, 0, 0 };
    best = -1e9;
    for (const double times : { 1.0, 1.5, 2.0 / 3, 0.75, 4.0 / 3 })
    {
        double p = lag * times, from = 0;
        if (p < 33 || p > 100) continue;
        // The exact length: a hundredth of a second wrong would be four beats off after three minutes. On 24 s first, then on all of it
        for (const int stretch : { std::min(n, 2400), n })
        {
            const double wide = stretch > 2400 ? 0.06 : 1.0, middle = p, step = std::max(0.0005, 0.25 * p / stretch);
            double top = -1e9;
            for (double q = middle - wide; q <= middle + wide; q += step)
                for (double f = 0; f < q; f += 1)
                {
                    double s = 0; int c = 0;
                    for (double t = f; t + 1 < stretch; t += q, ++c) s += value(on, t);
                    if (s / c > top) { top = s / c; p = q; from = f; }
                }
        }
        double low[16] {}, high[16] {}, sharp = 0;
        for (int k = 0; k < 16; ++k)
        {
            int c = 0;
            for (double t = from + k * p / 4; t + 2 < n; t += p * 4, ++c)
            {
                low[k] += std::max({ value(o.low, std::max(0.0, t - 1)), value(o.low, t), value(o.low, t + 1) });
                high[k] += std::max({ value(o.high, std::max(0.0, t - 1)), value(o.high, t), value(o.high, t + 1) });
            }
            low[k] /= std::max(1, c);
            high[k] = high[k] / std::max(1, c) - 0.75 * low[k];  // a kick is heard in the high notes too
        }
        double spread = 0;
        for (auto* v : { low, high })  // both around 0, in the same unit: how much the low notes vary along the bar
        {
            const double middle = std::accumulate(v, v + 16, 0.0) / 16;
            double all = 0;
            for (int k = 0; k < 16; ++k) { v[k] -= middle; all += v[k] * v[k]; }
            all = std::sqrt(all / 16) + 1e-6;
            sharp += all;
            if (v == low) spread = all;
        }
        double fits = -1e9;
        int first = 0;
        for (int r = 0; r < 16; ++r)
        {
            double s = 0;
            for (int k = 0; k < 16; ++k) s += (kick[k] * low[(k + r) % 16] + snare[k] * high[(k + r) % 16]) / spread;
            if (s > fits) { fits = s; first = r; }
        }
        if (const double s = (0.15 * fits + sharp) * usual(p); s > best) { best = s; b.length = p / 100; b.first = std::fmod(from + first * p / 4, p * 4) / 100; }
    }
    return b;
}

// Where to start the music for `seconds` of video: on a bar, where it is loud from there on and quieter just before (its drop)
inline double dropOf(const std::vector<int16_t>& pcm, const Beat& b, double seconds)
{
    const double all = (double) pcm.size() / 2 / kRate, bar = b.length * 4;
    std::vector<double> sum { 0 };  // of the energy, twenty times a second
    for (size_t i = 0; i + kRate / 20 <= pcm.size() / 2; i += kRate / 20)
    {
        double s = 0;
        for (size_t k = i; k < i + kRate / 20; k += 3) { const double x = (pcm[k * 2] + pcm[k * 2 + 1]) / 65536.0; s += x * x; }
        sum.push_back(sum.back() + s);
    }
    auto level = [&](double from, double to) { const auto at = [&](double t) { return (size_t) std::clamp(t * 20, 0.0, (double) sum.size() - 1); }; const auto a = at(from), z = at(to); return z > a ? std::log10((sum[z] - sum[a]) / (double) (z - a) + 1e-6) : -6.0; };
    double best = -1e9, at = std::min(b.first, std::max(0.0, all - seconds));
    for (double t = b.first; t + seconds <= all; t += bar)
        if (const double s = level(t, t + seconds) + 0.35 * (t > bar ? level(t, t + bar) - level(t - bar, t) : 0.0); s > best + 1e-4) { best = s; at = t; }
    return at;
}

// The app's own music, for a player who has none at hand: a drum machine, a low line and a cowbell, 130 beats a minute. Stereo
constexpr double kOwnBeat = 60.0 / 130;
inline std::vector<int16_t> ownMusic(double seconds)
{
    const auto n = (size_t) (seconds * kRate);
    std::vector<float> drums(n, 0.0f), low(n, 0.0f), bell(n, 0.0f);
    uint32_t seed = 7;
    auto noise = [&] { seed = seed * 1664525u + 1013904223u; return (float) (seed >> 16) / 32768.0f - 1.0f; };
    auto play = [&](std::vector<float>& to, double at, double length, auto wave) { const auto from = (size_t) (at * kRate); for (size_t i = 0; i < (size_t) (length * kRate) && from + i < n; ++i) to[from + i] += wave((float) i / kRate); };
    constexpr float turn = 6.2831853f;
    const float line[] { 0, 0, -4, -2 };                                                         // a bar each, in semitones from A
    const int tune[2][16] { { 0, -1, 12, 0, -1, 10, -1, 7, 0, -1, 12, 0, -1, 15, 14, 10 }, { 0, -1, 12, 0, -1, 10, -1, 7, 5, -1, 7, 5, -1, 3, 2, -2 } };
    const double step = kOwnBeat / 4;
    for (int i = 0; i * step < seconds; ++i)
    {
        const int s = i % 16, bar = i / 16;
        const double at = i * step + (s % 2 == 1 ? step * 0.12 : 0.0);
        const float root = 55.0f * std::pow(2.0f, line[bar % 4] / 12.0f);
        if (s == 0 || s == 6 || s == 10 || (s == 14 && bar % 2 == 1))
        {
            float phase = 0;
            play(drums, at, 0.28, [&, phase](float t) mutable { phase += turn * (48 + 150 * std::exp(-t * 38)) / kRate; return 0.95f * std::sin(phase) * std::exp(-t * 9); });
            phase = 0;
            play(low, at, step * 5.5, [&, phase](float t) mutable { phase += turn * root / kRate; return 0.5f * std::tanh(2.6f * std::sin(phase)) * std::min(1.0f, t * 150) * std::exp(-t * 2.4f); });
        }
        if (s == 4 || s == 12) { float was = 0; play(drums, at, 0.2, [&, was](float t) mutable { const float x = noise(), y = x - was; was = x; return 0.42f * y * std::exp(-t * 22) * (t < 0.02f ? 0.5f + 0.5f * std::cos(turn * 95 * t) : 1.0f); }); }
        { float was = 0; const bool open = s % 8 == 6; play(drums, at, open ? 0.12 : 0.045, [&, was](float t) mutable { const float x = noise(), y = x - was; was = x; return (s % 4 == 2 ? 0.17f : 0.09f) * y * std::exp(-t * (open ? 26 : 75)); }); }
        if (const int k = tune[bar % 2][s]; k >= 0)
        {
            const float f = 440.0f * std::pow(2.0f, ((float) k + line[bar % 4]) / 12.0f);
            play(bell, at, 0.26, [=](float t) { auto box = [&](float h) { return std::tanh(3.0f * std::sin(turn * h * t)); }; return 0.13f * (box(f) + 0.8f * box(f * 1.483f)) * std::min(1.0f, t * 900) * (0.75f * std::exp(-t * 26) + 0.25f * std::exp(-t * 8)); });
        }
    }
    std::vector<int16_t> out(n * 2);
    const auto echo = (size_t) (step * 3 * kRate);
    for (size_t i = 0; i < n; ++i)
    {
        const float far = i >= echo ? 0.35f * bell[i - echo] : 0.0f, both = drums[i] + low[i] + bell[i];
        out[i * 2] = (int16_t) std::lround(30000 * std::tanh(0.9f * (both + far)));
        out[i * 2 + 1] = (int16_t) std::lround(30000 * std::tanh(0.9f * (both - far)));
    }
    return out;
}

// ---------------------------------------------------------------- What is shown when

struct Shot { int clip = 0; Cut cut; };

// The clips come in the order they were recorded. The strongest moment opens the video, the second strongest ends it; both last twice as long
// and slow down on the action. Every clip is shown once before one is shown twice. Fewer moments than places: a shorter video
inline std::vector<Shot> planBestOf(const std::vector<std::vector<Moment>>& found, const std::vector<double>& lengths, double beat, double seconds)
{
    struct Pick { int clip; Moment m; };
    const int bar = beat * 4 < 1.5 ? 8 : 4;  // beats a shot lasts: no less than a second and a half
    const auto places = (size_t) std::max(3, (int) std::lround(seconds / (beat * bar)));
    std::vector<Pick> picks;
    for (size_t turn = 0; turn < 12 && picks.size() + 2 < places; ++turn)
    {
        std::vector<Pick> next;
        for (size_t c = 0; c < found.size(); ++c)
            if (turn < found[c].size() && lengths[c] >= beat * bar && (turn == 0 || found[c][turn].force > 6)) next.push_back({ (int) c, found[c][turn] });
        std::stable_sort(next.begin(), next.end(), [](auto& a, auto& b) { return a.m.force > b.m.force; });
        for (auto& p : next) if (picks.size() + 2 < places) picks.push_back(p);
    }
    std::stable_sort(picks.begin(), picks.end(), [](auto& a, auto& b) { return a.m.force > b.m.force; });
    if (picks.size() > 2) { std::rotate(picks.begin() + 1, picks.begin() + 2, picks.end()); std::sort(picks.begin() + 1, picks.end() - 1, [](auto& a, auto& b) { return a.clip != b.clip ? a.clip < b.clip : a.m.at < b.m.at; }); }
    std::vector<Shot> out;
    for (size_t i = 0; i < picks.size(); ++i)
    {
        const auto& p = picks[i];
        const double all = lengths[(size_t) p.clip];
        bool big = i == 0 || i + 1 == picks.size();
        if (big && all < beat * (bar * 2 - 1)) big = false;
        const double lead = beat * (big ? bar : bar / 2), kept = beat * (big ? bar * 2 - 1 : bar);  // big: one beat of the clip takes two, slowed
        Shot s;
        s.clip = p.clip;
        s.cut.start = std::clamp(p.m.at - lead, 0.0, all - kept);
        s.cut.end = s.cut.start + kept;
        if (big) { s.cut.speed = 0.5; s.cut.slowFrom = std::clamp(p.m.at, s.cut.start, s.cut.end - beat); s.cut.slowTo = s.cut.slowFrom + beat; }
        out.push_back(s);
    }
    return out;
}

inline double lengthOf(const std::vector<Shot>& shots) { double t = 0; for (auto& s : shots) t += s.cut.length(); return t; }

// The picture at that moment: a step closer on each cut, a light push on each beat, a short white flash between two shots
inline float closerAt(double sinceCut, double sinceBeat) { return 1.0f + 0.12f * (float) std::exp(-sinceCut * 9) + 0.025f * (float) std::exp(-sinceBeat * 11); }
inline float flashAt(double sinceCut) { return (float) std::max(0.0, 0.55 * (1 - sinceCut / 0.12)); }
inline Pane closer(Pane p, float k) { p.left += p.wide * (1 - 1 / k) / 2; p.top += p.tall * (1 - 1 / k) / 2; p.wide /= k; p.tall /= k; return p; }
inline void whiten(uint8_t* nv12, int w, int h, float k)
{
    if (k <= 0) return;
    uint8_t y[256], c[256];
    for (int i = 0; i < 256; ++i) { y[i] = (uint8_t) std::lround(i + (235 - i) * k); c[i] = (uint8_t) std::lround(i + (128 - i) * k); }
    const size_t n = (size_t) w * (size_t) h;
    for (size_t i = 0; i < n; ++i) nv12[i] = y[nv12[i]];
    for (size_t i = n; i < n * 3 / 2; ++i) nv12[i] = c[nv12[i]];
}

// The sound of the whole video: each shot's own (cutSound), brought to the same strength, over the music (from its first sample; may be empty)
inline std::vector<int16_t> mixBestOf(const std::vector<std::vector<int16_t>>& parts, const std::vector<int16_t>& music)
{
    std::vector<float> all;
    for (auto& x : parts)
    {
        int most = 1;
        for (auto v : x) most = std::max(most, std::abs((int) v));
        const float gain = std::min(5.0f, 24000.0f / (float) most) * (music.empty() ? 1.0f : 0.62f);
        const size_t frames = x.size() / 2;
        for (size_t i = 0; i < frames; ++i)
        {
            const float k = gain * std::min({ 1.0f, (float) i / 480, (float) (frames - i) / 480 });  // a hundredth of a second to come and to go, or each cut would click
            all.push_back(k * x[i * 2]);
            all.push_back(k * x[i * 2 + 1]);
        }
    }
    std::vector<int16_t> out(all.size());
    for (size_t i = 0; i < out.size(); ++i)
    {
        const float m = i < music.size() ? 0.62f * music[i] : 0.0f, end = std::min(1.0f, (float) (out.size() - i) / kRate);  // the last half second goes away
        out[i] = (int16_t) std::lround(32000 * std::tanh(end * (all[i] + m) / 32000));
    }
    return out;
}

// The same scene, kept in two clips? Its loudness first (cut short at the start of a clip, it may come early), then the sound itself, quiet parts included: the same shot of the same gun has another scene around it
inline bool sameScene(const Moment& a, const Moment& b)
{
    auto alike = [](const std::vector<float>& x, const std::vector<float>& y, int lag)
    {
        double xx = 0, yy = 0, xy = 0;
        for (int i = std::max(0, -lag); i < (int) x.size() && i + lag < (int) y.size(); ++i) { const double p = x[(size_t) i], q = y[(size_t) (i + lag)]; xx += p * p; yy += q * q; xy += p * q; }
        return xx > 0 && yy > 0 ? xy / std::sqrt(xx * yy) : 0.0;
    };
    double most = 0.8;
    int at = 1000;
    for (int lag = -150; lag <= 150; ++lag) if (const double k = alike(a.loud, b.loud, lag); k > most) { most = k; at = lag; }
    if (at == 1000) return false;
    for (int lag = at * 60 - 90; lag <= at * 60 + 90; ++lag) if (std::abs(alike(a.wave, b.wave, lag)) > 0.8) return true;  // twins, however compressed: 0.99; two scenes: 0.67 at most
    return false;
}

// Two clips kept one after the other show the same seconds: a moment already in an earlier one is dropped
inline void dropTwins(std::vector<std::vector<Moment>>& found)
{
    for (size_t c = 1; c < found.size(); ++c)
        found[c].erase(std::remove_if(found[c].begin(), found[c].end(), [&](auto& m)
        {
            for (size_t o = 0; o < c; ++o)
                for (auto& x : found[o]) if (sameScene(x, m)) return true;
            return false;
        }), found[c].end());
}

// ---------------------------------------------------------------- One picture

struct Scene
{
    bool bands = false;      // the whole picture between two blurred bands, instead of its middle filling the video
    double sinceCut = 9, sinceBeat = 9;
    const Table* filter = nullptr;
};

// share: draws those panes, on several threads or not
inline void paintBestOf(const Nv12& s, const Scene& c, uint8_t* out, int W, int H, const std::function<void(const std::vector<std::pair<Nv12, Pane>>&)>& share)
{
    const float k = closerAt(c.sinceCut, c.sinceBeat);
    if (c.bands)
    {
        constexpr int sw = 54, sh = 96;
        const auto soft = haze(s, sw, sh, c.filter);
        const int tall = std::min(H, H * 11 / 25) & ~1, top = (H - tall) / 2 & ~1;  // a little taller than the whole picture: its sides go, it gets larger
        share({ { Nv12 { soft.data(), soft.data() + sw * sh, sw, sw, sh }, Pane { 0, 0, W, H, 0, 0, (float) sw, (float) sh } }, { s, closer(fill(0, top, W, tall, s.w, s.h, c.filter), k) } });
    }
    else share({ { s, closer(fill(0, 0, W, H, s.w, s.h, c.filter), k) } });
    whiten(out, W, H, flashAt(c.sinceCut));
}
}
