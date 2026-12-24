#pragma once
#include "Controls.h"
#include "Dsp.h"
#include "Platform.h"
#include "Soundboard.h"

// The Égaliseur page: the big equalizer (vx::Boost) with its level, its 13 sliders, its ready-made and saved settings, and a key
namespace ui
{
struct BoostSet
{
    using Bands = std::array<float, vx::kBoost>;
    juce::String name;
    float pre = 0.0f;
    bool safe = false;
    Bands db {}, hz {}, q {};

    BoostSet() { std::copy(std::begin(vx::kBoostHz), std::end(vx::kBoostHz), hz.begin()); q.fill(1.0f); }
    BoostSet(const char* n, float level, bool held, const Bands& gains) : BoostSet() { name = tx(n); pre = level; safe = held; db = gains; }
    explicit BoostSet(const vx::Boost& b) : pre(b.pre.load()), safe(b.safe.load())
    {
        for (size_t i = 0; i < vx::kBoost; ++i) { db[i] = b.db[i].load(); hz[i] = b.hz[i].load(); q[i] = b.q[i].load(); }
    }
    explicit BoostSet(const juce::var& v) : BoostSet()
    {
        name = v["n"].toString();
        pre = decibels(v["p"]);
        safe = v["s"];
        for (int i = 0; i < vx::kBoost; ++i) { db[(size_t) i] = decibels(v["g"][i]); hz[(size_t) i] = hertz(v["h"][i]); q[(size_t) i] = width(v["q"][i]); }
    }
    juce::var toVar() const
    {
        auto* o = new juce::DynamicObject();
        o->setProperty("n", name);
        o->setProperty("p", pre);
        o->setProperty("s", safe);
        for (auto [key, from] : { std::pair { "g", &db }, { "h", &hz }, { "q", &q } })
        {
            juce::Array<juce::var> a;
            for (float x : *from) a.add(x);
            o->setProperty(key, a);
        }
        return juce::var(o);
    }
    void put(vx::Boost& b) const
    {
        b.pre.store(pre);
        b.safe.store(safe);
        for (size_t i = 0; i < vx::kBoost; ++i) { b.db[i].store(db[i]); b.hz[i].store(hz[i]); b.q[i].store(q[i]); }
    }
    bool sounds(const BoostSet& o) const  // the same, whatever the name
    {
        const auto near = [](const Bands& a, const Bands& b) { return std::equal(a.begin(), a.end(), b.begin(), [](float x, float y) { return std::abs(x - y) < 0.01f; }); };
        return std::abs(pre - o.pre) < 0.01f && safe == o.safe && near(db, o.db) && near(hz, o.hz) && near(q, o.q);
    }

    static float decibels(double v) { return (float) juce::jlimit(-30.0, 30.0, v); }
    static float hertz(double v) { return (float) juce::jlimit(10.0, 20000.0, v); }
    static float width(double v) { return (float) juce::jlimit(0.1, 10.0, v); }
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

    EqPage(vx::Mixer& m, vx::Soundboard& b, juce::PropertiesFile& p) : mixer(m), boost(m.boost), board(b), props(p), desk(*this)
    {
        ready = { { "FFFF", 12.8f, false, { 25.4f, 17.4f, 13.7f, 4.5f, -0.6f, -2.1f, -3.6f, -3.6f, -0.6f, 4.9f, 12.2f, 17.8f, 26.7f } },
                  { "Bass boost", 0.0f, true, { 0, 4, 9, 11, 8, 2, -1, -1, 0, 2, 3, 2, 0 } },
                  { "Basses à fond", 10.0f, false, { 6, 12, 18, 18, 12, 3, -4, -6, -4, 0, 2, 0, 0 } } };
        const auto kept = juce::JSON::parse(props.getValue("boostSets"));  // on its own line: the list below lives in it
        if (auto* a = kept.getArray())
            for (auto& v : *a) if (saved.size() < kMost) saved.emplace_back(v);

        addAndMakeVisible(desk);
        head.init(desk, tx("Égaliseur 13 bandes"));
        head.onToggle = [this](bool) { sync(); };
        for (auto* c : { &keyBtn, &flat }) { momentary(*c); desk.addAndMakeVisible(*c); }
        flat.setTooltip(tx("Tout remettre à zéro"));
        flat.onClick = [this] { put(BoostSet()); };
        keyBtn.setTooltip(tx("La touche qui allume et éteint l'égaliseur, même en jeu (Échap = retirer la touche)"));
        keyBtn.onClick = [this] { capture(!capturing); };
        safe.setTooltip(tx("Ce qui dépasse est retenu au lieu de grésiller. Coupé, c'est le gros son saturé"));
        safe.onClick = [this] { boost.safe.store(safe.getToggleState()); sync(); };
        desk.addAndMakeVisible(safe);
        desk.addAndMakeVisible(gauge);
        styleLabel(tip, 12.5f, muted);
        tip.setText(tx("Dans Discord, coupe la suppression du bruit et le gain automatique : ils enlèvent les basses."), juce::dontSendNotification);
        desk.addAndMakeVisible(tip);

        styleLabel(level.top, 12.0f, muted, true, juce::Justification::centred);
        level.top.setText(tx("Volume"), juce::dontSendNotification);
        level.init(desk, [this](double v) { boost.pre.store(BoostSet::decibels(v)); sync(); });
        for (size_t i = 0; i < vx::kBoost; ++i)
        {
            auto& c = bands[i];
            number(c.top, muted, [this, i](double v) { boost.hz[i].store(BoostSet::hertz(v)); });
            number(c.q, muted, [this, i](double v) { boost.q[i].store(BoostSet::width(v)); });
            c.q.setTooltip(tx("Largeur : petit = large, grand = étroit"));
            c.init(desk, [this, i](double v) { boost.db[i].store(BoostSet::decibels(v)); sync(); });
            desk.addAndMakeVisible(c.q);
        }

        momentary(keep);
        keep.setTooltip(tx("Garder ce réglage sous un nom (12 au maximum)"));
        keep.onClick = [this] { if (onSave) onSave(); };
        momentary(bin);
        bin.onClick = [this]
        {
            const BoostSet now(boost);
            saved.erase(std::remove_if(saved.begin(), saved.end(), [&](auto& s) { return s.sounds(now); }), saved.end());
            lost = now;
            store();
        };
        addAndMakeVisible(keep);
        addChildComponent(bin);
        key = props.getIntValue("boostKey", 0);
        setWantsKeyboardFocus(true);
        capture(false);
        chips();
    }

    void save(const juce::String& wanted)
    {
        auto now = BoostSet(boost);
        now.name = wanted.trim().substring(0, 18);
        if (now.name.isEmpty()) return;
        const auto it = std::find_if(saved.begin(), saved.end(), [&](auto& s) { return s.name.equalsIgnoreCase(now.name); });
        if (it != saved.end()) *it = now;
        else if (saved.size() < kMost) saved.push_back(now);
        store();
    }

    // 30 times a second while the page is on screen
    void refresh()
    {
        float top = 0.0f;
        for (auto& s : mixer.strips) top = juce::jmax(top, s.boost.peak.exchange(0.0f));
        gauge.set(top, boost.on.load(), boost.safe.load(), isFlat);
    }

    // The key, focused or not (30 times a second)
    void pollKeys(bool typing)
    {
        if (key <= 0 || capturing) return;
        const bool down = vx::keyDown(key);
        if (down && !held && !typing)
        {
            boost.on.store(!boost.on.load());
            board.blip(boost.on.load());
            sync();
        }
        held = down;
    }
    bool isBound(int code) const { return code > 0 && code == key; }

    bool keyPressed(const juce::KeyPress& k) override
    {
        if (!capturing) return false;
        const int code = k == juce::KeyPress::escapeKey ? 0 : k.getKeyCode();
        if (code > 0 && taken && taken(code)) { keyBtn.setButtonText(tx("Déjà prise : une autre ?")); return true; }
        key = code;
        held = true;
        props.setValue("boostKey", key);
        props.saveIfNeeded();
        capture(false);
        return true;
    }

    void visibilityChanged() override { if (!isVisible()) capture(false); }

    void resized() override
    {
        auto r = getLocalBounds();
        auto first = r.removeFromTop(36);
        keep.setBounds(first.removeFromRight(118));
        bin.setBounds(first.removeFromRight(110));
        int x = 0, y = 0, end = bin.isVisible() ? bin.getX() : keep.getX();
        for (auto& c : pills)
        {
            const int w = juce::jmax(84, juce::roundToInt(juce::GlyphArrangement::getStringWidth(font(13.0f, true), c->getButtonText())) + 34);
            if (x + w > end - 8) { x = 0; y += 38; end = getWidth(); }
            c->setBounds(x, y, w, 36);
            x += w + 2;
        }
        r.removeFromTop(y + 10);
        desk.setBounds(r);

        r = desk.getLocalBounds().reduced(20, 16);
        auto top = r.removeFromTop(34);
        head.layout(top);
        top.removeFromRight(82);
        keyBtn.setBounds(top.removeFromRight(190));
        flat.setBounds(top.removeFromRight(96));
        tip.setBounds(r.removeFromBottom(20));
        r.removeFromBottom(4);
        auto low = r.removeFromBottom(36);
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
    bool capturing = false;

private:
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
        return in(ready) || in(saved) || s.sounds(BoostSet());
    }

    // A setting worked on by hand and not kept is never lost by a click on another one: it has its own button
    void put(const BoostSet s)
    {
        const BoostSet now(boost);
        if (!known(now)) lost = now;
        s.put(boost);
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
                    self->boost.on.store(true);
                    self->put(s);
                });
            };
            addAndMakeVisible(*made.back());
        }
        pills.swap(made);
        shown = std::move(all);
        sync();
        resized();
    }

    void sync()
    {
        const BoostSet now(boost);
        head.bind(boost.on);
        level.show(now.pre);
        for (size_t i = 0; i < vx::kBoost; ++i)
        {
            bands[i].show(now.db[i]);
            bands[i].top.setText(juce::String(juce::roundToInt(now.hz[i])), juce::dontSendNotification);
            bands[i].q.setText(comma(juce::String(now.q[i], now.q[i] == std::round(now.q[i]) ? 0 : 1)), juce::dontSendNotification);
        }
        for (size_t i = 0; i < pills.size(); ++i) pills[i]->setToggleState(shown[i].sounds(now), juce::dontSendNotification);
        safe.setToggleState(now.safe, juce::dontSendNotification);
        keep.setEnabled(saved.size() < kMost);
        isFlat = now.sounds(BoostSet());
        const bool mine = std::any_of(saved.begin(), saved.end(), [&](auto& s) { return s.sounds(now); });
        if (mine != bin.isVisible()) { bin.setVisible(mine); resized(); }
        desk.repaint();
    }

    void capture(bool on)
    {
        capturing = on;
        keyBtn.setButtonText(on ? tx("Appuie sur une touche…") : key > 0 ? tx("Touche : ") + juce::KeyPress(key).getTextDescription().toUpperCase() : tx("+ Touche en jeu"));
        if (on) grabKeyboardFocus();
    }

    vx::Mixer& mixer;
    vx::Boost& boost;
    vx::Soundboard& board;
    juce::PropertiesFile& props;
    std::vector<BoostSet> ready, saved, shown;  // shown: one for each button
    std::optional<BoostSet> lost;
    std::vector<std::unique_ptr<Pill>> pills;
    Pill keep { tx("Enregistrer") }, bin { tx("Supprimer") }, flat { tx("Aplanir") }, keyBtn { {} }, safe { tx("Sans saturer"), Pill::Look::chan };
    Desk desk;
    PowerHead head;
    Column level;
    std::array<Column, vx::kBoost> bands;
    BoostGauge gauge;
    juce::Label tip;
    int key = 0;
    bool held = true, isFlat = true;
};

} // namespace ui
