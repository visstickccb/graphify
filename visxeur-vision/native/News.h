#pragma once
#include "ClipsPage.h"
#include "SightPage.h"

namespace ui
{
// Once after an update: what is new, shown moving rather than told
struct NewsPage : juce::Component, private juce::Timer
{
    enum Art { vision, test, wheel, reel, loud, cut, account, invite };
    struct Item { Art art; juce::String title, line, button; std::function<void()> go; };
    static constexpr int kArts = 4;

    // force: Vision auto's, 0..1, so that the pictures show what this account really gets
    NewsPage(const juce::String& head, const juce::String& under, std::array<Item, kArts> list, std::vector<Deed> parts, float force)
        : items(std::move(list)), deeds(std::move(parts)), strength(force)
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
                art(g, items[(size_t) i].art, a);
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
    static juce::Image part(const juce::Image& from, int w, int h, float across)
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
            const auto evening = nightfall(part(rust, w, h, across), 0.72f);
            return std::pair { evening, filtered(evening, vv::seen(vv::defaults(), vv::need(lightOf(evening)), strength)) };
        };
        const auto a = arts[0];  // all the same size
        eyes = pair(a.getWidth(), a.getHeight(), 0.62f);
        const auto p = phone(a.toFloat()).toNearestInt();
        video = pair(p.getWidth(), p.getHeight() / 2, 0.7f);
        game = part(rust, a.getWidth() - 40, a.getHeight() / 2 - 10, 0.6f);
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
        for (size_t i = 0; i < items.size(); ++i)
        {
            const auto k = items[i].art;
            if (k == test ? !juce::approximatelyEqual(seen, wasFound) : k == wheel ? turning : k >= loud || !juce::approximatelyEqual(lit, wasLit)) repaint(arts[i]);
        }
    }

    static float ease(double x) { const float t = juce::jlimit(0.0f, 1.0f, (float) x); return t * t * (3.0f - 2.0f * t); }

    // A label on a picture, that grows in
    static void badge(juce::Graphics& g, juce::Point<float> at, const juce::String& what, juce::Colour c, float in)
    {
        if (in <= 0.0f) return;
        const auto f = font(14.0f, true);
        const float w = juce::GlyphArrangement::getStringWidth(f, what) + 30.0f;
        const auto r = juce::Rectangle<float>(w, 32.0f).withCentre(at);
        juce::Graphics::ScopedSaveState s(g);
        g.addTransform(juce::AffineTransform::scale(0.7f + 0.3f * in, 0.7f + 0.3f * in, at.x, at.y));
        g.setColour(c.withAlpha(in));
        g.fillRoundedRectangle(r, 16.0f);
        g.setColour(dark.withAlpha(in));
        g.setFont(f);
        g.drawText(what, r, juce::Justification::centred);
    }

    void art(juce::Graphics& g, Art i, juce::Rectangle<float> a)
    {
        const double t = std::fmod(now(), 5.0);
        const float out = 1.0f - ease((t - 4.6) / 0.35);  // everything leaves, then starts again
        if (i >= loud)
        {
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xff232838), a.getTopLeft(), juce::Colour(0xff14161b), a.getBottomRight(), false));
            g.fillRect(a);
        }
        if (i == loud)  // the sound goes by; what is loud lights up and is kept
        {
            const float step = 9.0f;
            const double gone = now() * 60.0;
            for (float x = a.getX() - (float) std::fmod(gone, (double) step); x < a.getRight() + step; x += step)
            {
                const double at = (double) (x - a.getX()) + gone;
                const auto n = (juce::int64) std::llround(at / step);
                const double beat = std::fmod((double) n * step / 60.0 - (double) (a.getWidth() / 2.0f) / 60.0 + 5000.0, 5.0);  // when this bar is in the middle
                const float noise = (float) (juce::Random(n * 7919).nextFloat() * 0.18 + 0.05), cry = (float) std::exp(-std::pow((beat - 1.4) / 0.3, 2.0));
                const float h = a.getHeight() * (noise + cry * 0.62f * (0.7f + 0.3f * juce::Random(n * 104729).nextFloat()));
                g.setColour(cyan.interpolatedWith(juce::Colour(0xffff5e6c), cry).withAlpha(0.35f + 0.65f * cry));
                g.fillRoundedRectangle(juce::Rectangle<float>(5.0f, h).withCentre({ x, a.getCentreY() - 14.0f }), 2.5f);
            }
            badge(g, { a.getCentreX(), a.getBottom() - 34.0f }, tx("Clip gardé"), juce::Colour(0xff5ee6a8), ease((t - 1.6) / 0.25) * out);
        }
        else if (i == cut)  // the ends come in, the best moment slows down
        {
            const auto pic = a.withSizeKeepingCentre((float) game.getWidth(), (float) game.getHeight()).withY(a.getY() + 20.0f);
            juce::Graphics::ScopedSaveState s(g);
            juce::Path round;
            round.addRoundedRectangle(pic, 12.0f);
            g.saveState();
            g.reduceClipRegion(round);
            g.drawImageAt(game, (int) pic.getX(), (int) pic.getY());
            g.restoreState();
            const auto line = juce::Rectangle<float>(pic.getWidth(), 54.0f).withPosition(pic.getX(), pic.getBottom() + 18.0f);
            const float in = ease((t - 0.5) / 0.7) * out, slow = ease((t - 1.6) / 0.4) * out;
            const auto kept = line.withTrimmedLeft(line.getWidth() * 0.2f * in).withTrimmedRight(line.getWidth() * 0.26f * in);
            g.setColour(juce::Colours::white.withAlpha(0.05f));
            g.fillRoundedRectangle(line, 10.0f);
            for (int k = 0; k * 6 < (int) line.getWidth(); ++k)
            {
                const float x = line.getX() + 3.0f + (float) k * 6.0f, p = (x - line.getX()) / line.getWidth();
                const float h = line.getHeight() * (0.14f + 0.2f * juce::Random(k * 7919).nextFloat() + 0.5f * std::exp(-std::pow((p - 0.5f) / 0.08f, 2.0f)));
                g.setColour(!kept.contains(x, line.getCentreY()) ? juce::Colours::white.withAlpha(0.16f) : std::abs(p - 0.5f) < 0.13f ? cyan.interpolatedWith(juce::Colour(0xffffc857), slow) : cyan);
                g.fillRoundedRectangle(juce::Rectangle<float>(3.0f, h).withCentre({ x, line.getCentreY() }), 1.5f);
            }
            g.setColour(juce::Colours::white);
            g.drawRoundedRectangle(kept, 10.0f, 2.5f);
            badge(g, pic.getCentre(), tx("Ralenti"), juce::Colour(0xffffc857), slow);
        }
        else if (i == account)  // the settings go from one PC to the other
        {
            const float w = juce::jmin(92.0f, a.getWidth() * 0.34f), go = ease((t - 0.8) / 1.1), y = a.getCentreY();
            const juce::Rectangle<float> pcs[] { { a.getX() + a.getWidth() * 0.27f - w / 2, y - w * 0.32f, w, w * 0.64f }, { a.getX() + a.getWidth() * 0.73f - w / 2, y - w * 0.32f, w, w * 0.64f } };
            for (int k = 0; k < 2; ++k)
            {
                const float on = k == 0 ? 1.0f : ease((t - 1.8) / 0.3) * out;
                g.setColour(juce::Colour(0xff0e0f12));
                g.fillRoundedRectangle(pcs[k], 9.0f);
                g.setColour(juce::Colours::white.withAlpha(0.18f).interpolatedWith(cyan, on));
                g.drawRoundedRectangle(pcs[k], 9.0f, 2.0f);
                g.fillRoundedRectangle(juce::Rectangle<float>(w * 0.4f, 4.0f).withCentre({ pcs[k].getCentreX(), pcs[k].getBottom() + 12.0f }), 2.0f);
                const float bars[] { 0.8f, 0.45f, 0.65f };
                for (int b = 0; b < 3; ++b)
                {
                    g.setColour(cyan.withAlpha(0.85f * on));
                    g.fillRoundedRectangle(pcs[k].getX() + 14.0f, pcs[k].getY() + pcs[k].getHeight() * (0.26f + 0.2f * (float) b), (w - 28.0f) * bars[b] * on, 5.0f, 2.5f);
                }
            }
            if (go > 0.0f && go < 1.0f)
            {
                const juce::Point<float> at { juce::jmap(go, pcs[0].getCentreX(), pcs[1].getCentreX()), y - w * 0.75f * std::sin(go * juce::MathConstants<float>::pi) };
                g.setColour(cyan);
                g.fillRoundedRectangle(juce::Rectangle<float>(34.0f, 34.0f).withCentre(at), 10.0f);
                drawIcon(g, "faders", juce::Rectangle<float>(18.0f, 18.0f).withCentre(at), dark, 2.0f);
            }
        }
        else if (i == invite)  // two friends, Premium for both
        {
            const juce::Colour gold(0xffffc857);
            const float r = juce::jmin(40.0f, a.getWidth() * 0.15f), won = ease((t - 1.5) / 0.4) * out, near = ease((t - 0.5) / 0.8) * out;
            for (int k = 0; k < 2; ++k)
            {
                const auto c = a.getCentre().translated((k == 0 ? -1.0f : 1.0f) * juce::jmap(near, a.getWidth() * 0.3f, r * 1.25f), -18.0f);
                const auto disc = juce::Rectangle<float>(2.0f * r, 2.0f * r).withCentre(c);
                g.setColour(juce::Colour(0xff2b3040));
                g.fillEllipse(disc);
                g.setColour(k == 0 ? cyan : juce::Colour(0xffff7ac0));
                g.fillEllipse(disc.withSizeKeepingCentre(r * 0.7f, r * 0.7f).translated(0.0f, -r * 0.28f));
                g.saveState();
                juce::Path body;
                body.addEllipse(disc);
                g.reduceClipRegion(body);
                g.fillEllipse(disc.withSizeKeepingCentre(r * 1.3f, r * 1.2f).translated(0.0f, r * 0.85f));
                g.restoreState();
                g.setColour(juce::Colours::white.withAlpha(0.16f).interpolatedWith(gold, won));
                g.drawEllipse(disc.expanded(4.0f), 3.0f);
            }
            badge(g, { a.getCentreX(), a.getBottom() - 34.0f }, tx("24 h de Premium"), gold, won);
        }
        else if (i == vision)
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
        else if (i == test)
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
        else if (i == wheel)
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
    Pill done { tx("C'est parti"), Pill::Look::grad };
    std::array<juce::Rectangle<int>, kArts> cards, arts;
    juce::Image game;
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
