#pragma once
#include <cmath>
#include "GameTune.h"

// The same hand movement in every game. Without JUCE (tested in tests/filter_test.cpp); the same numbers as the site's page (banana-mixer/site/sensi.js)
namespace vv
{
struct SensGame
{
    const char* name;
    const char* exe;    // how its program's name starts, lower case
    double turn;        // degrees for one count of the mouse, at a sensitivity of 1
    int decimals;       // of its own setting
    Format format;
    const char* key;    // "" = its settings file does not say
    bool writes;        // false: its server or Steam's cloud may put the old one back, so the player types it in
};

inline const std::vector<SensGame>& sensGames()
{
    static const std::vector<SensGame> list {
        { "Rust", "rustclient.exe", 0.0015, 3, Format::rust, "input.sensitivity", true },  // per degree of its FOV
        { "Valorant", "valorant", 0.07, 3, Format::ini, "EAresFloatSettingName::MouseSensitivity", false },
        { "CS2", "cs2.exe", 0.022, 2, Format::convar, "sensitivity", false },
        { "Apex Legends", "r5apex", 0.022, 2, Format::rust, "mouse_sensitivity", true },
        { "Fortnite", "fortniteclient", 0.005555, 1, Format::ini, "", false },
        { "Overwatch", "overwatch.exe", 0.0066, 2, Format::ini, "", false },
        { "Call of Duty", "cod.exe", 0.0066, 2, Format::ini, "", false },
        { "Rainbow Six", "rainbowsix", 0.00573, 0, Format::ini, "", false } };
    return list;
}

inline const SensGame* sensOf(const std::string& program)
{
    for (auto& g : sensGames()) if (program.rfind(g.exe, 0) == 0) return &g;
    return nullptr;
}

inline double rounded(const SensGame& g, double value)
{
    const double d = std::pow(10.0, g.decimals);
    return std::max(1.0, std::round(value * d)) / d;
}

// What to set in "to" to turn as much as "value" does in "from"
inline double sameAim(const SensGame& from, double value, const SensGame& to, double rustFov)
{
    auto turn = [&](const SensGame& g) { return g.turn * (&g == &sensGames().front() ? rustFov : 1.0); };
    return rounded(to, value * turn(from) / turn(to));
}
} // namespace vv
