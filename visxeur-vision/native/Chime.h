#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

// The app's little sounds, made of a few soft notes: no sound file to ship. Standard C++ only, so the unit test can listen to them
namespace vv
{
enum class Chime { hover, tap, on, off, page, start, stop };

inline std::vector<float> chimeWave(Chime c, int step = 0)
{
    struct Note { float hz, at, fade, level; };  // at: seconds; fade: time to fall to a third
    static const int scale[] { 0, 2, 4, 7, 9 };  // pentatonic: any two notes sound right together
    const float page = 523.25f * std::exp2((float) (scale[step % 5] + 12 * (step / 5)) / 12.0f);
    std::vector<Note> notes;
    switch (c)
    {
        case Chime::hover: notes = { { 1318.5f, 0.0f, 0.010f, 0.035f } }; break;
        case Chime::tap:   notes = { { 880.0f, 0.0f, 0.022f, 0.10f } }; break;
        case Chime::page:  notes = { { page, 0.0f, 0.055f, 0.11f } }; break;
        case Chime::on:    notes = { { 659.3f, 0.0f, 0.05f, 0.10f }, { 987.8f, 0.055f, 0.08f, 0.11f } }; break;
        case Chime::off:   notes = { { 880.0f, 0.0f, 0.05f, 0.10f }, { 587.3f, 0.055f, 0.08f, 0.11f } }; break;
        case Chime::start: notes = { { 523.3f, 0.0f, 0.16f, 0.09f }, { 784.0f, 0.06f, 0.16f, 0.09f }, { 1046.5f, 0.12f, 0.2f, 0.09f } }; break;
        case Chime::stop:  notes = { { 784.0f, 0.0f, 0.1f, 0.09f }, { 523.3f, 0.07f, 0.12f, 0.10f } }; break;
    }
    constexpr float rate = 44100.0f, attack = 0.003f, tail = 0.012f;
    float length = 0.0f;
    for (auto& n : notes) length = std::max(length, n.at + 5.0f * n.fade + attack);
    std::vector<float> out((size_t) (length * rate));
    for (auto& n : notes)
        for (size_t i = (size_t) (n.at * rate); i < out.size(); ++i)
        {
            const float t = (float) i / rate - n.at, w = 6.2831853f * n.hz * t;
            const float shape = std::min(1.0f, std::max(0.0f, t) / attack) * std::exp(-t / n.fade);
            out[i] += n.level * shape * (std::sin(w) + 0.22f * std::sin(2.0f * w) * std::exp(-t / (0.5f * n.fade)));
        }
    for (size_t i = 0; i < out.size(); ++i) out[i] *= std::min(1.0f, (float) (out.size() - 1 - i) / (tail * rate));  // ends on silence: no click
    return out;
}

// The same as a .wav file in memory: one channel, 16 bits
inline std::vector<char> chimeWav(const std::vector<float>& wave)
{
    const uint32_t bytes = (uint32_t) wave.size() * 2;
    std::vector<char> wav(44 + bytes);
    auto put = [&](size_t at, auto v) { std::memcpy(wav.data() + at, &v, sizeof(v)); };
    std::memcpy(wav.data(), "RIFF", 4);
    put(4, (uint32_t) (36 + bytes));
    std::memcpy(wav.data() + 8, "WAVEfmt ", 8);
    put(16, (uint32_t) 16);
    put(20, (uint16_t) 1);
    put(22, (uint16_t) 1);
    put(24, (uint32_t) 44100);
    put(28, (uint32_t) 88200);
    put(32, (uint16_t) 2);
    put(34, (uint16_t) 16);
    std::memcpy(wav.data() + 36, "data", 4);
    put(40, bytes);
    for (size_t i = 0; i < wave.size(); ++i) put(44 + i * 2, (int16_t) std::lround(std::clamp(wave[i], -1.0f, 1.0f) * 32767.0f));
    return wav;
}
}
