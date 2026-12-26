#pragma once
#include "../Words.h"
#include <string>

inline bool wordsTest(const void* model, size_t modelSize, const void* voices, size_t voicesSize, std::string& said)
{
    using namespace vx::words;
    Net net;
    if (!net.load(model, modelSize) || voicesSize != 12 * 16000) { said = "unreadable"; return false; }
    Net broken;
    if (broken.load(model, modelSize - 7) || broken.load("not a network at all, only text", 31)) { said = "takes a damaged file"; return false; }
    bool ok = true;
    for (double fs : { 16000.0, 44100.0, 48000.0 })
    {
        Print known {};
        said += std::to_string((int) fs) + " Hz:";
        for (int k = 0; k < 12; ++k)
        {
            std::vector<Print> got;
            Cutter cut;
            Down down;
            down.prepare(fs);
            cut.said = [&](const Picture& p) { got.push_back(net.of(p)); };
            const auto* at = (const signed char*) voices + k * 16000;
            const auto sample = [&](int i) { const float m = i < 0 || i >= 16000 ? 0.0f : (float) at[i] / 127.0f; return (m < 0 ? -1.0f : 1.0f) * (std::exp(std::abs(m) * std::log(256.0f)) - 1.0f) / 255.0f; };
            for (int i = 0; i < (int) (1.8 * fs); ++i)  // the recording between two silences
            {
                const double t = (double) i * kRate / fs - 4800.0, whole = std::floor(t);
                const float a = sample((int) whole), b = sample((int) whole + 1);
                down.push(a + (float) (t - whole) * (b - a), [&](float y) { cut.push(&y, 1); });
            }
            if (got.size() != 1) { said += " cut in " + std::to_string(got.size()); ok = false; continue; }
            if (k < 3) { for (size_t i = 0; i < known.size(); ++i) known[i] += got[0][i]; }
            if (k == 2) { float len = 0.0f; for (float v : known) len += v * v; for (auto& v : known) v /= std::sqrt(len); }
            if (k < 3) continue;
            const float s = alike(known, got[0]);
            said += (k == 6 ? "  | others " : " ") + std::to_string(s).substr(0, 5);
            ok = ok && (s > kFire) == (k < 6);
        }
        said += "\n";
    }
    said += ok ? "words ok" : "words WRONG";
    return ok;
}
