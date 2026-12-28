#pragma once
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

// Crosshair settings, sizes and codes, without JUCE (tested in tests/crosshair_test.cpp).
namespace aim
{
enum Id { shape, size, thickness, gap, dot, opacity, hue, saturation, brightness, outline, outlineOpacity, offsetX, offsetY,
          adsHide, spread, spreadFire, spreadMove, recover,
          tall, outSize, outTall, outThickness, outGap, outOpacity, count };  // the outer lines of a cross, as in Valorant

struct Param { const char* key; const char* label; float lo, hi, def; };

inline const std::array<Param, count> params {{
    { "shape", "Forme", 0, 8, 0 }, { "size", "Taille", 1, 120, 12 }, { "thickness", "Épaisseur", 1, 16, 2 },
    { "gap", "Écart au centre", 0, 60, 4 }, { "dot", "Point central", 0, 24, 0 },
    { "opacity", "Opacité", 10, 100, 100 }, { "hue", "Teinte", 0, 360, 130 }, { "saturation", "Saturation", 0, 100, 100 },
    { "brightness", "Luminosité", 10, 100, 100 },
    { "outline", "Épaisseur du contour", 0, 6, 1 }, { "outlineOpacity", "Opacité du contour", 0, 100, 80 },
    { "offsetX", "Décalage horizontal", -300, 300, 0 }, { "offsetY", "Décalage vertical", -300, 300, 0 },
    { "adsHide", "Cacher en visée (clic droit)", 0, 1, 0 }, { "spread", "Écartement dynamique", 0, 40, 0 },
    { "spreadFire", "Écarter au tir (clic gauche)", 0, 1, 1 }, { "spreadMove", "Écarter en mouvement (ZQSD)", 0, 1, 1 },
    { "recover", "Vitesse de retour", 1, 10, 5 },
    { "tall", "Taille en haut et en bas", -1, 120, -1 },  // -1: the same as sideways
    { "outSize", "Taille", 0, 40, 0 }, { "outTall", "Taille en haut et en bas", -1, 40, -1 }, { "outThickness", "Épaisseur", 1, 16, 2 },
    { "outGap", "Écart au centre", 0, 60, 10 }, { "outOpacity", "Opacité", 0, 100, 35 },
}};
constexpr int firstOuter = tall;  // codes made before the outer lines stop here

inline const std::array<const char*, 9> shapes {{ "Croix", "Point", "Cercle", "T", "X", "Chevron", "Carré", "Losange", "Image" }};
constexpr int imageShape = 8;
// 0: everyone, 1: Booster or Premium (Carré, Losange), 2: Premium (your own image)
inline int shapeTier(int s) { return s >= imageShape ? 2 : s >= 6 ? 1 : 0; }

using Values = std::array<float, count>;

inline Values defaults()
{
    Values v {};
    for (int i = 0; i < count; ++i) v[(size_t) i] = params[(size_t) i].def;
    return v;
}

// How long the arms are up and down, when it is not as sideways; and whether there is a second set of them (cross and T only)
inline float upright(const Values& v, Id sideways, Id upDown) { return v[upDown] < 0 ? v[sideways] : v[upDown]; }
inline bool outer(const Values& v) { const int s = (int) std::lround(v[shape]); return (s == 0 || s == 3) && (v[outSize] > 0 || v[outTall] > 0); }

// Half-side, in pixels, of the square that holds the whole crosshair with its outline; the centre pixel is in the middle.
// The offset is not part of it: it moves the square, not the drawing.
inline int radius(const Values& v)
{
    const int s = (int) std::lround(v[shape]);
    const float reach = s == 2 || s == 6 || s == 7 ? v[size] + v[thickness]  // ring, square, diamond
                        : s == 1 ? v[size] * 0.25f + 1.0f                     // dot, its diameter is half the size
                        : s == imageShape ? v[size]                           // image, fitted in a 2*size square
                                 : v[gap] + v[spread] + std::max(v[size], v[tall]) + v[thickness];  // arms, chevron: room for the widest spread
    const float far = outer(v) ? v[outGap] + v[spread] + std::max(v[outSize], v[outTall]) + v[outThickness] : 0.0f;
    return (int) std::ceil(std::max({ reach, far, v[dot] * 0.5f }) + v[outline] + 3.0f);
}

// Built-in crosshairs: only the values that differ from the defaults (a green cross)
struct Preset { const char* name; std::array<std::pair<Id, float>, 7> set; };
inline const std::array<Preset, 8> presets {{
    { "Croix verte", {{ }} },
    { "Point rouge", {{ { shape, 1 }, { size, 8 }, { hue, 0 }, { outline, 1 } }} },
    { "Cercle cyan", {{ { shape, 2 }, { size, 14 }, { hue, 185 }, { dot, 3 } }} },
    { "T blanc", {{ { shape, 3 }, { size, 14 }, { gap, 3 }, { saturation, 0 } }} },
    { "X rose", {{ { shape, 4 }, { size, 10 }, { gap, 3 }, { hue, 320 } }} },
    { "Chevron jaune", {{ { shape, 5 }, { size, 12 }, { thickness, 3 }, { hue, 55 } }} },
    { "Croix fine", {{ { size, 18 }, { thickness, 1 }, { gap, 6 }, { saturation, 0 } }} },
    { "Croix ouverte", {{ { size, 10 }, { gap, 10 }, { dot, 2 }, { hue, 0 }, { saturation, 0 } }} },
}};

inline Values presetValues(const Preset& p)
{
    Values v = defaults();
    for (auto& [id, value] : p.set)
        if (id != shape || value != 0) v[(size_t) id] = value;  // unused slots are { shape, 0 }, and shape 0 is the default anyway
    return v;
}

// Share code, e.g. "VXC1-0.12.2.4...": every setting as a whole number, in the order of `params`.
// A shorter code (an older version) keeps the defaults for the rest; anything else is refused.
// The outer lines are only written when there are some: every version then reads the others
inline std::string toCode(const Values& v)
{
    std::string s = "VXC1-";
    int last = count;
    while (last > firstOuter && v[(size_t) last - 1] == params[(size_t) last - 1].def) --last;
    for (int i = 0; i < last; ++i) s += (i ? "." : "") + std::to_string((long) std::lround(v[(size_t) i]));
    return s;
}

// From anyone (Discord): false unless every field is a number; numbers are kept in range
inline bool fromCode(std::string code, Values& out)
{
    while (!code.empty() && std::isspace((unsigned char) code.back())) code.pop_back();
    while (!code.empty() && std::isspace((unsigned char) code.front())) code.erase(code.begin());
    if (code.rfind("VXC1-", 0) != 0 || code.size() > 200) return false;
    std::vector<long> n;
    std::string cur;
    for (size_t i = 5; i <= code.size(); ++i)
    {
        const char c = i < code.size() ? code[i] : '.';
        if (c == '.')
        {
            if (cur.empty() || cur == "-" || cur.size() > 6) return false;
            n.push_back(std::stol(cur));
            cur.clear();
        }
        else if (std::isdigit((unsigned char) c) || (c == '-' && cur.empty())) cur += c;
        else return false;
    }
    if (n.empty() || n.size() > (size_t) count) return false;
    out = defaults();
    for (size_t i = 0; i < n.size(); ++i) out[i] = std::clamp((float) n[i], params[i].lo, params[i].hi);
    return true;
}

// ---------------------------------------------------------------- Codes from other games

inline void setColour(Values& v, int r, int g, int b)
{
    const float hi = (float) std::max({ r, g, b }), d = hi - (float) std::min({ r, g, b });
    float h = d <= 0.0f ? 0.0f : hi == (float) r ? (float) (g - b) / d : hi == (float) g ? 2.0f + (float) (b - r) / d : 4.0f + (float) (r - g) / d;
    if (h < 0.0f) h += 6.0f;
    v[hue] = std::round(h * 60.0f);
    v[saturation] = hi > 0.0f ? std::round(d / hi * 100.0f) : 0.0f;
    v[brightness] = std::round(hi / 2.55f);
}

inline void keepInRange(Values& v)
{
    for (size_t i = 0; i < v.size(); ++i) v[i] = std::clamp(std::round(v[i]), params[i].lo, params[i].hi);
}

// Valorant: "0;P;c;5;h;0;0l;4;0o;2;0a;1;1b;0". Pairs of a name and a value, and only what differs from the game's defaults; one capital
// letter opens a part (P: the usual crosshair, the only one read). Sizes are pixels.
inline bool fromValorant(const std::string& code, Values& out)
{
    std::vector<std::string> t { "" };
    for (char c : code) { if (c == ';') t.emplace_back(); else t.back() += c; }
    if (t.size() < 4 || t[0] != "0") return false;
    struct Lines { float on, thick, length, gap, alpha, up, apart; } in { 1, 2, 6, 3, 0.8f, 6, 0 }, far { 1, 2, 2, 10, 0.35f, 2, 0 };  // up: their length up and down, once set apart
    float colour = 0, edged = 1, edge = 1, edgeAlpha = 0.5f, dotted = 0, dotSize = 2, dotAlpha = 1;
    std::string own = "FFFFFF";
    bool usual = false, found = false;
    for (size_t i = 1; i < t.size(); ++i)
    {
        const auto& k = t[i];
        if (k.size() == 1 && k[0] >= 'A' && k[0] <= 'Z') { usual = k == "P"; found = found || usual; continue; }
        if (++i >= t.size()) break;
        if (!usual) continue;
        if (k == "u") { own = t[i]; continue; }
        const float n = std::strtof(t[i].c_str(), nullptr);
        if (!std::isfinite(n)) return false;
        if (k == "c") colour = n;
        else if (k == "h") edged = n;
        else if (k == "t") edge = n;
        else if (k == "o") edgeAlpha = n;
        else if (k == "d") dotted = n;
        else if (k == "z") dotSize = n;
        else if (k == "a") dotAlpha = n;
        else if (k.size() == 2 && (k[0] == '0' || k[0] == '1'))
        {
            auto& l = k[0] == '0' ? in : far;
            if (k[1] == 'b') l.on = n;
            if (k[1] == 't') l.thick = n;
            if (k[1] == 'l') l.length = n;
            if (k[1] == 'o') l.gap = n;
            if (k[1] == 'a') l.alpha = n;
            if (k[1] == 'v') l.up = n;
            if (k[1] == 'g') l.apart = n;
        }
    }
    auto seen = [](const Lines& l) { return l.on > 0 && l.thick > 0 && (l.length > 0 || (l.apart > 0 && l.up > 0)) && l.alpha > 0; };
    auto split = [](const Lines& l) { return l.apart > 0 && l.up != l.length ? l.up : -1.0f; };
    if (!found || (!seen(in) && !seen(far) && dotted <= 0)) return false;
    out = defaults();
    static const int slots[8][3] { { 255, 255, 255 }, { 0, 255, 0 }, { 127, 255, 0 }, { 223, 255, 0 }, { 255, 255, 0 }, { 0, 255, 255 }, { 255, 0, 255 }, { 255, 0, 0 } };
    if (colour >= 0 && colour < 8) { const auto& c = slots[(int) colour]; setColour(out, c[0], c[1], c[2]); }
    else
    {
        const auto rgb = std::strtoul(own.substr(0, 6).c_str(), nullptr, 16);
        setColour(out, (int) (rgb >> 16 & 255), (int) (rgb >> 8 & 255), (int) (rgb & 255));
    }
    out[outline] = edged > 0 ? edge : 0;
    out[outlineOpacity] = edgeAlpha * 100.0f;
    if (seen(in) || seen(far))
    {
        const auto& l = seen(in) ? in : far;
        out[size] = l.length;
        out[tall] = split(l);
        out[thickness] = l.thick;
        out[gap] = l.gap;
        out[opacity] = l.alpha * 100.0f;
        out[dot] = dotted > 0 ? dotSize : 0;
        if (seen(in) && seen(far))
        {
            out[outSize] = far.length;
            out[outTall] = split(far);
            out[outThickness] = far.thick;
            out[outGap] = far.gap;
            out[outOpacity] = far.alpha * 100.0f;
        }
    }
    else
    {
        out[shape] = 1;
        out[size] = dotSize * 2.0f;  // a point's diameter is half its size
        out[opacity] = dotAlpha * 100.0f;
    }
    keepInRange(out);
    return true;
}

// Counter-Strike codes are one number in base 57, its lowest digit first; its bytes, highest first, add up to the first of them
inline std::vector<int> csBytes(const std::string& digits, size_t length)
{
    static const std::string alphabet = "ABCDEFGHJKLMNOPQRSTUVWXYZabcdefhijkmnopqrstuvwxyz23456789";
    std::vector<int> b(length);
    for (size_t i = digits.size(); i-- > 0;)
    {
        const auto digit = alphabet.find(digits[i]);
        if (digit == std::string::npos) return {};
        int carry = (int) digit;
        for (size_t k = length; k-- > 0; carry >>= 8) { carry += b[k] * 57; b[k] = carry & 255; }
        if (carry != 0) return {};
    }
    int sum = 0;
    for (size_t k = 1; k < length; ++k) sum += b[k];
    return (sum & 255) == b[0] ? b : std::vector<int>();
}

// CS2's codes since 1 October 2026 ("CS" and 44 characters, sizes in pixels at the screen height written in them), and the older
// "CSGO-xxxxx-xxxxx-xxxxx-xxxxx-xxxxx" (sizes for a screen 480 high), which the game refuses now but players still have
inline bool fromCounterStrike(const std::string& code, float screen, Values& out)
{
    auto v = defaults();
    v[outlineOpacity] = 100;
    if (code.rfind("CSGO-", 0) == 0)
    {
        std::string digits;
        for (char c : code.substr(5)) if (c != '-') digits += c;
        const auto b = digits.size() == 25 ? csBytes(digits, 18) : std::vector<int>();
        if (b.empty() || b[1] != 1) return false;  // shortcut: not the two layouts that lived a week in September 2026
        const float k = screen / 480.0f, thick = std::max(1.0f, std::floor((float) b[12] / 10.0f * k));
        static const int slots[5][3] { { 250, 50, 50 }, { 50, 250, 50 }, { 250, 250, 50 }, { 50, 50, 250 }, { 50, 250, 250 } };
        if (const int c = b[10] & 7; c < 5) setColour(v, slots[c][0], slots[c][1], slots[c][2]);
        else setColour(v, b[4], b[5], b[6]);
        v[opacity] = (b[13] & 0x40) != 0 ? (float) b[7] / 2.55f : 100.0f;
        v[size] = std::floor((float) b[14] / 10.0f * k);
        v[thickness] = thick;
        v[gap] = 4.0f + (float) (int8_t) b[2] / 10.0f;
        v[outline] = (b[10] & 8) != 0 ? std::max(1.0f, (float) b[3] / 2.0f) : 0.0f;
        v[shape] = (b[13] & 0x80) != 0 ? 3 : 0;
        const bool dotted = (b[13] & 0x10) != 0;
        if (dotted) v[dot] = thick;
        if (b[14] == 0) { if (!dotted) return false; v[shape] = 1; v[size] = thick * 2.0f; v[dot] = 0; }
    }
    else
    {
        const auto b = code.size() == 46 && code.rfind("CS", 0) == 0 ? csBytes(code.substr(2), 32) : std::vector<int>();
        const int height = b.empty() ? 0 : b[2] | b[3] << 8;
        if (height == 0 || b[1] != 1) return false;
        const float k = screen / (float) std::max(240, height);
        auto px = [k](int n) { return n > 0 ? std::max(1.0f, std::round((float) n * k)) : 0.0f; };  // a size that was set never rounds away
        const int style = b[4] & 31;
        const float thick = px(b[13] & 63), open = std::max(0.0f, std::round((float) (int16_t) (b[14] | b[15] << 8) * k));
        setColour(v, b[5], b[6], b[7]);
        v[opacity] = (float) b[8] / 2.55f;
        v[size] = px(b[16]);
        v[thickness] = thick;
        v[gap] = open;
        v[outline] = b[13] >> 6 != 0 ? 1.0f : 0.0f;
        v[outlineOpacity] = (float) b[12] / 2.55f;
        v[shape] = (b[4] & 0x80) != 0 ? 3 : 0;
        if ((b[4] & 0x40) != 0) v[dot] = thick;
        if (style == 6) { v[shape] = 1; v[size] = thick * 2.0f; v[dot] = 0; }
        else if (style == 1 || style == 3 || style == 9 || style == 8)  // circles and square: their inside is the gap
        {
            v[shape] = style == 8 ? 6 : 2;
            v[size] = open + thick / 2.0f;
        }
        else if (b[16] == 0) return false;
    }
    keepInRange(v);
    out = v;
    return true;
}

// Whatever the player copied: ours, Valorant's or Counter-Strike's. Gives the name of where it comes from, or nullptr.
// screen: the height of the screen it will be on
inline const char* readCode(const std::string& pasted, float screen, Values& out)
{
    std::string code;
    for (char c : pasted) if (!std::isspace((unsigned char) c) && c != '"' && c != '`') code += c;
    if (const auto at = code.find("?c="); at != std::string::npos) code = code.substr(at + 3, code.find_first_of("&#>)", at + 3) - at - 3);  // the link of the online maker
    if (code.size() > 400) return nullptr;
    return fromCode(code, out) ? "VX" : fromValorant(code, out) ? "Valorant" : fromCounterStrike(code, screen, out) ? "CS2" : nullptr;
}

// The ones of the site's page « Vole un réticule » (banana-mixer/site/voler.js), one tap away: the first eight to aim, the others for fun.
// ground: what they are seen on, night, snow, sand or forest
struct Ready { const char* name; int ground; const char* code; };
inline const std::array<Ready, 24> gallery {{
    { "Le classique", 0, "0;P;c;1;h;0;0l;4;0o;2;0a;1;0f;0;1b;0" },
    { "Le point", 3, "0;P;c;5;o;1;d;1;z;3;0b;0;1b;0" },
    { "Le fil", 0, "0;P;c;5;h;0;0t;1;0l;5;0a;1;0f;0;1b;0" },
    { "La croix collée", 2, "0;P;h;0;0l;3;0o;0;0a;1;0f;0;1b;0" },
    { "Croix et point", 3, "0;P;c;4;o;1;d;1;0l;3;0o;4;0a;1;0f;0;1b;0" },
    { "La discrète", 0, "0;P;c;1;h;0;0t;1;0l;2;0o;1;0a;1;0f;0;1b;0" },
    { "La grande", 1, "0;P;c;7;h;0;0t;1;0l;12;0o;4;0a;1;0f;0;1b;0" },
    { "L'horizon", 3, "0;P;c;5;h;0;d;1;0v;0;0g;1;0a;1;0f;0;1b;0" },
    { "Le robot", 0, "0;P;c;1;h;0;0t;4;0l;2;0v;0;0g;1;0o;2;0a;1;0f;0;1t;10;1o;6;1a;1;1m;0;1f;0" },
    { "Les lunettes", 1, "0;P;c;8;u;111111FF;h;0;b;1;0t;5;0v;0;0g;1;0o;1;0a;1;0f;0;1t;1;1l;10;1v;0;1g;1;1o;0;1a;1;1m;0;1f;0" },
    { "La fleur", 0, "0;P;c;6;h;0;d;1;0t;4;0l;4;0o;2;0a;1;0f;0;1b;0" },
    { "Le flocon", 3, "0;P;c;5;h;0;0t;1;0l;8;0o;0;0a;1;0f;0;1t;5;1l;1;1o;4;1a;1;1m;0;1f;0" },
    { "Le shuriken", 0, "0;P;h;0;0t;6;0l;4;0o;1;0a;1;0f;0;1l;4;1o;5;1a;1;1m;0;1f;0" },
    { "Le bonbon", 1, "0;P;c;6;h;0;d;1;z;6;0t;6;0l;1;0a;1;0f;0;1t;8;1l;3;1v;0;1g;1;1o;6;1a;0.6;1m;0;1f;0" },
    { "L'étoile", 0, "0;P;c;4;h;0;0t;6;0l;3;0o;0;0a;1;0f;0;1l;4;1o;3;1a;1;1m;0;1f;0" },
    { "L'haltère", 1, "0;P;c;7;h;0;0v;0;0g;1;0o;0;0a;1;0f;0;1t;8;1l;3;1v;0;1g;1;1o;6;1a;1;1m;0;1f;0" },
    { "La cible", 1, "0;P;c;7;h;0;d;1;0t;10;0l;1;0o;5;0a;1;0f;0;1b;0" },
    { "La fenêtre", 3, "0;P;h;0;0l;5;0o;0;0a;1;0f;0;1t;10;1o;5;1a;1;1m;0;1f;0" },
    { "Le radar", 0, "0;P;c;1;h;0;d;1;0t;10;0l;1;0o;5;0a;1;0f;0;1l;5;1o;8;1a;1;1m;0;1f;0" },
    { "La manette", 2, "0;P;o;1;0t;6;0l;5;0a;1;0f;0;1b;0" },
    { "L'anneau", 3, "0;P;c;5;h;0;0t;6;0l;1;0o;6;0a;1;0f;0;1t;10;1l;1;1o;5;1a;1;1m;0;1f;0" },
    { "Le portail", 0, "0;P;c;6;h;0;0t;6;0l;1;0a;1;0f;0;1t;10;1o;8;1a;0.7;1m;0;1f;0" },
    { "Le soin", 0, "0;P;c;1;h;0;0t;4;0o;0;0a;1;0f;0;1b;0" },
    { "Le carré", 0, "0;P;c;1;h;0;0t;10;0l;1;0o;5;0a;1;0f;0;1b;0" },
}};
}
