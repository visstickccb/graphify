#pragma once
#include "ClipEditor.h"
#include "Preview.h"
#include "Live.h"

namespace ui
{
// "Live" tab: the window that live programs film, so that viewers see the filter too
struct LivePage : juce::Component, private juce::Timer
{
    LivePage(juce::PropertiesFile& p, vv::LiveWindow& w) : props(p), window(w)
    {
        styleLabel(heading, 26.0f, text, true);
        heading.setText("Live", juce::dontSendNotification);
        styleLabel(sub, 13.5f, muted);
        sub.setText(tx("Tes viewers voient ton filtre, sur TikTok, Twitch, YouTube ou Discord."), juce::dontSendNotification);
        styleLabel(state, 13.5f, text, false, juce::Justification::topLeft);
        styleLabel(note, 12.5f, muted, false, juce::Justification::topLeft);
        styleLabel(where, 16.0f, text, true);
        where.setText(tx("Comment faire"), juce::dontSendNotification);
        for (auto* l : { &state, &note }) l->setMinimumHorizontalScale(1.0f);
        momentary(open);
        open.onClick = [this] { if (window.isOpen()) window.close(); else start(); show(); };
        shown.setToggleState(props.getBoolValue("liveShown", false), juce::dontSendNotification);
        shown.detail = tx("Sinon elle attend au bord de l'écran : elle est filmée pareil");
        shown.onClick = [this] { props.setValue("liveShown", shown.getToggleState()); window.show(shown.getToggleState()); };
        screens.lit = [this](const juce::String& d) { return d == device(); };
        screens.onPick = [this](const juce::String& d) { props.setValue("liveScreen", d); restart(); };
        for (auto* c : std::initializer_list<juce::Component*> { &heading, &sub, &open, &state, &size, &rate, &shown, &where, &with, &note }) addAndMakeVisible(c);
        addChildComponent(screens);
        with.set(0);
        window.show(shown.getToggleState());
    }

    // The game's screen: the one picked here, else the main one
    juce::String device() const
    {
        const auto wanted = props.getValue("liveScreen");
        juce::String main;
        for (auto& m : vv::monitors())
        {
            if (m.device == wanted) return wanted;
            if (m.primary || main.isEmpty()) main = m.device;
        }
        return main;
    }

    std::function<void()> onStart;  // the look of the moment is needed
    std::function<bool()> filtering;            // is the filter on, on the screen that is filmed?
    std::function<juce::String()> usual;        // the screen that has the filter: the game's

    void start()
    {
        // Nothing picked yet: the filter's own screen, not Windows' main one. Kept, so that it does not change in the middle of a live
        if (const auto d = usual(); d.isNotEmpty() && !props.containsKey("liveScreen")) props.setValue("liveScreen", d);
        if (onStart) onStart();
        failed = !window.open(device(), height(), fps());
        before = 0;
    }
    void restart() { if (window.isOpen()) start(); show(); }

    // The pictures are drawn with the filter of the moment
    void refresh(const vv::Values& v)
    {
        look = v == vv::defaults() ? vv::presetValues(vv::presets[4]) : v;  // nothing set yet: an example
        const auto list = sortedMonitors();
        screens.show(list);
        screens.setVisible(list.size() > 1);
        pictures = {};
        show();
        resized();
    }
    void forget() { pictures = {}; }

    void visibilityChanged() override
    {
        if (isVisible()) startTimer(1000);
        else { stopTimer(); mirror(); forget(); }
    }

    void resized() override
    {
        auto r = getLocalBounds();
        auto head = r.removeFromTop(60);
        open.setBounds(head.removeFromRight(196).withSizeKeepingCentre(196, 50));
        heading.setBounds(head.removeFromTop(36));
        sub.setBounds(head.removeFromTop(22));
        r.removeFromTop(16);
        guide = r.removeFromBottom(172);
        r.removeFromBottom(14);
        phones = r.removeFromRight(juce::jmin(r.getWidth() * 11 / 20, juce::roundToInt((float) r.getHeight() * 1.3f)));
        r.removeFromRight(14);
        panel = r;
        auto p = phones.reduced(20, 16).withTrimmedBottom(30);
        const int wide = juce::jmin(p.getWidth(), p.getHeight() * 16 / 9);
        seen = p.withSizeKeepingCentre(wide, wide * 9 / 16);

        auto c = panel.reduced(22, 18);
        state.setBounds(c.removeFromTop(44));
        c.removeFromTop(8);
        size.setBounds(c.removeFromTop(38));
        c.removeFromTop(8);
        rate.setBounds(c.removeFromTop(38));
        c.removeFromTop(14);
        shown.setBounds(c.removeFromTop(40).withTrimmedLeft(5));  // labels have that margin
        c.removeFromTop(14);
        screens.setBounds(c.getHeight() > 60 ? c.withHeight(juce::jmin(150, c.getHeight())) : juce::Rectangle<int>());

        auto g = guide.reduced(22, 14);
        auto top = g.removeFromTop(38);
        with.setBounds(top.removeFromRight(juce::jmin(460, top.getWidth() * 2 / 3)));
        where.setBounds(top);
        note.setBounds(g.removeFromBottom(20));
        steps = g.withTrimmedTop(12).withTrimmedBottom(6).withTrimmedLeft(5);
        pictures = {};
    }

    void paint(juce::Graphics& g) override
    {
        for (auto& r : { panel, phones, guide }) paintCard(g, r.toFloat());
        if (wasOn) paintMirror(g); else paintPhones(g);
        const auto lines = help();
        auto r = steps.toFloat();
        const float gap = 18.0f, w = (r.getWidth() - 2.0f * gap) / 3.0f;
        for (int i = 0; i < 3; ++i)
        {
            auto c = r.removeFromLeft(w);
            r.removeFromLeft(gap);
            const auto dot = c.removeFromLeft(30.0f).withHeight(30.0f);
            g.setColour(cyan);
            g.fillEllipse(dot);
            g.setColour(dark);
            g.setFont(font(15.0f, true));
            g.drawText(juce::String(i + 1), dot, juce::Justification::centred, false);
            g.setColour(text);
            g.setFont(font(13.5f));
            g.drawFittedText(lines[i], c.withTrimmedLeft(12.0f).toNearestInt(), juce::Justification::topLeft, 4, 1.0f);
        }
    }

private:
    // A small PC starts with the lighter pictures
    static bool small() { return juce::SystemStats::getNumCpus() <= 4; }
    int height() const { return props.getIntValue("liveHeight", small() ? 720 : 1080); }
    int fps() const { return props.getIntValue("liveFps", small() ? 30 : 60); }

    juce::StringArray help() const
    {
        if (app == 2) return { tx("Clique sur « Ouvrir VX Live » en haut."), tx("Dans Discord : partage d'écran, Applications, puis « VX Live »."), tx("Le son du jeu ne passe pas par cette fenêtre : tes amis ont l'image avec le filtre, et ta voix.") };
        if (app == 1) return { tx("Clique sur « Ouvrir VX Live » en haut."), tx("Dans OBS : Sources, +, « Capture de fenêtre », puis la fenêtre « VX Live »."), tx("Retire la capture du jeu : VX Live la remplace, avec ton filtre.") };
        return { tx("Clique sur « Ouvrir VX Live » en haut."), tx("Dans TikTok LIVE Studio : ajoute une source, « Capture de fenêtre », puis choisis « VX Live »."), tx("Retire la capture du jeu : VX Live la remplace, avec ton filtre.") };
    }

    void timerCallback() override
    {
        if (isShowing() && (getTimerInterval() == 1000 || ++ticks % 10 == 0)) show();
        mirror();
        const int next = wasOn && isShowing() ? 100 : 1000;  // often only while there is a picture to keep in its place
        if (next != getTimerInterval()) startTimer(next);
    }

    // The window as viewers get it, over `seen`. Windows draws it above everything of ours: gone as soon as a menu or a panel comes over it
    void mirror()
    {
        auto* top = getTopLevelComponent();
        auto* peer = getPeer();
        const auto r = top->getLocalArea(this, seen);
        bool clear = wasOn && isShowing() && !window.refused();
        for (auto p : { r.getCentre(), r.getTopLeft(), r.getTopRight().translated(-1, 0), r.getBottomLeft().translated(0, -1), r.getBottomRight().translated(-1, -1) })
            clear = clear && top->getComponentAt(p) == this;
        window.mirror(peer != nullptr ? peer->getNativeHandle() : nullptr, clear ? (r.toDouble() * peer->getPlatformScaleFactor()).toNearestInt() : juce::Rectangle<int>());
    }

    void paintMirror(juce::Graphics& g)
    {
        g.setColour(juce::Colours::black);
        g.fillRect(seen);
        g.setFont(font(13.5f));
        g.setColour(juce::Colours::white.withAlpha(0.6f));
        g.drawText(tx("L'image arrive…"), seen, juce::Justification::centred, false);
        g.setColour(cyan);
        g.drawRect(seen.expanded(2), 2);
        g.setColour(text);
        g.setFont(font(13.0f, true));
        g.drawText(tx("Ce que voient tes viewers, en direct"), seen.withY(seen.getBottom() + 8).withHeight(22), juce::Justification::centred, false);
    }

    // Why Windows refuses, and what to do about it
    static juce::String reason(long answer)
    {
        switch ((juce::uint32) answer)
        {
            case 0x887a0004: return tx("Mauvaise carte graphique. Windows, Écran, Graphiques : mets VX Optic en « Économie d'énergie », puis relance-le.");  // DXGI_ERROR_UNSUPPORTED
            case 0x887a0022: return tx("Trop de logiciels copient déjà cet écran. Ferme Medal, un partage Discord ou un autre enregistreur.");              // DXGI_ERROR_NOT_CURRENTLY_AVAILABLE
            default: return tx("Windows ne laisse pas copier cet écran pour l'instant. VX Live réessaie toute seule.") + " (" + juce::String::toHexString((int) answer) + ")";
        }
    }

    void show()
    {
        const bool on = window.isOpen();
        if (on != wasOn) { wasOn = on; repaint(phones); }
        open.setButtonText(on ? tx("Fermer VX Live") : tx("Ouvrir VX Live"));
        open.setToggleState(!on, juce::dontSendNotification);
        size.set(height() > 720 ? 1 : 0);
        rate.set(fps() > 30 ? 1 : 0);
        const int now = window.pictures();
        const bool bad = failed || (on && window.refused() != 0);
        state.setColour(juce::Label::textColourId, bad || (on && !filtering()) ? hot : on ? cyan : muted);
        state.setText(failed ? tx("Windows a refusé d'ouvrir la fenêtre. Réessaie.")
                      : bad ? reason(window.refused())
                      : on && !filtering() ? tx("Ouverte, mais le filtre n'est pas allumé sur cet écran : tes viewers voient le jeu normal.")
                      : on ? tx("Ouverte. Choisis « VX Live » dans ton logiciel de live.") + (before > 0 && now > before ? "\n" + juce::String(now - before) + tx(" images par seconde") : juce::String())
                      : tx("Fermée : rien ne tourne, rien n'est capturé."), juce::dontSendNotification);
        before = on ? now : 0;
        note.setText(tx("Tout ce qui passe sur l'écran du jeu se voit en live, tes messages aussi. Le son ne change pas : garde ta source audio."), juce::dontSendNotification);
        screens.repaint();
    }

    // The same game on two phones: what viewers have today, and with VX Live
    void paintPhones(juce::Graphics& g)
    {
        const auto area = phones.reduced(20, 16).toFloat();
        const float h = juce::jmin(area.getHeight() - 30.0f, (area.getWidth() - 34.0f) * 0.5f * 16.0f / 9.0f), w = h * 9.0f / 16.0f;
        if (h < 60.0f) return;
        const int pw = juce::roundToInt(w), ph = juce::roundToInt(h);
        if (pictures[0].isNull())
        {
            const auto rust = juce::ImageFileFormat::loadFrom(BinaryData::rust_jour_jpg, (size_t) BinaryData::rust_jour_jpgSize).convertedToFormat(juce::Image::RGB);
            juce::Image game(juce::Image::RGB, pw, ph, true, juce::SoftwareImageType());
            {
                juce::Graphics p(game);
                p.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
                p.drawImage(rust, game.getBounds().toFloat(), juce::RectanglePlacement::fillDestination);
            }
            pictures = { game, filtered(game, look) };
        }
        const float x0 = area.getCentreX() - w - 17.0f, y = area.getY() + (area.getHeight() - h - 30.0f) * 0.5f;
        for (int i = 0; i < 2; ++i)
        {
            const auto p = juce::Rectangle<float>(x0 + (float) i * (w + 34.0f), y, w, h);
            juce::Path screen;
            screen.addRoundedRectangle(p, corner(16.0f));
            {
                juce::Graphics::ScopedSaveState s(g);
                g.reduceClipRegion(screen);
                g.drawImageAt(pictures[(size_t) i], juce::roundToInt(p.getX()), juce::roundToInt(p.getY()));
                const auto live = juce::Rectangle<float>(p.getX() + 10.0f, p.getY() + 10.0f, 44.0f, 20.0f);
                g.setColour(juce::Colour(0xfffe2c55));
                g.fillRoundedRectangle(live, 5.0f);
                g.setColour(juce::Colours::white);
                g.setFont(font(11.5f, true));
                g.drawText("LIVE", live, juce::Justification::centred, false);
            }
            g.setColour(i == 1 ? cyan : juce::Colours::white.withAlpha(0.2f));
            g.strokePath(screen, juce::PathStrokeType(2.0f));
            g.setColour(i == 1 ? text : muted);
            g.setFont(font(13.0f, true));
            g.drawText(i == 1 ? tx("Avec VX Live") : tx("Sans"), p.withY(p.getBottom() + 6.0f).withHeight(22.0f), juce::Justification::centred, false);
        }
    }

    juce::PropertiesFile& props;
    vv::LiveWindow& window;
    juce::Label heading, sub, state, note, where;
    Pill open { "", Pill::Look::grad };
    Choice size { tx("Image"), { "720p", "1080p" }, [this](int i) { props.setValue("liveHeight", i == 1 ? 1080 : 720); restart(); } };
    Choice rate { tx("Fluidité"), { tx("30 images/s"), tx("60 images/s") }, [this](int i) { props.setValue("liveFps", i == 1 ? 60 : 30); restart(); } };
    Choice with { {}, { "TikTok LIVE Studio", "OBS", "Discord" }, [this](int i) { app = i; with.set(i); repaint(guide); } };
    Switch shown { tx("Montrer la fenêtre") };
    ScreenMap screens;
    vv::Values look = vv::defaults();
    std::array<juce::Image, 2> pictures;
    juce::Rectangle<int> panel, phones, guide, steps, seen;
    int app = 0, before = 0, ticks = 0;  // before: pictures at the last second
    bool failed = false, wasOn = false;
};
}
