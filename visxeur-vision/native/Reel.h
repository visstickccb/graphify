#pragma once
#include "Auto.h"
#include <vector>

// A clip seen through the filter, picture by picture, without JUCE or Windows (tested in tests/filter_test.cpp).
// A video's picture is NV12: a plane of lightness, then both colours at half the size. BT.709, levels from 16 to 235
namespace vv
{
struct Nv12 { const uint8_t *y, *uv; int pitch, w, h; };

// A before / after video starts with twice the same picture, then the filter comes in: 0..1
inline float reveal(float seconds) { const float x = clamp01((seconds - 0.9f) / 0.4f); return x * x * (3 - 2 * x); }

inline int byte(int v) { return std::clamp(v, 0, 255); }

// The light of a clip's picture, looked at like the screen
inline Light lightOf(const Nv12& p)
{
    Histogram h {};
    for (int i = 0; i < kEyeLines; ++i)
        for (int x = 0; x < p.w; x += 4) ++h[(size_t) byte((p.y[(size_t) eyeLine(i, p.h) * (size_t) p.pitch + (size_t) x] - 16) * 255 / 219)];
    return light(h);
}

// A part of the picture and where it goes, in even numbers; filter: null leaves it as it is
struct Pane
{
    int x, y, w, h;
    float left, top, wide, tall;
    const Table* filter = nullptr;
};

// The middle of a w x h picture, as large as possible for that place
inline Pane fill(int x, int y, int pw, int ph, int w, int h, const Table* filter)
{
    const float k = std::min((float) w / (float) pw, (float) h / (float) ph), cw = k * (float) pw, ch = k * (float) ph;
    return { x, y, pw, ph, ((float) w - cw) * 0.5f, ((float) h - ch) * 0.5f, cw, ch, filter };
}

// Rows from..to (even) of a picture of width x height
inline void draw(const Nv12& s, const Pane& p, uint8_t* out, int width, int height, int from, int to)
{
    struct At { int i, k; };  // a point between two pixels: the first one, and how much of the next (0..256)
    auto at = [](float v, int n) { const float c = std::clamp(v, 0.0f, (float) n - 1.001f); return At { (int) c, (int) ((c - std::floor(c)) * 256.0f) }; };
    const float kx = p.wide / (float) p.w, ky = p.tall / (float) p.h;
    std::vector<At> xs((size_t) p.w), cs((size_t) p.w / 2);
    for (int x = 0; x < p.w; ++x) xs[(size_t) x] = at(p.left + ((float) x + 0.5f) * kx - 0.5f, s.w);
    for (int x = 0; x < p.w / 2; ++x) { cs[(size_t) x] = at((p.left + (float) (2 * x + 1) * kx) * 0.5f - 0.5f, s.w / 2); cs[(size_t) x].i *= 2; }
    auto between = [](const uint8_t* a, const uint8_t* b, At c, int step, int down)
    {
        return ((a[c.i] * (256 - c.k) + a[c.i + step] * c.k) * (256 - down) + (b[c.i] * (256 - c.k) + b[c.i + step] * c.k) * down + 32768) >> 16;
    };
    for (int y = std::max(from, p.y); y < std::min(to, p.y + p.h); y += 2)
    {
        const At v = at((p.top + (float) (y - p.y + 1) * ky) * 0.5f - 0.5f, s.h / 2);
        const auto *c0 = s.uv + (size_t) v.i * (size_t) s.pitch, *c1 = c0 + s.pitch;
        auto* colours = out + (size_t) width * (size_t) height + (size_t) (y / 2) * (size_t) width + p.x;
        At rows[2];
        const uint8_t* lines[2];
        uint8_t* into[2];
        for (int r = 0; r < 2; ++r)
        {
            rows[r] = at(p.top + ((float) (y - p.y + r) + 0.5f) * ky - 0.5f, s.h);
            lines[r] = s.y + (size_t) rows[r].i * (size_t) s.pitch;
            into[r] = out + (size_t) (y + r) * (size_t) width + p.x;
        }
        for (int x = 0; x < p.w; x += 2)
        {
            const auto c = cs[(size_t) x / 2];
            const int U = between(c0, c1, c, 2, v.k), V = between(c0 + 1, c1 + 1, c, 2, v.k);
            int sum[3] {};
            for (int k = 0; k < 4; ++k)
            {
                const int r = k >> 1, at = x + (k & 1), Y = between(lines[r], lines[r] + s.pitch, xs[(size_t) at], 1, rows[r].k);
                if (p.filter == nullptr) { into[r][at] = (uint8_t) Y; continue; }
                const int l = 298 * (Y - 16) + 128, R = byte((l + 459 * (V - 128)) >> 8), G = byte((l - 55 * (U - 128) - 136 * (V - 128)) >> 8), B = byte((l + 541 * (U - 128)) >> 8);
                const auto all = p.filter->sum(R, G, B);
                const int f[] { p.filter->of(all, 0), p.filter->of(all, 1), p.filter->of(all, 2) };
                into[r][at] = (uint8_t) (16 + ((47 * f[0] + 157 * f[1] + 16 * f[2] + 128) >> 8));
                for (int i = 0; i < 3; ++i) sum[i] += f[i];
            }
            colours[x] = (uint8_t) (p.filter == nullptr ? U : byte(128 + ((-26 * sum[0] - 86 * sum[1] + 112 * sum[2] + 512) >> 10)));
            colours[x + 1] = (uint8_t) (p.filter == nullptr ? V : byte(128 + ((112 * sum[0] - 102 * sum[1] - 10 * sum[2] + 512) >> 10)));
        }
    }
}

// The picture as the screen wants it (blue, green, red), for the editor
inline void toBgr(const Nv12& s, const Table* filter, uint8_t* out, int pitch, int step)
{
    for (int y = 0; y < s.h; ++y)
        for (int x = 0; x < s.w; ++x)
        {
            const auto* c = s.uv + (size_t) (y / 2) * (size_t) s.pitch + (x & ~1);
            const int l = 298 * (s.y[(size_t) y * (size_t) s.pitch + (size_t) x] - 16) + 128, U = c[0] - 128, V = c[1] - 128;
            const int R = byte((l + 459 * V) >> 8), G = byte((l - 55 * U - 136 * V) >> 8), B = byte((l + 541 * U) >> 8);
            auto* p = out + (size_t) y * (size_t) pitch + (size_t) x * (size_t) step;
            p[0] = (uint8_t) (filter ? (*filter)(2, R, G, B) : B);
            p[1] = (uint8_t) (filter ? (*filter)(1, R, G, B) : G);
            p[2] = (uint8_t) (filter ? (*filter)(0, R, G, B) : R);
        }
}

// The same picture through the filter, very small, soft and half as light (NV12, w x h): stretched over the whole video, it makes the blurred bands.
// Filtered first: the few levels of a night, softened then lit up, would show as stains
inline std::vector<uint8_t> haze(const Nv12& s, int w, int h, const Table* filter)
{
    const int W = w * 4, H = h * 4;
    std::vector<uint8_t> big((size_t) (W * H * 3 / 2)), out((size_t) (w * h * 3 / 2)), was;
    draw(s, fill(0, 0, W, H, s.w, s.h, filter), big.data(), W, H, 0, H);
    auto plane = [&](const uint8_t* from, uint8_t* to, int rows, int step, int none)  // step: values side by side, 2 for the colours
    {
        for (int y = 0; y < rows; ++y)
            for (int x = 0; x < w; ++x)
            {
                int sum = 0;
                for (int k = 0; k < 16; ++k) sum += from[(y * 4 + k / 4) * W + (x / step * 4 + k % 4) * step + x % step] - none;
                to[y * w + x] = (uint8_t) byte(none + sum * (step + 1) / 64);  // half the light, three quarters of the colour
            }
        for (int pass = 0; pass < 4; ++pass)
        {
            was.assign(to, to + rows * w);
            for (int y = 0; y < rows; ++y)
                for (int x = 0; x < w; ++x)
                {
                    int sum = 4;
                    for (int k = 0; k < 9; ++k)
                    {
                        const int near = x + (k % 3 - 1) * step;
                        sum += was[(size_t) (std::clamp(y + k / 3 - 1, 0, rows - 1) * w + (near < 0 || near >= w ? x : near))];
                    }
                    to[y * w + x] = (uint8_t) (sum / 9);
                }
        }
    };
    plane(big.data(), out.data(), h, 1, 16);
    plane(big.data() + W * H, out.data() + w * h, h / 2, 2, 128);
    return out;
}

// A drawing with transparency (BGRA, premultiplied) laid on the picture; its size and its place in even numbers
inline void stamp(const uint8_t* bgra, int pitch, int w, int h, uint8_t* out, int width, int height, int x0, int y0)
{
    for (int y = 0; y < h; y += 2)
        for (int x = 0; x < w; x += 2)
        {
            int sum[4] {};
            for (int k = 0; k < 4; ++k)
            {
                const auto* p = bgra + (size_t) (y + (k >> 1)) * (size_t) pitch + (size_t) (x + (k & 1)) * 4;
                for (int i = 0; i < 4; ++i) sum[i] += p[i];
                if (p[3] == 0) continue;
                auto& Y = out[(size_t) (y0 + y + (k >> 1)) * (size_t) width + (size_t) (x0 + x + (k & 1))];
                Y = (uint8_t) byte((Y * (255 - p[3]) + 16 * p[3] + 127) / 255 + ((47 * p[2] + 157 * p[1] + 16 * p[0] + 128) >> 8));
            }
            if (sum[3] == 0) continue;
            auto* c = out + (size_t) width * (size_t) height + (size_t) ((y0 + y) / 2) * (size_t) width + (size_t) (x0 + x);
            const int left = 1020 - sum[3];
            c[0] = (uint8_t) byte((c[0] * left + 128 * sum[3] + 510) / 1020 + ((112 * sum[0] - 86 * sum[1] - 26 * sum[2] + 512) >> 10));
            c[1] = (uint8_t) byte((c[1] * left + 128 * sum[3] + 510) / 1020 + ((-10 * sum[0] - 102 * sum[1] + 112 * sum[2] + 512) >> 10));
        }
}
}
