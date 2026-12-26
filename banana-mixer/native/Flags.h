#pragma once
#include "Theme.h"

namespace ui
{
// The window as it was before a change of look: it leaves by a hole that grows from the mouse
struct Leaving : juce::Component
{
    Leaving(juce::Image was, juce::Point<float> at) : picture(std::move(was)), from(at) { setInterceptsMouseClicks(false, false); }
    // Its picture is taken while it still has the look it leaves; nothing when nobody sees it
    static std::unique_ptr<Leaving> of(juce::Component& w)
    {
        auto* peer = w.getPeer();
        if (still || peer == nullptr || !w.isShowing() || peer->isMinimised()) return {};
        return std::make_unique<Leaving>(w.createComponentSnapshot(w.getLocalBounds(), true, (float) peer->getPlatformScaleFactor()), w.getMouseXYRelative().toFloat());
    }
    void over(juce::Component& fresh)
    {
        setBounds(fresh.getLocalBounds());
        fresh.addAndMakeVisible(this);
        move.start();
    }
    void paint(juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        float far = 0.0f;
        for (auto c : { r.getTopLeft(), r.getTopRight(), r.getBottomLeft(), r.getBottomRight() }) far = juce::jmax(far, c.getDistanceFrom(from));
        far *= t * t * (3.0f - 2.0f * t);
        juce::Path rest;
        rest.setUsingNonZeroWinding(false);
        rest.addRectangle(r);
        rest.addEllipse(juce::Rectangle<float>(far * 2.0f, far * 2.0f).withCentre(from));
        g.reduceClipRegion(rest);
        g.drawImage(picture, r);
    }
    juce::Image picture;
    const juce::Point<float> from;
    float t = 0.0f;
    Motion move { *this, [this](float s)
    {
        t += s / 0.5f;
        if (t < 1.0f) { repaint(); return true; }
        setVisible(false);
        picture = {};
        return false;
    } };
};

// The window made again in place, for other settings (Backup), the other language or another theme
template <class Main> void remake(Main& now, std::function<void()> between)
{
    const juce::Component::SafePointer<juce::DocumentWindow> window(now.template findParentComponentOfClass<juce::DocumentWindow>());
    juce::MessageManager::callAsync([w = window, between]
    {
        if (w == nullptr) return;
        auto was = Leaving::of(*w);
        w->clearContentComponent();
        between();
        auto* fresh = new Main();
        w->setContentOwned(fresh, false);
        if (was == nullptr) return;
        was->over(*fresh);
        fresh->leaving = std::move(was);
    });
}

// The two languages, as round flags at the top of the window: the lit one is in use
struct Flag : juce::Button
{
    Flag(bool isEnglish, std::function<void(bool)> pick) : juce::Button(isEnglish ? "English" : tx("Français")), en(isEnglish)
    {
        setTooltip(getButtonText());
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        onClick = [this, pick] { if (en != vxlang::english()) pick(en); };
    }
    void buttonStateChanged() override { feel.changed(); }
    void paintButton(juce::Graphics& g, bool, bool) override
    {
        using C = juce::Colour;
        const bool used = en == vxlang::english();
        const auto r = getLocalBounds().toFloat().withSizeKeepingCentre(22.0f, 22.0f);
        const auto c = r.getCentre();
        g.addTransform(feel.press(0.08f));
        g.beginTransparencyLayer(used ? 1.0f : 0.5f + 0.4f * feel.over);
        g.saveState();
        juce::Path round;
        round.addEllipse(r);
        g.reduceClipRegion(round);
        if (en)
        {
            g.fillAll(C(0xff1f3a93));
            const auto cross = [&](float w, C colour, float in) { g.setColour(colour); for (float s : { -1.0f, 1.0f }) g.drawLine(c.x - 14.0f, c.y - 14.0f * s * in, c.x + 14.0f, c.y + 14.0f * s * in, w); };
            cross(4.6f, juce::Colours::white, 1.0f);
            cross(1.7f, C(0xffd8283c), 1.0f);
            g.setColour(juce::Colours::white);
            g.fillRect(r.withSizeKeepingCentre(7.4f, 22.0f));
            g.fillRect(r.withSizeKeepingCentre(22.0f, 7.4f));
            g.setColour(C(0xffd8283c));
            g.fillRect(r.withSizeKeepingCentre(4.2f, 22.0f));
            g.fillRect(r.withSizeKeepingCentre(22.0f, 4.2f));
        }
        else
        {
            g.fillAll(juce::Colours::white);
            g.setColour(C(0xff2548b8));
            g.fillRect(r.withWidth(7.6f));
            g.setColour(C(0xffe5303f));
            g.fillRect(r.withLeft(r.getRight() - 7.6f));
        }
        g.restoreState();
        g.endTransparencyLayer();
        if (used) { g.setColour(ui::text); g.drawEllipse(r.expanded(2.6f), 1.4f); }
    }

    const bool en;
    Feel feel { *this };
};

struct Flags : juce::Component
{
    explicit Flags(std::function<void(bool)> pick) : fr(false, pick), en(true, pick) { addAndMakeVisible(fr); addAndMakeVisible(en); }
    void resized() override { fr.setBounds(getLocalBounds().removeFromLeft(getWidth() / 2)); en.setBounds(getLocalBounds().removeFromRight(getWidth() / 2)); }
    Flag fr, en;
};
}
