#pragma once
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

// Lighter graphics, written in a game's own settings file while the game is closed. Without JUCE (tested in tests/filter_test.cpp).
// Only settings the game already wrote there, to values its own menu offers: nothing is added to the game, nor touched while it runs
namespace vv
{
struct Tweak { std::string key, value; bool force = false; };  // force: even when what is there is lower
struct Given { std::string key, before, after; };              // what was replaced, to give it back ("" = there was no such line)
enum class Format { rust, fivem, ini, gta, roblox, minecraft, source, convar };  // rust: Apex Legends too

// Where a setting's value is in the file: "at" and its length
inline bool findValue(const std::string& text, Format f, const std::string& key, size_t& at, size_t& length)
{
    const std::string before = f == Format::rust ? key + " \"" : f == Format::fivem ? "seta \"" + key + "\" \"" : f == Format::ini ? key + "=" : f == Format::gta ? "<" + key + " value=\""
                             : f == Format::minecraft ? key + ":" : f == Format::source ? "\"setting." + key + "\"\t\t\"" : f == Format::convar ? "\"" + key + "\"\t\t\"" : "name=\"" + key + "\">";
    for (at = text.find(before); at != std::string::npos; at = text.find(before, at + 1))
    {
        if (at > 0 && std::strchr("\r\n \t\xBF", text[at - 1]) == nullptr) continue;  // the end of a longer name (\xBF: right after a byte order mark)
        at += before.size();
        length = text.find_first_of(f == Format::roblox ? "<" : f == Format::ini || f == Format::minecraft ? "\r\n" : "\"\r\n", at);
        length = (length == std::string::npos ? text.size() : length) - at;
        return true;
    }
    return false;
}

inline bool isNumber(const std::string& s, double& v)
{
    char* end = nullptr;
    v = std::strtod(s.c_str(), &end);
    return !s.empty() && *end == 0;
}

// A game may write our "0" back as "0.000000", or "False" as "false"
inline bool sameValue(const std::string& a, const std::string& b)
{
    double x = 0, y = 0;
    if (isNumber(a, x) && isNumber(b, y)) return x == y;
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) if (std::tolower((unsigned char) a[i]) != std::tolower((unsigned char) b[i])) return false;
    return true;
}

inline std::string tune(std::string text, Format f, const std::vector<Tweak>& list, std::vector<Given>& given)
{
    for (auto& t : list)
    {
        size_t at = 0, length = 0;
        if (!findValue(text, f, t.key, at, length))
        {
            if (f != Format::fivem) continue;  // fivem.cfg only holds what was changed once: the line is added
            if (!text.empty() && text.back() != '\n') text += '\n';
            text += "seta \"" + t.key + "\" \"" + t.value + "\"\n";
            given.push_back({ t.key, {}, t.value });
            continue;
        }
        const auto now = text.substr(at, length);
        double is = 0, wanted = 0;
        const bool number = isNumber(t.value, wanted);
        if (sameValue(now, t.value) || isNumber(now, is) != number || (!t.force && number && is < wanted)) continue;  // never heavier than it was, nor of a kind this version does not write
        text.replace(at, length, t.value);
        given.push_back({ t.key, now, t.value });
    }
    return text;
}

// Still as we left it? Otherwise the player chose something else in the game since then, and that stays
inline bool stillOurs(const std::string& text, Format f, const Given& g, size_t& at, size_t& length)
{
    return findValue(text, f, g.key, at, length) && sameValue(text.substr(at, length), g.after);
}

inline std::string giveBack(std::string text, Format f, const std::vector<Given>& given)
{
    for (auto& g : given)
    {
        size_t at = 0, length = 0;
        if (!stillOurs(text, f, g, at, length)) continue;
        if (!g.before.empty()) { text.replace(at, length, g.before); continue; }
        const auto start = text.rfind('\n', at), end = text.find('\n', at);
        const auto from = start == std::string::npos ? 0 : start + 1;
        text.erase(from, end == std::string::npos ? end : end + 1 - from);
    }
    return text;
}

// Steam's libraryfolders.vdf: one "path" per drive that holds games
inline std::vector<std::string> steamLibraries(const std::string& vdf)
{
    std::vector<std::string> out;
    for (auto at = vdf.find("\"path\""); at != std::string::npos; at = vdf.find("\"path\"", at + 1))
    {
        const auto open = vdf.find('"', at + 6), close = open == std::string::npos ? open : vdf.find('"', open + 1);
        if (close == std::string::npos) break;
        std::string path;
        for (auto i = open + 1; i < close; ++i)
        {
            path += vdf[i];
            if (vdf[i] == '\\' && vdf[i + 1] == '\\') ++i;
        }
        out.push_back(path);
    }
    return out;
}

struct GameTune
{
    const char* name;
    const char* exe;  // how its program's name starts, lower case
    Format format;
    std::vector<Tweak> potato;
    const char* choice;                // the setting with several answers, "" = none
    std::vector<const char*> answers;
    Format choiceFormat;
    const char* note;
};

// FiveM writes GTA V's own file, in its own folder
inline std::vector<Tweak> gtaPotato()
{
    return { { "Tessellation", "0" }, { "LodScale", "0.000000" }, { "PedLodBias", "0.000000" }, { "VehicleLodBias", "0.000000" }, { "ShadowQuality", "1" }, { "ReflectionQuality", "0" }, { "ReflectionMSAA", "0" },
             { "SSAO", "0" }, { "AnisotropicFiltering", "0" }, { "MSAA", "0" }, { "MSAAFragments", "0" }, { "MSAAQuality", "0" }, { "TextureQuality", "0" }, { "ParticleQuality", "0" }, { "WaterQuality", "0" },
             { "GrassQuality", "0" }, { "ShaderQuality", "0" }, { "Shadow_SoftShadows", "0" }, { "UltraShadows_Enabled", "false" }, { "Shadow_ParticleShadows", "false" }, { "Shadow_Distance", "1.000000" },
             { "Shadow_LongShadows", "false" }, { "CityDensity", "0.000000" }, { "PedVarietyMultiplier", "0.000000" }, { "VehicleVarietyMultiplier", "0.000000" }, { "PostFX", "0" }, { "DoF", "false" },
             { "HdStreamingInFlight", "false" }, { "MaxLodScale", "0.000000" }, { "MotionBlurStrength", "0.000000" } };
}

inline const std::vector<GameTune>& gameTunes()
{
    static const std::vector<GameTune> list {
        // What helps to see players (draw distance, trees and bases at a distance) stays as it is
        { "Rust", "rustclient.exe", Format::rust,
          { { "graphics.quality", "0" }, { "graphics.shadowquality", "0" }, { "graphics.shadowcascades", "1" }, { "graphics.shadowdistance", "50" }, { "graphics.shadowlights", "0" },
            { "graphics.contactshadows", "False" }, { "graphics.grassshadows", "False" }, { "graphics.dof", "False" }, { "graphics.parallax", "0" }, { "graphics.af", "1" },
            { "water.quality", "0" }, { "water.reflections", "0" }, { "grass.quality", "0" }, { "grass.displacement", "False" }, { "terrain.quality", "0" }, { "particle.quality", "0" },
            { "effects.ao", "False" }, { "effects.bloom", "False" }, { "effects.lensdirt", "False" }, { "effects.motionblur", "False" }, { "effects.shafts", "False" }, { "effects.vignet", "False" },
            { "effects.maxgibs", "0" }, { "global.maxgibs", "0" } },
          "graphics.fov", { "70", "80", "90" }, Format::rust, "Tu vois les joueurs et les bases d'aussi loin qu'avant." },
        { "FiveM", "fivem", Format::gta,
          gtaPotato(),
          "profile_fpsFieldOfView", { "70", "80", "90" }, Format::fivem, "Le FOV compte en première personne. Un serveur peut imposer le sien." },
        { "Fortnite", "fortniteclient", Format::ini,
          { { "sg.ViewDistanceQuality", "0" }, { "sg.AntiAliasingQuality", "0" }, { "sg.ShadowQuality", "0" }, { "sg.GlobalIlluminationQuality", "0" }, { "sg.ReflectionQuality", "0" }, { "sg.PostProcessQuality", "0" },
            { "sg.TextureQuality", "0" }, { "sg.EffectsQuality", "0" }, { "sg.FoliageQuality", "0" }, { "sg.ShadingQuality", "0" }, { "bMotionBlur", "False" }, { "bShowGrass", "False" }, { "bUseVSync", "False" },
            { "bUseNanite", "False" } },
          "", {}, Format::ini, "Fortnite ne laisse personne changer le FOV." },
        // Quality: 0 is "automatic", so 1 is written even over it
        { "Roblox", "robloxplayer", Format::roblox,
          { { "SavedQualityLevel", "1", true }, { "GraphicsQualityLevel", "1", true }, { "MaxQualityEnabled", "false" } },
          "FramerateCap", { "120", "144", "240" }, Format::roblox, "Roblox reste ouvert en fond : quitte-le aussi près de l'horloge." },
        // Players' shadows give them away: they stay
        { "CS2", "cs2.exe", Format::source,
          { { "videocfg_texture_detail", "0" }, { "videocfg_particle_detail", "0" }, { "videocfg_ao_detail", "0" }, { "shaderquality", "0" }, { "r_texturefilteringquality", "0" }, { "msaa_samples", "0" }, { "mat_vsync", "0" } },
          "", {}, Format::source, "Les ombres restent : elles trahissent les joueurs." },
        { "GTA V Legacy", "gta5.exe", Format::gta, gtaPotato(), "", {}, Format::gta, "La version d'origine de GTA V, pas encore la version Enhanced." },
        // Particles: 2 is the fewest. Old versions write "ao" as a number and "fancyGraphics", new ones "ao" as true or false and "graphicsMode"
        { "Minecraft Java", "javaw", Format::minecraft,
          { { "graphicsMode", "0" }, { "fancyGraphics", "false" }, { "renderDistance", "8" }, { "simulationDistance", "5" }, { "biomeBlendRadius", "0" }, { "entityShadows", "false" }, { "mipmapLevels", "0" },
            { "particles", "2", true }, { "ao", "0" }, { "ao", "false" }, { "enableVsync", "false" } },
          "", {}, Format::minecraft, "La vue descend à 8 chunks, si elle allait plus loin." } };
    return list;
}

// What a game is remembered by: its program, or how that one starts when the rest changes with each version ("fivem_b3258_gtaprocess.exe")
inline std::string programOf(const std::string& exe)
{
    for (auto& g : gameTunes()) if (exe.rfind(g.exe, 0) == 0) return g.exe;
    return exe;
}
} // namespace vv
