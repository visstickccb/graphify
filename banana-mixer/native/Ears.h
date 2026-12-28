#pragma once
#include "Balance.h"
#include "ListenCards.h"
#include "Platform.h"

namespace ui
{
// One program that listens, and whether it hears Visxeur or the bare microphone
struct Hearing
{
    juce::String who, mic;
    bool right, chat;  // chat: Discord and the like, where friends are
};

// The voice chats first, then those that hear the wrong microphone. visxeur: the virtual microphone's name, "" without one
inline std::vector<Hearing> hearings(const std::vector<vx::Ear>& ears, const juce::String& visxeur)
{
    std::vector<Hearing> all;
    for (auto& e : ears)
    {
        const auto exe = juce::String::fromUTF8(e.exe.c_str()), mic = juce::String::fromUTF8(e.mic.c_str());
        if (exe.equalsIgnoreCase("svchost.exe") || exe.equalsIgnoreCase("audiodg.exe")) continue;  // Windows itself
        all.push_back({ programName(exe), mic, visxeur.isNotEmpty() && mic == visxeur, vx::isVoiceChat(e.exe) });
    }
    std::stable_sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.chat != b.chat ? a.chat : a.right < b.right; });
    return all;
}
inline juce::String hearingHelp(const Hearing& h)
{
    return h.chat && h.who.startsWithIgnoreCase("Discord") ? tx("Dans Discord : Paramètres, Voix et vidéo, puis « Par défaut » comme périphérique d'entrée.")
                                                            : tx("Dans ses réglages audio, choisis le micro « Par défaut ».");
}
} // namespace ui
