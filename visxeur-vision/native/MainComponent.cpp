#include "MainComponent.h"
#include "BinaryData.h"
#include "Preview.h"
#include "Screens.h"
#include "PerformancePage.h"
#include "GamesPage.h"
#include "ClipsPage.h"
#include "LivePage.h"
#include "PointerPage.h"
#include "CrossPage.h"
#include "MacrosPage.h"
#include "KeysPage.h"
#include "News.h"
#include "Guide.h"
#include "LookPage.h"
#include "WeekPage.h"
#include "Games.h"
#include "Explain.h"
#include "Finder.h"

namespace ui
{
// This app's look: full-width sliders under their name, their track showing what they do to the picture
struct VisionLook : Theme
{
    VisionLook() { dress(); }

    void dress()
    {
        Theme::dress();
        setColour(juce::Slider::textBoxTextColourId, text);
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::white.withAlpha(0.05f));
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::white.withAlpha(0.12f));
        setColour(juce::Slider::textBoxHighlightColourId, magenta.withAlpha(0.35f));
        setColour(juce::TextEditor::textColourId, text);
        setColour(juce::TextEditor::highlightColourId, magenta.withAlpha(0.35f));
        setColour(juce::CaretComponent::caretColourId, cyan);
        setColour(juce::ScrollBar::thumbColourId, juce::Colours::white.withAlpha(0.16f));
    }

    juce::Slider::SliderLayout getSliderLayout(juce::Slider& s) override
    {
        auto r = s.getLocalBounds();
        const auto box = r.removeFromTop(26).removeFromRight(58);
        return { r.reduced(8, 0), box };
    }

    // Only the sliders that are about a colour show it; the others are filled with the accent
    static bool coloured(int id) { return id == vv::hue || id >= vv::temperature; }
    static juce::ColourGradient trackColours(int id, juce::Rectangle<float> t)
    {
        using C = juce::Colour;
        auto two = [&](C a, C b) { return juce::ColourGradient(a, t.getX(), 0, b, t.getRight(), 0, false); };
        const C low = raised.interpolatedWith(text, 0.06f);
        switch (id)
        {
            case vv::hue: { auto g = two(C(0xffff4d4d), C(0xffff4d4d)); for (int i = 1; i < 6; ++i) g.addColour(i / 6.0, C::fromHSV((float) i / 6.0f, 0.7f, 1.0f, 1.0f)); return g; }
            case vv::temperature: { auto g = two(C(0xff3f8cff), C(0xffff9a3d)); g.addColour(0.5, C(0xffd9dbe0)); return g; }
            case vv::tint: { auto g = two(C(0xff3ccf7a), C(0xffe04fd0)); g.addColour(0.5, C(0xffd9dbe0)); return g; }
            case vv::red: return two(low, C(0xffff4d5e));
            case vv::green: return two(low, C(0xff3fd97f));
            default: return two(low, C(0xff4a8dff));
        }
    }

    void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                          juce::Slider::SliderStyle, juce::Slider& s) override
    {
        const float on = s.isEnabled() ? 1.0f : 0.35f;
        const juce::Rectangle<float> track((float) x - 7.0f, (float) y + (float) h * 0.5f - 2.0f, (float) w + 14.0f, 4.0f);
        const int id = s.getProperties().getWithDefault("id", vv::brightness);
        const float zero = (float) x + (float) s.valueToProportionOfLength(s.getDoubleClickReturnValue()) * (float) w;
        if (coloured(id))
        {
            auto grad = trackColours(id, track);
            grad.multiplyOpacity(on);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(track, 2.0f);
        }
        else
        {
            g.setColour(juce::Colours::white.withAlpha(0.12f * on));
            g.fillRoundedRectangle(track, 2.0f);
            g.setColour(cyan.withAlpha(on));
            g.fillRoundedRectangle(id < 0 ? track.withRight(pos) : track.withLeft(juce::jmin(zero, pos)).withRight(juce::jmax(zero, pos)), 2.0f);  // below 0: how strong, from nothing
        }
        g.setColour(juce::Colours::white.withAlpha(0.3f * on));
        g.fillRect(zero - 0.5f, track.getY() - 4.0f, 1.0f, 12.0f);
        g.setColour(s.isEnabled() ? text : juce::Colour(0xff4a4e57));
        g.fillEllipse(pos - 7.0f, track.getCentreY() - 7.0f, 14.0f, 14.0f);
    }

    juce::Label* createSliderTextBox(juce::Slider& s) override
    {
        auto* l = Theme::createSliderTextBox(s);
        l->setFont(font(12.5f, true));
        l->setJustificationType(juce::Justification::centred);
        return l;
    }
};

VisionLook& look()
{
    static VisionLook l;
    return l;
}

struct Card : juce::Component
{
    void paint(juce::Graphics& g) override { paintCard(g, getLocalBounds().toFloat().reduced(0.5f)); }
};

// One line under the picture: is the filter on, and who puts the colours on the screen
struct FilterCard : Card
{
    FilterCard()
    {
        autoApply.setTooltip(tx("Lance VX Optic avec Windows et active le filtre tout de suite"));
        addAndMakeVisible(autoApply);
        help.setFont(font(12.5f, true), false);
        addChildComponent(help);
    }

    // beyond, lost: see Display
    void set(bool isOn, const juce::String& by, const vv::Values& v, float beyond, bool lost)
    {
        const float s = vv::saturationFactor(v);
        juce::String how = std::abs(s - 1.0f) < 0.001f ? tx("Couleurs : saturation et vibrance au neutre")
                         : !isOn ? tx("Couleurs : x") + juce::String(s, 2) + tx(" une fois le filtre activé")
                         : by.isEmpty() ? tx("Couleurs : impossible sur un seul écran avec cette carte graphique")
                         : by == "Windows" ? tx("Couleurs : x") + juce::String(s, 2) + tx(" par Windows, certains jeux en plein écran ne les montrent pas")
                         : tx("Couleurs : x") + juce::String(lost ? s / beyond : s, 2) + tx(" par ta carte ") + by
                               + (lost ? tx(", le maximum avec un écran décoché") : beyond > 1.0f ? tx(" (x2) et Windows, moins fort dans certains jeux") : tx(", jeux en plein écran compris"));
        help.setColour(juce::HyperlinkButton::textColourId, cyan);  // follows the profile
        if (on == isOn && line == how) return;
        if (isOn && !on && !still && isShowing()) { ring = 0.0f; move.start(); }
        on = isOn;
        line = how;
        help.setVisible(on);
        repaint();
    }

    void resized() override
    {
        autoApply.setBounds(getLocalBounds().reduced(20, 10).removeFromRight(210));
        const int x = 52 + juce::GlyphArrangement::getStringWidthInt(font(15.0f, true), title());
        help.setBounds(x, 9, juce::jmin(juce::GlyphArrangement::getStringWidthInt(font(12.5f, true), help.getButtonText()) + 8, autoApply.getX() - x), getHeight() / 2 - 6);
    }

    static juce::String title() { return tx("Filtre actif, remis tout seul pendant tes jeux"); }

    void paint(juce::Graphics& g) override
    {
        Card::paint(g);
        auto r = getLocalBounds().toFloat().reduced(20.0f, 13.0f).withTrimmedRight(230.0f);
        const auto dot = r.removeFromLeft(10.0f).withSizeKeepingCentre(10.0f, 10.0f);
        const auto c = on ? juce::Colour(0xff3fe0a5) : muted.withAlpha(0.6f);
        g.setColour(c);
        g.fillEllipse(dot);
        if (ring < 1.0f)
        {
            g.setColour(c.withAlpha(0.7f * (1.0f - ring)));
            g.drawEllipse(dot.expanded(13.0f * easeOut(ring)), 2.0f);
        }
        r.removeFromLeft(14.0f);
        g.setColour(text);
        g.setFont(font(15.0f, true));
        g.drawText(on ? title() : tx("Filtre arrêté"), r.removeFromTop(r.getHeight() * 0.5f), juce::Justification::centredLeft, true);
        g.setColour(muted);
        g.setFont(font(12.5f));
        g.drawText(line, r, juce::Justification::centredLeft, true);
    }

    bool on = false;
    float ring = 1.0f;
    Motion move { *this, [this](float seconds) { ring = juce::jmin(1.0f, ring + seconds / 0.7f); repaint(getLocalBounds().removeFromLeft(48)); return ring < 1.0f; } };
    juce::String line;
    Switch autoApply { tx("Lancer avec Windows") };
    juce::HyperlinkButton help { tx("Tu ne vois rien ?"), {} };
};

// ---------------------------------------------------------------- Sliders

struct Row : juce::Component
{
    Row(int i, std::function<void(int, float)> onChange) : Row(i, vv::params[(size_t) i], std::move(onChange)) {}
    Row(int i, const vv::Param& p, std::function<void(int, float)> onChange) : id(i)
    {
        styleLabel(name, 13.5f, text.withAlpha(0.9f));
        name.setText(tx(p.label), juce::dontSendNotification);
        slider.setSliderStyle(juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 58, 26);
        slider.getProperties().set("id", id);
        slider.setRange(p.lo, p.hi, id == vv::gamma ? 0.01 : 1.0);
        slider.setDoubleClickReturnValue(true, p.def);
        slider.setValue(p.def, juce::dontSendNotification);
        if (id == vv::hue) slider.setTextValueSuffix(tx("°"));
        slider.setTooltip(id < 0 ? tx("Double-clic : valeur neutre") : helpOf(id) + "\n" + tx("Double-clic : valeur neutre"));
        slider.onValueChange = [this, onChange] { onChange(id, (float) slider.getValue()); };
        // Scrolling the page or passing over a slider must not move it: the wheel only works on the row picked
        // with a click, and a click on the track does not jump to the mouse (only a drag moves the value)
        slider.setScrollWheelEnabled(false);
        slider.setSliderSnapsToMousePosition(false);
        slider.onDragStart = [this] { pick(); };
        name.setInterceptsMouseClicks(false, false);
        addAndMakeVisible(slider);
        addAndMakeVisible(name);
    }

    ~Row() override { if (current == this) current = nullptr; }

    void pick()
    {
        if (current == this) return;
        if (auto* old = current) { old->slider.setScrollWheelEnabled(false); old->repaint(); }
        current = this;
        slider.setScrollWheelEnabled(true);
        repaint();
    }

    void unpick()
    {
        if (current != this) return;
        current = nullptr;
        slider.setScrollWheelEnabled(false);
        repaint();
    }

    void mouseDown(const juce::MouseEvent&) override { pick(); }

    // locked: a click asks for Premium. handled: Vision auto looks after this one
    void hold(bool locked, bool handled)
    {
        name.setText(tx(vv::params[(size_t) id].label) + (handled ? tx("  ·  auto") : juce::String()), juce::dontSendNotification);
        setEnabled(!locked && !handled);
        setInterceptsMouseClicks(!locked, !locked);
        if (!isEnabled()) unpick();
    }

    void paint(juce::Graphics& g) override
    {
        if (current != this) return;
        g.setColour(juce::Colours::white.withAlpha(0.07f));
        g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(0.0f, 1.0f), corner(12.0f));
    }

    void resized() override
    {
        const auto r = getLocalBounds().reduced(10, 4);
        slider.setBounds(r);
        name.setBounds(r.withHeight(26).withTrimmedRight(62));
    }

    static inline Row* current = nullptr;  // the one row the mouse wheel may change
    const int id;
    juce::Label name;
    juce::Slider slider;
};

// One section in a glass card; a click on its header folds it
struct Section : Card
{
    static constexpr int kHead = 50, kRow = 58;

    Section(const vv::Section& s, std::function<void(int, float)> onChange) : name(tx(s.title)), premiumOnly(vv::premiumParam(s.first)), folded(s.first >= vv::shadows), open(folded ? 0.0f : 1.0f)  // the first two open, the rest one click away
    {
        styleLabel(title, 14.5f, text, true);
        title.setText(name, juce::dontSendNotification);
        title.setInterceptsMouseClicks(false, false);
        addAndMakeVisible(title);
        momentary(reset);
        reset.setTooltip(tx("Remettre la section à zéro"));
        reset.onClick = [this]
        {
            for (auto& r : rows) r->slider.setValue(r->slider.getDoubleClickReturnValue(), juce::sendNotificationSync);
        };
        addAndMakeVisible(reset);
        for (int id = s.first; id < s.end; ++id)
        {
            rows.push_back(std::make_unique<Row>(id, onChange));
            addChildComponent(*rows.back());
            rows.back()->setVisible(!folded);
        }
    }

    int preferredHeight() const { return kHead + juce::roundToInt(open * (float) ((int) rows.size() * kRow + 12)); }

    void paint(juce::Graphics& g) override
    {
        Card::paint(g);
        juce::Path chevron;  // right when folded, turned down when open
        const float cx = 30.0f, cy = (float) kHead * 0.5f;
        chevron.startNewSubPath(cx - 2.5f, cy - 5.0f);
        chevron.lineTo(cx + 2.5f, cy);
        chevron.lineTo(cx - 2.5f, cy + 5.0f);
        chevron.applyTransform(juce::AffineTransform::rotation(open * juce::MathConstants<float>::halfPi, cx, cy));
        g.setColour(locked ? muted : cyan);
        g.strokePath(chevron, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(12, 0);
        auto head = r.removeFromTop(kHead);
        reset.setBounds(head.removeFromRight(44).withSizeKeepingCentre(44, 34));
        head.removeFromLeft(32);
        title.setBounds(head);
        for (auto& row : rows) row->setBounds(r.removeFromTop(kRow));
    }

    // Basic account: rows greyed out, and a click anywhere in the card asks for Premium
    void setLocked(bool l)
    {
        locked = premiumOnly && l;
        title.setText(locked ? name + tx("   ·   PREMIUM") : name, juce::dontSendNotification);
        title.setColour(juce::Label::textColourId, locked ? muted : text);
        reset.setEnabled(!locked);
        hold();
    }
    void setAuto(bool a) { handled = a; hold(); }
    void hold()
    {
        for (auto& r : rows) r->hold(locked, handled && std::find(vv::autoParams.begin(), vv::autoParams.end(), r->id) != vv::autoParams.end());
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        if (locked && !e.mouseWasDraggedSinceMouseDown()) { if (onLocked) onLocked(); return; }
        if (e.y < kHead && !e.mouseWasDraggedSinceMouseDown()) fold();
    }

    void fold()
    {
        folded = !folded;
        chime(vv::Chime::tap);
        if (!folded) for (auto& row : rows) row->setVisible(true);
        if (still) step(1.0f); else move.start();
    }

    bool step(float part)
    {
        const float to = folded ? 0.0f : 1.0f;
        open += (to - open) * part;
        if (std::abs(to - open) < 0.004f)
        {
            open = to;
            for (auto& row : rows) row->setVisible(!folded);
        }
        repaint();
        if (onFold) onFold();
        return open != to;
    }

    juce::Label title;
    Pill reset { tx("↺") };
    std::vector<std::unique_ptr<Row>> rows;
    const juce::String name;
    const bool premiumOnly;
    bool folded, locked = false, handled = false;
    float open;  // 0 folded .. 1
    Motion move { *this, [this](float seconds) { return step(towards(seconds, 0.055f)); } };
    std::function<void()> onFold, onLocked;
};

// Vision auto: the logo as an eye that opens with the dark, its switch, and how far it may go
struct VisionCard : Card
{
    static constexpr vv::Param kForce { "force", "Force", 0, 100, 50 };
    static constexpr int kEye = 58, kTop = 84;

    explicit VisionCard(std::function<void(int, float)> onForce) : force(-1, kForce, std::move(onForce))
    {
        on.setTooltip(tx("Le filtre regarde le jeu et règle la lumière à ta place"));
        force.slider.setTooltip(tx("Jusqu'où l'image s'éclaire dans le noir complet"));
        momentary(test);
        test.setTooltip(tx("Un petit jeu d'une minute : trouve les silhouettes dans le noir, la force se règle toute seule"));
        addAndMakeVisible(on);
        addAndMakeVisible(test);
        addChildComponent(force);
    }

    int preferredHeight() const { return kTop + (on.getToggleState() ? Section::kRow + 2 : -8) + 52; }

    // level: -1 dazzled .. 1 in the dark
    void show(float level, const juce::String& what)
    {
        const bool lit = on.getToggleState();
        force.setVisible(lit);
        if (line != what || awake != lit) { line = what; awake = lit; repaint(); }
        target = lit ? level : -1.0f;
        if (std::abs(target - open) > 0.004f) move.start();
    }

    Motion move { *this, [this](float seconds)
    {
        open += (target - open) * towards(seconds, 0.075f);
        if (std::abs(target - open) < 0.004f) open = target;
        repaint(0, 0, kEye + 30, kTop);
        return open != target;
    } };

    void paint(juce::Graphics& g) override
    {
        Card::paint(g);
        auto r = getLocalBounds().toFloat().withHeight((float) kTop).reduced(18.0f, 0.0f);
        drawEye(g, r.removeFromLeft((float) kEye).withSizeKeepingCentre((float) kEye, (float) kEye), open, awake ? cyan : muted.withAlpha(0.45f));
        r.removeFromLeft(16.0f);
        r = r.withTrimmedRight(50.0f).withSizeKeepingCentre(r.getWidth() - 50.0f, 42.0f);
        g.setColour(text);
        g.setFont(font(15.5f, true));
        g.drawText(tx("Vision auto"), r.removeFromTop(22.0f), juce::Justification::centredLeft, true);
        g.setColour(muted);
        g.setFont(font(12.5f));
        g.drawText(line, r, juce::Justification::centredLeft, true);
    }

    void resized() override
    {
        on.setBounds(getWidth() - 18 - 44, 0, 44, kTop);
        force.setBounds(12, kTop - 6, getWidth() - 24, Section::kRow);
        test.setBounds(18, getHeight() - 52, getWidth() - 36, 36);
    }

    Switch on { "" };
    Row force;
    Pill test { tx("Régler pour mes yeux  ·  1 min") };

private:
    juce::String line;
    bool awake = false;
    float open = -1.0f, target = -1.0f;
};

// All the sections stacked, inside a scrolling view
// A click anywhere outside the picked row lets it go (the wheel then scrolls the page again)
struct Unpick : juce::MouseListener
{
    void mouseDown(const juce::MouseEvent& e) override
    {
        if (auto* r = Row::current)
            if (e.eventComponent != r && !r->isParentOf(e.eventComponent)) r->unpick();
    }
};

// Colour blindness: the colours this player mixes up, the same whatever the profile
struct BlindCard : Card
{
    static constexpr int kHeight = 152;

    BlindCard()
    {
        for (int i = 0; i < 4; ++i)
        {
            momentary(pills[(size_t) i]);
            pills[(size_t) i].onClick = [this, i] { chime(vv::Chime::tap); if (onPick) onPick(i); };
            addAndMakeVisible(pills[(size_t) i]);
        }
    }

    void show(int kind, bool everyScreen)
    {
        for (int i = 0; i < 4; ++i) pills[(size_t) i].setToggleState(i == kind, juce::dontSendNotification);
        const char* about[] { "Les couleurs que tu confonds deviennent plus faciles à distinguer.", "Protanopie : le rouge te paraît sombre.",
                              "Deutéranopie : le rouge et le vert se ressemblent.", "Tritanopie : le bleu et le vert se ressemblent." };
        line = tx(about[kind]) + (kind == vv::seesAll ? juce::String() : "\n" + (everyScreen ? tx("Certains jeux en plein écran ne la montrent pas.") : tx("Coche tous tes écrans pour qu'elle s'applique.")));
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        Card::paint(g);
        auto r = getLocalBounds().toFloat().reduced(18.0f, 0.0f);
        g.setColour(text);
        g.setFont(font(14.5f, true));
        g.drawText(tx("Mode daltonien"), r.removeFromTop(50.0f), juce::Justification::centredLeft, true);
        g.setColour(muted);
        g.setFont(font(12.5f));
        g.drawFittedText(line, r.withTrimmedTop(46.0f).withTrimmedBottom(12.0f).toNearestInt(), juce::Justification::topLeft, 3, 1.0f);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(14, 0).withTrimmedTop(48).withHeight(38);
        const int w = r.getWidth() / 4;
        for (auto& p : pills) p.setBounds(r.removeFromLeft(w).reduced(2, 0));
    }

    std::function<void(int)> onPick;
    std::array<Pill, 4> pills { Pill(tx("Non"), Pill::Look::chan), Pill(tx("Rouge"), Pill::Look::chan), Pill(tx("Vert"), Pill::Look::chan), Pill(tx("Bleu"), Pill::Look::chan) };
    juce::String line;
};

// The whole profile, stronger or softer, without touching its settings
struct StrengthCard : Card
{
    static constexpr vv::Param kStrength { "strength", "Intensité du profil", 0, 100, 100 };
    static constexpr int kHeight = Section::kRow + 10;

    explicit StrengthCard(std::function<void(int, float)> onChange) : row(-1, kStrength, std::move(onChange))
    {
        row.slider.setTextValueSuffix(" %");
        row.slider.setTooltip(tx("Trop fort ? Baisse tout le profil d'un coup, ses réglages restent"));
        addAndMakeVisible(row);
    }
    void resized() override { row.setBounds(getLocalBounds().reduced(12, 5)); }
    Row row;
};

struct Editor : juce::Component
{
    Editor(std::function<void(int, float)> onChange, std::function<void(int, float)> onStrength) : strength(std::move(onStrength))
    {
        addAndMakeVisible(strength);
        addAndMakeVisible(blind);
        for (auto& s : vv::sections)
        {
            cards.push_back(std::make_unique<Section>(s, onChange));
            cards.back()->onFold = [this] { resized(); };
            addAndMakeVisible(*cards.back());
        }
    }

    void show(const vv::Values& v)
    {
        for (auto& c : cards)
            for (auto& r : c->rows) r->slider.setValue(v[(size_t) r->id], juce::dontSendNotification);
    }
    void setAuto(bool a) { for (auto& c : cards) c->setAuto(a); }

    void resized() override
    {
        strength.setBounds(0, 0, getWidth(), StrengthCard::kHeight);
        int y = StrengthCard::kHeight + 10;
        for (auto& c : cards)
        {
            c->setBounds(0, y, getWidth(), c->preferredHeight());
            y += c->preferredHeight() + 10;
        }
        blind.setBounds(0, y, getWidth(), BlindCard::kHeight);
        y += BlindCard::kHeight + 10;
        if (getHeight() != y) setSize(getWidth(), y);
    }

    std::vector<std::unique_ptr<Section>> cards;
    StrengthCard strength;
    BlindCard blind;
    Unpick unpick;
};

// ---------------------------------------------------------------- Profiles

// Turns the little sounds on or off
struct SoundButton : juce::Button
{
    SoundButton() : juce::Button(tx("Petits sons")) { setClickingTogglesState(true); getProperties().set("chime", -1); }
    void buttonStateChanged() override { feel.changed(); }
    void paintButton(juce::Graphics& g, bool, bool) override
    {
        const auto r = getLocalBounds().toFloat().reduced(3.0f);
        g.addTransform(feel.press(0.08f));
        g.setColour(juce::Colours::white.withAlpha(0.07f * feel.over));
        g.fillRoundedRectangle(r, 10.0f);
        drawIcon(g, getToggleState() ? "sound" : "mute", r.withSizeKeepingCentre(20.0f, 20.0f), muted.interpolatedWith(ui::text, juce::jmax(feel.over, 0.4f * feel.on)));
    }
    Feel feel { *this };
};

// Takes back the last change; only there when there is one
struct UndoButton : juce::Button
{
    UndoButton() : juce::Button(tx("Annuler")) { setTooltip(tx("Revenir en arrière (Ctrl + Z)")); }
    void buttonStateChanged() override { feel.changed(); }
    void paintButton(juce::Graphics& g, bool, bool) override
    {
        const auto r = getLocalBounds().toFloat().reduced(1.0f);
        g.addTransform(feel.press(0.06f));
        g.setColour(juce::Colours::white.withAlpha(0.06f + 0.06f * feel.over));
        g.fillRoundedRectangle(r, corner(14.0f));
        drawIcon(g, "undo", r.withSizeKeepingCentre(20.0f, 20.0f), muted.interpolatedWith(ui::text, feel.over));
    }
    Feel feel { *this };
};

} // namespace ui

using ui::tx;
using ui::apiError;

// ---------------------------------------------------------------- Helpers

namespace
{
constexpr int kHeader = 56, kRail = 92;
const char* runKey = "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run\\VisxeurVision";

void setAutostart(bool on)
{
#if JUCE_WINDOWS
    if (on)
        juce::WindowsRegistry::setValue(runKey, "\"" + juce::File::getSpecialLocation(juce::File::currentExecutableFile).getFullPathName() + "\" --minimized");
    else
        juce::WindowsRegistry::deleteValue(runKey);
#else
    juce::ignoreUnused(on, runKey);
#endif
}

juce::String customName() { return ui::raw("Personnalisé"); }

juce::var toVar(const vv::Values& v)
{
    auto* o = new juce::DynamicObject();
    for (size_t i = 0; i < v.size(); ++i) o->setProperty(vv::params[i].key, v[i]);
    return o;
}

// Values from a file (imported profiles come from anyone): unknown keys ignored, numbers kept in range
vv::Values fromVar(const juce::var& o)
{
    auto v = vv::defaults();
    for (size_t i = 0; i < v.size(); ++i)
        if (o.hasProperty(vv::params[i].key))
            v[i] = juce::jlimit(vv::params[i].lo, vv::params[i].hi, (float) o[vv::params[i].key]);
    return v;
}

const vv::Preset* findPreset(const juce::String& name)
{
    for (auto& p : vv::presets)
        if (ui::raw(p.name) == name) return &p;
    return nullptr;
}
} // namespace

#include "FluidTest.h"
#include "PcTest.h"

// ---------------------------------------------------------------- MainComponent

juce::Image ui::smallLogo()
{
    return juce::SoftwareImageType().convert(juce::ImageFileFormat::loadFrom(BinaryData::logo_png, (size_t) BinaryData::logo_pngSize)
                                                 .rescaled(128, 128, juce::Graphics::highResamplingQuality));
}

MainComponent::MainComponent()
    : display(juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("VisxeurVision").getChildFile("ramps.txt"))
{
    setOpaque(true);
    ui::wear();
    ui::look().dress();
    juce::LookAndFeel::setDefaultLookAndFeel(&ui::look());
    ui::still = vv::animationsOff();

    juce::PropertiesFile::Options opts;
    opts.applicationName = "VisxeurVision";
    opts.folderName = "VisxeurVision";
    opts.filenameSuffix = ".settings";
    opts.osxLibrarySubFolder = "Application Support";
    props = std::make_unique<juce::PropertiesFile>(opts);
    knownHere = props->containsKey("news");  // the first start leaves it, once its questions were asked
    custom = fromVar(juce::JSON::parse(props->getValue("custom")));
    const auto saved = juce::JSON::parse(props->getValue("profiles"));  // kept alive: the object below belongs to it
    if (auto* list = saved.getArray())
        for (auto& p : *list)
            if (p["name"].toString().isNotEmpty()) user.push_back({ p["name"].toString(), fromVar(p["values"]) });
    const auto softer = juce::JSON::parse(props->getValue("strength"));
    if (auto* o = softer.getDynamicObject())
        for (auto& p : o->getProperties()) strengths[p.name.toString()] = juce::jlimit(0.0f, 1.0f, (float) p.value);
    met.addLines(props->getValue("met"));
    const auto times = juce::JSON::parse(props->getValue("played"));
    if (auto* o = times.getDynamicObject())
        for (auto& day : o->getProperties())
            if (auto* g = day.value.getDynamicObject(); g != nullptr && day.name.toString() >= ui::dayKey(juce::Time::getCurrentTime() - juce::RelativeTime::days(31)))
                for (auto& p : g->getProperties()) played[day.name.toString()][p.name.toString()] = (int) p.value;
    monitorsOff.addLines(props->getValue("monitorsOff"));
    monitorsOff.removeEmptyStrings();
    selected = props->getValue("selected", customName());
    if (!names().contains(selected)) selected = customName();
    values = valuesOf(selected);
    logo = ui::smallLogo();

    ui::styleLabel(brand, 16.0f, ui::text, true);
    brand.setText("VX OPTIC", juce::dontSendNotification);
    brand.setInterceptsMouseClicks(false, false);
    ui::styleLabel(brand, 14.0f, ui::muted, true);
    addAndMakeVisible(brand);
    ui::styleLabel(heading, 26.0f, ui::text, true);
    ui::styleLabel(sub, 13.5f, ui::muted);
    addAndMakeVisible(heading);
    addAndMakeVisible(sub);

    card = std::make_unique<ui::FilterCard>();
    addAndMakeVisible(*card);
    ui::momentary(screensBtn);
    screensBtn.setTooltip(tx("Choisir les écrans filtrés"));
    screensBtn.onClick = [this] { monitorMenu(); };
    addAndMakeVisible(screensBtn);
    ui::momentary(shareBtn);
    shareBtn.setTooltip(tx("Un code, une image ou un fichier pour OBS avec tes réglages"));
    shareBtn.onClick = [this] { shareMenu(); };
    addAndMakeVisible(shareBtn);
    undoBtn = std::make_unique<ui::UndoButton>();
    undoBtn->onClick = [this] { undo(); };
    addChildComponent(*undoBtn);
    setWantsKeyboardFocus(true);  // Ctrl + Z, Ctrl + V
    ui::momentary(power);
    power.getProperties().set("chime", -1);
    power.onClick = [this] { setActive(!active); ui::chime(active ? vv::Chime::start : vv::Chime::stop); };
    addAndMakeVisible(power);
    minBtn.setTooltip(tx("Réduire"));
    minBtn.onClick = [this] { if (auto* w = getPeer()) w->setMinimised(true); };
    maxBtn.setTooltip(tx("Agrandir"));
    maxBtn.onClick = [this] { toggleMaximise(); };
    closeBtn.setTooltip(tx("Fermer"));
    closeBtn.setTooltip(tx("Fermer la fenêtre (le filtre reste actif près de l'horloge)"));
    closeBtn.onClick = [this] { hideToTray(); };
    for (auto* b : { &minBtn, &maxBtn, &closeBtn }) addAndMakeVisible(b);

    profiles = std::make_unique<ui::ProfilesPanel>(ui::CardLook { ui::drawMark, [](const juce::String& n) { return ui::markOf(n).colour; },
        [this](const juce::String& n) { return !account->premium() && vv::premiumPreset(n.toStdString()); } }, tx("Nouveau profil, ou importer un profil"));
    profiles->onSelect = [this](const juce::String& n)
    {
        if (vv::premiumPreset(n.toStdString()) && !account->premium())
        {
            askPremium(tx("Le profil ") + n + tx(" est réservé au Premium."));
            profiles->setNames(names(), selected);
            return;
        }
        select(n);
    };
    profiles->onMenu = [this](const juce::String& n) { profileMenu(n); };
    profiles->add.onClick = [this] { addMenu(); };
    card->autoApply.setToggleState(props->getBoolValue("auto", false), juce::dontSendNotification);
    card->help.onClick = [this] { whyNothing(); };
    card->autoApply.onClick = [this]
    {
        const bool on = card->autoApply.getToggleState();
        props->setValue("auto", on);
        setAutostart(on);
        if (on && !active) setActive(true);
    };
    addAndMakeVisible(*profiles);

    vision = std::make_unique<ui::VisionCard>([this](int, float v)
    {
        if (!account->premium() && v > colourCap())
        {
            vision->force.slider.setValue(v = colourCap(), juce::dontSendNotification);
            if (!std::exchange(askedCap, true))
                askPremium(tx("La force de Vision auto au-dessus de ") + juce::String((int) colourCap()) + tx(" est réservée au Premium."));
        }
        props->setValue("visionForce", v);
        apply();
    });
    vision->on.setToggleState(props->getBoolValue("vision", false), juce::dontSendNotification);
    vision->on.onClick = [this] { setVision(vision->on.getToggleState()); };
    vision->test.onClick = [this] { openSight(); };
    addAndMakeVisible(*vision);
    editor = std::make_unique<ui::Editor>([this](int id, float v) { changed(id, v); }, [this](int, float v) { setStrength(v / 100.0f); });
    editor->setAuto(vision->on.getToggleState());
    editor->blind.onPick = [this](int kind) { setBlind(kind); };
    editorView.setViewedComponent(editor.get(), false);
    editorView.setScrollBarsShown(true, false);
    editorView.setScrollBarThickness(6);
    addAndMakeVisible(editorView);

    shots = std::make_unique<ui::Preview>();
    juce::StringArray files;
    files.addLines(props->getValue("shots"));
    for (auto& f : files)
        if (juce::File(f).existsAsFile()) shots->add(juce::File(f));
    shots->onChange = [this](bool filesChanged) { showPreview(); if (filesChanged) save(); };
    shots->onImport = [this] { importShots(); };
    addAndMakeVisible(*shots);

    forumPage = std::make_unique<ui::ForumPage>(false, true);
    forumPage->onShare = [this](bool) { if (forumPage->kind == ui::ForumPage::clips) selectTab(6); else forumShare(); };
    forumPage->image = [this](const juce::String& p, std::function<void(juce::Image)> done) { account->image(p, done); };
    forumPage->onReload = [this] { forumRefresh(); };
    forumPage->draw = [this](const juce::var& settings) { return thumbnail(settings); };
    forumPage->onInstall = [this](int id, juce::String t, bool)
    {
        if (forumPage->kind == ui::ForumPage::clips) juce::URL(vx::Account::link("/visxeur/clip/" + juce::String(id))).launchInDefaultBrowser();
        else forumInstall(id, t);
    };
    forumPage->onDelete = [this](int id, juce::String t) { forumDelete(id, t); };
    forumPage->call = [this](const juce::String& p, const juce::var& b, std::function<void(int, juce::var)> done) { account->call(p, b, done); };
    forumPage->onError = [this](const juce::String& m) { dialog("Forum", m, { "OK" }); };
    addChildComponent(*forumPage);
    keysPage = std::make_unique<ui::KeysPage>();
    const auto savedKeys = juce::JSON::parse(props->getValue("hotkeys"));  // kept alive: the object below belongs to it
    if (auto* o = savedKeys.getDynamicObject())
        for (auto& p : o->getProperties()) keysPage->keys[p.name.toString()] = p.value.toString();
    keysPage->bubbles.setToggleState(props->getBoolValue("bubbles", true), juce::dontSendNotification);
    keysPage->onChange = [this] { save(); readKeys(); };
    keysPage->onSlice = [this](int i) { sliceMenu(i); };
    addChildComponent(*keysPage);
    slices.addLines(props->getValue("wheel", tx("vision\np:Rust nuit\np:Vif\np:Jeu\ntoggle\nlast\nclip\ncross")));
    wheel.onPick = [this](const juce::String& id) { act(id); };
    resolutionPage = std::make_unique<ui::ResolutionPage>();
    resolutionPage->onApply = [this](const juce::String& d, vv::Mode m) { changeMode(d, m); };
    resolutionPage->onRestore = [this](const juce::String& d) { vv::restoreMode(d); resizedScreens.removeString(d); modeChanged(); };
    resolutionPage->onPerGame = [this] { selectTab(10); };
    addChildComponent(*resolutionPage);
    pointerPage = std::make_unique<ui::PointerPage>(*props);
    pointerPage->onLocked = [this](int shape)
    {
        if (vv::PointerLook::tier(shape) == 1) askPremium(tx("Le curseur Étoile est réservé aux Boosters et au Premium."), 1);
        else askPremium(tx("Le curseur Éclair est réservé au Premium."));
    };
    pointerPage->mouse.onPerGame = [this] { selectTab(10); };
    addChildComponent(*pointerPage);
    resolutionPage->scaling = props->getIntValue("scaling", vv::scaleStretched);
    resolutionPage->onScaling = [this](int s)
    {
        resolutionPage->scaling = s;
        props->setValue("scaling", s);
        for (auto& d : resizedScreens) scale(d);
        modeChanged();
    };
    performancePage = std::make_unique<ui::PerformancePage>(*props);
    performancePage->fps.onTest = [this] { askFps(); };
    performancePage->check.onPost = [this](const juce::Image& img) { savePicture(img, tx("Bilan du PC")); };
    performancePage->culprit.onPost = [this](const juce::Image& img) { savePicture(img, tx("Le coupable")); };
    performancePage->fps.onPost = [this](const juce::Image& img) { savePicture(img, "Test FPS"); };
    performancePage->tune.onAsk = [this](const juce::String& what, std::function<void(bool)> answer)
    {
        dialog(tx("Garder cet overclocking ?"), what + tx(". Sans réponse, ta carte revient comme avant dans 15 secondes."), { tx("Garder"), tx("Annuler") },
               [answer](int r, const juce::StringArray&) { answer(r == 1); }, {}, 15000);
    };
    performancePage->onFaster = [this](const juce::String& d, vv::Mode m) { changeMode(d, m, true); };
    addChildComponent(*performancePage);

    gamesPage = std::make_unique<ui::GamesPage>(*props);
    gamesPage->week.onClick = [this] { openWeek(); };
    gamesPage->played = [this] { return ui::Week(played, juce::Time::getCurrentTime()).games; };
    gamesPage->setFor = [this](const juce::String& game)
    {
        auto in = [&](const std::map<juce::String, juce::String>& all) { const auto it = all.find(game); return it != all.end() ? it->second : juce::String(); };
        const auto m = modes.find(game);
        return ui::GamesPage::Set { in(games), in(cross->linked()), m != modes.end() ? m->second.mode : vv::Mode(), dpis.count(game) > 0 ? dpis.at(game) : 0 };
    };
    gamesPage->linked = [this]
    {
        juce::StringArray all;
        for (auto& g : games) all.addIfNotAlreadyThere(g.first);
        for (auto& g : cross->linked()) all.addIfNotAlreadyThere(g.first);
        for (auto& g : modes) all.addIfNotAlreadyThere(g.first);
        for (auto& g : dpis) all.addIfNotAlreadyThere(g.first);
        return all;
    };
    gamesPage->onPick = [this](int what, const ui::Game& game, juce::Component& from) { pickFor(what, game, from); };
    gamesPage->pictureOf = [this](const juce::String& filter) { return halfThrough(vv::faded(valuesOf(filter), strengthOf(filter))); };
    gamesPage->drawCrosshair = [this](juce::Graphics& g, const juce::String& name, juce::Rectangle<float> r) 
    {
        g.setOpacity(1.0f);
        g.drawImage(scene(false), r, juce::RectanglePlacement::fillDestination);
        cross->drawNamed(g, name, r);
    };
    gamesPage->onAdd = [this] { addGame(); };
    cs2 = std::make_unique<vv::Cs2>(*props);
    cs2->onSay = [self = juce::Component::SafePointer<MainComponent>(this)](const vv::GameSays& said)
    {
        if (self == nullptr || self->cs2 == nullptr || !self->cs2->isOn()) return;
        self->gamesPage->refreshExtra();
        const auto out = self->moments.hear(said, juce::Time::getMillisecondCounterHiRes() / 1000);
        if (out.kills > 0) self->cs2Streak(out.kills);
        if (out.back) { ++self->lives; if (self->killcam != nullptr) self->killcam->leave(); }
        // The fall is part of it
        if (out.died && self->props->getBoolValue("cs2Killcam") && self->recorder.isRunning())
            juce::Timer::callAfterDelay(1200, [self, life = self->lives] { if (self != nullptr && self->lives == life && self->killcam == nullptr) self->replay(); });
    };
    gamesPage->extraFor = [this](const juce::String& program) -> std::unique_ptr<ui::GamesPage::Extra>
    {
        if (program != vv::gameKey("cs2.exe")) return nullptr;
        return std::make_unique<ui::Cs2Panel>(*cs2, *props, [this]
        {
            hearCs2();
            if (cs2->isOn() && !cs2->write()) dialog("CS2", tx("Le dossier de CS2 refuse le fichier. Ouvre Steam une fois, puis réessaie."), { "OK" });
        });
    };
    gamesPage->onRemove = [this](const ui::Game& g)
    {
        dialog(tx("Retirer ") + g.name + " ?", tx("Le jeu reste sur ton PC. VX Optic oublie seulement ce que tu as réglé pour lui."), { tx("Retirer"), tx("Annuler") }, [this, game = g.program](int r, const juce::StringArray&)
        {
            if (r != 1) return;
            games.erase(game);
            save();
            modes.erase(game);
            saveGameModes();
            dpis.erase(game);
            saveGameDpis();
            cross->link(game, {});
            gamesPage->forget(game);
        });
    };
    addChildComponent(*gamesPage);
    clipsPage = std::make_unique<ui::ClipsPage>(*props);
    clipsPage->onChange = [this] { recorderFailed = {}; updateRecorder(); };
    clipsPage->onSave = [this] { saveClip(); };
    hearCs2();
    clipsPage->onReplay = [this] { replay(); };
    clipsPage->ear.onWord = [this](const juce::String&) { if (clipsPage->wordView == nullptr) saveClip(); };
    clipsPage->onLongest = [this] { askPremium(tx("Les clips de 3 minutes sont réservés aux Boosters et au Premium."), 1); };
    clipsPage->onShare = [this](const juce::File& f) { shareClip(f); };
    // The page of the site writes them: the clip only has to be dropped on it
    clipsPage->onCaption = [this](const juce::File& f)
    {
        dialog(tx("Sous-titres TikTok"), tx("La page s'ouvre dans ton navigateur, et ton clip dans son dossier. Glisse-le sur la page : les sous-titres se font tout seuls, sans rien envoyer.")
                   + (props->getBoolValue("clipMic") ? juce::String() : "\n" + tx("Il faut entendre ta voix dans le clip : pour les prochains, allume « Micro » sur cette page.")),
               { tx("Ouvrir"), tx("Annuler") }, [f](int r, const juce::StringArray&)
        {
            if (r != 1) return;
            juce::URL(vx::Account::link("/visxeur/" + tx("soustitres"))).launchInDefaultBrowser();
            juce::Timer::callAfterDelay(1500, [f] { f.revealToUser(); });  // after the page, or it would hide the folder
        });
    };
    clipsPage->onRename = [this](const juce::File& f) { renameClip(f); };
    clipsPage->onReel = [this](const juce::File& f, bool vertical) { makeReel(f, vertical); };
    clipsPage->onEdit = [this](const juce::File& f) { editClip(f); };
    clipsPage->onBestOf = [this] { bestOf(); };
    addChildComponent(*clipsPage);
    livePage = std::make_unique<ui::LivePage>(*props, live);
    livePage->onStart = [this] { shareLook(); };
    livePage->filtering = [this] { return active && lit.count(livePage->device()) > 0; };
    livePage->usual = [this] { return lit.count(gameScreen) > 0 ? gameScreen : lit.empty() || lit.count(livePage->device()) > 0 ? juce::String() : lit.begin()->first; };
    addChildComponent(*livePage);
    macrosPage = std::make_unique<ui::MacrosPage>(*props);
    macrosPage->onRisk = [this](std::function<void()> go)
    {
        dialog(tx("Tu peux te faire bannir"),
               tx("Des jeux comme Rust, Valorant ou CS2 traitent les macros comme de la triche. VX Optic les coupe dans ces jeux pour protéger ton compte. Si tu continues, c'est à tes risques."),
               { tx("Garder la protection"), tx("Activer quand même") }, [go](int r, const juce::StringArray&) { if (r == 2) go(); });
    };
    addChildComponent(*macrosPage);
    // The wheel comes with a key, once, when nothing else uses it
    if (!props->getBoolValue("wheelKey") && !macrosPage->uses(vv::vkOf(juce::KeyPress::F9Key))
        && std::none_of(keysPage->keys.begin(), keysPage->keys.end(), [](auto& k) { return k.second.containsIgnoreCase("F9"); })) keysPage->keys["wheel"] = "F9";
    props->setValue("wheelKey", true);
    if (ui::code)
    {
        rain = std::make_unique<ui::Rain>();
        addAndMakeVisible(*rain);  // under the entries
        prompt = std::make_unique<ui::Prompt>("VX:\\");
        addAndMakeVisible(*prompt);
        brand.setVisible(false);
    }
    const std::tuple<const char*, juce::String, int> bar[] {
        { "sliders", tx("Filtre"), 0 }, { "pad", tx("Jeux"), 10 }, { "cross", tx("Réticule"), 5 }, { "pointer", tx("Curseur"), 9 }, { "clip", "Clips", 6 }, { "live", "Live", 8 }, { "stretch", tx("Résolution"), 3 }, { "gauge", "Performance", 4 },
        { "bolt", "Macros", 7 }, { "keys", tx("Raccourcis"), 2 }, { "chat", "Forum", 1 }, { "star", tx("Votre avis\ncompte"), -1 } };
    for (auto& [icon, label, index] : bar)
    {
        nav.push_back(std::make_unique<ui::NavButton>(icon, label));
        nav.back()->tab = index;
        nav.back()->getProperties().set("chime", (int) nav.size() - 1);
        nav.back()->onClick = [this, i = index] { if (i < 0) reviewPanel(); else selectTab(i); };
        if (index >= 0) nav.back()->setTooltip(tx(ui::explained(index).what));
        if (ui::code) nav.back()->setBufferedToImage(true);  // the rain falls behind: they are not drawn again for it
        addAndMakeVisible(*nav.back());
    }
    nav.back()->tint = juce::Colour(0xffffc94d);

    vx::Account::installCrashHandler();
    account = std::make_unique<vx::Account>(*props);
    account->sendCrash("optic");
    account->onChange = [this] { applyAccount(); };
    account->onMessage = [this](const juce::String& m) { if (sheet != nullptr) sheet->say(m); else dialog(tx("Compte Visxeur"), m, { "OK" }); };
    cross = std::make_unique<ui::CrossPage>(*account);
    cross->dialog = [this](auto& title, auto& message, auto& buttons, auto done, auto& fields) { dialog(title, message, buttons, std::move(done), fields); };
    cross->onPremium = [this](const juce::String& why, int tier) { askPremium(why, tier); };
    cross->onGames = [this] { selectTab(10); };
    cross->onRename = [this](const juce::String& from, const juce::String& to) { renameDeed("x:" + from, "x:" + to); save(); };
    addChildComponent(*cross);
    for (auto& [id, key] : cross->takeKeys())  // the ones it had of its own, unless one here has that key
        if (keysPage->keys.count(id) == 0 && std::none_of(keysPage->keys.begin(), keysPage->keys.end(), [k = key](auto& o) { return o.second == k; })) keysPage->keys[id] = key;
    readKeys();
    static const juce::StringArray kept { "custom", "profiles", "selected", "games", "hotkeys", "wheel", "wheelKey", "bubbles", "sounds", "scaling", "vision", "visionForce", "backdrop", "shown", "blind", "strength", "pointerLook", "onDiscord" };
    auto keep = [](const juce::String& k) { return kept.contains(k) || k.startsWith("macros") || (k.startsWith("clip") && k != "clipScreen"); };  // not what belongs to this PC: screens, files, driver
    backup = std::make_unique<vx::Backup>(*account, "optic", std::vector<vx::Backup::Source> { { props.get(), keep }, { &cross->settings(), keep } });
    backup->beforeSave = [this] { save(); cross->settings(); };
    backup->onFound = [this](juce::Time t, std::function<void(bool)> answer)
    {
        dialog(tx("Tes réglages t'attendent"), tx("Ton compte garde ceux de ton autre PC, du ") + t.formatted(tx("%d/%m à %Hh%M")) + tx(" : profils, réticule, touches, macros et clips. Les mettre ici ?"),
               { tx("Les récupérer"), tx("Garder ceux d'ici") }, [answer](int r, const juce::StringArray&) { if (r > 0) answer(r == 1); });  // closed without an answer: asked again next time
    };
    backup->onRestore = [this]
    {
        props->setValue("resumeOn", active);
        ui::remake(*this, [] { vx::Backup::putBack(); });
    };
    ui::momentary(accountBtn);
    accountBtn.onClick = [this] { accountMenu(); };
    addAndMakeVisible(accountBtn);
    for (auto& c : editor->cards) c->onLocked = [this] { askPremium(tx("Les sections Visibilité, Tonalité et Balance des blancs sont réservées au Premium.")); };
    applyAccount();
    selectTab(std::exchange(backTo, 0));
    pageIn = std::make_unique<ui::PageIn>();
    addChildComponent(*pageIn);
    sounds = std::make_unique<ui::Sounds>();
    sounds->on = props->getBoolValue("sounds", true);
    addMouseListener(sounds.get(), true);  // the window's own clicks: a listener on the whole desktop would make JUCE look at the mouse ten times a second, for ever
    addMouseListener(&editor->unpick, true);
    soundBtn = std::make_unique<ui::SoundButton>();
    soundBtn->setTooltip(tx("Petits sons de l'appli"));
    soundBtn->setToggleState(sounds->on, juce::dontSendNotification);
    soundBtn->onClick = [this]
    {
        props->setValue("sounds", sounds->on = soundBtn->getToggleState());
        ui::chime(vv::Chime::on);
    };
    addAndMakeVisible(*soundBtn);
    addAndMakeVisible(flags);
    skinBtn = std::make_unique<ui::HeadButton>("palette", tx("Changer de thème"));
    skinBtn->onClick = [this] { juce::CallOutBox::launchAsynchronously(std::make_unique<ui::SkinPicker>([this](int tier) { return account->opens(tier); }, [this](const ui::Skin& s) { askPremium(tx("Le thème ") + tx(s.name) + (s.tier == 1 ? tx(" est réservé aux Boosters et au Premium.") : tx(" est réservé au Premium.")), s.tier); }, [this] { reskin(); }), skinBtn->getBounds(), this); };
    addAndMakeVisible(*skinBtn);
    helpBtn = std::make_unique<ui::HeadButton>("help", tx("À quoi sert cette page ?"));
    helpBtn->onClick = [this] { explain(); };
    addAndMakeVisible(*helpBtn);
    findBtn = std::make_unique<ui::HeadButton>("search", tx("Chercher (Ctrl + K)"));
    findBtn->onClick = [this] { find(); };
    addAndMakeVisible(*findBtn);

    // Leftover of the last in-app update (Windows lets a running exe be renamed, not deleted)
    const auto me = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
    me.getSiblingFile(me.getFileNameWithoutExtension() + ".old.exe").deleteFile();
    ui::startMenuEntry("VX Optic (Visxeur)");
    ui::momentary(updateBtn);
    updateBtn.setTooltip(tx("Rechercher une mise à jour"));
    updateBtn.onClick = [this] { if (updateUrl.isNotEmpty()) downloadUpdate(updateUrl, updateVersion); else checkUpdate(true); };
    addAndMakeVisible(updateBtn);
    checkUpdate(false);
    updateTimer.startTimer(60 * 60 * 1000);  // the apps stay open for days in the tray

    select(selected);
    showScreens();
    const bool resume = props->getBoolValue("resumeOn", false);  // filter was on when the update restarted the app
    props->removeValue("resumeOn");
    hdrCut.addTokens(props->getValue("hdrCut"), "|", "");  // the last run ended without giving it back
    setActive(props->getBoolValue("auto", false) || resume);

    const auto savedGames = juce::JSON::parse(props->getValue("games"));  // kept alive: the object below belongs to it
    if (auto* o = savedGames.getDynamicObject())
        for (auto& p : o->getProperties()) games[vv::gameKey(p.name.toString())] = p.value.toString();
    for (auto& line : juce::StringArray::fromLines(props->getValue("gameModes")))
    {
        const auto t = juce::StringArray::fromTokens(line, "|", "");  // exe|screen|w|h|hz: "|" is in no file name
        if (t.size() == 5) modes[vv::gameKey(t[0])] = { t[1], { t[2].getIntValue(), t[3].getIntValue(), t[4].getIntValue() } };
    }
    for (auto& line : juce::StringArray::fromLines(props->getValue("gameDpis")))
        if (const auto t = juce::StringArray::fromTokens(line, "|", ""); t.size() == 2) dpis[vv::gameKey(t[0])] = vv::dpiFrom(t[1].getIntValue());
    dpiOn = dpiReal = props->getValue("dpiBefore").fromFirstOccurrenceOf("|", false, false).getIntValue();  // the last run ended in a game: the player's own comes back
    struct Tray : juce::SystemTrayIconComponent
    {
        explicit Tray(MainComponent& m) : owner(m) {}
        void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) owner.trayMenu(); else owner.showWindow(); }
        MainComponent& owner;
    };
    tray = std::make_unique<Tray>(*this);
    tray->setIconImage(logo, logo);
    tray->setIconTooltip("VX Optic");
   #if JUCE_WINDOWS
    tray->setTopLeftPosition(-16000, -16000);  // its window, never seen: on no screen, JUCE has no refresh of a screen to wait for
   #endif
    newsDue = props->getValue("news") != kNews;
    startTimer(100);
}

void MainComponent::playAlone() { newsDue = false; /* not under it */ fluid = std::make_unique<FluidTest>(*this); }

MainComponent::~MainComponent()
{
    if (fpsQuit != nullptr) *fpsQuit = true;
    fluid = nullptr;
    removeMouseListener(sounds.get());
    removeMouseListener(&editor->unpick);
    for (auto& d : resizedScreens) vv::restoreMode(d);
    vv::calmBackground(false);
    display.off();
    giveHdrBack();
    if (dpiOn > 0 && !dpiBusy && vv::readMouse().dpi == dpiReal && vv::setMouseDpi(props->getIntValue("dpiBefore")) > 0) props->removeValue("dpiBefore");
    save();
    props->saveIfNeeded();
}

// ---------------------------------------------------------------- Profiles and values

juce::StringArray MainComponent::names() const
{
    juce::StringArray list { customName() };
    for (auto& p : vv::presets) list.add(ui::raw(p.name));
    for (auto& [n, v] : user) list.add(n);
    return list;
}

std::pair<juce::String, vv::Values>* MainComponent::findUser(const juce::String& name)
{
    for (auto& u : user)
        if (u.first == name) return &u;
    return nullptr;
}

vv::Values MainComponent::valuesOf(const juce::String& name) const
{
    if (auto* p = findPreset(name)) return vv::presetValues(*p);
    for (auto& [n, v] : user)
        if (n == name) return v;
    return custom;
}

void MainComponent::select(const juce::String& name)
{
    if (name != selected)
    {
        remember();
        previous = selected;
        if (!isMouseButtonDownAnywhere()) shots->soften();  // not under a slider being dragged
    }
    selected = name;
    values = valuesOf(name);
    editor->show(values);
    editor->strength.row.slider.setValue(strengthOf(name) * 100.0f, juce::dontSendNotification);
    // The whole window takes the colour of the profile
    tintTo = ui::skin->accent != 0 ? ui::cyan : ui::markOf(name).colour;  // a theme with its own colour keeps it
    tintFrom = ui::cyan;
    tintSince = juce::Time::getMillisecondCounterHiRes();
    if (ui::still || !isShowing()) tintSince = 0;
    if (tintFrom != tintTo) tinting.start();
    retint();
    profiles->setNames(names(), selected);
    repaint();
    heading.setText(tx(selected), juce::dontSendNotification);
    sub.setText(findPreset(selected) != nullptr ? tx("Profil intégré · un réglage modifié passe dans « Personnalisé »")
                : findUser(selected) != nullptr ? tx("Ton profil · les réglages sont enregistrés dedans")
                                                : tx("Tes réglages · enregistre-les comme profil avec +"),
                juce::dontSendNotification);
    if (allowed() != values)
        sub.setText(tx("Certains réglages de ce profil sont Premium : ils ne s'appliquent pas avec ton grade"), juce::dontSendNotification);
    type("profil ", "profile ", "\"" + tx(selected) + "\"");
    apply();
    save();
}

bool MainComponent::retint()
{
    const float t = (float) (juce::Time::getMillisecondCounterHiRes() - tintSince) / 260.0f;
    if (ui::skin->accent == 0) ui::magenta = ui::cyan = t >= 1.0f ? tintTo : tintFrom.interpolatedWith(tintTo, ui::easeOut(t));
    ui::look().setColour(juce::CaretComponent::caretColourId, ui::cyan);
    repaint();
    return t < 1.0f;
}

// A slider moved: built-in profiles never change, the edit goes to the user's profile or to "Personnalisé"
void MainComponent::changed(int id, float value)
{
    remember();
    const float cap = colourCap();
    if ((id == vv::saturation || id == vv::vibrance) && value > cap)
    {
        value = cap;
        values[(size_t) id] = value;
        editor->show(values);
        if (!askedCap)
        {
            askedCap = true;
            askPremium(tx("La saturation et la vibrance au-dessus de ") + juce::String((int) cap) + tx(" sont réservées au Premium."));
        }
    }
    values[(size_t) id] = value;
    if (auto* u = findUser(selected)) u->second = values;
    else
    {
        custom = values;
        if (selected != customName())
        {
            select(customName());
            return;
        }
    }
    apply();
}

// What reaches the screen: Basic accounts get the free part only, every grade stops at its colour limit; the built-in profiles (except Mode nuit) stay whole
vv::Values MainComponent::allowed() const
{
    const bool freePreset = findPreset(selected) != nullptr && !vv::premiumPreset(selected.toStdString());
    return freePreset ? values : account != nullptr && account->premium() ? vv::capped(values, colourCap()) : vv::basic(values, colourCap());
}

// The same, as strong as the player wants this profile
vv::Values MainComponent::effective() const { return vv::faded(allowed(), strengthOf(selected)); }

float MainComponent::strengthOf(const juce::String& name) const { const auto it = strengths.find(name); return it != strengths.end() ? it->second : 1.0f; }

void MainComponent::setStrength(float s)
{
    remember();
    if (s >= 1.0f) strengths.erase(selected); else strengths[selected] = juce::jmax(0.0f, s);
    editor->strength.row.slider.setValue(s * 100.0f, juce::dontSendNotification);
    apply();
}

// ---------------------------------------------------------------- Undo

MainComponent::Step MainComponent::now() const { return { selected, values, custom, strengthOf(selected) }; }

// Before a change. A slider being dragged, or a whole section reset, is one change
void MainComponent::remember()
{
    const auto t = juce::Time::getMillisecondCounterHiRes();
    if (std::exchange(lastChange, t) > t - 700.0 || undoing) return;
    past.push_back(now());
    if (past.size() > 60) past.erase(past.begin());
    future.clear();
    undoBtn->setVisible(tab == 0);
}

void MainComponent::undo(bool back)
{
    auto &from = back ? past : future, &to = back ? future : past;
    if (from.empty()) return;
    const juce::ScopedValueSetter<bool> busy(undoing, true);
    const auto s = from.back();
    from.pop_back();
    to.push_back(now());
    custom = s.custom;
    if (auto* u = findUser(s.profile)) u->second = s.values;
    else if (!names().contains(s.profile)) user.push_back({ s.profile, s.values });  // it was deleted since
    if (s.strength >= 1.0f) strengths.erase(s.profile); else strengths[s.profile] = s.strength;
    select(s.profile);
    lastChange = 0;
    undoBtn->setVisible(tab == 0 && !past.empty());
}

bool MainComponent::keyPressed(const juce::KeyPress& k)
{
    using M = juce::ModifierKeys;
    if (k == juce::KeyPress('k', M::commandModifier, 0)) { find(); return true; }
    if (tab != 0 || sheet != nullptr || sight != nullptr || guide != nullptr || news != nullptr || look != nullptr || week != nullptr) return false;
    if (k == juce::KeyPress('z', M::commandModifier, 0)) { undo(); return true; }
    if (k == juce::KeyPress('y', M::commandModifier, 0) || k == juce::KeyPress('z', M::commandModifier | M::shiftModifier, 0)) { undo(false); return true; }
    if (k == juce::KeyPress('v', M::commandModifier, 0) && vv::copiedPicture().isValid()) { openLook()->paste(false); return true; }
    return false;
}

// ---------------------------------------------------------------- Copy a look

ui::LookPage* MainComponent::openLook()
{
    if (look != nullptr) return look.get();
    selectTab(0);
    look = std::make_unique<ui::LookPage>(shots->shots, account->premium(), colourCap());
    look->onKeep = [this](const vv::Values& v, int base)
    {
        shots->pick(base);
        adopt(tx("Mon look"), toVar(v));
        if (!active) setActive(true);
    };
    look->onBrowse = [this]
    {
        chooser = std::make_unique<juce::FileChooser>(tx("Copier un look"), juce::File::getSpecialLocation(juce::File::userPicturesDirectory), "*.png;*.jpg;*.jpeg");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& fc)
        {
            if (look != nullptr && fc.getResult() != juce::File()) look->use(fc.getResult());
        });
    };
    look->onClose = [self = juce::Component::SafePointer<MainComponent>(this)]
    {
        juce::MessageManager::callAsync([self]
        {
            if (self == nullptr) return;
            self->look = nullptr;
            self->comparing = false;
            if (self->active) self->glide();
        });
    };
    comparing = true;  // its pictures show the look themselves
    if (active) glide();
    appear(*look);
    look->grabKeyboardFocus();
    return look.get();
}

// A picture dropped on the window: its look, or a scene to see the filter on. A profile file is added
bool MainComponent::isInterestedInFileDrag(const juce::StringArray& files)
{
    return files.size() == 1 && juce::File(files[0]).hasFileExtension("png;jpg;jpeg;vxvision") && sheet == nullptr && sight == nullptr && guide == nullptr && news == nullptr && week == nullptr;
}
void MainComponent::fileDragEnter(const juce::StringArray&, int, int) { if (look != nullptr) look->setOver(true); }
void MainComponent::fileDragExit(const juce::StringArray&) { if (look != nullptr) look->setOver(false); }
void MainComponent::filesDropped(const juce::StringArray& files, int, int)
{
    const juce::File f(files[0]);
    if (f.hasFileExtension("vxvision")) { readProfile(f); return; }
    if (look != nullptr) { look->setOver(false); look->use(f); return; }
    dialog(tx("Que faire de cette image ?"), tx("Copier ses couleurs sur ton jeu, ou voir le filtre dessus."), { tx("Copier son look"), tx("Voir le filtre dessus"), tx("Annuler") },
           [this, f](int r, const juce::StringArray&)
           {
               if (r == 1) openLook()->use(f);
               if (r == 2) { selectTab(0); addShots({ f }); }
           });
}

// Saturation and vibrance limit of this account
float MainComponent::colourCap() const { return account != nullptr ? account->colours() : 50.0f; }

// What Premium opens, in the account window: with this account's own limit (Streamer and Staff stop lower)
juce::String MainComponent::premiumPerk() const
{
    return tx("Couleurs jusqu'à ") + juce::String(account->premium() ? (int) colourCap() : 150) + tx(", automatique par jeu, forum");
}

// A slider being dragged asks for this at every move of the mouse. The picture follows once per refresh of the screen, the filter 40 times a second
void MainComponent::apply()
{
    if (!refresh.isTimerRunning()) refresh.startTimer(25);
    preview.start();
}

void MainComponent::send()
{
    refresh.stopTimer();
    if (active) glide();
    saving.startTimer(500);
}

void MainComponent::flush()
{
    send();
    showPreview();
}

// How far Vision auto may go: 0..1, the same limits as the saturation
float MainComponent::reach() const { return (float) vision->force.slider.getValue() / 100.0f; }

// What each chosen screen must show. Only the game's own screen follows its light, unless the card has one light for them all
std::map<juce::String, vv::Values> MainComponent::wanted() const
{
    std::map<juce::String, vv::Values> all;
    const bool shown = active && !comparing;
    const auto v = shown ? effective() : vv::defaults();
    const bool moving = shown && vision->on.getToggleState();
    for (auto& d : devices()) all[d] = moving ? vv::seen(v, d == gameScreen || display.shared() ? adapt.level : 0.0f, reach()) : v;
    return all;
}

// A new filter: its colours at once, its light over a fifth of a second
void MainComponent::glide()
{
    auto to = wanted();
    for (auto it = lit.begin(); it != lit.end();) it = to.count(it->first) ? std::next(it) : lit.erase(it);
    for (auto& [d, v] : to) v = vv::toward(lit.emplace(d, vv::defaults()).first->second, v, 0.0f);
    // The colours go through the driver, which takes its time: only when they change. The light alone is for follow()
    const int eyes = active && !comparing ? blind() : vv::seesAll;
    std::map<juce::String, vv::Matrix> colours;
    for (auto& [d, v] : to) colours[d] = vv::matrix(v);
    if (!display.isOn() || colours != inked || display.blind != eyes)
    {
        display.blind = eyes;
        display.apply(to);
        inked = std::move(colours);
    }
    settling = true;
    moved = juce::Time::getMillisecondCounterHiRes();
    light.startTimer(16);
}

void MainComponent::follow()
{
    const auto now = juce::Time::getMillisecondCounterHiRes();
    const float dt = (float) juce::jlimit(0.001, 0.1, (now - moved) / 1000.0);
    moved = now;
    adapt.step(dt);
    bool there = adapt.level == adapt.target;
    for (auto& [d, to] : wanted())
    {
        auto& v = lit.emplace(d, vv::defaults()).first->second;
        if (v == to) continue;
        v = vv::toward(v, to, 1.0f - std::exp(-dt / 0.055f));
        if (!display.tone(d, v)) refused = true;
        there = there && v == to;
    }
    shareLook();
    if (!there) return;
    light.stopTimer();
    if (!std::exchange(settling, false)) return;  // Vision auto's own moves need nothing more
    if (!active) { display.off(); lit.clear(); shareLook(); showPreview(); return; }
    if (!display.apply(wanted())) askUnlock();
    tellLinked();
    showPreview();
}

// "VX Live" shows its viewers what the player's screen shows
void MainComponent::shareLook()
{
    const auto it = lit.find(livePage->device());
    live.look(it != lit.end() ? vv::uncopied(it->second, display.copied()) : vv::defaults());
}

// Nothing is drawn while the window is in the tray: the timer catches up when it comes back
void MainComponent::showPreview()
{
    previewDirty = !isShowing();
    if (previewDirty || account == nullptr) return;
    const auto v = effective();
    const bool automatic = vision->on.getToggleState();
    shots->blind = active ? vv::seesAll : blind();
    const float need = vv::need(shots->light);  // of the picture, darkened or not by its slider
    // With the filter on, the picture already goes through it: only what Vision auto would add is drawn
    shots->show(!automatic ? v : vv::seen(active ? vv::defaults() : v, need, reach()), active && (!automatic || need == 0.0f));
    card->set(active, display.colourBy(), v, display.beyond(), display.lost());
    const bool inGame = active && game.isNotEmpty();
    const float level = inGame ? adapt.level : need;
    vision->show(automatic ? level : 0.0f, !automatic ? tx("Suit la lumière du jeu, tout seul")
                                           : level > 0.02f ? (level > 0.6f ? tx("Il fait nuit : ") : tx("Il fait sombre : ")) + tx("filtre à ") + juce::String(juce::roundToInt(level * reach() * 100.0f)) + " %"
                                           : level < -0.02f ? tx("Ça éblouit : lumière baissée") : inGame ? tx("Il fait jour : rien à corriger") : tx("Il fait jour : l'image reste intacte"));
}

int MainComponent::blind() const { return juce::jlimit(0, 3, props->getIntValue("blind")); }

void MainComponent::setBlind(int kind)
{
    props->setValue("blind", kind);
    showScreens();
    apply();
}

void MainComponent::setVision(bool on)
{
    vision->on.setToggleState(on, juce::dontSendNotification);
    props->setValue("vision", on);
    editor->setAuto(on);
    resized();
    apply();
    if (!on || !isShowing() || !juce::Process::isForegroundProcess()) return;
    if (shots->hour == 0.0f && vv::need(shots->light) != 0.0f) shots->pick(1);  // the demonstration starts in daylight
    shots->playNight();
}

// The vision test takes the place of the page, and the filter off the screen: the test draws it itself
void MainComponent::openSight()
{
    if (sight != nullptr) return;
    sight = std::make_unique<ui::SightPage>(account->premium() ? 100.0f : colourCap(), [this](float force)
    {
        vision->force.slider.setValue(force, juce::dontSendNotification);
        props->setValue("visionForce", force);
        setVision(true);
    },
    [this] { askPremium(tx("La force idéale pour tes yeux dépasse ce que permet ton compte.")); });
    sight->onClose = [self = juce::Component::SafePointer<MainComponent>(this)]
    {
        juce::MessageManager::callAsync([self]
        {
            if (self == nullptr) return;
            self->sight = nullptr;
            self->comparing = false;
            if (self->active) self->glide();
        });
    };
    comparing = true;
    if (active) glide();
    appear(*sight);
    sight->grabKeyboardFocus();
}

// After an update, or the first time: what the app can do since then
void MainComponent::openNews(bool newcomer)
{
    if (news != nullptr) return;
    props->setValue("news", kNews);
    const auto& wheelKey = keysPage->keys["wheel"];
    news = std::make_unique<ui::NewsPage>(newcomer ? tx("Bienvenue dans VX Optic") : tx("Du nouveau dans VX Optic"), newcomer ? tx("Quatre choses à essayer pour commencer.") : tx("Voilà ce que tu peux faire maintenant."),
        !newcomer ? std::vector<ui::NewsPage::Item> {
            { ui::NewsPage::culprit, tx("Ton jeu lague ? Voilà le coupable"), tx("Après chaque partie, VX Optic te dit quel programme ou quelle coupure a gêné ton jeu, et quoi faire."), tx("Voir la page"), [this] { selectTab(4); performancePage->show(ui::PerformancePage::itsCulprit); } },
            { ui::NewsPage::kills, tx("CS2 : 3 kills, clip gardé"), tx("CS2 prévient VX Optic, par la voie officielle de Valve : tes gros rounds se gardent tout seuls, et ta mort passe en killcam."), tx("Voir mes jeux"), [this] { selectTab(10); } },
            { ui::NewsPage::again, "Killcam", tx("Tu meurs ? Appuie sur F11 : tes dernières secondes repassent au ralenti, par-dessus le jeu."), tx("Voir mes clips"), [this] { selectTab(6); } },
            { ui::NewsPage::best, tx("Le best-of de ta partie"), tx("Garde au moins 2 clips en jouant. Tu fermes le jeu : la vidéo se monte toute seule, sur le rythme, prête pour TikTok."), tx("Voir mes clips"), [this] { selectTab(6); } } }
        : std::vector<ui::NewsPage::Item> {
            { ui::NewsPage::vision, tx("Vision auto"), tx("Le filtre suit la lumière du jeu : il s'ouvre dans le noir et se retire en plein jour."), tx("Activer"), [this] { selectTab(0); setVision(true); if (!active) setActive(true); } },
            { ui::NewsPage::test, tx("Test de vision"), tx("Trouve les silhouettes cachées pendant une minute. La force se règle pour tes yeux."), tx("Faire le test"), [this] { selectTab(0); openSight(); } },
            { ui::NewsPage::wheel, tx("Roue rapide"), (wheelKey.isEmpty() ? tx("Une touche") : tx("Garde ") + wheelKey.toUpperCase()) + tx(" enfoncée en jeu, pousse la souris, relâche : c'est changé, sans quitter la partie."), tx("Choisir mes parts"), [this] { selectTab(2); } },
            { ui::NewsPage::reel, tx("Vidéo TikTok"), tx("Un clip devient une vidéo verticale : en haut sans le filtre, en bas avec."), tx("Voir mes clips"), [this] { selectTab(6); } } },
        wheelDeeds(), reach());
    news->onClose = [self = juce::Component::SafePointer<MainComponent>(this)] { juce::MessageManager::callAsync([self] { if (self != nullptr) self->news = nullptr; }); };
    appear(*news);
    news->grabKeyboardFocus();
}

// Three questions for someone new (or from the "+" of the profiles): game, screen, day or night. The answers set the filter
void MainComponent::openGuide()
{
    if (guide != nullptr) return;
    props->setValue("news", kNews);
    guide = std::make_unique<ui::GuidePage>(reach());
    guide->onLeave = [self = juce::Component::SafePointer<MainComponent>(this)](bool kept, ui::GuidePage::Next next)
    {
        juce::MessageManager::callAsync([self, kept, next]
        {
            if (self == nullptr || self->guide == nullptr) return;
            const auto g = std::move(self->guide);
            self->comparing = false;
            if (!kept) { if (self->active) self->glide(); return; }
            self->monitorsOff.clear();
            if (g->screen.isNotEmpty()) for (auto& m : vv::monitors()) if (m.device != g->screen) self->monitorsOff.add(m.device);
            self->showScreens();
            self->selectTab(0);
            self->select(ui::raw(g->start().profile));
            self->setVision(g->start().vision);
            self->setActive(true);
            if (next == ui::GuidePage::test) self->openSight();
            if (next == ui::GuidePage::tour) self->openNews(true);
        });
    };
    comparing = true;  // its pictures show the filter themselves
    if (active) glide();
    appear(*guide);
    guide->grabKeyboardFocus();
}

// Vision auto: while a game fills the screen, its light is looked at three times a second. A film in a browser is left alone
void MainComponent::watchLight()
{
    if (fpsQuit != nullptr) return eye.watch({});  // the test needs the screen's only copy: the filter stays as it is meanwhile
    const bool on = active && vision->on.getToggleState() && game.isNotEmpty() && !game.startsWith("Chrome_WidgetWin") && !game.startsWith("MozillaWindowClass")
                    && devices().contains(gameScreen);
    eye.watch(on ? gameScreen : juce::String());
    vv::Light l;
    if (!on) adapt.look(0);
    else if (eye.look(l) && l.bright > 1) adapt.look(vv::need(l));  // a black screen (loading) says nothing
    if (adapt.level == adapt.target || light.isTimerRunning()) return;
    moved = juce::Time::getMillisecondCounterHiRes();
    light.startTimer(33);
}

// Said once per launch: on some cards one ramp drives every screen, so a single screen can't be filtered alone
void MainComponent::tellLinked()
{
    if (!active || !display.linked() || askedLinked) return;
    askedLinked = true;
    dialog(tx("Un seul écran : pas possible ici"),
           tx("Ta carte graphique applique le filtre à tous ses écrans en même temps, même ceux que tu as décochés. "
              "C'est son pilote qui fonctionne comme ça : VX Optic ne peut pas filtrer un seul écran sur ce PC."),
           { "OK" });
}

void MainComponent::setActive(bool on)
{
    if (barred) { wasOn = on; return; }
    if (on != active) shots->soften();
    active = on;
    if (on || display.isOn()) glide();
    if (on)
    {
        const auto hdr = vv::hdrOn(devices());
        if (!hdr.isEmpty() && props->getBoolValue("hdrCuts")) cutHdr(hdr);
        else if (!hdr.isEmpty() && !askedHdr) offerHdr(hdr);
    }
    power.setButtonText(on ? tx("Arrêter le filtre") : tx("Activer le filtre"));
    power.setToggleState(!on, juce::dontSendNotification);
    showPreview();
    type(on ? "filtre --on" : "filtre --off", on ? "filter --on" : "filter --off");
}

void MainComponent::offerHdr(const juce::StringArray& screens)
{
    askedHdr = true;
    dialog(tx("Le HDR est activé"),
           tx("Avec le HDR de Windows, la luminosité, le contraste et les ombres du filtre peuvent ne pas s'appliquer. "
              "VX Optic peut couper le HDR tant que le filtre est allumé, et le remettre après. L'écran devient noir une seconde : fais-le avant de lancer ton jeu."),
           { tx("Couper le HDR"), tx("Plus tard") },
           [this, screens](int r, const juce::StringArray&) { if (r == 1 && active) cutHdr(screens); });
}

// "Tu ne vois rien ?": the first thing in the filter's way, with the button that removes it. Nothing found: the screen goes dark
// for two seconds, which tells a filter that is too soft from one the card does not let through
void MainComponent::whyNothing()
{
    askedHdr = true;  // said here, not twice
    if (!active) setActive(true);
    const auto screens = devices();
    if (!monitorsOff.isEmpty() && screens.size() < (int) vv::monitors().size())
        return dialog(tx("Un de tes écrans est décoché"), tx("Le filtre n'est posé que sur une partie de tes écrans. Si ton jeu est sur l'autre, c'est normal de ne rien voir."),
                      { tx("Mettre sur tous mes écrans"), tx("Laisser comme ça") }, [this](int r, const juce::StringArray&) { if (r != 1) return; monitorsOff.clear(); showScreens(); glide(); });
    if (const auto hdr = vv::hdrOn(screens); !hdr.isEmpty()) return offerHdr(hdr);
    // These rewrite the same light curve every few seconds
    static const std::pair<const char*, const char*> rivals[] { { "flux.exe", "f.lux" }, { "lightbulb.exe", "LightBulb" }, { "iris.exe", "Iris" }, { "redshift.exe", "Redshift" }, { "gammy.exe", "Gammy" }, { "careueyes.exe", "CareUEyes" }, { "sunsetscreen.exe", "SunsetScreen" }, { "vibrancegui.exe", "VibranceGUI" } };
    const auto running = vv::runningPrograms();
    for (auto& [exe, name] : rivals)
        if (running.contains(exe))
            return dialog(juce::String(name) + tx(" prend la place du filtre"), tx("Ce programme règle lui aussi les couleurs de l'écran, et remet les siennes par-dessus. Ferme-le (son icône est près de l'horloge), puis clique sur « C'est fait »."),
                          { tx("C'est fait"), tx("Plus tard") }, [this](int r, const juce::StringArray&) { if (r == 1 && active) display.keep(true); });
    if (!vision->on.getToggleState() && blind() == vv::seesAll && effective() == vv::defaults())
        return dialog(tx("Ton profil ne change rien"), tx("Le filtre est allumé, mais tous ses réglages sont au neutre. Essaie « Jeu » : il éclaire les ombres et ravive les couleurs. Tu pourras tout ajuster après."),
                      { tx("Essayer « Jeu »"), tx("Plus tard") }, [this](int r, const juce::StringArray&) { if (r == 1) select(ui::raw("Jeu")); });
    const juce::Component::SafePointer<MainComponent> self(this);
    dialog(tx("Regarde bien ton écran"), tx("Il va s'assombrir pendant 2 secondes, puis revenir comme avant. Dis-moi ensuite si tu l'as vu."), { tx("Vas-y"), tx("Annuler") }, [this, self](int r, const juce::StringArray&)
    {
        if (r != 1 || !active) return;
        auto dark = vv::defaults();
        dark[vv::brightness] = -60.0f;
        for (auto& [d, v] : lit) display.tone(d, v = dark);
        juce::Timer::callAfterDelay(2000, [self]
        {
            if (self == nullptr || !self->active) return;
            self->glide();
            self->dialog(tx("Tu l'as vu s'assombrir ?"), {}, { tx("Oui"), tx("Non") }, [self](int seen, const juce::StringArray&)
            {
                if (self == nullptr || seen == 0) return;
                if (seen == 1)
                    return self->dialog(tx("Alors le filtre marche"), tx("Ton profil est juste doux : essaie « Rust nuit » ou « Vif », ou monte les curseurs à droite. En jeu, préfère le « fenêtré sans bordure ». "
                                                                        "Et une capture d'écran ne montre jamais le filtre : il est posé sur ton écran, pas dans l'image."), { "OK" });
                self->dialog(tx("Ta carte graphique bloque le filtre"), tx("Mets à jour son pilote, puis redémarre le PC : c'est presque toujours ça. Si rien ne change, ouvre un ticket sur notre Discord avec le fichier ecrans.txt, il dit ce que Windows a répondu."),
                             { tx("Montrer le fichier"), tx("Fermer") }, [self](int b, const juce::StringArray&) { if (self != nullptr && b == 1) self->props->getFile().getSiblingFile("ecrans.txt").revealToUser(); });
            });
        });
    });
}

// Agreed once, it is done by itself from then on. Not if Windows kept it on: some screens and cards refuse
void MainComponent::cutHdr(const juce::StringArray& screens)
{
    hdrCut.mergeArray(screens);
    props->setValue("hdrCut", hdrCut.joinIntoString("|"));
    props->saveIfNeeded();
    vv::setHdr(screens, false);
    juce::Timer::callAfterDelay(2500, [self = juce::Component::SafePointer<MainComponent>(this)]
    {
        if (self == nullptr || self->hdrCut.isEmpty()) return;
        const bool done = vv::hdrOn(self->hdrCut).isEmpty();
        self->props->setValue("hdrCuts", done);
        if (done) { if (self->display.isOn()) self->display.keep(true); return; }  // the screen's new mode dropped the filter
        self->hdrCut.clear();
        self->props->removeValue("hdrCut");
        self->dialog(tx("Le HDR est resté allumé"), tx("Windows n'a pas voulu le couper. Fais-le toi-même : dans les paramètres d'affichage, éteins « Utiliser HDR »."),
                     { tx("Ouvrir les paramètres"), tx("Plus tard") },
                     [](int r, const juce::StringArray&) { if (r == 1) juce::URL("ms-settings:display").launchInDefaultBrowser(); });
    });
}

void MainComponent::giveHdrBack()
{
    if (hdrCut.isEmpty()) return;
    vv::setHdr(std::exchange(hdrCut, {}), true);
    props->removeValue("hdrCut");
}

// Windows refuses ramps far from neutral unless GdiIcmGammaRange is raised (asked once per launch)
void MainComponent::askUnlock()
{
    if (askedUnlock) return;
    askedUnlock = true;
    dialog(tx("Windows limite ce réglage"),
           tx("Par défaut, Windows refuse les réglages de luminosité ou de contraste trop forts. VX Optic peut lever "
              "cette limite : Windows te demandera l'accord administrateur, puis il faudra redémarrer le PC. En attendant, "
              "le filtre est posé aussi fort que Windows l'accepte."),
           { tx("Lever la limite"), tx("Plus tard") },
           [this](int r, const juce::StringArray&)
           {
               if (r != 1) return;
               const bool ok = vv::unlockGammaRange();
               dialog(ok ? tx("C'est fait") : tx("Rien n'a changé"),
                      ok ? tx("Redémarre ton PC : les réglages forts passeront ensuite.")
                         : tx("La modification a été refusée ou annulée. Les réglages forts restent limités par Windows."),
                      { "OK" });
           });
}

juce::StringArray MainComponent::devices() const
{
    juce::StringArray list;
    for (auto& m : vv::monitors())
        if (!monitorsOff.contains(m.device)) list.add(m.device);
    return list;
}

void MainComponent::showScreens()
{
    const int all = (int) vv::monitors().size(), on = devices().size();
    editor->blind.show(blind(), on == all);
    screensBtn.setButtonText(on == all ? (all > 1 ? tx("Tous les écrans") : tx("Mon écran")) : juce::String(on) + tx(" écran sur ") + juce::String(all));
}

void MainComponent::monitorMenu()
{
    auto panel = std::make_unique<ui::ScreensPanel>(
        [this](const juce::String& d) { return !monitorsOff.contains(d); },
        [this](const juce::String& d)
        {
            if (monitorsOff.contains(d)) monitorsOff.removeString(d);
            else if (devices().size() > 1) monitorsOff.add(d);  // never no screen at all
            showScreens();
            flush();
        },
        [this] { return display.linked(); });
    juce::CallOutBox::launchAsynchronously(std::move(panel), screensBtn.getBounds(), this);
}

// ---------------------------------------------------------------- Resolution

// The screen changes at once, and comes back by itself unless the user says it is fine (it may be unreadable)
void MainComponent::changeMode(const juce::String& device, vv::Mode m, bool forGood, const juce::String& game, std::function<void()> kept)
{
    const auto before = vv::currentMode(device);
    if (!vv::setMode(device, m))
    {
        dialog(tx("Résolution refusée"), tx("Windows ou ta carte graphique n'accepte pas ") + ui::sizeText(m.w, m.h) + tx(" sur cet écran. Rien n'a changé."), { "OK" });
        return;
    }
    resizedScreens.addIfNotAlreadyThere(device);
    scale(device);
    modeChanged();
    dialog(kept ? tx("Tu vois bien cette image ?") : tx("Garder cette résolution ?"),
           ui::sizeText(m.w, m.h) + tx(" à ") + juce::String(m.hz) + (kept ? tx(" Hz. Si oui, ton écran la prendra tout seul dans ") + game + tx(". Sans réponse, rien ne change.")
                                                                           : tx(" Hz. Sans réponse, l'ancienne revient toute seule dans 15 secondes.")),
           { kept ? tx("Oui") : tx("Garder"), kept ? tx("Non") : tx("Annuler") },
           [this, device, before, forGood, kept](int r, const juce::StringArray&)
           {
               if (r == 1 && !kept)
               {
                   if (forGood && vv::saveMode(device)) resizedScreens.removeString(device);
                   performancePage->refresh();
                   return;
               }
               goBack(device, before);
               modeChanged();
               if (r == 1) kept();
           },
           {}, 15000);
}

void MainComponent::goBack(const juce::String& device, vv::Mode before)
{
    if (before == vv::normalMode(device)) { vv::restoreMode(device); resizedScreens.removeString(device); }
    else { vv::setMode(device, before); scale(device); }
}

// What a game gets by itself: a filter, a crosshair or a resolution
void MainComponent::pickFor(int what, const ui::Game& game, juce::Component& from)
{
    if (!account->premium()) { askPremium(tx("Donner à un jeu son filtre, son réticule, sa résolution ou son DPI est réservé au Premium. Le mode potato et le FOV sont pour tout le monde.")); return; }
    using P = ui::GamesPage;
    const auto now = gamesPage->setFor(game.program);
    const auto mine = what == P::itsFilter ? now.filter : what == P::itsCross ? now.cross : what == P::itsDpi ? now.speed() : now.size();
    juce::PopupMenu m;
    m.addItem(1, tx("Ne rien changer"), true, mine.isEmpty());
    m.addSeparator();
    const auto all = what == P::itsFilter ? names() : what == P::itsCross ? cross->names() : juce::StringArray();
    for (int i = 0; i < all.size(); ++i) m.addItem(100 + i, tx(all[i]), true, all[i] == mine);
    if (what == P::itsDpi)
    {
        for (const int n : { 400, 800, 1200, 1600, 3200 }) m.addItem(n, juce::String(n) + " DPI", true, n == now.dpi);
        m.addItem(2, tx("Un autre…"));
    }
    std::vector<GameMode> sizes;
    if (what == P::itsSize)
    {
        const auto screens = ui::sortedMonitors();
        auto called = vv::monitorNames();
        for (auto& s : screens)
        {
            juce::PopupMenu sub;
            const auto own = vv::normalMode(s.device);
            for (auto& mode : vv::usable(vv::modes(s.device)))
            {
                if (mode.w == own.w && mode.h == own.h) continue;
                sizes.push_back({ s.device, mode });
                const auto it = modes.find(game.program);
                (screens.size() == 1 ? m : sub).addItem(99 + (int) sizes.size(), ui::sizeText(mode.w, mode.h) + "   " + tx(vv::ratioOf(mode.w, mode.h)), true,
                                                        it != modes.end() && it->second.device == s.device && it->second.mode.w == mode.w && it->second.mode.h == mode.h);
            }
            if (screens.size() > 1) m.addSubMenu(called[s.device].isNotEmpty() ? called[s.device] : s.device, sub);
        }
    }
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&from).withStandardItemHeight(30).withMaximumNumColumns(1), [this, what, all, sizes, program = game.program, name = game.name](int r)
    {
        if (r == 0) return;
        if (what == P::itsDpi)
        {
            auto link = [this, program](int n)
            {
                if (n > 0) dpis[program] = vv::dpiFrom(n); else dpis.erase(program);
                saveGameDpis();
                gamesPage->update();
            };
            if (r != 2) return link(r > 2 ? r : 0);
            dialog(tx("Le DPI dans ") + name, tx("De 100 à 30000."), { "OK", tx("Annuler") }, [link](int b, const juce::StringArray& v)
            {
                if (b == 1 && v[0].getIntValue() > 0) link(v[0].getIntValue());
            }, { { "DPI", "1000" } });
            return;
        }
        const auto chosen = r >= 100 ? all[r - 100] : juce::String();
        if (what == P::itsFilter)
        {
            if (chosen.isEmpty()) games.erase(program); else games[program] = chosen;
            if (chosen.isNotEmpty() && gameOn == program) select(chosen);  // the game runs already
            save();
        }
        else if (what == P::itsCross) cross->link(program, chosen);
        else if (r == 1) { modes.erase(program); saveGameModes(); }
        else
        {
            // Seen working once before it is trusted: nobody is there to answer when the game starts
            const auto wanted = sizes[(size_t) r - 100];
            auto link = [this, program, wanted]
            {
                if (modeOn == program) gameMode({});
                modes[program] = wanted;
                saveGameModes();
                gamesPage->update();
            };
            if (vv::currentMode(wanted.device) == wanted.mode) link();
            else changeMode(wanted.device, wanted.mode, false, name, link);
        }
        gamesPage->update();
    });
}

void MainComponent::addGame()
{
    chooser = std::make_unique<juce::FileChooser>(tx("Choisis le programme du jeu"), juce::File::getSpecialLocation(juce::File::globalApplicationsDirectory), "*.exe");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& fc)
    {
        if (const auto f = fc.getResult(); f.hasFileExtension("exe")) gamesPage->remember(f.getFileName(), ui::raw(vv::gameNamed(f.getFullPathName().toStdString()).c_str()), f.getFullPathName());
    });
}

void MainComponent::saveGameModes()
{
    juce::StringArray lines;
    for (auto& [exe, g] : modes) lines.add(juce::StringArray { exe, g.device, juce::String(g.mode.w), juce::String(g.mode.h), juce::String(g.mode.hz) }.joinIntoString("|"));
    props->setValue("gameModes", lines.joinIntoString("\n"));
}

void MainComponent::saveGameDpis()
{
    juce::StringArray lines;
    for (auto& [exe, n] : dpis) lines.add(exe + "|" + juce::String(n));
    props->setValue("gameDpis", lines.joinIntoString("\n"));
}

// The DPI of the game that runs, 0: none. The player's own is written down before anything changes, and only comes back
// if the mouse is still where the game put it: a DPI picked since, with its button or on its page, is left alone
void MainComponent::gameDpi(int wanted)
{
    if (wanted == dpiOn || dpiBusy || ticks < dpiAgain) return;
    dpiBusy = true;
    const juce::Component::SafePointer<MainComponent> self(this);
    juce::Thread::launch([self, wanted, ours = dpiReal]
    {
        const int now = vv::readMouse().dpi;
        juce::MessageManager::callAsync([self, wanted, ours, now]
        {
            if (self == nullptr) return;
            if (now == 0) { self->dpiBusy = false; self->dpiAgain = self->ticks + 150; return; }  // asleep or unplugged
            auto& p = *self->props;
            const int kept = p.getIntValue("dpiBefore"), own = ours > 0 && now == ours && kept > 0 ? kept : now;
            if (wanted > 0) p.setValue("dpiBefore", juce::String(own) + "|" + juce::String(wanted));
            p.saveIfNeeded();
            juce::Thread::launch([self, wanted, own, to = wanted > 0 ? wanted : own]
            {
                const int got = vv::setMouseDpi(to);
                juce::MessageManager::callAsync([self, wanted, own, got]
                {
                    if (self == nullptr) return;
                    self->dpiBusy = false;
                    if (got == 0)  // awake, and it said no
                    {
                        self->dpiAgain = self->ticks + 3000;
                        self->bubble.say(ui::hot, [](auto& g, auto box) { ui::drawIcon(g, "pointer", box, ui::dark); }, tx("Ta souris a refusé ce DPI : regarde dans Curseur, Souris"), 5000);
                        return;
                    }
                    self->dpiOn = wanted;
                    self->dpiReal = wanted > 0 ? got : 0;  // some mice only do certain values
                    if (wanted == 0) self->props->removeValue("dpiBefore");
                    else self->props->setValue("dpiBefore", juce::String(own) + "|" + juce::String(got));
                    if (self->keysPage->bubbles.getToggleState())
                        self->bubble.say(ui::cyan, [](auto& g, auto box) { ui::drawIcon(g, "pointer", box, ui::dark); }, tx("Souris : ") + juce::String(got) + " DPI", 2500);
                });
            });
        });
    });
}

// Soon after the start then every five minutes: which mouse is there, and its battery, said once at 15 % and again only after a charge
void MainComponent::watchMouse()
{
    if (barred || (props->getBoolValue("mouseSeen") && !props->getBoolValue("mouseAlert", true))) return;
    juce::Thread::launch([self = juce::Component::SafePointer<MainComponent>(this)]
    {
        const auto now = vv::readMouse();
        juce::MessageManager::callAsync([self, now]
        {
            if (self == nullptr) return;
            if (now.state == vv::MouseNow::here && !self->props->getBoolValue("mouseSeen")) { self->props->setValue("mouseSeen", true); self->gamesPage->update(); }
            if (now.battery <= 0 || !self->props->getBoolValue("mouseAlert", true)) return;
            const bool low = now.battery <= 15 && !now.charging;
            if (low && !self->mouseTold)
                self->bubble.say(ui::hot, [](auto& g, auto box) { ui::drawIcon(g, "pointer", box, ui::dark); }, tx("Batterie de ta souris : ") + juce::String(now.battery) + " %", 6000);
            if (low || now.battery > 25 || now.charging) self->mouseTold = low;
        });
    });
}

// The linked game that runs, or "". One ended: the screen goes back to what it was, unless another resolution was picked meanwhile
void MainComponent::gameMode(const juce::String& exe)
{
    if (exe == modeOn) return;
    const auto was = std::exchange(modeOn, exe);
    bool moved = false;
    if (was.isNotEmpty() && !(modeBefore == modeNow.mode) && vv::currentMode(modeNow.device) == modeNow.mode) { goBack(modeNow.device, modeBefore); moved = true; }
    if (const auto it = modes.find(exe); it != modes.end())
    {
        modeNow = it->second;
        modeBefore = vv::currentMode(modeNow.device);
        const bool there = modeBefore.w > 0;  // a screen unplugged since
        if (modeBefore == modeNow.mode) modeBefore = vv::normalMode(modeNow.device);  // already in it, the way one links it: the normal size comes after the game
        else if (there && vv::setMode(modeNow.device, modeNow.mode))
        {
            resizedScreens.addIfNotAlreadyThere(modeNow.device);
            scale(modeNow.device);
            moved = true;
        }
    }
    if (moved) modeChanged();
}

// Windows needs a moment to settle: then the page, the filter (a new mode drops it) and a window now larger than its screen
void MainComponent::scale(const juce::String& device)
{
    if (vv::setScaling(device, resolutionPage->scaling)) return;
    dialog(tx("Mise à l'échelle refusée"), tx("Ta carte graphique garde sa propre façon d'afficher cette résolution. Si tu vois des bandes noires, "
                                             "mets « Plein écran » dans la mise à l'échelle du panneau NVIDIA ou AMD."), { "OK" });
}

// ---------------------------------------------------------------- Clips

void MainComponent::updateRecorder()
{
    auto& p = *clipsPage;
    const auto with = [this](const juce::String& name, const char* id) { const auto k = keysPage->keys.find(id); return k == keysPage->keys.end() ? name : name + "  (" + k->second.toUpperCase() + ")"; };
    if (!p.on.getToggleState() || barred || fpsQuit != nullptr)
    {
        if (recorder.isRunning() || recording.seconds > 0) recorder.stop();
        recording.seconds = 0;
        p.ear.rest(true);
        p.save.setEnabled(false);
        p.again.setEnabled(false);
        p.say(fpsQuit != nullptr ? tx("En pause pendant le test FPS.") : tx("Arrêté : rien n'est capturé."), false);
        return;
    }
    for (auto& [id, first] : std::initializer_list<std::pair<juce::String, juce::String>> { { "clip", "F8" }, { "killcam", "F11" } })  // to start with, unless it is taken
    {
        if (props->getBoolValue(id + "KeyGiven", false)) continue;
        props->setValue(id + "KeyGiven", true);
        const bool taken = std::any_of(keysPage->keys.begin(), keysPage->keys.end(), [&first = first](auto& k) { return k.second == first; });
        if (!taken && keysPage->keys.count(id) == 0) { keysPage->keys[id] = first; keysPage->onChange(); }
    }
    const auto screen = p.screen();
    if (!recorder.isRunning() && recording.seconds > 0 && recorderFailed.isEmpty())
    {
        recorderFailed = recorder.error();
        if (recorderFailed.isEmpty()) recorderFailed = tx("L'enregistrement s'est arrêté.");
    }
    if (recorderFailed.isEmpty() && (!recorder.isRunning() || !(recording == p.s) || recorder.device() != screen))
    {
        recorder.start(screen, p.s);
        recording = p.s;
    }
    const bool wait = p.gameOnly.getToggleState() && vv::fullScreenGame().isEmpty();
    recorder.setPaused(wait);
    p.ear.rest(wait || !recorder.isRunning());
    // A shout or a fight: five more seconds, then the clip is kept; the next one starts where it ends
    const auto now = juce::Time::getMillisecondCounter();
    if (recorder.heard() && autoAt == 0 && now >= autoFree && killcam == nullptr && !(cs2->talks() && props->getBoolValue("cs2Clip"))) autoAt = now + 5000;
    if (autoAt != 0 && now >= autoAt) saveClip(true);
    p.save.setEnabled(recorder.isRunning());
    p.again.setEnabled(recorder.isRunning());
    p.save.setButtonText(with(tx("Sauver le clip"), "clip"));
    p.again.setButtonText(with("Killcam", "killcam"));
    if (recorderFailed.isNotEmpty()) p.say(recorderFailed, true);
    else p.say((wait ? tx("Prêt : ça démarre quand un jeu passe en plein écran.") : tx("Enregistre les ") + juce::String(p.s.seconds) + tx(" dernières secondes."))
               + "\n" + juce::String(vv::clipMemory(p.s.seconds, p.s.height, p.s.fps)) + tx(" Mo de mémoire au plus")
               + (recorder.encoder().isNotEmpty() ? tx("  ·  puce vidéo de la carte") : juce::String()), false);
}

// CS2 tells the rounds only when something here wants them
void MainComponent::hearCs2()
{
    if (!props->getBoolValue("cs2Clip") && !props->getBoolValue("cs2Killcam"))
    {
        if (!cs2->isOn()) return;
        cs2->stop();
        vv::Cs2::file().deleteFile();
        return;
    }
    cs2->start();
    if (!clipsPage->on.getToggleState()) clipsPage->on.setToggleState(true, juce::sendNotification);  // nothing to keep nor to show again without the last seconds
}

void MainComponent::cs2Streak(int kills)
{
    if (props->getBoolValue("cs2Clip")) saveClip(true, kills > 4 ? juce::String("Ace") : juce::String(kills) + " kills");
}

void MainComponent::saveClip(bool alone, const juce::String& what)
{
    if (!recorder.isRunning()) return;
    autoAt = 0;
    autoFree = juce::Time::getMillisecondCounter() + (juce::uint32) juce::jmax(1, recording.seconds - 5) * 1000;
    juce::Component::SafePointer<MainComponent> self(this);
    const auto file = ui::ClipsPage::newFile(what.isNotEmpty() ? "CS2 " + what + " " : alone ? ui::ClipsPage::kAuto : "Clip ");
    // shortcut: the effect of this moment, for the whole clip; to be kept picture by picture if filters are changed often while recording
    const auto& there = display.copied();
    if (vv::matrix(there) != vv::matrix(vv::defaults()))
        colouredClip(juce::String((vv::saturationFactor(there) - 1.0f) * 100.0f, 2) + " " + juce::String(there[vv::hue], 2) + "\t" + file.getFileName());
    recorder.save(file, [self, alone, what, file, inGame = playing.isNotEmpty()](bool ok)
    {
        if (self == nullptr || (alone && !ok)) return;
        if (ok && inGame) self->match.clips.push_back(file);
        if (alone) ui::ClipsPage::tidy();
        self->tell("clip", ok ? (what.isNotEmpty() ? what + tx(" : clip sauvé") : alone ? tx("Gros moment : clip sauvé") : tx("Clip sauvé")) : tx("Rien à sauver pour l'instant"));
        if (ok) vv::savedSound();
        else if (self->isShowing()) self->dialog("Clip", tx("Rien à enregistrer pour l'instant : joue quelques secondes d'abord. Si ça continue, vérifie la place sur ton disque."), { "OK" });
        if (self->tab == 6) self->clipsPage->refresh();
    });
}

// The last seconds again, over the game. Again: it closes
void MainComponent::replay()
{
    if (killcam != nullptr) { killcam->leave(); return; }
    if (!recorder.isRunning()) { tell("killcam", tx("Clips arrêtés : active-les dans VX Optic")); return; }
    const auto file = juce::File::createTempFile(".mp4");
    juce::Component::SafePointer<MainComponent> self(this);
    recorder.save(file, [self, file](bool ok)
    {
        if (self == nullptr || !ok || self->killcam != nullptr)
        {
            file.deleteFile();
            if (self != nullptr && !ok) self->tell("killcam", tx("Rien à revoir pour l'instant"));
            return;
        }
        const auto& keys = self->keysPage->keys;
        self->killcam = std::make_unique<ui::Killcam>(file, keys.count("killcam") ? keys.at("killcam").toUpperCase() : juce::String());
        self->killcam->onEnd = [self] { juce::MessageManager::callAsync([self] { if (self != nullptr) self->killcam = nullptr; }); };
    }, 16);
}

void MainComponent::colouredClip(const juce::String& line)
{
    auto all = juce::StringArray::fromLines(props->getValue("clipsColoured"));
    all.add(line);
    all.removeEmptyStrings();
    if (all.size() > 200) all.removeRange(0, all.size() - 200);
    props->setValue("clipsColoured", all.joinIntoString("\n"));
}

void MainComponent::renameClip(const juce::File& f)
{
    dialog(tx("Renommer le clip"), {}, { tx("Renommer"), tx("Annuler") }, [this, f](int r, const juce::StringArray& v)
    {
        const auto name = juce::File::createLegalFileName(v[0].trim());
        if (r != 1 || name.isEmpty()) return;
        const auto to = f.getSiblingFile(name + ".mp4");
        if (to != f && (to.exists() || !f.moveFileTo(to))) dialog(tx("Renommer le clip"), tx("Ce nom est déjà pris, ou le clip est ouvert dans une autre appli."), { "OK" });
        else for (auto& line : juce::StringArray::fromLines(props->getValue("clipsColoured")))
            if (line.fromFirstOccurrenceOf("\t", false, false) == f.getFileName()) { colouredClip(line.upToFirstOccurrenceOf("\t", true, false) + to.getFileName()); break; }
        clipsPage->refresh();
    }, { { tx("Nom"), f.getFileNameWithoutExtension() } });
}

void MainComponent::shareClip(const juce::File& f)
{
    if (sending) { dialog(tx("Partager un clip"), tx("Un clip est déjà en cours d'envoi, attends la fin."), { "OK" }); return; }
    if (!account->connected())
    {
        dialog(tx("Partager un clip"), tx("Connecte-toi pour partager tes clips. C'est gratuit."), { tx("Se connecter"), tx("Annuler") },
               [this](int r, const juce::StringArray&) { if (r == 1) accountMenu(); });
        return;
    }
    dialog(tx("Partager ce clip ?"),
           tx("Il part sur le forum et dans le salon « clips » du Discord, visible par tout le monde, avec ton pseudo. La qualité baisse pour passer sur Discord, surtout au-delà de 30 secondes."),
           { tx("Partager"), tx("Annuler") },
           [this, f](int r, const juce::StringArray& v)
           {
               if (r != 1) return;
               if (v[0].trim().isEmpty()) dialog(tx("Partager ce clip"), tx("Donne un titre à ton clip."), { "OK" }, [this, f](int, const juce::StringArray&) { shareClip(f); });
               else sendClip(f, v[0].trim());
           },
           { { tx("Titre"), f.getFileNameWithoutExtension().startsWith("Clip 20") ? juce::String() : f.getFileNameWithoutExtension() } });
}

// The filter for a clip: one recorded under Windows' colour effect has the colours already
vv::Values MainComponent::clipLook(const juce::File& f) const
{
    const auto look = effective();
    if (look != vv::defaults())
        for (auto& line : juce::StringArray::fromLines(props->getValue("clipsColoured")))
            if (line.fromFirstOccurrenceOf("\t", false, false) == f.getFileName())
            {
                auto there = vv::defaults();
                there[vv::saturation] = line.getFloatValue();
                there[vv::hue] = line.fromFirstOccurrenceOf(" ", false, false).getFloatValue();
                return vv::uncopied(look, there);
            }
    return look;
}

// The clip through the filter in use now, or through Vision auto if there is nothing to see of it
void MainComponent::makeReel(const juce::File& f, bool vertical)
{
    if (clipsPage->isMaking()) { dialog(tx("Vidéo en cours"), tx("Une vidéo est déjà en préparation, attends la fin."), { "OK" }); return; }
    vv::Reel how;
    how.vertical = vertical;
    how.look = clipLook(f);
    how.automatic = vision->on.getToggleState() || effective() == vv::defaults();
    how.force = reach();
    if (vertical) for (int i = 0; i <= 12; ++i) how.marks.push_back(ui::reelMark((float) i / 12.0f));
    clipsPage->make(f, std::move(how), vv::filterClip, vertical ? ui::ClipTile::kReel : ui::ClipTile::kFiltered, [this, vertical](const juce::File& made)
    {
        if (made == juce::File())
        {
            tell("clip", tx("La vidéo n'a pas pu être faite"));
            dialog("Clips", tx("Cette vidéo n'a pas pu être faite. Vérifie que le clip se lit bien et qu'il reste de la place sur ton disque."), { "OK" });
            return;
        }
        tell("clip", vertical ? tx("Ta vidéo TikTok est prête") : tx("Ta copie avec le filtre est prête"));
        dialog(vertical ? tx("Ta vidéo TikTok est prête") : tx("Ta copie est prête"),
               vertical ? tx("En haut le jeu sans filtre, en bas avec. Elle est à côté de tes clips, au format vertical : il n'y a plus qu'à la poster.") : tx("Elle est à côté de tes clips, avec le filtre dans l'image."),
               { tx("Regarder"), tx("Fermer") }, [made](int r, const juce::StringArray&) { if (r == 1) made.startAsProcess(); });
    });
}

void MainComponent::editClip(const juce::File& f)
{
    if (clipsPage->isMaking()) { dialog(tx("Vidéo en cours"), tx("Une vidéo est déjà en préparation, attends la fin."), { "OK" }); return; }
    const auto look = clipLook(f);
    auto e = std::make_unique<ui::ClipEditor>(f, look == vv::defaults() ? nullptr : std::make_shared<const vv::Table>(vv::matrix(look), vv::ramp(look)));
    juce::Component::SafePointer<MainComponent> self(this);
    auto close = [self] { juce::MessageManager::callAsync([self] { if (self != nullptr) self->clipsPage->edit({}); }); };  // not from inside its own button
    e->onClose = close;
    e->onMake = [this, f, close](const vv::Edit& how)
    {
        close();
        clipsPage->make(f, how, vv::editClip, ui::ClipTile::kEdited, [this](const juce::File& made)
        {
            const bool ok = made != juce::File();
            tell("clip", ok ? tx("Ta vidéo est prête") : tx("La vidéo n'a pas pu être faite"));
            if (ok) dialog(tx("Ta vidéo est prête"), tx("Elle est à côté de tes clips. Le clip d'origine n'a pas bougé."), { tx("Regarder"), tx("Fermer") }, [made](int r, const juce::StringArray&) { if (r == 1) made.startAsProcess(); });
            else dialog("Clips", tx("Cette vidéo n'a pas pu être faite. Vérifie que le clip se lit bien et qu'il reste de la place sur ton disque."), { "OK" });
        });
    };
    clipsPage->edit(std::move(e));
}

void MainComponent::bestOf()
{
    if (clipsPage->isMaking()) { dialog(tx("Vidéo en cours"), tx("Une vidéo est déjà en préparation, attends la fin."), { "OK" }); return; }
    if (!clipsPage->hasClips()) { dialog("Best-of", tx("Il te faut au moins un clip. Allume « Enregistrement des clips », joue, et reviens : l'appli s'occupe du montage."), { "OK" }); return; }
    clipsPage->openBest([this](const juce::File& f)
    {
        const auto look = clipLook(f);
        return look == vv::defaults() ? nullptr : std::make_shared<const vv::Table>(vv::matrix(look), vv::ramp(look));
    }, account->opens(1));
    auto* view = clipsPage->bestView();
    juce::Component::SafePointer<MainComponent> self(this);
    view->onClose = [self] { juce::MessageManager::callAsync([self] { if (self != nullptr) self->clipsPage->closeBest(); }); };  // not from inside its own button
    view->after.setToggleState(props->getBoolValue("clipBest", true), juce::dontSendNotification);
    view->after.onClick = [this, view] { props->setValue("clipBest", view->after.getToggleState()); };
    view->onReserved = [this] { askPremium(tx("Enlever la signature à la fin du best-of est réservé aux Boosters et au Premium."), 1); };
    view->onMake = [this](const vv::BestOf& how)
    {
        if (clipsPage->isMaking()) return;
        clipsPage->make(ui::ClipsPage::dir().getChildFile(ui::ClipTile::kBest + juce::Time::getCurrentTime().formatted("%Y-%m-%d")), how, vv::makeBestOf, "", [this](const juce::File& made)
        {
            const bool ok = made != juce::File();
            tell("clip", ok ? tx("Ton best-of est prêt") : tx("La vidéo n'a pas pu être faite"));
            if (ok)
            {
                clipsPage->closeBest();
                dialog(tx("Ton best-of est prêt"), tx("Il est à côté de tes clips, prêt à poster. Il ne te plaît pas ? Change les clips, la durée ou la musique, et recommence."),
                       { tx("Regarder"), tx("Voir dans le dossier"), tx("Fermer") }, [made](int r, const juce::StringArray&) { if (r == 1) made.startAsProcess(); if (r == 2) made.revealToUser(); });
            }
            else dialog("Best-of", tx("Cette vidéo n'a pas pu être faite. Vérifie que tes clips et ta musique se lisent bien, et qu'il reste de la place sur ton disque."), { "OK" });
        });
    };
}

// Every 3 s out of a game: is the last one closed for good (not Alt + Tab)? Then its clips become a video by themselves
void MainComponent::bestOfMatch()
{
    if (match.clips.size() < 2 || barred || !props->getBoolValue("clipBest", true) || clipsPage->isMaking() || vv::runningPrograms().contains(match.exe)) return;
    vv::BestOf how;
    for (auto& f : std::exchange(match.clips, {})) if (f.existsAsFile()) how.clips.push_back(f);  // the automatic ones only stay for a while
    const int n = (int) how.clips.size();
    if (n < 2) return;
    how.title = ui::captionImage(match.name.toUpperCase(), vv::editSize(how.shape, 1920, 1080));
    how.mark = ui::bestMark();
    match.making = true;
    juce::Component::SafePointer<MainComponent> self(this);
    const auto name = ui::ClipTile::kBest + juce::File::createLegalFileName(match.name).removeCharacters(".") + juce::Time::getCurrentTime().formatted(" %Y-%m-%d");
    clipsPage->make(ui::ClipsPage::dir().getChildFile(name), how, vv::makeBestOf, "", [this, self, n, clips = how.clips, exe = match.exe, game = match.name](const juce::File& made)
    {
        match.making = false;
        if (made == juce::File())
        {
            if (clipsPage->dropped && match.exe == exe) match.clips.insert(match.clips.begin(), clips.begin(), clips.end());  // the same game again: with the clips it will add
            return;
        }
        juce::Thread::launch([self, made, game, n]
        {
            juce::MessageManager::callAsync([self, made, game, n, picture = vv::videoThumbnail(made)]
            {
                if (self == nullptr || self->playing.isNotEmpty()) return;
                self->bestCard = std::make_unique<ui::BestCard>(made, picture, game, n, self->culpritCard != nullptr ? self->culpritCard->getHeight() + 10 : 0);
                self->bestCard->onLeave = [self] { juce::MessageManager::callAsync([self] { if (self != nullptr) self->bestCard = nullptr; }); };
                vv::savedSound();
            });
        });
    });
}

void MainComponent::sendClip(const juce::File& f, const juce::String& title)
{
    sending = true;
    clipsPage->hint(tx("Préparation du clip… Tu peux continuer à jouer."));
    juce::Component::SafePointer<MainComponent> self(this);
    auto finish = [self](const juce::String& message)
    {
        if (self == nullptr) return;
        self->sending = false;
        self->clipsPage->hint({});
        self->dialog(tx("Partager un clip"), message, { "OK" });
    };
    juce::Thread::launch([self, f, title, finish]
    {
        const juce::TemporaryFile light(".mp4");
        double seconds = 0;
        juce::MemoryBlock video, body;
        const bool ok = vv::shrinkClip(f, light.getFile(), 8500000, seconds) && light.getFile().loadFileAsData(video);
        // A black picture when Windows has no preview of the clip
        auto pic = vv::videoThumbnail(f);
        juce::Image preview(juce::Image::RGB, 400, 225, true, juce::SoftwareImageType());
        if (pic.isValid()) { juce::Graphics g(preview); g.drawImage(pic, preview.getBounds().toFloat(), juce::RectanglePlacement::fillDestination); }
        {
            juce::MemoryOutputStream out(body, false);
            juce::JPEGImageFormat jpeg;
            jpeg.setQuality(0.75f);
            jpeg.writeImageToStream(preview, out);
        }
        const auto n = body.getSize();
        body.append(video.getData(), video.getSize());
        juce::MessageManager::callAsync([self, ok, n, body, title, seconds, finish]
        {
            if (self == nullptr) return;
            if (!ok) { finish(tx("Ce clip n'a pas pu être préparé. Vérifie qu'il se lit bien et qu'il reste de la place sur ton disque.")); return; }
            self->clipsPage->hint(tx("Envoi du clip…"));
            self->account->upload("/visxeur/api/forum/clip?duree=" + juce::String(juce::roundToInt(seconds)) + "&titre=" + juce::URL::addEscapeChars(title, true),
                                  body, "X-Vignette: " + juce::String((int) n),
                                  [finish](int st, juce::var r) { finish(st == 200 ? tx("Ton clip est en ligne : forum, bouton « Clips ».") : apiError(st, r)); });
        });
    });
}

void MainComponent::modeChanged()
{
    resolutionPage->refresh();
    if (tab == 4) performancePage->refresh();
    juce::Component::SafePointer<MainComponent> self(this);
    juce::Timer::callAfterDelay(1200, [self]
    {
        if (self == nullptr) return;
        self->resolutionPage->refresh();
        if (self->display.isOn()) self->display.keep(true);
        auto* window = self->getTopLevelComponent();
        if (auto* d = juce::Desktop::getInstance().getDisplays().getDisplayForRect(window->getBounds()))
            if (!d->userArea.contains(window->getBounds()))
                window->setBounds(window->getBounds().withSize(juce::jmin(window->getWidth(), d->userArea.getWidth()), juce::jmin(window->getHeight(), d->userArea.getHeight()))
                                      .constrainedWithin(d->userArea));
    });
}

// ---------------------------------------------------------------- Review

void MainComponent::reviewPanel()
{
    if (!account->connected())
    {
        dialog(tx("Votre avis compte"), tx("Connecte-toi avec ton compte Visxeur pour noter VX Optic : un avis par personne et par jour."), { tx("Se connecter"), tx("Plus tard") },
               [this](int r, const juce::StringArray&) { if (r == 1) accountMenu(); });
        return;
    }
    auto panel = std::make_unique<ui::ReviewPanel>();
    panel->onSend = [this, p = juce::Component::SafePointer<ui::ReviewPanel>(panel.get()), self = juce::Component::SafePointer<MainComponent>(this)](int stars, const juce::String& words)
    {
        auto* o = new juce::DynamicObject();
        o->setProperty("note", stars);
        o->setProperty("texte", words);
        o->setProperty("version", juce::JUCEApplication::getInstance()->getApplicationVersion());
        account->call("/visxeur/api/avis", juce::var(o), [p, self](int st, juce::var r)
        {
            const bool gift = st == 200 && r.hasProperty("premium_fin");
            if (gift && self != nullptr) self->account->refresh();
            if (p != nullptr) p->done(st == 200 ? juce::String() : apiError(st, r), gift);
        });
    };
    juce::CallOutBox::launchAsynchronously(std::move(panel), nav.back()->getBounds(), this);
}

void MainComponent::addMenu()
{
    juce::PopupMenu m;
    m.addItem(1, tx("Nouveau profil avec les réglages actuels"));
    m.addItem(2, tx("Importer un profil…"));
    m.addItem(4, tx("J'ai un code…"));
    m.addItem(3, tx("Me régler avec 3 questions"));
    m.addItem(5, tx("Copier le look d'une image…"));
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&profiles->add).withStandardItemHeight(32), [this](int r)
    {
        if (r == 5) { openLook(); return; }
        if (r == 2) { importProfile(); return; }
        if (r == 3) { openGuide(); return; }
        if (r == 4) { useCode(); return; }
        if (r != 1) return;
        dialog(tx("Nouveau profil"), {}, { tx("Créer"), tx("Annuler") }, [this](int b, const juce::StringArray& v)
        {
            if (b == 1 && !v.isEmpty() && v[0].isNotEmpty()) adopt(v[0], toVar(vv::faded(values, strengthOf(selected))));
        }, { { tx("Nom"), "" } });
    });
}

void MainComponent::profileMenu(const juce::String& name)
{
    juce::PopupMenu m;
    m.addItem(1, tx("Exporter…"));
    m.addItem(5, tx("Renommer…"), findUser(name) != nullptr);
    m.addItem(2, tx("Supprimer"), findUser(name) != nullptr);
    m.addSeparator();
    m.addItem(3, tx("Lier à un jeu…  (Premium)"));
    m.showMenuAsync(juce::PopupMenu::Options().withStandardItemHeight(32), [this, name](int r)
    {
        if (r == 1) exportProfile(name);
        if (r == 3) selectTab(10);
        if (r == 5) renameProfile(name);
        if (r != 2) return;
        dialog(tx("Supprimer le profil ?"), tx("« ") + name + tx(" » sera supprimé de cet ordinateur."), { tx("Supprimer"), tx("Annuler") },
               [this, name](int b, const juce::StringArray&)
               {
                   if (b != 1) return;
                   lastChange = 0;
                   remember();
                   past.back() = { name, valuesOf(name), custom, strengthOf(name) };  // Ctrl + Z brings it back
                   user.erase(std::remove_if(user.begin(), user.end(), [&](auto& u) { return u.first == name; }), user.end());
                   strengths.erase(name);  // a new profile of that name starts at full strength
                   select(selected == name ? customName() : selected);
               });
    });
}

// Everything that calls this profile by its name follows: games, keys, wheel
void MainComponent::renameProfile(const juce::String& name)
{
    dialog(tx("Renommer"), {}, { tx("Renommer"), tx("Annuler") }, [this, name](int r, const juce::StringArray& v)
    {
        auto* u = findUser(name);
        const auto to = v.isEmpty() ? juce::String() : v[0].trim().substring(0, 40);
        if (r != 1 || u == nullptr || to.isEmpty() || to == name) return;
        if (names().contains(to)) { dialog(tx("Renommer"), tx("Un profil porte déjà ce nom."), { "OK" }); return; }
        u->first = to;
        for (auto& g : games) if (g.second == name) g.second = to;
        if (auto s = strengths.extract(name)) { s.key() = to; strengths.insert(std::move(s)); }
        renameDeed("p:" + name, "p:" + to);
        for (auto* list : { &past, &future }) for (auto& s : *list) if (s.profile == name) s.profile = to;
        if (previous == name) previous = to;
        if (beforeGame == name) beforeGame = to;
        if (selected == name) selected = to;
        select(selected);
    }, { { tx("Nom"), name } });
}

// The keys and the wheel follow a new name
void MainComponent::renameDeed(const juce::String& from, const juce::String& to)
{
    for (auto& s : slices) if (s == from) s = to;
    auto& keys = keysPage->keys;
    if (const auto k = keys.find(from); k != keys.end()) { keys[to] = k->second; keys.erase(k); }
    readKeys();
}

void MainComponent::exportProfile(const juce::String& name)
{
    chooser = std::make_unique<juce::FileChooser>(tx("Exporter le profil"),
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(juce::File::createLegalFileName(name) + ".vxvision"),
        "*.vxvision");
    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                         [this, name](const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (file == juce::File()) return;
        auto* o = new juce::DynamicObject();
        o->setProperty("app", "VX Optic");
        o->setProperty("nom", name);
        o->setProperty("reglages", toVar(vv::faded(valuesOf(name), strengthOf(name))));
        if (!file.replaceWithText(juce::JSON::toString(juce::var(o))))
            dialog(tx("Export impossible"), tx("Le fichier n'a pas pu être écrit à cet endroit."), { "OK" });
    });
}

// A profile from elsewhere joins the user's own: nothing they made is replaced. Gives the name it got
juce::String MainComponent::adopt(const juce::String& wished, const juce::var& settings)
{
    const auto v = fromVar(settings);
    const auto base = wished.trim().isEmpty() ? juce::String("Profil") : wished.trim().substring(0, 40);
    auto name = base;
    auto* same = findUser(base);
    if (same == nullptr || same->second != v)
    {
        for (int k = 2; names().contains(name); ++k) name = base + " " + juce::String(k);
        user.push_back({ name, v });
    }
    select(name);
    return name;
}

// ---------------------------------------------------------------- Share: a code, a picture, OBS, the forum

void MainComponent::shareMenu()
{
    juce::PopupMenu m;
    m.addItem(1, tx("Créer un code à donner"));
    m.addItem(2, tx("Image avant / après"));
    m.addItem(3, tx("Filtre pour OBS (live et vidéo)"));
    m.addItem(4, tx("Publier sur le forum  (Premium)"));
    m.addSeparator();
    m.addItem(5, tx("J'ai un code…"));
    m.addItem(6, tx("Afficher mon jeu sur mon profil Discord"), true, props->getBoolValue("onDiscord"));
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&shareBtn).withStandardItemHeight(36), [this](int r) { share(r); });
}

void MainComponent::share(int r)
{
    if (r >= 1 && r <= 3 && effective() == vv::defaults() && !(r == 2 && vision->on.getToggleState()))
    {
        dialog(tx("Partager"), tx("Tes réglages sont au neutre : choisis d'abord un profil, ou bouge un réglage."), { "OK" });
        return;
    }
    if (r == 1) makeCode();
    if (r == 2) makePoster();
    if (r == 3) exportObs();
    if (r == 4) forumShare();
    if (r == 5) useCode();
    if (r == 6) showOnDiscord(!props->getBoolValue("onDiscord"));
}

void MainComponent::makeCode()
{
    if (!account->connected())
    {
        dialog(tx("Créer un code"), tx("Connecte-toi pour créer un code, c'est gratuit. Ceux qui le reçoivent n'ont pas besoin de compte."), { tx("Se connecter"), tx("Annuler") },
               [this](int r, const juce::StringArray&) { if (r == 1) accountMenu(); });
        return;
    }
    dialog(tx("Créer un code"), tx("Tes réglages deviennent un code court, à mettre dans une vidéo ou à envoyer à un pote."), { tx("Créer"), tx("Annuler") },
           [this](int r, const juce::StringArray& v)
           {
               if (r != 1) return;
               auto* o = new juce::DynamicObject();
               o->setProperty("nom", v[0].trim());
               const auto given = vv::faded(values, strengthOf(selected));
               o->setProperty("reglages", toVar(given));
               const bool partly = vv::basic(given) != given;
               juce::Component::SafePointer<MainComponent> self(this);
               account->call("/visxeur/api/profil", juce::var(o), [self, partly](int st, juce::var res)
               {
                   if (self == nullptr) return;
                   const auto code = res["code"].toString();
                   if (st != 200 || code.isEmpty()) { self->dialog(tx("Créer un code"), apiError(st, res), { "OK" }); return; }
                   juce::SystemClipboard::copyTextToClipboard(code);
                   self->dialog(code, tx("C'est copié. Pour l'utiliser dans VX Optic : Partager, puis « J'ai un code ».")
                                          + (partly ? tx("\n\nCes réglages dépassent le compte gratuit : sans Premium, une partie ne s'appliquera pas.") : juce::String()), { "OK" });
               });
           },
           { { tx("Nom du profil"), selected == customName() ? juce::String() : tx(selected) } });
}

void MainComponent::useCode()
{
    const auto copied = juce::SystemClipboard::getTextFromClipboard().substring(0, 2000);
    dialog(tx("J'ai un code"), tx("Colle le code vu dans une vidéo ou envoyé par un pote."), { tx("Ajouter"), tx("Annuler") },
           [this](int r, const juce::StringArray& v)
           {
               if (r != 1) return;
               const juce::String code(vv::profileCode(v[0].toStdString()));
               if (code.isEmpty()) { dialog(tx("J'ai un code"), tx("Un code ressemble à VX-7K2M."), { "OK" }, [this](int, const juce::StringArray&) { useCode(); }); return; }
               juce::Component::SafePointer<MainComponent> self(this);
               account->call("/visxeur/api/profil/" + code, {}, [self](int st, juce::var res)
               {
                   if (self == nullptr) return;
                   if (st != 200 || !res["reglages"].isObject()) { self->dialog(tx("J'ai un code"), apiError(st, res), { "OK" }); return; }
                   const auto name = self->adopt(res["nom"].toString(), res["reglages"]);
                   self->dialog(name, tx("Ce profil est ajouté aux tiens, et sélectionné.")
                                          + (self->allowed() != self->values ? tx("\n\nTon grade ne permet pas tous ses réglages : une partie ne s'applique pas.") : juce::String()),
                                self->active ? juce::StringArray { "OK" } : juce::StringArray { tx("Activer le filtre"), tx("Plus tard") },
                                [self](int b, const juce::StringArray&) { if (self != nullptr && b == 1 && !self->active) self->setActive(true); });
               });
           },
           { { "Code", copied.containsIgnoreCase("VX-") ? juce::String(vv::profileCode(copied.toStdString())) : juce::String() } });
}

void MainComponent::makePoster()
{
    if (shots->ownPicture()) { savePoster(); return; }
    dialog(tx("Image avant / après"), tx("Avec une capture de ta partie, c'est mieux. Prends-la normalement : le filtre n'y est pas, l'appli l'ajoute sur la moitié droite."),
           { tx("Ma capture"), tx("Image de Rust"), tx("Annuler") }, [this](int r, const juce::StringArray&)
           {
               if (r == 1) importShots([this] { savePoster(); });
               if (r == 2) savePoster();
           });
}

void MainComponent::savePoster()
{
    savePicture(shots->poster(vision->on.getToggleState() ? vv::seen(effective(), vv::need(shots->light), reach()) : effective()), tx(selected));
}

void MainComponent::savePicture(const juce::Image& img, const juce::String& name)
{
    chooser = std::make_unique<juce::FileChooser>(tx("Enregistrer l'image"),
        juce::File::getSpecialLocation(juce::File::userPicturesDirectory).getChildFile("VX Optic - " + juce::File::createLegalFileName(name) + ".jpg"), "*.jpg");
    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [this, img](const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (file == juce::File()) return;
        juce::MemoryOutputStream out;
        juce::JPEGImageFormat jpg;
        jpg.setQuality(0.92f);
        const bool ok = img.isValid() && jpg.writeImageToStream(img, out) && file.replaceWithData(out.getData(), out.getDataSize());
        dialog(ok ? tx("Image prête") : tx("Export impossible"), ok ? file.getFileName() : tx("Le fichier n'a pas pu être écrit à cet endroit."),
               ok ? juce::StringArray { tx("Ouvrir le dossier"), "OK" } : juce::StringArray { "OK" }, [ok, file](int r, const juce::StringArray&) { if (ok && r == 1) file.revealToUser(); });
    });
}

// OBS films the game before the filter: the same colours go in a file it knows how to lay over the picture
void MainComponent::exportObs()
{
    chooser = std::make_unique<juce::FileChooser>(tx("Filtre pour OBS"),
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("VX Optic - " + juce::File::createLegalFileName(tx(selected)) + ".cube"), "*.cube");
    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [this](const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (file == juce::File()) return;
        const auto look = effective();
        const auto table = vv::cube(vv::matrix(look), vv::ramp(look));
        if (!file.replaceWithData(table.data(), table.size())) { dialog(tx("Export impossible"), tx("Le fichier n'a pas pu être écrit à cet endroit."), { "OK" }); return; }
        dialog(tx("Filtre pour OBS prêt"), tx("Dans OBS :\n1. Clic droit sur ta capture de jeu, puis Filtres\n2. Le + en bas à gauche, puis « Appliquer une LUT »\n3. Parcourir, et choisis ce fichier\n\nSi tu changes de réglages, refais l'export.")
                   + (vision->on.getToggleState() ? tx(" Vision auto n'est pas dans le fichier : elle bouge avec le jeu.") : juce::String()),
               { tx("Ouvrir le dossier"), "OK" }, [file](int r, const juce::StringArray&) { if (r == 1) file.revealToUser(); });
    });
}

void MainComponent::importProfile()
{
    chooser = std::make_unique<juce::FileChooser>(tx("Importer un profil"), juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
                                                  "*.vxvision;*.json");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& fc)
    {
        if (fc.getResult() != juce::File()) readProfile(fc.getResult());
    });
}

void MainComponent::readProfile(const juce::File& file)
{
    const auto json = file.getSize() < 100000 ? juce::JSON::parse(file.loadFileAsString()) : juce::var();
    if (!json.hasProperty("reglages"))
    {
        dialog(tx("Profil illisible"), tx("Ce fichier n'est pas un profil VX Optic."), { "OK" });
        return;
    }
    selectTab(0);
    const auto name = json["nom"].toString().trim();
    adopt(name.isEmpty() ? file.getFileNameWithoutExtension() : name, json["reglages"]);
}

void MainComponent::importShots(std::function<void()> then)
{
    chooser = std::make_unique<juce::FileChooser>(tx("Importer des captures"), juce::File::getSpecialLocation(juce::File::userPicturesDirectory),
                                                  "*.png;*.jpg;*.jpeg");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                             | juce::FileBrowserComponent::canSelectMultipleItems,
                         [this, then](const juce::FileChooser& fc)
    {
        if (!fc.getResults().isEmpty() && addShots(fc.getResults()) && then) then();
    });
}

// false when one of them could not be opened
bool MainComponent::addShots(const juce::Array<juce::File>& files)
{
    int bad = 0;
    for (auto& f : files)
    {
        if (shots->files().contains(f.getFullPathName())) continue;
        if (juce::ImageFileFormat::loadFrom(f).isValid()) shots->add(f);
        else ++bad;
    }
    if (bad > 0) dialog(tx("Image illisible"), juce::String(bad) + tx(" fichier(s) n'ont pas pu être ouverts (PNG ou JPG seulement)."), { "OK" });
    shots->pick((int) shots->shots.size() - 1);
    shots->onChange(true);
    return bad == 0;
}

void MainComponent::save()
{
    saving.stopTimer();
    props->setValue("custom", juce::JSON::toString(toVar(custom), true));
    juce::Array<juce::var> list;
    for (auto& [n, v] : user)
    {
        auto* o = new juce::DynamicObject();
        o->setProperty("name", n);
        o->setProperty("values", toVar(v));
        list.add(o);
    }
    props->setValue("profiles", juce::JSON::toString(juce::var(list), true));
    props->setValue("selected", gameOn.isNotEmpty() ? beforeGame : selected);  // the PC may be switched off in the middle of a game
    auto* soft = new juce::DynamicObject();
    for (auto& [n, k] : strengths) soft->setProperty(n, k);
    props->setValue("strength", juce::JSON::toString(juce::var(soft), true));
    props->setValue("monitorsOff", monitorsOff.joinIntoString("\n"));
    props->setValue("shots", shots->files().joinIntoString("\n"));
    auto* g = new juce::DynamicObject();
    for (auto& [exe, p] : games) g->setProperty(exe, p);
    props->setValue("games", juce::JSON::toString(juce::var(g), true));
    auto* k = new juce::DynamicObject();
    for (auto& [id, key] : keysPage->keys) k->setProperty(id, key);
    props->setValue("hotkeys", juce::JSON::toString(juce::var(k), true));
    props->setValue("wheel", slices.joinIntoString("\n"));
    props->setValue("bubbles", keysPage->bubbles.getToggleState());
}

// The new copy, in the place of this one. The filter is off before it starts, so it reads the screen's own ramp as its base
bool MainComponent::startAgain(const juce::File& me, const juce::String& how)
{
    const bool wasOn = active;
    props->setValue("resumeOn", wasOn);
    save();
    props->saveIfNeeded();
    display.off();
    if (me.startAsProcess(how)) { hdrCut.clear(); juce::JUCEApplication::getInstance()->systemRequestedQuit(); return true; }  // the new copy reads which HDR to give back
    props->removeValue("resumeOn");
    if (wasOn) setActive(true);
    return false;
}

// "--mic": the microphone was refused, the player allowed it, and the app started again by itself
void MainComponent::micIsBack()
{
    selectTab(6);
    bubble.say(juce::Colour(0xff5ee6a8), [](auto& g, auto box) { ui::drawIcon(g, "mic", box, ui::dark); }, tx("Micro autorisé par Windows"), 2500);
}

void MainComponent::timerCallback()
{
    // Ten times a second only while there is a game's light to watch, twice otherwise
    const bool following = active && vision->on.getToggleState() && game.isNotEmpty();
    const int step = following ? 1 : 5;
    if (getTimerInterval() != step * 100)
    {
        ticks -= ticks % 5;
        gameTicks -= gameTicks % 5;
        startTimer(step * 100);
    }
    if (previewDirty && isShowing()) showPreview();
    if (newsDue && isShowing() && !barred) { newsDue = false; if (knownHere) openNews(false); else openGuide(); }
    ticks += step;
    if (ticks % 20 == 0 && clipsPage->micIsBack() && startAgain(juce::File::getSpecialLocation(juce::File::currentExecutableFile), "--updated --mic")) return;
    if (!hdrCut.isEmpty() && !active && ticks % 20 == 0 && vv::fullScreenGame().isEmpty()) giveHdrBack();  // never in a game: the screen goes black
    if (barred && !toldBarred && ticks > 30 && !isShowing())  // started with Windows, straight near the clock
    {
        toldBarred = true;
        tray->showInfoBubble("VX Optic", tx("Connecte ton Discord pour continuer : clique sur l'icône de VX Optic."));
    }
    // In a game the filter is checked twice a second, and put back whatever Windows reads back every 10 s
    if (display.isOn() && ticks % (game.isNotEmpty() ? 5 : 20) == 0) display.keep(game.isNotEmpty() && ticks % 100 == 0);
    // A game taking or leaving the screen can drop the filter without Windows saying so: put it back now, then twice
    // more, as the screen mode takes a few seconds to settle
    if (display.isOn())
    {
        if (ticks % 5 == 0)
            if (const auto now = vv::fullScreenGame(); now != game)
            {
                game = now;
                gameTicks = 0;
                if (now.isNotEmpty()) gameScreen = vv::frontScreen();
            }
        if (gameTicks == 0 || gameTicks == 20 || gameTicks == 50) { display.keep(true); previewDirty = true; }
        if (gameTicks < 1000) gameTicks += step;
    }
    watchLight();
    if (following && isShowing()) showPreview();  // the window is open on another screen: its eye follows the game's
    if (refused && game.isEmpty() && isShowing()) { refused = false; askUnlock(); }
    if (clipsPage->on.getToggleState() && ticks % 10 == 0) updateRecorder();
    if (cs2->isOn()) if (const int kills = moments.quiet(juce::Time::getMillisecondCounterHiRes() / 1000); kills > 0) cs2Streak(kills);
    if (ticks % 30 == 0 && !barred) watchGames();
    if (ticks % 600 == 0 && ui::updatesAlone(*props, updateVersion) && unseen()) installUpdate(updateUrl, true);
    if (ticks % 30 == 0) tellDiscord();
    if (ticks % 3000 == 0 || ticks == 80) watchMouse();
    const bool clipsLater = !props->containsKey("clipAsked") && !clipsPage->on.getToggleState() && playedMinutes() >= 20;
    if ((offered.first.isNotEmpty() || clipsLater || (discordSeen > 0 && !props->containsKey("onDiscord"))) && playing.isEmpty() && ticks % 10 == 0 && isShowing() && juce::Process::isForegroundProcess() && juce::Component::getCurrentlyModalComponent() == nullptr
        && sheet == nullptr && sight == nullptr && guide == nullptr && news == nullptr && look == nullptr && week == nullptr)
    {
        if (offered.first.isNotEmpty())
        {
            offerProfile();
            if (!props->containsKey("onDiscord")) discordSeen = 0;  // one question at a time: the other after the next game
        }
        else if (clipsLater)
        {
            props->setValue("clipAsked", true);
            discordSeen = 0;
            dialog(tx("Garder tes meilleurs moments ?"),
                   tx("Quand ça tire fort ou que tu cries, le clip se sauve tout seul. Quand tu fermes le jeu, ton best-of est prêt à poster. Pour ça, VX Optic garde les dernières secondes de ta partie et écoute le jeu et ton micro. Ta voix n'est pas dans les clips, et rien ne quitte ton PC. Ça s'éteint dans « Clips »."),
                   { tx("Oui, les garder"), tx("Non merci") }, [this](int r, const juce::StringArray&) { if (r == 1) { clipsPage->begin(); selectTab(6); } });
        }
        else
            dialog(tx("Le montrer à tes potes ?"),
                   tx("Quand tu joues, ton profil Discord peut afficher ton jeu, ton profil VX Optic et deux boutons : avoir l'appli, rejoindre notre Discord. Rien d'autre n'est montré, et ça s'enlève quand tu veux dans « Partager »."),
                   { tx("Oui, l'afficher"), tx("Non merci") }, [this](int r, const juce::StringArray&) { showOnDiscord(r == 1); });
    }
}

// Something that covers the page: it fades in
void MainComponent::appear(juce::Component& c)
{
    addChildComponent(c);
    resized();  // the fade below keeps the place it finds
    c.setVisible(true);
    if (ui::still) return;
    if (entering != nullptr) entering->setAlpha(1.0f);
    c.setAlpha(0.0f);
    entering = &c;
    entrance.start();
}

void MainComponent::dialog(const juce::String& title, const juce::String& message, const juce::StringArray& buttons,
                           std::function<void(int, const juce::StringArray&)> done,
                           const std::vector<std::pair<juce::String, juce::String>>& fields, int timeoutMs)
{
    // Deferred: a dialog opened from another one's answer is built once that one is gone (clean frosted backdrop)
    juce::Component::SafePointer<MainComponent> self(this);
    juce::MessageManager::callAsync([self, title, message, buttons, done, fields, timeoutMs]
    {
        if (self == nullptr) return;
        auto* d = new ui::GlassDialog(*self, title, message, buttons, fields);
        auto values = d->values;
        self->appear(*d);
        d->enterModalState(true, juce::ModalCallbackFunction::create([done, values](int r) { if (done) done(r, *values); }), true);
        if (!d->editors.empty()) d->editors.front()->grabKeyboardFocus();
        else d->grabKeyboardFocus();
        if (timeoutMs > 0)
            juce::Timer::callAfterDelay(timeoutMs, [p = juce::Component::SafePointer<ui::GlassDialog>(d)] { if (p != nullptr) p->finish(0); });
    });
}

// ---------------------------------------------------------------- Account and forum

void MainComponent::selectTab(int index)
{
    const bool other = std::exchange(tab, index) != index;
    for (auto& b : nav) b->setToggleState(b->tab == index, juce::dontSendNotification);
    if (ui::code) repaint();
    performancePage->setVisible(index == 4);
    if (index == 4) performancePage->refresh();
    gamesPage->setVisible(index == 10);
    if (index == 10) gamesPage->refresh();
    cross->setVisible(index == 5);
    clipsPage->setVisible(index == 6);
    if (index == 6) { clipsPage->refresh(); updateRecorder(); }
    pointerPage->setVisible(index == 9);
    if (index == 9) pointerPage->refresh();
    livePage->setVisible(index == 8);
    if (index == 8) livePage->refresh(effective());
    macrosPage->setVisible(index == 7);
    resolutionPage->setVisible(index == 3);
    if (index == 3) resolutionPage->refresh();
    keysPage->setVisible(index == 2);
    if (index == 2) refreshKeyActions();
    for (juce::Component* c : { (juce::Component*) &heading, (juce::Component*) &sub, (juce::Component*) &editorView, (juce::Component*) shots.get(),
                                (juce::Component*) card.get(), (juce::Component*) vision.get(), (juce::Component*) &screensBtn, (juce::Component*) &shareBtn, (juce::Component*) profiles.get(), (juce::Component*) &power })
        c->setVisible(index == 0);
    undoBtn->setVisible(index == 0 && !past.empty());
    forumPage->setVisible(index == 1);
    if (index == 1) forumRefresh();
    type("cd ", "cd ", tx(ui::explained(index).title).toLowerCase());
    if (helpBtn != nullptr)
        if (const auto met_ = props->getValue("explained"), page = "/" + juce::String(index) + "/"; other && !met_.contains(page))  // the first time on a page, the "?" beats once
        {
            props->setValue("explained", met_ + page);
            helpBtn->call();
        }
    if (other && pageIn != nullptr) pageIn->play(*this, getLocalBounds().withTrimmedLeft(kRail).withTrimmedTop(kHeader));
}

void MainComponent::applyAccount()
{
    const bool premium = account->premium();
    forumPage->setPremium(premium);
    if (cross != nullptr) cross->accountChanged();
    accountBtn.setButtonText(account->busy() ? tx("Connexion…")
                             : !account->connected() ? juce::String(tx("Se connecter"))
                             : account->displayName() + tx(" · ") + ui::gradeOf(account->grade()).name);
    accountBtn.setToggleState(account->grade() != "basic", juce::dontSendNotification);
    accountBtn.setTint(ui::gradeOf(account->grade()).colour);
    if (sheet != nullptr) sheet->perks.back().text = premiumPerk();
    for (auto& c : editor->cards) c->setLocked(!premium);
    vision->force.slider.setValue(juce::jmin(props->getDoubleValue("visionForce", ui::VisionCard::kForce.def), premium ? 100.0 : (double) colourCap()), juce::dontSendNotification);
    profiles->refresh();
    clipsPage->allowLongest(account->opens(1), account->connected() && account->known());
    pointerPage->allow([this](int tier) { return account->opens(tier); }, account->connected() && account->known());
    gamesPage->lock(!premium);
    if (account->connected() && account->known() && !account->opens(ui::skin->tier))  // the grade that gave this theme has ended
        juce::MessageManager::callAsync([self = juce::Component::SafePointer<MainComponent>(this)]  // the grade can be known before the window exists
        {
            if (self == nullptr || self->account->opens(ui::skin->tier)) return;
            ui::pickSkin(ui::skins[0]);
            self->reskin();
        });
    performancePage->allowTuning(account->team());
    if (profiles != nullptr && heading.getText().isNotEmpty()) select(selected);  // sub text and the values on screen follow the grade
    accountBtn.setTooltip(account->connected() ? tx("Mon compte Visxeur (le même que dans Visxeur Audio)")
                                               : tx("Se connecter avec Discord"));
    gate();
}

// VX Optic works with a Discord account: until there is one, its sign-in covers the window and nothing of the app runs.
// Offline, the account of the last time still counts
void MainComponent::gate()
{
    const bool now = !account->connected() || (account->known() && account->discordName().isEmpty());
    if (now == barred) return;
    if (now)
    {
        const bool on = active;
        crossWas = cross->isOn();
        if (crossWas) { cross->setActive(false); cross->settings().setValue("shown", true); }
        live.close();
        comparing = false;
        gameMode({});
        news = nullptr;
        guide = nullptr;
        sight = nullptr;
        look = nullptr;
        week = nullptr;
        setActive(false);
        barred = true;
        wasOn = on;
        if (sheet == nullptr) accountMenu();
        insist();  // signed out from the window itself: the same one stays
    }
    else
    {
        barred = false;
        setActive(wasOn);
        if (crossWas) cross->setActive(true);
        juce::Timer::callAfterDelay(1300, [self = juce::Component::SafePointer<MainComponent>(this)] { if (self != nullptr && !self->barred) self->sheet = nullptr; });  // the time to see who it is
    }
    macrosPage->hold(barred);
    repaint();
    updateRecorder();
}

void MainComponent::insist()
{
    sheet->onClose = nullptr;
    sheet->insist(tx("VX Optic s'utilise avec ton compte Discord : ton grade, tes réglages et le forum te suivent sur tous tes PC."), [] { return std::make_unique<ui::Taste>(); });
}

// The account window, under the title bar so the app can still be moved while the browser is open
void MainComponent::accountMenu()
{
    auto shut = [self = juce::Component::SafePointer<MainComponent>(this)] { juce::MessageManager::callAsync([self] { if (self != nullptr) self->sheet = nullptr; }); };
    if (sheet != nullptr) { if (!barred) shut(); return; }
    using S = ui::AccountSheet;
    sheet = std::make_unique<S>(*account, false, std::vector<S::Perk> {
          { tx("Filtre, résolution, clips, réticule, macros"), S::basic }, { tx("Réglages gardés sur ton compte, d'un PC à l'autre"), S::basic }, { tx("Couleurs jusqu'à 62, clips de 3 min, thème Galaxie"), S::booster },
          { premiumPerk(), S::premium } });
    if (barred) insist();
    else sheet->onClose = shut;
    appear(*sheet);
    sheet->grabKeyboardFocus();
}

// tier: who it is kept for, as in Account::opens
void MainComponent::askPremium(const juce::String& why, int tier)
{
    const bool connected = account->connected();
    const auto premium = tx("\n\nPremium : couleurs jusqu'à 150, tous les réglages, profils nuit, profil, réticule et résolution automatiques par jeu, forum, thème Or et curseur Éclair, plus tout ce qu'ont les Boosters. Il s'obtient sur le Discord Visxeur."),
               booster = tx("\n\nBooster : couleurs jusqu'à 62, clips de 3 minutes, thème Galaxie, curseur Étoile, réticules Carré et Losange. Booste le Discord Visxeur, ton grade arrive tout seul.");
    dialog(tier == 1 ? tx("Réservé aux Boosters") : tx("Réservé au Premium"),
           why + (tier == 1 ? booster + premium : premium + booster),
           { connected ? (tier == 1 ? tx("Devenir Booster") : tx("Passer Premium")) : tx("Se connecter"), tx("Plus tard") },
           [this, connected](int r, const juce::StringArray&)
           {
               if (r != 1) return;
               if (connected) juce::URL(account->inviteUrl()).launchInDefaultBrowser();
               else accountMenu();
           });
}

void MainComponent::forumRefresh()
{
    juce::Component::SafePointer<MainComponent> self(this);
    const auto kind = forumPage->kind;
    static constexpr const char* apps[] { "vision", "cross", "clip" };
    account->call(juce::String("/visxeur/api/forum?app=") + apps[kind] + "&" + forumPage->query(), {}, [self, kind](int st, juce::var r)
    {
        if (self == nullptr || self->forumPage->kind != kind) return;  // the other list was picked meanwhile
        if (st != 200) { self->forumPage->setStatus(apiError(st, r)); return; }
        self->forumPage->setItems(r["configs"]);
        self->forumPage->setPremium(self->account->premium());
    });
}

// The Rust picture of the small previews
const juce::Image& MainComponent::scene(bool dark)
{
    auto& img = scenes[dark];
    if (img.isNull()) img = ui::Preview::crop(ui::Preview::load(shots->shots[dark ? 2 : 1], 640), 270, 152);
    return img;
}

// That picture, the right half through these settings. Made for the dark: shown in the dark
juce::Image MainComponent::halfThrough(const vv::Values& v)
{
    const auto& from = scene(vv::ramp(v)[1][40] > 1.4f * 40.0f / 255.0f);
    const int w = from.getWidth(), h = from.getHeight();
    auto out = from.createCopy();
    juce::Graphics g(out);
    g.drawImage(ui::filtered(from, v), w / 2, 0, w / 2, h, w / 2, 0, w / 2, h);
    g.setColour(juce::Colours::white);
    g.fillRect(w / 2 - 1, 0, 3, h);
    return out;
}

// A shared profile or crosshair. A padlock when this account does not get its settings
juce::Image MainComponent::thumbnail(const juce::var& settings)
{
    const bool aim = forumPage->kind == ui::ForumPage::crosshairs;
    if (settings.isObject() && !aim) return halfThrough(fromVar(settings));
    auto out = scene(false).createCopy();
    juce::Graphics g(out);
    if (aim && settings.isObject()) { ui::CrossPage::drawShared(g, settings, out.getBounds().toFloat()); return out; }
    g.fillAll(ui::bg.withAlpha(0.6f));
    ui::drawIcon(g, "lock", out.getBounds().toFloat().withSizeKeepingCentre(48.0f, 48.0f), ui::text, 2.0f);
    return out;
}

void MainComponent::forumShare()
{
    const bool aim = forumPage->kind == ui::ForumPage::crosshairs;
    if (!account->premium()) { askPremium(aim ? tx("Partager un réticule sur le forum est réservé au Premium.") : tx("Partager un profil sur le forum est réservé au Premium.")); return; }
    const auto name = aim ? cross->current() : selected;
    dialog(aim ? tx("Partager mon réticule") : tx("Partager mon profil"),
           (aim ? tx("Ton réticule « ") : tx("Les réglages actuels (profil « ")) + tx(name) + (aim ? tx(" » part sur le forum, visible par tout le monde.") : tx(" ») partent sur le forum, visibles par tout le monde.")),
           { tx("Publier"), tx("Annuler") },
           [this, aim](int r, const juce::StringArray& v)
           {
               if (r != 1) return;
               if (v[0].isEmpty()) { dialog("Forum", tx("Donne-lui un titre."), { "OK" }); return; }
               auto* o = new juce::DynamicObject();
               o->setProperty("type", aim ? "cross" : "vision");
               o->setProperty("titre", v[0]);
               o->setProperty("reglages", aim ? cross->look() : toVar(vv::faded(values, strengthOf(selected))));
               juce::Component::SafePointer<MainComponent> self(this);
               account->call("/visxeur/api/forum", juce::var(o), [self](int st, juce::var res)
               {
                   if (self == nullptr) return;
                   self->dialog("Forum", st == 200 ? tx("C'est en ligne dans le forum.") : apiError(st, res), { "OK" });
                   self->forumRefresh();
               });
           },
           { { tx("Titre"), name == customName() ? juce::String() : tx(name) } });
}

// Installing adds the profile to the list on the left: nothing the user made is replaced
void MainComponent::forumInstall(int id, const juce::String& title, const juce::String& exe)
{
    const bool open = exe.isNotEmpty() || std::any_of(forumPage->items.begin(), forumPage->items.end(), [id](auto& i) { return i->id == id && i->open; });
    if (!account->premium() && !open) { askPremium(tx("Installer les profils des autres est réservé au Premium.")); return; }
    juce::Component::SafePointer<MainComponent> self(this);
    account->call("/visxeur/api/forum/" + juce::String(id), {}, [self, title, exe](int st, juce::var res)
    {
        if (self == nullptr) return;
        const bool aim = res["type"].toString() == "cross";
        if (st != 200 || (res["type"].toString() != "vision" && !aim) || !res["reglages"].isObject())
        {
            self->dialog("Forum", st != 200 ? apiError(st, res) : tx("Ce n'est pas un profil VX Optic."), { "OK" });
            return;
        }
        if (aim)
        {
            const auto got = self->cross->adopt(title, res["reglages"]);
            self->forumRefresh();
            self->dialog("Forum", tx("« ") + got + tx(" » est ajouté à tes réticules, et sélectionné."), { "OK" });
            return;
        }
        const auto name = self->adopt(title, res["reglages"]);
        if (exe.isNotEmpty())  // from the game itself: on, and with this game from now on
        {
            if (self->account->premium()) { self->games[vv::gameKey(exe)] = name; self->save(); }
            if (!self->active) self->setActive(true);
            return;
        }
        self->forumRefresh();
        self->dialog("Forum", tx("« ") + name + tx(" » est ajouté à tes profils, et sélectionné."), { "OK" });
    });
}

void MainComponent::forumDelete(int id, const juce::String& title)
{
    dialog(tx("Supprimer « ") + title + tx(" » ?"), tx("Il disparaît du forum pour tout le monde."), { tx("Supprimer"), tx("Annuler") },
           [this, id](int r, const juce::StringArray&)
           {
               if (r != 1) return;
               juce::Component::SafePointer<MainComponent> self(this);
               account->call("/visxeur/api/forum/" + juce::String(id) + "/supprimer", juce::var(new juce::DynamicObject()),
                             [self](int st, juce::var res)
                             {
                                 if (self == nullptr) return;
                                 if (st != 200) self->dialog("Forum", apiError(st, res), { "OK" });
                                 self->forumRefresh();
                             });
           });
}

// ---------------------------------------------------------------- Window

void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(ui::bg);
    g.setColour(ui::cardTop);
    if (!barred) g.fillRect(0, 0, kRail, getHeight());
    if (ui::code) ui::drawCode(g, getLocalBounds().withTrimmedLeft(kRail).withTrimmedTop(kHeader + 76), tab == 1 || tab == 2 || tab == 7 ? 0.04f : 0.11f);  // fainter where words are straight on it
    g.setOpacity(1.0f);
    const int size = juce::roundToInt(38.0f * g.getInternalContext().getPhysicalPixelScaleFactor());
    if (mark.getWidth() != size) mark = juce::NativeImageType().convert(logo.rescaled(size, size, juce::Graphics::highResamplingQuality));
    g.drawImage(mark, { (float) kRail * 0.5f - 19.0f, 14.0f, 38.0f, 38.0f }, juce::RectanglePlacement::centred);
}

void MainComponent::resized()
{
    const int w = getWidth(), h = getHeight();
    if (sheet != nullptr) sheet->setBounds(getLocalBounds().withTrimmedTop(kHeader));
    if (sight != nullptr) sight->setBounds(getLocalBounds().withTrimmedTop(kHeader));
    if (news != nullptr) news->setBounds(getLocalBounds().withTrimmedTop(kHeader));
    if (guide != nullptr) guide->setBounds(getLocalBounds().withTrimmedTop(kHeader));
    if (look != nullptr) look->setBounds(getLocalBounds().withTrimmedTop(kHeader));
    if (week != nullptr) week->setBounds(getLocalBounds().withTrimmedTop(kHeader));
    const int n = (int) nav.size() - 1, step = juce::jmin(74, (h - 72 - 82) / n);
    for (int i = 0; i < n; ++i) nav[(size_t) i]->setBounds(4, 72 + i * step, kRail - 8, juce::jmin(60, step));
    nav.back()->setBounds(4, h - 80, kRail - 8, 72);
    brand.setBounds(kRail + 24, 0, 140, kHeader);
    if (rain != nullptr) rain->setBounds(0, 60, kRail, h - 60);
    if (boot != nullptr) boot->setBounds(getLocalBounds());
    closeBtn.setBounds(w - 46, 0, 46, 34);
    maxBtn.setBounds(w - 92, 0, 46, 34);
    minBtn.setBounds(w - 138, 0, 46, 34);
    accountBtn.setBounds(w - 138 - 14 - 200, 9, 200, 40);
    const int news_ = updateUrl.isNotEmpty() && !updateBusy ? 164 : 44;
    updateBtn.setBounds(accountBtn.getX() - 6 - news_, 9, news_, 40);
    if (soundBtn != nullptr) soundBtn->setBounds(updateBtn.getX() - 4 - 44, 9, 44, 40);
    flags.setBounds(updateBtn.getX() - 4 - 44 - 6 - 68, 9, 68, 40);
    if (skinBtn != nullptr) skinBtn->setBounds(flags.getX() - 4 - 44, 9, 44, 40);
    if (helpBtn != nullptr) helpBtn->setBounds(flags.getX() - 4 - 88, 9, 44, 40);
    if (findBtn != nullptr)
    {
        findBtn->setBounds(flags.getX() - 4 - 132, 9, 44, 40);
        findBtn->setVisible(findBtn->getX() >= brand.getRight());  // a small window with an update to say: the keyboard still opens it
    }
    if (prompt != nullptr) prompt->setBounds(kRail + 24, 0, flags.getX() - 144 - kRail - 24, kHeader);

    auto body = getLocalBounds().withTrimmedLeft(kRail).withTrimmedTop(kHeader + 6).reduced(28, 0).withTrimmedBottom(20);
    for (juce::Component* page : { (juce::Component*) forumPage.get(), (juce::Component*) keysPage.get(), (juce::Component*) resolutionPage.get(), (juce::Component*) pointerPage.get(),
                                   (juce::Component*) performancePage.get(), (juce::Component*) gamesPage.get(), (juce::Component*) clipsPage.get(), (juce::Component*) livePage.get(), (juce::Component*) macrosPage.get(), (juce::Component*) cross.get() }) page->setBounds(body);
    auto head = body.removeFromTop(60);
    power.setBounds(head.removeFromRight(176).withSizeKeepingCentre(176, 50));
    screensBtn.setBounds(head.removeFromRight(150).withSizeKeepingCentre(150, 50));
    shareBtn.setBounds(head.removeFromRight(116).withSizeKeepingCentre(116, 50));
    if (undoBtn != nullptr) undoBtn->setBounds(head.removeFromRight(52).withSizeKeepingCentre(44, 44));
    heading.setBounds(head.removeFromTop(36));
    sub.setBounds(head.removeFromTop(22));
    body.removeFromTop(16);
    profiles->setBounds(body.removeFromTop(ui::ProfilesPanel::kHeight + 8));
    body.removeFromTop(10);
    auto side = body.removeFromRight(juce::jlimit(320, 372, body.getWidth() / 3));
    vision->setBounds(side.removeFromTop(vision->preferredHeight()).withTrimmedRight(10));  // as wide as the sections under it
    side.removeFromTop(10);
    editorView.setBounds(side);
    body.removeFromRight(14);
    // The picture keeps its 16:9 when there is room, with the status line right under it
    auto picture = body.removeFromTop(juce::jmin(body.getWidth() * 9 / 16 + ui::Preview::kChips, body.getHeight() - 14 - 68));
    shots->setBounds(picture);
    body.removeFromTop(14);
    card->setBounds(body.removeFromTop(68));
    editor->setSize(editorView.getWidth() - 10, editor->getHeight());
    editor->resized();
}

void MainComponent::toggleMaximise()
{
    auto* window = getTopLevelComponent();
    if (maximised)
        window->setBounds(restoreBounds);
    else
    {
        restoreBounds = window->getBounds();
        if (auto* d = juce::Desktop::getInstance().getDisplays().getDisplayForRect(restoreBounds))
            window->setBounds(d->userArea);  // the work area, so the taskbar stays visible
    }
    maximised = !maximised;
    maxBtn.maximised = maximised;
    maxBtn.setTooltip(maximised ? tx("Restaurer") : tx("Agrandir"));
    maxBtn.repaint();
}

// The header works as the title bar: drag to move, double-click to maximise
void MainComponent::mouseDown(const juce::MouseEvent& e)
{
    dragging = e.y < kHeader && !maximised;
    if (dragging) dragger.startDraggingComponent(getTopLevelComponent(), e.getEventRelativeTo(getTopLevelComponent()));
}

void MainComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (dragging) dragger.dragComponent(getTopLevelComponent(), e.getEventRelativeTo(getTopLevelComponent()), nullptr);
}

void MainComponent::mouseDoubleClick(const juce::MouseEvent& e)
{
    if (e.y < kHeader) toggleMaximise();
}

// ---------------------------------------------------------------- In-app update (GitHub releases tagged optic-v…, published by the CI)

static int versionKey(const juce::String& v)
{
    const auto p = juce::StringArray::fromTokens(v.fromLastOccurrenceOf("v", false, true), ".", "");  // "optic-v0.4.0" or "0.4.0"
    return p[0].getIntValue() * 1000000 + p[1].getIntValue() * 1000 + p[2].getIntValue();
}

void MainComponent::checkUpdate(bool manual)
{
    if (updateBusy) return;
    updateBusy = true;
    if (manual) showUpdate();
    juce::Component::SafePointer<MainComponent> self(this);
    juce::Thread::launch([self, manual, net = account->net]
    {
        // VX Optic releases are never "latest" (that one is Visxeur Audio's), so take the newest optic-v… in the list
        int st = 0;
        const auto in = net->get(juce::URL("https://api.github.com/repos/visstickccb/graphify/releases?per_page=40"),
                                 "User-Agent: VXOptic\r\nAccept: application/vnd.github+json", 10000, &st);
        const auto list = in != nullptr && st == 200 ? juce::JSON::parse(in->readEntireStreamAsString()) : juce::var();
        juce::String tag, url;
        bool reached = list.isArray();
        if (auto* rels = list.getArray())
            for (auto& r : *rels)
            {
                const auto t = r["tag_name"].toString();
                if (!t.startsWith("optic-v") || (bool) r["draft"] || (bool) r["prerelease"] || versionKey(t) <= versionKey(tag)) continue;
                if (auto* assets = r["assets"].getArray())
                    for (auto& a : *assets)
                        if (a["name"].toString().endsWithIgnoreCase(".exe")) { tag = t; url = a["browser_download_url"].toString(); }
            }
        juce::MessageManager::callAsync([self, manual, tag, url, reached, offline = st == 0]
        {
            if (self == nullptr) return;
            auto& m = *self;
            m.updateBusy = false;
            m.updateTimer.startTimer(offline ? 30 * 1000 : 60 * 60 * 1000);  // started with Windows, before the connection: ask again soon
            const auto mine = juce::JUCEApplication::getInstance()->getApplicationVersion();
            const bool newer = url.isNotEmpty() && versionKey(tag) > versionKey(mine);
            if (!reached && !manual) return m.showUpdate();  // no connection: what was known still holds
            m.updateUrl = newer ? url : juce::String();
            m.updateVersion = newer ? tag.fromLastOccurrenceOf("v", false, true) : juce::String();
            m.updateBtn.setToggleState(newer, juce::dontSendNotification);
            m.updateBtn.setTooltip(newer ? tx("Version ") + m.updateVersion + tx(" disponible : clique pour l'installer")
                                         : tx("Rechercher une mise à jour"));
            m.showUpdate();
            if (newer && manual) m.downloadUpdate(url, m.updateVersion);
            else if (newer && !ui::updatesAlone(*m.props, m.updateVersion) && m.isShowing() && juce::Process::isForegroundProcess()) ui::tellUpdate(m, m.tray.get(), *m.props, "VX Optic", m.updateVersion, [&m, url] { m.downloadUpdate(url, m.updateVersion); });
            else if (newer && m.updateTold == 0) m.tellUpdate();
            else if (manual)
                m.dialog(tx("Mise à jour"), !reached ? tx("Impossible de joindre GitHub, vérifie ta connexion.")
                                                     : tx("Tu as déjà la dernière version (") + mine + ").", { "OK" });
        });
    });
}

void MainComponent::showUpdate()
{
    updateBtn.setButtonText(updateBusy ? tx("…") : updateUrl.isNotEmpty() ? tx("Mise à jour ") + updateVersion : juce::String::fromUTF8("↻"));
    resized();
}

// On the screen, over the game too: when it is found, then after each game until it is installed
void MainComponent::tellUpdate()
{
    const auto now = juce::Time::getMillisecondCounter();
    if (updateUrl.isEmpty() || ui::updatesAlone(*props, updateVersion) || (updateTold != 0 && now - updateTold < 20 * 60 * 1000)) return;  // leaving a game for a moment is not its end
    updateTold = now;
    bubble.say(ui::cyan, [](auto& g, auto box) { ui::drawIcon(g, "down", box, ui::dark); }, tx("Mise à jour ") + updateVersion + tx(" disponible : ouvre VX Optic pour l'installer"), 8000);
}

void MainComponent::downloadUpdate(const juce::String& url, const juce::String& version)
{
    const bool alone = props->getBoolValue("updateAlone");
    dialog(tx("Mise à jour ") + version,
           tx("VX Optic ") + version + tx(" va être téléchargé puis l'appli redémarre toute seule. Tes profils, tes réglages et ton compte sont gardés.")
               + (alone ? juce::String() : tx("\n\n« Toujours toute seule » : les prochaines s'installeront quand tu n'es pas devant ton PC.")),
           alone ? juce::StringArray { tx("Mettre à jour"), tx("Plus tard") } : juce::StringArray { tx("Mettre à jour"), tx("Toujours toute seule"), tx("Plus tard") },
           [this, url, alone](int r, const juce::StringArray&)
           {
               if (r == 2 && !alone) props->setValue("updateAlone", true);
               if (r == 1 || (r == 2 && !alone)) installUpdate(url, false);
           });
}

// Is this a moment when the app can start again without anyone seeing it? Also the first minutes after Windows started it near the clock
bool MainComponent::unseen() const
{
    return playing.isEmpty() && !live.isOpen() && !match.making && (vv::nobodyHere(10) || (!isShowing() && ticks < 1800));
}

// quiet: nobody is there to read a dialog, and the window stays where it was
void MainComponent::installUpdate(const juce::String& url, bool quiet)
{
    // Trust boundary: only this repository's release files
    if (updateBusy || !url.startsWith("https://github.com/visstickccb/graphify/releases/download/optic-v")) return;
    if (quiet) { props->setValue("updateTried", updateVersion); props->saveIfNeeded(); }
    updateBusy = true;
    showUpdate();
    updateBtn.setTooltip(tx("Téléchargement de la mise à jour…"));
    juce::Component::SafePointer<MainComponent> self(this);
    juce::Thread::launch([self, url, quiet, net = account->net]
    {
        const auto me = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
        const auto fresh = me.getSiblingFile(me.getFileNameWithoutExtension() + ".new.exe");
        const bool ok = net->program(url, fresh, "VXOptic");
        juce::MessageManager::callAsync([self, ok, me, fresh, quiet]
        {
            if (self == nullptr) return;
            auto& m = *self;
            m.updateBusy = false;
            m.showUpdate();
            const auto old = me.getSiblingFile(me.getFileNameWithoutExtension() + ".old.exe");
            old.deleteFile();
            if (ok && (!quiet || m.unseen()) && me.moveFileTo(old))
            {
                if (fresh.moveFileTo(me))
                {
                    if (m.startAgain(me, quiet && !m.isShowing() ? "--updated --minimized" : "--updated")) return;
                }
                old.moveFileTo(me);  // put the running version back
            }
            fresh.deleteFile();
            if (quiet) return;
            m.dialog(tx("Mise à jour"), tx("La mise à jour n'a pas pu s'installer (connexion ou dossier protégé). "
                                           "Réessaie, ou télécharge-la sur github.com/visstickccb/graphify/releases."), { "OK" });
        });
    });
}

// The flags at the top: every text is set when the window is made
void MainComponent::speak(bool english)
{
    vxlang::save(english);
    props->setValue("resumeOn", active);
    backTo = tab;
    ui::remake(*this, [english] { vxlang::english() = english; });
}

void MainComponent::reskin()
{
    props->setValue("resumeOn", active);
    backTo = tab;
    ui::remake(*this, [] {});
}

void MainComponent::explain()
{
    juce::CallOutBox::launchAsynchronously(std::make_unique<ui::ExplainPanel>(ui::explained(tab)), helpBtn->getBounds(), this);
}

// ---------------------------------------------------------------- "Chercher": everything the app has, by its name

void MainComponent::find()
{
    if (barred || sheet != nullptr || sight != nullptr || guide != nullptr || news != nullptr || look != nullptr || week != nullptr || juce::ModalComponentManager::getInstance()->getNumModalComponents() > 0) return;
    std::vector<ui::Found> all;
    auto add = [&](const juce::String& name, const juce::String& where, const juce::String& words, const char* icon, std::function<void()> go) { all.push_back({ name, where, words, icon, {}, std::move(go) }); };
    for (auto& b : nav)
        if (b->tab >= 0) add(tx(ui::explained(b->tab).title), tx("Page"), tx(ui::explained(b->tab).what), b->icon.toRawUTF8(), [this, t = b->tab] { selectTab(t); });
    using P = ui::PerformancePage;
    auto side = [this](int which) { return [this, which] { selectTab(4); performancePage->show(which); }; };
    add("Best-of", "Clips", tx("montage vidéo tiktok musique rythme edit compilation meilleurs moments"), "video", [this] { selectTab(6); bestOf(); });
    add("Killcam", "Clips", tx("mort revoir ralenti replay tué"), "play", [this] { selectTab(6); replay(); });
    add(tx("Mot magique"), "Clips", tx("voix micro parler dire mot sauver le clip"), "mic", [this] { selectTab(6); clipsPage->openWord(); });
    add(tx("Tout optimiser"), "Performance", tx("PC Windows rapide fps lag gain"), "gauge", side(P::pc));
    add(tx("Bilan du PC"), "Performance", tx("note score lent rame mémoire disque pilote xmp hz"), "bolt", side(P::itsCheck));
    add(tx("Clips et killcam automatiques dans CS2"), tx("Jeux"), tx("counter strike kills ace mort clip tout seul"), "play", [this] { selectTab(10); });
    add(tx("Mode potato"), tx("Jeux"), tx("jeux rust fivem fortnite roblox cs2 gta minecraft graphismes fps"), "pad", [this] { selectTab(10); });
    add(tx("La même sensi dans tous tes jeux"), tx("Jeux"), tx("sensibilité souris convertir rust valorant cs2 apex fortnite visée"), "cross", [this] { selectTab(10); });
    add(tx("Souris"), tx("Curseur"), tx("dpi batterie hz fréquence razer logitech synapse g hub sensibilité"), "pointer", [this] { selectTab(9); pointerPage->turn(1); });
    add(tx("Test FPS"), "Performance", tx("images par seconde mesure avant après"), "gauge", side(P::itsFps));
    add(tx("Le coupable"), "Performance", tx("lag gel saccade ralentit programme qui fait ramer mon jeu"), "search", side(P::itsCulprit));
    add(tx("Test réseau"), "Performance", tx("ping lag internet connexion wifi box coupure latence"), "net", side(P::itsNet));
    if (account->team()) add("Overclock", "Performance", tx("carte graphique MHz nvidia amd"), "flame", side(P::itsTune));
    for (auto& o : vv::windowsOptions) add(tx(o.label), "Performance", tx(o.detail), "gauge", side(P::pc));
    for (auto& d : deeds())
        if (d.id != "wheel" && d.id != "compare" && d.id != "fps")
            all.push_back({ d.name, d.hint, d.id.startsWith("p:") ? tx("profil") : d.id.startsWith("x:") ? tx("réticule viseur") : tx("activer arrêter"), d.id.startsWith("x:") ? "cross" : "", d.colour, [this, id = d.id] { act(id); } });
    for (auto& s : vv::sections)
        for (int i = s.first; i < s.end; ++i) add(tx(vv::params[(size_t) i].label), tx(s.title), ui::helpOf(i), "sliders", [this, i] { reveal(i); });
    add(tx("Intensité du profil"), tx("Filtre"), tx("force plus doux"), "sliders", [this] { reveal(-1); });
    add(tx("Mode daltonien"), tx("Filtre"), tx("couleurs protanopie deutéranopie tritanopie"), "half", [this] { reveal(vv::count); });
    add(tx("Copier le look d'une image…"), tx("Filtre"), tx("photo capture"), "picture", [this] { openLook(); });
    add(tx("Tu ne vois rien ?"), tx("Filtre"), tx("filtre ne marche pas aucun effet hdr f.lux rien ne change réparer"), "search", [this] { selectTab(0); whyNothing(); });
    add(tx("Régler pour mes yeux"), tx("Filtre"), tx("test de vision nuit sombre"), "moon", [this] { selectTab(0); openSight(); });
    add(tx("Me régler avec 3 questions"), tx("Filtre"), tx("guide aide débuter"), "spark", [this] { openGuide(); });
    add(tx("J'ai un code…"), tx("Filtre"), tx("profil importer"), "note", [this] { share(5); });
    add(tx("Créer un code à donner"), tx("Partager"), tx("profil ami"), "note", [this] { share(1); });
    add(tx("Image avant / après"), tx("Partager"), tx("photo poster"), "picture", [this] { share(2); });
    add(tx("Filtre pour OBS (live et vidéo)"), tx("Partager"), "lut cube stream", "live", [this] { share(3); });
    add(tx("Afficher mon jeu sur mon profil Discord"), tx("Partager"), tx("statut joue à amis montrer cacher"), "note", [this] { shareBtn.triggerClick(); });
    add(tx("Ta semaine de jeu"), tx("Jeux"), tx("temps heures statistiques"), "star", [this] { openWeek(); });
    add(tx("Changer de thème"), tx("Appli"), tx("couleurs apparence terminal"), "palette", [this] { skinBtn->triggerClick(); });
    add(tx("Mon compte"), tx("Appli"), tx("discord premium déconnexion grade"), "lock", [this] { accountMenu(); });
    add(tx("Rechercher une mise à jour"), tx("Appli"), "version update", "down", [this] { updateBtn.triggerClick(); });
    add(tx("Nouveautés"), tx("Appli"), "version", "spark", [this] { openNews(false); });
    add(tx("Votre avis compte"), tx("Appli"), tx("note étoiles idée problème"), "star", [this] { reviewPanel(); });
    new ui::Finder(*this, std::move(all));
}

void MainComponent::reveal(int param)
{
    selectTab(0);
    int y = param < 0 ? 0 : editor->blind.getY();
    for (auto& c : editor->cards)
        for (auto& r : c->rows)
        {
            if (r->id != param) continue;
            if (c->locked) { c->onLocked(); return; }
            if (c->folded) { c->folded = false; c->step(1.0f); }
            y = c->getY() + r->getY() - 60;
            r->pick();
        }
    editorView.setViewPosition(0, y);
}

// "Terminal": what was just done, as a command at the top
void MainComponent::type(const char* french, const char* english, const juce::String& what)
{
    if (prompt != nullptr) prompt->say((vxlang::english() ? english : french) + what);
}

// ---------------------------------------------------------------- Tray icon (the filter stays on with the window closed)

void MainComponent::hideToTray()
{
    getTopLevelComponent()->setVisible(false);
    if (!toldTray && tray != nullptr)
    {
        toldTray = true;
        tray->showInfoBubble("VX Optic", tx("Le filtre reste actif ici. Clic droit sur l'icône pour changer de profil ou quitter."));
    }
}

// Out of sight (tray, taskbar), the window gives back its pictures and what it holds of the graphics card: the game gets them.
// It all comes back in the time the window takes to open
void MainComponent::windowShown(bool on)
{
    auto draw = [](juce::Component& c, bool withCard)
    {
        if (auto* p = c.getPeer()) p->setCurrentRenderingEngine(withCard ? p->getAvailableRenderingEngines().size() - 1 : 0);
    };
    if (on)
    {
        draw(*this, true);
        if (tips == nullptr)  // it looks at the mouse 8 times a second: never while the window is hidden
        {
            tips = std::make_unique<juce::TooltipWindow>(this, 600);
            tips->setOpaque(false);  // its corners are round
        }
        shots->refit();
        if (news != nullptr) news->resized();
        if (tab == 6) clipsPage->refresh();
        if (tab == 10) gamesPage->refresh();
        if (rain != nullptr) rain->play();
        if (prompt != nullptr) prompt->play();
        if (ui::code && !std::exchange(ui::booted, true) && !ui::still && !barred && news == nullptr && !newsDue)
        {
            ui::Boot::Lines said;
            auto called = vv::monitorNames();
            for (auto& m : vv::monitors()) said.push_back({ called[m.device].isNotEmpty() ? called[m.device] : tx("Écran"), juce::String(m.width) + " x " + juce::String(m.height) });
            said.push_back({ tx("Profil"), tx(selected) });
            said.push_back({ tx("Filtre"), active ? tx("actif") : tx("prêt") });
            said.push_back({ tx("Raccourcis"), juce::String(keysPage->keys.size()) });
            said.push_back({ tx("Compte"), ui::gradeOf(account->grade()).name });
            boot = std::make_unique<ui::Boot>("VX OPTIC " + juce::JUCEApplication::getInstance()->getApplicationVersion(), said);
            addAndMakeVisible(*boot);
            boot->setBounds(getLocalBounds());
            boot->play();
        }
        return;
    }
    juce::MessageManager::callAsync([self = juce::Component::SafePointer<MainComponent>(this), draw]  // once Windows has really hidden it
    {
        if (self == nullptr || self->isShowing()) return;
        self->tips.reset();
        self->shots->forget();
        if (self->news != nullptr) self->news->forget();
        self->clipsPage->forget();
        self->livePage->forget();
        self->cross->forget();
        self->gamesPage->forget();
        self->scenes = {};
        self->mark = {};  // one picture kept for the graphics card keeps its whole driver in memory
        // Hidden, a window still wakes the app at every refresh of its screen: 240 times a second for nothing. MainWindow makes it again
        if (auto* w = self->getTopLevelComponent(); !w->isVisible()) w->removeFromDesktop();
        for (int i = juce::Desktop::getInstance().getNumComponents(); --i >= 0;) draw(*juce::Desktop::getInstance().getComponent(i), false);
        juce::ImageCache::releaseUnusedImages();
        vv::trimMemory();
    });
}

void MainComponent::showWindow()
{
    auto* w = getTopLevelComponent();
    w->setVisible(true);
    if (auto* p = w->getPeer()) p->setMinimised(false);
    w->toFront(true);
}

void MainComponent::trayMenu()
{
    juce::PopupMenu m, list;
    const auto all = names();
    for (int i = 0; i < all.size(); ++i) list.addItem(100 + i, tx(all[i]), true, all[i] == selected);
    m.addItem(1, tx("Ouvrir VX Optic"));
    if (updateUrl.isNotEmpty()) m.addItem(7, tx("Mise à jour ") + updateVersion);
    m.addItem(9, tx("Mises à jour toutes seules"), true, props->getBoolValue("updateAlone"));
    m.addSeparator();
    if (!barred)
    {
        m.addItem(2, active ? tx("Arrêter le filtre") : tx("Activer le filtre"));
        m.addItem(6, tx("Vision auto"), true, vision->on.getToggleState());
        m.addSubMenu(tx("Profil"), list);
        m.addItem(4, cross->isOn() ? tx("Cacher le réticule") : tx("Afficher le réticule"));
        if (recorder.isRunning()) m.addItem(5, tx("Sauver le clip"));
        if (live.isOpen()) m.addItem(8, tx("Fermer VX Live"));
        m.addSeparator();
    }
    m.addItem(3, tx("Quitter"));
    juce::Process::makeForegroundProcess();  // so the menu closes when clicking elsewhere
    m.showMenuAsync(juce::PopupMenu::Options().withStandardItemHeight(32), [this, all](int r)
    {
        if (r == 1) showWindow();
        if (r == 2) setActive(!active);
        if (r == 6) setVision(!vision->on.getToggleState());
        if (r == 4) cross->setActive(!cross->isOn());
        if (r == 5) saveClip();
        if (r == 7) { showWindow(); downloadUpdate(updateUrl, updateVersion); }
        if (r == 8) live.close();
        if (r == 9) props->setValue("updateAlone", !props->getBoolValue("updateAlone"));
        if (r == 3) juce::JUCEApplication::getInstance()->systemRequestedQuit();
        if (r >= 100 && r - 100 < all.size()) profiles->onSelect(all[r - 100]);  // same Premium gate as a click in the list
    });
}

// ---------------------------------------------------------------- What each game gets by itself

// Every 3 s: which game fills the screen? Its time is counted, and its official profile offered once
void MainComponent::seeGame()
{
    if (const auto front = vv::fullScreenGame(); front != inFront)
    {
        inFront = front;
        const auto window = front.upToLastOccurrenceOf(" ", false, false);  // "class handle size", then maybe " exclusif"
        const auto cls = (front.endsWith(" exclusif") ? window.upToLastOccurrenceOf(" ", false, false) : window).upToLastOccurrenceOf(" ", false, false);
        playingExe = front.isEmpty() ? juce::String() : vv::frontProgram().toLowerCase();
        if (playing.isNotEmpty() && front.isEmpty()) tellUpdate();
        playing = front.isEmpty() ? juce::String() : ui::raw(vv::gameOf(playingExe.toStdString(), cls.toStdString()).c_str());
        if (playing.isNotEmpty())
        {
            gamesPage->remember(playingExe, playing);
            if (match.exe != playingExe) match = { playingExe, playing, {}, match.making };
            if (match.making) clipsPage->dropped = true;  // the PC is for the game: once more when it ends
            bestCard = nullptr;
            culpritCard = nullptr;
        }
        vv::calmBackground(playing.isNotEmpty() && props->getBoolValue("calm"), playing.isNotEmpty() ? performancePage->culprit.calmed() : juce::StringArray());
    }
    if (fpsQuit != nullptr && playing != fpsGame) stopFps(tx("Test arrêté : le jeu n'était plus en plein écran."));
    else if (fpsWanted && playing.isNotEmpty()) startFps();
    watchMatch();
    const auto t = juce::Time::getMillisecondCounterHiRes();
    const double since = std::exchange(looked, t);
    if (playing.isEmpty()) return bestOfMatch();
    unsaved += juce::jlimit(0.0, 6.0, (t - since) / 1000.0);  // the PC may have slept
    if (unsaved >= 60.0)
    {
        played[ui::dayKey(juce::Time::getCurrentTime())][playing] += (int) std::exchange(unsaved, 0.0);
        auto* days = new juce::DynamicObject();
        for (auto& [day, list] : played)
        {
            auto* o = new juce::DynamicObject();
            for (auto& [name, s] : list) o->setProperty(name, s);
            days->setProperty(day, juce::var(o));
        }
        props->setValue("played", juce::JSON::toString(juce::var(days), true));
    }
    if (!met.contains(playing) && games.count(vv::gameKey(playingExe)) == 0) offered = { playing, playingExe };
}

// Every 3 s: from the start of a game until it is closed for good (not Alt + Tab), what gets in its way is noted
void MainComponent::watchMatch()
{
    const bool wanted = !barred && props->getBoolValue("culprit", true);
    if (watch != nullptr && (!wanted || (playing.isNotEmpty() ? playingExe != watchedExe : !vv::runningPrograms().contains(watchedExe)))) endWatch();
    if (watch == nullptr && wanted && playing.isNotEmpty())
    {
        watch = std::make_unique<vv::MatchWatch>(playingExe.toStdString(), recorder);
        watched = {};
        watched.game = playing;
        watched.when = juce::Time::currentTimeMillis();
        watchedExe = playingExe;
    }
    if (watch != nullptr) watch->rest(playing.isEmpty());
}

void MainComponent::endWatch()
{
    watched.is = std::exchange(watch, nullptr)->finish();
    if (watched.is.seconds < 180) return;  // too short to say anything of it
    juce::Thread::launch([self = juce::Component::SafePointer<MainComponent>(this), m = std::move(watched)]() mutable
    {
        for (auto& c : m.is.culprits) m.titles.add(c.name.empty() ? juce::String() : ui::titleOf(c.name, vv::programTitle(c.name)));  // read in the files of those programs
        juce::MessageManager::callAsync([self, m = std::move(m)]() mutable { if (self != nullptr) self->matchOver(std::move(m)); });
    });
}

void MainComponent::matchOver(ui::OneMatch m)
{
    performancePage->culprit.add(m);
    if (m.is.culprits.empty() || playing.isNotEmpty() || vv::weight(m.is.culprits[0]) < 15.0f) return;
    // The same one is not told at each match: once a week
    const auto& c = m.is.culprits[0];
    const auto key = "told " + juce::String((int) c.what) + (c.what == vv::Blame::program ? juce::String::fromUTF8(c.name.c_str()) : juce::String());
    const auto today = juce::Time::currentTimeMillis() / 86400000;
    auto told = juce::JSON::parse(props->getValue("culpritTold"));
    if (!told.isObject()) told = juce::var(new juce::DynamicObject());
    if (today - (juce::int64) told.getProperty(key, 0) < 7) return;
    told.getDynamicObject()->setProperty(key, today);
    props->setValue("culpritTold", juce::JSON::toString(told, true));
    culpritCard = std::make_unique<ui::CulpritCard>(m);
    const juce::Component::SafePointer<MainComponent> self(this);
    culpritCard->onSee = [self] { if (self == nullptr) return; self->showWindow(); self->selectTab(4); self->performancePage->show(ui::PerformancePage::itsCulprit); };
    culpritCard->onLeave = [self] { juce::MessageManager::callAsync([self] { if (self != nullptr) self->culpritCard = nullptr; }); };
}

int MainComponent::playedMinutes() const
{
    int s = 0;
    for (auto& [day, list] : played) for (auto& [name, seconds] : list) s += seconds;
    return s / 60;
}

// Back from a game that has its official profile: said once per game
void MainComponent::offerProfile()
{
    const auto [name, exe] = std::exchange(offered, {});
    account->call("/visxeur/api/forum?app=vision", {}, [self = juce::Component::SafePointer<MainComponent>(this), name = name, exe = exe](int st, juce::var r)
    {
        if (self == nullptr || st != 200) return;  // no connection: at the next game
        self->met.addIfNotAlreadyThere(name);
        self->props->setValue("met", self->met.joinIntoString("\n"));
        const auto configs = r["configs"];
        if (auto* list = configs.getArray())
            for (auto& c : *list)
                if (const auto title = c["titre"].toString(); (bool) c["officiel"] && title.startsWith((name == "FiveM" ? juce::String("GTA V") : name) + " "))
                {
                    self->dialog(tx("Tu joues à ") + name, tx("Un profil gratuit est réglé pour ce jeu : « ") + title + tx(" ». L'essayer ?")
                                     + (self->account->premium() ? tx("\n\nIl s'activera tout seul à chaque partie.") : juce::String()),
                                 { tx("L'essayer"), tx("Non merci") }, [self, id = (int) c["id"], title, exe](int b, const juce::StringArray&) { if (self != nullptr && b == 1) self->forumInstall(id, title, exe); });
                    return;
                }
    });
}

void MainComponent::showOnDiscord(bool on)
{
    props->setValue("onDiscord", on);
    tellDiscord();
}

// Every 3 s, right after the games: what the player's Discord profile says
void MainComponent::tellDiscord()
{
    const auto t = juce::Time::currentTimeMillis();
    if (playing.isNotEmpty() && !barred)
    {
        if (playing != onDiscord) { onDiscord = playing; discordSince = t; }
        discordSeen = t;
    }
    else if (t - discordSeen > 120000) onDiscord = {};  // not at each Alt + Tab
    if (onDiscord.isEmpty() || barred || !props->getBoolValue("onDiscord")) { discord = nullptr; return; }
    if (discord == nullptr) discord = std::make_unique<vv::Presence>();
    juce::StringPairArray links;
    links.set(tx("Avoir VX Optic, c'est gratuit"), juce::String(vx::Account::site) + "/visxeur/" + tx("telecharger"));
    links.set(tx("Rejoindre le Discord"), account->inviteUrl());
    discord->show(onDiscord, active ? tx("Profil ") + tx(selected) : tx("Filtre en pause"), discordSince, links);
}

void MainComponent::openWeek()
{
    if (week != nullptr) return;
    week = std::make_unique<ui::WeekPage>(played, [this](const juce::Image& img)
    {
        savePicture(img, tx("Ma semaine de jeu"));
    });
    week->onClose = [self = juce::Component::SafePointer<MainComponent>(this)] { juce::MessageManager::callAsync([self] { if (self != nullptr) self->week = nullptr; }); };
    appear(*week);
    week->grabKeyboardFocus();
}

// ---------------------------------------------------------------- Test FPS (Performance tab)

// From the page or a shortcut: it starts once a game fills the screen. Asked again: given up
void MainComponent::askFps()
{
    if (fpsWanted || fpsQuit != nullptr) return stopFps(tx("Test FPS annulé"));
    if (live.isOpen()) return stopFps(tx("Arrête VX Live d'abord : il utilise déjà l'image de ton écran."));
    fpsWanted = true;
    performancePage->fps.say(ui::FpsView::waiting);
    seeGame();
    if (fpsWanted) tell("fps", tx("Test FPS : mets ton jeu en plein écran"));
}

void MainComponent::startFps()
{
    fpsWanted = false;
    fpsQuit = std::make_shared<std::atomic<bool>>(false);
    fpsGame = playing;
    updateRecorder();
    watchLight();
    performancePage->fps.say(ui::FpsView::counting);
    tell("fps", tx("Test FPS : joue normalement, 20 secondes"));
    juce::Thread::launch([self = juce::Component::SafePointer<MainComponent>(this), quit = fpsQuit, screen = vv::frontScreen()]
    {
        for (int i = 0; i < 30 && !*quit; ++i) juce::Thread::sleep(100);  // the line over the game goes away first
        const auto r = vv::fpsOf(vv::pictureWaits(screen, 20.0, *quit), vv::currentMode(screen).hz);
        juce::MessageManager::callAsync([self, quit, r]
        {
            if (self == nullptr || self->fpsQuit != quit) return;
            if (r.mean == 0) return self->stopFps(tx("Test raté : rien n'a bougé à l'écran, ou Windows ne le laisse pas voir."));
            const auto line = self->performancePage->fps.add(self->fpsGame, r);
            self->stopFps();
            self->tell("fps", line);
        });
    });
}

// Over, or given up (why: what is said about it)
void MainComponent::stopFps(const juce::String& why)
{
    fpsWanted = false;
    if (fpsQuit != nullptr) *fpsQuit = true;
    fpsQuit = nullptr;
    updateRecorder();
    performancePage->fps.say(ui::FpsView::idle, why);
    if (why.isNotEmpty()) tell("fps", why);
}

// Every 3 s: a linked game started or stopped? (one process snapshot, nothing when no game is linked)
void MainComponent::watchGames()
{
    seeGame();
    if (((games.empty() && modes.empty() && dpis.empty()) || !account->premium()) && modeOn.isEmpty() && gameOn.isEmpty() && dpiOn == 0) return;
    const auto running = vv::runningGames();
    const auto sized = std::find_if(modes.begin(), modes.end(), [&](auto& g) { return running.contains(g.first); });
    gameMode(sized != modes.end() && account->premium() ? sized->first : juce::String());
    const auto aimed = std::find_if(dpis.begin(), dpis.end(), [&](auto& g) { return running.contains(g.first); });
    gameDpi(aimed != dpis.end() && account->premium() ? aimed->second : 0);
    juce::String found;
    if (account->premium()) for (auto& [exe, p] : games)
        if (running.contains(exe) && names().contains(p)) { found = exe; break; }
    if (found == gameOn) return;
    if (gameOn.isEmpty()) { beforeGame = selected; beforeOn = active; }
    gameOn = found;
    if (found.isNotEmpty())
    {
        select(games[found]);
        setActive(true);
        tell("p:" + selected, tx(selected));
    }
    else
    {
        select(names().contains(beforeGame) ? beforeGame : customName());
        setActive(beforeOn);
    }
}

// ---------------------------------------------------------------- Shortcuts, quick wheel (Raccourcis tab)

// All that can be done without leaving a game
std::vector<ui::Deed> MainComponent::deeds() const
{
    const bool sees = vision->on.getToggleState(), aims = cross != nullptr && cross->isOn();
    std::vector<ui::Deed> all {
        { "wheel", tx("Touche de la roue"), {}, "grid", juce::Colour(0xff8ea6ff) },
        { "toggle", tx("Filtre"), active ? tx("Arrêter") : tx("Activer"), "power", juce::Colour(0xfff3f5f8), active },
        { "vision", tx("Vision auto"), sees ? tx("Arrêter") : tx("Activer"), "eye", juce::Colour(0xff8ea6ff), sees },
        { "compare", tx("Comparer (maintenir)"), {}, "half", juce::Colour(0xffc3c8d2) },
        { "more", tx("Plus fort"), tx("Intensité ") + juce::String(juce::roundToInt(strengthOf(selected) * 100.0f)) + " %", "up", juce::Colour(0xffffa14d) },
        { "less", tx("Plus doux"), tx("Intensité ") + juce::String(juce::roundToInt(strengthOf(selected) * 100.0f)) + " %", "down", juce::Colour(0xffb3a1ff) },
        { "last", tx("Profil précédent"), tx(names().contains(previous) ? previous : customName()), "back", juce::Colour(0xff7fd0ff) },
        { "clip", tx("Sauver le clip"), tx("Garder ce moment"), "clip", juce::Colour(0xffff7ac0), recorder.isRunning() },
        { "killcam", "Killcam", tx("Revoir au ralenti"), "play", juce::Colour(0xffff5c6c), killcam != nullptr },
        { "fps", tx("Test FPS"), fpsQuit != nullptr ? tx("Arrêter") : tx("20 secondes"), "gauge", juce::Colour(0xff5fd0c5), fpsQuit != nullptr },
        { "cross", tx("Réticule"), aims ? tx("Cacher") : tx("Afficher"), "cross", juce::Colour(0xff5ee6a8), aims } };
    for (auto& n : names())
    {
        const bool locked = vv::premiumPreset(n.toStdString()) && !account->premium(), on = active && selected == n;
        all.push_back({ "p:" + n, tx(n), locked ? tx("Réservé au Premium") : on ? tx("Déjà en place") : tx("Mettre ce profil"), {}, ui::markOf(n).colour, on, locked });
    }
    if (cross != nullptr)
        for (auto& n : cross->names())
        {
            const bool on = aims && cross->current() == n;
            all.push_back({ "x:" + n, tx(n), on ? tx("Déjà en place") : tx("Mettre ce réticule"), "cross", cross->colourOf(n), on });
        }
    return all;
}

ui::Deed MainComponent::deedOf(const juce::String& id) const
{
    for (auto& d : deeds()) if (d.id == id) return d;
    return {};  // a deleted profile
}

std::vector<ui::Deed> MainComponent::wheelDeeds() const
{
    std::vector<ui::Deed> out((size_t) ui::kSlices);
    for (auto& d : deeds())
        for (int i = 0; i < juce::jmin(ui::kSlices, slices.size()); ++i)
            if (slices[i] == d.id) out[(size_t) i] = d;
    return out;
}

void MainComponent::refreshKeyActions()
{
    keysPage->setDeeds(deeds());
    keysPage->wheel.show(wheelDeeds());
}

void MainComponent::sliceMenu(int slice)
{
    juce::PopupMenu m;
    const auto all = deeds();
    juce::PopupMenu aims;
    for (int i = 0; i < (int) all.size(); ++i)
    {
        const auto& d = all[(size_t) i];
        if (d.id == "wheel" || d.id == "compare") continue;
        juce::Image icon(juce::Image::ARGB, 40, 40, true);
        {
            juce::Graphics g(icon);
            ui::drawDeed(g, d, icon.getBounds().toFloat().reduced(2.0f), d.colour);
        }
        (d.id.startsWith("x:") ? aims : m).addItem(i + 1, d.name, slices[slice] != d.id, false, icon);
    }
    m.addSubMenu(tx("Réticules"), aims);
    m.addSeparator();
    m.addItem(1000, tx("Laisser vide"));
    m.showMenuAsync(juce::PopupMenu::Options().withMousePosition().withStandardItemHeight(32).withMinimumWidth(210), [this, all, slice](int r)
    {
        if (r == 0) return;
        while (slices.size() < ui::kSlices) slices.add({});
        slices.set(slice, r == 1000 ? juce::String() : all[(size_t) (r - 1)].id);
        save();
        keysPage->wheel.show(wheelDeeds());
    });
}

// The keys to watch, read once from their names
void MainComponent::readKeys()
{
    combos.clear();
    for (auto& [id, desc] : keysPage->keys)
    {
        Combo c;
        for (int vk : { 4, 5, 6 }) if (desc == vv::keyName(vk)) c.vk = vk;
        if (c.vk == 0)
        {
            const auto k = juce::KeyPress::createFromDescription(desc);
            const auto m = k.getModifiers();
            c = { vv::vkOf(k.getKeyCode()), m.isCtrlDown(), m.isAltDown(), m.isShiftDown() };
        }
        combos[id] = c;
    }
    for (auto& [id, c] : combos)
        c.loose = (c.vk < 7 || (c.vk >= 0x70 && c.vk < 0x88)) && std::count_if(combos.begin(), combos.end(), [&](auto& o) { return o.second.vk == c.vk; }) == 1;
    if (combos.empty()) keysTimer.stopTimer();
    else keysTimer.startTimer(40);
}

// 25 times a second: a shortcut fires once when pressed, with exactly its Ctrl / Alt / Maj (so V alone does not fire Ctrl+V)
void MainComponent::pollKeys()
{
    if (keysPage->capturing >= 0 || barred) return;
    juce::String pressed;
    for (auto& [id, c] : combos)
    {
        auto modifier = [&loose = c.loose](bool wanted, int vk) { const bool held = vv::keyHeld(vk); return held == wanted || (held && loose); };
        const bool down = vv::keyPressed(c.vk) && modifier(c.ctrl, 0x11) && modifier(c.alt, 0x12) && modifier(c.shift, 0x10);
        if (std::exchange(c.held, down) == down) continue;
        if (id == "compare") { comparing = down; if (active) glide(); }
        else if (down) pressed = id;
    }
    if (pressed == "wheel") wheel.open(wheelDeeds(), combos["wheel"].vk);
    else if (pressed.isNotEmpty()) act(pressed);
}

void MainComponent::act(const juce::String& id)
{
    if (id == "toggle")
    {
        setActive(!active);
        tell(id, active ? tx("Filtre activé  ·  ") + tx(selected) : tx("Filtre arrêté"));
    }
    else if (id == "vision")
    {
        const bool on = !vision->on.getToggleState();
        setVision(on);
        if (on && !active) setActive(true);
        tell(id, on ? tx("Vision auto activée") : tx("Vision auto arrêtée"));
    }
    else if (id == "more" || id == "less")
    {
        setStrength(juce::jlimit(0.0f, 1.0f, (float) (juce::roundToInt(strengthOf(selected) * 10.0f) + (id == "more" ? 1 : -1)) / 10.0f));
        tell(id, tx("Intensité ") + juce::String(juce::roundToInt(strengthOf(selected) * 100.0f)) + " %");
    }
    else if (id == "last") act("p:" + (names().contains(previous) ? previous : customName()));
    else if (id == "cross")
    {
        cross->setActive(!cross->isOn());
        tell(id, cross->isOn() ? tx("Réticule affiché") : tx("Réticule caché"));
    }
    else if (id == "clip")
    {
        if (recorder.isRunning()) saveClip();
        else tell(id, tx("Clips arrêtés : active-les dans VX Optic"));
    }
    else if (id == "killcam") replay();
    else if (id == "fps") askFps();
    else if (id.startsWith("x:"))
    {
        const auto name = id.substring(2);
        if (!cross->names().contains(name)) return;  // deleted
        cross->select(name);
        cross->setActive(true);
        tell(id, tx(name));
    }
    else if (const auto name = id.substring(2); names().contains(name))
    {
        const auto d = deedOf(id);
        if (!d.locked || juce::Process::isForegroundProcess()) profiles->onSelect(name);  // same Premium gate as a click
        if (selected == name) setActive(true);
        tell(id, d.locked ? tx(name) + tx(" : réservé au Premium") : tx(name));
    }
    if (keysPage->isVisible()) keysPage->wheel.show(wheelDeeds());
}

// In a game or another program: our own window already shows what changed
void MainComponent::tell(const juce::String& id, const juce::String& line)
{
    if (keysPage->bubbles.getToggleState() && !juce::Process::isForegroundProcess())
    {
        const auto d = deedOf(id);
        bubble.say(d.colour, [&d](auto& g, auto box) { ui::drawDeed(g, d, box, ui::dark); }, line);
    }
}
