#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>

// Crosshair settings and sizes, without JUCE (tested in tests/crosshair_test.cpp).
namespace vv
{
enum Id { shape, size, thickness, gap, dot, opacity, hue, saturation, brightness, outline, outlineOpacity, offsetX, offsetY, count };

struct Param { const char* key; const char* label; float lo, hi, def; };

inline const std::array<Param, count> params {{
    { "shape", "Forme", 0, 5, 0 }, { "size", "Taille", 2, 120, 12 }, { "thickness", "Épaisseur", 1, 16, 2 },
    { "gap", "Écart au centre", 0, 60, 4 }, { "dot", "Point central", 0, 24, 0 },
    { "opacity", "Opacité", 10, 100, 100 }, { "hue", "Teinte", 0, 360, 130 }, { "saturation", "Saturation", 0, 100, 100 },
    { "brightness", "Luminosité", 10, 100, 100 },
    { "outline", "Épaisseur du contour", 0, 6, 1 }, { "outlineOpacity", "Opacité du contour", 0, 100, 80 },
    { "offsetX", "Décalage horizontal", -300, 300, 0 }, { "offsetY", "Décalage vertical", -300, 300, 0 },
}};

inline const std::array<const char*, 6> shapes {{ "Croix", "Point", "Cercle", "T", "X", "Chevron" }};

struct Section { const char* title; int first, end; };
inline const std::array<Section, 4> sections {{
    { "FORME", shape, opacity }, { "COULEUR", opacity, outline }, { "CONTOUR", outline, offsetX }, { "POSITION", offsetX, count },
}};

using Values = std::array<float, count>;

inline Values defaults()
{
    Values v {};
    for (int i = 0; i < count; ++i) v[(size_t) i] = params[(size_t) i].def;
    return v;
}

// Half-side, in pixels, of the square that holds the whole crosshair with its outline; the centre pixel is in the middle.
// The offset is not part of it: it moves the square, not the drawing.
inline int radius(const Values& v)
{
    const int s = (int) std::lround(v[shape]);
    const float reach = s == 2 ? v[size] + v[thickness] * 0.5f          // ring
                        : s == 1 ? v[size] * 0.25f + 1.0f               // dot, its diameter is half the size
                                 : v[gap] + v[size] + v[thickness];     // arms, chevron
    return (int) std::ceil(std::max(reach, v[dot] * 0.5f) + v[outline] + 3.0f);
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
} // namespace vv
