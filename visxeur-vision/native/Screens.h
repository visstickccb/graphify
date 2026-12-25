#pragma once
#include "Icons.h"
#include "Display.h"
#include "Sounds.h"

// Everything that shows the PC's screens: the map, the filter's screen picker and the "Résolution" page
namespace ui
{
// The number is Windows' own (\\.\DISPLAY2 = 2, the one "Identify" shows)
inline juce::String screenNumber(const vv::Monitor& m) { return juce::String(juce::jmax(1, m.device.getTrailingIntValue())); }
inline juce::String sizeText(int w, int h) { return juce::String(w) + tx(" × ") + juce::String(h); }
inline std::vector<vv::Monitor> sortedMonitors()
{
    auto list = vv::monitors();
    std::sort(list.begin(), list.end(), [](auto& a, auto& b) { return a.device.getTrailingIntValue() < b.device.getTrailingIntValue(); });
    return list;
}

// The screens where Windows places them, drawn as monitors
struct ScreenMap : juce::Component
{
    void show(std::vector<vv::Monitor> m) { list = std::move(m); repaint(); }

    std::vector<juce::Rectangle<float>> layout() const
    {
        std::vector<juce::Rectangle<float>> out;
        if (list.empty()) return out;
        juce::Rectangle<int> all;
        for (auto& s : list) all = all.isEmpty() ? juce::Rectangle<int>(s.x, s.y, s.width, s.height) : all.getUnion({ s.x, s.y, s.width, s.height });
        const auto area = getLocalBounds().toFloat().withTrimmedBottom(18.0f);
        const float k = juce::jmin(area.getWidth() / (float) all.getWidth(), area.getHeight() / (float) all.getHeight());
        const float ox = area.getCentreX() - (float) all.getWidth() * k * 0.5f, oy = area.getCentreY() - (float) all.getHeight() * k * 0.5f;
        for (auto& s : list)
            out.push_back(juce::Rectangle<float>(ox + (float) (s.x - all.getX()) * k, oy + (float) (s.y - all.getY()) * k,
                                                 (float) s.width * k, (float) s.height * k).reduced(6.0f));
        return out;
    }

    void paint(juce::Graphics& g) override
    {
        const auto rects = layout();
        if (rects.empty())
        {
            g.setColour(muted);
            g.setFont(font(13.0f));
            g.drawText(tx("Aucun écran trouvé"), getLocalBounds(), juce::Justification::centred);
        }
        for (size_t i = 0; i < rects.size(); ++i)
        {
            const auto r = rects[i];
            const bool on = lit && lit(list[i].device), over = (int) i == hover;
            const auto line = on ? cyan : juce::Colours::white.withAlpha(over ? 0.35f : 0.16f);
            g.setColour(on ? cyan.withAlpha(over ? 0.24f : 0.16f) : juce::Colours::white.withAlpha(over ? 0.07f : 0.03f));
            g.fillRoundedRectangle(r, corner(8.0f));
            g.setColour(line);
            g.drawRoundedRectangle(r, corner(8.0f), on ? 2.0f : 1.2f);
            g.fillRect(r.getCentreX() - 3.0f, r.getBottom(), 6.0f, 7.0f);
            g.fillRoundedRectangle(r.getCentreX() - 18.0f, r.getBottom() + 7.0f, 36.0f, 3.0f, 1.5f);
            g.setColour(on ? text : muted);
            g.setFont(font(juce::jlimit(18.0f, 44.0f, r.getHeight() * 0.42f), true));
            g.drawText(screenNumber(list[i]), r, juce::Justification::centred, false);
        }
    }

    int at(juce::Point<float> p) const
    {
        const auto rects = layout();
        for (size_t i = 0; i < rects.size(); ++i) if (rects[i].contains(p)) return (int) i;
        return -1;
    }
    void setHover(int i)
    {
        if (i == hover) return;
        hover = i;
        setMouseCursor(i >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
    void mouseMove(const juce::MouseEvent& e) override { setHover(at(e.position)); }
    void mouseExit(const juce::MouseEvent&) override { setHover(-1); }
    void mouseUp(const juce::MouseEvent& e) override
    {
        if (const int i = at(e.position); i >= 0 && onPick) { const auto d = list[(size_t) i].device; onPick(d); }
    }

    std::vector<vv::Monitor> list;
    std::function<bool(const juce::String&)> lit;
    std::function<void(const juce::String&)> onPick;
    int hover = -1;
};

// On/off switch with its label on the left
struct Switch : juce::Button
{
    explicit Switch(const juce::String& label) : juce::Button(label) { setClickingTogglesState(true); }

    void buttonStateChanged() override { feel.changed(); }

    void paintButton(juce::Graphics& g, bool, bool) override
    {
        auto r = getLocalBounds().toFloat();
        const auto track = r.removeFromRight(40.0f).withSizeKeepingCentre(40.0f, 22.0f);
        g.setColour(juce::Colours::white.withAlpha(0.13f + 0.07f * feel.over).interpolatedWith(cyan, feel.on));
        g.fillRoundedRectangle(track, 11.0f);
        g.setColour(ui::text.interpolatedWith(dark, feel.on));  // qualified: juce::Button has its own private 'text' member
        const float w = 16.0f + 5.0f * feel.down;  // the knob stretches under the finger
        g.fillRoundedRectangle(track.getX() + 3.0f + (34.0f - w) * feel.on, track.getY() + 3.0f, w, 16.0f, 8.0f);
        g.setColour(ui::text);
        g.setFont(font(13.5f, true));
        g.drawText(getButtonText(), r.withTrimmedRight(8.0f), detail.isEmpty() ? juce::Justification::centredLeft : juce::Justification::topLeft, true);
        if (detail.isEmpty()) return;
        g.setColour(muted);
        g.setFont(font(12.0f));
        g.drawText(detail, r.withTrimmedRight(8.0f), juce::Justification::bottomLeft, true);
    }
    juce::String detail;
    Feel feel { *this };
};

// Which screens get the filter: the map, then one switch per screen
struct ScreensPanel : juce::Component
{
    ScreensPanel(std::function<bool(const juce::String&)> isOn, std::function<void(const juce::String&)> flip, std::function<bool()> linkedCards)
        : on(std::move(isOn)), linked(std::move(linkedCards))
    {
        const auto list = sortedMonitors();
        const auto names = vv::monitorNames();
        styleLabel(title, 16.0f, text, true);
        title.setText(tx("Où mettre le filtre ?"), juce::dontSendNotification);
        addAndMakeVisible(title);
        map.show(list);
        map.lit = on;
        auto pick = [this, flip](const juce::String& d)
        {
            const bool was = on(d);
            flip(d);
            refresh();
            chime(on(d) == was ? vv::Chime::tap : was ? vv::Chime::off : vv::Chime::on);
        };
        map.onPick = pick;
        addAndMakeVisible(map);
        for (auto& m : list)
        {
            const auto it = names.find(m.device);
            auto s = std::make_unique<Switch>(tx("Écran ") + screenNumber(m) + (it != names.end() ? tx("  ·  ") + it->second : juce::String()));
            s->detail = sizeText(m.width, m.height) + (m.primary ? tx("  ·  écran principal") : juce::String());
            s->setClickingTogglesState(false);
            s->getProperties().set("chime", -1);
            s->onClick = [pick, d = m.device] { pick(d); };
            addAndMakeVisible(*s);
            devices.add(m.device);
            rows.push_back(std::move(s));
        }
        styleLabel(note, 12.0f, muted, false, juce::Justification::topLeft);
        note.setMinimumHorizontalScale(1.0f);
        addAndMakeVisible(note);
        refresh();
        setSize(400, 20 + 26 + 12 + 150 + 12 + (int) rows.size() * 52 + 60);
    }

    void refresh()
    {
        for (int i = 0; i < devices.size(); ++i) rows[(size_t) i]->setToggleState(on(devices[i]), juce::dontSendNotification);
        const bool l = linked();
        note.setColour(juce::Label::textColourId, l ? hot : muted);
        note.setText(l ? tx("Ta carte graphique met le même filtre sur tous ses écrans : elle ne permet pas d'en filtrer un seul.")
                       : tx("Clique sur un écran pour mettre ou retirer le filtre. Il en reste toujours au moins un."), juce::dontSendNotification);
        map.repaint();
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(22, 0).withTrimmedTop(18);
        title.setBounds(r.removeFromTop(26));
        r.removeFromTop(12);
        map.setBounds(r.removeFromTop(150));
        r.removeFromTop(12);
        for (auto& s : rows) s->setBounds(r.removeFromTop(52).reduced(4, 8));
        note.setBounds(r.withTrimmedTop(6).withTrimmedBottom(8));
    }

    ScreenMap map;
    juce::Label title, note;
    juce::StringArray devices;
    std::vector<std::unique_ptr<Switch>> rows;
    std::function<bool(const juce::String&)> on;
    std::function<bool()> linked;
};

// A shape (4:3, 16:9...) drawn at its real proportions
struct RatioButton : juce::Button
{
    RatioButton(const juce::String& name, float r, const juce::String& under) : juce::Button(name), ratio(r), detail(under) {}
    void paintButton(juce::Graphics& g, bool over, bool) override
    {
        auto r = getLocalBounds().toFloat().reduced(1.0f);
        const bool on = getToggleState();
        g.setColour(on ? cyan.withAlpha(0.16f) : juce::Colours::white.withAlpha(over ? 0.08f : 0.04f));
        g.fillRoundedRectangle(r, corner(12.0f));
        if (on) { g.setColour(cyan); g.drawRoundedRectangle(r, corner(12.0f), 2.0f); }
        const float h = juce::jmin(26.0f, 58.0f / ratio);
        g.setColour(on ? cyan : muted);
        g.drawRoundedRectangle(r.removeFromTop(50.0f).withTrimmedTop(8.0f).withSizeKeepingCentre(h * ratio, h), 3.0f, 2.0f);
        g.setColour(ui::text);
        g.setFont(font(15.0f, true));
        g.drawText(tx(getButtonText()), r.removeFromTop(20.0f), juce::Justification::centred, false);
        g.setColour(muted);
        g.setFont(font(11.5f));
        g.drawText(detail, r.removeFromTop(18.0f), juce::Justification::centred, false);
    }
    const float ratio;
    const juce::String detail;
};

struct ModeButton : juce::Button
{
    ModeButton(vv::Mode m, const juce::String& t) : juce::Button(sizeText(m.w, m.h)), mode(m), badge(t) {}
    void paintButton(juce::Graphics& g, bool over, bool) override
    {
        const auto r = getLocalBounds().toFloat().reduced(1.0f);
        const bool on = getToggleState();
        g.setColour(on ? cyan.withAlpha(0.16f) : juce::Colours::white.withAlpha(over ? 0.09f : 0.04f));
        g.fillRoundedRectangle(r, corner(12.0f));
        if (on) { g.setColour(cyan); g.drawRoundedRectangle(r, corner(12.0f), 2.0f); }
        const auto t = r.reduced(16.0f, 11.0f);
        g.setColour(ui::text);
        g.setFont(font(16.0f, true));
        g.drawText(getButtonText(), t, juce::Justification::topLeft, false);
        g.setColour(muted);
        g.setFont(font(12.5f));
        g.drawText(juce::String(mode.hz) + " Hz", t, juce::Justification::bottomLeft, false);
        g.setColour(on ? cyan : muted);
        g.setFont(font(11.5f, true));
        g.drawText(badge, t, juce::Justification::bottomRight, false);
    }
    const vv::Mode mode;
    const juce::String badge;
};

// "Résolution" tab: pick a screen, a shape, a size; the screen really changes
struct ResolutionPage : juce::Component
{
    ResolutionPage()
    {
        styleLabel(heading, 26.0f, text, true);
        heading.setText(tx("Résolution"), juce::dontSendNotification);
        styleLabel(sub, 13.5f, muted);
        sub.setText(tx("Change vraiment la résolution de l'écran choisi. VX Optic règle aussi l'étirement de ta carte graphique."), juce::dontSendNotification);
        styleLabel(now, 22.0f, text, true);
        styleLabel(normal, 13.0f, muted);
        styleLabel(help, 12.5f, muted, false, juce::Justification::topLeft);
        help.setMinimumHorizontalScale(1.0f);
        styleLabel(scaleTitle, 13.0f, text, true);
        scaleTitle.setText(tx("Mise à l'échelle (panneau NVIDIA / AMD)"), juce::dontSendNotification);
        scaleTitle.setMinimumHorizontalScale(0.8f);
        addAndMakeVisible(scaleTitle);
        for (auto& [b, s] : scales())
        {
            momentary(*b);
            b->onClick = [this, v = s] { if (onScaling) onScaling(v); };
            addAndMakeVisible(*b);
        }
        momentary(perGame);
        perGame.onClick = [this] { if (onPerGame) onPerGame(device); };
        addAndMakeVisible(perGame);
        help.setText(tx("Dans le jeu, choisis la même résolution, ou le mode fenêtré sans bordure.\n\n"
                        "Ta résolution normale revient quand tu quittes VX Optic ou que tu redémarres le PC."), juce::dontSendNotification);
        momentary(back);
        back.onClick = [this] { if (onRestore) onRestore(device); };
        map.lit = [this](const juce::String& d) { return d == device; };
        map.onPick = [this](const juce::String& d) { device = d; ratio = {}; refresh(); };
        view.setViewedComponent(&grid, false);
        view.setScrollBarsShown(true, false);
        view.setScrollBarThickness(6);
        for (auto* c : std::initializer_list<juce::Component*> { &heading, &sub, &map, &now, &normal, &back, &help, &view }) addAndMakeVisible(c);
    }

    std::array<std::pair<Pill*, int>, 3> scales() { return {{ { &stretched, vv::scaleStretched }, { &ratioKept, vv::scaleRatio }, { &centred, vv::scaleCentred } }}; }

    void refresh()
    {
        for (auto& [b, s] : scales()) b->setToggleState(s == scaling, juce::dontSendNotification);
        const auto list = sortedMonitors();
        map.show(list);
        if (std::none_of(list.begin(), list.end(), [this](auto& m) { return m.device == device; }))
        {
            device = {};
            for (auto& m : list) if (m.primary || device.isEmpty()) device = m.device;
        }
        const auto cur = vv::currentMode(device), own = vv::normalMode(device);
        now.setText(cur.w > 0 ? sizeText(cur.w, cur.h) + tx("  ·  ") + juce::String(cur.hz) + " Hz" : tx("Aucun écran"), juce::dontSendNotification);
        normal.setText(cur == own ? tx("C'est ta résolution normale") : tx("Normale : ") + sizeText(own.w, own.h) + tx(" · ") + juce::String(own.hz) + " Hz",
                       juce::dontSendNotification);
        back.setEnabled(!(cur == own));
        back.setAlpha(cur == own ? 0.4f : 1.0f);
        back.setToggleState(!(cur == own), juce::dontSendNotification);

        const auto modes = vv::usable(vv::modes(device));
        const juce::String ownRatio = vv::ratioOf(own.w, own.h);
        if (ratio.isEmpty()) ratio = vv::ratioOf(cur.w, cur.h);
        shapes.clear();
        sizes.clear();
        for (auto& a : vv::ratios)
        {
            if (std::none_of(modes.begin(), modes.end(), [&](auto& m) { return juce::String(vv::ratioOf(m.w, m.h)) == a.name; })) continue;
            addShape(a.name, a.value, ownRatio == a.name ? tx("normal") : tx("étiré"));
        }
        if (std::any_of(modes.begin(), modes.end(), [](auto& m) { return juce::String(vv::ratioOf(m.w, m.h)) == "Autres"; })) addShape("Autres", 1.5f, tx("étiré"));
        for (auto& m : modes)
        {
            if (ratio != vv::ratioOf(m.w, m.h)) continue;
            const bool isNow = m.w == cur.w && m.h == cur.h;
            auto b = std::make_unique<ModeButton>(m, isNow ? tx("Actuelle") : m.w == own.w && m.h == own.h ? tx("Normale") : juce::String());
            b->setToggleState(isNow, juce::dontSendNotification);
            if (!isNow) b->onClick = [this, m] { if (onApply) onApply(device, m); };
            grid.addAndMakeVisible(*b);
            sizes.push_back(std::move(b));
        }
        resized();
        repaint();
    }

    void addShape(const juce::String& name, float value, const juce::String& under)
    {
        auto b = std::make_unique<RatioButton>(name, value, under);
        b->setToggleState(ratio == name, juce::dontSendNotification);
        // Deferred: refresh() deletes the button being clicked
        juce::Component::SafePointer<ResolutionPage> p(this);
        b->onClick = [p, name] { juce::MessageManager::callAsync([p, name] { if (p != nullptr) { p->ratio = name; p->refresh(); } }); };
        addAndMakeVisible(*b);
        shapes.push_back(std::move(b));
    }

    void paint(juce::Graphics& g) override
    {
        paintCard(g, left.toFloat());
        paintCard(g, right.toFloat());
    }
    void paintOverChildren(juce::Graphics& g) override
    {
        const auto r = perGame.getBounds().toFloat();
        if (locked) drawIcon(g, "lock", { r.getRight() - 27.0f, r.getCentreY() - 7.0f, 14.0f, 14.0f }, gradeFor(2).colour, 1.6f);
    }
    // The games that change the resolution by themselves (Premium)
    void showGames(const juce::StringArray& games, bool isLocked)
    {
        locked = isLocked;
        perGame.setButtonText(games.isEmpty() || locked ? tx("Automatique dans un jeu") : tx("Automatique : ") + (games.size() == 1 ? games[0] : juce::String(games.size()) + tx(" jeux")));
        repaint();
    }

    void resized() override
    {
        auto r = getLocalBounds();
        heading.setBounds(r.removeFromTop(36));
        sub.setBounds(r.removeFromTop(22));
        r.removeFromTop(18);
        left = r.removeFromLeft(juce::jmin(360, r.getWidth() * 2 / 5));
        r.removeFromLeft(16);
        right = r;
        auto l = left.reduced(22, 20);
        map.setBounds(l.removeFromTop(juce::jmin(190, l.getHeight() / 3)));
        l.removeFromTop(14);
        now.setBounds(l.removeFromTop(28));
        normal.setBounds(l.removeFromTop(20));
        l.removeFromTop(12);
        back.setBounds(l.removeFromTop(46).expanded(3, 0));
        l.removeFromTop(4);
        perGame.setBounds(l.removeFromTop(46).expanded(3, 0));
        l.removeFromTop(14);
        scaleTitle.setBounds(l.removeFromTop(20));
        l.removeFromTop(6);
        auto pills = l.removeFromTop(38);
        const int pw = pills.getWidth() / 3;
        for (auto& [b, s] : scales()) b->setBounds(pills.removeFromLeft(pw).reduced(2, 0));
        l.removeFromTop(14);
        help.setBounds(l);
        auto q = right.reduced(22, 20);
        auto row = q.removeFromTop(96);
        const int n = juce::jmax(1, (int) shapes.size()), w = juce::jmin(116, (row.getWidth() - (n - 1) * 10) / n);
        for (auto& s : shapes) { s->setBounds(row.removeFromLeft(w)); row.removeFromLeft(10); }
        q.removeFromTop(18);
        view.setBounds(q);
        const int cols = juce::jmax(1, q.getWidth() / 210), cw = (q.getWidth() - 10 - (cols - 1) * 10) / cols;
        for (int i = 0; i < (int) sizes.size(); ++i) sizes[(size_t) i]->setBounds((i % cols) * (cw + 10), (i / cols) * 78, cw, 68);
        grid.setSize(q.getWidth() - 10, ((int) sizes.size() + cols - 1) / cols * 78);
    }

    juce::String device, ratio;
    int scaling = vv::scaleStretched;
    std::function<void(int)> onScaling;
    std::function<void(const juce::String&, vv::Mode)> onApply;
    std::function<void(const juce::String&)> onRestore, onPerGame;
    Pill perGame { "" };

private:
    bool locked = false;
    juce::Rectangle<int> left, right;
    juce::Label heading, sub, now, normal, help, scaleTitle;
    Pill stretched { tx("Étiré"), Pill::Look::chan }, ratioKept { tx("Proportions"), Pill::Look::chan }, centred { tx("Centré"), Pill::Look::chan };
    ScreenMap map;
    Pill back { tx("Revenir à la normale"), Pill::Look::grad };
    Scroller view;
    juce::Component grid;
    std::vector<std::unique_ptr<RatioButton>> shapes;
    std::vector<std::unique_ptr<ModeButton>> sizes;
};

// "Votre avis compte": 1 to 5 stars and a few words, sent to the Discord by the site
struct ReviewPanel : juce::Component
{
    ReviewPanel()
    {
        styleLabel(title, 18.0f, text, true);
        title.setText(tx("Votre avis compte"), juce::dontSendNotification);
        styleLabel(note, 12.0f, muted, false, juce::Justification::topLeft);
        note.setMinimumHorizontalScale(1.0f);
        note.setText(tx("Ta note, ton message et ton pseudo Discord s'affichent dans #avis-appli."), juce::dontSendNotification);
        words.setMultiLine(true);
        words.setInputRestrictions(500);
        words.setFont(font(14.0f));
        words.setIndents(12, 10);
        words.setTextToShowWhenEmpty(tx("Un mot à ajouter ? (facultatif)"), muted);
        words.setColour(juce::TextEditor::backgroundColourId, juce::Colours::white.withAlpha(0.05f));
        words.setColour(juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
        words.setColour(juce::TextEditor::focusedOutlineColourId, cyan);
        momentary(send);
        send.setToggleState(true, juce::dontSendNotification);
        send.onClick = [this]
        {
            if (stars == 0) { say(tx("Choisis d'abord une note de 1 à 5 étoiles."), hot); return; }
            send.setEnabled(false);
            send.setButtonText(tx("Envoi…"));
            onSend(stars, words.getText().trim());
        };
        for (auto* c : std::initializer_list<juce::Component*> { &title, &note, &words, &send }) addAndMakeVisible(c);
        setSize(360, 300);
    }

    void say(const juce::String& s, juce::Colour c) { note.setColour(juce::Label::textColourId, c); note.setText(s, juce::dontSendNotification); }

    void done(const juce::String& error, bool gift = false)
    {
        if (error.isNotEmpty())
        {
            say(error, hot);
            send.setEnabled(true);
            send.setButtonText(tx("Envoyer"));
            return;
        }
        sent = true;
        send.setButtonText(tx("Merci !"));
        words.setEnabled(false);
        say(gift ? tx("Cadeau : ton Premium est activé !") : tx("Ton avis est publié dans #avis-appli."), cyan);
    }

    juce::Rectangle<float> star(int i) const { return { 20.0f + (float) i * 50.0f, 52.0f, 44.0f, 44.0f }; }

    void paint(juce::Graphics& g) override
    {
        const int shown = hover > 0 ? hover : stars;
        for (int i = 0; i < 5; ++i)
            drawIcon(g, "star", star(i), i < shown ? juce::Colour(0xffffc94d) : juce::Colours::white.withAlpha(0.25f), 1.8f, i < shown);
    }

    int at(juce::Point<float> p) const
    {
        for (int i = 0; i < 5; ++i) if (star(i).expanded(3.0f).contains(p)) return i + 1;
        return 0;
    }
    void mouseMove(const juce::MouseEvent& e) override
    {
        const int h = sent ? 0 : at(e.position);
        setMouseCursor(h > 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        if (h != hover) { hover = h; repaint(); }
    }
    void mouseExit(const juce::MouseEvent&) override { hover = 0; repaint(); }
    void mouseDown(const juce::MouseEvent& e) override
    {
        if (const int s = at(e.position); s > 0 && !sent) { stars = s; repaint(); chime(vv::Chime::page, s - 1); }
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(20, 16);
        title.setBounds(r.removeFromTop(28));
        r.removeFromTop(64);
        send.setBounds(r.removeFromBottom(46).expanded(3, 0));
        note.setBounds(r.removeFromBottom(40));
        words.setBounds(r.withTrimmedBottom(6));
    }

    int stars = 0, hover = 0;
    bool sent = false;
    juce::Label title, note;
    juce::TextEditor words;
    Pill send { tx("Envoyer"), Pill::Look::grad };
    std::function<void(int, const juce::String&)> onSend;
};
} // namespace ui
