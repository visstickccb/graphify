#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

// The picture a phone's camera reads (RemoteView.h). Without JUCE (tested in tests/dsp_test.cpp).
// shortcut: one size only (version 4, level L: 33 x 33, 78 letters at most) and one mask; a longer text needs the bigger versions and their blocks
namespace vx {

using QrCode = std::array<std::array<bool, 33>, 33>;  // [y][x], true: dark. The white border is up to who draws it

inline bool qrCode(const std::string& text, QrCode& out)
{
    constexpr int kSize = 33, kData = 80, kCheck = 20;
    if (text.size() > 78) return false;

    // The text in bits: "these are bytes", how many, then them; then filler
    std::vector<uint8_t> all((size_t) kData, 0);
    int at = 0;
    auto put = [&](unsigned v, int bits) { while (bits-- > 0) { if ((v >> bits) & 1) all[(size_t) at / 8] |= (uint8_t) (0x80 >> (at % 8)); ++at; } };
    put(4, 4);
    put((unsigned) text.size(), 8);
    for (unsigned char c : text) put(c, 8);
    put(0, 4);
    for (int i = at / 8, k = 0; i < kData; ++i, ++k) all[(size_t) i] = k % 2 == 0 ? 0xec : 0x11;

    // What repairs it when a part cannot be read (Reed-Solomon, 256 values)
    auto times = [](int a, int b) { int z = 0; for (int i = 7; i >= 0; --i) { z = (z << 1) ^ ((z >> 7) * 0x11d); if ((b >> i) & 1) z ^= a; } return z; };
    std::array<int, kCheck> divisor {}, rest {};
    divisor[kCheck - 1] = 1;
    for (int i = 0, root = 1; i < kCheck; ++i, root = times(root, 2))
        for (int j = 0; j < kCheck; ++j) divisor[(size_t) j] = times(divisor[(size_t) j], root) ^ (j + 1 < kCheck ? divisor[(size_t) j + 1] : 0);
    for (int i = 0; i < kData; ++i)
    {
        const int f = all[(size_t) i] ^ rest[0];
        for (int j = 0; j < kCheck; ++j) rest[(size_t) j] = (j + 1 < kCheck ? rest[(size_t) j + 1] : 0) ^ times(divisor[(size_t) j], f);
    }
    for (int r : rest) all.push_back((uint8_t) r);

    // The marks every code has
    QrCode fixed {};
    out = {};
    auto mark = [&](int x, int y, bool on) { if (x >= 0 && y >= 0 && x < kSize && y < kSize) { out[(size_t) y][(size_t) x] = on; fixed[(size_t) y][(size_t) x] = true; } };
    for (int i = 0; i < kSize; ++i) { mark(6, i, i % 2 == 0); mark(i, 6, i % 2 == 0); }
    auto ring = [](int dx, int dy) { return std::max(dx < 0 ? -dx : dx, dy < 0 ? -dy : dy); };
    for (auto [cx, cy] : { std::pair { 3, 3 }, { kSize - 4, 3 }, { 3, kSize - 4 } })
        for (int dy = -4; dy <= 4; ++dy) for (int dx = -4; dx <= 4; ++dx) mark(cx + dx, cy + dy, ring(dx, dy) != 2 && ring(dx, dy) != 4);
    for (int dy = -2; dy <= 2; ++dy) for (int dx = -2; dx <= 2; ++dx) mark(26 + dx, 26 + dy, ring(dx, dy) != 1);
    int check = 1 << 3;  // level L, mask 0; twice, protected too
    for (int i = 0; i < 10; ++i) check = (check << 1) ^ ((check >> 9) * 0x537);
    const int format = ((1 << 3) << 10 | check) ^ 0x5412;
    auto bit = [&](int i) { return ((format >> i) & 1) != 0; };
    for (int i = 0; i < 6; ++i) mark(8, i, bit(i));
    mark(8, 7, bit(6)); mark(8, 8, bit(7)); mark(7, 8, bit(8));
    for (int i = 9; i < 15; ++i) mark(14 - i, 8, bit(i));
    for (int i = 0; i < 8; ++i) mark(kSize - 1 - i, 8, bit(i));
    for (int i = 8; i < 15; ++i) mark(8, kSize - 15 + i, bit(i));
    mark(8, kSize - 8, true);

    // The bits, two columns at a time, up then down, every other one turned over (the mask)
    size_t n = 0;
    for (int right = kSize - 1; right >= 1; right -= 2)
    {
        if (right == 6) right = 5;
        for (int k = 0; k < kSize; ++k)
            for (int x : { right, right - 1 })
            {
                const int y = ((right + 1) & 2) == 0 ? kSize - 1 - k : k;
                if (fixed[(size_t) y][(size_t) x]) continue;
                const bool on = n < all.size() * 8 && ((all[n / 8] >> (7 - n % 8)) & 1) != 0;
                ++n;
                out[(size_t) y][(size_t) x] = on != ((x + y) % 2 == 0);
            }
    }
    return true;
}

}
