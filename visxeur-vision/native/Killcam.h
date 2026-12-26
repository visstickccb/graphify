#pragma once
#include "Bubble.h"
#include "Clips.h"
#include "Montage.h"
#include "Screens.h"

namespace ui
{
// The last seconds again, slowed on the action, laid over the game: the mouse and the keys go through it. It shows the app's
// own recording and nothing else. The file is thrown away at the end
class Killcam : private juce::Timer
{
public:
    Killcam(const juce::File& f, const juce::String& key) : file { f }, close(key), screen(vv::frontArea()),
        k(juce::jlimit(0.7f, 1.6f, (float) screen.getHeight() / 1080.0f)), wide(juce::jmin(1280, juce::roundToInt((float) screen.getWidth() * 0.42f)) / 4 * 4), player(f, wide)
    {
        player.onReady = [this](bool ok)
        {
            if (!ok) { leave(); return; }
            cut = vv::killCut(player.sound(), player.length());
            player.play(0, cut);
        };
        player.onPicture = [this](const juce::Image& p) { if (leaving == 0) draw(p); };
        player.onEnd = [this] { leave(); };
    }
    ~Killcam() override { player.onPicture = nullptr; }

    std::function<void()> onEnd;  // it may be destroyed from here on, not inside
    void leave()
    {
        if (leaving != 0) return;
        leaving = juce::Time::getMillisecondCounterHiRes();
        player.stop();
        startTimer(15);
    }

private:
    void draw(const juce::Image& picture)
    {
        const auto e = [this](float v) { return v * k; };
        const int edge = juce::roundToInt(e(3.0f)), foot = juce::roundToInt(e(46.0f));
        const auto pic = picture.getBounds().translated(edge, edge);
        if (canvas.isNull()) canvas = juce::Image(juce::Image::ARGB, pic.getWidth() + 2 * edge, pic.getHeight() + edge + foot, true, juce::SoftwareImageType());
        const double at = player.position(), slow0 = cut.from() - cut.start, slow1 = cut.made(cut.to());
        const bool slowed = at >= slow0 && at < slow1;
        const juce::Colour red(0xffff5c6c), colour = slowed ? red : text;
        juce::Graphics g(canvas);
        const auto all = canvas.getBounds().toFloat();
        juce::Path shape;
        shape.addRoundedRectangle(all, corner(e(16.0f)));
        g.reduceClipRegion(shape);
        g.setColour(slowed ? red : juce::Colour(0xff121419));
        g.fillRect(all);
        g.setColour(juce::Colour(0xff121419));
        g.fillRect(all.withTop((float) pic.getBottom()));
        g.drawImageAt(picture, pic.getX(), pic.getY());

        auto line = all.withTop((float) pic.getBottom()).reduced(e(16.0f), 0.0f);
        g.setColour(red.withAlpha(0.55f + 0.45f * (float) std::cos(at * 6.0)));
        g.fillEllipse(line.removeFromLeft(e(10.0f)).withSizeKeepingCentre(e(10.0f), e(10.0f)));
        g.setFont(font(e(15.0f), true));
        g.setColour(text);
        g.drawText("KILLCAM", line.withTrimmedLeft(e(9.0f)), juce::Justification::centredLeft, false);
        g.setFont(font(e(13.0f), slowed));
        g.setColour(slowed ? red : muted);
        g.drawText(slowed ? tx("Ralenti") : close.isNotEmpty() ? close + tx("  fermer") : juce::String(), line, juce::Justification::centredRight, false);
        // Where it is, with the slowed part marked
        const auto bar = line.withTrimmedLeft(e(100.0f)).withTrimmedRight(e(92.0f)).withSizeKeepingCentre(line.getWidth() - e(192.0f), e(4.0f));
        const auto x = [&](double t) { return bar.getX() + bar.getWidth() * (float) juce::jlimit(0.0, 1.0, t / juce::jmax(0.1, cut.length())); };
        g.setColour(juce::Colours::white.withAlpha(0.14f));
        g.fillRoundedRectangle(bar, bar.getHeight() * 0.5f);
        g.setColour(red.withAlpha(0.45f));
        g.fillRect(bar.withLeft(x(slow0)).withRight(x(slow1)));
        g.setColour(colour);
        g.fillRoundedRectangle(bar.withRight(juce::jmax(x(at), bar.getX() + bar.getHeight())), bar.getHeight() * 0.5f);
        lay(juce::jmin(1.0f, (float) at / 0.18f));
    }
    void lay(float opacity)
    {
        if (canvas.isNull()) return;
        const int gap = juce::roundToInt(28.0f * k);
        overlay.show(canvas, { screen.getRight() - canvas.getWidth() - gap, screen.getCentreY() - canvas.getHeight() / 2 }, opacity);
    }
    void timerCallback() override
    {
        const auto left = 1.0f - (float) (juce::Time::getMillisecondCounterHiRes() - leaving) / 180.0f;
        if (left > 0.0f && canvas.isValid()) { lay(left); return; }
        stopTimer();
        overlay.hide();
        if (onEnd) onEnd();
    }

    struct Gone { juce::File f; ~Gone() { f.deleteFile(); } } file;  // before the player, so after it when they go: it reads the file
    const juce::String close;  // the key that closes it
    const juce::Rectangle<int> screen;
    const float k;
    const int wide;
    vv::Overlay overlay;
    juce::Image canvas;
    vv::Cut cut;
    double leaving = 0;
    vv::ClipPlayer player;
};
}
