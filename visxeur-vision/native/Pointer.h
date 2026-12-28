#pragma once
#include <cstdint>
#include <string>
#include <vector>

// The .cur file that Windows reads for its mouse pointer, without JUCE (tested in tests/filter_test.cpp)
namespace vv
{
struct CursorPicture { int side = 0; std::vector<uint32_t> argb; };  // top row first, colours not multiplied by their alpha

// hot: the point that clicks, 0 to 1 of the side, across and down
inline std::string cursorFile(const std::vector<CursorPicture>& pictures, float hot)
{
    std::string out;
    auto put = [&](uint32_t v, int bytes) { for (int i = 0; i < bytes; ++i) out += (char) (v >> (8 * i) & 255); };
    auto maskRow = [](int side) { return (side + 31) / 32 * 4; };
    put(0, 2); put(2, 2); put((uint32_t) pictures.size(), 2);
    uint32_t at = 6 + 16 * (uint32_t) pictures.size();
    for (auto& p : pictures)
    {
        const auto size = (uint32_t) (40 + p.side * p.side * 4 + p.side * maskRow(p.side));
        put((uint32_t) p.side, 1); put((uint32_t) p.side, 1); put(0, 2);
        for (int i = 0; i < 2; ++i) put((uint32_t) (hot * (float) p.side), 2);
        put(size, 4); put(at, 4);
        at += size;
    }
    for (auto& p : pictures)
    {
        put(40, 4); put((uint32_t) p.side, 4); put((uint32_t) p.side * 2, 4); put(1, 2); put(32, 2);  // twice as high: the picture, then its mask
        put(0, 4); put(0, 4); put(0, 4); put(0, 4); put(0, 4); put(0, 4);
        for (int y = p.side; --y >= 0;) for (int x = 0; x < p.side; ++x) put(p.argb[(size_t) (y * p.side + x)], 4);
        for (int y = p.side; --y >= 0;)
        {
            std::string row((size_t) maskRow(p.side), '\0');  // 1: see-through. Left at 0, the inside of a ring came out black
            for (int x = 0; x < p.side; ++x) if (p.argb[(size_t) (y * p.side + x)] >> 24 < 128) row[(size_t) x / 8] = (char) (row[(size_t) x / 8] | 128 >> x % 8);
            out += row;
        }
    }
    return out;
}
}
