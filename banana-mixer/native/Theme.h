#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>

// Palette and shapes from web/style.css, so the native window looks like the Python dashboard
namespace ui
{
inline const juce::Colour bg { 0xff000000 }, text { 0xfff2f3f7 }, muted { 0xff8b8fa0 },
    magenta { 0xffff4fd8 }, cyan { 0xff4fd8ff }, hot { 0xffff5d6c }, dark { 0xff05050a };

inline juce::ColourGradient gradientH(juce::Rectangle<float> r)
{
    return juce::ColourGradient(magenta, r.getX(), r.getCentreY(), cyan, r.getRight(), r.getCentreY(), false);
}

// Gradient-rim card: dark glass fill, magenta-to-cyan rim
inline void paintCard(juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xd1121218), r.getX(), r.getY(),
                                           juce::Colour(0xdb06060a), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle(r, 24.0f);
    juce::ColourGradient rim(magenta.withAlpha(0.6f), r.getTopLeft(), cyan.withAlpha(0.3f), r.getBottomRight(), false);
    rim.addColour(0.45, cyan.withAlpha(0.3f));
    g.setGradientFill(rim);
    g.drawRoundedRectangle(r.reduced(0.5f), 24.0f, 1.0f);
}

inline void styleLabel(juce::Label& l, float size, juce::Colour c, bool bold = false,
                       juce::Justification j = juce::Justification::centredLeft)
{
    l.setFont(juce::Font(juce::FontOptions().withName("Segoe UI").withHeight(size).withStyle(bold ? "Bold" : "Regular")));
    l.setColour(juce::Label::textColourId, c);
    l.setJustificationType(j);
}

// Pill button: plain glass, gradient when on (grad), red when on (hot), radio-style chip (chan)
class Pill : public juce::Button
{
public:
    enum class Look { plain, grad, hot, chan };

    Pill(const juce::String& label, Look l = Look::plain) : juce::Button(label), look(l) { setClickingTogglesState(true); }

    void paintButton(juce::Graphics& g, bool over, bool) override
    {
        auto r = getLocalBounds().toFloat().reduced(1.0f);
        const float rad = r.getHeight() * 0.5f;
        const bool on = getToggleState();
        const bool filled = on && (look == Look::grad || look == Look::hot);
        if (filled)
        {
            if (look == Look::grad) g.setGradientFill(gradientH(r));
            else g.setColour(hot);
            g.fillRoundedRectangle(r, rad);
        }
        else
        {
            g.setColour(juce::Colours::white.withAlpha(over ? 0.09f : 0.05f));
            g.fillRoundedRectangle(r, rad);
            g.setColour(look == Look::chan && on ? cyan.withAlpha(0.6f) : juce::Colours::white.withAlpha(0.14f));
            g.drawRoundedRectangle(r, rad, 1.0f);
        }
        juce::Colour fg = ui::text;  // qualified: juce::Button has its own private 'text' member
        if (filled) fg = look == Look::hot ? juce::Colour(0xff1a0306) : dark;
        else if (look == Look::chan && !on) fg = muted;
        g.setColour(fg);
        g.setFont(juce::Font(juce::FontOptions().withName("Segoe UI").withHeight(13.0f).withStyle("Bold")));
        g.drawText(getButtonText(), r, juce::Justification::centred, false);
    }

private:
    Look look;
};

// Level meter, -60 dB to 0 dB, cyan at the bottom, magenta, then hot at the top
class Meter : public juce::Component
{
public:
    void setPeak(float linear)
    {
        const float db = linear > 0.0f ? 20.0f * std::log10(linear) : -90.0f;
        const float level = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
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
            g.setGradientFill(juce::ColourGradient(ui::cyan, c.x - R, c.y + R, ui::magenta, c.x + R, c.y - R, false));
            g.strokePath(arc, stroke);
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
            g.fillRoundedRectangle(track.withRight(pos), 2.0f);
            g.setColour(ui::text);
            g.fillEllipse(pos - 7.0f, track.getCentreY() - 7.0f, 14.0f, 14.0f);
        }
    }
};

inline Theme& theme()
{
    static Theme t;
    return t;
}
} // namespace ui
