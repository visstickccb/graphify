#pragma once
#include "Ears.h"
#include "EqPage.h"
#include "VoicePage.h"

// The first page: is the voice getting through, which voice, a few sounds, and the four switches that matter. Everything here lives on another page too
namespace ui
{
// A sound of the soundboard, small: one click plays it for the friends
struct QuickSound : juce::Button
{
    QuickSound(const juce::String& name, juce::Colour c, const juce::String& k, bool shut) : juce::Button(name), tint(c), key(k), locked(shut) {}
    void buttonStateChanged() override { feel.changed(); }
    void paintButton(juce::Graphics& g, bool, bool) override
    {
        g.addTransform(feel.press());
        const auto r = getLocalBounds().toFloat().reduced(4.0f);
        const float dim = locked ? 0.45f : 1.0f;
        g.setColour(cardTop.brighter(0.05f + 0.06f * feel.over).interpolatedWith(tint, 0.22f * feel.on));
        g.fillRoundedRectangle(r, corner(14.0f));
        const auto chip = juce::Rectangle<float>(32.0f, 32.0f).withPosition(r.getX() + 10.0f, r.getCentreY() - 16.0f);
        g.setColour(tint.withAlpha((0.16f + 0.84f * feel.on) * dim));
        g.fillRoundedRectangle(chip, corner(10.0f));
        drawIcon(g, locked ? "lock" : feel.on > 0.5f ? "wave" : "play", chip.reduced(8.0f), feel.on > 0.5f ? dark : tint.withAlpha(dim), 1.8f, !locked && feel.on <= 0.5f);
        auto words = r.withTrimmedLeft(52.0f).withTrimmedRight(10.0f);
        if (key.isNotEmpty())
        {
            g.setColour(muted);
            g.setFont(font(11.5f, true));
            g.drawText(key, words.removeFromRight(juce::jmin(54.0f, juce::GlyphArrangement::getStringWidth(font(11.5f, true), key) + 8.0f)), juce::Justification::centredRight, true);
        }
        g.setColour(ui::text.withAlpha(dim));
        g.setFont(font(13.5f, true));
        g.drawText(getButtonText(), words, juce::Justification::centredLeft, true);
    }
    const juce::Colour tint;
    const juce::String key;
    const bool locked;
private:
    Feel feel { *this };
};

// One thing that is on or off: the whole card is the button. isOn and flip go to the control of its own page
struct Switch : juce::Button
{
    Switch(const char* i, const juce::String& title, const juce::String& w) : juce::Button(title), icon(i), what(w) {}
    void buttonStateChanged() override { feel.changed(); }
    void clicked() override { if (flip) flip(); look(); }
    void look() { if (isOn) setToggleState(isOn(), juce::dontSendNotification); }
    void paintButton(juce::Graphics& g, bool, bool) override
    {
        g.addTransform(feel.press(0.02f));
        auto r = getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(cardTop.brighter(0.05f * feel.over).interpolatedWith(cyan, 0.10f * feel.on));
        g.fillRoundedRectangle(r, corner(16.0f));
        g.setColour(juce::Colours::white.withAlpha(0.05f).interpolatedWith(cyan.withAlpha(0.7f), feel.on));
        g.drawRoundedRectangle(r, corner(16.0f), 1.2f);
        r.reduce(16.0f, 0.0f);
        const auto chip = r.removeFromLeft(40.0f).withSizeKeepingCentre(40.0f, 40.0f);
        g.setColour(cyan.withAlpha(0.14f + 0.86f * feel.on));
        g.fillRoundedRectangle(chip, corner(12.0f));
        drawIcon(g, icon, chip.reduced(10.0f), cyan.interpolatedWith(dark, feel.on));
        const auto knob = r.removeFromRight(44.0f).withSizeKeepingCentre(44.0f, 24.0f);
        g.setColour(juce::Colours::white.withAlpha(0.13f).interpolatedWith(cyan, feel.on));
        g.fillRoundedRectangle(knob, 12.0f);
        g.setColour(ui::text.interpolatedWith(dark, feel.on));
        g.fillEllipse(juce::Rectangle<float>(18.0f, 18.0f).withPosition(knob.getX() + 3.0f + 20.0f * feel.on, knob.getY() + 3.0f));
        r = r.withTrimmedLeft(14.0f).withTrimmedRight(10.0f);
        r = r.withSizeKeepingCentre(r.getWidth(), 42.0f);
        g.setColour(ui::text);
        g.setFont(font(15.0f, true));
        g.drawText(getButtonText(), r.removeFromTop(22.0f), juce::Justification::centredLeft, true);
        g.setColour(muted);
        g.setFont(font(12.5f));
        g.drawText(what, r, juce::Justification::centredLeft, true);
    }
    const char* icon;
    const juce::String what;
    std::function<bool()> isOn;
    std::function<void()> flip;
private:
    Feel feel { *this };
};

// What stands between the voice and the friends, the first thing wrong only
struct Health
{
    juce::String title, why, act;  // act: what the button says, "" without one
    bool good = false, mic = false, cable = false, phones = false;
    bool operator==(const Health& o) const { return title == o.title && why == o.why && act == o.act && good == o.good && mic == o.mic && cable == o.cable && phones == o.phones; }
};

struct HomePage : juce::Component
{
    HomePage(vx::Mixer& m, vx::Soundboard& b) : mixer(m), board(b)
    {
        addAndMakeVisible(you);
        you.addAndMakeVisible(orb);
        styleLabel(name, 26.0f, text, true, juce::Justification::centred);
        styleLabel(notes, 13.0f, muted, false, juce::Justification::centred);
        for (auto* l : { &name, &notes }) you.addAndMakeVisible(l);
        for (auto* p : { &micBtn, &testBtn }) { momentary(*p); you.addAndMakeVisible(p); }
        for (auto* p : { &act, &voices, &sounds, &start, &more }) momentary(*p);
        testBtn.setTooltip(tx("Enregistre 5 s puis te les fait réécouter dans le casque"));
        for (auto* p : { &act, &start }) p->setToggleState(true, juce::dontSendNotification);
        addChildComponent(act);
        addAndMakeVisible(voices);
        addAndMakeVisible(sounds);
        addChildComponent(start);
        addChildComponent(more);
        for (auto* id : { "normal", "grave", "demon", "chipmunk", "robot", "autotune", "uhq", "alien", "talkie", "cathedrale" })
        {
            tiles.push_back(std::make_unique<VoiceTile>(vx::characterOf(id)));
            tiles.back()->onClick = [this, i = tiles.back()->who] { if (onVoice) onVoice(i); };
            addChildComponent(*tiles.back());
        }
        for (auto& s : switches) addAndMakeVisible(s);
    }

    void setHealth(const Health& h)
    {
        if (h == health) return;
        const bool room = h.act != health.act;
        health = h;
        act.setButtonText(h.act);
        act.setVisible(h.act.isNotEmpty());
        if (room) resized();
        repaint(top);
    }

    // The voice that is on, those this account may use
    void setVoice(int now, const juce::String& called, const std::function<bool(int)>& active, const std::function<bool(int)>& allowed)
    {
        for (auto& t : tiles)
        {
            t->setToggleState(active(t->who), juce::dontSendNotification);
            if (std::exchange(t->locked, !allowed(t->who)) != t->locked) t->repaint();
        }
        orb.set(now, now != 0 || mixer.voiceOn.load());
        you.glow = juce::Colour(faces()[(size_t) now].colour);
        name.setText(called, juce::dontSendNotification);
        you.repaint();
    }

    void setSounds(std::vector<std::unique_ptr<QuickSound>> all)
    {
        quick = std::move(all);
        for (size_t i = 0; i < quick.size(); ++i)
        {
            quick[i]->onClick = [this, i] { if (onSound) onSound((int) i); };
            addChildComponent(*quick[i]);
        }
        start.setVisible(quick.empty());
        resized();
        repaint();
    }

    // 30 times a second while the page is on screen
    void refresh(bool shut)
    {
        followVoice(mixer, orb, notes, looks);
        for (size_t i = 0; i < quick.size(); ++i) quick[i]->setToggleState(board.isPlaying((int) i), juce::dontSendNotification);
        if (looks++ % 6 != 0) return;
        for (auto& s : switches) s.look();
        const auto label = shut ? tx("Rouvrir le micro") : tx("Couper le micro");
        if (micBtn.getButtonText() != label) micBtn.setButtonText(label);
        const int t = board.testStatus();
        const auto test = t == 1 ? tx("● Parle…") : t == 2 ? tx("Écoute…") : tx("Test 5 s");
        if (testBtn.getButtonText() != test) testBtn.setButtonText(test);
    }

    void paint(juce::Graphics& g) override
    {
        const juce::Colour green(0xff5ee6a8);
        const auto strip = top.toFloat();
        paintCard(g, strip);
        auto r = strip.reduced(18.0f, 0.0f);
        const auto chip = r.removeFromLeft(46.0f).withSizeKeepingCentre(46.0f, 46.0f);
        const auto ink = health.good ? green : hot;
        g.setColour(ink.withAlpha(health.good ? 1.0f : 0.18f));
        g.fillRoundedRectangle(chip, corner(14.0f));
        drawIcon(g, health.good ? "check" : "mic", chip.reduced(12.0f), health.good ? dark : hot, 2.0f);
        r.removeFromLeft(16.0f);
        if (act.isVisible()) r.setRight((float) act.getX() - 12.0f);
        for (auto [label, ok] : { std::pair<juce::String, bool> { tx("Casque"), health.phones }, { tx("Micro virtuel"), health.cable }, { tx("Micro"), health.mic } })
        {
            const auto f = font(12.5f, true);
            auto box = r.removeFromRight(juce::GlyphArrangement::getStringWidth(f, label) + 28.0f);
            g.setColour(ok ? green : hot);
            g.fillEllipse(box.removeFromLeft(8.0f).withSizeKeepingCentre(8.0f, 8.0f));
            g.setColour(muted);
            g.setFont(f);
            g.drawText(label, box.withTrimmedLeft(7.0f), juce::Justification::centredLeft, false);
        }
        r = r.withSizeKeepingCentre(r.getWidth(), 44.0f).withTrimmedRight(12.0f);
        g.setColour(text);
        g.setFont(font(17.0f, true));
        g.drawText(health.title, r.removeFromTop(24.0f), juce::Justification::centredLeft, true);
        g.setColour(muted);
        g.setFont(font(13.0f));
        g.drawText(health.why, r, juce::Justification::centredLeft, true);

        for (auto& [box, title] : { std::pair<juce::Rectangle<int>, juce::String> { voiceBox, tx("Ta voix, en un clic") }, { soundBox, tx("Tes sons") } })
        {
            paintCard(g, box.toFloat());
            g.setColour(text);
            g.setFont(font(16.0f, true));
            g.drawText(title, box.toFloat().reduced(18.0f, 0.0f).withHeight(48.0f), juce::Justification::centredLeft, true);
        }
        if (quick.empty())
        {
            g.setColour(muted);
            g.setFont(font(13.0f));
            g.drawText(tx("Un clic, et tes potes l'entendent dans le vocal."), soundBox.toFloat().withHeight(20.0f).withY((float) start.getY() - 30.0f), juce::Justification::centred, true);
        }
    }

    void resized() override
    {
        auto r = getLocalBounds();
        top = r.removeFromTop(76);
        act.setBounds(top.reduced(16, 0).removeFromRight(170).withSizeKeepingCentre(170, 42));
        r.removeFromTop(14);
        you.setBounds(r.removeFromLeft(316));
        r.removeFromLeft(14);
        voiceBox = r.removeFromTop(148);
        r.removeFromTop(14);
        auto two = r.removeFromBottom(2 * 72 + 12);
        r.removeFromBottom(14);
        soundBox = r;

        voices.setBounds(voiceBox.reduced(12, 0).withHeight(48).removeFromRight(146).withSizeKeepingCentre(146, 36));
        auto row = voiceBox.withTrimmedTop(46).reduced(14, 0).withHeight(92);
        const size_t n = juce::jmin(tiles.size(), (size_t) (row.getWidth() / 94));
        for (size_t i = 0; i < tiles.size(); ++i)
        {
            tiles[i]->setVisible(i < n);
            if (i < n) tiles[i]->setBounds(row.getX() + row.getWidth() * (int) i / (int) n, row.getY(), row.getWidth() / (int) n, 92);
        }

        sounds.setBounds(soundBox.reduced(12, 0).withHeight(48).removeFromRight(146).withSizeKeepingCentre(146, 36));
        const auto field = soundBox.withTrimmedTop(46).reduced(14, 0).withTrimmedBottom(12);
        start.setBounds(field.withSizeKeepingCentre(230, 46).translated(0, 6));
        const int cols = juce::jmax(2, field.getWidth() / 185), rows = juce::jmax(1, field.getHeight() / 56);
        const auto cell = [&](int i) { return juce::Rectangle<int>(field.getX() + field.getWidth() / cols * (i % cols), field.getY() + 56 * (i / cols), field.getWidth() / cols, 56); };
        for (int i = 0; i < (int) quick.size(); ++i)
        {
            quick[(size_t) i]->setVisible(i < cols * rows);
            quick[(size_t) i]->setBounds(cell(i));
        }
        more.setVisible(!quick.empty() && (int) quick.size() < cols * rows);
        more.setBounds(cell((int) quick.size()).reduced(1, 1));

        const int half = (two.getWidth() - 12) / 2;
        for (int i = 0; i < 4; ++i) switches[(size_t) i].setBounds(two.getX() + (half + 12) * (i % 2), two.getY() + 84 * (i / 2), half, 72);

        auto y = you.getLocalBounds().reduced(18, 16);
        auto foot = y.removeFromBottom(44);
        testBtn.setBounds(foot.removeFromRight(104));
        micBtn.setBounds(foot);
        y.removeFromBottom(10);
        notes.setBounds(y.removeFromBottom(20));
        name.setBounds(y.removeFromBottom(36));
        orb.setBounds(y);
    }

    std::function<void(int)> onVoice, onSound;
    std::vector<Hearing> ears;  // who listens now
    Pill act { {}, Pill::Look::grad }, voices { tx("Toutes les voix") }, sounds { tx("Tous les sons") }, start { tx("Commencer avec 3 sons"), Pill::Look::grad }, more { tx("+ Sons prêts") }, micBtn { {} }, testBtn { {} };
    std::array<Switch, 4> switches { { { "wave", tx("Antibruit"), tx("Clavier et ventilo, enlevés de ta voix") },
                                       { "pad", tx("Entendre les pas"), tx("Le jeu, avec les pas plus forts") },
                                       { "chat", tx("Jeu plus bas quand on parle"), tx("Il baisse dès qu'un pote parle") },
                                       { "bolt", tx("Attrape ça"), tx("Les 30 dernières secondes de Discord") } } };

private:
    struct You : Card  // lit by the colour of the voice
    {
        juce::Colour glow { 0xffc3c8d2 };
        void paint(juce::Graphics& g) override
        {
            Card::paint(g);
            const auto r = getLocalBounds().toFloat().reduced(1.0f);
            juce::Path p;
            p.addRoundedRectangle(r, corner(16.0f));
            const auto c = r.getCentre().translated(0.0f, -r.getHeight() * 0.12f);
            g.setGradientFill({ glow.withAlpha(0.20f), c.x, c.y, glow.withAlpha(0.0f), c.x, c.y + r.getHeight() * 0.62f, true });
            g.fillPath(p);
        }
    } you;
    vx::Mixer& mixer;
    vx::Soundboard& board;
    Orb orb;
    juce::Label name, notes;
    Health health;
    juce::Rectangle<int> top, voiceBox, soundBox;
    std::vector<std::unique_ptr<VoiceTile>> tiles;
    std::vector<std::unique_ptr<QuickSound>> quick;
    int looks = 0;
};
} // namespace ui
