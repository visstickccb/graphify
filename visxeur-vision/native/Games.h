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
    if (exe.rfind("fivem", 0) == 0) return "FiveM";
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

// The name of the game a program belongs to, from where it is installed: the store's folder says it better than the file
inline std::string gameNamed(const std::string& path)
{
    std::string low;
    for (auto c : path) low += c == '/' ? '\\' : (char) std::tolower((unsigned char) c);
    const auto exe = low.substr(low.rfind('\\') + 1);  // npos + 1: from the start
    if (const auto name = gameOf(exe, {}); !name.empty()) return name;
    for (const std::string store : { "\\steamapps\\common\\", "\\epic games\\", "\\riot games\\", "\\xboxgames\\", "\\ea games\\", "\\gog games\\", "\\ubisoft game launcher\\games\\" })
        if (const auto at = low.find(store); at != std::string::npos)
            if (const auto from = at + store.size(), end = low.find('\\', from); end != std::string::npos && end > from) return path.substr(from, end - from);
    return gameOf(exe, "Engine");
}

// What Windows sometimes takes for a game
inline bool notAGame(std::string exe)
{
    for (auto& c : exe) c = (char) std::tolower((unsigned char) c);
    static constexpr const char* starts[] { "chrome.exe", "msedge", "firefox", "opera.exe", "brave.exe", "vivaldi", "discord", "obs64", "obs32", "streamlabs", "tiktok", "spotify", "vlc", "steam.exe", "steamwebhelper",
                                            "epicgameslauncher", "epicwebhelper", "riotclient", "battle.net", "upc.exe", "eadesktop", "playnite", "explorer.exe", "wallpaper", "photoshop", "blender", "code.exe",
                                            "devenv", "vxoptic", "vx optic", "visxeur", "medal.exe", "medalencoder", "overwolf", "nvidia", "rainmeter", "lively", "powerpnt", "teams", "zoom.exe" };
    return std::any_of(std::begin(starts), std::end(starts), [&](const std::string s) { return exe.rfind(s, 0) == 0; });
}
} // namespace vv
