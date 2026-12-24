#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include "Display.h"
#include "Icons.h"
#include "Macro.h"

namespace vv
{
// A picture laid over the game, that lets the mouse and the keyboard through. Nothing is drawn in the game itself
class Overlay
{
public:
    Overlay();
    ~Overlay();
    void show(const juce::Image& image, juce::Point<int> corner, float opacity);  // in the screen's own pixels
    void hide();  // the window goes too: one left over a game would cost it images

private:
    struct Window;
    std::unique_ptr<Window> window;
};

// How far the mouse itself is pushed while this exists (a game may hold the pointer still)
class MousePush
{
public:
    MousePush();
    ~MousePush();
    juce::Point<float> take();  // since the last call

private:
    struct Sink;
    std::unique_ptr<Sink> sink;
};

juce::Rectangle<int> frontArea();  // the screen of the window in front, in its own pixels
}

namespace ui
{
// The app's logo as an eye: the ring is its iris, the dot its pupil. open: -1 dazzled .. 0 at rest .. 1 in the dark.
// gaze: where it looks, up to 1 long; the ring's opening turns that way
inline void drawEye(juce::Graphics& g, juce::Rectangle<float> box, float open, juce::Colour c, juce::Colour pupil = juce::Colours::white, juce::Point<float> gaze = {})
{
    const auto m = box.getCentre();
    const float R = juce::jmin(box.getWidth(), box.getHeight()) * 0.5f, thick = R * juce::jmap(open, -1.0f, 1.0f, 0.46f, 0.2f), r = R - thick * 0.5f;
    const float gap = 0.92f * 0.5f, middle = gaze.isOrigin() ? juce::MathConstants<float>::pi * 0.36f : std::atan2(gaze.x, -gaze.y);
    juce::Path ring;
    ring.addCentredArc(m.x, m.y, r, r, 0.0f, middle + gap, middle - gap + juce::MathConstants<float>::twoPi, true);
    g.setColour(c);
    g.strokePath(ring, juce::PathStrokeType(thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const float p = R * juce::jmap(open, -1.0f, 1.0f, 0.14f, 0.5f);
    const auto at = m + gaze * (R - thick - p) * 0.7f;
    g.setColour(pupil);
    g.fillEllipse(at.x - p, at.y - p, 2.0f * p, 2.0f * p);
}

// One thing the app can do in a game: a slice of the wheel, a shortcut, a bubble
struct Deed
{
    juce::String id, name, hint;  // hint: what choosing it would do
    juce::String icon;            // empty: the mark of the profile, id "p:" and its name
    juce::Colour colour;
    bool on = false, locked = false;
};

inline void drawDeed(juce::Graphics& g, const Deed& d, juce::Rectangle<float> box, juce::Colour c)
{
    static const std::map<juce::String, juce::Path> own {
        { "power", juce::Drawable::parseSVGPath("M12 3.5V11.5M7.2 6A8 8 0 1 0 16.8 6") },
        { "back", juce::Drawable::parseSVGPath("M8.5 5.5L4 10L8.5 14.5M4 10H14.5A5 5 0 0 1 14.5 20H10") } };
    if (d.icon == "eye") { drawEye(g, box.reduced(box.getWidth() * 0.06f), 0.2f, c, c); return; }
    if (d.icon.isEmpty()) { drawMark(g, d.id.substring(2), box, c); return; }
    const auto it = own.find(d.icon);
    if (it == own.end()) { drawIcon(g, d.icon, box, c); return; }
    const float k = box.getWidth() / 24.0f;
    g.setColour(c);
    g.strokePath(it->second, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), juce::AffineTransform::scale(k).translated(box.getX(), box.getY()));
}

static constexpr int kSlices = 8;
struct WheelLook
{
    std::array<float, kSlices> glow {};  // 0..1 per slice: how much it is picked
    float grow = 1.0f;                   // 0..1 as the wheel opens
    juce::Point<float> gaze;
    // One step towards the slice picked (-1: none) and where the mouse is pushed; false once there
    bool step(int hot, juce::Point<float> to, float seconds)
    {
        bool moving = false;
        for (int i = 0; i < kSlices; ++i)
        {
            auto& v = glow[(size_t) i];
            const float want = i == hot ? 1.0f : 0.0f;
            if (std::abs(want - v) < 0.02f) { moving = moving || v != want; v = want; continue; }
            v += (want - v) * towards(seconds, 0.033f);
            moving = true;
        }
        if (gaze.getDistanceFrom(to) > 0.02f) { gaze += (to - gaze) * towards(seconds, 0.031f); moving = true; }
        return moving;
    }
};

// deeds: always kSlices of them, the first on top then clockwise; one without an id is an empty slice. editing: empty slices show a +
inline void drawWheel(juce::Graphics& g, juce::Rectangle<float> box, const std::vector<Deed>& deeds, const WheelLook& look, int hot, bool editing = false)
{
    const auto m = box.getCentre();
    const float R = box.getWidth() * 0.46f * (0.88f + 0.12f * look.grow), r = R * 0.45f, gap = R * 0.024f, corner = R * 0.05f;
    const float step = juce::MathConstants<float>::twoPi / (float) kSlices;
    if (!editing)
    {
        juce::ColourGradient shade(juce::Colours::black.withAlpha(0.55f), m, juce::Colours::transparentBlack, { box.getRight(), m.y }, true);
        shade.addColour(0.86, juce::Colours::black.withAlpha(0.42f));
        g.setGradientFill(shade);
        g.fillEllipse(box);
    }
    for (int i = 0; i < juce::jmin(kSlices, (int) deeds.size()); ++i)
    {
        const auto& d = deeds[(size_t) i];
        const float lit = look.glow[(size_t) i], a = step * (float) i, half = step * 0.5f;
        const juce::Point<float> way(std::sin(a), -std::cos(a));
        const auto c = m + way * (R * 0.035f * lit);
        const float outer = R - corner, inner = r + corner;
        auto side = [&](float at) { return half - std::asin((gap * 0.5f + corner) / at); };
        juce::Path slice, rim;
        slice.addCentredArc(c.x, c.y, outer, outer, 0.0f, a - side(outer), a + side(outer), true);
        slice.addCentredArc(c.x, c.y, inner, inner, 0.0f, a + side(inner), a - side(inner), false);
        slice.closeSubPath();
        juce::PathStrokeType(corner * 2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath(rim, slice);
        slice.addPath(rim);
        const bool empty = d.id.isEmpty();
        g.setColour((empty ? juce::Colour(0x66181b21) : juce::Colour(editing ? 0xff22262e : 0xf0171a20)).interpolatedWith(empty ? juce::Colour(0xff2b303a) : d.colour, lit));
        g.fillPath(slice);

        const auto mid = m + way * (R * 0.725f + R * 0.035f * lit);
        const float icon = R * 0.19f;
        if (empty)
        {
            if (editing) drawIcon(g, "plus", juce::Rectangle<float>(icon, icon).withCentre(mid), muted.interpolatedWith(text, lit), 1.8f);
            continue;
        }
        const auto ink = text.interpolatedWith(dark, lit);
        drawDeed(g, d, juce::Rectangle<float>(icon, icon).withCentre(mid.translated(0.0f, -R * 0.055f)), d.colour.interpolatedWith(dark, lit));
        if (d.locked) drawIcon(g, "lock", juce::Rectangle<float>(icon * 0.55f, icon * 0.55f).withCentre(mid.translated(icon * 0.82f, -R * 0.12f)), ink.withAlpha(0.7f), 1.5f);
        g.setColour(ink);
        g.setFont(font(juce::jmax(9.5f, R * 0.067f), true));
        g.drawFittedText(d.name, juce::Rectangle<float>(R * 0.42f, R * 0.17f).withCentre(mid.translated(0.0f, R * 0.115f)).toNearestInt(), juce::Justification::centred, 2, 0.9f);
        if (d.on)  // what is running now: a small light on the inner side
        {
            juce::Path mark;
            mark.addCentredArc(c.x, c.y, r + corner * 0.75f, r + corner * 0.75f, 0.0f, a - 0.13f, a + 0.13f, true);
            g.setColour(d.colour.interpolatedWith(dark, lit));
            g.strokePath(mark, juce::PathStrokeType(R * 0.018f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }
    const float c = r - gap;
    g.setColour(juce::Colour(editing ? 0xff101216 : 0xf00e0f12));
    g.fillEllipse(m.x - c, m.y - c, c * 2.0f, c * 2.0f);
    const bool picked = hot >= 0 && hot < (int) deeds.size() && (editing || deeds[(size_t) hot].id.isNotEmpty());
    const auto& d = picked ? deeds[(size_t) hot] : deeds.front();
    const auto eye = juce::Rectangle<float>(c * 0.92f, c * 0.92f).withCentre(m.translated(0.0f, picked ? -c * 0.22f : 0.0f));
    drawEye(g, eye, picked ? 0.45f : 0.0f, picked && d.id.isNotEmpty() ? d.colour : juce::Colour(0xff8ea6ff), juce::Colours::white, look.gaze);
    if (!picked) return;
    g.setColour(text);
    g.setFont(font(juce::jmax(10.0f, R * 0.066f), true));
    g.drawFittedText(d.id.isEmpty() ? tx("Choisir") : editing ? tx("Changer") : d.hint, juce::Rectangle<float>(c * 1.6f, c * 0.5f).withCentre(m.translated(0.0f, c * 0.55f)).toNearestInt(), juce::Justification::centred, 2, 0.9f);
}

// The wheel over the game: open while its key is held, a push of the mouse picks, letting go does it
class Wheel : private juce::Timer
{
public:
    std::function<void(const juce::String& id)> onPick;
    bool isOpen() const { return push != nullptr; }
    void open(std::vector<Deed> list, int vk);

private:
    void timerCallback() override;
    std::vector<Deed> deeds;
    std::unique_ptr<vv::MousePush> push;  // while the key is held
    vv::Overlay overlay;
    juce::Rectangle<int> screen;
    juce::Point<float> way;
    WheelLook look;
    juce::Image image;
    double since = 0;
    int key = 0, hot = -1;
    float opacity = 0.0f;
};

// A line at the top of the screen for a second and a half: what a key just changed, without leaving the game
class Bubble : private juce::Timer
{
public:
    void say(const Deed& about, const juce::String& line, double forMs = 1500);

private:
    void timerCallback() override;
    vv::Overlay overlay;
    juce::Image image;
    juce::Point<int> corner;
    double since = 0, stay = 1500;
};
}
