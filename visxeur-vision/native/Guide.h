#pragma once
#include "Preview.h"
#include "Screens.h"

// The first start: three questions, and the filter is set
namespace ui
{
struct GuidePage : juce::Component, private juce::Timer
{
    enum Next { stay, test, tour };
    struct Game { const char *name, *line, *icon; juce::uint32 colour; bool colourful; };  // colourful: players there want colours that stand out
    static const std::vector<Game>& games()
    {
        static const std::vector<Game> list {
            { "Rust", "Nuits noires, tunnels", "flame", 0xffff7f5c, false }, { "Valorant", "Contours qui ressortent", "spark", 0xffff7aa8, true },
            { "CS2", "Couleurs plus vives", "cross", 0xffffc857, true }, { "Fortnite", "Couleurs plus vives", "bolt", 0xffb3a1ff, true },
            { "Warzone", "Coins sombres", "head", 0xff3fe0a5, false }, { "Apex Legends", "Contours qui ressortent", "up", 0xffffa14d, true },
            { "GTA / FiveM", "Nuits en ville", "moon", 0xff6fd0ff, false }, { "Un autre jeu", "Un réglage pour tout", "pad", 0xff8ea6ff, false } };
        return list;
    }

    // force: Vision auto's, 0..1, so that the pictures show what this account really gets
    explicit GuidePage(float force) : strength(force), monitors(sortedMonitors())
    {
        styleLabel(title, 32.0f, text, true, juce::Justification::centred);
        styleLabel(sub, 14.5f, muted, false, juce::Justification::centred);
        for (auto* l : { &title, &sub, &names }) addAndMakeVisible(l);
        for (size_t i = 0; i < games().size(); ++i)
        {
            auto t = std::make_unique<GameTile>(games()[i]);
            t->onClick = [this, i] { game = (int) i; go(monitors.size() > 1 ? 1 : 2); };
            addAndMakeVisible(*t);
            tiles.push_back(std::move(t));
        }
        map.show(monitors);
        map.lit = [this](const juce::String& d) { return map.hover >= 0 && monitors[(size_t) map.hover].device == d; };
        map.onPick = [this](const juce::String& d) { screen = d; chime(vv::Chime::on); go(2); };
        addAndMakeVisible(map);
        const auto known = vv::monitorNames();
        juce::StringArray lines;
        for (auto& m : monitors)
        {
            const auto it = known.find(m.device);
            lines.add(screenNumber(m) + tx("  ·  ") + (it != known.end() ? it->second + tx("  ·  ") : juce::String()) + sizeText(m.width, m.height) + (m.primary ? tx("  ·  principal") : juce::String()));
        }
        styleLabel(names, 13.0f, muted, false, juce::Justification::centredTop);
        names.setText(lines.joinIntoString("\n"), juce::dontSendNotification);
        const char* const heads[] { "Dans le noir", "En plein jour", "Les deux" };
        const char* const lines3[] { "La nuit, les grottes, les coins sombres : tu ne vois rien.", "L'image est fade, les joueurs se fondent dans le décor.", "Le jour des couleurs nettes, la nuit une image qui s'ouvre." };
        for (int i = 0; i < 3; ++i)
        {
            auto& t = whens[(size_t) i];
            t = std::make_unique<WhenTile>(tx(heads[i]), tx(lines3[i]));
            t->onClick = [this, i] { when = (vv::Trouble) i; go(3); };
            addAndMakeVisible(*t);
        }
        for (auto* b : { &all, &back, &skip, &done, &sight, &more }) { momentary(*b); addAndMakeVisible(*b); }
        done.setToggleState(true, juce::dontSendNotification);
        all.onClick = [this] { screen = {}; go(2); };
        back.onClick = [this] { go(step == 2 && monitors.size() < 2 ? 0 : step - 1); };
        skip.onClick = [this] { leave(false, stay); };
        done.onClick = [this] { leave(true, stay); };
        sight.onClick = [this] { leave(true, test); };
        more.onClick = [this] { leave(true, tour); };
        addChildComponent(slide);
        setWantsKeyboardFocus(true);
        show(0);
    }

    vv::Start start() const { return vv::startWith(games()[(size_t) game].colourful, when); }
    juce::String screen;                                // "": all of them
    std::function<void(bool kept, Next next)> onLeave;  // kept: the answers are to be used

    bool keyPressed(const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey) { leave(step == 3, stay); return true; }
        if (k == juce::KeyPress::backspaceKey && step > 0) { back.triggerClick(); return true; }
        return false;
    }

    void resized() override
    {
        const auto page = getLocalBounds();
        back.setBounds(28, 18, 96, 38);
        skip.setBounds(getWidth() - 28 - 96, 18, 96, 38);
        auto r = page.reduced(32, 0).withTrimmedTop(26).withTrimmedBottom(24);
        bars = r.removeFromTop(6);
        const int tall = juce::jmin(r.getHeight() - 24, step == 0 ? 508 : step == 2 ? 560 : step == 3 ? 680 : 600);  // in the middle of the page, whatever its height
        r = r.withSizeKeepingCentre(juce::jmin(r.getWidth(), step == 0 ? 1080 : 1160), tall);
        title.setBounds(r.removeFromTop(44));
        sub.setBounds(r.removeFromTop(26));
        r.removeFromTop(step == 3 ? 18 : 30);
        if (step == 0)
        {
            const int gap = 16, w = (r.getWidth() - 3 * gap) / 4, h = juce::jmin(196, (r.getHeight() - gap) / 2);
            for (int i = 0; i < (int) tiles.size(); ++i) tiles[(size_t) i]->setBounds(r.getX() + i % 4 * (w + gap), r.getY() + i / 4 * (h + gap), w, h);
        }
        else if (step == 1)
        {
            all.setBounds(r.removeFromBottom(46).withSizeKeepingCentre(210, 46));
            names.setBounds(r.removeFromBottom(18 * (int) monitors.size() + 26).withTrimmedTop(6));
            map.setBounds(r.withSizeKeepingCentre(juce::jmin(720, r.getWidth()), r.getHeight()));
        }
        else if (step == 2)
        {
            const int gap = 18, w = (r.getWidth() - 2 * gap) / 3;
            for (auto& t : whens) { t->setBounds(r.removeFromLeft(w)); r.removeFromLeft(gap); }
        }
        else
        {
            auto row = r.removeFromBottom(46).withSizeKeepingCentre(sight.isVisible() ? 620 : 410, 46);
            r.removeFromBottom(16);
            done.setBounds(row.removeFromLeft(200));
            more.setBounds(row.removeFromRight(200));
            sight.setBounds(row.withSizeKeepingCentre(200, 46));
            chips = r.removeFromBottom(38);
            r.removeFromBottom(16);
            hero = r.withSizeKeepingCentre(juce::jmin(r.getWidth(), r.getHeight() * 16 / 9), r.getHeight());
        }
        paintings();
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(bg);
        const int count = monitors.size() > 1 ? 3 : 2, at = monitors.size() > 1 ? step : step == 0 ? 0 : step - 1;
        for (int i = 0; i < count; ++i)
        {
            g.setColour(i < at ? cyan : i == at ? text : juce::Colours::white.withAlpha(0.14f));
            g.fillRoundedRectangle((float) bars.getCentreX() + ((float) i - (float) count / 2.0f) * 52.0f + 4.0f, (float) bars.getY(), 44.0f, 4.0f, 2.0f);
        }
        if (step != 3 || look.first.isNull()) return;
        const auto r = hero.toFloat();
        const float x = r.getRight() - r.getWidth() * easeOut((float) (juce::Time::getMillisecondCounterHiRes() - since) / kSweep) * 0.5f;
        {
            juce::Path card;
            card.addRoundedRectangle(r, 20.0f);
            juce::Graphics::ScopedSaveState s(g);
            g.reduceClipRegion(card);
            beforeAfter(g, look, r, x);
        }
        Preview::tag(g, tx("AVANT"), r.getX() + 16, r.getY() + 16, 72);
        Preview::tag(g, tx("APRÈS"), r.getRight() - 88, r.getY() + 16, 72);
        const auto s = start();
        const auto& played = games()[(size_t) game];
        const std::pair<juce::String, juce::String> facts[] {
            { played.icon, tx(played.name) },
            { "screen", screen.isEmpty() ? (monitors.size() > 1 ? tx("Tous tes écrans") : tx("Ton écran")) : tx("Écran ") + juce::String(juce::jmax(1, screen.getTrailingIntValue())) },
            { markOf(raw(s.profile)).icon, tx("Profil : ") + tx(s.profile) },
            { "moon", s.vision ? tx("Vision auto") : juce::String() } };
        const auto f = font(13.0f, true);
        auto wide = [&f](const juce::String& t) { return juce::GlyphArrangement::getStringWidth(f, t) + 54.0f; };
        float total = -8.0f;
        for (auto& [icon, t] : facts) if (t.isNotEmpty()) total += wide(t) + 8.0f;
        auto line = chips.toFloat().withSizeKeepingCentre(total, 36.0f);
        for (auto& [icon, t] : facts)
        {
            if (t.isEmpty()) continue;
            auto c = line.removeFromLeft(wide(t));
            line.removeFromLeft(8.0f);
            g.setColour(juce::Colours::white.withAlpha(0.06f));
            g.fillRoundedRectangle(c, 18.0f);
            drawIcon(g, icon, c.removeFromLeft(40.0f).withTrimmedLeft(12.0f).withSizeKeepingCentre(18.0f, 18.0f), cyan);
            g.setColour(text);
            g.setFont(f);
            g.drawText(t, c, juce::Justification::centredLeft, false);
        }
    }

private:
    using Pair = std::pair<juce::Image, juce::Image>;  // the same picture, without and with the filter

    static void beforeAfter(juce::Graphics& g, const Pair& p, juce::Rectangle<float> r, float x)
    {
        g.drawImage(p.first, r);
        {
            juce::Graphics::ScopedSaveState s(g);
            g.reduceClipRegion(r.withLeft(x).toNearestInt());
            g.drawImage(p.second, r);
        }
        g.setColour(juce::Colours::white);
        g.fillRect(x - 1.0f, r.getY(), 2.0f, r.getHeight());
    }

    struct GameTile : juce::Button
    {
        explicit GameTile(const Game& played) : juce::Button(tx(played.name)), it(played) {}
        void buttonStateChanged() override { feel.changed(); }
        void paintButton(juce::Graphics& g, bool, bool) override
        {
            g.addTransform(feel.press());
            const auto r = getLocalBounds().toFloat().reduced(1.0f);
            const juce::Colour c(it.colour);
            g.setColour(cardTop);
            g.fillRoundedRectangle(r, 20.0f);
            g.setGradientFill({ c.withAlpha(0.10f + 0.20f * feel.over), r.getX(), r.getY(), c.withAlpha(0.0f), r.getX() + r.getWidth() * 0.8f, r.getBottom(), true });
            g.fillRoundedRectangle(r, 20.0f);
            g.setColour(juce::Colours::white.withAlpha(0.06f).interpolatedWith(c, hasKeyboardFocus(false) ? 1.0f : feel.over));
            g.drawRoundedRectangle(r, 20.0f, 1.5f);
            auto in = r.reduced(20.0f, 18.0f);
            const auto chip = in.removeFromTop(46.0f).removeFromLeft(46.0f).translated(0.0f, -3.0f * feel.over);
            g.setColour(c);
            g.fillRoundedRectangle(chip, 14.0f);
            drawIcon(g, it.icon, chip.reduced(11.0f), dark, 2.0f);
            g.setColour(muted);
            g.setFont(font(13.0f));
            g.drawText(tx(it.line), in.removeFromBottom(18.0f), juce::Justification::centredLeft, true);
            g.setColour(ui::text);
            g.setFont(font(19.0f, true));
            g.drawText(getButtonText(), in.removeFromBottom(26.0f), juce::Justification::centredLeft, true);
        }
        const Game it;
        Feel feel { *this };
    };

    // When one sees badly: the picture as it is, and with the filter. The line gives way under the mouse
    struct WhenTile : juce::Button
    {
        WhenTile(const juce::String& name, const juce::String& under) : juce::Button(name), line(under) {}
        void buttonStateChanged() override { feel.changed(); }
        juce::Rectangle<int> frame() const { return getLocalBounds().withTrimmedBottom(118); }
        void paintButton(juce::Graphics& g, bool, bool) override
        {
            g.addTransform(feel.press(0.03f));
            const auto r = getLocalBounds().toFloat().reduced(1.0f), a = frame().toFloat();
            juce::Path card;
            card.addRoundedRectangle(r, 20.0f);
            g.setColour(cardTop);
            g.fillPath(card);
            {
                juce::Graphics::ScopedSaveState s(g);
                g.reduceClipRegion(card);
                g.reduceClipRegion(frame());
                if (look.first.isValid()) beforeAfter(g, look, a, a.getX() + a.getWidth() * (0.5f - 0.5f * feel.over));
            }
            g.setColour(juce::Colours::white.withAlpha(0.06f).interpolatedWith(cyan, hasKeyboardFocus(false) ? 1.0f : feel.over));
            g.drawRoundedRectangle(r, 20.0f, 1.5f);
            auto t = r.withTop(a.getBottom()).reduced(20.0f, 18.0f);
            g.setColour(ui::text);
            g.setFont(font(20.0f, true));
            g.drawText(getButtonText(), t.removeFromTop(28.0f), juce::Justification::centredLeft, true);
            g.setColour(muted);
            g.setFont(font(13.5f));
            g.drawFittedText(line, t.withTrimmedTop(4.0f).toNearestInt(), juce::Justification::topLeft, 3, 1.0f);
        }
        const juce::String line;
        Pair look;
        Feel feel { *this };
    };

    // A Rust scene by day, by night, or cut across: day on one side, night on the other
    Pair picture(vv::Trouble t, juce::Rectangle<int> size) const
    {
        const auto s = vv::startWith(games()[(size_t) game].colourful, t);
        const auto p = std::find_if(vv::presets.begin(), vv::presets.end(), [&](auto& q) { return std::string(q.name) == s.profile; });
        const auto v = vv::presetValues(*p);
        const auto rust = juce::ImageFileFormat::loadFrom(BinaryData::rust_jour_jpg, (size_t) BinaryData::rust_jour_jpgSize);
        const auto day = Preview::crop(rust, size.getWidth(), size.getHeight());
        auto pair = [&](const juce::Image& from) { return Pair { from, filtered(from, s.vision ? vv::seen(v, vv::need(lightOf(from)), strength) : v) }; };
        if (t == vv::Trouble::day) return pair(day);
        auto night = pair(nightfall(day, 0.6f));
        if (t == vv::Trouble::night) return night;
        const auto light = pair(day);
        const float w = (float) day.getWidth(), h = (float) day.getHeight();
        juce::Path under;
        under.startNewSubPath(w, 0.0f);
        under.lineTo(w, h);
        under.lineTo(0.0f, h);
        under.closeSubPath();
        for (auto [to, from] : { std::pair { light.first, night.first }, std::pair { light.second, night.second } })
        {
            juce::Graphics g(to);
            g.reduceClipRegion(under);
            g.drawImageAt(from, 0, 0);
        }
        return light;
    }

    void paintings()
    {
        if (getWidth() == 0) return;
        if (step == 2) for (size_t i = 0; i < whens.size(); ++i) whens[i]->look = picture((vv::Trouble) i, whens[i]->frame());
        if (step == 3) look = picture(when, hero);
    }

    void go(int to)
    {
        chime(vv::Chime::page);
        show(to);
        if (to == 3 && !still) { since = juce::Time::getMillisecondCounterHiRes() + 350.0; startTimerHz(60); }
        slide.play(*this, getLocalBounds().withTrimmedTop(bars.getBottom()));
        grabKeyboardFocus();
    }

    void show(int to)
    {
        step = to;
        static const char* const heads[] { "À quoi tu joues ?", "Sur quel écran ?", "Quand est-ce que tu vois mal ?", "C'est réglé." };
        title.setText(tx(heads[step]), juce::dontSendNotification);
        const auto s = start();
        sub.setText(step == 0 ? tx("Quelques clics, et le filtre se règle tout seul.")
                    : step == 1 ? tx("Clique sur celui où ton jeu s'affiche.")
                    : step == 2 ? tx("Passe la souris dessus pour voir la différence.")
                    : s.vision  ? tx("Le filtre s'ouvre dans le noir et se retire en plein jour. Rien d'autre à toucher.")
                                : tx("Le profil ") + tx(s.profile) + tx(" fait ressortir ce qui compte. Tu peux tout changer plus tard."), juce::dontSendNotification);
        for (auto& t : tiles) t->setVisible(step == 0);
        for (auto* c : { (juce::Component*) &map, (juce::Component*) &names, (juce::Component*) &all }) c->setVisible(step == 1);
        for (auto& t : whens) t->setVisible(step == 2);
        for (auto* b : { &done, &more }) b->setVisible(step == 3);
        sight.setVisible(step == 3 && s.vision);
        back.setVisible(step > 0);
        skip.setVisible(step < 3);
        resized();
        repaint();
    }

    void leave(bool kept, Next next) { stopTimer(); if (onLeave) onLeave(kept, next); }

    void timerCallback() override
    {
        repaint(hero);
        if (juce::Time::getMillisecondCounterHiRes() - since > kSweep) stopTimer();
    }

    static constexpr float kSweep = 1100.0f;
    const float strength;
    const std::vector<vv::Monitor> monitors;
    int step = 0, game = 0;
    vv::Trouble when = vv::Trouble::night;
    juce::Label title, sub, names;
    std::vector<std::unique_ptr<GameTile>> tiles;
    std::array<std::unique_ptr<WhenTile>, 3> whens;
    ScreenMap map;
    Pill all { tx("Tous mes écrans") }, back { tx("Retour") }, skip { tx("Passer") }, done { tx("C'est parti"), Pill::Look::grad },
        sight { tx("Faire le test de vision") }, more { tx("Découvrir l'appli") };
    juce::Rectangle<int> bars, hero, chips;
    Pair look;
    double since = 0;
    PageIn slide;
};
}
