#pragma once
#include "Dsp.h"
#include <cctype>
#include <cstdio>
#include <string>

// The equalizer of what the PC plays goes through Equalizer APO, the free engine that Peace drives too: it works inside Windows' own sound, so
// nothing arrives late and nothing is computed here. This app only writes text: its own file, and the line of config.txt that reads it
namespace vx::apo
{
inline constexpr const char* kOurs = "include:visxeur.txt";
inline constexpr const char* kPeace = "include:peace.txt";
inline constexpr const char* kCut = "#VX ";  // in front of Peace's line, when this app switched it off

// visxeur.txt: only what is heard (not the microphones), and never the virtual cable, which carries the voice to Discord.
// No "safe" here: Windows holds back by itself what goes over the top
inline std::string text(const Boost& b, bool on)
{
    std::string t = "# Visxeur Audio, onglet Egaliseur. L'appli ecrit ce fichier\r\n";
    if (!on) return t;
    char line[96];
    std::snprintf(line, sizeof line, "Preamp: %g dB\r\n", b.pre.load());
    t += std::string("Stage: post-mix\r\nIf: sizeof(regexSearch(\"CABLE\", connectionName)) == 0\r\n") + line;
    for (size_t i = 0; i < kBoost; ++i) {
        if (b.db[i] == 0.0f) continue;
        std::snprintf(line, sizeof line, "Filter: ON PK Fc %g Hz Gain %g dB Q %g\r\n", b.hz[i].load(), b.db[i].load(), b.q[i].load());
        t += line;
    }
    return t + "EndIf:\r\n";
}

// A line without its spaces and capitals
inline std::string bare(const std::string& line)
{
    std::string s;
    for (unsigned char c : line) if (!std::isspace(c)) s += (char) std::tolower(c);
    return s;
}

// The lines of a text through change(), the line ends as they were
template <class Change> std::string lines(const std::string& text, Change change)
{
    std::string out;
    for (size_t i = 0; i < text.size();) {
        const size_t end = std::min(text.find('\n', i), text.size() - 1) + 1;
        size_t last = end;
        while (last > i && (text[last - 1] == '\n' || text[last - 1] == '\r')) --last;
        out += change(text.substr(i, last - i)) + text.substr(last, end - last);
        i = end;
    }
    return out;
}

template <class Test> bool any(const std::string& text, Test test)
{
    bool found = false;
    lines(text, [&](const std::string& l) { found = found || test(bare(l)); return l; });
    return found;
}

// config.txt with our line first: further down, it could fall under someone else's "Device:" line.
// The sample its installer leaves there lowers everything by 6 dB, on or off: it goes
inline std::string joined(const std::string& config)
{
    if (any(config, [](const std::string& l) { return l == kOurs; })) return config;
    if (bare(config) == "preamp:-6dbinclude:example.txtgraphiceq:250;400;630;1000;1600;2500;4000;6300;10000;16000;25000;40000;63000;100000;160000") return "Include: visxeur.txt\r\n";
    const size_t mark = config.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0;
    return config.substr(0, mark) + (mark != 0 ? "\r\n" : "") + "Include: visxeur.txt\r\n" + config.substr(mark);
}

// Peace works on the same sound: with both, the two add up
inline bool peaceIsOn(const std::string& config, const std::string& peace)
{
    return any(config, [](const std::string& l) { return l == kPeace; })
        && any(peace, [](const std::string& l) { return (l.compare(0, 6, "filter") == 0 && l.find(":on") != std::string::npos) || l.compare(0, 10, "graphiceq:") == 0; });
}
inline bool peaceIsCut(const std::string& config)
{
    return any(config, [](const std::string& l) { return l == bare(kCut) + kPeace; });
}
inline std::string withPeace(const std::string& config, bool on)
{
    return lines(config, [&](const std::string& l) {
        if (on && bare(l) == bare(kCut) + kPeace) return l.substr(l.find_first_of("iI"));
        return !on && bare(l) == kPeace ? kCut + l : l;
    });
}
} // namespace vx::apo
