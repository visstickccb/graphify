#pragma once
#include "Controls.h"
#include "GameSound.h"
#include "Icons.h"
#include "Soundboard.h"

// The Égaliseur page: the big equalizer (vx::Boost) of what the PC plays and the one of the microphone, each with its own switch and key.
// Under them, the settings of the one that is picked: its level, its 13 sliders, the ready-made and saved ones
namespace ui
{
// One of the two sounds: a click shows its settings, the switch turns it on and off
struct SoundTile : juce::Button
{
    SoundTile(const char* i, const juce::String& t, const juce::String& s) : juce::Button(t), icon(i), sub(s)
    {
        momentary(power);
        addAndMakeVisible(power);
    }
    void show(bool picked, bool on)
    {
        setToggleState(picked, juce::dontSendNotification);
        power.setToggleState(on, juce::dontSendNotification);
        power.setButtonText(on ? tx("Activé") : tx("Désactivé"));
        repaint();
    }
    void resized() override { power.setBounds(getLocalBounds().removeFromRight(130).withSizeKeepingCentre(108, 36)); }
    void paintButton(juce::Graphics& g, bool over, bool) override
    {
        auto r = getLocalBounds().toFloat().reduced(1.0f);
        const bool picked = getToggleState();
        g.setColour(picked ? cyan.withAlpha(0.12f) : juce::Colours::white.withAlpha(over ? 0.07f : 0.04f));
        g.fillRoundedRectangle(r, 14.0f);
        g.setColour(picked ? cyan.withAlpha(0.8f) : juce::Colours::white.withAlpha(0.08f));
        g.drawRoundedRectangle(r, 14.0f, picked ? 1.6f : 1.0f);
        drawIcon(g, icon, r.removeFromLeft(58.0f).withSizeKeepingCentre(24.0f, 24.0f), picked ? cyan : muted);
        r.removeFromRight(130.0f);
        r = r.withSizeKeepingCentre(r.getWidth(), 38.0f);
        g.setColour(ui::text);
        g.setFont(font(15.0f, true));
        g.drawText(getName(), r.removeFromTop(20.0f), juce::Justification::centredLeft, true);
        g.setColour(muted);
        g.setFont(font(12.5f));
        g.drawText(sub, r, juce::Justification::centredLeft, true);
    }

    const char* icon;
    juce::String sub;
    Pill power { {}, Pill::Look::grad };
};

// How loud it is before the cut, from -42 to +18 dB: past the mark, it saturates
struct BoostGauge : juce::Component
{
    void set(float peak, bool isOn, bool isSafe, bool isFlat)
    {
        const float level = juce::jmax(juce::jlimit(0.0f, 1.0f, (juce::Decibels::gainToDecibels(peak, -90.0f) + 42.0f) / 60.0f), fill - 0.03f);
        over = level > kFull ? 20 : juce::jmax(0, over - 1);  // the word stays long enough to be read
        const auto now = !isOn ? tx("Éteint") : isFlat ? tx("Choisis un réglage en haut") : over == 0 ? tx("Propre") : isSafe ? tx("Retenu, rien ne sature") : tx("Ça sature");
        if (level == fill && now == word) return;
        fill = level;
        word = now;
        bad = isOn && !isFlat && over > 0 && !isSafe;
        repaint();
    }
    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour(bad ? hot : muted);
        g.setFont(font(13.0f, true));
        g.drawText(word, r.removeFromRight(190.0f), juce::Justification::centredRight, true);
        r.removeFromRight(6.0f);
        const auto bar = r.withSizeKeepingCentre(r.getWidth(), 8.0f);
        g.setColour(juce::Colours::white.withAlpha(0.08f));
        g.fillRoundedRectangle(bar, 4.0f);
        const float mark = bar.getX() + bar.getWidth() * kFull;
        if (fill > 0.0f)
        {
            const auto lit = bar.withWidth(bar.getWidth() * fill);
            const juce::Graphics::ScopedSaveState keep(g);
            juce::Path shape;
            shape.addRoundedRectangle(bar, 4.0f);
            g.reduceClipRegion(shape);
            g.setColour(cyan);
            g.fillRect(lit);
            g.setColour(hot);
            g.fillRect(lit.withLeft(juce::jmin(mark, lit.getRight())));
        }
        g.setColour(ui::text.withAlpha(0.7f));
        g.fillRect(mark - 1.0f, bar.getY() - 4.0f, 2.0f, bar.getHeight() + 8.0f);
    }

private:
    static constexpr float kFull = 0.7f;
    float fill = 0.0f;
    int over = 0;
    bool bad = false;
    juce::String word;
};

struct EqPage : juce::Component
{
    static constexpr size_t kMost = 12;  // saved settings

    EqPage(vx::Mixer& m, GameSound& sound, vx::Soundboard& b, juce::PropertiesFile& p) : mixer(m), game(sound), board(b), props(p), desk(*this)
    {
        ready = { { "FFFF", 12.8f, false, { 25.4f, 17.4f, 13.7f, 4.5f, -0.6f, -2.1f, -3.6f, -3.6f, -0.6f, 4.9f, 12.2f, 17.8f, 26.7f } },
                  GameSound::bassBoost(),
                  { "Basses à fond", 10.0f, false, { 6, 12, 18, 18, 12, 3, -4, -6, -4, 0, 2, 0, 0 } } };
        const auto kept = juce::JSON::parse(props.getValue("boostSets"));  // on its own line: the list below lives in it
        if (auto* a = kept.getArray())
            for (auto& v : *a) if (saved.size() < kMost) saved.emplace_back(v);

        for (auto& side : sides)
        {
            side.tile.onClick = [this, &side] { pick(side); };
            side.tile.power.onClick = [this, &side] { pick(side); turn(side, !side.boost.on.load()); };
            side.key = props.getIntValue(side.keeps, 0);
            addAndMakeVisible(side.tile);
        }
        addAndMakeVisible(desk);
        styleLabel(title, 13.0f, ui::text, true);
        title.setText(tx("Égaliseur 13 bandes").toUpperCase(), juce::dontSendNotification);
        desk.addAndMakeVisible(title);
        for (auto* c : { &keyBtn, &flat, &act }) { momentary(*c); desk.addAndMakeVisible(*c); }
        flat.setTooltip(tx("Tout remettre à zéro"));
        flat.onClick = [this] { put(BoostSet()); };
        keyBtn.setTooltip(tx("La touche qui allume et éteint l'égaliseur, même en jeu (Échap = retirer la touche)"));
        keyBtn.onClick = [this] { capture(!capturing); };
        safe.setTooltip(tx("Ce qui dépasse est retenu au lieu de grésiller. Coupé, c'est le gros son saturé"));
        safe.onClick = [this] { now->boost.safe.store(safe.getToggleState()); sync(); };
        desk.addAndMakeVisible(safe);
        inGame.setTooltip(tx("S'allume quand un jeu ou une vidéo prend tout l'écran, et se coupe sur le bureau : ta musique garde son vrai son"));
        inGame.onClick = [this] { game.inGame = inGame.getToggleState(); sync(); };
        desk.addAndMakeVisible(inGame);
        desk.addAndMakeVisible(gauge);
        styleLabel(tip, 12.5f, muted);
        desk.addAndMakeVisible(tip);
        styleLabel(notice, 13.0f, ui::text);
        desk.addAndMakeVisible(notice);
        act.onClick = [this] { fix(); };

        styleLabel(level.top, 12.0f, muted, true, juce::Justification::centred);
        level.top.setText(tx("Volume"), juce::dontSendNotification);
        level.init(desk, [this](double v) { now->boost.pre.store(BoostSet::decibels(v)); sync(); });
        for (size_t i = 0; i < vx::kBoost; ++i)
        {
            auto& c = bands[i];
            number(c.top, muted, [this, i](double v) { now->boost.hz[i].store(BoostSet::hertz(v)); });
            number(c.q, muted, [this, i](double v) { now->boost.q[i].store(BoostSet::width(v)); });
            c.q.setTooltip(tx("Largeur : petit = large, grand = étroit"));
            c.init(desk, [this, i](double v) { now->boost.db[i].store(BoostSet::decibels(v)); sync(); });
            desk.addAndMakeVisible(c.q);
        }

        momentary(keep);
        keep.setTooltip(tx("Garder ce réglage sous un nom (12 au maximum)"));
        keep.onClick = [this] { if (onSave) onSave(); };
        momentary(bin);
        bin.onClick = [this]
        {
            const BoostSet gone(now->boost);
            saved.erase(std::remove_if(saved.begin(), saved.end(), [&](auto& s) { return s.sounds(gone); }), saved.end());
            lost = gone;
            store();
        };
        addAndMakeVisible(keep);
        addChildComponent(bin);
        setWantsKeyboardFocus(true);
        pick(*now);
    }

    // "Entendre les pas", from the first page
    bool hearsSteps() const { return sides[0].boost.on.load() && GameSound::steps().sounds(BoostSet(sides[0].boost)); }
    void flipSteps()
    {
        const bool on = !hearsSteps();
        pick(sides[0]);
        if (on) put(GameSound::steps());
        turn(sides[0], on);
    }

    void save(const juce::String& wanted)
    {
        auto set = BoostSet(now->boost);
        set.name = wanted.trim().substring(0, 18);
        if (set.name.isEmpty()) return;
        const auto it = std::find_if(saved.begin(), saved.end(), [&](auto& s) { return s.name.equalsIgnoreCase(set.name); });
        if (it != saved.end()) *it = set;
        else if (saved.size() < kMost) saved.push_back(set);
        store();
    }

    // 30 times a second while the page is on screen
    void refresh()
    {
        if (now == &sides[1])
        {
            float top = 0.0f;
            for (auto& s : mixer.strips) top = juce::jmax(top, s.boost.peak.exchange(0.0f));
            gauge.set(top, now->boost.on.load(), now->boost.safe.load(), isFlat);
        }
        else if (++looks % 30 == 0) say();  // Equalizer APO installed, Peace opened: seen within a second
    }

    // The keys, focused or not (30 times a second)
    void pollKeys(bool typing)
    {
        for (auto& side : sides)
        {
            if (side.key <= 0 || capturing) continue;
            const bool down = vx::keyDown(side.key);
            if (down && !side.held && !typing && !(&side == sides.data() && game.look() == GameSound::State::missing))
            {
                turn(side, !side.boost.on.load());
                board.blip(side.boost.on.load());
            }
            side.held = down;
        }
    }
    bool isBound(int code) const { return code > 0 && std::any_of(sides.begin(), sides.end(), [&](auto& s) { return s.key == code; }); }

    bool keyPressed(const juce::KeyPress& k) override
    {
        if (!capturing) return false;
        const int code = k == juce::KeyPress::escapeKey ? 0 : k.getKeyCode();
        if (code != now->key && ((code > 0 && taken && taken(code)) || isBound(code))) { keyBtn.setButtonText(tx("Déjà prise : une autre ?")); return true; }
        now->key = code;
        now->held = true;
        props.setValue(now->keeps, code);
        props.saveIfNeeded();
        capture(false);
        return true;
    }

    // What stands between the game's side and the sound, put right
    void fix()
    {
        using S = GameSound::State;
        const auto s = game.state();
        if (s == S::peace || s == S::cut) game.peace(s == S::cut);
        else if (onInstall) onInstall(false);
        say();
    }

    void busy(const juce::String& what) { working = what; say(); }  // Equalizer APO is being installed; "": no more
    void gameOn() { turn(sides[0], true); }

    void visibilityChanged() override { if (!isVisible()) capture(false); }

    void resized() override
    {
        auto r = getLocalBounds();
        auto both = r.removeFromTop(60);
        sides[0].tile.setBounds(both.removeFromLeft(both.getWidth() / 2 - 5));
        sides[1].tile.setBounds(both.withTrimmedLeft(10));
        r.removeFromTop(10);
        const int above = r.getY();
        auto first = r.removeFromTop(36);
        keep.setBounds(first.removeFromRight(118));
        bin.setBounds(first.removeFromRight(110));
        int x = 0, y = above, end = bin.isVisible() ? bin.getX() : keep.getX();
        for (auto& c : pills)
        {
            const int w = juce::jmax(84, juce::roundToInt(juce::GlyphArrangement::getStringWidth(font(13.0f, true), c->getButtonText())) + 34);
            if (x + w > end - 8) { x = 0; y += 38; end = getWidth(); }
            c->setBounds(x, y, w, 36);
            x += w + 2;
        }
        r.removeFromTop(y - above + 10);
        desk.setBounds(r);

        r = desk.getLocalBounds().reduced(20, 16);
        auto top = r.removeFromTop(34);
        keyBtn.setBounds(top.removeFromRight(190));
        flat.setBounds(top.removeFromRight(96));
        inGame.setBounds(top.removeFromRight(170));
        title.setBounds(top);
        tip.setBounds(r.removeFromBottom(20));
        r.removeFromBottom(4);
        auto low = r.removeFromBottom(36);
        act.setBounds(low.withLeft(low.getRight() - 170));
        notice.setBounds(low.withTrimmedRight(act.isVisible() ? 180 : 0));
        safe.setBounds(low.removeFromRight(140));
        low.removeFromRight(12);
        gauge.setBounds(low);
        r.removeFromBottom(8);
        r.removeFromTop(8);
        r.removeFromLeft(34);  // the scale
        level.layout(r.removeFromLeft(66));
        r.removeFromLeft(22);
        for (size_t i = 0; i < vx::kBoost; ++i) bands[i].layout(r.removeFromLeft(r.getWidth() / (int) (vx::kBoost - i)));
    }

    std::function<void()> onSave;    // asks for a name, then save()
    std::function<bool(int)> taken;  // the key already does something else
    std::function<void(bool)> onInstall;  // the game's side needs Equalizer APO. true: it was being switched on
    bool capturing = false;

private:
    struct Side
    {
        vx::Boost& boost;
        const char* keeps;  // the setting that holds its key
        SoundTile tile;
        int key = 0;
        bool held = true;
    };

    struct Column
    {
        juce::Label top, db, q;
        juce::Slider bar;

        void init(juce::Component& owner, std::function<void(double)> set)
        {
            styleSlider(bar, juce::Slider::LinearVertical, -30.0, 30.0, 0.1, 0.0, 0.0, juce::Colours::transparentBlack);
            bar.onValueChange = [this, set] { set(bar.getValue()); };
            number(db, ui::text, set);
            for (juce::Component* c : { (juce::Component*) &top, (juce::Component*) &bar, (juce::Component*) &db }) owner.addAndMakeVisible(c);
        }
        void show(double v)
        {
            bar.setValue(v, juce::dontSendNotification);
            db.setText(comma(juce::String(v, 1)), juce::dontSendNotification);
        }
        void layout(juce::Rectangle<int> r)
        {
            top.setBounds(r.removeFromTop(20));
            q.setBounds(r.removeFromBottom(18));
            db.setBounds(r.removeFromBottom(22));
            bar.setBounds(r.withSizeKeepingCentre(30, r.getHeight()));
        }
        // Where the handle is, in the card
        juce::Point<float> at(double v) const { return { (float) bar.getBounds().getCentreX(), (float) bar.getY() + bar.getPositionOfValue(v) }; }
    };

    // A number that can be typed: one click
    static void number(juce::Label& l, juce::Colour c, std::function<void(double)> set)
    {
        styleLabel(l, 12.5f, c, false, juce::Justification::centred);
        l.setBorderSize({});
        l.setEditable(true);
        l.setTooltip(tx("Clique pour écrire une valeur"));
        l.setColour(juce::Label::textWhenEditingColourId, ui::text);
        l.setColour(juce::Label::outlineWhenEditingColourId, cyan);
        l.onEditorShow = [&l] { if (auto* e = l.getCurrentTextEditor()) { e->setJustification(juce::Justification::centred); e->setInputRestrictions(7, "0123456789.,-"); } };
        l.onTextChange = [&l, set]
        {
            const auto t = l.getText().replaceCharacter(',', '.');
            auto* page = l.findParentComponentOfClass<EqPage>();
            if (t.containsAnyOf("0123456789")) set(t.getDoubleValue());
            if (page != nullptr) page->sync();
        };
    }

    struct Desk : Card
    {
        explicit Desk(EqPage& p) : page(p) {}
        void paint(juce::Graphics& g) override { Card::paint(g); page.drawShape(g); }
        EqPage& page;
    };

    void drawShape(juce::Graphics& g)
    {
        const float left = bands.front().at(0).x, right = bands.back().at(0).x, x0 = level.at(0).x;
        g.setFont(font(11.5f));
        for (int v : { 30, 15, 0, -15, -30 })
        {
            const float y = level.at(v).y;
            g.setColour(juce::Colours::white.withAlpha(v == 0 ? 0.16f : 0.05f));
            g.fillRect(left - 24.0f, y - 0.5f, right - left + 48.0f, 1.0f);
            g.setColour(muted.withAlpha(0.8f));
            g.drawText((v > 0 ? "+" : "") + juce::String(v), juce::Rectangle<float>(14.0f, y - 8.0f, 32.0f, 16.0f), juce::Justification::centredRight);
        }
        for (auto [text, at] : { std::pair<const char*, const juce::Label*> { "Hz", &bands[0].top }, { "dB", &bands[0].db }, { "Q", &bands[0].q } })
            g.drawText(text, juce::Rectangle<int>(14, at->getY(), 32, at->getHeight()), juce::Justification::centredRight);

        const auto& boost = now->boost;
        const bool on = boost.on.load();
        const auto ink = on ? cyan : muted;
        juce::Path line;
        for (size_t i = 0; i < vx::kBoost; ++i)
        {
            const auto p = bands[i].at(boost.db[i].load());
            if (i == 0) { line.startNewSubPath(p); continue; }
            const auto from = line.getCurrentPosition();
            const float mid = (from.x + p.x) * 0.5f;
            line.cubicTo(mid, from.y, mid, p.y, p.x, p.y);
        }
        juce::Path area(line);
        const float zero = bands.front().at(0).y;
        area.lineTo(right, zero);
        area.lineTo(left, zero);
        area.closeSubPath();
        g.setColour(ink.withAlpha(on ? 0.14f : 0.07f));
        g.fillPath(area);
        g.setColour(ink.withAlpha(on ? 0.9f : 0.45f));
        g.strokePath(line, juce::PathStrokeType(2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        const float y = level.at(boost.pre.load()).y;
        g.fillRoundedRectangle(x0 - 2.0f, juce::jmin(y, zero), 4.0f, std::abs(y - zero), 2.0f);
        g.setColour(juce::Colours::white.withAlpha(0.08f));
        g.fillRect((x0 + 33.0f + left - 24.0f) * 0.5f, (float) level.top.getY(), 1.0f, (float) (bands[0].q.getBottom() - level.top.getY()));
    }

    bool known(const BoostSet& s) const
    {
        const auto in = [&](const std::vector<BoostSet>& l) { return std::any_of(l.begin(), l.end(), [&](auto& o) { return o.sounds(s); }); };
        return in(ready) || GameSound::steps().sounds(s) || in(saved) || s.sounds(BoostSet());
    }

    // A setting worked on by hand and not kept is never lost by a click on another one: it has its own button
    void put(const BoostSet s)
    {
        const BoostSet before(now->boost);
        if (!known(before)) lost = before;
        s.put(now->boost);
        chips();
    }

    void store()
    {
        juce::Array<juce::var> a;
        for (auto& s : saved) a.add(s.toVar());
        props.setValue("boostSets", juce::JSON::toString(a, true));
        props.saveIfNeeded();
        chips();
    }

    void chips()
    {
        std::vector<BoostSet> all = ready;
        if (now == sides.data()) all.insert(all.begin(), GameSound::steps());  // nothing to a voice
        all.insert(all.end(), saved.begin(), saved.end());
        if (lost && !known(*lost)) { all.push_back(*lost); all.back().name = tx("Dernier réglage"); }
        std::vector<std::unique_ptr<Pill>> made;
        for (auto& s : all)
        {
            made.push_back(std::make_unique<Pill>(s.name, Pill::Look::grad));
            momentary(*made.back());
            made.back()->onClick = [self = juce::Component::SafePointer<EqPage>(this), s]
            {
                juce::MessageManager::callAsync([self, s]  // it replaces the button it comes from
                {
                    if (self == nullptr) return;
                    const bool again = self->now->boost.on.load() && s.sounds(BoostSet(self->now->boost));  // a second click takes it off
                    if (!again) self->put(s);
                    self->turn(*self->now, !again);
                });
            };
            addAndMakeVisible(*made.back());
        }
        pills.swap(made);
        shown = std::move(all);
        sync();
        resized();
    }

    void pick(Side& side)
    {
        now = &side;
        const bool mine = now == sides.data();
        gauge.setVisible(!mine);
        notice.setVisible(mine);
        act.setVisible(false);
        safe.setVisible(!mine);
        inGame.setVisible(mine);
        tip.setText(mine ? tx("Ça change tout ce que tu entends, sans retard, tant que l'appli est ouverte. Baisse ton casque avant FFFF : c'est beaucoup plus fort.")
                         : tx("Dans Discord, coupe la suppression du bruit et le gain automatique : ils enlèvent les basses."), juce::dontSendNotification);
        capture(false);
        chips();
        if (mine) say();
    }

    void turn(Side& side, bool on)
    {
        if (on && &side == sides.data() && game.look() == GameSound::State::missing)
        {
            if (onInstall && working.isEmpty()) onInstall(true);
            on = false;
        }
        side.boost.on.store(on);
        sync();
    }

    // The line of the game's side: ready, or what to do
    void say()
    {
        using S = GameSound::State;
        const auto s = game.look();
        const auto device = juce::String::fromUTF8(vx::defaultDeviceName(false).c_str());
        const bool still = working.isNotEmpty();
        notice.setText(still               ? working
                       : s == S::missing   ? tx("Il manque Equalizer APO, le moteur gratuit qu'utilise Peace.")
                       : s == S::refused   ? tx("Windows refuse d'écrire dans le dossier d'Equalizer APO.")
                       : s == S::elsewhere ? tx("Equalizer APO n'est pas activé sur ce casque.")
                       : s == S::peace     ? tx("Peace est allumé aussi : les deux s'ajoutent, le son est doublé.")
                       : s == S::cut       ? tx("Peace est coupé : Visxeur s'occupe du son.")
                       : now->boost.on.load() && game.waits() ? tx("Il s'allumera quand ton jeu prendra tout l'écran.")
                                           : tx("Prêt sur ") + device, juce::dontSendNotification);
        notice.setColour(juce::Label::textColourId, still ? cyan : s == S::ready || s == S::cut ? muted : hot);
        act.setButtonText(s == S::missing ? tx("L'installer") : s == S::refused ? tx("Le réinstaller") : s == S::elsewhere ? tx("L'activer") : s == S::peace ? tx("Couper Peace") : tx("Rallumer Peace"));
        const bool help = s != S::ready && !still;
        if (help != act.isVisible()) { act.setVisible(help); resized(); }
    }

    void sync()
    {
        const BoostSet set(now->boost);
        const bool on = now->boost.on.load();
        for (auto& side : sides) side.tile.show(&side == now, side.boost.on.load());
        level.show(set.pre);
        for (size_t i = 0; i < vx::kBoost; ++i)
        {
            bands[i].show(set.db[i]);
            bands[i].top.setText(juce::String(juce::roundToInt(set.hz[i])), juce::dontSendNotification);
            bands[i].q.setText(comma(juce::String(set.q[i], set.q[i] == std::round(set.q[i]) ? 0 : 1)), juce::dontSendNotification);
        }
        for (size_t i = 0; i < pills.size(); ++i) pills[i]->setToggleState(on && shown[i].sounds(set), juce::dontSendNotification);
        safe.setToggleState(set.safe, juce::dontSendNotification);
        inGame.setToggleState(game.inGame, juce::dontSendNotification);
        keep.setEnabled(saved.size() < kMost);
        isFlat = set.sounds(BoostSet());
        const bool mine = std::any_of(saved.begin(), saved.end(), [&](auto& s) { return s.sounds(set); });
        if (mine != bin.isVisible()) { bin.setVisible(mine); resized(); }
        desk.repaint();
    }

    void capture(bool on)
    {
        capturing = on;
        keyBtn.setButtonText(on ? tx("Appuie sur une touche…") : now->key > 0 ? tx("Touche : ") + juce::KeyPress(now->key).getTextDescription().toUpperCase() : tx("+ Touche en jeu"));
        if (on) grabKeyboardFocus();
    }

    vx::Mixer& mixer;
    GameSound& game;
    std::array<Side, 2> sides { { { game.boost, "gameKey", { "pad", tx("Son du jeu"), tx("Tout ce que tu entends dans ton casque") } },
                                  { mixer.boost, "boostKey", { "mic", tx("Ton micro"), tx("Ta voix, pour Discord et le jeu") } } } };
    Side* now = sides.data();
    vx::Soundboard& board;
    juce::PropertiesFile& props;
    std::vector<BoostSet> ready, saved, shown;  // shown: one for each button
    std::optional<BoostSet> lost;
    std::vector<std::unique_ptr<Pill>> pills;
    Pill keep { tx("Enregistrer") }, bin { tx("Supprimer") }, flat { tx("Aplanir") }, keyBtn { {} }, act { {}, Pill::Look::grad }, safe { tx("Sans saturer"), Pill::Look::chan }, inGame { tx("Seulement en jeu"), Pill::Look::chan };
    Desk desk;
    juce::Label title, notice;
    juce::String working;
    Column level;
    std::array<Column, vx::kBoost> bands;
    BoostGauge gauge;
    juce::Label tip;
    int looks = 0;
    bool isFlat = true;
};

} // namespace ui
