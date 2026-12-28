#pragma once
#include "Controls.h"
#include "Dsp.h"
#include "Icons.h"
#include "Platform.h"
#include "Soundboard.h"

// The Voix page: the characters, a shape that moves with the voice, the booth where a sentence is tried with each of them, and a key for each
namespace ui
{
// How a character looks. Same order as vx::characters(): one line for each
struct Face { const char* name; int group; juce::uint32 colour; const char* svg; };
inline const std::vector<Face>& faces()
{
    static const std::vector<Face> all {
        { "Normal", 0, 0xffc3c8d2, "M12 3.5A3 3 0 0 1 15 6.5V11.5A3 3 0 0 1 9 11.5V6.5A3 3 0 0 1 12 3.5ZM5.5 11.5A6.5 6.5 0 0 0 18.5 11.5M12 18V21" },
        { "Grave", 0, 0xff6fd0ff, "M12 4.5V19M6 13L12 19L18 13" },
        { "Monstre", 1, 0xffff7f5c, "M12 4.5A7.5 7.5 0 0 1 19.5 12V17A3 3 0 0 1 16.5 20H7.5A3 3 0 0 1 4.5 17V12A7.5 7.5 0 0 1 12 4.5ZM12 8A2.6 2.6 0 1 1 12 13.2A2.6 2.6 0 1 1 12 8M8 16.5H16M10 16.5V18M14 16.5V18" },
        { "Aigu", 0, 0xff3fe0a5, "M12 19.5V5M6 11L12 5L18 11" },
        { "Chipmunk", 1, 0xfff0c27a, "M7 9L6 4.5L10 6.6A8 8 0 0 1 14 6.6L18 4.5L17 9A6.5 6.5 0 1 1 7 9ZM9.5 12V12.3M14.5 12V12.3M11 15H13M11.2 15V17.2H12.8V15" },
        { "UHQ", 0, 0xffb3a1ff, "M12 3.5L14.6 9L20.6 9.7L16.2 13.8L17.4 19.8L12 16.8L6.6 19.8L7.8 13.8L3.4 9.7L9.4 9Z" },
        { "Féminine", 0, 0xffff8fc4, "M12 4A5 5 0 0 1 17 9V14H7V9A5 5 0 0 1 12 4ZM9.5 14A2.5 2.5 0 0 0 14.5 14M4.5 20.5A7.5 5 0 0 1 19.5 20.5" },
        { "Masculine", 0, 0xff7fa8ff, "M12 4A4.5 4.5 0 1 1 12 13A4.5 4.5 0 1 1 12 4M4 20.5A8 6 0 0 1 20 20.5M9.6 10.4Q12 9 14.4 10.4" },
        { "Enfant", 0, 0xffffd45e, "M12 8A6 6 0 1 1 12 20A6 6 0 1 1 12 8M10 13.2V13.4M14 13.2V13.4M9.8 16.2Q12 18 14.2 16.2M12 8Q11 4.5 14 4" },
        { "Géant", 1, 0xff9fb58a, "M3 20L9.5 6L13 13L15.5 9L21 20Z" },
        { "Démon", 1, 0xffff4d5e, "M4 6L7.6 8.6A6.5 6.5 0 0 1 16.4 8.6L20 6L18.7 14A7 7 0 0 1 5.3 14ZM9 11.4L10.8 12.6M15 11.4L13.2 12.6M9 16L10.5 17.2L12 16L13.5 17.2L15 16" },
        { "Robot", 1, 0xff6fe3ff, "M6 8H18V19H6ZM12 8V4.5M12 4V4.1M9.3 12V13M14.7 12V13M9.5 16H14.5M3.5 12V15.5M20.5 12V15.5" },
        { "Androïde", 1, 0xff57f0c8, "M7.5 4.5H16.5L19 9V15L15 20H9L5 15V9ZM8 11H16M9.5 15H14.5M12 4.5V8" },
        { "Autotune", 1, 0xffff7ac0, "M9 17.5V5.5L19 3.5V15.5M6.5 15A2.5 2.5 0 1 1 6.5 20A2.5 2.5 0 1 1 6.5 15M16.5 13A2.5 2.5 0 1 1 16.5 18A2.5 2.5 0 1 1 16.5 13" },
        { "Chorale", 1, 0xffd8a6ff, "M12 5A3 3 0 1 1 12 11A3 3 0 1 1 12 5M5.5 8A2.3 2.3 0 1 1 5.5 12.6A2.3 2.3 0 1 1 5.5 8M18.5 8A2.3 2.3 0 1 1 18.5 12.6A2.3 2.3 0 1 1 18.5 8M6.5 19.5A5.5 5.5 0 0 1 17.5 19.5M2.5 18A3.6 3.6 0 0 1 5.5 15M21.5 18A3.6 3.6 0 0 0 18.5 15" },
        { "Chuchotement", 1, 0xffb8c4d6, "M4 12Q8 7 12 9.5Q16 7 20 12Q16 17.5 12 17.5Q8 17.5 4 12ZM4 12H20" },
        { "Talkie", 2, 0xffa8d15c, "M8 8H16V20.5H8ZM10 8V3.5M10.5 11H13.5M10.5 13.5H13.5M12 17V17.1" },
        { "Téléphone", 2, 0xff8ea6ff, "M6 4H9.5L11 8.5L8.8 10A11 11 0 0 0 14 15.2L15.5 13L20 14.5V18A2 2 0 0 1 18 20A14.5 14.5 0 0 1 4 6A2 2 0 0 1 6 4Z" },
        { "Mégaphone", 2, 0xffffa14d, "M4 10V14H7L17 19V5L7 10ZM8 14L9.5 19.5H12L10.8 15.6M20 9.5A4 4 0 0 1 20 14.5" },
        { "Cathédrale", 2, 0xffe3c9a0, "M5 20V11L12 5L19 11V20ZM10 20V16A2 2 0 0 1 14 16V20M12 2V5M10.8 3.2H13.2" },
        { "Stade", 2, 0xff5fd87f, "M12 7A9 4.5 0 1 1 12 16A9 4.5 0 1 1 12 7M12 10A4.5 1.6 0 1 1 12 13.2A4.5 1.6 0 1 1 12 10M3 11.5V15A9 4.5 0 0 0 21 15V11.5" },
        { "Sous l'eau", 2, 0xff4fb4ff, "M3 9Q5.2 6.5 7.5 9T12 9T16.5 9T21 9M3 14Q5.2 11.5 7.5 14T12 14T16.5 14T21 14M3 19Q5.2 16.5 7.5 19T12 19T16.5 19T21 19" },
        { "Alien", 1, 0xff9dff6a, "M12 3.5C17 3.5 19.5 7 19.5 10.5C19.5 15 15 20.5 12 20.5C9 20.5 4.5 15 4.5 10.5C4.5 7 7 3.5 12 3.5ZM7.5 10.5Q10.5 10.5 11 13.5Q8 13.5 7.5 10.5ZM16.5 10.5Q13.5 10.5 13 13.5Q16 13.5 16.5 10.5Z" },
        { "Fantôme", 1, 0xffe8ecff, "M5 11A7 7 0 0 1 19 11V20L16.7 18L14.3 20L12 18L9.7 20L7.3 18L5 20ZM9.5 10.5V11.5M14.5 10.5V11.5" } };
    return all;
}

inline void drawFace(juce::Graphics& g, int who, juce::Rectangle<float> box, juce::Colour c, float stroke = 1.8f)
{
    static std::vector<juce::Path> paths;
    if (paths.empty()) for (auto& f : faces()) paths.push_back(juce::Drawable::parseSVGPath(f.svg));
    const float k = juce::jmin(box.getWidth(), box.getHeight()) / 24.0f;
    g.setColour(c);
    g.strokePath(paths[(size_t) who], juce::PathStrokeType(stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                 juce::AffineTransform::scale(k).translated(box.getCentreX() - 12.0f * k, box.getCentreY() - 12.0f * k));
}

// A character of the list: its picture over its name, its key in the corner
struct VoiceTile : juce::Button
{
    explicit VoiceTile(int i) : juce::Button(tx(faces()[(size_t) i].name)), who(i), colour(faces()[(size_t) i].colour) {}
    void buttonStateChanged() override { feel.changed(); }
    void paintButton(juce::Graphics& g, bool, bool) override
    {
        g.addTransform(feel.press());
        const auto r = getLocalBounds().toFloat().reduced(4.0f);
        const float dim = locked ? 0.5f : 1.0f;
        g.setColour(cardTop.brighter(0.05f + 0.06f * feel.over).interpolatedWith(colour, feel.on));
        g.fillRoundedRectangle(r, 14.0f);
        if (heard)
        {
            g.setColour(colour);
            g.drawRoundedRectangle(r.reduced(1.0f), 13.0f, 2.0f);
        }
        const auto ink = colour.withAlpha(dim).interpolatedWith(dark, feel.on);
        drawFace(g, who, r.withTrimmedBottom(26.0f).withSizeKeepingCentre(28.0f, 28.0f).translated(0.0f, 1.0f - 3.0f * feel.over), ink);
        g.setColour(ui::text.withAlpha(dim).interpolatedWith(dark, feel.on));
        g.setFont(font(12.5f, true));
        g.drawText(getButtonText(), r.withTrimmedTop(r.getHeight() - 30.0f), juce::Justification::centredTop, false);
        if (locked) drawIcon(g, "lock", { r.getRight() - 22.0f, r.getY() + 8.0f, 14.0f, 14.0f }, ui::muted, 1.6f);
        else if (key.isNotEmpty())
        {
            g.setColour(ui::text.withAlpha(0.6f).interpolatedWith(dark, feel.on));
            g.setFont(font(10.5f, true));
            g.drawText(key, r.reduced(9.0f, 7.0f), juce::Justification::topRight, true);
        }
    }
    const int who;
    const juce::Colour colour;
    juce::String key;
    bool locked = false, heard = false;  // heard: the booth is playing it
private:
    Feel feel { *this };
};

// The voice as a living shape. Nothing is drawn again while nobody talks
struct Orb : juce::Component
{
    Orb() { setInterceptsMouseClicks(false, false); }

    void set(int character, bool voiceOn)
    {
        if (character == who && voiceOn == on) return;
        who = character;
        on = voiceOn;
        if (!still && isShowing()) { pop = 1.0f; move.start(); }
        repaint();
    }

    void hear(float peak, float hz)
    {
        const float loud = juce::jlimit(0.0f, 1.0f, std::sqrt(peak) * 1.15f);
        target = juce::jmax(target, loud < 0.09f ? 0.0f : loud);
        if (hz > 0.0f) note = juce::jlimit(0.0f, 1.0f, (std::log2(hz) - 5.8f) / 3.2f);  // 55 to 500 Hz
        if (target > 0.0f && !still) move.start();
    }

    void paint(juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        const auto c = r.getCentre();
        const float R = juce::jmin(r.getWidth(), r.getHeight()) * 0.5f;
        const auto col = on ? juce::Colour(faces()[(size_t) who].colour) : muted;
        for (int layer = 2; layer >= 0; --layer)
        {
            const float base = R * (0.50f + 0.07f * (float) layer + shown * (0.10f + 0.08f * (float) layer) + 0.05f * pop);
            const float bump = R * shown * (0.05f + 0.035f * (float) layer);
            const float petals = 3.0f + std::floor(note * 5.0f);  // a higher voice has more of them
            juce::Path p;
            for (int i = 0; i < 96; ++i)
            {
                const float a = (float) i / 96.0f * juce::MathConstants<float>::twoPi;
                const float d = base + bump * (std::sin(petals * a + phase * 2.1f + (float) layer) + 0.6f * std::sin((petals + 2.0f) * a - phase * 3.3f + (float) layer * 2.0f));
                const juce::Point<float> at(c.x + std::cos(a) * d, c.y + std::sin(a) * d);
                i == 0 ? p.startNewSubPath(at) : p.lineTo(at);
            }
            p.closeSubPath();
            if (layer == 0) g.setGradientFill({ col.brighter(0.25f), c.x - R * 0.3f, c.y - R * 0.4f, col.darker(0.35f), c.x + R * 0.4f, c.y + R * 0.5f, false });
            else g.setColour(col.withAlpha(layer == 1 ? 0.20f : 0.09f));
            g.fillPath(p);
        }
        const float s = R * (0.52f + 0.10f * shown + 0.12f * pop);
        drawFace(g, who, { c.x - s * 0.5f, c.y - s * 0.5f, s, s }, dark, 3.2f);
    }

private:
    bool step(float seconds)
    {
        shown += (target - shown) * towards(seconds, target > shown ? 0.03f : 0.14f);
        target *= std::exp(-seconds / 0.10f);
        pop *= std::exp(-seconds / 0.12f);
        phase += seconds * (0.8f + 2.6f * shown + note);
        const bool more = shown > 0.01f || target > 0.01f || pop > 0.01f;
        if (!more) shown = target = pop = 0.0f;
        repaint();
        return more;
    }
    int who = 0;
    bool on = false;
    float target = 0.0f, shown = 0.0f, phase = 0.0f, note = 0.3f, pop = 0.0f;
    Motion move { *this, [this](float s) { return step(s); }, true };
};

// The shape and the note under it follow the louder of the two inputs. looks: how many times it was asked
inline void followVoice(vx::Mixer& mixer, Orb& orb, juce::Label& notes, int looks)
{
    auto& a = mixer.strips[0];
    auto& b = mixer.strips[1];
    const float pa = a.seen.exchange(0.0f), pb = b.seen.exchange(0.0f);
    const auto& s = pb > pa ? b : a;
    const float in = s.hzIn.load(), out = s.hzOut.load();
    orb.hear(juce::jmax(pa, pb), out);
    if (in > 0.0f && looks % 4 == 0)  // the numbers eight times a second: faster is unreadable
        notes.setText(std::abs(out - in) < 2.0f ? juce::String(juce::roundToInt(in)) + " Hz"
                                                : juce::String(juce::roundToInt(in)) + tx(" Hz  →  ") + juce::String(juce::roundToInt(out)) + " Hz",
                      juce::dontSendNotification);
}

struct VoicePage : juce::Component
{
    static constexpr int kFree = 1;  // "Grave", the only character of the free version
    static constexpr double kSentence = 4.0;

    VoicePage(vx::Mixer& m, vx::Soundboard& b, vx::Take& t, vx::WordEar& e, vx::SongEar& s, juce::PropertiesFile& p, std::function<double()> rateFn)
        : mixer(m), board(b), take(t), ear(e), song(s), props(p), rate(std::move(rateFn)),
          pitch(tx("Hauteur"), -12.0, 12.0, 1.0, 0.0, inSemitones, 72), timbre(tx("Timbre"), -12.0, 12.0, 0.5, 0.0, inSemitones, 72)
    {
        addAndMakeVisible(you);
        head.init(you, tx("Ta voix"));
        head.onToggle = [this](bool) { sync(); };
        head.bind(m.voiceOn);
        you.addAndMakeVisible(orb);
        styleLabel(name, 24.0f, text, true, juce::Justification::centred);
        styleLabel(notes, 13.0f, muted, false, juce::Justification::centred);
        you.addAndMakeVisible(name);
        you.addAndMakeVisible(notes);
        pitch.bind(&m.voiceSemis);
        timbre.bind(&m.voiceTimbre);
        pitch.slider.setTooltip(tx("Plus grave ou plus aigu, sans changer la taille de la voix"));
        timbre.slider.setTooltip(tx("La taille de la bouche et de la gorge : à gauche un géant, à droite un lutin"));
        for (auto* k : { &pitch, &timbre })
        {
            k->onChange = [this](double) { if (!syncing) { switchOn(); sync(); } };
            you.addAndMakeVisible(k);
        }
        momentary(scaleBtn);
        scaleBtn.setTooltip(tx("Les notes sur lesquelles ta voix se pose. En auto, elles viennent de la musique qui passe sur ton PC"));
        scaleBtn.onClick = [this] { scales(); };
        you.addChildComponent(scaleBtn);
        scale = juce::jlimit(-1, 11, props.getIntValue("voiceScale", -1));
        momentary(keyBtn);
        keyBtn.setTooltip(tx("La touche qui met et enlève cette voix, même en jeu (Échap = retirer la touche)"));
        keyBtn.onClick = [this] { capture(!capturing); };
        you.addAndMakeVisible(keyBtn);
        momentary(wordBtn);
        wordBtn.setTooltip(tx("Dis un mot, et cette voix se met. Redis-le, elle s'enlève"));
        wordBtn.onClick = [this] { if (onMagic) onMagic(wordOf(shownVoice()), tx(faces()[(size_t) shownVoice()].name)); };
        you.addAndMakeVisible(wordBtn);
        styleLabel(free, 12.5f, juce::Colour(0xffffb545), true, juce::Justification::centred);
        free.setMinimumHorizontalScale(0.8f);
        you.addChildComponent(free);

        for (auto* b2 : { &talk, &again, &use, &keep, &leave }) { momentary(*b2); addChildComponent(b2); }
        for (auto* b2 : { &talk, &use }) b2->setToggleState(true, juce::dontSendNotification);
        talk.onClick = [this] { record(); };
        again.onClick = [this] { record(); };
        leave.onClick = [this] { closeBooth(); };
        use.onClick = [this] { const int w = listening; closeBooth(); if (w >= 0) choose(w); };
        keep.setTooltip(tx("Ta phrase avec cette voix devient un son de ta soundboard"));
        keep.onClick = [this] { if (said != nullptr && onKeep) onKeep(said, tx(faces()[(size_t) listening].name)); };

        const auto& all = vx::characters();
        jassert(all.size() == faces().size());
        held.assign(all.size(), true);
        for (int i = 0; i < (int) all.size(); ++i)
        {
            tiles.push_back(std::make_unique<VoiceTile>(i));
            tiles.back()->onClick = [this, i] { booth == Booth::ready ? listen(i) : choose(i); };
            grid.addAndMakeVisible(*tiles.back());
            keys.push_back(props.getIntValue(keyName(i), 0));
        }
        tiles[(size_t) vx::characterOf("uhq")]->setTooltip(tx("Voix saturée façon micro UHQ, tous les bruits autour coupés"));
        for (auto* id : { "autotune", "chorale" }) tiles[(size_t) vx::characterOf(id)]->setTooltip(tx("Lance une musique et chante : ta voix se pose sur ses notes"));
        view.setViewedComponent(&grid, false);
        view.setScrollBarsShown(true, false);
        view.setScrollBarThickness(8);
        addAndMakeVisible(view);
        setWantsKeyboardFocus(true);
        showBooth();
        showKeys();
        sync();
    }

    int current() const { return juce::jlimit(0, (int) faces().size() - 1, (int) mixer.voiceKind.load()); }
    bool active(int i) const { return i == 0 ? !mixer.voiceOn.load() || (current() == 0 && !moved()) : mixer.voiceOn.load() && current() == i; }
    bool allowed(int i) const { return premium || i == 0 || i == kFree || (booster && i == vx::characterOf("uhq")); }

    // One of them, from here, its key, or the tray. "Normal" switches the changer off
    void choose(int i)
    {
        if (!allowed(i))
        {
            if (onLocked) onLocked(booster ? tx("Cette voix est réservée au Premium. En Booster : voix Grave et UHQ.")
                                           : tx("Cette voix est réservée au Premium. En gratuit : voix Grave."));
            return;
        }
        const auto& c = vx::characters()[(size_t) i];
        mixer.voiceKind.store((float) i);
        mixer.voiceSemis.store(c.semis);
        mixer.voiceTimbre.store(c.timbre);
        mixer.uhq.store(i == vx::characterOf("uhq"));
        mixer.voiceOn.store(i != 0);
        sync();
    }

    void sync()
    {
        const juce::ScopedValueSetter<bool> guard(syncing, true);
        pitch.bind(&mixer.voiceSemis);
        timbre.bind(&mixer.voiceTimbre);
        head.set(mixer.voiceOn.load());
        const int now = mixer.voiceOn.load() ? current() : 0;
        for (auto& t : tiles)
        {
            t->setToggleState(booth != Booth::ready && active(t->who), juce::dontSendNotification);
            t->locked = !allowed(t->who);
            t->heard = booth == Booth::ready && listening == t->who;
            t->repaint();
        }
        orb.set(now, mixer.voiceOn.load());
        name.setText(now == 0 && mixer.voiceOn.load() && moved() ? tx("Ta voix à toi") : tx(faces()[(size_t) now].name), juce::dontSendNotification);
        notes.setText(tx("Parle : la forme suit ta voix"), juce::dontSendNotification);
        if (scaleBtn.isVisible() != sings()) { scaleBtn.setVisible(sings()); resized(); }
        tune();
        capture(false);
        if (onChange) onChange();
    }
    juce::String shownName() const { return name.getText(); }
    int shownVoice() const { return mixer.voiceOn.load() ? current() : 0; }

    // The scale of the Autotune and the Choir: the one chosen, else the one of the music that plays (five times a second)
    void tune()
    {
        const bool follows = scale < 0 && sings();
        song.follow(follows);
        const int key = scale < 0 ? song.key.key() : scale;
        if (key >= 0)  // not found yet: the last one stays
        {
            mixer.voiceKey.store((float) key);
            mixer.voiceOff.store(scale < 0 ? song.key.off() : 0.0f);
        }
        if (!scaleBtn.isVisible()) return;
        scaleBtn.setButtonText(scale >= 0 ? tx("Gamme : ") + scaleName(scale, false) : song.refused() ? tx("Gamme : à choisir")
            : tx("Gamme auto : ") + (key >= 0 ? scaleName(key, song.key.isMinor()) : song.key.hears() ? tx("j'écoute…") : tx("lance ta musique")));
    }

    // Free and Booster: the knobs are locked (the caller already clamped the stored values)
    void setPremium(bool p, bool b = false)
    {
        premium = p;
        booster = b && !p;
        free.setText(booster ? tx("Booster : voix Grave et UHQ") : tx("Version gratuite : voix Grave"), juce::dontSendNotification);
        for (auto* k : { &pitch, &timbre }) { k->setEnabled(p); k->setAlpha(p ? 1.0f : 0.45f); }
        free.setVisible(!p);
        sync();
    }

    // 30 times a second while the page is on screen
    void refresh()
    {
        followVoice(mixer, orb, notes, ++shownFor);
        if (booth == Booth::recording)
        {
            if (take.done()) render(0);
            else repaint(strip);
        }
        if (booth == Booth::ready && playing && !board.isPassing()) { playing = false; repaint(strip); }
        if (booth == Booth::ready && playing) repaint(strip);
    }

    // Its key or its word: puts a voice on, or takes it off when it is already on
    void flip(int i)
    {
        if (!allowed(i)) return;
        const bool off = active(i);
        choose(off ? 0 : i);
        board.blip(!off);
    }
    static juce::String wordOf(int i) { return "voix/" + juce::String(vx::characters()[(size_t) i].id); }

    // The keys, focused or not (30 times a second)
    void pollKeys(bool typing)
    {
        for (size_t i = 0; i < keys.size(); ++i)
        {
            if (keys[i] <= 0 || capturing) continue;
            const bool down = vx::keyDown(keys[i]);
            if (down && !held[i] && !typing) flip((int) i);
            held[i] = down;
        }
    }
    bool isBound(int code) const { return code > 0 && std::find(keys.begin(), keys.end(), code) != keys.end(); }

    bool keyPressed(const juce::KeyPress& k) override
    {
        if (!capturing) return false;
        const auto i = (size_t) shownVoice();
        const int code = k == juce::KeyPress::escapeKey ? 0 : k.getKeyCode();
        if (code > 0 && taken && taken(code)) { keyBtn.setButtonText(tx("Déjà prise : une autre ?")); return true; }
        for (size_t j = 0; j < keys.size(); ++j) if (code > 0 && keys[j] == code && j != i) { keys[j] = 0; props.removeValue(keyName((int) j)); }
        keys[i] = code;
        held[i] = true;
        if (code > 0) props.setValue(keyName((int) i), code); else props.removeValue(keyName((int) i));
        props.saveIfNeeded();
        capture(false);
        showKeys();
        return true;
    }

    void paint(juce::Graphics& g) override
    {
        paintCard(g, strip.toFloat());
        auto r = strip.toFloat().reduced(18.0f, 0.0f);
        const auto chip = r.removeFromLeft(44.0f).withSizeKeepingCentre(44.0f, 44.0f);
        g.setColour(cyan.withAlpha(0.14f));
        g.fillRoundedRectangle(chip, 13.0f);
        drawIcon(g, booth == Booth::closed ? "mic" : "head", chip.reduced(11.0f), cyan);
        r.removeFromLeft(14.0f);
        r.setRight((float) buttonsFrom - 10.0f);
        if (booth == Booth::closed)
        {
            g.setColour(text);
            g.setFont(font(16.0f, true));
            g.drawText(tx("Cabine d'essai"), r.withTrimmedBottom(r.getHeight() * 0.5f - 1.0f), juce::Justification::bottomLeft);
            g.setColour(problem.isEmpty() ? muted : hot);
            g.setFont(font(13.0f));
            g.drawText(problem.isEmpty() ? tx("Dis une phrase, puis écoute-toi avec chaque voix. Toi seul l'entends.") : problem, r.withTrimmedTop(r.getHeight() * 0.5f + 3.0f), juce::Justification::topLeft);
            return;
        }
        const bool rec = booth == Booth::recording;
        g.setColour(rec ? hot : muted);
        g.setFont(font(13.0f, true));
        g.drawText(rec ? tx("Parle !") : playing ? tx("Avec la voix ") + tx(faces()[(size_t) listening].name) : tx("Clique sur une voix pour t'entendre avec"),
                   r.removeFromTop(r.getHeight() * 0.42f), juce::Justification::bottomLeft);
        const auto w = r.reduced(0.0f, 6.0f);
        const int bars = juce::jmax(1, (int) (w.getWidth() / 5.0f));
        const float at = rec ? take.progress() : playing ? (float) ((juce::Time::getMillisecondCounterHiRes() - playedAt) / 1000.0 / kSentence) : 1.0f;
        const auto col = rec ? hot : juce::Colour(faces()[(size_t) juce::jmax(0, listening)].colour);
        for (int i = 0; i < bars; ++i)
        {
            const float x = (float) i / (float) bars, h = juce::jmax(2.0f, w.getHeight() * juce::jmin(1.0f, take.loudness(x, 1.0f / (float) bars) * 1.6f));
            g.setColour(x <= at ? col : juce::Colours::white.withAlpha(0.16f));
            g.fillRoundedRectangle(w.getX() + (float) i * 5.0f, w.getCentreY() - h * 0.5f, 3.0f, h, 1.5f);
        }
    }

    void resized() override
    {
        auto r = getLocalBounds();
        you.setBounds(r.removeFromLeft(316));
        r.removeFromLeft(16);
        strip = r.removeFromTop(78);
        r.removeFromTop(8);
        view.setBounds(r);
        layoutBooth();
        layoutTiles();

        auto y = you.getLocalBounds().reduced(20, 18);
        head.layout(y.removeFromTop(34));
        free.setBounds(y.removeFromBottom(18));
        y.removeFromBottom(4);
        auto two = y.removeFromBottom(40);
        wordBtn.setBounds(two.removeFromRight(two.getWidth() / 2));
        keyBtn.setBounds(two);
        y.removeFromBottom(8);
        auto k = y.removeFromBottom(112);
        pitch.setBounds(k.removeFromLeft(k.getWidth() / 2));
        timbre.setBounds(k);
        y.removeFromBottom(10);
        if (scaleBtn.isVisible()) { scaleBtn.setBounds(y.removeFromBottom(38)); y.removeFromBottom(4); }
        notes.setBounds(y.removeFromBottom(20));
        name.setBounds(y.removeFromBottom(32));
        orb.setBounds(y);
    }

    void visibilityChanged() override { if (!isVisible()) { closeBooth(); capture(false); } }

    std::vector<std::unique_ptr<VoiceTile>> tiles;
    std::function<void(const juce::String&)> onLocked;
    std::function<void(std::shared_ptr<vx::Clip>, const juce::String&)> onKeep;
    std::function<void(const juce::String&, const juce::String&)> onMagic;  // teach a word that puts this voice on
    std::function<void()> onChange;  // another voice, or this account may use others
    std::function<bool(int)> taken;  // the key already does something else
    bool capturing = false;

private:
    enum class Booth { closed, recording, ready };

    static juce::String inSemitones(double v)
    {
        const auto n = juce::String(v, v == std::round(v) ? 0 : 1);
        return v == 0.0 ? juce::String("0") : comma((v > 0 ? "+" : "") + n);
    }
    bool sings() const { return mixer.voiceOn.load() && vx::characters()[(size_t) current()].sing == vx::Sing::tune; }
    static const char* scaleNames(int i)
    {
        static const char* all[] { "Do majeur · La mineur", "Ré bémol majeur · Si bémol mineur", "Ré majeur · Si mineur", "Mi bémol majeur · Do mineur", "Mi majeur · Do dièse mineur", "Fa majeur · Ré mineur",
                                   "Fa dièse majeur · Ré dièse mineur", "Sol majeur · Mi mineur", "La bémol majeur · Fa mineur", "La majeur · Fa dièse mineur", "Si bémol majeur · Sol mineur", "Si majeur · Sol dièse mineur" };
        return all[i];
    }
    static juce::String scaleName(int i, bool isMinor)
    {
        const auto both = tx(scaleNames(i)), cut = juce::String::fromUTF8(" · ");
        return isMinor ? both.fromFirstOccurrenceOf(cut, false, false) : both.upToFirstOccurrenceOf(cut, false, false);
    }
    void scales()
    {
        juce::PopupMenu m;
        m.addItem(1, tx("Automatique : celle de la musique"), true, scale < 0);
        m.addSeparator();
        for (int i = 0; i < 12; ++i) m.addItem(i + 2, tx(scaleNames(i)), true, scale == i);
        juce::Component::SafePointer<VoicePage> self(this);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(scaleBtn).withStandardItemHeight(30), [self](int r)
        {
            if (self == nullptr || r < 1) return;
            self->scale = r - 2;
            self->props.setValue("voiceScale", self->scale);
            self->tune();
        });
    }
    juce::String keyName(int i) const { return "voiceKey/" + juce::String(vx::characters()[(size_t) i].id); }
    bool moved() const { return mixer.voiceSemis.load() != 0.0f || mixer.voiceTimbre.load() != 0.0f; }
    void switchOn() { if (moved()) mixer.voiceOn.store(true); }

    void capture(bool on)
    {
        capturing = on;
        const int code = keys.empty() ? 0 : keys[(size_t) shownVoice()];
        keyBtn.setButtonText(on ? tx("Appuie…") : code > 0 ? tx("Touche : ") + juce::KeyPress(code).getTextDescription().toUpperCase() : tx("+ Touche"));
        const bool word = ear.has(wordOf(shownVoice()));
        wordBtn.setButtonText(word ? tx("Mot magique") : tx("+ Mot magique"));
        wordBtn.setToggleState(word, juce::dontSendNotification);
        if (on) grabKeyboardFocus();
    }
    void showKeys()
    {
        for (auto& t : tiles)
        {
            const int code = keys[(size_t) t->who];
            t->key = code > 0 ? juce::KeyPress(code).getTextDescription().toUpperCase() : juce::String();
            t->repaint();
        }
    }

    // ---------------------------------------------------------------- The booth
    void record()
    {
        board.play(nullptr, true);
        problem = {};
        listening = -1;
        said = nullptr;
        take.start(rate(), kSentence);
        booth = Booth::recording;
        showBooth();
        sync();
    }
    void closeBooth()
    {
        if (booth == Booth::closed) return;
        take.stop();
        board.play(nullptr, true);
        booth = Booth::closed;
        listening = -1;
        said = nullptr;
        playing = false;
        showBooth();
        sync();
    }
    void render(int i)  // the sentence is in: hear it as it is first
    {
        if (take.loudest() < 0.01f)
        {
            closeBooth();
            problem = tx("Je n'ai rien entendu : ton micro est coupé ou éteint. Regarde l'onglet Sortie.");
            repaint(strip);
            return;
        }
        booth = Booth::ready;
        showBooth();
        listen(i);
    }

    // Through the same chain as the live voice, on another thread
    void listen(int i)
    {
        listening = i;
        sync();
        auto s = std::make_shared<vx::Strip>();
        s->like(mixer.strips[take.channel()]);
        s->mute = false;
        const auto& c = vx::characters()[(size_t) i];
        s->voiceKind = (float) i;
        s->voiceSemis = c.semis;
        s->voiceTimbre = c.timbre;
        s->voiceOn = i != 0;
        s->uhq = i == vx::characterOf("uhq");
        juce::Component::SafePointer<VoicePage> self(this);
        juce::Thread::launch([self, s, i, x = take.voice(), fs = take.rate()]
        {
            auto clip = vx::through(*s, x, fs, i == 0 ? 0.2 : 1.2);
            juce::MessageManager::callAsync([self, clip, i]
            {
                if (self == nullptr || self->booth != Booth::ready || self->listening != i) return;
                self->said = clip;
                self->playing = true;
                self->playedAt = juce::Time::getMillisecondCounterHiRes();
                self->board.play(clip, true);
                self->showBooth();
            });
        });
    }

    void showBooth()
    {
        const bool ready = booth == Booth::ready;
        talk.setVisible(booth == Booth::closed);
        again.setVisible(ready);
        leave.setVisible(booth != Booth::closed);
        use.setVisible(ready && listening > 0);
        keep.setVisible(ready && listening >= 0);
        layoutBooth();
        repaint();
    }
    void layoutBooth()
    {
        auto r = strip.reduced(16, 0).withSizeKeepingCentre(strip.getWidth() - 32, 42);
        for (auto [b, w] : { std::pair<Pill*, int> { &leave, 42 }, { &talk, 170 }, { &use, 158 }, { &keep, 150 }, { &again, 96 } })
            if (b->isVisible()) { b->setBounds(r.removeFromRight(w)); r.removeFromRight(4); }
        buttonsFrom = r.getRight();
    }

    void layoutTiles()
    {
        static const char* titles[] { "NATURELLES", "PERSONNAGES", "LIEUX ET OBJETS" };
        const int w = juce::jmax(300, view.getWidth() - 10), cols = juce::jmax(3, w / 98), tw = w / cols, th = 88;
        int y = 0;
        for (int group = 0; group < 3; ++group)
        {
            auto& l = headings[group];
            if (l.getParentComponent() == nullptr)
            {
                styleLabel(l, 11.5f, muted, true);
                l.setText(tx(titles[group]), juce::dontSendNotification);
                grid.addAndMakeVisible(l);
            }
            l.setBounds(4, y, w, 26);
            y += 26;
            int n = 0;
            for (auto& t : tiles)
                if (faces()[(size_t) t->who].group == group) { t->setBounds(n % cols * tw, y + n / cols * th, tw, th); ++n; }
            y += (n + cols - 1) / cols * th + 4;
        }
        grid.setSize(w, y);
    }

    vx::Mixer& mixer;
    vx::Soundboard& board;
    vx::Take& take;
    vx::WordEar& ear;
    vx::SongEar& song;
    juce::PropertiesFile& props;
    std::function<double()> rate;
    Card you;
    PowerHead head;
    Orb orb;
    Knob pitch, timbre;
    juce::Label name, notes, free, headings[3];
    Pill keyBtn { {} }, wordBtn { {} }, scaleBtn { {} }, talk { tx("Enregistrer 4 s"), Pill::Look::grad }, again { tx("Refaire") }, use { tx("Prendre cette voix"), Pill::Look::grad },
        keep { tx("+ Soundboard") }, leave { juce::String::fromUTF8("✕") };
    juce::Rectangle<int> strip;
    int buttonsFrom = 0;
    Scroller view;
    juce::Component grid;
    std::vector<int> keys;
    std::vector<bool> held;
    Booth booth = Booth::closed;
    int listening = -1, shownFor = 0, scale = -1;  // scale: -1 follows the music
    bool playing = false, premium = true, booster = false, syncing = false;
    double playedAt = 0.0;
    juce::String problem;
    std::shared_ptr<vx::Clip> said;
};

} // namespace ui
