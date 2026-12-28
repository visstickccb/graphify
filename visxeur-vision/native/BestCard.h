#pragma once
#include "Screens.h"

namespace ui
{
// In a corner of the screen once a game is closed. It leaves by itself, unless the mouse is on it
struct CornerCard : juce::Component, private juce::Timer
{
    CornerCard()
    {
        momentary(close);
        addAndMakeVisible(close);
        close.onClick = [this] { leave(); };
        close.setTitle(tx("Fermer"));
        setAlwaysOnTop(true);
        setAlpha(0.0f);
    }
    // above: the height of what is in the corner already
    void appear(int w, int h, int above = 0)
    {
        setSize(w, h);
        addToDesktop(juce::ComponentPeer::windowIsTemporary);
        const auto* screen = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay();
        const auto there = getLocalBounds().withPosition((screen != nullptr ? screen->userArea : juce::Rectangle<int>(1280, 720)).getBottomRight() - juce::Point<int>(getWidth() + 14, getHeight() + 14 + above));
        setBounds(there.translated(0, 18));
        setVisible(true);  // without taking the keyboard from what the player is doing
        juce::Desktop::getInstance().getAnimator().animateComponent(this, there, 1.0f, 240, false, 1.0, 0.0);
        startTimer(20000);
    }
    void paint(juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(dark);
        g.fillRoundedRectangle(r, corner(18.0f));
        g.setColour(juce::Colours::white.withAlpha(0.12f));
        g.drawRoundedRectangle(r, corner(18.0f), 1.0f);
    }
    void resized() override { close.setBounds(getWidth() - 46, 8, 38, 38); }
    std::function<void()> onLeave;

protected:
    void leave() { stopTimer(); if (onLeave) onLeave(); }

private:
    void timerCallback() override { if (isMouseOver(true)) startTimer(4000); else leave(); }
    Pill close { juce::String::fromUTF8("×") };
};

// The video its clips became
struct BestCard : CornerCard
{
    BestCard(const juce::File& video, juce::Image picture, const juce::String& game, int clips, int above)
        : file(video), thumb(std::move(picture)), line(game + "  ·  " + juce::String(clips) + tx(" clips montés"))
    {
        for (auto* b : { &watch, &folder }) { momentary(*b); addAndMakeVisible(b); }
        watch.setToggleState(true, juce::dontSendNotification);
        watch.onClick = [this] { file.startAsProcess(); leave(); };
        folder.onClick = [this] { file.revealToUser(); leave(); };
        appear(388, 176, above);
    }

    void paint(juce::Graphics& g) override
    {
        CornerCard::paint(g);
        const auto pic = juce::Rectangle<float>(14.0f, 14.0f, 83.0f, 148.0f);
        {
            juce::Graphics::ScopedSaveState s(g);
            juce::Path p;
            p.addRoundedRectangle(pic, corner(10.0f));
            g.reduceClipRegion(p);
            g.setColour(raised);
            g.fillRect(pic);
            if (thumb.isValid()) g.drawImage(thumb, pic, juce::RectanglePlacement::fillDestination);
            else drawIcon(g, "clip", pic.withSizeKeepingCentre(30.0f, 30.0f), cyan);
        }
        g.setColour(text);
        g.setFont(font(18.0f, true));
        g.drawText(tx("Ton best-of est prêt"), 114, 18, 224, 28, juce::Justification::centredLeft, true);
        g.setColour(muted);
        g.setFont(font(13.5f));
        g.drawText(line, 114, 46, 258, 22, juce::Justification::centredLeft, true);
        g.drawText(tx("À la verticale, prêt à poster."), 114, 68, 258, 22, juce::Justification::centredLeft, true);
    }
    void resized() override
    {
        CornerCard::resized();
        auto r = getLocalBounds().withTrimmedLeft(111).reduced(0, 14).withTrimmedRight(12).removeFromBottom(44);
        watch.setBounds(r.removeFromLeft(110));
        folder.setBounds(r);
    }

private:
    const juce::File file;
    const juce::Image thumb;
    const juce::String line;
    Pill watch { tx("Regarder"), Pill::Look::grad }, folder { tx("Voir dans le dossier"), Pill::Look::chan };
};
}
