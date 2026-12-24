#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <regex>
#include <string>
#include <vector>

// Screen filter maths, without JUCE (tested in tests/filter_test.cpp).
// Two parts, as Windows applies them: a 3x3 colour matrix (saturation, hue) on the desktop image,
// then a per-channel tone curve (everything else) in the monitor's gamma ramp.
namespace vv
{
enum Id { brightness, contrast, exposure, gamma, hue, saturation, vibrance,
          shadows, darks, highlights, dehaze, clarity, blacks, midtones, whites,
          temperature, tint, red, green, blue, count };

struct Param { const char* key; const char* label; float lo, hi, def; };

inline const std::array<Param, count> params {{
    { "brightness", "Luminosité", -100, 100, 0 }, { "contrast", "Contraste", -100, 100, 0 },
    { "exposure", "Exposition", -100, 100, 0 }, { "gamma", "Gamma", 0.5f, 2.0f, 1 },
    { "hue", "Rotation de la teinte", 0, 360, 0 },
    { "saturation", "Saturation", -100, 150, 0 }, { "vibrance", "Vibrance", -100, 150, 0 },
    { "shadows", "Détails des ombres", -100, 100, 0 }, { "darks", "Zones sombres", -100, 100, 0 },
    { "highlights", "Hautes lumières", -100, 100, 0 }, { "dehaze", "Réduction du voile", -100, 100, 0 },
    { "clarity", "Clarté", -100, 100, 0 },
    { "blacks", "Noirs", -100, 100, 0 }, { "midtones", "Tons moyens", -100, 100, 0 }, { "whites", "Blancs", -100, 100, 0 },
    { "temperature", "Température", -100, 100, 0 }, { "tint", "Teinte", -100, 100, 0 },
    { "red", "Rouge", -100, 100, 0 }, { "green", "Vert", -100, 100, 0 }, { "blue", "Bleu", -100, 100, 0 },
}};

struct Section { const char* title; int first, end; };
inline const std::array<Section, 6> sections {{
    { "Basique", brightness, saturation }, { "Couleur", saturation, shadows }, { "Visibilité", shadows, blacks },
    { "Tonalité", blacks, temperature }, { "Balance des blancs", temperature, red }, { "Canaux RVB", red, count },
}};

using Values = std::array<float, count>;

inline Values defaults()
{
    Values v {};
    for (int i = 0; i < count; ++i) v[i] = params[i].def;
    return v;
}

inline float clamp01(float x) { return std::clamp(x, 0.0f, 1.0f); }

// Tone curve shared by the three channels: input level 0..1 -> output 0..1
inline float tone(const Values& v, float x)
{
    auto k = [&](int i) { return v[i] / 100.0f; };
    x *= std::exp2(k(exposure) * 2.0f);                         // +-2 stops
    x += k(brightness) * 0.25f;
    x = clamp01((x - 0.5f) * std::exp2(k(contrast)) + 0.5f);   // x0.5 to x2 around mid-grey
    const float haze = k(dehaze) * 0.1f;                         // moves the black point: + clears haze, - adds it
    x = clamp01((x - haze) / (1.0f - haze));
    // shortcut: shadows, darks, highlights and clarity are global curves, not local (per-area) contrast like a photo editor;
    // a real local version needs a GPU pass on the captured screen
    x += k(shadows) * x * (1 - x) * (1 - x);
    x += k(darks) * 2.0f * x * std::pow(1 - x, 4.0f);
    x += k(highlights) * x * x * (1 - x);
    x += k(clarity) * 2.0f * (x - 0.5f) * x * (1 - x);
    x = clamp01(x);
    x = clamp01(x + k(blacks) * 0.15f * (1 - x));                // lift
    x = std::pow(x, std::exp2(-k(midtones) * 0.6f));             // gamma of the mids
    x = clamp01(x * (1 + k(whites) * 0.25f));                    // gain
    return std::pow(x, 1.0f / v[gamma]);
}

// Per-channel gains: white balance, then the RGB channel sliders
inline std::array<float, 3> gains(const Values& v)
{
    auto k = [&](int i) { return v[i] / 100.0f; };
    return { (1 + 0.2f * k(temperature)) * (1 + 0.4f * k(red)),
             (1 - 0.15f * k(tint)) * (1 + 0.4f * k(green)),
             (1 - 0.2f * k(temperature)) * (1 + 0.4f * k(blue)) };
}

using Ramp = std::array<std::array<float, 256>, 3>;

// 256 levels per channel, never decreasing (a brighter input never comes out darker)
inline Ramp ramp(const Values& v)
{
    const auto g = gains(v);
    Ramp r {};
    for (int i = 0; i < 256; ++i)
    {
        const float y = tone(v, (float) i / 255.0f);
        for (int c = 0; c < 3; ++c) r[c][i] = clamp01(y * g[c]);
    }
    for (auto& ch : r)
        for (int i = 1; i < 256; ++i) ch[i] = std::max(ch[i], ch[i - 1]);
    return r;
}

// How many times more colourful than the source: 1 = untouched, 0 = grey
// shortcut: vibrance is half-strength saturation; the real one spares already-saturated colours, which a matrix can't do
inline float saturationFactor(const Values& v) { return std::max(0.0f, 1.0f + v[saturation] / 100.0f + 0.5f * v[vibrance] / 100.0f); }

// The graphics driver's own saturation setting: lowest = grey, default = untouched, highest = twice the colour
inline int driverLevel(float s, int lo, int def, int hi)
{
    s = std::clamp(s, 0.0f, 2.0f);
    return (int) std::lround(s < 1 ? lo + s * (def - lo) : def + (s - 1) * (hi - def));
}
inline float driverFactor(int level, int lo, int def, int hi)
{
    return level < def ? (float) (level - lo) / (def - lo) : 1.0f + (float) (level - def) / (hi - def);
}
// Usable for this factor? NVIDIA's older scale starts at its neutral (0, 0..63): it can add colour, not take it away
inline bool driverCan(float s, int lo, int def, int hi) { return lo <= def && def < hi && (s >= 1 || lo < def); }

using Matrix = std::array<float, 9>;  // row-major, out = M * in

// Hue rotation about the grey axis, times saturation (same weights as SVG feColorMatrix): greys stay grey
inline Matrix matrix(const Values& v)
{
    const float s = saturationFactor(v);
    const float a = v[hue] * 3.14159265f / 180.0f, c = std::cos(a), n = std::sin(a);
    const float w[3] = { 0.213f, 0.715f, 0.072f };
    const Matrix h { 0.213f + c * 0.787f - n * 0.213f, 0.715f - c * 0.715f - n * 0.715f, 0.072f - c * 0.072f + n * 0.928f,
                     0.213f - c * 0.213f + n * 0.143f, 0.715f + c * 0.285f + n * 0.140f, 0.072f - c * 0.072f - n * 0.283f,
                     0.213f - c * 0.213f - n * 0.787f, 0.715f - c * 0.715f + n * 0.715f, 0.072f + c * 0.928f + n * 0.072f };
    Matrix m {};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            for (int k = 0; k < 3; ++k)
                m[i * 3 + j] += h[i * 3 + k] * ((1 - s) * w[j] + (k == j ? s : 0.0f));
    return m;
}

// A copy of the screen (VX Live, clips) already holds Windows' colour effect, never the driver's saturation nor the light: what is
// left of v to put on it. there: what that effect was
inline Values uncopied(Values v, const Values& there)
{
    v[saturation] = (saturationFactor(v) / std::max(0.05f, saturationFactor(there)) - 1.0f) * 100.0f;
    v[vibrance] = 0.0f;
    v[hue] -= there[hue];
    return v;
}

inline bool isIdentity(const Matrix& m)
{
    for (int i = 0; i < 9; ++i)
        if (std::abs(m[i] - (i % 4 == 0 ? 1.0f : 0.0f)) > 1e-4f) return false;
    return true;
}

inline Matrix times(const Matrix& a, const Matrix& b)
{
    Matrix m {};
    for (int i = 0; i < 9; ++i)
        for (int k = 0; k < 3; ++k) m[(size_t) i] += a[(size_t) (i / 3 * 3 + k)] * b[(size_t) (k * 3 + i % 3)];
    return m;
}

// Colour blindness: what an eye without its red, green or blue cones sees (Machado, Oliveira and Fernandes, 2009, full strength)
enum Blind { seesAll, noRed, noGreen, noBlue };
inline Matrix blindEye(int kind)
{
    switch (kind)
    {
        case noRed: return { 0.152286f, 1.052583f, -0.204868f, 0.114503f, 0.786281f, 0.099216f, -0.003882f, -0.048116f, 1.051998f };
        case noGreen: return { 0.367322f, 0.860646f, -0.227968f, 0.280085f, 0.672501f, 0.047413f, -0.011820f, 0.042940f, 0.968881f };
        case noBlue: return { 1.255528f, -0.076749f, -0.178779f, -0.078411f, 0.930809f, 0.147602f, 0.004733f, 0.691367f, 0.303900f };
        default: return { 1, 0, 0, 0, 1, 0, 0, 0, 1 };
    }
}
// What that eye loses is moved onto the colours it still tells apart (Fidaner's correction). Greys stay grey
// shortcut: the simulation is meant for linear light and Windows' colour effect works on the screen's own values; a true one needs a GPU pass
inline Matrix helpBlind(int kind)
{
    auto lost = blindEye(kind);
    for (int i = 0; i < 9; ++i) lost[(size_t) i] = (i % 4 == 0 ? 1.0f : 0.0f) - lost[(size_t) i];
    auto m = times(kind == noBlue ? Matrix { 1, 0, 0.7f, 0, 1, 0.7f, 0, 0, 0 } : Matrix { 0, 0, 0, 0.7f, 1, 0, 0.7f, 0, 1 }, lost);
    for (int i = 0; i < 9; i += 4) m[(size_t) i] += 1.0f;
    return m;
}

// The profile code in what someone pasted ("vx 7k2m", "7K2M", a video's whole description), as the site knows it; "" without one
inline std::string profileCode(const std::string& text)
{
    static const std::regex inText("\\bVX[- ]?([A-Z2-9]{4})\\b", std::regex::icase), alone("\\s*([A-Z2-9]{4})\\s*", std::regex::icase);
    std::smatch m;
    if (!std::regex_search(text, m, inText) && !std::regex_match(text, m, alone)) return {};
    auto code = "VX-" + m[1].str();
    for (auto& c : code) if (c >= 'a' && c <= 'z') c = (char) (c - 32);
    return code;
}

// The filter as a colour table for OBS ("Appliquer une LUT"): the .cube format, red goes fastest
inline std::string cube(const Matrix& m, const Ramp& r, int n = 64)
{
    std::string out = "TITLE \"VX Optic\"\nLUT_3D_SIZE " + std::to_string(n) + "\n";
    out.reserve((size_t) (n * n * n * 27 + 64));
    for (int i = 0; i < n * n * n; ++i)
    {
        const float in[3] = { (float) (i % n) / (float) (n - 1), (float) (i / n % n) / (float) (n - 1), (float) (i / n / n) / (float) (n - 1) };
        for (size_t c = 0; c < 3; ++c)
        {
            const float x = clamp01(m[c * 3] * in[0] + m[c * 3 + 1] * in[1] + m[c * 3 + 2] * in[2]) * 255.0f;
            const auto k = (size_t) std::min(254.0f, x);
            char text[16];
            std::snprintf(text, sizeof text, "%.6f%c", r[c][k] + (r[c][k + 1] - r[c][k]) * (x - (float) k), c < 2 ? ' ' : '\n');
            out += text;
        }
    }
    return out;
}

// One pixel through the whole filter, in the screen's order: matrix, then ramp (for the image previews)
inline void pixel(const Matrix& m, const Ramp& r, unsigned char& R, unsigned char& G, unsigned char& B)
{
    const float in[3] = { R / 255.0f, G / 255.0f, B / 255.0f };
    unsigned char* out[3] = { &R, &G, &B };
    for (int c = 0; c < 3; ++c)
    {
        const float x = clamp01(m[c * 3] * in[0] + m[c * 3 + 1] * in[1] + m[c * 3 + 2] * in[2]);
        *out[c] = (unsigned char) std::lround(r[c][(size_t) std::lround(x * 255.0f)] * 255.0f);
    }
}

// The same as pixel() with everything worked out beforehand, for whole images
struct Table
{
    // The three colours are added up at once: 21 bits each, the last 8 after the point, from kZero so that no sum is below 0
    static constexpr int kLane = 21, kPoint = 8, kZero = 2048, kSize = 8192;
    Table(const Matrix& m, const Ramp& r) : out(3 * kSize)
    {
        for (int from = 0; from < 3; ++from)
            for (int i = 0; i < 256; ++i)
            {
                int64_t all = 0;
                for (int c = 0; c < 3; ++c)
                    all += (std::lround(m[(size_t) (c * 3 + from)] * (float) (i << kPoint)) + (from == 0 ? (kZero << kPoint) + (1 << (kPoint - 1)) : 0)) * ((int64_t) 1 << (kLane * c));
                part[from][i] = (uint64_t) all;
            }
        for (int c = 0; c < 3; ++c)
            for (int i = 0; i < kSize; ++i) out[(size_t) (c * kSize + i)] = (unsigned char) std::lround(r[(size_t) c][(size_t) std::clamp(i - kZero, 0, 255)] * 255.0f);
    }
    uint64_t sum(int R, int G, int B) const { return part[0][R] + part[1][G] + part[2][B]; }
    unsigned char of(uint64_t sum, int c) const { return out[(size_t) c * kSize + ((sum >> (kLane * c + kPoint)) & (kSize - 1))]; }
    unsigned char operator()(int c, int R, int G, int B) const { return of(sum(R, G, B), c); }
    uint64_t part[3][256];
    std::vector<unsigned char> out;
};

// Built-in profiles: only the values that differ from the defaults
struct Preset { const char* name; std::array<std::pair<Id, float>, 7> set; };
inline const std::array<Preset, 8> presets {{
    { "Cinéma argentique", {{ { contrast, 15 }, { saturation, -15 }, { shadows, 10 }, { highlights, -10 }, { blacks, 20 }, { whites, -8 }, { temperature, 12 } }} },
    { "Jeu", {{ { shadows, 45 }, { darks, 30 }, { brightness, 5 }, { vibrance, 25 }, { saturation, 10 }, { clarity, 20 }, { highlights, -10 } }} },
    { "Chaud", {{ { temperature, 35 }, { tint, 5 } }} },
    { "Froid", {{ { temperature, -35 } }} },
    { "Vif", {{ { saturation, 35 }, { vibrance, 30 }, { contrast, 12 } }} },
    { "Désaturé", {{ { saturation, -60 }, { contrast, 8 } }} },
    { "Mode nuit", {{ { brightness, -10 }, { temperature, 60 }, { blue, -25 } }} },
    // No lift (brightness, blacks): it lays a grey veil that hides as much as the rest reveals
    { "Rust nuit", {{ { shadows, 60 }, { darks, 85 }, { gamma, 1.25f }, { vibrance, 15 } }} },
}};

// Free (Basic) account: the Visibilité, Tonalité and Balance des blancs sections are Premium, colour stops at +50
inline bool premiumParam(int id) { return id >= shadows && id < red; }
inline bool premiumPreset(const std::string& name) { return name == "Mode nuit" || name == "Rust nuit"; }
// colourCap: how far saturation and vibrance go: 50 Basic, 62 Booster, 120 Streamer, 150 Premium, Staff and Creator
inline Values capped(Values v, float colourCap)
{
    v[saturation] = std::min(v[saturation], colourCap);
    v[vibrance] = std::min(v[vibrance], colourCap);
    return v;
}
inline Values basic(Values v, float colourCap = 50.0f)
{
    for (int i = shadows; i < red; ++i) v[i] = params[i].def;
    return capped(v, colourCap);
}

inline Values presetValues(const Preset& p)
{
    Values v = defaults();
    for (auto& [id, value] : p.set)
        if (value != 0) v[id] = value;
    return v;
}
} // namespace vv
