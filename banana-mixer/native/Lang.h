#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <atomic>
#include <string_view>
#include <unordered_map>

// The two languages of the apps. The code is written in French; English.h gives the English of each text.
// Outside namespace ui on purpose: VX Cross, inside VX Optic, has its own copy of ui (CrossNames.h) but the same language
namespace vxlang
{
const std::unordered_map<std::string_view, const char*>& englishTexts();  // English.h, in one .cpp of each app

inline juce::File file() { return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Visxeur").getChildFile("langue.txt"); }

inline void save(bool english)
{
    file().getParentDirectory().createDirectory();
    file().replaceWithText(english ? "en" : "fr");
}

// The first time, Windows' language decides, except where the app was already used (in French)
inline std::atomic<bool>& english()
{
    static std::atomic<bool> en = []
    {
        if (const auto t = file().loadFileAsString().trim(); t.isNotEmpty()) return t == "en";
        const auto home = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
        const bool e = !juce::SystemStats::getUserLanguage().startsWithIgnoreCase("fr") && !home.getChildFile("VisxeurAudio").exists() && !home.getChildFile("VisxeurVision").exists();
        save(e);
        return e;
    }();
    return en;
}

// MSVC reads string literals as bytes and juce::String treats bytes as Latin-1: accents must go through one of these.
// raw: as written, for what is saved or compared (profile names). tx: for the screen, in the chosen language
inline juce::String raw(const char* utf8) { return juce::String::fromUTF8(utf8); }
inline juce::String tx(const char* utf8)
{
    if (english())
        if (const auto it = englishTexts().find(utf8); it != englishTexts().end()) return raw(it->second);
    return raw(utf8);
}
inline juce::String tx(const juce::String& s) { return tx(s.toRawUTF8()); }  // a profile's name, a message from the site
inline juce::String comma(const juce::String& number) { return english() ? number : number.replaceCharacter('.', ','); }
}
