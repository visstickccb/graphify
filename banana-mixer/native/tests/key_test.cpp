// The scale of a song, found by listening. Run: g++ -O2 -std=c++17 -I.. key_test.cpp -o key_test && ./key_test
#undef NDEBUG
#include "../Tune.h"
#include <cassert>
#include <cstdio>
#include <random>

// Four chords, a bass, a tune and drums, in the major scale of `key` or its minor one; `cents` away from A 440
static std::vector<float> song(int key, bool minor, double cents, int seconds, unsigned seed)
{
    static const int steps[] { 0, 2, 4, 5, 7, 9, 11 }, major[] { 0, 4, 5, 3 }, sad[] { 5, 3, 0, 4 };
    auto note = [&](int degree) { return 48 + key + 12 * (degree / 7) + steps[degree % 7]; };
    std::vector<float> x((size_t) (48000 * seconds));
    std::mt19937 dice(seed);
    auto play = [&](double from, double lasts, int n, double loud, double bright)
    {
        const double hz = 440.0 * std::pow(2.0, (n - 69 + cents / 100.0) / 12.0);
        for (size_t i = (size_t) (from * 48000), k = 0; i < x.size() && k < (size_t) (lasts * 48000); ++i, ++k)
            for (int h = 1; h <= 8; ++h) x[i] += (float) (loud * std::pow(h, -bright) * std::sin(2.0 * vx::kPi * hz * h * (double) k / 48000.0) * std::exp(-(double) k / 40000.0) * std::min(1.0, (double) k / 400.0));
    };
    for (int bar = 0; bar < seconds / 2 + 1; ++bar)
    {
        const int root = (minor ? sad : major)[bar % 4];
        const double t = bar * 2.0;
        for (int q : { 0, 2, 4 }) play(t, 2.0, note(root + q) + 12, 0.05, 1.2);
        for (int b = 0; b < 4; ++b) play(t + b * 0.5, 0.45, note(root) - 12, 0.12, 1.6);
        for (int b = 0; b < 4; ++b) play(t + b * 0.5, 0.4, note(7 + (int) (dice() % 7)) + 12, 0.08, 1.0);
        for (int b = 0; b < 8; ++b)
            for (size_t i = (size_t) ((t + b * 0.25) * 48000), k = 0; i < x.size() && k < 6000; ++i, ++k)
                x[i] += (float) ((b % 4 == 2 ? 0.25 : 0.06) * ((double) dice() / dice.max() * 2.0 - 1.0) * std::exp(-(double) k / 900.0));
    }
    return x;
}
static void hear(vx::KeyEar& ear, const std::vector<float>& x)
{
    std::vector<float> two(960);
    for (size_t i = 0; i + 480 <= x.size(); i += 480)
    {
        for (size_t k = 0; k < 480; ++k) two[2 * k] = two[2 * k + 1] = x[i + k];
        ear.push(two.data(), 480);
    }
}

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    for (int key = 0; key < 12; ++key)
        for (bool minor : { false, true })  // the same notes: which of the two names it gets does not matter to the voice
        {
            vx::KeyEar ear;
            ear.open(true);
            const double cents = key % 3 * 15.0 - 15.0;
            hear(ear, song(key, minor, cents, 20, 7));
            std::printf("%d %s %+.0f cents: %d, %+.0f\n", key, minor ? "minor" : "major", cents, ear.key(), ear.off() * 100.0f);
            assert(ear.key() == key && std::abs(ear.off() * 100.0 - cents) < 6.0);
        }

    vx::KeyEar ear;
    hear(ear, song(4, false, 0.0, 10, 1));
    assert(ear.key() == -1 && !ear.hears());  // closed: nothing is heard
    ear.open(true);
    hear(ear, std::vector<float>(48000 * 5));
    assert(ear.key() == -1);
    hear(ear, song(4, false, 0.0, 10, 1));
    assert(ear.key() == 4);
    hear(ear, song(9, false, 0.0, 30, 2));  // the next one, right behind
    assert(ear.key() == 9);
    hear(ear, std::vector<float>(48000 * 3));
    hear(ear, song(1, true, 0.0, 15, 2));
    assert(ear.key() == 1);
    std::puts("key ok");
}
