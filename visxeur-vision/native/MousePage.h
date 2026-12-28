#pragma once
#include "ClipEditor.h"
#include "Display.h"
#include "Mouse.h"

namespace ui
{
// "Curseur" tab, "Souris" side: the DPI, the polling rate and the battery of a Razer mouse, without Razer's own program
struct MousePage : juce::Component, private juce::Timer
{
    explicit MousePage(juce::PropertiesFile& p) : props(p)
    {
        styleLabel(name, 18.0f, text, true);
        styleLabel(note, 12.5f, muted, false, juce::Justification::topLeft);
        note.setMinimumHorizontalScale(1.0f);
        dpi.slider.setRange(vv::kDpiLow, vv::kDpiHigh, 50.0);
        dpi.slider.setSkewFactorFromMidPoint(1600.0);  // nearly everyone plays between 400 and 3200
        dpi.slider.onValueChange = [this] { quick.set(presets.indexOf((int) dpi.slider.getValue())); startTimer(300); };
        momentary(again);
        again.onClick = [this] { refresh(); };
        momentary(perGame);
        perGame.onClick = [this] { if (onPerGame) onPerGame(); };
        alert.detail = tx("Une bulle à 15 %, même en jeu");
        alert.setToggleState(props.getBoolValue("mouseAlert", true), juce::dontSendNotification);
        alert.onClick = [this] { props.setValue("mouseAlert", alert.getToggleState()); };
        addAndMakeVisible(note);
        for (auto* c : shown()) addChildComponent(c);
        addChildComponent(again);
    }

    std::function<void()> onPerGame, onSeen;  // onSeen: a mouse answered for the first time

    void refresh() { run([] { return true; }, {}); }

    void paint(juce::Graphics& g) override
    {
        paintCard(g, left.toFloat());
        if (now.state != vv::MouseNow::here)
        {
            drawIcon(g, "pointer", left.toFloat().withSizeKeepingCentre(54.0f, 54.0f).translated(0.0f, -70.0f), muted.withAlpha(0.6f), 1.6f);
            return;
        }
        paintCard(g, right.toFloat());
        g.setColour(text);
        g.setFont(font(64.0f, true));
        g.drawText(juce::String((int) dpi.slider.getValue()), big, juce::Justification::centredLeft, false);
        g.setColour(muted);
        g.setFont(font(14.0f, true));
        g.drawText("DPI", big.withTrimmedTop(74), juce::Justification::topLeft, false);
        const bool low = now.battery >= 0 && now.battery <= 15 && !now.charging;
        const auto c = low ? hot : cyan;
        g.setColour(text);
        g.setFont(font(40.0f, true));
        g.drawText(now.battery < 0 ? juce::String("?") : juce::String(now.battery) + " %", charge.withHeight(48), juce::Justification::centredLeft, false);
        g.setColour(muted);
        g.setFont(font(13.0f));
        g.drawText(now.charging ? tx("En charge") : tx("Batterie"), charge.withHeight(48), juce::Justification::centredRight, false);
        auto bar = charge.toFloat().withTrimmedTop(58.0f).withHeight(8.0f);
        g.setColour(juce::Colours::white.withAlpha(0.08f));
        g.fillRoundedRectangle(bar, 4.0f);
        g.setColour(c);
        g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * (float) juce::jlimit(0, 100, now.battery) / 100.0f), 4.0f);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        if (now.state != vv::MouseNow::here)
        {
            left = r;
            auto c = r.withSizeKeepingCentre(juce::jmin(480, r.getWidth() - 60), 150).translated(0, 45);
            note.setJustificationType(juce::Justification::centredTop);
            note.setBounds(c.removeFromTop(80));
            again.setBounds(c.removeFromTop(46).withSizeKeepingCentre(200, 46));
            return;
        }
        note.setJustificationType(juce::Justification::topLeft);
        right = r.removeFromRight(juce::jlimit(300, 400, r.getWidth() * 2 / 5));
        r.removeFromRight(14);
        left = r;
        auto a = left.reduced(26, 22);
        const int gap = a.getHeight() > 430 ? 22 : 10;
        name.setBounds(a.removeFromTop(28).expanded(4, 0));
        a.removeFromTop(gap);
        big = a.removeFromTop(96);
        a.removeFromTop(gap);
        dpi.setBounds(a.removeFromTop(48));
        a.removeFromTop(gap);
        quick.setBounds(a.removeFromTop(38));
        a.removeFromTop(gap / 2);
        rate.setBounds(a.removeFromTop(38));
        a.removeFromTop(gap / 2);
        note.setBounds(a);
        auto b = right.reduced(26, 22);
        charge = b.removeFromTop(74);
        b.removeFromTop(gap);
        alert.setBounds(b.removeFromTop(44));
        b.removeFromTop(gap);
        perGame.setBounds(b.removeFromTop(46));
    }

private:
    std::vector<juce::Component*> shown() { return { &name, &dpi, &quick, &rate, &alert, &perGame }; }

    void timerCallback() override
    {
        stopTimer();
        if (dpi.slider.isMouseButtonDown()) { startTimer(300); return; }
        const int wanted = (int) dpi.slider.getValue();
        if (wanted != now.dpi) run([wanted] { return vv::setMouseDpi(wanted); }, tx("La souris n'a pas pris ce DPI. Bouge-la, puis réessaie."));
    }

    // Off the window's thread, then shows what the mouse says of itself
    void run(std::function<bool()> what, const juce::String& no)
    {
        juce::Thread::launch([self = juce::Component::SafePointer<MousePage>(this), n = ++asked, what = std::move(what), no]
        {
            const bool ok = what();
            const auto seen = vv::readMouse();
            const bool rival = vv::runningPrograms().joinIntoString(" ").containsIgnoreCase("razer");
            juce::MessageManager::callAsync([self, n, ok, seen, rival, no] { if (self != nullptr && self->asked == n) self->show(seen, rival, ok ? juce::String() : no); });
        });
    }

    void show(const vv::MouseNow& seen, bool rival, const juce::String& said)
    {
        now = seen;
        const bool here = now.state == vv::MouseNow::here;
        if (here && !props.getBoolValue("mouseSeen")) { props.setValue("mouseSeen", true); if (onSeen) onSeen(); }
        for (auto* c : shown()) c->setVisible(here);
        again.setVisible(!here);
        name.setText("Razer DeathAdder V3 Pro", juce::dontSendNotification);
        if (here && !isTimerRunning() && !dpi.slider.isMouseButtonDown())
        {
            dpi.slider.setValue(now.dpi, juce::dontSendNotification);
            quick.set(presets.indexOf(now.dpi));
        }
        rate.setVisible(here && now.hz > 0);
        rate.set(rates.indexOf(now.hz));
        note.setColour(juce::Label::textColourId, said.isNotEmpty() ? hot : muted);
        note.setText(said.isNotEmpty() ? said
                     : now.state == vv::MouseNow::none ? tx("Aucune souris Razer branchée. Pour l'instant, seule la DeathAdder V3 Pro est prise en charge.")
                     : now.state == vv::MouseNow::other ? tx("Ton matériel Razer n'est pas encore pris en charge. Pour l'instant, seule la DeathAdder V3 Pro l'est.")
                     : now.state == vv::MouseNow::asleep ? tx("Ta souris dort ou est éteinte. Bouge-la, puis clique sur « Chercher ».")
                     : rival ? tx("Razer Synapse est ouvert : il peut remettre son propre DPI par-dessus. Ferme-le si ça arrive.")
                     : tx("Le réglage est gardé dans la souris, même sur un autre PC."), juce::dontSendNotification);
        resized();
        repaint();
    }

    juce::PropertiesFile& props;
    vv::MouseNow now;
    int asked = 0;
    juce::Label name, note;
    Slide dpi { "DPI" };
    const juce::Array<int> presets { 400, 800, 1200, 1600, 3200 }, rates { 125, 500, 1000 };
    Choice quick { tx("Rapide"), { "400", "800", "1200", "1600", "3200" }, [this](int i) { dpi.slider.setValue(presets[i], juce::sendNotificationSync); } };
    Choice rate { "Hz", { "125", "500", "1000" }, [this](int i) { run([hz = rates[i]] { return vv::setMouseHz(hz); }, tx("La souris n'a pas pris cette fréquence. Bouge-la, puis réessaie.")); } };
    Switch alert { tx("Me prévenir quand elle est faible") };
    Pill perGame { tx("Un DPI par jeu…"), Pill::Look::plain }, again { tx("Chercher"), Pill::Look::grad };
    juce::Rectangle<int> left, right, big, charge;
};
}
