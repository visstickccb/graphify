#pragma once
#include "Macros.h"
#include "Screens.h"
#include "Wheel.h"

namespace ui
{
// The quick wheel as it opens over a game; here a click on a slice fills it
struct WheelView : juce::Component, private juce::Timer
{
    void show(std::vector<Deed> list) { deeds = std::move(list); repaint(); }

    void paint(juce::Graphics& g) override { if (!deeds.empty()) drawWheel(g, getLocalBounds().toFloat(), deeds, look, hot, true); }
    void mouseMove(const juce::MouseEvent& e) override
    {
        const auto way = (e.position - getLocalBounds().toFloat().getCentre()) / (0.46f * (float) getWidth());
        const float length = way.getDistanceFromOrigin();
        aim(length > 0.45f && length < 1.05f ? vv::sliceAt(way.x, way.y, kSlices, 0.45f) : -1, way / juce::jmax(1.0f, length));
    }
    void mouseExit(const juce::MouseEvent&) override { aim(-1, {}); }
    void mouseUp(const juce::MouseEvent& e) override { mouseMove(e); if (hot >= 0 && onSlice) onSlice(hot); }

    std::function<void(int slice)> onSlice;

private:
    void aim(int slice, juce::Point<float> to)
    {
        hot = slice;
        gaze = to;
        setMouseCursor(slice >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        startTimerHz(60);
    }
    void timerCallback() override { if (!look.step(hot, gaze)) stopTimer(); repaint(); }
    std::vector<Deed> deeds;
    WheelLook look;
    juce::Point<float> gaze;
    int hot = -1;
};

// The quick wheel on the left, the shortcuts on the right
struct KeysPage : juce::Component, private juce::Timer
{
    static constexpr int kCard = 424;

    KeysPage()
    {
        styleLabel(heading, 22.0f, text, true);
        heading.setText(tx("Raccourcis"), juce::dontSendNotification);
        styleLabel(sub, 13.0f, muted);
        sub.setText(tx("Clique sur une action, puis appuie sur ta touche (avec Ctrl, Alt ou Maj si tu veux) ou sur un bouton de ta souris. Échap retire le raccourci."),
                    juce::dontSendNotification);
        styleLabel(wheelTitle, 17.0f, text, true);
        wheelTitle.setText(tx("Roue rapide"), juce::dontSendNotification);
        styleLabel(wheelHelp, 12.5f, muted, false, juce::Justification::topLeft);
        wheelHelp.setText(tx("En jeu : garde la touche enfoncée, pousse la souris vers une part, relâche. Clique sur une part pour la changer.\nRien ne s'affiche en jeu ? Mets-le en « fenêtré sans bordure »."), juce::dontSendNotification);
        wheelHelp.setMinimumHorizontalScale(1.0f);
        bubbles.detail = tx("Un mot en haut de l'écran après chaque raccourci");
        wheel.onSlice = [this](int i) { if (onSlice) onSlice(i); };
        bubbles.onClick = [this] { if (onChange) onChange(); };
        view.setViewedComponent(&list, false);
        view.setScrollBarsShown(true, false);
        view.setScrollBarThickness(8);
        for (auto* c : { (juce::Component*) &heading, (juce::Component*) &sub, (juce::Component*) &wheelTitle, (juce::Component*) &wheelHelp, (juce::Component*) &wheel,
                         (juce::Component*) &bubbles, (juce::Component*) &view }) addAndMakeVisible(c);
        setWantsKeyboardFocus(true);
    }

    // What can be given a key, in order. The first one, the wheel, has its place in the card
    void setDeeds(const std::vector<Deed>& deeds)
    {
        capturing = -1;
        rows.clear();
        ids.clear();
        for (auto& d : deeds)
        {
            auto r = std::make_unique<Row>();
            const int i = ids.size();
            ids.add(d.id);
            r->deed = d;
            momentary(r->key);
            r->key.onClick = [this, i] { startCapture(i); };
            r->addAndMakeVisible(r->key);
            (i == 0 ? (juce::Component*) this : &list)->addAndMakeVisible(*r);
            rows.push_back(std::move(r));
        }
        refreshKeys();
        resized();
    }

    void refreshKeys()
    {
        for (int i = 0; i < (int) rows.size(); ++i)
        {
            const auto k = keys.count(ids[i]) ? keys.at(ids[i]) : juce::String();
            rows[(size_t) i]->key.setButtonText(k.isNotEmpty() ? k.toUpperCase() : tx("+ Touche"));
            rows[(size_t) i]->key.setToggleState(k.isNotEmpty(), juce::dontSendNotification);
        }
    }

    void startCapture(int i)
    {
        refreshKeys();
        capturing = i;
        rows[(size_t) i]->key.setButtonText(tx("Appuie…"));
        grabKeyboardFocus();
        for (int vk : { 4, 5, 6 }) vv::keyPressed(vk);  // forgets the presses from before
        startTimer(30);
    }

    void take(const juce::String& key)
    {
        if (!juce::isPositiveAndBelow(capturing, ids.size())) return;
        const auto id = ids[std::exchange(capturing, -1)];
        for (auto it = keys.begin(); it != keys.end();) it = it->second == key || it->first == id ? keys.erase(it) : std::next(it);  // one key, one action
        if (key.isNotEmpty()) keys[id] = key;
        refreshKeys();
        if (onChange) onChange();
    }

    bool keyPressed(const juce::KeyPress& k) override
    {
        if (capturing < 0) return false;
        take(k == juce::KeyPress::escapeKey ? juce::String() : k.getTextDescription());
        return true;
    }

    // The mouse's middle and side buttons
    void timerCallback() override
    {
        for (int vk : { 4, 5, 6 }) if (capturing >= 0 && vv::keyPressed(vk)) take(vv::keyName(vk));
        if (capturing < 0) stopTimer();
    }

    void paint(juce::Graphics& g) override { paintCard(g, card.toFloat().reduced(0.5f)); }

    void resized() override
    {
        auto r = getLocalBounds();
        heading.setBounds(r.removeFromTop(34));
        sub.setBounds(r.removeFromTop(22));
        r.removeFromTop(14);
        card = r.removeFromLeft(kCard);
        card.setHeight(juce::jmin(card.getHeight(), 590));
        auto c = card.reduced(22, 18);
        wheelTitle.setBounds(c.removeFromTop(24));
        c.removeFromTop(4);
        wheelHelp.setBounds(c.removeFromTop(52));
        bubbles.setBounds(c.removeFromBottom(38));
        c.removeFromBottom(10);
        if (!rows.empty()) rows.front()->setBounds(c.removeFromBottom(Row::kHeight));
        const int side = juce::jmin(c.getWidth(), c.getHeight() - 8);
        wheel.setBounds(c.withSizeKeepingCentre(side, side));
        r.removeFromLeft(18);
        view.setBounds(r);
        const int w = r.getWidth() - 12;
        list.setSize(w, juce::jmax(0, (int) rows.size() - 1) * Row::kHeight);
        for (int i = 1; i < (int) rows.size(); ++i) rows[(size_t) i]->setBounds(0, (i - 1) * Row::kHeight, w, Row::kHeight);
    }

    struct Row : juce::Component
    {
        static constexpr int kHeight = 50;
        void paint(juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat().withTrimmedRight(174.0f);
            drawDeed(g, deed, r.removeFromLeft(30.0f).withSizeKeepingCentre(22.0f, 22.0f), deed.colour);
            g.setColour(text);
            g.setFont(font(14.0f));
            g.drawText(deed.name, r.withTrimmedLeft(12.0f), juce::Justification::centredLeft, true);
        }
        void resized() override { key.setBounds(getLocalBounds().removeFromRight(164).reduced(0, 6)); }
        Deed deed;
        Pill key { "", Pill::Look::chan };
    };
    std::map<juce::String, juce::String> keys;  // action id -> key description (JUCE KeyPress text, or the name of a mouse button)
    std::function<void()> onChange;
    std::function<void(int slice)> onSlice;
    WheelView wheel;
    Switch bubbles { tx("Bulles en jeu") };
    int capturing = -1;

private:
    juce::Label heading, sub, wheelTitle, wheelHelp;
    juce::Viewport view;
    juce::Component list;
    juce::Rectangle<int> card;
    juce::StringArray ids;
    std::vector<std::unique_ptr<Row>> rows;
};
}
