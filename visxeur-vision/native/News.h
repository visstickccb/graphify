#pragma once
#include "ClipsPage.h"
#include "SightPage.h"

namespace ui
{
// Once after an update: what is new, shown moving rather than told
struct NewsPage : juce::Component, private juce::Timer
{
    struct Item { juce::String title, line, button; std::function<void()> go; };
    static constexpr int kArts = 4;  // in this order: Vision auto, the vision test, the wheel, the video for TikTok

    // force: Vision auto's, 0..1, so that the pictures show what this account really gets
    NewsPage(const juce::String& head, const juce::String& under, std::array<Item, kArts> list, std::vector<Deed> wheel, float force)
        : items(std::move(list)), deeds(std::move(wheel)), strength(force)
    {
        styleLabel(title, 30.0f, text, true, juce::Justification::centred);
        title.setText(head, juce::dontSendNotification);
        styleLabel(sub, 14.5f, muted, false, juce::Justification::centred);
        sub.setText(under, juce::dontSendNotification);
        for (auto* l : { &title, &sub }) addAndMakeVisible(l);
        for (size_t i = 0; i < items.size(); ++i)
        {
            tries[i].setButtonText(items[i].button);
            momentary(tries[i]);
            tries[i].onClick = [this, i] { const auto go = items[i].go; shut(); go(); };
            addAndMakeVisible(tries[i]);
        }
        momentary(done);
        done.setToggleState(true, juce::dontSendNotification);
        done.onClick = [this] { shut(); };
        addAndMakeVisible(done);
        setWantsKeyboardFocus(true);
        startTimerHz(30);
    }

    std::function<void()> onClose;
    void shut() { stopTimer(); if (onClose) onClose(); }
    bool keyPressed(const juce::KeyPress& k) override { if (k != juce::KeyPress::escapeKey) return false; shut(); return true; }

    void resized() override
    {
        auto r = getLocalBounds().reduced(32, 0);
        r = r.withSizeKeepingCentre(juce::jmin(r.getWidth(), 1240), juce::jmin(r.getHeight() - 24, 640));
        title.setBounds(r.removeFromTop(42));
        sub.setBounds(r.removeFromTop(24));
        r.removeFromTop(22);
        done.setBounds(r.removeFromBottom(44).withSizeKeepingCentre(190, 44));
        r.removeFromBottom(20);
        const int gap = 16, w = (r.getWidth() - gap * (kArts - 1)) / kArts;
        for (int i = 0; i < kArts; ++i)
        {
            auto c = r.removeFromLeft(w);
            r.removeFromLeft(gap);
            cards[(size_t) i] = c;
            tries[(size_t) i].setBounds(c.removeFromBottom(54).reduced(14, 0).withTrimmedBottom(14));
            c.removeFromBottom(118);
            arts[(size_t) i] = c;
        }
        build();
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(bg);
        for (int i = 0; i < kArts; ++i)
        {
            const auto c = cards[(size_t) i].toFloat(), a = arts[(size_t) i].toFloat();
            juce::Path card;
            card.addRoundedRectangle(c, 20.0f);
            g.setColour(cardTop);
            g.fillPath(card);
            if (g.clipRegionIntersects(arts[(size_t) i]))
            {
                juce::Graphics::ScopedSaveState s(g);
                g.reduceClipRegion(card);
                g.reduceClipRegion(arts[(size_t) i]);
                art(g, i, a);
            }
            auto t = c.withTrimmedTop(a.getHeight()).reduced(18.0f, 16.0f);
            g.setColour(text);
            g.setFont(font(17.0f, true));
            g.drawText(items[(size_t) i].title, t.removeFromTop(24.0f), juce::Justification::centredLeft, true);
            g.setColour(muted);
            g.setFont(font(13.0f));
            g.drawFittedText(items[(size_t) i].line, t.withTrimmedTop(4.0f).withHeight(58.0f).toNearestInt(), juce::Justification::topLeft, 3, 1.0f);
        }
    }

private:
    static double now() { return juce::Time::getMillisecondCounterHiRes() / 1000.0; }

    // The part of a picture that fills a place, at its size
    static juce::Image cut(const juce::Image& from, int w, int h, float across)
    {
        juce::Image out(juce::Image::RGB, juce::jmax(1, w), juce::jmax(1, h), true, juce::SoftwareImageType());
        juce::Graphics g(out);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        const float k = juce::jmax((float) w / (float) from.getWidth(), (float) h / (float) from.getHeight());
        g.drawImageTransformed(from, juce::AffineTransform::scale(k).translated(((float) w - (float) from.getWidth() * k) * across, ((float) h - (float) from.getHeight() * k) * 0.5f));
        return out;
    }

    juce::Rectangle<float> phone(juce::Rectangle<float> a) const { const float h = a.getHeight() - 28.0f; return a.withSizeKeepingCentre(h * 9.0f / 16.0f, h); }

    void build()
    {
        const auto rust = juce::ImageFileFormat::loadFrom(BinaryData::rust_jour_jpg, (size_t) BinaryData::rust_jour_jpgSize).convertedToFormat(juce::Image::RGB);
        auto pair = [&](int w, int h, float across)
        {
            const auto evening = nightfall(cut(rust, w, h, across), 0.72f);
            return std::pair { evening, filtered(evening, vv::seen(vv::defaults(), vv::need(lightOf(evening)), strength)) };
        };
        eyes = pair(arts[0].getWidth(), arts[0].getHeight(), 0.62f);
        const auto p = phone(arts[3].toFloat()).toNearestInt();
        video = pair(p.getWidth(), p.getHeight() / 2, 0.7f);
        hide();
    }
    void hide()
    {
        night = NightScene::make(juce::jmax(1, arts[1].getWidth()), juce::jmax(1, arts[1].getHeight()), dice, 0.2f, 0.8f);
        nightPicture = night.darkened(0.42f, dice);
        hidden = now();
    }

    void timerCallback() override
    {
        if (!juce::Process::isForegroundProcess()) return;  // left open behind a game, it costs nothing
        if (++ticks % 45 == 0) hot = (hot + 1) % kSlices;
        const float a = juce::MathConstants<float>::twoPi * (float) hot / (float) kSlices;
        const bool turning = look.step(hot, { std::sin(a), -std::cos(a) });
        if (now() - hidden > 2.6) hide();
        const double t = std::fmod(now(), 5.2);
        const float wasLit = lit, wasFound = seen;
        lit = ease((t - 1.0) / 0.7) * (1.0f - ease((t - 4.6) / 0.35));
        seen = ease((now() - hidden - 1.1) / 0.35);
        // Only what moves is drawn again: most of the time, nothing
        if (!juce::approximatelyEqual(lit, wasLit)) { repaint(arts[0]); repaint(arts[3]); }
        if (!juce::approximatelyEqual(seen, wasFound)) repaint(arts[1]);
        if (turning) repaint(arts[2]);
    }

    static float ease(double x) { const float t = juce::jlimit(0.0f, 1.0f, (float) x); return t * t * (3.0f - 2.0f * t); }

    void art(juce::Graphics& g, int i, juce::Rectangle<float> a)
    {
        if (i == 0)
        {
            g.drawImageAt(eyes.first, (int) a.getX(), (int) a.getY());
            g.setOpacity(lit);
            g.drawImageAt(eyes.second, (int) a.getX(), (int) a.getY());
            g.setOpacity(1.0f);
            const float r = juce::jmin(46.0f, a.getWidth() * 0.18f);
            const auto disc = juce::Rectangle<float>(2.0f * r, 2.0f * r).withCentre({ a.getRight() - r - 16.0f, a.getY() + r + 16.0f });
            g.setColour(dark.withAlpha(0.78f));
            g.fillEllipse(disc);
            drawEye(g, disc.reduced(r * 0.3f), juce::jmap(lit, -0.3f, 0.8f), cyan);
        }
        else if (i == 1)
        {
            g.drawImageAt(nightPicture, (int) a.getX(), (int) a.getY());
            const float f = seen;
            if (f <= 0.0f) return;
            const juce::Colour found(0xff5ee6a8);
            const auto at = juce::AffineTransform::translation(a.getX(), a.getY());
            const auto b = night.figure.getBounds().transformedBy(at);
            g.setColour(found.withAlpha(0.9f * f));
            g.fillPath(night.figure, at);
            const float r = juce::jmax(b.getWidth(), b.getHeight()) * (0.9f - 0.2f * f);
            g.setColour(found.withAlpha(f));
            g.drawEllipse(juce::Rectangle<float>(2.0f * r, 2.0f * r).withCentre(b.getCentre()), 2.0f);
        }
        else if (i == 2)
        {
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xff2a3040), a.getCentre(), juce::Colour(0xff14161b), a.getTopLeft(), true));
            g.fillRect(a);
            const float s = juce::jmin(a.getWidth(), a.getHeight()) * 1.02f;
            drawWheel(g, juce::Rectangle<float>(s, s).withCentre(a.getCentre()), deeds, look, hot);
        }
        else
        {
            g.setGradientFill(juce::ColourGradient(cyan.withMultipliedBrightness(0.75f), a.getTopLeft(), cyan.withMultipliedBrightness(0.32f), a.getBottomRight(), false));
            g.fillRect(a);
            const auto p = phone(a);
            juce::Path screen;
            screen.addRoundedRectangle(p, 14.0f);
            juce::DropShadow(juce::Colours::black.withAlpha(0.5f), 20, { 0, 6 }).drawForPath(g, screen);
            juce::Graphics::ScopedSaveState s(g);
            g.reduceClipRegion(screen);
            const int x = juce::roundToInt(p.getX()), top = juce::roundToInt(p.getY()), half = video.first.getHeight();
            for (int y : { top, top + half }) g.drawImageAt(video.first, x, y);
            g.setOpacity(lit);
            g.drawImageAt(video.second, x, top + half);
            g.setOpacity(1.0f);
            const float k = 2.1f * p.getWidth() / 1080.0f;  // larger than in the real video, or it could not be read here
            g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
            g.drawImageTransformed(marks[(size_t) juce::roundToInt(lit * 12.0f)], juce::AffineTransform::scale(k).translated(p.getCentreX() - 540.0f * k, p.getCentreY() - 150.0f * k));
        }
    }

    std::array<Item, kArts> items;
    std::vector<Deed> deeds;
    const float strength;
    juce::Label title, sub;
    std::array<Pill, kArts> tries { Pill(""), Pill(""), Pill(""), Pill("") };
    Pill done { "C'est parti", Pill::Look::grad };
    std::array<juce::Rectangle<int>, kArts> cards, arts;
    std::pair<juce::Image, juce::Image> eyes, video;  // the same picture at night, without and with the filter
    std::vector<juce::Image> marks = [] { std::vector<juce::Image> m; for (int i = 0; i <= 12; ++i) m.push_back(reelMark((float) i / 12.0f)); return m; }();
    NightScene night;
    juce::Image nightPicture;
    juce::Random dice;
    WheelLook look;
    double hidden = 0;
    float lit = 0, seen = 0;  // the filter on the pictures, the hidden player found; 0..1
    int ticks = 0, hot = 0;
};
}
