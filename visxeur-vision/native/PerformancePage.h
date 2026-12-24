#pragma once
#include "ClipsPage.h"
#include "GamesView.h"

namespace ui
{
// "Performance" tab: how the PC is doing, Windows' settings and the NVIDIA / AMD panel's that count in game.
// Each switch keeps what it replaced, and gives it back when it is switched off
struct PerformancePage : juce::Component, private juce::Timer
{
    explicit PerformancePage(juce::PropertiesFile& p) : props(p)
    {
        styleLabel(heading, 26.0f, text, true);
        heading.setText("Performance", juce::dontSendNotification);
        styleLabel(sub, 13.5f, muted);
        styleLabel(winTitle, 16.0f, text, true);
        winTitle.setText("Windows", juce::dontSendNotification);
        styleLabel(name, 16.0f, text, true);
        styleLabel(note, 12.5f, muted, false, juce::Justification::topLeft);
        note.setMinimumHorizontalScale(1.0f);
        momentary(faster);
        faster.setToggleState(true, juce::dontSendNotification);  // filled look
        faster.onClick = [this] { if (onFaster) onFaster(slow, best); };
        momentary(optimizeAll);
        optimizeAll.setToggleState(true, juce::dontSendNotification);  // filled look: the headline action
        optimizeAll.onClick = [this] { optimize(); };
        addAndMakeVisible(optimizeAll);
        momentary(week);
        for (auto* c : std::initializer_list<juce::Component*> { &heading, &sub, &winTitle, &name, &note, &week, &side }) addAndMakeVisible(c);
        for (auto* c : std::initializer_list<juce::Component*> { &faster, &limit }) addChildComponent(c);
        for (size_t i = 0; i < win.size(); ++i)
        {
            win[i] = std::make_unique<Switch>(i == kCalm ? tx("Navigateurs et launchers au ralenti") : tx(vv::windowsOptions[i].label));
            win[i]->detail = i == kCalm ? tx("Pendant que tu joues, ils laissent le processeur au jeu. Jamais Discord ni ton live") : tx(vv::windowsOptions[i].detail);
            win[i]->onClick = [this, i]
            {
                refresh(turn(i, win[i]->getToggleState()) ? juce::String() : tx("Windows a refusé ce réglage sur ce PC."));
            };
            addAndMakeVisible(*win[i]);
        }
        for (size_t i = 0; i < rows.size(); ++i)
        {
            rows[i] = std::make_unique<Switch>(tx(vv::nvidiaOptions[i].label));
            rows[i]->detail = tx(vv::nvidiaOptions[i].detail);
            rows[i]->onClick = [this, i] { flip(i); };
            addChildComponent(*rows[i]);
        }
        amd.detail = tx("La carte étire l'image à la place de l'écran (résolutions étirées)");
        amd.onClick = [this]
        {
            bool on = amd.getToggleState();
            const bool ok = vv::amdScaling(on, true) == vv::Panel::set;
            refresh(ok ? juce::String() : tx("Le pilote AMD a refusé ce réglage."));
        };
        addChildComponent(amd);
        addChildComponent(games);  // last: over the rest
        show(false);
    }

    // The PC's side or the games'
    void show(bool gamesSide)
    {
        side.set(gamesSide ? 1 : 0);
        games.setVisible(gamesSide);
        sub.setText(gamesSide ? tx("Des réglages plus légers dans chaque jeu, et ton FOV. Tout se remet comme avant.") : tx("Ce qui compte en jeu, dans Windows et ta carte graphique."), juce::dontSendNotification);
    }

    static juce::String kept(size_t i) { return "winBefore" + juce::String((int) i); }
    bool isOn(size_t i) const { return i == kCalm ? props.getBoolValue("calm") : vv::windowsOption((int) i); }
    bool ours(size_t i) const { return isOn(i) && props.containsKey(kept(i)); }
    bool nothingLeft() const { for (size_t i = 0; i < win.size(); ++i) if (!isOn(i) && !refusedHere[i]) return false; return true; }

    // Switched on, what it replaces is kept; switched off, that comes back and is forgotten: "put everything back" only touches what was changed from here
    bool turn(size_t i, bool on)
    {
        auto before = props.getValue(kept(i));
        if (i == kCalm) props.setValue("calm", on);  // MainComponent::seeGame does it
        else if (!vv::setWindowsOption((int) i, on, before)) return false;
        if (on) props.setValue(kept(i), before); else props.removeValue(kept(i));
        return true;
    }

    void optimize()
    {
        const bool back = nothingLeft();
        juce::StringArray no;
        for (size_t i = 0; i < win.size(); ++i)
            if ((back ? ours(i) : !isOn(i)) && !turn(i, !back)) { no.add(win[i]->getButtonText()); refusedHere[i] = true; }  // many laptops have no high performance plan
        if (!back && slow.isNotEmpty() && onFaster) onFaster(slow, best);
        refresh(no.isEmpty() ? juce::String() : tx("Windows a refusé sur ce PC : ") + no.joinIntoString(", "));
    }

    void flip(size_t i)
    {
        const auto& o = vv::nvidiaOptions[i];
        const auto key = "nvBefore" + juce::String::toHexString((int) o.id);
        bool ok;
        if (rows[i]->getToggleState())
        {
            uint32_t was = 0;
            // The player's own value, to give it back when this is switched off
            if (vv::nvidiaRead(o.id, was) == vv::Panel::set) props.setValue(key, juce::String((juce::int64) was));
            else props.removeValue(key);
            ok = vv::nvidiaWrite(o.id, &o.value);
        }
        else
        {
            const auto was = (uint32_t) props.getValue(key).getLargeIntValue();
            ok = vv::nvidiaWrite(o.id, props.containsKey(key) && was != o.value ? &was : nullptr);
        }
        refresh(ok ? juce::String() : refused());
    }

    static juce::String refused() { return tx("Le pilote NVIDIA a refusé ce réglage. Essaie en lançant VX Optic en administrateur."); }

    void setLimit(int i)
    {
        const auto fps = (uint32_t) limits[i];
        refresh(vv::nvidiaWrite(vv::nvidiaMaxFps, fps > 0 ? &fps : nullptr) ? juce::String() : refused());
    }

    void refresh(const juce::String& error = {})
    {
        bool any = false;
        for (size_t i = 0; i < win.size(); ++i) { win[i]->setToggleState(isOn(i), juce::dontSendNotification); any = any || ours(i); }
        const bool done = nothingLeft();
        optimizeAll.setButtonText(!done ? tx("Tout optimiser") : any ? tx("Tout remettre comme avant") : tx("Déjà optimisé"));
        optimizeAll.setEnabled(!done || any);
        optimizeAll.setAlpha(optimizeAll.isEnabled() ? 1.0f : 0.5f);
        any = false;
        const auto cards = vv::graphicsCards();
        name.setText(cards.isEmpty() ? tx("Carte graphique inconnue") : cards.joinIntoString(tx("  ·  ")), juce::dontSendNotification);
        for (size_t i = 0; i < rows.size(); ++i)
        {
            uint32_t v = 0;
            const auto p = vv::nvidiaRead(vv::nvidiaOptions[i].id, v);
            rows[i]->setVisible(p != vv::Panel::missing);
            rows[i]->setToggleState(p != vv::Panel::missing && v == vv::nvidiaOptions[i].value, juce::dontSendNotification);
            any = any || p != vv::Panel::missing;
        }
        uint32_t fps = 0;
        limit.setVisible(vv::nvidiaRead(vv::nvidiaMaxFps, fps) != vv::Panel::missing);
        limit.set(limits.indexOf((int) fps));
        bool on = false;
        amd.setVisible(vv::amdScaling(on, false) != vv::Panel::missing);
        amd.setToggleState(on, juce::dontSendNotification);
        note.setColour(juce::Label::textColourId, error.isNotEmpty() ? hot : muted);
        note.setText(error.isNotEmpty() ? error
                     : !any && !amd.isVisible() ? tx("Aucun réglage NVIDIA ou AMD trouvé sur ce PC. Le reste marche quand même.")
                     : tx("Un jeu déjà ouvert doit être relancé pour prendre un nouveau réglage de la carte."), juce::dontSendNotification);

        // A screen left at 60 Hz while it can do more is the most common loss of all
        slow = {};
        hz.clear();
        for (auto& m : sortedMonitors())
        {
            const auto now = vv::currentMode(m.device);
            hz.add(juce::String(now.hz));
            for (auto& o : vv::usable(vv::modes(m.device)))
                if (slow.isEmpty() && o.w == now.w && o.h == now.h && o.hz > now.hz + 1 && now == vv::normalMode(m.device)) { slow = m.device; best = o; }
            if (slow == m.device)
                faster.setTooltip(tx("Ton écran ") + screenNumber(m) + tx(" tourne à ") + juce::String(now.hz) + tx(" Hz alors qu'il peut faire ") + juce::String(best.hz) + " Hz.");
        }
        faster.setVisible(slow.isNotEmpty());
        faster.setButtonText(tx("Passer à ") + juce::String(best.hz) + " Hz");
        resized();
        repaint();
    }

    void visibilityChanged() override { if (isVisible()) { timerCallback(); startTimer(1500); } else stopTimer(); }  // measured only while it is looked at
    void timerCallback() override { if (isShowing()) { vv::pcLoad(cpu, ram); repaint(tiles); } }

    void paint(juce::Graphics& g) override
    {
        auto t = tiles.toFloat();
        const float w = (t.getWidth() - 32.0f) / 3.0f;
        const std::tuple<juce::String, juce::String, float> facts[] {
            { tx("Processeur"), juce::String(cpu) + " %", cpu / 100.0f }, { tx("Mémoire"), juce::String(ram) + " %", ram / 100.0f },
            { tx("Écran"), hz.isEmpty() ? juce::String("?") : hz.joinIntoString(" / ") + " Hz", -1.0f } };
        for (auto& [label, value, part] : facts)
        {
            auto r = t.removeFromLeft(w);
            t.removeFromLeft(16.0f);
            paintCard(g, r);
            r = r.reduced(20.0f, 14.0f);
            g.setColour(muted);
            g.setFont(font(12.5f));
            g.drawText(tx(label), r, juce::Justification::topLeft, false);
            g.setColour(text);
            g.setFont(font(22.0f, true));
            g.drawText(value, r.withTrimmedTop(18.0f), juce::Justification::topLeft, false);
            if (part < 0) continue;
            auto bar = r.removeFromBottom(4.0f);
            g.setColour(juce::Colours::white.withAlpha(0.08f));
            g.fillRoundedRectangle(bar, 2.0f);
            g.setColour(part > 0.9f ? hot : cyan);
            g.fillRoundedRectangle(bar.withWidth(juce::jmax(4.0f, bar.getWidth() * part)), 2.0f);
        }
        paintCard(g, left.toFloat());
        paintCard(g, right.toFloat());
    }

    void resized() override
    {
        auto r = getLocalBounds();
        auto head = r.removeFromTop(58);
        week.setBounds(head.removeFromRight(170).withSizeKeepingCentre(170, 50));
        side.setBounds(head.removeFromRight(74 + 180).withSizeKeepingCentre(74 + 180, 40));  // 74: a Choice's title, empty here
        heading.setBounds(head.removeFromTop(36));
        sub.setBounds(head);
        r.removeFromTop(16);
        games.setBounds(r);
        tiles = r.removeFromTop(86);
        faster.setBounds(tiles.withTrimmedLeft(tiles.getWidth() - 160).withHeight(28).translated(-12, 10));  // in the screen's tile
        r.removeFromTop(14);
        auto a = r.removeFromLeft((r.getWidth() - 16) / 2), b = r.withTrimmedLeft(16);
        const int h = juce::jlimit(44, 58, (r.getHeight() - 56) / 6);  // six lines, in the smallest window too
        auto line = [h](juce::Rectangle<int>& box) { return box.removeFromTop(h).withSizeKeepingCentre(box.getWidth(), 38); };
        left = a;
        right = b;
        a = a.reduced(20, 14);
        b = b.reduced(20, 14);
        auto title = a.removeFromTop(28);
        optimizeAll.setBounds(title.removeFromRight(220).expanded(0, 3));
        winTitle.setBounds(title);
        for (auto& s : win) s->setBounds(line(a));
        name.setBounds(b.removeFromTop(28));
        for (auto& s : rows) if (s->isVisible()) s->setBounds(line(b));
        if (limit.isVisible()) limit.setBounds(line(b));
        if (amd.isVisible()) amd.setBounds(line(b));
        b.removeFromTop(6);
        note.setBounds(b.removeFromTop(36));
        const int bottom = juce::jmin(getHeight(), juce::jmax(a.getY(), b.getY()) + 14);
        left.setBottom(bottom);
        right.setBottom(bottom);
    }

    std::function<void(const juce::String&, vv::Mode)> onFaster;
    Pill week { tx("Ta semaine de jeu") };

private:
    friend juce::String (::pcSelfTest)();
    juce::PropertiesFile& props;
    static constexpr size_t kCalm = vv::windowsOptions.size();  // the last switch is VX Optic's own work, not a setting of Windows
    juce::Label heading, sub, winTitle, name, note;
    std::array<std::unique_ptr<Switch>, kCalm + 1> win;
    std::array<bool, kCalm + 1> refusedHere {};
    std::array<std::unique_ptr<Switch>, 4> rows;
    Choice side { {}, { "PC", tx("Jeux") }, [this](int i) { show(i == 1); } };
    GamesView games { props };
    const juce::Array<int> limits { 0, 60, 120, 144, 240 };
    Choice limit { "FPS max", { tx("Non"), "60", "120", "144", "240" }, [this](int i) { setLimit(i); } };
    Switch amd { tx("Mise à l'échelle par la carte") };
    Pill faster { "", Pill::Look::grad };
    Pill optimizeAll { tx("Tout optimiser"), Pill::Look::grad };  // one-click: every Windows game option at once
    juce::String slow;  // screen running below what it can do, and the mode it should have
    vv::Mode best;
    juce::StringArray hz;
    int cpu = 0, ram = 0;
    juce::Rectangle<int> tiles, left, right;
};
}
