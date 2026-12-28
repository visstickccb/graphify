#pragma once
#include "Lang.h"
#include <cmath>

// Palette and shapes from web/style.css, so the native window looks like the Python dashboard
namespace ui
{
#ifdef VX_OPTIC_PALETTE  // VX Optic and Visxeur Audio: flat and neutral, with one accent (both names below)
#ifndef VX_ACCENT
#define VX_ACCENT 0xff8ea6ff
#endif
// The themes. accent 0: the app's own (in VX Optic, the colour of the chosen profile). code: a terminal, not only colours. tier: who gets it, as in Account::opens
struct Skin { const char* id; const char* name; juce::uint32 bg, card, raised, text, muted, dark, accent, second; bool code; int tier = 0; };
inline const Skin skins[] {
    { "nuit",     "Nuit",     0xff0e0f12, 0xff17191e, 0xff1d2026, 0xfff4f5f7, 0xff969ca8, 0xff101114, 0, 0, false },
    { "terminal", "Terminal", 0xff010302, 0xff06100a, 0xff0a1a10, 0xffd9ffe6, 0xff62b383, 0xff02120a, 0xff2bff88, 0xff2bff88, true },
    { "neon",     "Néon",     0xff0a0613, 0xff150d25, 0xff1f1437, 0xfff7f1ff, 0xffa898c8, 0xff12061f, 0xff3fe3ff, 0xffff4fd8, false },
    { "ocean",    "Océan",    0xff06111a, 0xff0c1d2a, 0xff13293a, 0xffeff9fd, 0xff8cadc0, 0xff031019, 0xff38d6c8, 0xff4a9dff, false },
    { "braise",   "Braise",   0xff110907, 0xff1e110e, 0xff2a1814, 0xfffff4ef, 0xffbf9a8e, 0xff1c0a05, 0xffff9a4d, 0xffff5d4d, false },
    { "sakura",   "Sakura",   0xff130b10, 0xff20131b, 0xff2c1b26, 0xfffff3f8, 0xffc3a0b3, 0xff1d0a14, 0xffffa3cb, 0xffff7ab0, false },
    { "galaxie",  "Galaxie",  0xff070717, 0xff101030, 0xff1a1945, 0xfff1efff, 0xff9c9ac9, 0xff0c0a22, 0xffb79bff, 0xff5f7dff, false, 1 },
    { "or",       "Or",       0xff0c0a06, 0xff19150c, 0xff262011, 0xfffff8e6, 0xffb9a986, 0xff191203, 0xffffc857, 0xffffe9a8, false, 2 },
};
inline const Skin* skin = &skins[0];
inline juce::Colour bg { 0xff0e0f12 }, text { 0xfff4f5f7 }, muted { 0xff969ca8 }, dark { 0xff101114 }, cardTop { 0xff17191e }, raised { 0xff1d2026 };
inline const juce::Colour hot { 0xffff6b6b }, violet { 0xffb44cff };
inline juce::Colour magenta { VX_ACCENT }, cyan { VX_ACCENT };  // VX Optic: follows the chosen profile
inline bool code = false;

// The same for both apps, like the language. Read before a window is made: its parts keep the colours they are born with
inline juce::File skinFile() { return vxlang::file().getSiblingFile("theme.txt"); }
inline void pickSkin(const Skin& s) { skin = &s; skinFile().getParentDirectory().createDirectory(); skinFile().replaceWithText(s.id); }
inline void wear()
{
    skin = &skins[0];
    const auto id = skinFile().loadFileAsString().trim();
    for (auto& s : skins) if (id == s.id) skin = &s;
    using C = juce::Colour;
    bg = C(skin->bg), cardTop = C(skin->card), raised = C(skin->raised), text = C(skin->text), muted = C(skin->muted), dark = C(skin->dark);
    cyan = C(skin->accent != 0 ? skin->accent : (juce::uint32) VX_ACCENT);
    magenta = C(skin->accent != 0 ? skin->second : (juce::uint32) VX_ACCENT);
    code = skin->code;
}
#else
inline const juce::Colour bg { 0xff000000 }, text { 0xfff2f3f7 }, muted { 0xff8b8fa0 },
    magenta { 0xffff4fd8 }, cyan { 0xff4fd8ff }, hot { 0xffff5d6c }, dark { 0xff05050a }, violet { 0xffb44cff },
    cardTop { 0xd1121218 }, cardBottom { 0xdb06060a };
inline constexpr bool code = false;
#endif

inline float corner(float usual) { return code ? juce::jmin(usual, 5.0f) : usual; }  // how round a box is

using vxlang::tx;
using vxlang::raw;
using vxlang::comma;

// The grades and their colour, the same on the site and on the Discord server. "ceo" is the site's word for Creator
struct Grade { juce::String name; juce::Colour colour; bool said = false; };  // said: written before the name of who has it
inline Grade gradeOf(const juce::String& id)
{
    using C = juce::Colour;
    if (id == "ceo") return { "Creator", C(0xffff4d5e), true };
    if (id == "cocreator") return { "Co-Creator", C(0xff6f7dff), true };
    if (id == "staff") return { "Staff", C(0xff7fd0ff), true };
    if (id == "investor") return { tx("Investisseur"), C(0xff2bff5b), true };
    if (id == "streamer") return { "Streamer", C(0xffff8a3d), true };
    if (id == "premium") return { "Premium", C(0xffffc857) };
    if (id == "booster") return { "Booster", violet };
    return { "Basic", C(0xff5b616d) };
}
inline Grade gradeFor(int tier) { return gradeOf(tier == 1 ? "booster" : tier == 2 ? "premium" : "basic"); }  // what Account::opens asks for

// Windows' own "animation effects" switched off: nothing moves here either. Nor on a PC that cannot keep up (Motion)
inline bool still = false;
inline int late = 0;  // pictures that came too late, less those on time

// An animation in step with the screen, 60 to 240 times a second: step(seconds since the last one) is called until it returns false.
// Nothing runs the rest of the time, nor while the window is away. slow: for what moves without end, 80 times a second at most.
// A step must not close the window it is in
class Motion : private juce::ComponentPeer::VBlankListener, private juce::ComponentListener
{
public:
    Motion(juce::Component& c, std::function<bool(float)> s, bool slowly = false) : owner(c), step(std::move(s)), slow(slowly) {}
    ~Motion() override { stop(); }

    void start()
    {
        if (std::exchange(on, true)) return;
        last = 0.0;
        owner.addComponentListener(this);
        attach();
    }
    void stop()
    {
        if (!std::exchange(on, false)) return;
        owner.removeComponentListener(this);
        if (juce::ComponentPeer::isValidPeer(peer)) peer->removeVBlankListener(this);
        peer = nullptr;
    }
    bool running() const { return on; }

private:
    void attach()  // to the window the component is in now
    {
        auto* was = std::exchange(peer, owner.getPeer());
        if (peer != nullptr) peer->addVBlankListener(this);
        if (was != peer && juce::ComponentPeer::isValidPeer(was)) was->removeVBlankListener(this);
    }
    void componentParentHierarchyChanged(juce::Component&) override { attach(); }
    void onVBlank(double now) override
    {
        const double past = last > 0.0 ? now - last : 1.0 / 60.0;
        if (slow && past < 0.012) return;
        if (past < 0.045) late = juce::jmax(0, late - 1);
        else if (past < 0.5 && ++late >= 24) still = true;  // things at their place at once feel smoother than things that jerk their way there
        last = now;
        if (!step((float) juce::jlimit(0.001, 0.05, past))) stop();
    }
    juce::Component& owner;
    const std::function<bool(float)> step;
    const bool slow;
    bool on = false;
    double last = 0.0;
    juce::ComponentPeer* peer = nullptr;
};

// How much of the way to go in that time: the same movement at every refresh rate (two thirds of the way after "slack" seconds)
inline float towards(float seconds, float slack) { return 1.0f - std::exp(-seconds / slack); }

// A list that glides to where the wheel sends it
struct Scroller : juce::Viewport
{
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        const auto here = getViewPosition();
        if (glide.running() && here.y == juce::roundToInt(at)) setViewPosition(here.x, to);  // the next notch adds up
        Viewport::mouseWheelMove(e, w);
        to = getViewPositionY();
        if (still || w.isSmooth || to == here.y) { glide.stop(); return; }
        if (!glide.running() || here.y != juce::roundToInt(at)) at = (float) here.y;
        setViewPosition(getViewPositionX(), here.y);
        glide.start();
    }

private:
    bool step(float seconds)
    {
        if (getViewPositionY() != juce::roundToInt(at)) return false;  // the bar was dragged, or the list changed
        at += ((float) to - at) * towards(seconds, 0.06f);
        if (std::abs((float) to - at) < 0.6f) at = (float) to;
        setViewPosition(getViewPositionX(), juce::roundToInt(at));
        return juce::roundToInt(at) != to;
    }
    int to = 0;
    float at = 0.0f;
    Motion glide { *this, [this](float s) { return step(s); } };
};

// Hover, press and on / off of a button, sliding to their new value in about 150 ms.
// The button calls changed() from its buttonStateChanged()
class Feel
{
public:
    explicit Feel(juce::Button& b) : button(b) {}
    float over = 0.0f, down = 0.0f, on = 0.0f;

    void changed()
    {
        if (still || !button.isShowing()) { step(1.0f); move.stop(); }
        else move.start();
    }

    // The button a little smaller while it is pressed
    juce::AffineTransform press(float by = 0.04f) const
    {
        const auto c = button.getLocalBounds().toFloat().getCentre();
        return juce::AffineTransform::scale(1.0f - by * down, 1.0f - by * down, c.x, c.y);
    }

private:
    bool step(float by)
    {
        bool there = true;
        auto go = [&](float& v, bool to)
        {
            v += ((to ? 1.0f : 0.0f) - v) * by;
            if (std::abs((to ? 1.0f : 0.0f) - v) < 0.01f) v = to ? 1.0f : 0.0f;
            else there = false;
        };
        go(over, button.isOver());
        go(down, button.isDown());
        go(on, button.getToggleState());
        return there;
    }
    juce::Button& button;
    Motion move { button, [this](float seconds) { const bool there = step(towards(seconds, 0.05f)); button.repaint(); return !there; } };
};

inline juce::Font font(float size, bool bold = false)
{
    // Consolas is wider: a little smaller, the same words fit in the same places
    return juce::Font(juce::FontOptions().withName(code ? "Consolas" : "Segoe UI").withHeight(code ? size * 0.88f : size).withStyle(bold ? "Bold" : "Regular"));
}

// Soft neon glow behind a shape, like box-shadow: var(--glow)
inline void glow(juce::Graphics& g, const juce::Path& p, juce::Colour c, int radius = 14)
{
#ifdef VX_OPTIC_PALETTE
    juce::ignoreUnused(g, p, c, radius);
    return;
#endif
    juce::DropShadow(c, radius, {}).drawForPath(g, p);
}

// The soft shadow of a shape in `area`, kShade times smaller (a blur has no detail), to keep. JUCE's DropShadow blurs again at each picture, in 2 x radius passes
// of the graphics card: up to a second each time on a PC without a real one. Here the processor does it, once
constexpr int kShade = 4;
inline juce::Image shadeOf(const juce::Path& shape, juce::Rectangle<int> area, juce::Colour c, int radius)
{
    const int w = (area.getWidth() + kShade - 1) / kShade, h = (area.getHeight() + kShade - 1) / kShade;
    const juce::SoftwareImageType plain;
    juce::Image flat(juce::Image::SingleChannel, w, h, true, plain), soft(juce::Image::SingleChannel, w, h, true, plain), out(juce::Image::ARGB, w, h, true, plain);
    {
        juce::Graphics g(flat);
        g.setColour(juce::Colours::white);
        g.fillPath(shape, juce::AffineTransform::translation((float) -area.getX(), (float) -area.getY()).scaled(1.0f / (float) kShade));
    }
    juce::ImageEffects::applySingleChannelBoxBlurEffect(juce::jmax(1, juce::roundToInt((float) radius / (float) (kShade * kShade))), flat, soft);  // passes: their width grows as a square root
    juce::Graphics g(out);
    g.setColour(c);
    g.drawImageAt(soft, 0, 0, true);
    return out;
}
inline void drawShade(juce::Graphics& g, const juce::Image& shade, juce::Point<int> at)
{
    g.setOpacity(1.0f);
    g.drawImage(shade, juce::Rectangle<int>(at.x, at.y, shade.getWidth() * kShade, shade.getHeight() * kShade).toFloat());
}

// Under a rounded box, wherever it is
inline void boxShadow(juce::Graphics& g, juce::Rectangle<float> box, float corner, float alpha, int radius, int down)
{
    const auto area = box.getSmallestIntegerContainer().translated(0, down).expanded(radius);
    const auto key = ("shade " + juce::String(area.getWidth()) + " " + juce::String(area.getHeight()) + " " + juce::String(corner) + " " + juce::String(alpha) + " " + juce::String(radius)).hashCode64();
    auto shade = juce::ImageCache::getFromHashCode(key);
    if (shade.isNull())
    {
        juce::Path p;
        p.addRoundedRectangle(box.translated(0.0f, (float) down), corner);
        shade = shadeOf(p, area, juce::Colours::black.withAlpha(alpha), radius);
        juce::ImageCache::addImageToCache(shade, key);
    }
    drawShade(g, shade, area.getPosition());
}

inline juce::ColourGradient gradientH(juce::Rectangle<float> r)
{
    return juce::ColourGradient(magenta, r.getX(), r.getCentreY(), cyan, r.getRight(), r.getCentreY(), false);
}

// Gradient-rim card: dark glass fill, magenta-to-cyan rim
inline void paintCard(juce::Graphics& g, juce::Rectangle<float> r)
{
#ifdef VX_OPTIC_PALETTE
    g.setColour(cardTop);
    g.fillRoundedRectangle(r, corner(16.0f));
    if (code) { g.setColour(cyan.withAlpha(0.22f)); g.drawRoundedRectangle(r, corner(16.0f), 1.0f); }
#else
    g.setGradientFill(juce::ColourGradient(cardTop, r.getX(), r.getY(),
                                           cardBottom, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle(r, 24.0f);
    // Glass sheen: soft light on the upper part and a thin highlight along the top edge
    g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.055f), r.getX(), r.getY(),
                                           juce::Colours::transparentWhite, r.getX(), r.getY() + juce::jmin(140.0f, r.getHeight() * 0.45f), false));
    g.fillRoundedRectangle(r, 24.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.22f), r.getCentreX(), r.getY(),
                                           juce::Colours::transparentWhite, r.getX() + 24.0f, r.getY(), true));
    g.drawHorizontalLine((int) r.getY() + 1, r.getX() + 24.0f, r.getRight() - 24.0f);
    juce::ColourGradient rim(magenta.withAlpha(0.6f), r.getTopLeft(), cyan.withAlpha(0.3f), r.getBottomRight(), false);
    rim.addColour(0.45, cyan.withAlpha(0.3f));
    g.setGradientFill(rim);
    g.drawRoundedRectangle(r.reduced(0.5f), 24.0f, 1.0f);
#endif
}

inline void styleLabel(juce::Label& l, float size, juce::Colour c, bool bold = false,
                       juce::Justification j = juce::Justification::centredLeft)
{
    l.setFont(font(size, bold));
    l.setColour(juce::Label::textColourId, c);
    l.setJustificationType(j);
}

// Pill button: plain glass, gradient when on (grad), red when on (hot), radio-style chip (chan)
class Pill : public juce::Button
{
public:
    enum class Look { plain, grad, hot, chan };

    Pill(const juce::String& label, Look l = Look::plain) : juce::Button(label), look(l) { setClickingTogglesState(true); }

    // Solid colour instead of the gradient when on (the grade on the account button); transparent = off
    void setTint(juce::Colour c) { tint = c; repaint(); }

    void buttonStateChanged() override { feel.changed(); }

    void paintButton(juce::Graphics& g, bool, bool) override
    {
        g.addTransform(feel.press());
        auto r = getLocalBounds().toFloat().reduced(3.0f);  // room for the glow
#ifdef VX_OPTIC_PALETTE
        const float rad = code ? 4.0f : 10.0f;
#else
        const float rad = r.getHeight() * 0.5f;
#endif
        const float on = feel.on, filled = look == Look::grad || look == Look::hot ? on : 0.0f;
        if (filled < 1.0f)
        {
            g.setColour(juce::Colours::white.withAlpha(0.05f + 0.05f * feel.over));
            g.fillRoundedRectangle(r, rad);
            const auto rim = juce::Colours::white.withAlpha(0.14f);
            g.setColour(look == Look::chan ? rim.interpolatedWith(cyan.withAlpha(0.6f), on) : rim);
            g.drawRoundedRectangle(r, rad, 1.0f);
        }
        if (filled > 0.0f)
        {
            juce::Path shape;
            shape.addRoundedRectangle(r, rad);
            glow(g, shape, (!tint.isTransparent() ? tint : look == Look::hot ? hot : magenta).withAlpha(0.35f * filled));
            if (tint.isTransparent() && look == Look::grad)
            {
                auto grad = gradientH(r);
                grad.multiplyOpacity(filled);
                g.setGradientFill(grad);
            }
            else g.setColour((!tint.isTransparent() ? tint : hot).withMultipliedAlpha(filled));
            g.fillRoundedRectangle(r, rad);
            g.setColour(juce::Colours::white.withAlpha(0.14f * filled * feel.over));
            g.fillRoundedRectangle(r, rad);
        }
        const auto resting = look == Look::chan ? muted.interpolatedWith(ui::text, on) : ui::text;  // qualified: juce::Button has its own private 'text' member
        g.setColour(resting.interpolatedWith(look == Look::hot ? juce::Colour(0xff1a0306) : dark, filled));
        g.setFont(font(13.0f, true));
        g.drawText(getButtonText(), r, juce::Justification::centred, false);
    }

private:
    Look look;
    juce::Colour tint { juce::Colours::transparentBlack };
    Feel feel { *this };
};

// Start menu entry, so typing the app's name (or "visxeur") in Windows search finds it; made again when the exe has moved
inline void startMenuEntry(const juce::String& name)
{
   #if JUCE_WINDOWS
    const auto me = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
    const auto lnk = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                         .getChildFile("Microsoft\\Windows\\Start Menu\\Programs").getChildFile(name + ".lnk");
    if (lnk.getLinkedTarget() != me) me.createShortcut(name, lnk);
   #else
    juce::ignoreUnused(name);
   #endif
}

// Button that acts once per click instead of staying on
inline void momentary(Pill& p) { p.setClickingTogglesState(false); }

// Level meter, -60 dB to 0 dB, cyan at the bottom, magenta, then hot at the top
class Meter : public juce::Component
{
public:
    void setPeak(float linear)
    {
        const float db = linear > 0.0f ? 20.0f * std::log10(linear) : -90.0f;
        // Instant rise, smooth fall (about 0.8 s from top to bottom at 30 frames per second)
        const float level = juce::jmax(juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f), fill - 0.04f);
        if (level != fill)
        {
            fill = level;
            repaint();
        }
    }

    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour(juce::Colour(0xcc000000));
        g.fillRoundedRectangle(r, 6.0f);
        g.setColour(juce::Colours::white.withAlpha(0.08f));
        g.drawRoundedRectangle(r.reduced(0.5f), 6.0f, 1.0f);
        if (fill <= 0.0f) return;
        juce::ColourGradient grad(cyan, r.getX(), r.getBottom(), hot, r.getX(), r.getY(), false);
        grad.addColour(0.8, magenta);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(r.withTop(r.getBottom() - r.getHeight() * fill), 6.0f);
    }

private:
    float fill = 0.0f;
};

// Look and feel for knobs (rotary) and faders/pans (linear), same geometry as makeKnob in web/app.js
class Theme : public juce::LookAndFeel_V4
{
public:
    Theme() { dress(); }

    void dress()
    {
        setColour(juce::ComboBox::backgroundColourId, juce::Colour(0x0dffffff));
        setColour(juce::ComboBox::outlineColourId, juce::Colour(0x24ffffff));
        setColour(juce::ComboBox::textColourId, ui::text);
        setColour(juce::ComboBox::arrowColourId, cyan);
        setColour(juce::ComboBox::focusedOutlineColourId, cyan);
#ifdef VX_OPTIC_PALETTE
        const auto menu = raised;
#else
        const juce::Colour menu(0xf00c0c12);
#endif
        setColour(juce::ScrollBar::thumbColourId, juce::Colour(0x38ffffff));  // JUCE's own is a blue that no theme has
        setColour(juce::PopupMenu::backgroundColourId, menu);
        setColour(juce::PopupMenu::textColourId, ui::text);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, magenta.withAlpha(0.3f));
        setColour(juce::PopupMenu::highlightedTextColourId, ui::text);
        setColour(juce::TooltipWindow::backgroundColourId, menu);
        setColour(juce::TooltipWindow::textColourId, ui::text);
    }

    juce::Font getComboBoxFont(juce::ComboBox&) override { return font(13.0f); }
    juce::Font getPopupMenuFont() override { return font(14.0f); }

    static juce::TextLayout helpText(const juce::String& said)
    {
        juce::AttributedString a;
        a.append(said, font(13.0f), ui::text);
        juce::TextLayout t;
        t.createLayout(a, 300.0f);
        return t;
    }
    juce::Rectangle<int> getTooltipBounds(const juce::String& said, juce::Point<int> at, juce::Rectangle<int> area) override
    {
        const auto t = helpText(said);
        const int w = juce::roundToInt(t.getWidth()) + 26, h = juce::roundToInt(t.getHeight()) + 18;
        return juce::Rectangle<int>(at.x > area.getCentreX() ? at.x - w : at.x, at.y > area.getCentreY() ? at.y - h - 10 : at.y + 22, w, h).constrainedWithin(area.reduced(6));
    }
    void drawTooltip(juce::Graphics& g, const juce::String& said, int w, int h) override
    {
        const auto r = juce::Rectangle<int>(w, h).toFloat().reduced(0.5f);
        g.setColour(findColour(juce::TooltipWindow::backgroundColourId));
        g.fillRoundedRectangle(r, 10.0f);
        g.setColour(juce::Colours::white.withAlpha(0.14f));
        g.drawRoundedRectangle(r, 10.0f, 1.0f);
        helpText(said).draw(g, r.reduced(12.5f, 8.5f));
    }

#ifdef VX_OPTIC_PALETTE
    void drawCallOutBoxBackground(juce::CallOutBox& box, juce::Graphics& g, const juce::Path& path, juce::Image& kept) override  // kept: emptied by the box when it moves
    {
        if (kept.isNull())
        {
            auto low = path;
            low.applyTransform(juce::AffineTransform::translation(0.0f, 6.0f));
            kept = shadeOf(low, box.getLocalBounds(), juce::Colours::black.withAlpha(0.5f), 18);
        }
        drawShade(g, kept, {});
        g.setColour(raised);
        g.fillPath(path);
        if (code) { g.setColour(cyan.withAlpha(0.35f)); g.strokePath(path, juce::PathStrokeType(1.0f)); }
    }
#endif

    void drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        const auto r = juce::Rectangle<float>(0.0f, 0.0f, (float) w, (float) h).reduced(0.5f);
        g.setColour(box.findColour(juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle(r, 12.0f);
        g.setColour(box.hasKeyboardFocus(true) ? cyan.withAlpha(0.6f) : box.findColour(juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle(r, 12.0f, 1.0f);
        juce::Path arrow;
        const float ax = (float) w - 18.0f, ay = (float) h * 0.5f;
        arrow.startNewSubPath(ax - 4.0f, ay - 2.0f);
        arrow.lineTo(ax, ay + 2.0f);
        arrow.lineTo(ax + 4.0f, ay - 2.0f);
        g.setColour(cyan);
        g.strokePath(arrow, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds(10, 1, box.getWidth() - 34, box.getHeight() - 2);
        label.setFont(getComboBoxFont(box));
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float startA, float endA,
                          juce::Slider&) override
    {
        const float s = (float) juce::jmin(w, h) / 66.0f;
        const auto c = juce::Rectangle<float>((float) x, (float) y, (float) w, (float) h).getCentre();
        const float R = 26.0f * s, angle = startA + pos * (endA - startA);
        const auto stroke = juce::PathStrokeType(6.0f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

        juce::Path track;
        track.addCentredArc(c.x, c.y, R, R, 0.0f, startA, endA, true);
        g.setColour(juce::Colours::white.withAlpha(0.10f));
        g.strokePath(track, stroke);

        if (pos > 0.005f)
        {
            juce::Path arc;
            arc.addCentredArc(c.x, c.y, R, R, 0.0f, startA, angle, true);
            juce::Path outline;
            stroke.createStrokedPath(outline, arc);
            glow(g, outline, cyan.withAlpha(0.45f), 6);
            g.setGradientFill(juce::ColourGradient(ui::cyan, c.x - R, c.y + R, ui::magenta, c.x + R, c.y - R, false));
            g.fillPath(outline);
        }

        g.setColour(juce::Colour(0xff111118));
        g.fillEllipse(c.x - 18.0f * s, c.y - 18.0f * s, 36.0f * s, 36.0f * s);
        g.setColour(juce::Colours::white.withAlpha(0.10f));
        g.drawEllipse(c.x - 18.0f * s, c.y - 18.0f * s, 36.0f * s, 36.0f * s, 1.0f);
        g.setColour(ui::text);
        g.drawLine(c.x, c.y, c.x + 15.6f * s * std::sin(angle), c.y - 15.6f * s * std::cos(angle), 2.5f);
    }

    void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                          juce::Slider::SliderStyle style, juce::Slider& sl) override
    {
        const juce::Colour accent = sl.findColour(juce::Slider::trackColourId);
        g.setColour(juce::Colours::white.withAlpha(0.10f));
        if (style == juce::Slider::LinearVertical)
        {
            const float cx = (float) x + (float) w * 0.5f;
            const juce::Rectangle<float> track(cx - 2.0f, (float) y, 4.0f, (float) h);
            g.fillRoundedRectangle(track, 2.0f);
            g.setColour(accent);
            g.fillRoundedRectangle(track.withTop(pos), 2.0f);
            g.setColour(ui::text);
            g.fillRoundedRectangle(cx - 11.0f, pos - 5.0f, 22.0f, 10.0f, 5.0f);
        }
        else
        {
            const juce::Rectangle<float> track((float) x, (float) y + (float) h * 0.5f - 2.0f, (float) w, 4.0f);
            g.fillRoundedRectangle(track, 2.0f);
            g.setColour(accent);
            const float from = sl.getProperties().contains("middle") ? track.getCentreX() : track.getX();
            g.fillRoundedRectangle(track.withLeft(juce::jmin(from, pos)).withRight(juce::jmax(from, pos)), 2.0f);
            g.setColour(ui::text);
            g.fillEllipse(pos - 7.0f, track.getCentreY() - 7.0f, 14.0f, 14.0f);
        }
    }
};

// Borderless-window caption buttons: minimise, maximise/restore, close (red on hover, as on Windows)
class CaptionButton : public juce::Button
{
public:
    enum class Kind { minimise, maximise, close };
    explicit CaptionButton(Kind k) : juce::Button({}), kind(k) {}
    bool maximised = false;

    void paintButton(juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat();
        if (over || down)
        {
            g.setColour(kind == Kind::close ? juce::Colour(down ? 0xfff1707a : 0xffe81123) : juce::Colours::white.withAlpha(down ? 0.14f : 0.08f));
            g.fillRect(r);
        }
        g.setColour(over && kind == Kind::close ? juce::Colours::white : ui::text.withAlpha(0.85f));
        const auto c = r.getCentre();
        if (kind == Kind::minimise)
            g.drawLine(c.x - 5.0f, c.y, c.x + 5.0f, c.y, 1.0f);
        else if (kind == Kind::close)
        {
            g.drawLine(c.x - 5.0f, c.y - 5.0f, c.x + 5.0f, c.y + 5.0f, 1.1f);
            g.drawLine(c.x + 5.0f, c.y - 5.0f, c.x - 5.0f, c.y + 5.0f, 1.1f);
        }
        else if (maximised)
        {
            g.drawRect(juce::Rectangle<float>(c.x - 5.0f, c.y - 3.0f, 8.0f, 8.0f), 1.0f);
            g.drawLine(c.x - 3.0f, c.y - 3.0f, c.x - 3.0f, c.y - 5.0f, 1.0f);
            g.drawLine(c.x - 3.0f, c.y - 5.0f, c.x + 5.0f, c.y - 5.0f, 1.0f);
            g.drawLine(c.x + 5.0f, c.y - 5.0f, c.x + 5.0f, c.y + 3.0f, 1.0f);
            g.drawLine(c.x + 5.0f, c.y + 3.0f, c.x + 3.0f, c.y + 3.0f, 1.0f);
        }
        else
            g.drawRect(juce::Rectangle<float>(c.x - 5.0f, c.y - 5.0f, 10.0f, 10.0f), 1.0f);
    }

private:
    Kind kind;
};

inline Theme& theme()
{
    static Theme t;
    return t;
}
} // namespace ui
