#pragma once
#include "CheckView.h"
#include "ClipsPage.h"
#include "Montage.h"
#include "SightPage.h"
#include "PointerPage.h"
#include "CrossPage.h"
#include "CulpritView.h"
#include "Skins.h"

namespace ui
{
// Once after an update: what is new, shown moving rather than told
struct NewsPage : juce::Component
{
    enum Art { vision, test, wheel, reel, live, update, potato, fps, pointer, look, strength_, forum, week, themes, help, cross, code, screen, finder, net, rated, perGame, word, best, again, kills, culprit };
    struct Item { Art art; juce::String title, line, button; std::function<void()> go; };
    static constexpr int kArts = 4;  // at most

    // force: Vision auto's, 0..1, so that the pictures show what this account really gets
    NewsPage(const juce::String& head, const juce::String& under, std::vector<Item> list, std::vector<Deed> parts, float force)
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
        move.start();
    }

    // The window is hidden: its pictures are made again when it is back (resized)
    void forget()
    {
        eyes = video = game = whole = air = {};
        death = {};
        rough = liked = nightPicture = {};
        cards_ = {};
        marks.clear();
    }

    std::function<void()> onClose;
    void shut() { move.stop(); if (onClose) onClose(); }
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
        const int gap = 16, n = (int) items.size(), w = juce::jmin(400, (r.getWidth() - gap * (n - 1)) / n);
        r = r.withSizeKeepingCentre(w * n + gap * (n - 1), r.getHeight());
        for (int i = 0; i < n; ++i)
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
        for (int i = 0; i < (int) items.size(); ++i)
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

    bool has(Art k) const { return std::any_of(items.begin(), items.end(), [k](auto& i) { return i.art == k; }); }
    void build()  // only what this page shows
    {
        const auto load = [](const char* d, int n) { return juce::ImageFileFormat::loadFrom(d, (size_t) n).convertedToFormat(juce::Image::RGB); };
        const bool whole_ = has(strength_) || has(potato) || has(update) || has(cross);
        juce::Image rust;
        if (whole_ || has(vision) || has(reel) || has(live) || has(look) || has(forum) || has(best) || has(again)) rust = load(BinaryData::rust_jour_jpg, BinaryData::rust_jour_jpgSize);
        auto pair = [&](int w, int h, float across)
        {
            const auto evening = nightfall(part(rust, w, h, across), 0.72f);
            return std::pair { evening, filtered(evening, vv::seen(vv::defaults(), vv::need(lightOf(evening)), strength)) };
        };
        const auto a = arts[0];  // all the same size
        const auto p = phone(a.toFloat()).toNearestInt();
        const auto &warm = vv::presets[2], &vivid = vv::presets[4];
        auto with = [](const juce::Image& i, const vv::Preset& p) { return filtered(i, vv::presetValues(p)); };
        if (has(vision)) eyes = pair(a.getWidth(), a.getHeight(), 0.62f);
        if (has(reel))
        {
            video = pair(p.getWidth(), p.getHeight() / 2, 0.7f);
            if (marks.empty()) for (int i = 0; i <= 12; ++i) marks.push_back(reelMark((float) i / 12.0f));
        }
        if (has(live)) air = { part(rust, p.getWidth(), p.getHeight(), 0.6f), with(part(rust, p.getWidth(), p.getHeight(), 0.6f), vivid) };
        if (has(best))
        {
            const auto tunnel = load(BinaryData::rust_tunnel_jpg, BinaryData::rust_tunnel_jpgSize);
            shots = { part(rust, p.getWidth(), p.getHeight(), 0.6f), with(part(tunnel, p.getWidth(), p.getHeight(), 0.5f), vivid), part(rust, p.getWidth(), p.getHeight(), 0.1f), part(rust, p.getWidth(), p.getHeight(), 0.95f) };
        }
        if (has(again)) death = part(rust, a.getWidth() - 36, (a.getWidth() - 36) * 9 / 16, 0.6f);
        if (has(look))
        {
            const int w = a.getWidth() - 32, h = a.getHeight() / 2 - 22;
            liked = with(with(part(rust, w, h, 1.0f), warm), warm);
            game.first = part(rust, w, h, 0.15f);
            game.second = with(with(game.first, warm), warm);
        }
        if (whole_)
        {
            whole.first = part(rust, a.getWidth(), a.getHeight(), 0.6f);
            whole.second = with(whole.first, vivid);
            rough = whole.first.rescaled(juce::jmax(1, a.getWidth() / 12), juce::jmax(1, a.getHeight() / 12));
        }
        for (size_t i = 0; has(forum) && i < cards_.size(); ++i)
        {
            const auto scene = part(i == 1 ? load(BinaryData::rust_tunnel_jpg, BinaryData::rust_tunnel_jpgSize) : rust, 104, 64, 0.5f);
            cards_[i] = scene.createCopy();
            juce::Graphics g(cards_[i]);
            g.drawImage(with(scene, i == 0 ? vivid : i == 1 ? vv::presets[7] : vv::presets[3]), 52, 0, 52, 64, 52, 0, 52, 64);
            g.setColour(juce::Colours::white);
            g.fillRect(51, 0, 2, 64);
        }
        hide();
    }
    void hide()
    {
        if (!has(test)) return;
        night = NightScene::make(juce::jmax(1, arts[1].getWidth()), juce::jmax(1, arts[1].getHeight()), dice, 0.2f, 0.8f);
        nightPicture = night.darkened(0.42f, dice);
        hidden = now();
    }

    void step(float seconds)
    {
        if (!juce::Process::isForegroundProcess()) return;  // left open behind a game, it costs nothing
        if ((spent += seconds) > 1.5f) { spent = 0.0f; hot = (hot + 1) % kSlices; }
        const float a = juce::MathConstants<float>::twoPi * (float) hot / (float) kSlices;
        const bool turning = turn.step(hot, { std::sin(a), -std::cos(a) }, seconds);
        if (now() - hidden > 2.6) hide();
        const double t = std::fmod(now(), 5.2);
        const float wasLit = lit, wasFound = seen;
        lit = ease((t - 1.0) / 0.7) * (1.0f - ease((t - 4.6) / 0.35));
        seen = ease((now() - hidden - 1.1) / 0.35);
        // Only what moves is drawn again: most of the time, nothing
        for (size_t i = 0; i < items.size(); ++i)
        {
            const auto k = items[i].art;
            const double was = std::exchange(shown[i], moment(k));
            if (k == test ? !juce::approximatelyEqual(seen, wasFound) : k == wheel ? turning : k >= look ? !juce::exactlyEqual(shown[i], was) : !juce::approximatelyEqual(lit, wasLit)) repaint(arts[i]);
        }
    }

    static constexpr char kTyped[] = "0;P;c;5;h;0;d;1;0l;5;0o;3";
    static constexpr int kLetters = (int) sizeof(kTyped) - 1;
    static int opened(double t) { return juce::roundToInt(15.0 * std::pow(std::sin((t - std::floor(t)) * juce::MathConstants<double>::pi), 4.0)); }  // pixels on the x3 picture
    // What a card shows at this instant: as long as it is the same, it is not drawn again
    static double moment(Art k)
    {
        if (k == cross) { const double t = now() / 1.5; return std::floor(t) * 100.0 + opened(t); }
        if (k != code) return now();
        const double t = std::fmod(now(), 4.2);
        const float in = ease((t - 1.9) / 0.35);
        return in > 0.0f ? 100.0 + in : juce::jmin(kLetters, (int) (t / 1.7 * kLetters));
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
        if (i >= look)
        {
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xff232838), a.getTopLeft(), juce::Colour(0xff14161b), a.getBottomRight(), false));
            g.fillRect(a);
        }
        const float there = ease((t - 1.6) / 0.5) * out;
        if (i == look)  // the picture someone likes, then the game with its colours
        {
            const auto small = a.withSizeKeepingCentre((float) liked.getWidth(), (float) liked.getHeight());
            for (bool mine : { false, true })
            {
                const auto r = small.withY(mine ? a.getCentreY() + 7.0f : a.getCentreY() - 7.0f - small.getHeight());
                juce::Path round;
                round.addRoundedRectangle(r, 12.0f);
                juce::Graphics::ScopedSaveState s(g);
                g.reduceClipRegion(round);
                g.drawImageAt(mine ? game.first : liked, (int) r.getX(), (int) r.getY());
                if (!mine) continue;
                g.setOpacity(there);
                g.drawImageAt(game.second, (int) r.getX(), (int) r.getY());
            }
            const float drop = ease((t - 0.7) / 0.8);
            const auto dot = juce::Rectangle<float>(38.0f, 38.0f).withCentre({ a.getCentreX(), a.getCentreY() - 12.0f + 12.0f * drop });
            g.setColour(cyan.withAlpha(drop * out));
            g.fillEllipse(dot);
            drawIcon(g, "down", dot.reduced(9.0f), dark.withAlpha(drop * out));
        }
        else if (i == strength_)  // the slider goes up and down, the picture follows
        {
            const float k = 0.5f - 0.5f * std::cos(juce::MathConstants<float>::twoPi * (float) t / 5.0f);
            g.drawImageAt(whole.first, (int) a.getX(), (int) a.getY());
            g.setOpacity(k);
            g.drawImageAt(whole.second, (int) a.getX(), (int) a.getY());
            g.setOpacity(1.0f);
            const auto box = a.reduced(16.0f).removeFromBottom(46.0f);
            g.setColour(dark.withAlpha(0.8f));
            g.fillRoundedRectangle(box, 23.0f);
            g.setColour(text);
            g.setFont(font(13.0f, true));
            g.drawText(juce::String(juce::roundToInt(k * 100.0f)) + " %", box.withTrimmedLeft(box.getWidth() - 62.0f), juce::Justification::centredLeft, false);
            const auto line = box.withTrimmedLeft(22.0f).withTrimmedRight(76.0f).withSizeKeepingCentre(box.getWidth() - 98.0f, 4.0f);
            g.setColour(juce::Colours::white.withAlpha(0.2f));
            g.fillRoundedRectangle(line, 2.0f);
            g.setColour(cyan);
            g.fillRoundedRectangle(line.withWidth(line.getWidth() * k), 2.0f);
            g.setColour(text);
            g.fillEllipse(juce::Rectangle<float>(16.0f, 16.0f).withCentre({ line.getX() + line.getWidth() * k, line.getCentreY() }));
        }
        else if (i == forum)  // profiles go by, each with its before / after
        {
            const float h = 92.0f, pw = (float) cards_[0].getWidth(), move = (float) std::fmod(now() * 0.32, 3.0) * h;
            juce::Graphics::ScopedSaveState s(g);
            for (int k = -1; k < (int) (a.getHeight() / h) + 2; ++k)
            {
                const auto r = juce::Rectangle<float>(a.getX() + 14.0f, a.getY() + (float) k * h - std::fmod(move, h) + h, a.getWidth() - 28.0f, h - 10.0f);
                g.setColour(juce::Colours::white.withAlpha(0.06f));
                g.fillRoundedRectangle(r, 14.0f);
                const auto& pic = cards_[(size_t) ((k + 3 + (int) (move / h)) % 3)];
                g.setOpacity(1.0f);
                g.drawImageAt(pic, (int) r.getX() + 9, (int) r.getY() + 9);
                const float x = r.getX() + 24.0f + pw;
                g.setColour(juce::Colours::white.withAlpha(0.7f));
                g.fillRoundedRectangle(x, r.getY() + 22.0f, (r.getRight() - x) * 0.72f, 8.0f, 4.0f);
                g.setColour(juce::Colours::white.withAlpha(0.22f));
                g.fillRoundedRectangle(x, r.getY() + 40.0f, (r.getRight() - x) * 0.45f, 7.0f, 3.5f);
            }
        }
        else if (i == week)  // a week of play, bar after bar
        {
            static constexpr float tall[] { 0.35f, 0.62f, 0.28f, 0.0f, 0.95f, 0.5f, 0.74f };
            const float gap = 8.0f, w = (a.getWidth() - 48.0f - 6.0f * gap) / 7.0f, base = a.getBottom() - 34.0f, high = a.getHeight() - 116.0f;
            g.setColour(text.withAlpha(there));
            g.setFont(font(34.0f, true));
            g.drawText("21 h 40", a.withTrimmedTop(20.0f).withHeight(42.0f), juce::Justification::centred, false);
            for (int k = 0; k < 7; ++k)
            {
                const float up = ease((t - 0.25 - 0.13 * k) / 0.5) * out, h = juce::jmax(5.0f, high * tall[k] * up);
                g.setColour(k == 4 ? cyan : cyan.withAlpha(0.4f));
                g.fillRoundedRectangle(a.getX() + 24.0f + (float) k * (w + gap), base - h, w, h, juce::jmin(7.0f, h * 0.5f));
            }
        }
        else if (i == finder)  // a word typed, and what it finds
        {
            const juce::String word = "satu";
            const int typed = juce::jlimit(0, word.length(), (int) ((t - 0.5) / 0.22));
            const float found = ease((t - 1.5) / 0.3) * out;
            auto box = a.withSizeKeepingCentre(a.getWidth() - 32.0f, 172.0f);
            g.setColour(raised);
            g.fillRoundedRectangle(box, 14.0f);
            auto field = box.removeFromTop(48.0f).reduced(14.0f, 0.0f);
            drawIcon(g, "search", field.removeFromLeft(20.0f).withSizeKeepingCentre(18.0f, 18.0f), cyan, 1.9f);
            g.setColour(text.withAlpha(out));
            g.setFont(font(16.0f, true));
            g.drawText(word.substring(0, typed), field.withTrimmedLeft(12.0f), juce::Justification::centredLeft, false);
            g.setColour(juce::Colours::white.withAlpha(0.08f));
            g.fillRect(box.withHeight(1.0f));
            box = box.withTrimmedTop(8.0f).reduced(8.0f, 0.0f);
            const std::pair<const char*, juce::Colour> rows[] { { "sliders", cyan }, { "film", muted }, { "sun", muted } };
            for (int k = 0; k < 3; ++k)
            {
                auto r = box.removeFromTop(37.0f).reduced(0.0f, 1.0f);
                const float in = juce::jlimit(0.0f, 1.0f, found * 2.0f - 0.35f * (float) k);
                if (k == 0) { g.setColour(cyan.withAlpha(0.16f * in)); g.fillRoundedRectangle(r, 9.0f); }
                r = r.reduced(10.0f, 0.0f);
                drawIcon(g, rows[k].first, r.removeFromLeft(18.0f).withSizeKeepingCentre(16.0f, 16.0f), rows[k].second.withAlpha(in), 1.7f);
                r = r.withTrimmedLeft(12.0f);
                g.setColour(text.withAlpha(in * (k == 0 ? 1.0f : 0.25f)));
                if (k == 0) { g.setFont(font(14.0f, true)); g.drawText("Saturation", r, juce::Justification::centredLeft, false); }
                else g.fillRoundedRectangle(r.withWidth(r.getWidth() * (k == 1 ? 0.6f : 0.42f)).withSizeKeepingCentre(r.getWidth() * (k == 1 ? 0.6f : 0.42f), 8.0f), 4.0f);
            }
        }
        else if (i == best)  // a video cut on the beat, as the app makes them
        {
            const double all = now(), shot = 2 * vv::kOwnBeat, since = std::fmod(all, shot), beat = std::fmod(all, vv::kOwnBeat);
            const auto p = phone(a);
            for (int k = 0; k < 14; ++k)  // the music, on both sides
            {
                const float away = (float) (k / 2 + 1) * 13.0f, tall = a.getHeight() * (0.10f + 0.32f * (float) (std::exp(-beat * 6) * (0.55 + 0.45 * std::sin(k * 2.4 + std::floor(all / vv::kOwnBeat)))));
                const float x = k % 2 == 0 ? p.getX() - 6.0f - away : p.getRight() + 6.0f + away;
                if (x < a.getX() + 8.0f || x > a.getRight() - 8.0f) continue;
                g.setColour(cyan.withAlpha(0.75f - 0.09f * (float) (k / 2)));
                g.fillRoundedRectangle(juce::Rectangle<float>(5.0f, tall).withCentre({ x, a.getCentreY() }), 2.5f);
            }
            juce::Path screen;
            screen.addRoundedRectangle(p, 16.0f);
            boxShadow(g, p, 16.0f, 0.5f, 20, 6);
            juce::Graphics::ScopedSaveState s(g);
            g.reduceClipRegion(screen);
            const float k = vv::closerAt(since, beat);
            g.drawImage(shots[(size_t) (all / shot) % shots.size()], p.withSizeKeepingCentre(p.getWidth() * k, p.getHeight() * k));
            g.setColour(juce::Colours::white.withAlpha(vv::flashAt(since)));
            g.fillRect(p);
        }
        else if (i == again)  // the last seconds again, slowed on the shot
        {
            const double at = std::fmod(now(), 5.2);  // of these, 1.4 to 4 are slowed
            const bool slowed = at > 1.4 && at < 4.0;
            const juce::Colour red(0xffff5c6c);
            const auto p = a.withSizeKeepingCentre((float) death.getWidth() + 6.0f, (float) death.getHeight() + 43.0f);
            juce::Path screen;
            screen.addRoundedRectangle(p, corner(14.0f));
            boxShadow(g, p, 14.0f, 0.5f, 20, 6);
            juce::Graphics::ScopedSaveState s(g);
            g.reduceClipRegion(screen);
            g.setColour(slowed ? red : juce::Colour(0xff121419));
            g.fillRect(p);
            const auto pic = p.withTrimmedBottom(40.0f).reduced(3.0f, 0.0f).withTrimmedTop(3.0f);
            {
                juce::Graphics::ScopedSaveState t_(g);
                g.reduceClipRegion(pic.toNearestInt());
                const float k = 1.04f + 0.05f * (float) (slowed ? 1.4 + (at - 1.4) * 0.35 : at > 4 ? at - 1.69 : at);
                g.drawImage(death, pic.withSizeKeepingCentre(pic.getWidth() * k, pic.getHeight() * k));
            }
            auto line = p.withTop(pic.getBottom());
            g.setColour(juce::Colour(0xff121419));
            g.fillRect(line);
            line = line.reduced(14.0f, 0.0f);
            g.setColour(red.withAlpha(0.55f + 0.45f * (float) std::cos(at * 6.0)));
            g.fillEllipse(line.removeFromLeft(9.0f).withSizeKeepingCentre(9.0f, 9.0f));
            g.setColour(text);
            g.setFont(font(13.5f, true));
            g.drawText("KILLCAM", line.withTrimmedLeft(8.0f), juce::Justification::centredLeft, false);
            const auto bar = line.withTrimmedLeft(86.0f).withSizeKeepingCentre(line.getWidth() - 86.0f, 4.0f);
            g.setColour(juce::Colours::white.withAlpha(0.14f));
            g.fillRoundedRectangle(bar, 2.0f);
            g.setColour(red.withAlpha(0.45f));
            g.fillRect(bar.withLeft(bar.getX() + bar.getWidth() * (float) (1.4 / 5.2)).withRight(bar.getX() + bar.getWidth() * (float) (4 / 5.2)));
            g.setColour(slowed ? red : text);
            g.fillRoundedRectangle(bar.withWidth(juce::jmax(4.0f, bar.getWidth() * (float) (at / 5.2))), 2.0f);
        }
        else if (i == kills)  // three down, and the clip is kept
        {
            const char* them[] { "Kilo", "Nox", "Zed" };
            const juce::Colour red(0xffff5c6c);
            const float w = juce::jmin(a.getWidth() - 48.0f, 230.0f);
            auto r = a.withSizeKeepingCentre(w, 3 * 44.0f + 56.0f);
            for (int k = 0; k < 3; ++k)
            {
                const float in = ease((t - 0.4 - 0.6 * k) / 0.22) * out;
                const auto row = r.removeFromTop(44.0f).withTrimmedBottom(8.0f).translated(24.0f * (1.0f - in), 0.0f);
                if (in <= 0.0f) continue;
                g.setColour(juce::Colour(0xff121419).withAlpha(in));
                g.fillRoundedRectangle(row, corner(9.0f));
                g.setColour(red.withAlpha(0.85f * in));
                g.drawRoundedRectangle(row.reduced(0.75f), corner(9.0f), 1.5f);
                const auto line = row.reduced(14.0f, 0.0f);
                g.setFont(font(14.0f, true));
                g.setColour(cyan.withAlpha(in));
                g.drawText(tx("Toi"), line, juce::Justification::centredLeft, false);
                g.setColour(juce::Colour(0xffffc857).withAlpha(in));
                g.drawText(them[k], line, juce::Justification::centredRight, false);
                drawIcon(g, "cross", line.withSizeKeepingCentre(18.0f, 18.0f), text.withAlpha(in), 1.8f);
            }
            badge(g, { a.getCentreX(), r.getBottom() - 20.0f }, "3 kills" + tx(" : clip sauvé"), cyan, ease((t - 2.4) / 0.25) * out);
        }
        else if (i == culprit)  // the match goes by, then the one who was in its way
        {
            vv::MatchLine m;
            m.line.assign(vv::kSlices, -1);
            const float seen = ease((t - 0.2) / 1.9);
            for (int k = 0; k < vv::kSlices; ++k) if (((k >= 30 && k < 38) || (k >= 62 && k < 66)) && (float) k < seen * (float) vv::kSlices) m.line[(size_t) k] = 0;
            const auto r = a.withSizeKeepingCentre(a.getWidth() - 56.0f, 46.0f).translated(0.0f, -20.0f);
            {
                juce::Graphics::ScopedSaveState s(g);
                g.reduceClipRegion(r.withWidth(r.getWidth() * seen * out).getSmallestIntegerContainer());
                drawMatch(g, r, m);
            }
            badge(g, { a.getCentreX(), r.getBottom() + 34.0f }, juce::String::fromUTF8("Google Chrome  ·  38 %"), ui::hot, ease((t - 2.2) / 0.25) * out);
        }
        else if (i == word)  // a word said three times, then it does the job
        {
            const auto c = a.getCentre().translated(0.0f, -16.0f);
            const float R = juce::jmin(62.0f, a.getHeight() * 0.27f), pulse = 0.5f + 0.5f * std::sin((float) t * 7.0f), loud = (t > 0.4 && t < 2.6 ? pulse : 0.0f) * out;
            const auto disc = juce::Rectangle<float>(2.0f * R, 2.0f * R).withCentre(c);
            g.setColour(cyan.withAlpha(0.14f));
            g.fillEllipse(disc.expanded(6.0f + 18.0f * loud));
            g.setColour(cardTop);
            g.fillEllipse(disc);
            drawIcon(g, "mic", disc.withSizeKeepingCentre(R * 0.8f, R * 0.8f), cyan, 1.8f);
            for (int k = 0; k < 3; ++k)
            {
                juce::Path arc;
                const float from = (float) k * juce::MathConstants<float>::twoPi / 3.0f;
                arc.addCentredArc(c.x, c.y, R - 4.0f, R - 4.0f, 0.0f, from + 0.1f, from + juce::MathConstants<float>::twoPi / 3.0f - 0.1f, true);
                g.setColour(juce::Colours::white.withAlpha(0.1f).interpolatedWith(cyan, ease((t - 0.8 - 0.7 * k) / 0.2) * out));
                g.strokePath(arc, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            badge(g, { c.x, disc.getBottom() + 34.0f }, tx("Clip sauvé"), cyan, ease((t - 3.0) / 0.25) * out);
        }
        else if (i == rated)  // the score climbs as things are put right
            drawScore(g, a.withSizeKeepingCentre(a.getHeight() - 64.0f, a.getHeight() - 64.0f), 46.0f + 54.0f * ease((t - 0.7) / 0.8) * 0.45f * out + 54.0f * ease((t - 1.9) / 0.9) * 0.55f * out);
        else if (i == perGame)  // a game starts, and what was chosen for it comes on line by line
        {
            const std::tuple<const char*, juce::String, juce::String> lines[] { { "sliders", tx("Filtre"), tx("Rust nuit") }, { "cross", tx("Réticule"), tx("Point vert") }, { "stretch", tx("Résolution"), sizeText(1280, 960) } };
            auto r = a.withSizeKeepingCentre(a.getWidth() - 40.0f, juce::jmin(a.getHeight() - 24.0f, 204.0f));
            const float on = ease((t - 0.5) / 0.3) * out, h = (r.getHeight() - 56.0f) / 3.0f;
            auto top = r.removeFromTop(48.0f);
            const auto tile = top.removeFromLeft(44.0f).withSizeKeepingCentre(44.0f, 44.0f);
            g.setColour(juce::Colour(0xffce422b));
            g.fillRoundedRectangle(tile, corner(12.0f));
            drawIcon(g, "pad", tile.reduced(10.0f), juce::Colours::white, 2.0f);
            top.removeFromLeft(12.0f);
            g.setColour(text);
            g.setFont(font(19.0f, true));
            g.drawText("Rust", top, juce::Justification::centredLeft, false);
            const auto state = top.removeFromRight(76.0f).withSizeKeepingCentre(76.0f, 26.0f);
            g.setColour(juce::Colours::white.withAlpha(0.08f).interpolatedWith(cyan, on));
            g.fillRoundedRectangle(state, 13.0f);
            g.setColour(muted.interpolatedWith(dark, on));
            g.setFont(font(12.0f, true));
            g.drawText(on > 0.5f ? tx("En jeu") : tx("Fermé"), state, juce::Justification::centred, false);
            r.removeFromTop(8.0f);
            for (int k = 0; k < 3; ++k)
            {
                const auto& [icon, name, value] = lines[k];
                const float in = ease((t - 0.9 - 0.3 * k) / 0.3) * out;
                auto row = r.removeFromTop(h).reduced(0.0f, 2.5f);
                g.setColour(juce::Colours::white.withAlpha(0.05f).interpolatedWith(cyan.withAlpha(0.18f), in));
                g.fillRoundedRectangle(row, corner(10.0f));
                row = row.reduced(12.0f, 0.0f);
                drawIcon(g, icon, row.removeFromLeft(17.0f).withSizeKeepingCentre(17.0f, 17.0f), muted.interpolatedWith(cyan, in), 1.8f);
                row.removeFromLeft(10.0f);
                g.setColour(muted.interpolatedWith(text, in));
                g.setFont(font(13.0f, true));
                g.drawText(name, row, juce::Justification::centredLeft, false);
                g.setColour(text.withAlpha(in));
                g.drawText(value, row, juce::Justification::centredRight, false);
            }
        }
        else if (i == net)  // the answers of three cities, one after the other
        {
            static constexpr std::pair<const char*, int> cities[] { { "Paris", 14 }, { "Londres", 22 }, { "Virginie", 96 } };
            auto r = a.reduced(22.0f, 18.0f);
            const float h = r.getHeight() / 3.0f;
            for (int k = 0; k < 3; ++k)
            {
                auto line = r.removeFromTop(h);
                auto words = line.removeFromTop(26.0f);
                g.setFont(font(15.0f, true));
                g.setColour(text);
                g.drawText(tx(cities[k].first), words, juce::Justification::centredLeft, false);
                const float in = ease((t - 0.4 - 0.35 * k) / 1.4) * out;
                g.setColour(k == 0 ? cyan : muted);
                g.drawText(juce::String(juce::roundToInt(in * (float) cities[k].second)) + " ms", words, juce::Justification::centredRight, false);
                line = line.removeFromTop(juce::jmin(26.0f, line.getHeight() - 8.0f));
                const float w = line.getWidth() / 24.0f;
                for (int n = 0; n < 24; ++n)
                {
                    const float tall = line.getHeight() * juce::jmin(1.0f, std::sqrt((float) (cities[k].second + (n * 7 + k * 5) % 6) / 110.0f)) * ease(in * 24.0 - n);
                    g.setColour(cyan.withAlpha(tall > 0.0f ? (k == 0 ? 0.9f : 0.45f) : 0.12f));
                    g.fillRoundedRectangle(line.getX() + w * (float) n, line.getBottom() - juce::jmax(2.0f, tall), w - 2.0f, juce::jmax(2.0f, tall), 1.0f);
                }
            }
        }
        else if (i == fps)  // two runs of a game: before, then after
        {
            static constexpr float was[] { 0.40f, 0.34f, 0.44f, 0.22f, 0.40f, 0.46f, 0.36f, 0.18f, 0.42f, 0.38f, 0.45f, 0.35f }, now[] { 0.70f, 0.66f, 0.74f, 0.60f, 0.72f, 0.80f, 0.71f, 0.63f, 0.78f, 0.73f, 0.80f, 0.76f };
            const auto plot = a.reduced(26.0f, 0.0f).withTrimmedTop(74.0f).withTrimmedBottom(34.0f);
            for (auto& [tall, colour, from] : { std::tuple { was, muted, 0.2 }, std::tuple { now, cyan, 1.3 } })
            {
                juce::Path p;
                for (int k = 0; k < 12; ++k)
                {
                    const juce::Point<float> at { plot.getX() + plot.getWidth() * (float) k / 11.0f, plot.getBottom() - plot.getHeight() * tall[k] };
                    if (k == 0) p.startNewSubPath(at); else p.lineTo(at);
                }
                const juce::Graphics::ScopedSaveState clip(g);
                g.reduceClipRegion(plot.withWidth(plot.getWidth() * ease((t - from) / 1.0)).expanded(3.0f).toNearestInt());
                g.setColour(colour.withAlpha(out));
                g.strokePath(p.createPathWithRoundedCorners(10.0f), juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            badge(g, { a.getX() + 66.0f, a.getY() + 38.0f }, tx("Avant"), muted, ease((t - 0.2) / 0.5) * out);
            badge(g, { a.getRight() - 66.0f, a.getY() + 38.0f }, tx("Après"), cyan, ease((t - 1.3) / 0.5) * out);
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
            drawWheel(g, juce::Rectangle<float>(s, s).withCentre(a.getCentre()), deeds, turn, hot);
        }
        else if (i == live)  // a phone on which the filter comes
        {
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xff3a1626), a.getTopLeft(), juce::Colour(0xff14161b), a.getBottomRight(), false));
            g.fillRect(a);
            const auto p = phone(a);
            juce::Path screen;
            screen.addRoundedRectangle(p, 16.0f);
            boxShadow(g, p, 16.0f, 0.5f, 20, 6);
            juce::Graphics::ScopedSaveState s(g);
            g.reduceClipRegion(screen);
            g.drawImageAt(air.first, juce::roundToInt(p.getX()), juce::roundToInt(p.getY()));
            g.setOpacity(lit);
            g.drawImageAt(air.second, juce::roundToInt(p.getX()), juce::roundToInt(p.getY()));
            const auto on = juce::Rectangle<float>(p.getX() + 12.0f, p.getY() + 12.0f, 50.0f, 22.0f);
            g.setColour(juce::Colour(0xfffe2c55));
            g.fillRoundedRectangle(on, 6.0f);
            g.setColour(juce::Colours::white);
            g.setFont(font(12.5f, true));
            g.drawText("LIVE", on, juce::Justification::centred, false);
        }
        else if (i == potato)  // the game, then the game as a potato would draw it
        {
            g.drawImageAt(whole.first, (int) a.getX(), (int) a.getY());
            g.setOpacity(lit);
            g.setImageResamplingQuality(juce::Graphics::lowResamplingQuality);
            g.drawImage(rough, a);
            badge(g, { a.getCentreX(), a.getBottom() - 34.0f }, tx("Mode potato"), cyan, lit);
        }
        else if (i == pointer)  // it wanders, and changes its shape and colour on the way
        {
            const double t = now();
            const int turnOf = (int) (t / 1.6);
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xff2b3040), a.getTopLeft(), juce::Colour(0xff14161c), a.getBottomRight(), false));
            g.fillRect(a);
            static const juce::uint32 inks[] { 0xffffffff, 0xff7fd0ff, 0xff3fe0a5, 0xffffc857, 0xffff7ad9 };
            vv::PointerLook l;
            l.shape = turnOf % 2 == 0 ? vv::PointerLook::star : vv::PointerLook::bolt;
            l.size = 20;
            l.colour = juce::Colour(inks[(size_t) turnOf % std::size(inks)]);
            const float side = juce::jmin(a.getWidth(), a.getHeight()) * 0.55f;
            l.draw(g, juce::Rectangle<float>(side, side).withCentre(a.getCentre() + juce::Point<float>((float) std::cos(t * 0.9) * a.getWidth() * 0.2f, (float) std::sin(t * 1.3) * a.getHeight() * 0.14f)));
        }
        else if (i == cross)  // over the game: one after the other, and each one opens when it fires
        {
            g.drawImageAt(whole.first, (int) a.getX(), (int) a.getY());
            const double t = now() / 1.5;
            aim::Values v {};
            aim::readCode(aim::gallery[(size_t) t % aim::gallery.size()].code, 1080.0f, v);
            v[aim::gap] += (float) opened(t) / 3.0f;
            const float side = juce::jmin(a.getWidth(), a.getHeight()) * 0.7f;
            const auto img = aim::render(v, 3.0f);
            g.drawImage(img, juce::Rectangle<float>((float) img.getWidth(), (float) img.getHeight()).withCentre(a.getCentre()).getIntersection(a.withSizeKeepingCentre(side * 2.0f, side * 2.0f)), juce::RectanglePlacement::centred);
        }
        else if (i == code)  // it is typed, then it is there
        {
            static const juce::String typed = kTyped;
            const double t = std::fmod(now(), 4.2);
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xff2b3040), a.getTopLeft(), juce::Colour(0xff14161c), a.getBottomRight(), false));
            g.fillRect(a);
            const float in = ease((t - 1.9) / 0.35);
            const auto line = a.withSizeKeepingCentre(a.getWidth() - 40.0f, 40.0f).translated(0.0f, -in * a.getHeight() * 0.3f);
            g.setColour(juce::Colours::black.withAlpha(0.35f));
            g.fillRoundedRectangle(line, 8.0f);
            g.setColour(in > 0.0f ? cyan : juce::Colours::white);
            g.setFont(juce::Font(juce::FontOptions("Consolas", 15.0f, juce::Font::plain)));
            g.drawText(typed.substring(0, (int) (t / 1.7 * typed.length())), line.reduced(12.0f, 0.0f), juce::Justification::centredLeft, false);
            if (in <= 0.0f) return;
            aim::Values v {};
            aim::fromValorant(typed.toStdString(), v);
            const auto img = aim::render(v, 5.0f * in);
            g.drawImage(img, juce::Rectangle<float>((float) img.getWidth(), (float) img.getHeight()).withCentre(a.getCentre().translated(0.0f, a.getHeight() * 0.12f)), juce::RectanglePlacement::centred);
        }
        else if (i == screen)  // the game starts, the screen narrows; it ends, the screen is back
        {
            const double turnOf = std::fmod(now(), 5.0);
            const float in = ease((turnOf - 0.8) / 0.5) * (1.0f - ease((turnOf - 3.6) / 0.5)), high = juce::jmin(a.getHeight() * 0.52f, a.getWidth() * 0.4f);
            const auto box = juce::Rectangle<float>(high * (16.0f / 9.0f + in * (4.0f / 3.0f - 16.0f / 9.0f)), high).withCentre(a.getCentre().translated(0.0f, -12.0f));
            g.setColour(cyan.withAlpha(0.14f));
            g.fillRoundedRectangle(box, 10.0f);
            g.setColour(cyan);
            g.drawRoundedRectangle(box, 10.0f, 2.5f);
            g.fillRoundedRectangle(juce::Rectangle<float>(high * 0.5f, 5.0f).withCentre({ box.getCentreX(), box.getBottom() + 16.0f }), 2.5f);
            g.setColour(text);
            g.setFont(font(21.0f, true));
            g.drawText(in > 0.5f ? tx("1280 × 960") : tx("1920 × 1080"), box, juce::Justification::centred, false);
        }
        else if (i == themes)  // each one spreads over the one before
        {
            const double turnOf = now() / 1.7;
            const int n = (int) std::size(skins), at = n - 1 - (int) turnOf % 2;  // the two latest
            const float k = (a.getWidth() - 56.0f) / 148.0f, in = ease((turnOf - std::floor(turnOf)) / 0.45);
            const auto box = juce::Rectangle<float>(148.0f, 92.0f).withPosition(0.0f, 0.0f);
            {
                juce::Graphics::ScopedSaveState s(g);
                g.addTransform(juce::AffineTransform::scale(k).translated(a.getCentreX() - 74.0f * k, a.getCentreY() - 46.0f * k - 14.0f));
                drawSkin(g, box, skins[2 * n - 3 - at]);
                juce::Path spread;
                spread.addEllipse(juce::Rectangle<float>(360.0f * in, 360.0f * in).withCentre(box.getTopRight()));
                g.reduceClipRegion(spread);
                drawSkin(g, box, skins[at]);
            }
            const auto c = juce::Colour(skins[at].accent != 0 ? skins[at].accent : (juce::uint32) VX_ACCENT);
            badge(g, { a.getCentreX(), a.getBottom() - 26.0f }, tx(skins[at].name), c, 1.0f);
        }
        else if (i == help)  // the "?", then its three steps
        {
            const float in = ease((t - 0.2) / 0.4) * out;
            const auto mark = juce::Rectangle<float>(54.0f, 54.0f).withCentre({ a.getCentreX(), a.getY() + 52.0f });
            drawIcon(g, "help", mark.expanded(4.0f * in), cyan.withAlpha(0.35f + 0.65f * in), 2.4f);
            for (int k = 0; k < 3; ++k)
            {
                const float up = ease((t - 0.7 - 0.45 * k) / 0.4) * out;
                auto row = juce::Rectangle<float>(a.getWidth() - 72.0f, 26.0f).withPosition(a.getX() + 36.0f + 14.0f * (1.0f - up), a.getY() + 104.0f + 38.0f * (float) k);
                const auto dot = row.removeFromLeft(26.0f);
                g.setColour(cyan.withAlpha(up));
                g.fillEllipse(dot);
                g.setColour(dark.withAlpha(up));
                g.setFont(font(14.0f, true));
                g.drawText(juce::String(k + 1), dot, juce::Justification::centred, false);
                row.removeFromLeft(12.0f);
                g.setColour(text.withAlpha(0.7f * up));
                g.fillRoundedRectangle(row.withHeight(8.0f).withWidth(row.getWidth() * (k == 1 ? 0.95f : 0.75f)).translated(0.0f, 4.0f), 4.0f);
                g.setColour(text.withAlpha(0.25f * up));
                g.fillRoundedRectangle(row.withHeight(6.0f).withWidth(row.getWidth() * (k == 1 ? 0.5f : 0.6f)).translated(0.0f, 17.0f), 3.0f);
            }
        }
        else if (i == update)  // over the game, the line that says so
        {
            g.drawImageAt(whole.first, (int) a.getX(), (int) a.getY());
            const auto f = font(13.0f, true);
            const juce::String line = tx("Mise à jour disponible");
            const float w = juce::GlyphArrangement::getStringWidth(f, line) + 62.0f;
            const auto pill = juce::Rectangle<float>(w, 42.0f).withCentre({ a.getCentreX(), a.getY() + 44.0f - (1.0f - lit) * 16.0f });
            g.setColour(juce::Colour(0xf2121419).withMultipliedAlpha(lit));
            g.fillRoundedRectangle(pill, 21.0f);
            const auto dot = pill.withWidth(42.0f).reduced(6.0f);
            g.setColour(cyan.withAlpha(lit));
            g.fillEllipse(dot);
            drawIcon(g, "down", dot.reduced(6.0f), dark.withAlpha(lit), 2.2f);
            g.setColour(text.withAlpha(lit));
            g.setFont(f);
            g.drawText(line, pill.withTrimmedLeft(46.0f), juce::Justification::centredLeft, false);
        }
        else
        {
            g.setGradientFill(juce::ColourGradient(cyan.withMultipliedBrightness(0.75f), a.getTopLeft(), cyan.withMultipliedBrightness(0.32f), a.getBottomRight(), false));
            g.fillRect(a);
            const auto p = phone(a);
            juce::Path screen;
            screen.addRoundedRectangle(p, 14.0f);
            boxShadow(g, p, 14.0f, 0.5f, 20, 6);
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

    std::vector<Item> items;
    std::vector<Deed> deeds;
    const float strength;
    juce::Label title, sub;
    std::array<Pill, kArts> tries { Pill(""), Pill(""), Pill(""), Pill("") };
    Pill done { tx("C'est parti"), Pill::Look::grad };
    std::array<juce::Rectangle<int>, kArts> cards, arts;
    std::pair<juce::Image, juce::Image> eyes, video, game, whole, air;  // the same picture, without and with the filter
    juce::Image rough;                    // whole.first in big squares
    juce::Image liked;                    // the one whose look is copied
    std::array<juce::Image, 3> cards_;    // forum profiles
    std::vector<juce::Image> marks;       // the words of the vertical video, coming in
    NightScene night;
    juce::Image nightPicture;
    std::vector<juce::Image> shots;  // of the best-of
    juce::Image death;               // seen again
    juce::Random dice;
    WheelLook turn;
    double hidden = 0;
    std::array<double, kArts> shown {};  // moment() of each card, when it was last drawn
    float lit = 0, seen = 0;  // the filter on the pictures, the hidden player found; 0..1
    float spent = 0;  // seconds on this slice of the wheel
    int hot = 0;
    Motion move { *this, [this](float seconds) { step(seconds); return true; }, true };
};
}
