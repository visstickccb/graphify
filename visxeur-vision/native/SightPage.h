#pragma once
#include "Auto.h"
#include "Preview.h"
#include "Sight.h"
#include "Wheel.h"

namespace ui
{
// A made-up night: hills, pines, a hut, and someone standing in it
struct NightScene
{
    juce::Image image;  // in full light, darkened for each trial
    juce::Path figure;

    // Someone with a rifle, 1 high, feet at the origin: aiming, walking or kneeling
    static juce::Path someone(int pose)
    {
        using P = std::vector<juce::Point<float>>;
        struct Limb { P points; float thick; };
        static const std::vector<Limb> poses[] {
            { { { { 0.0f, -0.80f }, { -0.02f, -0.50f } }, 0.17f }, { { { -0.03f, -0.48f }, { -0.07f, -0.25f }, { -0.10f, -0.04f } }, 0.085f }, { { { 0.0f, -0.48f }, { 0.06f, -0.26f }, { 0.07f, -0.04f } }, 0.085f },
              { { { 0.03f, -0.76f }, { 0.12f, -0.66f }, { 0.22f, -0.72f } }, 0.055f }, { { { 0.0f, -0.72f }, { 0.44f, -0.765f } }, 0.034f }, { { { 0.17f, -0.74f }, { 0.19f, -0.67f } }, 0.03f }, { { { -0.12f, -0.78f }, { -0.12f, -0.60f } }, 0.11f }, { { { 0.02f, -0.915f }, { 0.025f, -0.915f } }, 0.125f } },
            { { { { 0.01f, -0.80f }, { -0.02f, -0.50f } }, 0.17f }, { { { -0.01f, -0.48f }, { 0.10f, -0.27f }, { 0.12f, -0.04f } }, 0.085f }, { { { -0.02f, -0.48f }, { -0.07f, -0.26f }, { -0.18f, -0.07f } }, 0.085f },
              { { { 0.03f, -0.76f }, { 0.05f, -0.60f }, { 0.16f, -0.58f } }, 0.055f }, { { { -0.06f, -0.55f }, { 0.35f, -0.63f } }, 0.034f }, { { { -0.12f, -0.78f }, { -0.12f, -0.60f } }, 0.11f }, { { { 0.035f, -0.92f }, { 0.04f, -0.92f } }, 0.125f } },
            { { { { 0.02f, -0.55f }, { -0.06f, -0.28f } }, 0.17f }, { { { -0.04f, -0.26f }, { 0.13f, -0.27f }, { 0.11f, -0.04f } }, 0.085f }, { { { -0.06f, -0.26f }, { -0.05f, -0.05f }, { -0.22f, -0.04f } }, 0.08f },
              { { { 0.05f, -0.51f }, { 0.14f, -0.42f }, { 0.22f, -0.46f } }, 0.055f }, { { { 0.02f, -0.46f }, { 0.46f, -0.50f } }, 0.034f }, { { { -0.11f, -0.52f }, { -0.14f, -0.36f } }, 0.11f }, { { { 0.06f, -0.655f }, { 0.065f, -0.655f } }, 0.125f } } };
        juce::Path all;
        for (auto& l : poses[pose % 3])
        {
            juce::Path line, limb;
            line.startNewSubPath(l.points.front());
            for (size_t i = 1; i < l.points.size(); ++i) line.lineTo(l.points[i]);
            juce::PathStrokeType(l.thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath(limb, line);
            all.addPath(limb);
        }
        return all;
    }

    // from, to: where someone may stand, across the picture
    static NightScene make(int w, int h, juce::Random& r, float from = 0.06f, float to = 0.94f)
    {
        NightScene s;
        s.image = juce::Image(juce::Image::RGB, w, h, true, juce::SoftwareImageType());
        juce::Graphics g(s.image);
        const float W = (float) w, H = (float) h;
        auto any = [&](float a, float b) { return a + r.nextFloat() * (b - a); };
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff55627e), 0, 0, juce::Colour(0xffa9b7cf), 0, H * 0.55f, false));
        g.fillAll();
        for (int i = 0; i < 160; ++i)
        {
            const float y = any(0, H * 0.4f), d = any(0.8f, 2.2f);
            g.setColour(juce::Colours::white.withAlpha(any(0.25f, 0.9f) * (1.0f - y / (H * 0.5f))));
            g.fillEllipse(any(0, W), y, d, d);
        }
        struct Ridge
        {
            float base, a[3], f[3], p[3];
            float at(float x) const { float y = base; for (int i = 0; i < 3; ++i) y += a[i] * std::sin(f[i] * x + p[i]); return y; }
        };
        auto ridge = [&](float base, float rough)
        {
            Ridge q { base * H, {}, {}, {} };
            for (int i = 0; i < 3; ++i) { q.a[i] = rough * H * any(0.6f, 1.0f) / (float) (i * i + 1); q.f[i] = any(2.0f, 4.0f) * (float) (i * 2 + 1) / W; q.p[i] = any(0, 6.28f); }
            return q;
        };
        auto land = [&](const Ridge& q, juce::Colour top, juce::Colour low)
        {
            juce::Path p;
            p.startNewSubPath(0, H);
            for (float x = 0; x <= W + 8; x += 8) p.lineTo(x, q.at(x));
            p.lineTo(W + 8, H);
            p.closeSubPath();
            g.setGradientFill(juce::ColourGradient(top, 0, q.base - 0.05f * H, low, 0, q.base + 0.28f * H, false));
            g.fillPath(p);
        };
        auto pine = [&](float x, float y, float tall, juce::Colour c)
        {
            juce::Path p;
            p.startNewSubPath(x, y - tall);
            constexpr int steps = 6;
            for (int side : { 1, -1 })
            {
                juce::Path half;
                half.startNewSubPath(x, y - tall);
                for (int i = 1; i <= steps; ++i)
                {
                    const float wide = tall * 0.24f * (float) i / steps * any(0.8f, 1.15f), at = y - tall + tall * 0.94f * (float) i / steps;
                    half.lineTo(x + (float) side * wide, at);
                    half.lineTo(x + (float) side * wide * 0.45f, at - tall * 0.035f);
                }
                half.lineTo(x + (float) side * tall * 0.02f, y);
                half.lineTo(x, y);
                half.closeSubPath();
                p.addPath(half);
            }
            g.setColour(c);
            g.fillPath(p);
        };
        const auto far_ = ridge(0.42f, 0.055f), mid = ridge(0.53f, 0.035f), close = ridge(0.745f, 0.03f);
        land(far_, juce::Colour(0xff8b99b2), juce::Colour(0xff9fadc4));
        // A radio mast far away
        {
            const float x = any(0.1f, 0.9f) * W, y = far_.at(x), t = 0.17f * H;
            g.setColour(juce::Colour(0xff6d7a93));
            juce::Path mast;
            mast.addTriangle(x - t * 0.07f, y + 6, x + t * 0.07f, y + 6, x, y - t);
            g.strokePath(mast, juce::PathStrokeType(1.6f));
            for (int i = 1; i < 7; ++i) { const float k = (float) i / 7.0f, half = t * 0.07f * (1 - k); g.drawLine(x - half, y - t * k, x + half, y - t * k, 1.2f); }
        }
        std::vector<float> taken;
        land(mid, juce::Colour(0xff71809a), juce::Colour(0xff66738a));
        for (int i = 0; i < 17; ++i)
        {
            const float x = any(0, W);
            pine(x, mid.at(x) + any(2.0f, 0.03f * H), any(0.07f, 0.14f) * H, juce::Colour(0xff4b566a).darker(any(0, 0.15f)));
            taken.push_back(x);
        }
        // A hut on the hill
        {
            const float x = any(0.12f, 0.8f) * W, k = 0.075f * H, y = mid.at(x + k) + k * 1.25f;
            juce::Path roof;
            roof.addTriangle(x - k * 0.15f, y - k, x + k * 2.15f, y - k, x + k * 0.5f, y - k * 1.55f);
            g.setColour(juce::Colour(0xff4e586b)); g.fillRect(x, y - k, k * 2.0f, k);
            g.setColour(juce::Colour(0xff3e4757)); g.fillPath(roof); g.fillRect(x + k * 1.25f, y - k * 0.72f, k * 0.4f, k * 0.72f);
            for (float at : { 0.2f, 1.0f, 1.8f }) taken.push_back(x + k * at);
        }
        // Someone, on one hill or the other, away from the trees and the hut
        const bool nearby = r.nextInt(5) < 2;
        const auto& q = nearby ? close : mid;
        const float tall = H * (nearby ? any(0.135f, 0.155f) : any(0.09f, 0.105f));
        const int pose = r.nextInt(3);
        float x = 0, y = 0;
        for (int tries = 0; tries < 300; ++tries)
        {
            x = any(from, to) * W;
            const float high = q.at(x) + tall * 1.02f, low = nearby ? 0.97f * H : close.at(x) - 0.012f * H;
            y = high < low ? any(high, low) : high;
            if ((nearby || std::none_of(taken.begin(), taken.end(), [&](float at) { return std::abs(at - x) < tall * 0.55f; })) && high < low) break;
        }
        s.figure = someone(pose);
        s.figure.applyTransform(juce::AffineTransform::scale(r.nextBool() ? tall : -tall, tall).translated(x, y));
        auto draw = [&](juce::Colour c) { g.setColour(c); g.fillPath(s.figure); };
        if (!nearby) draw(juce::Colour(0xff343c4a));
        land(close, juce::Colour(0xff4a5565), juce::Colour(0xff3d4653));
        for (int i = 0; i < 7; ++i)  // rocks and big pines, never where someone stands
        {
            const float at = any(0, W);
            if (std::abs(at - x) < tall * (nearby ? 0.8f : 1.0f)) continue;
            if (i < 3) pine(at, close.at(at) + any(0.01f, 0.05f) * H, any(0.2f, 0.32f) * H, juce::Colour(0xff2f3742));
            else { const float k = any(0.02f, 0.045f) * H; g.setColour(juce::Colour(0xff343c48)); juce::Path rock; rock.addQuadrilateral(at - k * 1.4f, close.at(at) + k * 1.5f, at - k * 0.7f, close.at(at) + k * 0.2f, at + k * 0.6f, close.at(at), at + k * 1.5f, close.at(at) + k * 1.5f); g.fillPath(rock.createPathWithRoundedCorners(k * 0.35f)); }
        }
        if (nearby) draw(juce::Colour(0xff1d222a));
        g.setColour(juce::Colour(0xff232932));
        juce::Path grass;
        for (float at = -6; at < W + 6; at += any(2.0f, 5.0f)) { const float up = any(0.015f, 0.05f) * H, lean = any(-7, 7); grass.addTriangle(at - 2.2f, H, at + 2.2f, H, at + lean, H - up); }
        g.fillPath(grass);
        return s;
    }

    // As a game shows it at night. light: 0.17 dusk .. 0.06 pitch black. A little film grain, or the dark tones would fall into flat bands
    juce::Image darkened(float light, juce::Random& r) const
    {
        auto out = image.createCopy();
        juce::Image::BitmapData bd(out, juce::Image::BitmapData::readWrite);
        const float tint[] { 0.86f * light, 0.97f * light, 1.12f * light };
        for (int y = 0; y < bd.height; ++y)
            for (int x = 0; x < bd.width; ++x)
            {
                auto* p = (juce::PixelRGB*) bd.getPixelPointer(x, y);
                const float grain = r.nextFloat() * 1.5f - 0.25f;
                auto c = [&](int v, float k) { return (juce::uint8) juce::jlimit(0, 255, (int) ((float) v * k + grain)); };
                p->setARGB(255, c(p->getRed(), tint[0]), c(p->getGreen(), tint[1]), c(p->getBlue(), tint[2]));
            }
        return out;
    }
};

// "Test de vision": a minute to find silhouettes in the dark, and Vision auto's force is set for these eyes
struct SightPage : juce::Component
{
    // strongest: what the account allows; keep: gives the force found; premium: the "Passer Premium" button
    SightPage(float strongest, std::function<void(float)> keepIt, std::function<void()> goPremium) : test(strongest), limit(strongest)
    {
        styleLabel(title, 26.0f, text, true, juce::Justification::centred);
        styleLabel(line, 14.5f, text.withAlpha(0.8f), false, juce::Justification::centredTop);
        line.setMinimumHorizontalScale(1.0f);
        title.setText(tx("Test de vision"), juce::dontSendNotification);
        line.setText(tx("Des silhouettes se cachent dans la nuit. Clique dessus dès que tu les vois.\nÀ la fin, Vision auto est réglée pour tes yeux et ton écran."), juce::dontSendNotification);
        for (auto* b : { &main, &second }) { momentary(*b); addAndMakeVisible(*b); }
        main.setToggleState(true, juce::dontSendNotification);
        main.onClick = [this] { if (stage == hello) next(); else if (onKeep) { onKeep(test.kept()); shut(); } };
        second.onClick = [this, goPremium] { if (stage == result && test.ideal() > limit) { onKeep(test.kept()); shut(); goPremium(); } else shut(); };
        for (auto* c : { (juce::Component*) &title, (juce::Component*) &line }) addAndMakeVisible(c);
        onKeep = std::move(keepIt);
        setWantsKeyboardFocus(true);
        move.start();
    }

    std::function<void()> onClose;

    void shut() { move.stop(); if (onClose) onClose(); }

    bool keyPressed(const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey) { shut(); return true; }
        if (k == juce::KeyPress::returnKey && stage == hello) { next(); return true; }
        return false;
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (stage != hunt) return;
        if (night.figure.getBounds().expanded(16.0f, 12.0f).contains(e.position)) { found = true; reveal(); }
        else { late += 0.7; wrong = e.position; wrongAt = now(); repaint(); }  // clicking everywhere costs time
    }

    void paint(juce::Graphics& g) override
    {
        if (picture.isValid()) g.drawImage(picture, getLocalBounds().toFloat());
        else g.fillAll(bg);
        if (stage == hello || stage == result) paintCard_(g);
        else paintHunt(g);
    }

    void resized() override
    {
        if (stage == hunt || stage == shown) { next(); return; }  // the window changed size: another scene, at this size
        if (stage == hello || !night.image.isValid()) { night = NightScene::make(juce::jmax(1, getWidth()), juce::jmax(1, getHeight()), dice); picture = night.darkened(0.3f, dice); }
        auto r = panel().toNearestInt().reduced(36, 0);
        r.removeFromTop(stage == result ? 34 : 150);
        title.setBounds(r.removeFromTop(38));
        r.removeFromTop(6);
        line.setBounds(r.removeFromTop(stage == result ? 44 : 64));
        auto row = r.removeFromBottom(76).withTrimmedBottom(32);
        const bool two = second.isVisible();
        row = row.withSizeKeepingCentre(two ? 392 : 210, 44);
        main.setBounds(row.removeFromLeft(two ? 190 : 210));
        second.setBounds(row.removeFromRight(190));
    }

private:
    enum Stage { hello, hunt, shown, result };
    static double now() { return juce::Time::getMillisecondCounterHiRes() / 1000.0; }
    juce::Rectangle<float> panel() const { return getLocalBounds().toFloat().withSizeKeepingCentre(560.0f, stage == result ? 436.0f : 346.0f); }
    static juce::Image seenWith(const juce::Image& dark, float force) { return force <= 0.0f ? dark : filtered(dark, vv::seen(vv::defaults(), 1.0f, force / 100.0f)); }

    void next()
    {
        for (auto* c : { (juce::Component*) &title, (juce::Component*) &line, (juce::Component*) &main, (juce::Component*) &second }) c->setVisible(false);
        if (test.phase() == vv::SightTest::over) { finish(); return; }
        static constexpr float light[] { 0.15f, 0.095f, 0.062f };
        night = NightScene::make(getWidth(), getHeight(), dice);
        picture = seenWith(night.darkened(light[test.dark()], dice), test.force());
        stage = hunt;
        found = false;
        late = 0;
        wrongAt = -10;
        since = now();
        setMouseCursor(juce::MouseCursor::CrosshairCursor);
        repaint();
    }

    void reveal()
    {
        chime(found ? vv::Chime::on : vv::Chime::tap);
        test.answer(found, (float) (now() - since + late));
        stage = shown;
        since = now();
        repaint();
    }

    // One more scene and its mirror image: the same someone on both sides, without the filter and with the setting that was found
    void finish()
    {
        stage = result;
        setMouseCursor(juce::MouseCursor::NormalCursor);
        night = NightScene::make(getWidth(), getHeight(), dice, 0.08f, 0.22f);
        const auto dark = night.darkened(0.07f, dice);
        picture = dark.createCopy();
        {
            juce::Graphics g(picture);
            g.reduceClipRegion(getWidth() / 2, 0, getWidth(), getHeight());
            g.drawImageTransformed(seenWith(dark, test.kept()), juce::AffineTransform::scale(-1.0f, 1.0f).translated((float) getWidth(), 0.0f));
        }
        const auto &a = test.round(false), &b = test.round(true);
        const bool capped = test.ideal() > limit;
        title.setText(b.found > a.found ? tx("Tu en vois ") + juce::String(b.found - a.found) + (b.found - a.found > 1 ? tx(" de plus") : tx(" de plus")) : a.found >= 5 ? tx("Tu as déjà de bons yeux") : tx("Test terminé"), juce::dontSendNotification);
        line.setText(capped ? tx("L'idéal pour tes yeux : force ") + juce::String((int) test.ideal()) + tx(". Ton compte va jusqu'à ") + juce::String((int) limit) + "."
                            : tx("L'idéal pour tes yeux et ton écran : force ") + juce::String((int) test.ideal()) + ".", juce::dontSendNotification);
        main.setButtonText(tx("Garder ce réglage"));
        second.setButtonText(capped ? tx("Passer Premium") : tx("Fermer"));
        for (auto* c : { (juce::Component*) &title, (juce::Component*) &line, (juce::Component*) &main, (juce::Component*) &second }) c->setVisible(true);
        rise = 0;
        resized();
        repaint();
    }

    void step(float seconds)
    {
        const double t = now() - since;
        if (stage == hunt)
        {
           #if JUCE_LINUX  // test builds: VXOPTIC_FAKE_EYES=40 plays alone, like someone who sees from force 40 up
            static const auto eyes = juce::SystemStats::getEnvironmentVariable("VXOPTIC_FAKE_EYES", {});
            if (eyes.isNotEmpty() && t > 0.7) { found = test.force() + (float) (2 - test.dark()) * 28.0f > eyes.getFloatValue(); late = found ? 0.4 : 9.0; reveal(); return; }
           #endif
            if (t + late >= vv::SightTest::kLimit) reveal();
            else repaint(getLocalBounds().removeFromTop(74));
            if (now() - wrongAt < 0.5) repaint();
        }
        else if (stage == shown)
        {
            if (t > (found ? 0.45 : 0.85)) next();
            else repaint(night.figure.getBounds().expanded(90.0f).toNearestInt());
        }
        else if (stage == hello)
        {
            const float a = (float) now() * 0.9f;
            gaze = { std::sin(a) * 0.8f, std::sin(a * 1.7f) * 0.45f };
            repaint(panel().toNearestInt());
        }
        else if (rise < 1.0f) { rise = juce::jmin(1.0f, rise + seconds * 1.5f); repaint(panel().toNearestInt()); }
    }

    void paintHunt(juce::Graphics& g)
    {
        // Where the test is: one tick per silhouette, and what is left of the time
        const auto top = getLocalBounds().toFloat().removeFromTop(74.0f);
        const int n = test.trial() - (stage == shown ? 1 : 0);
        const float w = 14.0f, gap = 5.0f, group = 16.0f, all = (float) vv::SightTest::kTotal * (w + gap) + 2 * group;
        float x = top.getCentreX() - all * 0.5f;
        for (int i = 0; i < vv::SightTest::kTotal; ++i)
        {
            if (i == vv::SightTest::kRound || i == vv::SightTest::kRound + vv::SightTest::kSearch) x += group;
            g.setColour(i < n ? cyan : juce::Colours::white.withAlpha(i == n ? 0.75f : 0.16f));
            g.fillRoundedRectangle(x, 22.0f, w, 4.0f, 2.0f);
            x += w + gap;
        }
        const auto phase = n < vv::SightTest::kRound ? tx("Sans filtre") : n < vv::SightTest::kRound + vv::SightTest::kSearch ? tx("Je cherche ton réglage") : tx("Avec ton réglage");
        g.setColour(text.withAlpha(0.75f));
        g.setFont(font(13.5f, true));
        g.drawText(phase, top.withTrimmedTop(32.0f).withHeight(20.0f), juce::Justification::centred, false);
        if (stage == hunt)
        {
            const float left = 1.0f - (float) ((now() - since + late) / vv::SightTest::kLimit);
            const auto bar = juce::Rectangle<float>(180.0f, 3.0f).withCentre({ top.getCentreX(), 62.0f });
            g.setColour(juce::Colours::white.withAlpha(0.14f));
            g.fillRoundedRectangle(bar, 1.5f);
            g.setColour(text.withAlpha(0.8f));
            g.fillRoundedRectangle(bar.withSizeKeepingCentre(bar.getWidth() * juce::jmax(0.0f, left), 3.0f), 1.5f);
            if (const float t = (float) (now() - wrongAt) / 0.4f; t < 1.0f)
            {
                g.setColour(hot.withAlpha(0.7f * (1.0f - t)));
                g.drawEllipse(juce::Rectangle<float>(14.0f + 26.0f * t, 14.0f + 26.0f * t).withCentre(wrong), 2.0f);
            }
            return;
        }
        // Found, or where it was
        const float t = juce::jmin(1.0f, (float) (now() - since) / 0.3f), ease = t * (2.0f - t);
        const auto c = found ? juce::Colour(0xff5ee6a8) : juce::Colour(0xffffa14d);
        const auto b = night.figure.getBounds();
        g.setColour(c.withAlpha(found ? 0.9f : 0.55f));
        g.fillPath(night.figure);
        const float r = juce::jmax(b.getWidth(), b.getHeight()) * (0.55f + 0.3f * ease);
        g.setColour(c.withAlpha(1.0f - 0.6f * ease));
        g.drawEllipse(juce::Rectangle<float>(2.0f * r, 2.0f * r).withCentre(b.getCentre()), 2.5f);
    }

    void paintCard_(juce::Graphics& g)
    {
        const auto p = panel();
        if (stage == result)
        {
            const float mid = (float) getWidth() * 0.5f;
            g.setColour(juce::Colours::white.withAlpha(0.5f));
            g.fillRect(mid - 0.5f, 0.0f, 1.0f, (float) getHeight());
            for (bool right : { false, true })
            {
                const auto label = juce::Rectangle<float>(right ? mid + 18.0f : mid - 146.0f, 20.0f, 128.0f, 28.0f);
                g.setColour(juce::Colour(0xb3101216));
                g.fillRoundedRectangle(label, 14.0f);
                g.setColour(text);
                g.setFont(font(12.0f, true));
                g.drawText(right ? tx("AVEC VX OPTIC") : tx("SANS"), label, juce::Justification::centred, false);
            }
        }
        juce::Path shape;
        shape.addRoundedRectangle(p, 22.0f);
        juce::DropShadow(juce::Colours::black.withAlpha(0.55f), 34, { 0, 10 }).drawForPath(g, shape);
        g.setColour(juce::Colour(0xf516181d));
        g.fillPath(shape);
        if (stage == hello) { drawEye(g, juce::Rectangle<float>(86.0f, 86.0f).withCentre({ p.getCentreX(), p.getY() + 88.0f }), 0.35f, cyan, juce::Colours::white, gaze); return; }

        const float ease = rise * (2.0f - rise);
        auto r = p.reduced(44.0f, 0.0f).withTrimmedTop(128.0f).withHeight(166.0f);
        for (bool with : { false, true })
        {
            const auto& round = test.round(with);
            auto half = with ? r.withTrimmedLeft(r.getWidth() * 0.5f + 8.0f) : r.withTrimmedRight(r.getWidth() * 0.5f + 8.0f);
            g.setColour(with ? cyan.withAlpha(0.14f) : juce::Colours::white.withAlpha(0.05f));
            g.fillRoundedRectangle(half, 16.0f);
            half.reduce(20.0f, 16.0f);
            g.setColour(with ? cyan : muted);
            g.setFont(font(13.0f, true));
            g.drawText(with ? tx("Avec ton réglage") : tx("Sans filtre"), half.removeFromTop(18.0f), juce::Justification::centredLeft, false);
            g.setColour(text);
            g.setFont(font(50.0f, true));
            g.drawText(juce::String(juce::roundToInt((float) round.found * ease)) + " / " + juce::String(vv::SightTest::kRound), half.removeFromTop(66.0f), juce::Justification::centredLeft, false);
            auto dots = half.removeFromTop(20.0f);
            for (int i = 0; i < vv::SightTest::kRound; ++i)
            {
                g.setColour((float) i < (float) round.found * ease ? (with ? cyan : text) : juce::Colours::white.withAlpha(0.12f));
                g.fillEllipse(dots.getX() + (float) i * 20.0f, dots.getCentreY() - 6.0f, 12.0f, 12.0f);
            }
            g.setColour(muted);
            g.setFont(font(13.0f));
            g.drawText(tx("En moyenne ") + comma(juce::String(round.seconds, 1)) + " s", half.withTrimmedTop(12.0f).withHeight(20.0f), juce::Justification::centredLeft, false);
        }
    }

    vv::SightTest test;
    const float limit;
    std::function<void(float)> onKeep;
    juce::Label title, line;
    Pill main { tx("Commencer"), Pill::Look::grad }, second { tx("Plus tard") };
    juce::Random dice;
    NightScene night;
    juce::Image picture;
    Stage stage = hello;
    double since = 0, late = 0, wrongAt = -10;
    juce::Point<float> wrong, gaze;
    float rise = 0;
    bool found = false;
    Motion move { *this, [this](float seconds) { step(seconds); return true; }, true };
};
}
