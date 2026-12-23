#pragma once
#include <algorithm>
#include <cctype>
#include <string>
#include <utility>

// Which game a full screen program is. Without JUCE (tested in tests/filter_test.cpp)
namespace vv
{
// exe: the program's file name; windowClass: how its window calls itself. "" when it does not look like a game.
// The first names are also how the official profiles of the forum start ("Rust · ...")
inline std::string gameOf(std::string exe, const std::string& windowClass)
{
    for (auto& c : exe) c = (char) std::tolower((unsigned char) c);
    static constexpr std::pair<const char*, const char*> known[] {
        { "rustclient.exe", "Rust" }, { "valorant-win64-shipping.exe", "Valorant" }, { "cs2.exe", "CS2" }, { "fortniteclient-win64-shipping.exe", "Fortnite" },
        { "r5apex.exe", "Apex Legends" }, { "r5apex_dx12.exe", "Apex Legends" }, { "cod.exe", "Warzone" }, { "escapefromtarkov.exe", "Escape from Tarkov" },
        { "minecraft.windows.exe", "Minecraft" }, { "gta5.exe", "GTA V" }, { "gta5_enhanced.exe", "GTA V" }, { "league of legends.exe", "League of Legends" },
        { "rainbowsix.exe", "Rainbow Six" }, { "overwatch.exe", "Overwatch" }, { "rocketleague.exe", "Rocket League" }, { "robloxplayerbeta.exe", "Roblox" },
        { "dayz_x64.exe", "DayZ" }, { "tslgame.exe", "PUBG" }, { "dota2.exe", "Dota 2" }, { "eldenring.exe", "Elden Ring" }, { "helldivers2.exe", "Helldivers 2" },
        { "deadbydaylight-win64-shipping.exe", "Dead by Daylight" }, { "rdr2.exe", "Red Dead 2" }, { "destiny2.exe", "Destiny 2" } };
    for (auto& [file, name] : known) if (exe == file) return name;
    if (exe.rfind("fivem", 0) == 0) return "GTA V";
    if ((exe == "javaw.exe" || exe == "java.exe") && (windowClass == "GLFW30" || windowClass == "LWJGL")) return "Minecraft";
    // Any other one: the window of a game engine
    static constexpr const char* engines[] { "UnityWndClass", "UnrealWindow", "Valve001", "SDL_app", "GLFW30", "LWJGL", "grcWindow", "CryENGINE", "RiotWindowClass", "Engine" };
    if (std::none_of(std::begin(engines), std::end(engines), [&](auto* e) { return windowClass == e; })) return {};
    auto name = exe.substr(0, exe.rfind('.'));
    for (const char* tail : { "-win64-shipping", "-wingdk-shipping", "_x64", "-win64", "_dx12" })
        if (const auto at = name.rfind(tail); at != std::string::npos && at > 0) name.resize(at);
    if (!name.empty()) name[0] = (char) std::toupper((unsigned char) name[0]);
    return name;
}
} // namespace vv
