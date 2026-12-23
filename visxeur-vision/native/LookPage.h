#pragma once
#include "Look.h"
#include "Preview.h"
#include "Display.h"
#include <numeric>

namespace ui
{
// A few thousand pixels are enough to know the look of a picture
inline vv::Pixels sampleOf(const juce::Image& img)
{
    constexpr int w = 64, h = 36;
    const auto s = Preview::crop(img, w, h);
    const juce::Image::BitmapData bd(s, juce::Image::BitmapData::readOnly);
    vv::Pixels out;
    out.reserve((size_t) (w * h));
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
        {
            const auto* p = (const juce::PixelRGB*) bd.getPixelPointer(x, y);
            out.push_back({ p->getRed(), p->getGreen(), p->getBlue() });
        }
    return out;
}

// "Copier un look": a picture whose colours the player likes, and the settings that give them to their game
struct LookPage : juce::Component, private juce::Timer
{
    // mine: the pictures the filter is shown on (Rust, the player's own); cap: the account's colour limit
    LookPage(std::vector<Preview::Shot> mine, bool isPremium, float cap) : shots(std::move(mine)), premium(isPremium), colours(cap)
    {
        styleLabel(title, 28.0f, text, true, juce::Justification::centred);
        title.setText(tx("Copier un look"), juce::dontSendNotification);
        styleLabel(sub, 14.5f, muted, false, juce::Justification::centred);
        for (auto* l : { &title, &sub }) addAndMakeVisible(l);
        for (auto* b : { &main, &second, &third }) { momentary(*b); addAndMakeVisible(*b); }
        main.setToggleState(true, juce::dontSendNotification);
        main.onClick = [this] { if (found) { onKeep(result.values, base); shut(); } else paste(true); };
        second.onClick = [this] { if (found) ask(); else if (onBrowse) onBrowse(); };
        third.onClick = [this] { shut(); };
        setWantsKeyboardFocus(true);
        ask();
    }
    ~LookPage() override { stopTimer(); }

    std::function<void()> onClose, onBrowse;
    std::function<void(const vv::Values&, int base)> onKeep;  // base: the picture it was made for

    void shut() { stopTimer(); if (onClose) onClose(); }

    bool keyPressed(const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey) { shut(); return true; }
        if (k == juce::KeyPress('v', juce::ModifierKeys::commandModifier, 0)) { paste(true); return true; }
        return false;
    }

    // loud: says so when nothing was copied
    void paste(bool loud)
    {
        if (const auto img = vv::copiedPicture(); img.isValid()) use(img);
        else if (loud) say(tx("Rien à coller : copie d'abord une image."));
    }

    void use(const juce::File& f)
    {
        if (const auto img = juce::ImageFileFormat::loadFrom(f); img.isValid()) use(img);
        else say(tx("Cette image n'a pas pu être ouverte (PNG ou JPG seulement)."));
    }

    void use(const juce::Image& img)
    {
        const int w = juce::jmin(1280, img.getWidth());
        liked = img.rescaled(w, juce::jmax(1, img.getHeight() * w / img.getWidth()), juce::Graphics::mediumResamplingQuality).convertedToFormat(juce::Image::RGB);
        base = -1;
        search();
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(bg);
        if (liked.isNull())
        {
            const auto z = zone.toFloat();
            g.setColour(cardTop);
            g.fillRoundedRectangle(z, 22.0f);
            juce::Path edge, dashes;
            edge.addRoundedRectangle(z.reduced(1.0f), 21.0f);
            const float lengths[] { 9.0f, 8.0f };
            juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createDashedStroke(dashes, edge, lengths, 2);
            g.setColour(over ? cyan : juce::Colours::white.withAlpha(0.2f));
            g.fillPath(dashes);
            auto r = z.withSizeKeepingCentre(z.getWidth(), 176.0f);
            drawIcon(g, "picture", r.removeFromTop(74.0f).withSizeKeepingCentre(64.0f, 64.0f), cyan, 1.4f);
            g.setColour(text);
            g.setFont(font(20.0f, true));
            g.drawText(tx("Dépose une image ici"), r.removeFromTop(36.0f), juce::Justification::centred, false);
            g.setColour(muted);
            g.setFont(font(14.5f));
            g.drawFittedText(tx("Dans une vidéo : Windows + Maj + S, entoure l'image, puis reviens la coller.\nUne image de jour va avec le jour, une image de nuit avec la nuit."), r.reduced(20.0f, 0.0f).toNearestInt(), juce::Justification::centredTop, 3, 1.0f);
            return;
        }
        frame(g, left, liked, tx("CE QUE TU AIMES"));
        const float k = found ? shown() : 0.0f;
        frame(g, right, before, k > 0.5f ? tx("TON JEU, AVEC CE LOOK") : tx("TON JEU, SANS"), &after, k);
        for (int i = 0; i < (int) shots.size(); ++i)
        {
            const auto c = chip(i).toFloat();
            g.setColour(i == base ? text : juce::Colours::white.withAlpha(0.06f));
            g.fillRoundedRectangle(c, 16.0f);
            g.setColour(i == base ? dark : muted);
            g.setFont(font(12.5f, true));
            g.drawText(shots[(size_t) i].name, c.reduced(10.0f, 0.0f), juce::Justification::centred, true);
        }
        g.setColour(text.withAlpha(0.85f));
        g.setFont(font(13.5f, true));
        g.drawFittedText(found ? recipe : tx("Je cherche les réglages…"), left.withY(left.getBottom() + 12).withHeight(36), juce::Justification::centredLeft, 2, 1.0f);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(32, 0);
        r = r.withSizeKeepingCentre(juce::jmin(r.getWidth(), 1240), juce::jmin(r.getHeight() - 20, 640));
        title.setBounds(r.removeFromTop(42));
        sub.setBounds(r.removeFromTop(26));
        r.removeFromTop(20);
        auto row = r.removeFromBottom(46).withSizeKeepingCentre(3 * 200 + 2 * 10, 46);
        for (auto* b : { &main, &second, &third }) { b->setBounds(row.removeFromLeft(200)); row.removeFromLeft(10); }
        r.removeFromBottom(22);
        zone = r.withSizeKeepingCentre(juce::jmin(r.getWidth(), 760), juce::jmin(r.getHeight(), 380));
        r.removeFromBottom(52);  // what was found, and the names of the pictures
        const int w = (r.getWidth() - 20) / 2, h = juce::jmin(r.getHeight(), w * 9 / 16);
        r = r.withSizeKeepingCentre(r.getWidth(), h);
        left = r.removeFromLeft(w);
        right = r.removeFromRight(w);
        if (found) draw();
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (liked.isNull()) { if (zone.contains(e.getPosition()) && onBrowse) onBrowse(); return; }
        for (int i = 0; i < (int) shots.size(); ++i)
            if (chip(i).contains(e.getPosition()) && i != base) { base = i; chime(vv::Chime::tap); search(); return; }
    }

    void setOver(bool o) { if (over != o) { over = o; repaint(); } }

private:
    struct Result { vv::Values values = vv::defaults(); int base = 0; bool closer = false; };  // closer: Premium's settings would get closer

    void say(const juce::String& s) { sub.setText(s, juce::dontSendNotification); }

    void ask()
    {
        stopTimer();
        liked = {};
        found = false;
        say(tx("Un TikTok, une vidéo, la capture d'un ami : tes couleurs deviennent les siennes."));
        main.setButtonText(tx("Coller l'image"));
        second.setButtonText(tx("Choisir un fichier"));
        third.setButtonText(tx("Fermer"));
        main.setEnabled(true);
        repaint();
    }

    // The rows of names sit under the right picture, as many as fit
    juce::Rectangle<int> chip(int i) const
    {
        int x = right.getX();
        for (int k = 0;; ++k)
        {
            const int w = juce::jlimit(64, 150, 26 + juce::GlyphArrangement::getStringWidthInt(font(12.5f, true), shots[(size_t) k].name));
            if (k == i) return x + w > right.getRight() ? juce::Rectangle<int>() : juce::Rectangle<int>(x, right.getBottom() + 14, w, 32);
            x += w + 6;
        }
    }

    // Shown first, looked for right after: a tenth of a second on a modest PC
    void search()
    {
        found = false;
        say(tx("Le filtre reprend sa lumière et ses couleurs, pas les objets de l'image."));
        main.setButtonText(tx("Garder ce look"));
        second.setButtonText(tx("Une autre image"));
        main.setEnabled(false);
        repaint();
        juce::Timer::callAfterDelay(40, [self = juce::Component::SafePointer<LookPage>(this), mine = ++searches]
        {
            if (self != nullptr && self->searches == mine && self->liked.isValid()) self->show(self->look());
        });
    }

    Result look() const
    {
        Result r;
        const auto target = vv::lookOf(sampleOf(liked));
        auto light = [](const vv::Look& k) { return std::accumulate(k.light.begin(), k.light.end(), 0.0f); };
        vv::Pixels own;
        float nearest = 1e9f;
        // The picture whose light is the nearest: a night look comes from a night
        for (int i = base < 0 ? 0 : base, end = base < 0 ? (int) shots.size() : base + 1; i < end; ++i)
        {
            const auto img = Preview::load(shots[(size_t) i], 640);
            if (!img.isValid()) continue;
            const auto px = sampleOf(img);
            if (const float far = std::abs(light(vv::lookOf(px)) - light(target)); far < nearest) { nearest = far; r.base = i; own = px; }
        }
        r.values = vv::copyLook(own, target, premium, colours);
        if (!premium)
        {
            const auto more = vv::copyLook(own, target, true, 150.0f);
            r.closer = vv::apart(vv::lookOf(own, more), target) < 0.7f * vv::apart(vv::lookOf(own, r.values), target);
        }
        return r;
    }

    void show(const Result& r)
    {
        result = r;
        base = r.base;
        found = true;
        main.setEnabled(true);
        // What moved the most, in words
        std::vector<std::pair<float, juce::String>> moved;
        for (int i = 0; i < vv::count; ++i)
        {
            const float v = r.values[(size_t) i], d = v - vv::params[(size_t) i].def;
            if (std::abs(d) < 0.02f) continue;
            const auto number = i == vv::gamma ? comma(juce::String(v, 2)) : (d > 0 ? "+" : "") + juce::String(juce::roundToInt(v));
            moved.push_back({ std::abs(d) * (i == vv::gamma ? 100.0f : 1.0f), tx(vv::params[(size_t) i].label) + " " + number });
        }
        std::sort(moved.begin(), moved.end(), [](auto& a, auto& b) { return a.first > b.first; });
        recipe = {};
        for (size_t i = 0; i < juce::jmin<size_t>(4, moved.size()); ++i) recipe << (i > 0 ? tx("  ·  ") : juce::String()) << moved[i].second;
        if (moved.empty()) recipe = tx("Ton jeu a déjà ces couleurs.");
        if (r.closer) recipe << "\n" << tx("Avec Premium, l'ombre et la teinte se règlent aussi : encore plus proche.");
        draw();
        since = juce::Time::getMillisecondCounterHiRes();
        startTimerHz(30);
        chime(vv::Chime::on);
        repaint();
    }

    void draw()
    {
        before = Preview::crop(Preview::load(shots[(size_t) base]), right.getWidth(), right.getHeight());
        after = filtered(before, result.values);
    }

    // Without, then with the look, for as long as the page is open: 1.2 s and 2.8 s
    float shown() const
    {
        const double t = std::fmod((juce::Time::getMillisecondCounterHiRes() - since) / 1000.0, 4.0);
        auto ease = [](double x) { const float v = juce::jlimit(0.0f, 1.0f, (float) x); return v * v * (3.0f - 2.0f * v); };
        return still ? 1.0f : ease((t - 0.8) / 0.4) * (1.0f - ease((t - 3.7) / 0.3));
    }
    void timerCallback() override { if (const float k = shown(); !juce::approximatelyEqual(k, last)) { last = k; repaint(right); } }

    static void frame(juce::Graphics& g, juce::Rectangle<int> box, const juce::Image& img, const juce::String& label, const juce::Image* on = nullptr, float k = 0.0f)
    {
        const auto r = box.toFloat();
        juce::Path shape;
        shape.addRoundedRectangle(r, 16.0f);
        juce::Graphics::ScopedSaveState s(g);
        g.reduceClipRegion(shape);
        g.setColour(cardTop);
        g.fillRect(r);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(img, r, juce::RectanglePlacement::fillDestination);
        if (on != nullptr && k > 0.0f)
        {
            g.setOpacity(k);
            g.drawImage(*on, r, juce::RectanglePlacement::fillDestination);
            g.setOpacity(1.0f);
        }
        Preview::tag(g, label, r.getX() + 14.0f, r.getY() + 14.0f, 24.0f + juce::GlyphArrangement::getStringWidth(font(11.5f, true), label));
    }

    std::vector<Preview::Shot> shots;
    const bool premium;
    const float colours;
    juce::Label title, sub;
    Pill main { "", Pill::Look::grad }, second { "" }, third { "" };
    juce::Rectangle<int> zone, left, right;
    juce::Image liked, before, after;
    Result result;
    juce::String recipe;
    int base = -1, searches = 0;  // the picture compared with (-1: the nearest), and which search is the last
    bool found = false, over = false;
    double since = 0;
    float last = -1.0f;
};
} // namespace ui
