#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

// Words that set something off: the player says one three times, and each time it is said alone, it is recognised.
// A small network turns a word into 96 numbers, near each other for the same word: it knows no dictionary, so any language or noise will do.
// All on this PC. Without JUCE (tested in tests/words_test.cpp)
namespace vx::words
{
constexpr float kFire = 0.63f, kSame = 0.50f;  // how alike to be the word, and for two takes to be the same one: measured on 120 people
constexpr int kRate = 16000, kHop = 160, kWin = 400, kFft = 512, kMel = 32, kFrames = 98, kSize = 96;
using Print = std::array<float, kSize>;      // what a word looks like, length 1
using Picture = std::array<uint8_t, kFrames * kMel>;  // one second of sound
using Row = std::array<uint8_t, kMel>;

// 25 ms of sound at 16 kHz -> how loud each of 32 bands is, one step being 0.4 dB
class Ear
{
public:
    Ear()
    {
        const double pi = 3.14159265358979323846;
        for (int i = 0; i < kWin; ++i) window[(size_t) i] = (float) (0.5 - 0.5 * std::cos(2.0 * pi * i / (kWin - 1)));
        for (int i = 0; i < kFft / 2; ++i) { turnRe[(size_t) i] = (float) std::cos(2.0 * pi * i / kFft); turnIm[(size_t) i] = (float) -std::sin(2.0 * pi * i / kFft); }
        auto mel = [](double hz) { return 2595.0 * std::log10(1.0 + hz / 700.0); };
        const double from = mel(80.0), to = mel(7200.0);
        for (int b = 0; b < kMel + 2; ++b) edge[(size_t) b] = (float) (700.0 * (std::pow(10.0, (from + (to - from) * b / (kMel + 1)) / 2595.0) - 1.0) * kFft / kRate);
    }
    void of(const float* x, uint8_t* out) const  // kWin samples in, kMel bands out
    {
        std::array<float, kFft> re {}, im {};
        for (int i = 0; i < kWin; ++i) re[reversed(i)] = (x[i] - (i > 0 ? 0.97f * x[i - 1] : 0.0f)) * window[(size_t) i];
        for (int len = 2; len <= kFft; len *= 2)
            for (int a = 0, half = len / 2, step = kFft / len; a < kFft; a += len)
                for (int k = 0; k < half; ++k)
                {
                    const size_t p = (size_t) (a + k), q = p + (size_t) half, t = (size_t) (k * step);
                    const float r = re[q] * turnRe[t] - im[q] * turnIm[t], i = re[q] * turnIm[t] + im[q] * turnRe[t];
                    re[q] = re[p] - r; im[q] = im[p] - i; re[p] += r; im[p] += i;
                }
        std::array<float, kMel> band {};
        for (int k = 1, first = 0; k < kFft / 2; ++k)
        {
            const float power = re[(size_t) k] * re[(size_t) k] + im[(size_t) k] * im[(size_t) k], at = (float) k;
            while (first < kMel && at >= edge[(size_t) first + 2]) ++first;
            for (int b = first; b < kMel && at > edge[(size_t) b]; ++b)
            {
                const float lo = edge[(size_t) b], mid = edge[(size_t) b + 1], hi = edge[(size_t) b + 2];
                band[(size_t) b] += power * (at < mid ? (at - lo) / (mid - lo) : (hi - at) / (hi - mid));
            }
        }
        for (int b = 0; b < kMel; ++b) out[b] = (uint8_t) std::clamp(2.5f * (10.0f * std::log10(band[(size_t) b] + 1e-9f) + 65.0f), 0.0f, 255.0f);
    }

private:
    static size_t reversed(int i) { size_t r = 0; for (int b = 0; b < 9; ++b) r |= (size_t) ((i >> b) & 1) << (8 - b); return r; }
    std::array<float, kWin> window;
    std::array<float, kFft / 2> turnRe, turnIm;
    std::array<float, kMel + 2> edge;
};

// The network. Its file is a list of layers: seven numbers, then for each output one scale, one offset and its weights (8 bits)
class Net
{
public:
    bool load(const void* data, size_t size)
    {
        auto* at = (const uint8_t*) data;
        const auto* end = at + size;
        layers.clear();
        while (end - at >= 28)
        {
            Layer l;
            std::memcpy(l.n, at, 28);
            at += 28;
            for (int v : l.n) if (v < 0 || v > 1024) return false;
            if (l.in() < 1 || l.out() < 1 || l.groups() < 1 || l.high() < 1 || l.wide() < 1 || l.down() < 1 || l.along() < 1 || l.in() % l.groups() != 0) return false;
            const size_t each = (size_t) (l.in() / l.groups() * l.high() * l.wide()), all = (size_t) l.out() * (8 + each);
            if ((size_t) (end - at) < all) return false;
            for (int o = 0; o < l.out(); ++o)
            {
                float scale, offset;
                std::memcpy(&scale, at, 4);
                std::memcpy(&offset, at + 4, 4);
                at += 8;
                l.offset.push_back(offset);
                for (size_t k = 0; k < each; ++k) l.weight.push_back(scale * (float) (int8_t) at[k]);
                at += each;
            }
            layers.push_back(std::move(l));
        }
        return at == end && layers.size() > 3 && layers.back().out() == kSize;
    }

    Print of(const Picture& p) const
    {
        Map x { 1, kMel, kFrames, std::vector<float>((size_t) (kMel * kFrames)) };
        // Nothing lower than 44 dB under the top: a clean silence and a noisy one look the same
        const int floor = std::max(0, *std::max_element(p.begin(), p.end()) - 110);
        float mean = 0.0f;
        for (auto v : p) mean += (float) std::max<int>(floor, v);
        mean /= (float) p.size();
        for (int t = 0; t < kFrames; ++t) for (int b = 0; b < kMel; ++b) x.v[(size_t) (b * kFrames + t)] = ((float) std::max<int>(floor, p[(size_t) (t * kMel + b)]) - mean) / 40.0f;
        for (size_t i = 0; i < layers.size(); ++i)
        {
            const auto& l = layers[i];
            // Two layers that keep the size: what goes in is added to what comes out
            const auto keeps = [](const Layer& k) { return k.high() == 3 && k.in() == k.out() && k.down() == 1 && k.along() == 1; };
            if (i + 2 < layers.size() && keeps(l) && keeps(layers[i + 1]))
            {
                auto y = run(layers[++i], run(l, x, true), true);
                if (y.v.size() == x.v.size()) for (size_t k = 0; k < y.v.size(); ++k) y.v[k] += x.v[k];
                x = std::move(y);
            }
            else x = run(l, x, l.high() != 2);  // the last one sees everything at once
        }
        Print out {};
        float len = 1e-9f;
        for (size_t k = 0; k < out.size() && k < x.v.size(); ++k) { out[k] = x.v[k]; len += out[k] * out[k]; }
        for (auto& v : out) v /= std::sqrt(len);
        return out;
    }

private:
    struct Layer
    {
        int32_t n[7];  // in, out, high, wide, step down, step along, groups
        std::vector<float> weight, offset;
        int in() const { return n[0]; } int out() const { return n[1]; } int high() const { return n[2]; } int wide() const { return n[3]; }
        int down() const { return n[4]; } int along() const { return n[5]; } int groups() const { return n[6]; }
    };
    struct Map { int c, h, w; std::vector<float> v; };

    static Map run(const Layer& l, const Map& x, bool bend)
    {
        const int per = l.in() / l.groups(), many = l.out() / l.groups();
        const bool whole = l.high() == x.h && l.wide() == x.w;  // the layer that sees all of it at once
        const int ph = whole ? 0 : l.high() / 2, pw = whole ? 0 : l.wide() / 2;
        Map y { l.out(), whole ? 1 : (x.h + 2 * ph - l.high()) / l.down() + 1, whole ? 1 : (x.w + 2 * pw - l.wide()) / l.along() + 1, {} };
        y.v.assign((size_t) (y.c * y.h * y.w), 0.0f);
        if (x.c != l.in()) return y;
        for (int o = 0; o < y.c; ++o)
        {
            float* to = &y.v[(size_t) (o * y.h * y.w)];
            std::fill(to, to + y.h * y.w, l.offset[(size_t) o]);
            for (int p = 0; p < per; ++p)
            {
                const float* from = &x.v[(size_t) ((o / many * per + p) * x.h * x.w)];
                const float* k = &l.weight[(size_t) ((o * per + p) * l.high() * l.wide())];
                for (int a = 0; a < l.high(); ++a)
                    for (int b = 0; b < l.wide(); ++b)
                    {
                        const float w = k[a * l.wide() + b];
                        for (int i = 0; i < y.h; ++i)
                        {
                            const int r = i * l.down() + a - ph;
                            if (r < 0 || r >= x.h) continue;
                            const int first = std::max(0, (pw - b + l.along() - 1) / l.along()), last = std::min(y.w - 1, (x.w - 1 + pw - b) / l.along());
                            for (int j = first; j <= last; ++j) to[i * y.w + j] += w * from[r * x.w + j * l.along() + b - pw];
                        }
                    }
            }
            if (bend) for (int i = 0; i < y.h * y.w; ++i) to[i] = std::max(0.0f, to[i]);
        }
        return y;
    }
    std::vector<Layer> layers;
};

inline float alike(const Print& a, const Print& b) { float s = 0.0f; for (size_t i = 0; i < a.size(); ++i) s += a[i] * b[i]; return s; }

// Any rate down to 16 kHz: what 16 kHz cannot hold is cut first
class Down
{
public:
    void prepare(double fs)
    {
        step = fs / kRate;
        next = 0.0;
        h = {};
        z = {};
        const double w = 2.0 * 3.14159265358979323846 * 7000.0 / fs, c = std::cos(w);
        const double q[3] { 0.5176, 0.7071, 1.9319 };  // a steep, flat filter in three steps
        for (size_t i = 0; i < 3; ++i)
        {
            const double a = std::sin(w) / (2.0 * q[i]), n = 1.0 / (1.0 + a);
            k[i] = { (1.0 - c) * 0.5 * n, -2.0 * c * n, (1.0 - a) * n };
        }
    }
    template <typename F> void push(double x, F&& out)
    {
        if (step > 1.1)
            for (size_t i = 0; i < 3; ++i)
            {
                const auto [b, a1, a2] = k[i];
                const double y = b * x + z[i][0];
                z[i][0] = 2.0 * b * x - a1 * y + z[i][1];
                z[i][1] = b * x - a2 * y;
                x = y;
            }
        h = { h[1], h[2], h[3], x };
        for (; next < 1.0; next += step)  // between h[1] and h[2]
        {
            const double t = next, a = h[2] - h[0], d = h[1] - h[2];
            out((float) (h[1] + t * (0.5 * a + t * (-2.5 * h[1] + h[0] + 2.0 * h[2] - 0.5 * h[3] + t * (1.5 * d + 0.5 * (h[3] - h[0]))))));
        }
        next -= 1.0;
    }

private:
    double step = 3.0, next = 0.0;
    std::array<double, 4> h {};
    std::array<std::array<double, 3>, 3> k {};
    std::array<std::array<double, 2>, 3> z {};
};

// Nobody talks most of the time: nothing is worked out then. What came just before is kept, a word starts softly
class Doze
{
public:
    template <class Hear> void push(const std::vector<float>& x, Hear&& hear)  // a few hundredths of a second at a time
    {
        if (x.empty()) return;
        double e = 1e-8;
        for (float v : x) e += (double) v * v / (double) x.size();
        const auto loud = (float) (10.0 * std::log10(e));
        floor = std::min(loud, floor + 0.1f);
        if (loud > std::max(floor + 5.0f, -65.0f)) awake = 24;
        before.push_back(x);
        if (awake == 0) { if (before.size() > 6) before.erase(before.begin()); return; }
        --awake;
        for (auto& b : before) for (float v : b) hear(v);
        before.clear();
    }

private:
    std::vector<std::vector<float>> before;
    float floor = -60.0f;
    int awake = 0;
};

// Cuts what the microphone hears into things said on their own: a silence, something short, a silence
class Cutter
{
public:
    std::function<void(const Picture&)> said;
    static constexpr int kPause = 24, kShort = 12, kLong = 170, kEdge = 5;  // in frames of 10 ms

    void push(const float* x, int n)  // at kRate
    {
        for (int i = 0; i < n; ++i)
        {
            buf.push_back(x[i]);
            if ((int) buf.size() < kWin) continue;
            frame();
            buf.erase(buf.begin(), buf.begin() + kHop);
        }
    }
    void clear() { buf.clear(); rows.clear(); on = false; quiet = 0; floor = -60.0f; }
    float level() const { return loud; }  // dB
    bool talking() const { return on; }

    // `n` rows in the middle of one silent second; longer than a second: squeezed into it
    static Picture picture(const std::vector<Row>& r)
    {
        Picture p;
        const int n = (int) r.size();
        Row low;
        low.fill(255);
        for (auto& row : r) for (size_t b = 0; b < low.size(); ++b) low[b] = std::min(low[b], row[b]);
        const int from = std::max(0, (kFrames - n) / 2);
        for (int t = 0; t < kFrames; ++t)
        {
            const Row* a = &low; const Row* b = &low;
            float f = 0.0f;
            if (n > kFrames) { const float at = (float) t * (float) (n - 1) / (float) (kFrames - 1); const int i = std::min((int) at, n - 2); a = &r[(size_t) i]; b = a + 1; f = at - (float) i; }
            else if (t >= from && t < from + n) a = b = &r[(size_t) (t - from)];
            for (size_t k = 0; k < kMel; ++k) p[(size_t) t * kMel + k] = (uint8_t) std::lround((float) (*a)[k] + f * ((float) (*b)[k] - (float) (*a)[k]));
        }
        return p;
    }

private:
    void frame()
    {
        double e = 1e-8;
        for (int i = 0; i < kWin; ++i) e += buf[(size_t) i] * buf[(size_t) i] / kWin;
        loud = (float) (10.0 * std::log10(e));
        floor = loud < floor ? std::max(-70.0f, loud) : floor + (on ? 0.005f : 0.05f);  // follows the noise of the room up, 5 dB a second
        Row row;
        ear.of(buf.data(), row.data());
        rows.push_back(row);
        const float limit = std::max({ floor + 10.0f, -55.0f, on ? top - 32.0f : -200.0f });
        if (!on)
        {
            starting = loud > limit ? starting + 1 : 0;
            if (starting >= 3) { on = true; top = loud; quiet = 0; }
            else if ((int) rows.size() > kEdge + 3) rows.erase(rows.begin(), rows.end() - (kEdge + 3));
            return;
        }
        top = std::max(top, loud);
        quiet = loud > limit ? 0 : quiet + 1;
        if ((int) rows.size() > kLong + kEdge * 2 + kPause) long_ = true;
        if (long_ && rows.size() > 8) rows.resize(8);
        if (quiet < kPause) return;
        const int n = (int) rows.size() - quiet;  // up to the last loud frame
        if (!long_ && n - kEdge >= kShort) { rows.resize((size_t) std::min((int) rows.size(), n + kEdge)); if (said) said(picture(rows)); }
        rows.clear();
        on = long_ = false;
        starting = quiet = 0;
    }
    Ear ear;
    std::vector<float> buf;
    std::vector<Row> rows;
    float loud = -80.0f, floor = -60.0f, top = -80.0f;
    int starting = 0, quiet = 0;
    bool on = false, long_ = false;
};
} // namespace vx::words
