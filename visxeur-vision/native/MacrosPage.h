#pragma once
#include "Macros.h"
#include "ClipsPage.h"
#include "Icons.h"

namespace ui
{
// A key of the keyboard, click to pick another
struct KeyCap : juce::Button
{
    explicit KeyCap(const juce::String& t) : juce::Button(t) { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
    int width() const { return picking ? 92 : juce::jmax(50, juce::GlyphArrangement::getStringWidthInt(font(15.0f, true), getButtonText()) + 30); }
    void setKey(int vk) { ghost = vk == 0; setButtonText(ghost ? tx("Choisir") : vv::keyName(vk)); }

    void paintButton(juce::Graphics& g, bool over, bool down) override
    {
        paintKey(g, getLocalBounds().toFloat().reduced(1.0f), picking ? tx("Appuie…") : getButtonText(), lit || down, lit || picking, over, ghost && !picking);
    }

    static void paintKey(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& name, bool sunk, bool lit, bool over, bool ghost, float alpha = 1.0f)
    {
        const auto face = r.withTrimmedBottom(5.0f).translated(0.0f, sunk && !ghost ? 3.0f : 0.0f);
        if (ghost)
        {
            juce::Path p, dashes;
            p.addRoundedRectangle(face.reduced(0.5f), 9.0f);
            const float d[] { 4.0f, 4.0f };
            juce::PathStrokeType(1.3f).createDashedStroke(dashes, p, d, 2);
            g.setColour(juce::Colours::white.withAlpha(over ? 0.5f : 0.26f));
            g.fillPath(dashes);
        }
        else
        {
            g.setColour((lit ? cyan.darker(0.9f) : juce::Colour(0xff08090b)).withMultipliedAlpha(alpha));
            g.fillRoundedRectangle(r.withTop(face.getY() + 2.0f), 10.0f);
            const auto top = lit ? cyan.brighter(0.15f) : juce::Colour(over ? 0xff434955 : 0xff3a3f49), low = lit ? cyan : juce::Colour(over ? 0xff333842 : 0xff2a2e36);
            g.setGradientFill({ top.withMultipliedAlpha(alpha), 0.0f, face.getY(), low.withMultipliedAlpha(alpha), 0.0f, face.getBottom(), false });
            g.fillRoundedRectangle(face, 9.0f);
        }
        g.setColour((lit ? dark : ghost ? muted : ui::text).withMultipliedAlpha(alpha));
        g.setFont(font(ghost ? 13.0f : 15.0f, true));
        g.drawText(name, face, juce::Justification::centred, false);
    }
    bool lit = false, picking = false, ghost = false;
};

// Minus, the value (click to type it), plus
struct Stepper : juce::Component
{
    Stepper(int low, int high, int by, const juce::String& u, std::function<void(int)> f) : lo(low), hi(high), step(by), unit(u), changed(std::move(f))
    {
        for (auto* b : { &less, &more }) { momentary(*b); b->setRepeatSpeed(420, 55); addAndMakeVisible(*b); }
        less.onClick = [this] { put(value - step); };
        more.onClick = [this] { put(value + step); };
        styleLabel(label, 14.0f, text, true, juce::Justification::centred);
        label.setEditable(true);
        label.onTextChange = [this] { const auto t = label.getText().retainCharacters("0123456789").getIntValue(); put(t > 0 ? t : value); };
        addAndMakeVisible(label);
    }
    void set(int v) { value = v; label.setText(juce::String(v) + " " + unit, juce::dontSendNotification); }
    void put(int v) { set(juce::jlimit(lo, hi, v)); changed(value); }
    void resized() override
    {
        auto r = getLocalBounds();
        less.setBounds(r.removeFromLeft(40));
        more.setBounds(r.removeFromRight(40));
        label.setBounds(r);
    }
    int value = 0;

private:
    const int lo, hi, step;
    const juce::String unit;
    std::function<void(int)> changed;
    Pill less { tx("−") }, more { "+" };
    juce::Label label;
};

// What the macro sends, to scale: one bar per press
struct MacroCard : juce::Component
{
    explicit MacroCard(const vv::Macro& start) : m(start)
    {
        on.setTooltip(tx("Activer cette macro"));
        on.setToggleState(m.on, juce::dontSendNotification);
        on.onClick = [this] { m.on = on.getToggleState(); show(); onChange(); };
        trigger.onClick = [this] { onPick(trigger, true, [this](int vk) { m.trigger = vk; }); };
        momentary(add);
        add.setTooltip(tx("Ajouter une touche à la suite"));
        add.onClick = [this] { onPick(add, false, [this](int vk) { m.keys.push_back(vk); }); };
        remove.setTooltip(tx("Supprimer cette macro"));
        remove.onClick = [this] { onDelete(); };
        for (juce::Component* c : std::initializer_list<juce::Component*> { &on, &trigger, &add, &remove, &repeat, &count, &delay }) addAndMakeVisible(c);
        show();
    }

    void show()
    {
        trigger.setKey(m.trigger);
        if (keys.size() != m.keys.size())
        {
            keys.clear();
            for (size_t i = 0; i < m.keys.size(); ++i)
            {
                keys.push_back(std::make_unique<KeyCap>(juce::String()));
                keys.back()->setTooltip(tx("Clique pour retirer cette touche"));
                keys.back()->onClick = [w = juce::Component::SafePointer<MacroCard>(this), i] { juce::MessageManager::callAsync([w, i] { if (w != nullptr) w->drop(i); }); };
                addAndMakeVisible(*keys.back());
            }
        }
        for (size_t i = 0; i < keys.size(); ++i) keys[i]->setKey(m.keys[i]);
        add.setVisible(m.keys.size() < (size_t) vv::Macro::maxKeys);
        add.ghost = true;
        add.setButtonText(m.keys.empty() ? tx("Choisir") : "+");
        repeat.set(m.mode);
        count.set(m.count);
        delay.set(m.delay);
        count.setVisible(m.mode == vv::Macro::times);
        resized();
        repaint();
    }

    void drop(size_t i) { if (i < m.keys.size()) { m.keys.erase(m.keys.begin() + (long) i); show(); onChange(); } }

    void setProgress(int p)
    {
        if (p == progress) return;
        progress = p;
        trigger.lit = p >= 0;
        trigger.repaint();
        for (size_t i = 0; i < keys.size(); ++i)
        {
            const bool l = p > 0 && (size_t) (p - 1) % keys.size() == i;
            if (std::exchange(keys[i]->lit, l) != l) keys[i]->repaint();
        }
        repaint(line);
    }

    void paint(juce::Graphics& g) override
    {
        paintCard(g, getLocalBounds().toFloat());
        const float a = m.on ? 1.0f : 0.45f;
        g.setFont(font(13.5f));
        g.setColour(muted.withMultipliedAlpha(a));
        g.drawText(tx("Quand j'appuie sur"), when, juce::Justification::centredRight, false);
        g.drawText(tx("envoyer"), then, juce::Justification::centredRight, false);
        g.drawText(tx("toutes les"), every, juce::Justification::centredRight, false);
        drawIcon(g, "right", arrow.toFloat(), (progress >= 0 ? cyan : muted).withMultipliedAlpha(a));

        auto r = line.toFloat();
        const auto info = r.removeFromRight(190.0f);
        const int total = m.presses(), n = total > 0 ? total : 16;
        const float span = total > 0 ? (float) m.length() : (float) (n * m.delay), w = juce::jmax(3.0f, (float) m.press() / span * r.getWidth());
        if (m.ready() || m.keys.size() > 0)
        {
            if (n > 90)  // too many to tell apart: one bar that fills
            {
                g.setColour(juce::Colours::white.withAlpha(0.12f * a));
                g.fillRoundedRectangle(r, 4.0f);
                g.setColour(cyan.withAlpha(a));
                if (progress > 0) g.fillRoundedRectangle(r.withWidth(r.getWidth() * (float) progress / (float) n), 4.0f);
            }
            else
                for (int i = 0; i < n; ++i)
                {
                    const bool done = progress >= 0 && (total > 0 ? i < progress : i < progress || progress > n);
                    const float fade = total > 0 ? 1.0f : 1.0f - (float) i / (float) n;
                    g.setColour(done ? cyan.withAlpha(a) : juce::Colours::white.withAlpha(0.2f * a * fade));
                    g.fillRoundedRectangle(r.getX() + (float) (i * m.delay) / span * (r.getWidth() - (total > 0 ? 0.0f : w)), r.getY(), juce::jmin(w, juce::jmax(3.0f, (float) m.delay / span * r.getWidth() - 2.0f)), r.getHeight(), 3.0f);
                }
        }
        g.setColour(muted.withMultipliedAlpha(a));
        g.setFont(font(12.5f));
        const float s = (float) m.length() / 1000.0f;
        g.drawText(m.keys.empty() ? juce::String() : total > 0 ? juce::String(total) + (total > 1 ? tx(" appuis en ") : tx(" appui en ")) + comma(juce::String(s, s < 10.0f ? 1 : 0)) + " s"
                   : comma(juce::String(1000.0f / (float) m.delay, 1)) + tx(" appuis par seconde"), info, juce::Justification::centredRight, false);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(20, 16);
        auto top = r.removeFromTop(46);
        on.setBounds(top.removeFromLeft(44));
        remove.setBounds(top.removeFromRight(34).withSizeKeepingCentre(34, 34));
        when = top.removeFromLeft(138).withTrimmedBottom(5);
        top.removeFromLeft(12);
        trigger.setBounds(top.removeFromLeft(trigger.width()));
        top.removeFromLeft(12);
        arrow = top.removeFromLeft(22).withTrimmedBottom(5);
        then = top.removeFromLeft(70).withTrimmedBottom(5);
        top.removeFromLeft(12);
        for (auto& k : keys) { k->setBounds(top.removeFromLeft(k->width())); top.removeFromLeft(4); }
        add.setBounds(top.removeFromLeft(m.keys.empty() || add.picking ? 92 : 50));
        r.removeFromTop(14);
        auto mid = r.removeFromTop(36);
        repeat.setBounds(mid.removeFromLeft(juce::jmin(500, mid.getWidth() - 400)));
        mid.removeFromLeft(18);
        if (count.isVisible()) count.setBounds(mid.removeFromLeft(150));
        every = mid.removeFromLeft(80);
        mid.removeFromLeft(8);
        delay.setBounds(mid.removeFromLeft(150));
        r.removeFromTop(16);
        line = r.removeFromTop(12);
    }

    static constexpr int kHeight = 156;
    vv::Macro m;
    std::function<void()> onChange, onDelete;
    std::function<void(KeyCap&, bool, std::function<void(int)>)> onPick;

private:
    struct Bin : juce::Button
    {
        Bin() : juce::Button(tx("Supprimer")) {}
        void paintButton(juce::Graphics& g, bool over, bool) override { drawIcon(g, "bin", getLocalBounds().toFloat().reduced(7.0f), over ? hot : muted); }
    };
    void momentary(KeyCap& k) { k.setClickingTogglesState(false); }
    Switch on { {} };
    KeyCap trigger { {} }, add { "+" };
    Bin remove;
    std::vector<std::unique_ptr<KeyCap>> keys;
    Choice repeat { tx("Répéter"), { tx("Un nombre de fois"), tx("Tant que je tiens"), tx("Marche / arrêt") }, [this](int i) { m.mode = i; show(); onChange(); } };
    Stepper count { 1, vv::Macro::maxCount, 1, tx("fois"), [this](int v) { m.count = v; repaint(); onChange(); } };
    Stepper delay { vv::Macro::minDelay, vv::Macro::maxDelay, 10, "ms", [this](int v) { m.delay = v; repaint(); onChange(); } };
    juce::Rectangle<int> when, then, every, arrow, line;
    int progress = -1;
};

// "Macros" tab: one key sends others, as many times as wanted
struct MacrosPage : juce::Component, private juce::Timer
{
    explicit MacrosPage(juce::PropertiesFile& p) : props(p)
    {
        styleLabel(heading, 26.0f, text, true);
        heading.setText("Macros", juce::dontSendNotification);
        styleLabel(sub, 13.5f, muted);
        sub.setText(tx("Une touche en envoie d'autres, autant de fois que tu veux. Échap arrête tout."), juce::dontSendNotification);
        momentary(create);
        create.setToggleState(true, juce::dontSendNotification);
        create.onClick = [this] { addCard({}); store(); };
        onlyFull.detail = tx("Rien ne part quand tu écris sur le bureau");
        onlyFull.setToggleState(props.getBoolValue("macrosFull", false), juce::dontSendNotification);
        onlyFull.onClick = [this] { store(); };
        everywhere.detail = tx("Rust, Valorant, CS2, Fortnite… peuvent bannir pour une macro");
        everywhere.setToggleState(props.getBoolValue("macrosEverywhere", false), juce::dontSendNotification);
        everywhere.onClick = [this, w = juce::Component::SafePointer<MacrosPage>(this)]
        {
            if (!everywhere.getToggleState()) { store(); return; }
            everywhere.setToggleState(false, juce::dontSendNotification);
            if (onRisk) onRisk([w] { if (w != nullptr) { w->everywhere.setToggleState(true, juce::dontSendNotification); w->store(); } });
        };
        view.setViewedComponent(&list, false);
        view.setScrollBarsShown(true, false);
        view.setScrollBarThickness(6);
        for (auto* c : std::initializer_list<juce::Component*> { &heading, &sub, &create, &view, &onlyFull, &everywhere }) addAndMakeVisible(c);
        const auto saved = juce::JSON::parse(props.getValue("macros"));
        if (auto* a = saved.getArray())
            for (auto& v : *a)
            {
                vv::Macro m;
                m.trigger = juce::jlimit(0, 254, (int) v["t"]);
                if (auto* k = v["k"].getArray()) for (auto& x : *k) if ((int) x > 6 && (int) x < 255 && m.keys.size() < (size_t) vv::Macro::maxKeys) m.keys.push_back((int) x);
                m.mode = juce::jlimit(0, 2, (int) v["m"]);
                m.count = juce::jlimit(1, vv::Macro::maxCount, (int) v["n"]);
                m.delay = juce::jlimit(vv::Macro::minDelay, vv::Macro::maxDelay, (int) v["d"]);
                m.on = (bool) v["on"];
                addCard(m);
            }
        runner.onSent = [this](int vk) { tries.push_back({ vv::keyName(vk), juce::Time::getMillisecondCounter() }); if (tries.size() > 40) tries.pop_front(); };
        setWantsKeyboardFocus(true);
        apply();
    }

    void addCard(const vv::Macro& m)
    {
        if (cards.size() >= 12) return;
        cards.push_back(std::make_unique<MacroCard>(m));
        auto* c = cards.back().get();
        c->onChange = [this] { store(); };
        c->onDelete = [w = juce::Component::SafePointer<MacrosPage>(this), c]
        {
            juce::MessageManager::callAsync([w, c]  // the button that asked is inside the card
            {
                if (w == nullptr) return;
                w->endPick(0);
                w->cards.erase(std::remove_if(w->cards.begin(), w->cards.end(), [c](auto& x) { return x.get() == c; }), w->cards.end());
                w->store();
                w->resized();
            });
        };
        c->onPick = [this, c](KeyCap& cap, bool mouse, std::function<void(int)> put) { pick(*c, cap, mouse, std::move(put)); };
        list.addAndMakeVisible(*c);
        resized();
        view.setViewPosition(0, list.getHeight());
    }

    void pick(MacroCard& card, KeyCap& cap, bool mouse, std::function<void(int)> put)
    {
        const bool same = cap.picking;
        endPick(0);
        if (same) return;  // a second click gives up
        cap.picking = true;
        card.resized();
        card.repaint();
        ending = [&card, &cap, put = std::move(put), this](int vk)
        {
            cap.picking = false;
            if (vk > 0) put(vk);
            card.show();
            if (vk > 0) store();
        };
        grabKeyboardFocus();
        runner.capture([w = juce::Component::SafePointer<MacrosPage>(this)](int vk) { if (w != nullptr) w->endPick(vk); }, mouse);
    }
    void endPick(int vk) { if (auto e = std::exchange(ending, nullptr)) e(vk); }

    void store()
    {
        juce::Array<juce::var> a;
        for (auto& c : cards)
        {
            auto* o = new juce::DynamicObject();
            juce::Array<juce::var> k;
            for (int x : c->m.keys) k.add(x);
            o->setProperty("t", c->m.trigger);
            o->setProperty("k", k);
            o->setProperty("m", c->m.mode);
            o->setProperty("n", c->m.count);
            o->setProperty("d", c->m.delay);
            o->setProperty("on", c->m.on);
            a.add(juce::var(o));
        }
        props.setValue("macros", juce::JSON::toString(juce::var(a), true));
        props.setValue("macrosFull", onlyFull.getToggleState());
        props.setValue("macrosEverywhere", everywhere.getToggleState());
        apply();
        repaint();
    }

    bool uses(int vk) const { return std::any_of(cards.begin(), cards.end(), [vk](auto& c) { return c->m.trigger == vk; }); }

    void apply()
    {
        std::vector<vv::Macro> l;
        if (!held) for (auto& c : cards) l.push_back(c->m);
        runner.set(l, onlyFull.getToggleState(), everywhere.getToggleState());
    }

    void hold(bool on) { held = on; apply(); }  // no account: none of them works

    void visibilityChanged() override
    {
        runner.setTesting(isVisible());
        if (isVisible()) { startTimerHz(30); grabKeyboardFocus(); }
        else { stopTimer(); endPick(0); tries.clear(); }
    }

    // Our own window gets the keys too: nothing else on the page may react to them
    bool keyPressed(const juce::KeyPress& k) override
    {
       #if !JUCE_WINDOWS
        const int vk = vv::vkOf(k.getKeyCode());
        runner.tap(vk, true);
        runner.tap(vk, false);
       #endif
        juce::ignoreUnused(k);
        return true;
    }
    void mouseDown(const juce::MouseEvent&) override { endPick(0); grabKeyboardFocus(); }

    void paint(juce::Graphics& g) override
    {
        paintCard(g, foot.toFloat());
        auto r = strip.toFloat();
        g.setColour(juce::Colours::white.withAlpha(0.07f));
        g.fillRect(r.withHeight(1.0f).translated(0.0f, -10.0f));
        const auto refused = runner.refusedBy();
        if (tries.empty())
        {
            g.setColour(refused.isNotEmpty() ? juce::Colour(0xffffc94d) : muted);
            g.setFont(font(13.0f));
            g.drawText(refused.isNotEmpty() ? tx("Une macro n'est pas partie dans ") + refused + tx(" : ce jeu peut bannir pour ça.")
                                            : cards.empty() ? juce::String() : tx("Essaie ici : appuie sur ta touche, ce que la macro envoie s'affiche."), r, juce::Justification::centredLeft, true);
        }
        float x = r.getRight();
        for (auto it = tries.rbegin(); it != tries.rend() && x > r.getX() + 60.0f; ++it)
        {
            const float w = (float) juce::jmax(42, juce::GlyphArrangement::getStringWidthInt(font(15.0f, true), it->first) + 24), age = (float) (juce::Time::getMillisecondCounter() - it->second);
            x -= w;
            KeyCap::paintKey(g, { x, r.getY(), w - 4.0f, r.getHeight() }, it->first, age < 90.0f, age < 90.0f, false, false, juce::jlimit(0.0f, 1.0f, (3500.0f - age) / 800.0f));
        }
        if (!cards.empty()) return;
        auto c = view.getBounds().toFloat().withSizeKeepingCentre(560.0f, 150.0f);
        auto demo = c.removeFromTop(48.0f).withSizeKeepingCentre(392.0f, 48.0f);
        KeyCap::paintKey(g, demo.removeFromLeft(56.0f), "F6", false, true, false, false);
        drawIcon(g, "right", demo.removeFromLeft(56.0f).withTrimmedBottom(5.0f).withSizeKeepingCentre(24.0f, 24.0f), muted);
        for (int i = 0; i < 5; ++i) { KeyCap::paintKey(g, demo.removeFromLeft(52.0f), "E", false, false, false, false, 1.0f - 0.16f * (float) i); demo.removeFromLeft(4.0f); }
        c.removeFromTop(22.0f);
        g.setColour(text);
        g.setFont(font(17.0f, true));
        g.drawText(tx("Une touche, et le reste suit"), c.removeFromTop(26.0f), juce::Justification::centred, false);
        g.setColour(muted);
        g.setFont(font(13.5f));
        g.drawText(tx("Par exemple F6 pour appuyer 5 fois sur E, ou 1 puis F puis 2 d'un coup."), c.removeFromTop(24.0f), juce::Justification::centred, false);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        auto head = r.removeFromTop(58);
        create.setBounds(head.removeFromRight(180).withSizeKeepingCentre(180, 46));
        heading.setBounds(head.removeFromTop(36));
        sub.setBounds(head.removeFromTop(22));
        r.removeFromTop(18);
        foot = r.removeFromBottom(136);
        auto f = foot.reduced(20, 16);
        auto s = f.removeFromTop(40);
        onlyFull.setBounds(s.removeFromLeft(s.getWidth() / 2 - 24));
        everywhere.setBounds(s.withTrimmedLeft(48));
        strip = f.removeFromBottom(44);
        r.removeFromBottom(14);
        view.setBounds(r);
        const int w = r.getWidth() - 12;
        list.setSize(w, juce::jmax(1, (int) cards.size() * (MacroCard::kHeight + 12)));
        for (int i = 0; i < (int) cards.size(); ++i) cards[(size_t) i]->setBounds(0, i * (MacroCard::kHeight + 12), w, MacroCard::kHeight);
        create.setEnabled(cards.size() < 12);
    }

    std::function<void(std::function<void()>)> onRisk;  // asks the player, then goes on

private:
    void timerCallback() override
    {
        for (size_t i = 0; i < cards.size(); ++i) cards[i]->setProgress(runner.progress((int) i));
        const auto now = juce::Time::getMillisecondCounter();
        const bool had = !tries.empty();
        while (!tries.empty() && now - tries.front().second > 3500) tries.pop_front();
        if (had) repaint(strip.expanded(0, 4));
    }

    juce::PropertiesFile& props;
    juce::Label heading, sub;
    Pill create { tx("Nouvelle macro"), Pill::Look::grad };
    Switch onlyFull { tx("Seulement en plein écran") }, everywhere { tx("Aussi dans les jeux compétitifs") };
    Scroller view;
    juce::Component list;
    std::vector<std::unique_ptr<MacroCard>> cards;
    std::function<void(int)> ending;
    std::deque<std::pair<juce::String, juce::uint32>> tries;
    juce::Rectangle<int> foot, strip;
    bool held = false;
    vv::MacroRunner runner;  // last: its thread stops first
};
}
