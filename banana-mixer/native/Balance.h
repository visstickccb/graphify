#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>

// "Jeu ↔ Potes": how loud the voice chats are against everything else the PC plays, by each program's own volume in Windows.
// Without JUCE nor Windows (tested in tests/dsp_test.cpp); vx::Levels, in Platform.cpp, puts it in place
namespace vx
{
inline bool isVoiceChat(std::string exe)
{
    for (auto& c : exe) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    for (auto* name : { "discord.exe", "discordptb.exe", "discordcanary.exe", "vesktop.exe", "teamspeak.exe", "ts3client_win64.exe", "mumble.exe", "guilded.exe", "ms-teams.exe" })
        if (exe == name) return true;
    return false;
}

// side: -1 the game first, 0 each as it is, 1 the friends first. Never down to silence, it would look like a fault
inline float shareOf(float side, bool friends)
{
    const float up = 1.0f - std::clamp(friends ? -side : side, 0.0f, 1.0f);
    return 0.1f + 0.9f * up * up;
}

// The game goes down while a friend speaks, and stays down between two words
struct Duck
{
    static constexpr int kStep = 50;  // ms
    float gain = 1.0f;
    int quiet = 1000;
    // Every kStep, with the loudest thing the friends just said. Returns true while one speaks
    bool step(float heard)
    {
        quiet = heard > 0.01f ? 0 : quiet + kStep;
        const bool speaks = quiet < 700;
        gain += ((speaks ? 0.3f : 1.0f) - gain) * (speaks ? 0.5f : 0.15f);
        if (!speaks && gain > 0.99f) gain = 1.0f;
        return speaks;
    }
};

// The volume of one program: its own, that goes back to it at the end, and what is put instead for now
struct Share
{
    float own = 1.0f, put = -1.0f, by = 1.0f;
    float next(float now, float gain)
    {
        if (put >= 0.0f && std::abs(now - put) > 0.01f) own = std::min(1.0f, now / by);  // the player has just moved it in Windows
        by = gain;
        return put = own * gain;
    }
};

// Each program's own volume, on the disk while another is in place: Windows remembers the last one it had, even after a crash of this app
using Owned = std::map<std::string, float>;
inline std::string textOf(const Owned& all)
{
    std::string out;
    char number[16];
    for (auto& [who, own] : all) { std::snprintf(number, sizeof number, "%d\t", (int) std::lround(own * 10000.0f)); out += number + who + "\n"; }
    return out;
}
inline Owned ownedFrom(const std::string& text)
{
    Owned all;
    for (size_t at = 0; at < text.size();)
    {
        const auto end = std::min(text.find('\n', at), text.size()), tab = text.find('\t', at);
        if (tab < end && tab + 1 < end) all[text.substr(tab + 1, end - tab - 1)] = std::clamp((float) std::atoi(text.c_str() + at) / 10000.0f, 0.0f, 1.0f);
        at = end + 1;
    }
    return all;
}
}
