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
        { "home", "M4 11L12 4L20 11V19.5H14.5V14H9.5V19.5H4Z" },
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
        { "gauge", "M5.6 18.5A8.8 8.8 0 1 1 18.4 18.5M12 13.5L16 8.8M12 13.5V13.6" },
        { "cross", "M12 3V9M12 15V21M3 12H9M15 12H21M12 12V12.1" },
        { "phone", "M8 3H16A2 2 0 0 1 18 5V19A2 2 0 0 1 16 21H8A2 2 0 0 1 6 19V5A2 2 0 0 1 8 3M11 18H13" },
        { "live", "M12 10.2A1.8 1.8 0 1 1 12 13.8A1.8 1.8 0 1 1 12 10.2M8.2 15.8A5.4 5.4 0 0 1 8.2 8.2M15.8 8.2A5.4 5.4 0 0 1 15.8 15.8M5.3 18.7A9.5 9.5 0 0 1 5.3 5.3M18.7 5.3A9.5 9.5 0 0 1 18.7 18.7" },
        { "clip", "M3.5 6.5H15.5V17.5H3.5ZM15.5 11L20.5 8V16L15.5 13" },
        { "faders", "M6 4V20M12 4V20M18 4V20M4 14.5H8M10 8.5H14M16 16H20" },
        { "wave", "M3 12H5M7.5 8V16M11 4.5V19.5M14.5 8V16M18 10.5V13.5M20.8 12V12.1" },
        { "bass", "M7 3H17A1.5 1.5 0 0 1 18.5 4.5V19.5A1.5 1.5 0 0 1 17 21H7A1.5 1.5 0 0 1 5.5 19.5V4.5A1.5 1.5 0 0 1 7 3ZM12 10A4 4 0 1 1 12 18A4 4 0 1 1 12 10M12 13.8V14.2M12 6.3V6.4" },
        { "mic", "M12 3.5A3 3 0 0 1 15 6.5V11.5A3 3 0 0 1 9 11.5V6.5A3 3 0 0 1 12 3.5ZM5.5 11.5A6.5 6.5 0 0 0 18.5 11.5M12 18V20.5" },
        { "grid", "M4.5 4.5H10V10H4.5ZM14 4.5H19.5V10H14ZM4.5 14H10V19.5H4.5ZM14 14H19.5V19.5H14Z" },
        { "head", "M4 15V12A8 8 0 0 1 20 12V15M4 14H7.5V20H5.5A1.5 1.5 0 0 1 4 18.5ZM20 14H16.5V20H18.5A1.5 1.5 0 0 0 20 18.5Z" },
        { "down", "M12 4.5V19M6 13L12 19L18 13" },
        { "up", "M12 19.5V5M6 11L12 5L18 11" },
        { "play", "M8 5.5L18.5 12L8 18.5Z" },
        { "plus", "M12 5V19M5 12H19" },
        { "sound", "M4 9.5V14.5H7.5L12 18.5V5.5L7.5 9.5ZM15 9.2A4 4 0 0 1 15 14.8M17.6 6.5A8 8 0 0 1 17.6 17.5" },
        { "mute", "M4 9.5V14.5H7.5L12 18.5V5.5L7.5 9.5ZM16 9.5L21 14.5M21 9.5L16 14.5" },
        { "picture", "M5 4.5H19A2 2 0 0 1 21 6.5V17.5A2 2 0 0 1 19 19.5H5A2 2 0 0 1 3 17.5V6.5A2 2 0 0 1 5 4.5ZM3.5 17.5L9 11.5L13 15.5L16 12.5L20.5 17M15.5 7.5A1.5 1.5 0 1 1 15.5 10.5A1.5 1.5 0 1 1 15.5 7.5" },
        { "undo", "M8.5 5.5L4 10L8.5 14.5M4 10H14.5A5 5 0 0 1 14.5 20H10" },
        { "right", "M4.5 12H19M13 6L19 12L13 18" },
        { "check", "M5 12.5L10 17.5L19.5 7" },
        { "close", "M6 6L18 18M18 6L6 18" },
        { "bin", "M5 7H19M9 7V4.5H15V7M6.5 7L7.5 19.5H16.5L17.5 7M10.5 10.5V16M13.5 10.5V16" },
        { "cut", "M6 5A2.5 2.5 0 1 1 6 10A2.5 2.5 0 1 1 6 5M6 14A2.5 2.5 0 1 1 6 19A2.5 2.5 0 1 1 6 14M8 8.8L20 17M8 15.2L20 7" },
        { "note", "M9 17.5V5.5L19 3.5V15.5M6.5 15A2.5 2.5 0 1 1 6.5 20A2.5 2.5 0 1 1 6.5 15M16.5 13A2.5 2.5 0 1 1 16.5 18A2.5 2.5 0 1 1 16.5 13" },
        { "pointer", "M6 3.5L19 11L12.8 12.6L9.6 18.5Z" },
        { "palette", "M12 3.5A8.5 8.5 0 1 0 12 20.5C13.4 20.5 13.9 19.3 13.4 18.2C12.8 16.9 13.7 15.5 15.1 15.5H17.3A3.2 3.2 0 0 0 20.5 12.3A8.6 8.6 0 0 0 12 3.5ZM7.5 12V12.1M9.4 8V8.1M14.4 8V8.1" },
        { "search", "M10.5 4A6.5 6.5 0 1 1 10.5 17A6.5 6.5 0 1 1 10.5 4M15.4 15.4L20.5 20.5" },
        { "net", "M2.5 9.2A14 14 0 0 1 21.5 9.2M5.7 12.7A9.4 9.4 0 0 1 18.3 12.7M8.9 16A4.8 4.8 0 0 1 15.1 16M12 19.4V19.5" },
        { "help", "M12 3.5A8.5 8.5 0 1 1 12 20.5A8.5 8.5 0 1 1 12 3.5M9.4 9.7A2.6 2.6 0 1 1 13.3 11.9C12.4 12.4 12 12.9 12 13.8M12 16.6V16.7" },
        { "bolt", "M13 3L5 13.5H11L10 21L19 10H13Z" },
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
        { raw("Personnalisé"), { "sliders", C(0xff8ea6ff) } }, { raw("Cinéma argentique"), { "film", C(0xfff0c27a) } },
        { "Jeu", { "pad", C(0xff3fe0a5) } }, { "Chaud", { "sun", C(0xffffa14d) } }, { "Froid", { "snow", C(0xff6fd0ff) } },
        { "Vif", { "spark", C(0xffff7aa8) } }, { raw("Désaturé"), { "half", C(0xffc3c8d2) } },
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

// Left bar entry: icon over its name. Its pill opens from the middle when the page is chosen
struct NavButton : juce::Button
{
    NavButton(const juce::String& i, const juce::String& label) : juce::Button(label), icon(i) {}
    void buttonStateChanged() override { feel.changed(); }
    void paintButton(juce::Graphics& g, bool, bool) override
    {
        auto r = getLocalBounds().toFloat();
        const auto pill = r.removeFromTop(juce::jmin(38.0f, r.getHeight() - 15.0f)).withSizeKeepingCentre(56.0f, 34.0f);
        const float on = feel.on, over = feel.over;
        g.setColour(juce::Colours::white.withAlpha(0.06f * over * (1.0f - on)));
        g.fillRoundedRectangle(pill, corner(17.0f));
        g.setColour(cyan.withAlpha(0.18f * on));
        g.fillRoundedRectangle(pill.withSizeKeepingCentre(34.0f + 22.0f * on, 34.0f), corner(17.0f));
        const float size = 22.0f * (1.0f + 0.12f * over - 0.16f * feel.down);
        const auto resting = muted.interpolatedWith(ui::text, juce::jmax(on, over));
        drawIcon(g, icon, pill.withSizeKeepingCentre(size, size), tint.isTransparent() ? resting.interpolatedWith(cyan, on) : tint);
        g.setColour(resting);
        g.setFont(font(11.5f, true));
        g.drawFittedText(getButtonText(), r.toNearestInt(), juce::Justification::centredTop, 2);
    }
    const juce::String icon;
    int tab = -1;
    juce::Colour tint { juce::Colours::transparentBlack };
    Feel feel { *this };
};
}
