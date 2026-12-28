// The words the player teaches (Words.h), on real voices: words.ul holds twelve one-second recordings of one person from Speech Commands v0.01
// (Google, CC BY 4.0), 16 kHz, mu-law: "seven" six times, then six other words. The first three teach, the others are heard at 44.1 and 48 kHz.
//   g++ -std=c++17 -O2 -I.. words_test.cpp && ./a.out ../assets/mots.bin words.ul     (the app does the same: --words-test)
#include "words_test.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

static std::vector<char> all(const char* path) { std::ifstream f(path, std::ios::binary); return { std::istreambuf_iterator<char>(f), {} }; }

int main(int, char** v)
{
    const auto net = all(v[1]), voices = all(v[2]);
    std::string said;
    const bool ok = wordsTest(net.data(), net.size(), voices.data(), voices.size(), said);
    std::puts(said.c_str());
    return ok ? 0 : 1;
}
