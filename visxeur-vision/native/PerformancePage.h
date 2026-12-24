#pragma once
#include "ClipsPage.h"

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
        sub.setText(tx("Les réglages de Windows et de ta carte graphique qui comptent en jeu. Ils restent après la fermeture."), juce::dontSendNotification);
        styleLabel(winTitle, 16.0f, text, true);
        winTitle.setText("Windows", juce::dontSendNotification);
        styleLabel(name, 16.0f, text, true);
        styleLabel(note, 12.5f, muted, false, juce::Justification::topLeft);
        styleLabel(screenNote, 13.5f, text);
        for (auto* l : { &note, &screenNote }) l->setMinimumHorizontalScale(1.0f);
        momentary(faster);
        faster.setToggleState(true, juce::dontSendNotification);  // filled look
        faster.onClick = [this] { if (onFaster) onFaster(slow, best); };
        momentary(optimizeAll);
        optimizeAll.setToggleState(true, juce::dontSendNotification);  // filled look: the headline action
        optimizeAll.onClick = [this]
        {
            bool allOn = true;
            for (size_t i = 0; i < win.size(); ++i) allOn = allOn && vv::windowsOption((int) i);
            const bool target = !allOn;  // tout déjà activé → tout remettre comme avant ; sinon → tout activer
            bool ok = true;
            for (size_t i = 0; i < win.size(); ++i)
            {
                if (vv::windowsOption((int) i) == target) continue;
                const auto key = "winBefore" + juce::String((int) i);
                auto before = props.getValue(key);
                if (vv::setWindowsOption((int) i, target, before)) { if (target) props.setValue(key, before); }
                else ok = false;
            }
            if (target && slow.isNotEmpty() && onFaster) onFaster(slow, best);  // prend aussi le gain gratuit de rafraîchissement
            refresh(ok ? juce::String() : tx("Windows a refusé ce réglage sur ce PC."));
        };
        addAndMakeVisible(optimizeAll);
        momentary(week);
        for (auto* c : std::initializer_list<juce::Component*> { &heading, &sub, &winTitle, &name, &note, &week }) addAndMakeVisible(c);
        for (auto* c : std::initializer_list<juce::Component*> { &screenNote, &faster, &limit }) addChildComponent(c);
        for (size_t i = 0; i < win.size(); ++i)
        {
            win[i] = std::make_unique<Switch>(tx(vv::windowsOptions[i].label));
            win[i]->detail = tx(vv::windowsOptions[i].detail);
            win[i]->onClick = [this, i]
            {
                const auto key = "winBefore" + juce::String((int) i);
                auto before = props.getValue(key);
                const bool ok = vv::setWindowsOption((int) i, win[i]->getToggleState(), before);
                if (ok) props.setValue(key, before);
                refresh(ok ? juce::String() : tx("Windows a refusé ce réglage sur ce PC."));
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
        bool allOn = true;
        for (size_t i = 0; i < win.size(); ++i) { win[i]->setToggleState(vv::windowsOption((int) i), juce::dontSendNotification); allOn = allOn && vv::windowsOption((int) i); }
        optimizeAll.setButtonText(allOn ? tx("Tout remettre comme avant") : tx("Tout optimiser"));
        const auto cards = vv::graphicsCards();
        name.setText(cards.isEmpty() ? tx("Carte graphique inconnue") : cards.joinIntoString(tx("  ·  ")), juce::dontSendNotification);
        bool any = false;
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
                screenNote.setText(tx("Ton écran ") + screenNumber(m) + tx(" tourne à ") + juce::String(now.hz) + tx(" Hz alors qu'il peut faire ") + juce::String(best.hz) + " Hz.", juce::dontSendNotification);
        }
        screenNote.setVisible(slow.isNotEmpty());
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
        if (slow.isNotEmpty()) paintCard(g, advice.toFloat());
        paintCard(g, left.toFloat());
        paintCard(g, right.toFloat());
    }

    void resized() override
    {
        auto r = getLocalBounds();
        week.setBounds(r.withHeight(58).removeFromRight(170).withSizeKeepingCentre(170, 50));
        heading.setBounds(r.removeFromTop(36));
        sub.setBounds(r.removeFromTop(22));
        r.removeFromTop(16);
        tiles = r.removeFromTop(86);
        r.removeFromTop(14);
        if (slow.isNotEmpty())
        {
            advice = r.removeFromTop(56);
            auto a = advice.reduced(20, 8);
            faster.setBounds(a.removeFromRight(180));
            screenNote.setBounds(a);
            r.removeFromTop(14);
        }
        auto a = r.removeFromLeft((r.getWidth() - 16) / 2), b = r.withTrimmedLeft(16);
        const int h = juce::jlimit(44, 58, (r.getHeight() - 128) / 6);  // six lines on the card's side, in the smallest window too
        auto line = [h](juce::Rectangle<int>& box) { return box.removeFromTop(h).withSizeKeepingCentre(box.getWidth(), 38); };
        left = a;
        right = b;
        a = a.reduced(20, 14);
        b = b.reduced(20, 14);
        winTitle.setBounds(a.removeFromTop(28));
        optimizeAll.setBounds(a.removeFromTop(h).withSizeKeepingCentre(a.getWidth(), 38));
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
    juce::PropertiesFile& props;
    juce::Label heading, sub, winTitle, name, note, screenNote;
    std::array<std::unique_ptr<Switch>, 4> win, rows;
    const juce::Array<int> limits { 0, 60, 120, 144, 240 };
    Choice limit { "FPS max", { tx("Non"), "60", "120", "144", "240" }, [this](int i) { setLimit(i); } };
    Switch amd { tx("Mise à l'échelle par la carte") };
    Pill faster { "", Pill::Look::grad };
    Pill optimizeAll { tx("Tout optimiser"), Pill::Look::grad };  // one-click: every Windows game option at once
    juce::String slow;  // screen running below what it can do, and the mode it should have
    vv::Mode best;
    juce::StringArray hz;
    int cpu = 0, ram = 0;
    juce::Rectangle<int> tiles, advice, left, right;
};
}
