#pragma once
#include "Theme.h"
#include <map>

// Line icons drawn in a 24 x 24 box, and the icon + colour of each profile
namespace ui
{
inline const juce::Path& iconPath(const juce::String& id)
{
    static std::map<juce::String, juce::Path> cache;
    static const std::map<juce::String, const char*> svg {
        { "sliders", "M4 7H13M19 7H20M4 17H5M11 17H20M16 4.5A2.5 2.5 0 1 1 16 9.5A2.5 2.5 0 1 1 16 4.5M8 14.5A2.5 2.5 0 1 1 8 19.5A2.5 2.5 0 1 1 8 14.5" },
        { "film", "M5 4H19A2 2 0 0 1 21 6V18A2 2 0 0 1 19 20H5A2 2 0 0 1 3 18V6A2 2 0 0 1 5 4ZM8 4V20M16 4V20M3 9.5H8M3 14.5H8M16 9.5H21M16 14.5H21" },
        { "pad", "M7 6.5H17A5 5 0 0 1 22 11.5V14A3.5 3.5 0 0 1 15.8 16.2L14.8 15H9.2L8.2 16.2A3.5 3.5 0 0 1 2 14V11.5A5 5 0 0 1 7 6.5ZM8 9V13M6 11H10M15.5 12.2V12.3M18 9.8V9.9" },
        { "sun", "M12 8A4 4 0 1 1 12 16A4 4 0 1 1 12 8M12 2.5V4.5M12 19.5V21.5M2.5 12H4.5M19.5 12H21.5M5.3 5.3L6.7 6.7M17.3 17.3L18.7 18.7M5.3 18.7L6.7 17.3M17.3 6.7L18.7 5.3" },
        { "snow", "M12 3V21M4.2 7.5L19.8 16.5M4.2 16.5L19.8 7.5M9.7 4.5L12 6.8L14.3 4.5M9.7 19.5L12 17.2L14.3 19.5M4 11L7.4 9.9L6.5 6.4M20 13L16.6 14.1L17.5 17.6M6.5 17.6L7.4 14.1L4 13M17.5 6.4L16.6 9.9L20 11" },
        { "spark", "M12 3L14 10L21 12L14 14L12 21L10 14L3 12L10 10Z" },
        { "half", "M12 3.5A8.5 8.5 0 1 1 12 20.5A8.5 8.5 0 1 1 12 3.5M12 3.5V20.5M12 8H19.3M12 12H20.5M12 16H19.3" },
        { "moon", "M20 14.5A8.5 8.5 0 1 1 9.5 4A7 7 0 0 0 20 14.5Z" },
        { "flame", "M12 3C13 7 18 9 18 14.5A6 6 0 0 1 6 14.5C6 12 7.5 10.5 8.5 9C9 11 10 11.5 11 11.5C12.5 9 11 6 12 3Z" },
        { "stretch", "M3 5H21V16H3ZM9 20H15M12 16V20M7.5 10.5H16.5M9.5 8.5L7.5 10.5L9.5 12.5M14.5 8.5L16.5 10.5L14.5 12.5" },
        { "screen", "M3 5H21V16H3ZM9 20H15M12 16V20" },
        { "keys", "M3 6H21V18H3ZM7 10V10.1M12 10V10.1M17 10V10.1M8 14H16" },
        { "chat", "M4 5H20V16H11L7 20V16H4Z" },
        { "star", "M12 3.5L14.6 9L20.6 9.7L16.2 13.8L17.4 19.8L12 16.8L6.6 19.8L7.8 13.8L3.4 9.7L9.4 9Z" },
        { "lock", "M8 11V8A4 4 0 0 1 16 8V11M5.5 11H18.5V20H5.5Z" },
        { "chip", "M7 7H17V17H7ZM10 10H14V14H10ZM9.5 3.5V7M14.5 3.5V7M9.5 17V20.5M14.5 17V20.5M3.5 9.5H7M3.5 14.5H7M17 9.5H20.5M17 14.5H20.5" },
        { "cross", "M12 3V9M12 15V21M3 12H9M15 12H21M12 12V12.1" },
        { "clip", "M3.5 6.5H15.5V17.5H3.5ZM15.5 11L20.5 8V16L15.5 13" },
        { "plus", "M12 5V19M5 12H19" },
    };
    auto it = cache.find(id);
    if (it == cache.end()) it = cache.emplace(id, svg.count(id) ? juce::Drawable::parseSVGPath(svg.at(id)) : juce::Path()).first;
    return it->second;
}

inline void drawIcon(juce::Graphics& g, const juce::String& id, juce::Rectangle<float> box, juce::Colour c, float stroke = 1.8f, bool filled = false)
{
    const float k = juce::jmin(box.getWidth(), box.getHeight()) / 24.0f;
    const auto t = juce::AffineTransform::scale(k).translated(box.getCentreX() - 12.0f * k, box.getCentreY() - 12.0f * k);
    g.setColour(c);
    if (filled) g.fillPath(iconPath(id), t);
    g.strokePath(iconPath(id), juce::PathStrokeType(stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), t);
}

struct ProfileMark { juce::String icon; juce::Colour colour; };  // no icon: the profile's initial

inline ProfileMark markOf(const juce::String& name)
{
    using C = juce::Colour;
    static const std::map<juce::String, ProfileMark> own {
        { tx("Personnalisé"), { "sliders", C(0xff8ea6ff) } }, { tx("Cinéma argentique"), { "film", C(0xfff0c27a) } },
        { "Jeu", { "pad", C(0xff3fe0a5) } }, { "Chaud", { "sun", C(0xffffa14d) } }, { "Froid", { "snow", C(0xff6fd0ff) } },
        { "Vif", { "spark", C(0xffff7aa8) } }, { tx("Désaturé"), { "half", C(0xffc3c8d2) } },
        { "Mode nuit", { "moon", C(0xffb3a1ff) } }, { "Rust nuit", { "flame", C(0xffff7f5c) } } };
    if (const auto it = own.find(name); it != own.end()) return it->second;
    static const juce::uint32 others[] { 0xff8ea6ff, 0xff3fe0a5, 0xffffa14d, 0xff6fd0ff, 0xffff7aa8, 0xffb3a1ff, 0xfff0c27a };
    return { {}, C(others[(size_t) (name.hashCode() & 0x7fffffff) % std::size(others)]) };
}

inline void drawMark(juce::Graphics& g, const juce::String& name, juce::Rectangle<float> box, juce::Colour c)
{
    const auto m = markOf(name);
    if (m.icon.isNotEmpty()) { drawIcon(g, m.icon, box, c); return; }
    g.setColour(c);
    g.setFont(font(box.getHeight() * 0.95f, true));
    g.drawText(name.substring(0, 1).toUpperCase(), box, juce::Justification::centred, false);
}
}
