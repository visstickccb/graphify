#pragma once
#include "Chime.h"
#include "Theme.h"
#include <map>

// Little sounds of the window, and the movements shared by its pages
namespace vv
{
void playWav(const std::vector<char>* wav);  // returns at once; a new sound takes the place of the one before, nullptr only stops it
bool animationsOff();                        // Windows' setting "animation effects"
}

namespace ui
{
// A sound for each button clicked, by what it does, and a fainter one when the mouse goes over a button with a "chime" property.
// "chime": its own note on the scale, or -1 when what it starts makes the sound. Listens to the whole window, no button has to know.
// Silent as soon as another program, a game above all, is in front.
struct Sounds : juce::MouseListener, private juce::Thread
{
    Sounds() : juce::Thread("Sounds") { here = this; }
    ~Sounds() override
    {
        here = nullptr;
        stopThread(2000);
        vv::playWav(nullptr);  // Windows may still be reading one of them
    }

    void play(vv::Chime c, int step = 0)
    {
        if (!on || !juce::Process::isForegroundProcess()) return;
        auto& wav = made[{ c, step }];
        if (wav.empty()) wav = vv::chimeWav(vv::chimeWave(c, step));
        next = &wav;  // a map never moves what it holds
        if (isThreadRunning()) notify(); else startThread();
    }

    static int chimeOf(const juce::Button& b) { return b.getProperties().getWithDefault("chime", -2); }

    void mouseEnter(const juce::MouseEvent& e) override
    {
        if (auto* b = dynamic_cast<juce::Button*>(e.eventComponent); b != nullptr && chimeOf(*b) >= 0) play(vv::Chime::hover);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (auto* b = dynamic_cast<juce::Button*>(e.eventComponent)) was = b->getToggleState();
    }

    // Called after the button did its work: its new state says whether something was switched
    void mouseUp(const juce::MouseEvent& e) override
    {
        auto* b = dynamic_cast<juce::Button*>(e.eventComponent);
        if (b == nullptr || !b->isEnabled() || !b->contains(e.getPosition())) return;
        const int note = chimeOf(*b);
        if (note == -1) return;
        if (note >= 0) play(vv::Chime::page, note);
        else if (b->getToggleState() != was && b->getClickingTogglesState()) play(was ? vv::Chime::off : vv::Chime::on);
        else play(vv::Chime::tap);
    }

    bool on = true;
    static inline Sounds* here = nullptr;

private:
    // Off the window's thread, as opening the sound card can take a moment. Asleep between two sounds
    void run() override
    {
        while (!threadShouldExit())
        {
            if (auto* wav = next.exchange(nullptr)) vv::playWav(wav);
            wait(-1);
        }
    }
    bool was = false;
    std::map<std::pair<vv::Chime, int>, std::vector<char>> made;
    std::atomic<const std::vector<char>*> next { nullptr };
};

inline void chime(vv::Chime c, int step = 0) { if (Sounds::here != nullptr) Sounds::here->play(c, step); }

// A picture of a part of the window, as sharp as the screen
inline juce::Image pictureOf(juce::Component& c, juce::Rectangle<int> area)
{
    auto* peer = c.getPeer();
    return c.createComponentSnapshot(area, true, peer != nullptr ? (float) peer->getPlatformScaleFactor() : 1.0f);
}

inline float easeOut(float t) { t = 1.0f - juce::jlimit(0.0f, 1.0f, t); return 1.0f - t * t * t; }

// A page that opens slides into place: one picture of it moves, the page itself is drawn only once
struct PageIn : juce::Component
{
    PageIn() { setOpaque(true); setInterceptsMouseClicks(false, false); }

    void play(juce::Component& window, juce::Rectangle<int> area)
    {
        stop();
        if (still || !window.isShowing() || area.isEmpty()) return;
        picture = pictureOf(window, area);
        setBounds(area);
        since = juce::Time::getMillisecondCounterHiRes();
        setVisible(true);
        move.start();
    }

    void stop() { move.stop(); setVisible(false); picture = {}; }

    void paint(juce::Graphics& g) override
    {
        const float t = easeOut((float) (juce::Time::getMillisecondCounterHiRes() - since) / kTime);
        g.fillAll(bg);
        if (code)  // drawn from the top down, as on an old screen
        {
            const int y = juce::roundToInt((float) getHeight() * t);
            g.setColour(cyan.withAlpha(0.8f * (1.0f - t)));
            g.fillRect(0, y, getWidth(), 2);
            g.reduceClipRegion(0, 0, getWidth(), y);
            g.setOpacity(1.0f);
            g.drawImage(picture, getLocalBounds().toFloat());
            return;
        }
        g.setOpacity(0.4f + 0.6f * t);  // never down to black: that would flash
        g.drawImage(picture, getLocalBounds().toFloat().translated(0.0f, 22.0f * (1.0f - t)));
    }

private:
    static constexpr float kTime = 220.0f;
    juce::Image picture;
    double since = 0.0;
    Motion move { *this, [this](float)
    {
        if (juce::Time::getMillisecondCounterHiRes() - since >= kTime) { stop(); return false; }
        repaint();
        return true;
    } };
};
}
