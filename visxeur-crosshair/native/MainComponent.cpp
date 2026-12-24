#include "MainComponent.h"
#include "BinaryData.h"

namespace ui
{
// This app's look: sliders fill from their neutral value to the thumb with the brand gradient, value box on the right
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

    void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                          juce::Slider::SliderStyle, juce::Slider& s) override
    {
        const juce::Rectangle<float> track((float) x, (float) y + (float) h * 0.5f - 2.0f, (float) w, 4.0f);
        g.setColour(juce::Colours::white.withAlpha(0.08f));
        g.fillRoundedRectangle(track, 2.0f);
        const float zero = (float) x + (float) s.valueToProportionOfLength(s.getDoubleClickReturnValue()) * (float) w;
        g.setGradientFill(gradientH(track));
        g.fillRoundedRectangle(track.withLeft(juce::jmin(zero, pos)).withRight(juce::jmax(zero, pos)), 2.0f);
        g.setColour(juce::Colours::white.withAlpha(0.3f));
        g.fillRect(zero - 0.5f, track.getY() - 4.0f, 1.0f, 12.0f);
        juce::Path thumb;
        thumb.addEllipse(pos - 7.0f, track.getCentreY() - 7.0f, 14.0f, 14.0f);
        glow(g, thumb, magenta.withAlpha(0.55f), 8);
        g.setColour(text);
        g.fillPath(thumb);
    }

    void drawCallOutBoxBackground(juce::CallOutBox&, juce::Graphics& g, const juce::Path& path, juce::Image&) override
    {
        const auto b = path.getBounds();
#ifdef VX_OPTIC_PALETTE
        g.setColour(raised);
#else
        g.setColour(juce::Colour(0xf20b0b11));
#endif
        g.fillPath(path);
        g.setGradientFill(juce::ColourGradient(magenta.withAlpha(0.6f), b.getTopLeft(), cyan.withAlpha(0.35f), b.getBottomRight(), false));
        g.strokePath(path, juce::PathStrokeType(1.0f));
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

// On/off switch with its label on the left
struct Switch : juce::Button
{
    explicit Switch(const juce::String& label) : juce::Button(label) { setClickingTogglesState(true); }

    void buttonStateChanged() override { feel.changed(); }

    void paintButton(juce::Graphics& g, bool, bool) override
    {
        auto r = getLocalBounds().toFloat();
        const auto track = r.removeFromRight(44.0f).withSizeKeepingCentre(44.0f, 24.0f);
        g.setColour(juce::Colours::white.withAlpha(0.09f + 0.06f * feel.over));
        g.fillRoundedRectangle(track, 12.0f);
        auto lit = gradientH(track);
        lit.multiplyOpacity(feel.on);
        g.setGradientFill(lit);
        g.fillRoundedRectangle(track, 12.0f);
        g.setColour(ui::text);  // qualified: juce::Button has its own private 'text' member
        const float w = 18.0f + 5.0f * feel.down;
        g.fillRoundedRectangle(track.getX() + 3.0f + (38.0f - w) * feel.on, track.getY() + 3.0f, w, 18.0f, 9.0f);
        g.setFont(font(13.0f, true));
        g.drawText(tx(getButtonText()), r.withTrimmedRight(8.0f), juce::Justification::centredLeft, true);
    }
    Feel feel { *this };
};

// "● ACTIF" in green when the filter is on the screen
struct Status : juce::Component
{
    bool on = false;

    void paint(juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced(3.0f);
        const juce::Colour c = on ? juce::Colour(0xff3ddc84) : muted;
        g.setColour(c.withAlpha(on ? 0.12f : 0.06f));
        g.fillRoundedRectangle(r, r.getHeight() * 0.5f);
        g.setColour(c.withAlpha(0.5f));
        g.drawRoundedRectangle(r, r.getHeight() * 0.5f, 1.0f);
        juce::Path dot;
        dot.addEllipse(r.getX() + 14.0f, r.getCentreY() - 4.0f, 8.0f, 8.0f);
        if (on) glow(g, dot, c, 8);
        g.setColour(c);
        g.fillPath(dot);
        g.setFont(font(12.5f, true));
        g.drawText(on ? tx("ACTIF") : tx("INACTIF"), r.withTrimmedLeft(30.0f), juce::Justification::centredLeft, false);
    }
};

struct Card : juce::Component
{
    void paint(juce::Graphics& g) override { paintCard(g, getLocalBounds().toFloat().reduced(0.5f)); }
};

// ---------------------------------------------------------------- Sliders

struct Row : juce::Component
{
    Row(int i, std::function<void(int, float)> onChange) : id(i)
    {
        const auto& p = vv::params[(size_t) id];
        styleLabel(name, 13.5f, text.withAlpha(0.88f));
        name.setText(tx(p.label), juce::dontSendNotification);
        addAndMakeVisible(name);
        slider.setSliderStyle(juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 84, 26);
        slider.setRange(p.lo, p.hi, 1.0);
        slider.setDoubleClickReturnValue(true, p.def);
        slider.setValue(p.def, juce::dontSendNotification);
        if (id == vv::hue) slider.setTextValueSuffix(tx("°"));
        if (id == vv::shape)
            slider.textFromValueFunction = [](double x)
            {
                const int s = juce::jlimit(0, (int) vv::shapes.size() - 1, (int) std::lround(x));
                return tx(vv::shapes[(size_t) s]) + (vv::shapeTier(s) == 1 ? tx(" ✦") : vv::shapeTier(s) == 2 ? tx(" ★") : juce::String());
            };
        if (p.lo == 0 && p.hi == 1) slider.textFromValueFunction = [](double x) { return x > 0.5 ? juce::String(tx("Oui")) : juce::String(tx("Non")); };
        if (id == vv::opacity || id == vv::saturation || id == vv::brightness || id == vv::outlineOpacity) slider.setTextValueSuffix(" %");
        if (id == vv::size || id == vv::thickness || id == vv::gap || id == vv::dot || id == vv::outline || id == vv::offsetX || id == vv::offsetY || id == vv::spread)
            slider.setTextValueSuffix(" px");
        slider.updateText();  // the text box was filled before the shape names and units were set
        slider.setTooltip(tx("Double-clic : valeur de départ"));
        slider.onValueChange = [this, onChange] { onChange(id, (float) slider.getValue()); };
        // Scrolling the page or passing over a slider must not move it: the wheel only works on the row picked
        // with a click, and a click on the track does not jump to the mouse (only a drag moves the value)
        slider.setScrollWheelEnabled(false);
        slider.setSliderSnapsToMousePosition(false);
        slider.onDragStart = [this] { pick(); };
        name.setInterceptsMouseClicks(false, false);
        addAndMakeVisible(slider);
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

    void paint(juce::Graphics& g) override
    {
        if (current != this) return;
        g.setColour(cyan.withAlpha(0.08f));
        g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(0.0f, 2.0f), 8.0f);
        g.setGradientFill(juce::ColourGradient(magenta, 0.0f, 10.0f, cyan, 0.0f, (float) getHeight() - 10.0f, false));
        g.fillRoundedRectangle(0.0f, 10.0f, 2.0f, (float) getHeight() - 20.0f, 1.0f);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        name.setBounds(r.removeFromLeft(180));
        slider.setBounds(r);
    }

    static inline Row* current = nullptr;  // the one row the mouse wheel may change
    const int id;
    juce::Label name;
    juce::Slider slider;
};

// One section in a glass card; a click on its header folds it
struct Section : Card
{
    static constexpr int kHead = 54, kRow = 40;

    Section(const vv::Section& s, std::function<void(int, float)> onChange) : name(tx(s.title)), premiumOnly(false)
    {
        styleLabel(title, 12.5f, text, true);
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
            addAndMakeVisible(*rows.back());
        }
    }

    int preferredHeight() const { return folded ? kHead : kHead + (int) rows.size() * kRow + 16; }

    void paint(juce::Graphics& g) override
    {
        Card::paint(g);
        juce::Path chevron;  // down when open, right when folded
        const float cx = 30.0f, cy = (float) kHead * 0.5f;
        if (folded) { chevron.startNewSubPath(cx - 2.0f, cy - 5.0f); chevron.lineTo(cx + 3.0f, cy); chevron.lineTo(cx - 2.0f, cy + 5.0f); }
        else { chevron.startNewSubPath(cx - 5.0f, cy - 2.0f); chevron.lineTo(cx, cy + 3.0f); chevron.lineTo(cx + 5.0f, cy - 2.0f); }
        g.setColour(locked ? muted : cyan);
        g.strokePath(chevron, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(24, 0);
        auto head = r.removeFromTop(kHead);
        reset.setBounds(head.removeFromRight(44).withSizeKeepingCentre(44, 34));
        head.removeFromLeft(22);
        title.setBounds(head);
        for (auto& row : rows) row->setBounds(r.removeFromTop(kRow));
    }

    // Basic account: rows greyed out, and a click anywhere in the card asks for Premium
    void setLocked(bool l)
    {
        locked = premiumOnly && l;
        title.setText(locked ? name + tx("   ·   PREMIUM") : name, juce::dontSendNotification);
        title.setColour(juce::Label::textColourId, locked ? juce::Colour(0xffffc94d) : text);
        reset.setEnabled(!locked);
        for (auto& r : rows) { r->setEnabled(!locked); r->setInterceptsMouseClicks(!locked, !locked); }
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        if (locked && !e.mouseWasDraggedSinceMouseDown()) { if (onLocked) onLocked(); return; }
        if (e.y >= kHead || e.mouseWasDraggedSinceMouseDown()) return;
        folded = !folded;
        for (auto& row : rows) row->setVisible(!folded);
        if (onFold) onFold();
    }

    juce::Label title;
    Pill reset { tx("↺") };
    std::vector<std::unique_ptr<Row>> rows;
    const juce::String name;
    const bool premiumOnly;
    bool folded = false, locked = false;
    std::function<void()> onFold, onLocked;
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

struct Editor : juce::Component
{
    explicit Editor(std::function<void(int, float)> onChange)
    {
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

    void resized() override
    {
        int y = 0;
        for (auto& c : cards)
        {
            c->setBounds(0, y, getWidth(), c->preferredHeight());
            y += c->preferredHeight() + 14;
        }
        if (getHeight() != y) setSize(getWidth(), y);
    }

    std::vector<std::unique_ptr<Section>> cards;
    Unpick unpick;
};

// Screen picker: the screens drawn where Windows places them; a click turns one on or off
struct ScreensPanel : juce::Component
{
    // The number on a tile is Windows' own (\\.\DISPLAY2 = 2, the one "Identify" shows), not the order the API lists them in
    static int number(const vv::Monitor& m) { return m.device.getTrailingIntValue(); }

    ScreensPanel(std::vector<vv::Monitor> m, std::function<bool(const juce::String&)> isOn,
                 std::function<void(const juce::String&, bool)> toggle, std::function<void()> all, std::function<bool()> linked)
        : list(std::move(m)), on(std::move(isOn)), flip(std::move(toggle)), every(std::move(all)), isLinked(std::move(linked))
    {
        std::sort(list.begin(), list.end(), [](const vv::Monitor& a, const vv::Monitor& b) { return number(a) < number(b); });
        setSize(460, 330);
    }

    juce::Rectangle<float> map() const { return { 24.0f, 74.0f, (float) getWidth() - 48.0f, 186.0f }; }

    std::vector<juce::Rectangle<float>> layout() const
    {
        std::vector<juce::Rectangle<float>> out;
        if (list.empty()) return out;
        juce::Rectangle<int> all;
        for (auto& s : list) all = all.isEmpty() ? juce::Rectangle<int>(s.x, s.y, s.width, s.height) : all.getUnion({ s.x, s.y, s.width, s.height });
        const auto area = map();
        const float k = juce::jmin(area.getWidth() / (float) all.getWidth(), area.getHeight() / (float) all.getHeight());
        const float ox = area.getCentreX() - (float) all.getWidth() * k * 0.5f, oy = area.getCentreY() - (float) all.getHeight() * k * 0.5f;
        for (auto& s : list)
            out.push_back(juce::Rectangle<float>(ox + (float) (s.x - all.getX()) * k, oy + (float) (s.y - all.getY()) * k,
                                                 (float) s.width * k, (float) s.height * k).reduced(5.0f));
        return out;
    }

    void paint(juce::Graphics& g) override
    {
        g.setColour(text);
        g.setFont(font(15.0f, true));
        g.drawText(tx("Écrans du réticule"), 24, 18, getWidth() - 48, 22, juce::Justification::centredLeft);
        g.setColour(muted);
        g.setFont(font(12.5f));
        g.drawText(tx("Clique sur un écran pour n'afficher le réticule que sur lui · Ctrl + clic pour en ajouter ou en retirer"), 24, 40, getWidth() - 48, 18,
                   juce::Justification::centredLeft);
        const bool allLit = std::all_of(list.begin(), list.end(), [this](const vv::Monitor& m) { return on(m.device); });
        g.setColour(allLit ? cyan : juce::Colours::white.withAlpha(allHover ? 0.9f : 0.6f));
        g.setFont(font(12.5f, true));
        g.drawText(allLit ? tx("Tous les écrans ✓") : tx("Tous les écrans"), allRect(), juce::Justification::centredRight);
        const auto rects = layout();
        if (rects.empty())
        {
            g.drawText(tx("Aucun écran trouvé"), map(), juce::Justification::centred);
        }
        for (size_t i = 0; i < rects.size(); ++i)
        {
            const auto r = rects[i];
            const bool lit = on(list[i].device), over = (int) i == hover;
            juce::Path shape;
            shape.addRoundedRectangle(r, 10.0f);
            if (lit)
            {
                glow(g, shape, magenta.withAlpha(0.3f), 12);
                juce::ColourGradient fill(magenta.withAlpha(over ? 0.32f : 0.24f), r.getTopLeft(), cyan.withAlpha(over ? 0.32f : 0.24f), r.getBottomRight(), false);
                g.setGradientFill(fill);
                g.fillPath(shape);
                g.setGradientFill(juce::ColourGradient(magenta, r.getTopLeft(), cyan, r.getBottomRight(), false));
                g.strokePath(shape, juce::PathStrokeType(1.6f));
            }
            else
            {
                g.setColour(juce::Colours::white.withAlpha(over ? 0.08f : 0.04f));
                g.fillPath(shape);
                g.setColour(juce::Colours::white.withAlpha(over ? 0.3f : 0.16f));
                g.strokePath(shape, juce::PathStrokeType(1.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            g.setColour(lit ? text : muted);
            g.setFont(font(juce::jlimit(18.0f, 34.0f, r.getHeight() * 0.32f), true));
            g.drawText(juce::String(number(list[i]) > 0 ? number(list[i]) : (int) i + 1), r.withTrimmedBottom(r.getHeight() * 0.25f), juce::Justification::centred);
            g.setFont(font(11.5f, true));
            g.setColour(lit ? text.withAlpha(0.8f) : muted.withAlpha(0.8f));
            g.drawText(juce::String(list[i].width) + tx(" × ") + juce::String(list[i].height) + (list[i].primary ? tx("  ·  principal") : juce::String()),
                       r.withTrimmedTop(r.getHeight() * 0.55f), juce::Justification::centred);
            // corner check: on or off at a glance
            const auto dot = juce::Rectangle<float>(18.0f, 18.0f).withPosition(r.getRight() - 26.0f, r.getY() + 8.0f);
            if (lit)
            {
                g.setGradientFill(gradientH(dot));
                g.fillEllipse(dot);
                juce::Path tick;
                tick.startNewSubPath(dot.getX() + 5.0f, dot.getCentreY());
                tick.lineTo(dot.getX() + 8.0f, dot.getBottom() - 5.5f);
                tick.lineTo(dot.getRight() - 4.5f, dot.getY() + 5.5f);
                g.setColour(dark);
                g.strokePath(tick, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            else
            {
                g.setColour(juce::Colours::white.withAlpha(0.25f));
                g.drawEllipse(dot.reduced(1.0f), 1.2f);
            }
        }
        auto foot = juce::Rectangle<int>(24, 274, getWidth() - 48, getHeight() - 290);
        g.setFont(font(12.0f));
        if (isLinked())
        {
            g.setColour(hot);
            g.drawFittedText(tx("Ta carte graphique applique le filtre à tous ses écrans en même temps : "
                                "elle ne permet pas d'en filtrer un seul."), foot, juce::Justification::topLeft, 3);
        }
        else
        {
            g.setColour(muted);
            g.drawFittedText(tx("Le réticule se place au centre de chaque écran choisi. Choisis en général seulement l'écran du jeu."),
                             foot, juce::Justification::topLeft, 3);
        }
    }

    juce::Rectangle<int> allRect() const { return { getWidth() - 24 - 150, 16, 150, 22 }; }

    int at(juce::Point<float> p) const
    {
        const auto rects = layout();
        for (size_t i = 0; i < rects.size(); ++i)
            if (rects[i].contains(p)) return (int) i;
        return -1;
    }

    void mouseMove(const juce::MouseEvent& e) override
    {
        const int h = at(e.position);
        const bool a = allRect().contains(e.getPosition());
        if (h != hover || a != allHover)
        {
            hover = h;
            allHover = a;
            setMouseCursor(h >= 0 || a ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
            repaint();
        }
    }
    void mouseExit(const juce::MouseEvent&) override { hover = -1; allHover = false; repaint(); }
    void mouseUp(const juce::MouseEvent& e) override
    {
        if (allRect().contains(e.getPosition())) { every(); repaint(); return; }
        const int i = at(e.position);
        if (i < 0) return;
        flip(list[(size_t) i].device, e.mods.isCtrlDown() || e.mods.isShiftDown() || e.mods.isCommandDown());
        repaint();
    }

    std::vector<vv::Monitor> list;
    std::function<bool(const juce::String&)> on;
    std::function<void(const juce::String&, bool)> flip;
    std::function<void()> every;
    std::function<bool()> isLinked;
    int hover = -1;
    bool allHover = false;
};

// ---------------------------------------------------------------- Profiles

// Profile row: click selects it, right-click opens its menu
struct ProfileRow : Pill
{
    explicit ProfileRow(const juce::String& name) : Pill(tx(name), Look::chan), id(name) { momentary(*this); }
    const juce::String id;
    std::function<void(bool menu)> onPick;
    void clicked(const juce::ModifierKeys& m) override { if (onPick) onPick(m.isPopupMenu()); }
};

struct ProfilesPanel : Card
{
    ProfilesPanel()
    {
        styleLabel(title, 12.5f, text, true);
        title.setText(tx("RÉTICULES"), juce::dontSendNotification);
        addAndMakeVisible(title);
        momentary(add);
        add.setTooltip(tx("Nouveau réticule, ou importer un réticule"));
        addAndMakeVisible(add);
        list.setViewedComponent(&content, false);
        list.setScrollBarsShown(true, false);
        list.setScrollBarThickness(6);
        addAndMakeVisible(list);
        autoApply.setTooltip(tx("Lance VX Cross avec Windows et affiche le réticule tout de suite"));
        addAndMakeVisible(autoApply);
    }

    void setNames(const juce::StringArray& names, const juce::String& selected)
    {
        if (names == shown)
        {
            for (auto& row : rows) row->setToggleState(row->id == selected, juce::dontSendNotification);
            return;
        }
        shown = names;
        rows.clear();
        for (auto& n : names)
        {
            rows.push_back(std::make_unique<ProfileRow>(n));
            auto& row = *rows.back();
            row.setToggleState(n == selected, juce::dontSendNotification);
            row.setTooltip(tx("Clic droit : exporter ou supprimer"));
            row.onPick = [this, n](bool menu) { if (menu) { if (onMenu) onMenu(n); } else if (onSelect) onSelect(n); };
            content.addAndMakeVisible(row);
        }
        resized();
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(16, 14);
        auto head = r.removeFromTop(38);
        add.setBounds(head.removeFromRight(40));
        title.setBounds(head.withTrimmedLeft(6));
        autoApply.setBounds(r.removeFromBottom(40).withTrimmedLeft(6));
        r.removeFromBottom(10);
        r.removeFromTop(8);
        list.setBounds(r);
        const int w = r.getWidth() - 8;
        for (size_t i = 0; i < rows.size(); ++i) rows[i]->setBounds(0, (int) i * 44, w, 40);
        content.setSize(w, (int) rows.size() * 44);
    }

    juce::Label title;
    Pill add { "+" };
    juce::Viewport list;
    juce::Component content;
    std::vector<std::unique_ptr<ProfileRow>> rows;
    juce::StringArray shown;
    Switch autoApply { tx("Application automatique") };
    std::function<void(const juce::String&)> onSelect, onMenu;
};

// ---------------------------------------------------------------- Preview

// The crosshair on a sample scene, drawn by the same code as the overlay; a click changes the scene
struct PreviewPanel : Card
{
    PreviewPanel()
    {
        styleLabel(title, 12.5f, text, true);
        title.setText(tx("APERÇU"), juce::dontSendNotification);
        addAndMakeVisible(title);
        styleLabel(hint, 12.5f, muted, false, juce::Justification::topLeft);
        addAndMakeVisible(hint);
        setActive(false);
    }

    void setActive(bool on)
    {
        hint.setText(on ? tx("Le réticule est sur ton écran. Clique sur l'image pour changer de fond.")
                        : tx("Clique sur l'image pour changer de fond, puis sur Activer pour l'afficher sur l'écran."),
                     juce::dontSendNotification);
    }

    void show(const vv::Values& v) { values = v; repaint(); }

    void resized() override
    {
        auto r = getLocalBounds().reduced(16, 14);
        title.setBounds(r.removeFromTop(38).withTrimmedLeft(6));
        hint.setBounds(r.removeFromTop(48).withTrimmedLeft(6));
        scene = r.removeFromTop(juce::jmin(r.getHeight(), r.getWidth())).toFloat();
    }

    void paint(juce::Graphics& g) override
    {
        Card::paint(g);
        if (scene.isEmpty()) return;
        {
            juce::Graphics::ScopedSaveState ss(g);
            juce::Path clip;
            clip.addRoundedRectangle(scene, 14.0f);
            g.reduceClipRegion(clip);
            backdrop(g);
            // 2x so the shape reads well, smaller when a big crosshair would not fit
            const float zoom = juce::jlimit(1.0f, 2.0f, scene.getWidth() * 0.45f / (float) vv::radius(values));
            const auto img = vv::render(values, zoom);
            const auto c = scene.getCentre();
            g.setOpacity(1.0f);
            g.drawImageAt(img, juce::roundToInt(c.x + values[vv::offsetX] * zoom) - img.getWidth() / 2,
                          juce::roundToInt(c.y + values[vv::offsetY] * zoom) - img.getHeight() / 2);
        }
        g.setColour(juce::Colours::white.withAlpha(0.14f));
        g.drawRoundedRectangle(scene.reduced(0.5f), 14.0f, 1.0f);
    }

    // A rough game-like scene: sky, ground and a few buildings, in four light conditions
    void backdrop(juce::Graphics& g) const
    {
        static const juce::uint32 sky[] = { 0xff070a12, 0xff6fa8e8, 0xffe0b98a, 0xff3a3f4a }, ground[] = { 0xff161b26, 0xff3d6b34, 0xff8c7350, 0xff6a6e78 };
        const auto b = scene;
        const float horizon = b.getY() + b.getHeight() * 0.58f;
        const juce::Colour top(sky[backdropIndex]), low(ground[backdropIndex]);
        g.setGradientFill(juce::ColourGradient(top.darker(0.3f), b.getX(), b.getY(), top.brighter(0.25f), b.getX(), horizon, false));
        g.fillRect(b.withBottom(horizon));
        g.setGradientFill(juce::ColourGradient(low, b.getX(), horizon, low.darker(0.5f), b.getX(), b.getBottom(), false));
        g.fillRect(b.withTop(horizon));
        g.setColour(low.darker(0.35f));
        const float w = b.getWidth();
        for (auto [x, bw, bh] : { std::tuple { 0.05f, 0.18f, 0.22f }, { 0.30f, 0.12f, 0.34f }, { 0.62f, 0.22f, 0.16f }, { 0.86f, 0.10f, 0.27f } })
            g.fillRect(b.getX() + w * x, horizon - b.getHeight() * bh, w * bw, b.getHeight() * bh);
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        if (!scene.contains(e.position)) return;
        backdropIndex = (backdropIndex + 1) % 4;
        repaint();
        if (onBackdrop) onBackdrop(backdropIndex);
    }

    juce::Label title, hint;
    juce::Rectangle<float> scene;
    vv::Values values = vv::defaults();
    int backdropIndex = 0;
    std::function<void(int)> onBackdrop;
};

// "Raccourcis" tab: the user gives each action a key of their own (Ctrl / Alt / Maj allowed); polled even in game
struct KeysPage : juce::Component
{
    KeysPage()
    {
        styleLabel(heading, 22.0f, text, true);
        heading.setText(tx("Raccourcis"), juce::dontSendNotification);
        styleLabel(sub, 13.0f, muted);
        sub.setText(tx("Clique sur une action puis appuie sur ta touche (avec Ctrl, Alt ou Maj si tu veux). Échap retire le raccourci. Ça marche aussi en jeu."),
                    juce::dontSendNotification);
        view.setViewedComponent(&list, false);
        view.setScrollBarsShown(true, false);
        view.setScrollBarThickness(8);
        for (auto* c : { (juce::Component*) &heading, (juce::Component*) &sub, (juce::Component*) &view }) addAndMakeVisible(c);
        setWantsKeyboardFocus(true);
    }

    // ids and labels of the actions, in order (the filter switch, then one per profile)
    void setActions(const juce::StringArray& newIds, const juce::StringArray& labels)
    {
        if (newIds == ids) return;
        ids = newIds;
        capturing = -1;
        rows.clear();
        for (int i = 0; i < ids.size(); ++i)
        {
            auto r = std::make_unique<Row>();
            styleLabel(r->name, 14.0f, text);
            r->name.setText(labels[i], juce::dontSendNotification);
            momentary(r->key);
            r->key.onClick = [this, i] { startCapture(i); };
            list.addAndMakeVisible(r->name);
            list.addAndMakeVisible(r->key);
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
    }

    bool keyPressed(const juce::KeyPress& k) override
    {
        if (capturing < 0 || capturing >= ids.size()) return false;
        const auto id = ids[std::exchange(capturing, -1)];
        if (k == juce::KeyPress::escapeKey) keys.erase(id);
        else
        {
            const auto desc = k.getTextDescription();
            for (auto it = keys.begin(); it != keys.end();) it = it->second == desc ? keys.erase(it) : std::next(it);  // one key, one action
            keys[id] = desc;
        }
        refreshKeys();
        if (onChange) onChange();
        return true;
    }

    void resized() override
    {
        auto r = getLocalBounds();
        heading.setBounds(r.removeFromTop(34));
        sub.setBounds(r.removeFromTop(22));
        r.removeFromTop(14);
        view.setBounds(r);
        const int w = r.getWidth() - 12;
        list.setSize(w, (int) rows.size() * 54);
        for (int i = 0; i < (int) rows.size(); ++i)
        {
            rows[(size_t) i]->name.setBounds(4, i * 54, w - 200, 46);
            rows[(size_t) i]->key.setBounds(w - 190, i * 54 + 4, 186, 38);
        }
    }

    struct Row { juce::Label name; Pill key { "", Pill::Look::chan }; };
    std::map<juce::String, juce::String> keys;  // action id -> key description (JUCE KeyPress text)
    std::function<void()> onChange;
    int capturing = -1;

private:
    juce::Label heading, sub;
    juce::Viewport view;
    juce::Component list;
    juce::StringArray ids;
    std::vector<std::unique_ptr<Row>> rows;
};
} // namespace ui

using ui::tx;
using ui::apiError;

// ---------------------------------------------------------------- Helpers

namespace
{
constexpr int kHeader = 58;
const char* runKey = "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run\\VisxeurCross";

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

// ---------------------------------------------------------------- MainComponent

MainComponent::MainComponent(vx::Account* shared) : account(shared), embedded(shared != nullptr)
{
    setOpaque(true);
    if (embedded) setLookAndFeel(&ui::look());
    else
    {
        vv::lowFootprint();
        juce::LookAndFeel::setDefaultLookAndFeel(&ui::look());
    }

    juce::PropertiesFile::Options opts;
    opts.applicationName = "VisxeurCross";
    opts.folderName = "VisxeurCross";
    opts.filenameSuffix = ".settings";
    opts.osxLibrarySubFolder = "Application Support";
    props = std::make_unique<juce::PropertiesFile>(opts);
    loadImage(props->getValue("image"));  // the "Image" shape picture, if one was chosen
    custom = fromVar(juce::JSON::parse(props->getValue("custom")));
    const auto saved = juce::JSON::parse(props->getValue("profiles"));  // kept alive: the object below belongs to it
    if (auto* list = saved.getArray())
        for (auto& p : *list)
            if (p["name"].toString().isNotEmpty()) user.push_back({ p["name"].toString(), fromVar(p["values"]) });
    monitorsOff.addLines(props->getValue("monitorsOff"));
    monitorsOff.removeEmptyStrings();
    if (!props->containsKey("monitorsOff"))  // first launch: the main screen only, where games usually run
        for (auto& m : vv::monitors())
            if (!m.primary) monitorsOff.add(m.device);
    selected = props->getValue("selected", customName());
    if (!names().contains(selected)) selected = customName();
    values = valuesOf(selected);
    if (!embedded) logo = juce::ImageCache::getFromMemory(BinaryData::logo_png, BinaryData::logo_pngSize);  // in VX Optic, only this picture would keep the graphics card awake

    ui::styleLabel(brand, 16.0f, ui::text, true);
    brand.setText("VX CROSS", juce::dontSendNotification);
    brand.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(brand);
    ui::styleLabel(heading, 24.0f, ui::text, true);
    ui::styleLabel(sub, 13.0f, ui::muted);
    addAndMakeVisible(heading);
    addAndMakeVisible(sub);

    status = std::make_unique<ui::Status>();
    addAndMakeVisible(*status);
    ui::momentary(screensBtn);
    screensBtn.setTooltip(tx("Choisir les écrans du réticule"));
    screensBtn.onClick = [this] { monitorMenu(); };
    addAndMakeVisible(screensBtn);
    ui::momentary(power);
    power.onClick = [this] { setActive(!display.isOn()); };
    addAndMakeVisible(power);
    minBtn.setTooltip(tx("Réduire"));
    minBtn.onClick = [this] { if (auto* w = getPeer()) w->setMinimised(true); };
    maxBtn.setTooltip(tx("Agrandir"));
    maxBtn.onClick = [this] { toggleMaximise(); };
    closeBtn.setTooltip(tx("Fermer"));
    closeBtn.setTooltip(tx("Fermer la fenêtre (le réticule reste affiché, l'appli continue près de l'horloge)"));
    closeBtn.onClick = [this] { hideToTray(); };
    for (auto* b : { &minBtn, &maxBtn, &closeBtn }) addAndMakeVisible(b);

    profiles = std::make_unique<ui::ProfilesPanel>();
    profiles->onSelect = [this](const juce::String& n) { select(n); };
    profiles->onMenu = [this](const juce::String& n) { profileMenu(n); };
    profiles->add.onClick = [this] { addMenu(); };
    profiles->autoApply.setToggleState(props->getBoolValue("auto", false), juce::dontSendNotification);
    profiles->autoApply.onClick = [this]
    {
        const bool on = profiles->autoApply.getToggleState();
        props->setValue("auto", on);
        setAutostart(on);
        if (on && !display.isOn()) setActive(true);
    };
    addAndMakeVisible(*profiles);

    editor = std::make_unique<ui::Editor>([this](int id, float v) { changed(id, v); });
    addMouseListener(&editor->unpick, true);
    editorView.setViewedComponent(editor.get(), false);
    editorView.setScrollBarsShown(true, false);
    editorView.setScrollBarThickness(6);
    addAndMakeVisible(editorView);

    preview = std::make_unique<ui::PreviewPanel>();
    preview->backdropIndex = juce::jlimit(0, 3, props->getIntValue("backdrop", 0));
    preview->onBackdrop = [this](int i) { props->setValue("backdrop", i); };
    addAndMakeVisible(*preview);

    forumPage = std::make_unique<ui::ForumPage>(false);
    forumPage->onShare = [this](bool) { forumShare(); };
    forumPage->onReload = [this] { forumRefresh(); };
    forumPage->onInstall = [this](int id, juce::String t, bool) { forumInstall(id, t); };
    forumPage->onDelete = [this](int id, juce::String t) { forumDelete(id, t); };
    forumPage->call = [this](const juce::String& p, const juce::var& b, std::function<void(int, juce::var)> done) { account->call(p, b, done); };
    forumPage->onError = [this](const juce::String& m) { dialog("Forum", m, { "OK" }); };
    addChildComponent(*forumPage);
    keysPage = std::make_unique<ui::KeysPage>();
    const auto savedKeys = juce::JSON::parse(props->getValue("hotkeys"));  // kept alive: the object below belongs to it
    if (auto* o = savedKeys.getDynamicObject())
        for (auto& p : o->getProperties()) keysPage->keys[p.name.toString()] = p.value.toString();
    keysPage->onChange = [this] { save(); };
    addChildComponent(*keysPage);
    tabKeys.onClick = [this] { selectTab(2); };
    for (auto* t : { &tabSettings, &tabForum, &tabKeys })
    {
        ui::momentary(*t);
        addAndMakeVisible(t);
    }
    tabSettings.onClick = [this] { selectTab(0); };
    tabForum.onClick = [this] { selectTab(1); };

    if (!embedded)
    {
        vx::Account::installCrashHandler();
        ownAccount = std::make_unique<vx::Account>(*props);
        account = ownAccount.get();
        account->sendCrash("cross");
        account->onChange = [this] { applyAccount(); };
        account->onMessage = [this](const juce::String& m) { dialog(tx("Compte Visxeur"), m, { "OK" }); };
    }
    ui::momentary(accountBtn);
    accountBtn.onClick = [this] { accountMenu(); };
    addAndMakeVisible(accountBtn);
    applyAccount();
    selectTab(0);

    if (embedded)  // no title bar, tray or updates of its own; the crosshair comes back as it was left
    {
        for (juce::Component* c : { (juce::Component*) &brand, (juce::Component*) &accountBtn, (juce::Component*) &minBtn, (juce::Component*) &maxBtn,
                                    (juce::Component*) &closeBtn, (juce::Component*) &profiles->autoApply }) c->setVisible(false);
        loadGames();
        select(selected);
        showScreens();
        setActive(props->getBoolValue("shown", false) && !standaloneRunning());
        startTimer(100);
        return;
    }

    // Leftover of the last in-app update (Windows lets a running exe be renamed, not deleted)
    const auto me = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
    me.getSiblingFile(me.getFileNameWithoutExtension() + ".old.exe").deleteFile();
    ui::startMenuEntry("VX Cross (Visxeur)");
    ui::momentary(updateBtn);
    updateBtn.setTooltip(tx("Rechercher une mise à jour"));
    updateBtn.onClick = [this] { if (updateUrl.isNotEmpty()) downloadUpdate(updateUrl, updateVersion); else checkUpdate(true); };
    addAndMakeVisible(updateBtn);
    checkUpdate(false);
    updateTimer.startTimer(3 * 60 * 60 * 1000);  // the apps stay open for days in the tray

    select(selected);
    showScreens();
    const bool resume = props->getBoolValue("resumeOn", false);  // filter was on when the update restarted the app
    props->removeValue("resumeOn");
    setActive(props->getBoolValue("auto", false) || resume);

    loadGames();
    struct Tray : juce::SystemTrayIconComponent
    {
        explicit Tray(MainComponent& m) : owner(m) {}
        void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) owner.trayMenu(); else owner.showWindow(); }
        MainComponent& owner;
    };
    tray = std::make_unique<Tray>(*this);
    tray->setIconImage(logo, logo);
    tray->setIconTooltip("VX Cross");
    startTimer(100);
}

void MainComponent::loadGames()
{
    const auto savedGames = juce::JSON::parse(props->getValue("games"));  // kept alive: the object below belongs to it
    if (auto* o = savedGames.getDynamicObject())
        for (auto& p : o->getProperties()) games[p.name.toString()] = p.value.toString();
}

// The separate VX Cross app: both at once would draw two crosshairs and write the same settings file
bool MainComponent::standaloneRunning() const
{
    const auto all = vv::runningPrograms();
    return std::any_of(all.begin(), all.end(), [](auto& p) { return p.startsWith("vxcross") || p.startsWith("vx cross"); });
}

MainComponent::~MainComponent()
{
    removeMouseListener(&editor->unpick);
    if (embedded) setLookAndFeel(nullptr);
    display.off();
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
    selected = name;
    values = valuesOf(name);
    editor->show(values);
    profiles->setNames(names(), selected);
    heading.setText(tx(selected), juce::dontSendNotification);
    sub.setText(findPreset(selected) != nullptr ? tx("Profil intégré · un réglage modifié passe dans « Personnalisé »")
                : findUser(selected) != nullptr ? tx("Ton profil · les réglages sont enregistrés dedans")
                                                : tx("Tes réglages · enregistre-les comme profil avec +"),
                juce::dontSendNotification);
    apply();
    save();
}

// A slider moved: built-in profiles never change, the edit goes to the user's profile or to "Personnalisé"
void MainComponent::changed(int id, float value)
{
    if (id == vv::shape && !shapeAllowed((int) std::lround(value)))
    {
        editor->show(values);  // the slider goes back
        askPremium(vv::shapeTier((int) std::lround(value)) == 1 ? tx("Les formes Carré et Losange sont réservées aux Boosters et au Premium.")
                                                                 : tx("Ton image comme réticule est réservée au Premium."));
        return;
    }
    values[(size_t) id] = value;
    if (id == vv::shape && (int) std::lround(value) == vv::imageShape && !vv::customImage().isValid()) pickImage();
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
    save();
}

bool MainComponent::shapeAllowed(int s) const
{
    const int tier = vv::shapeTier(s);
    return tier == 0 || account->premium() || (tier == 1 && account->booster());
}

// What is drawn: a shape the account cannot use (from a preset code, the forum or a file) shows as the cross
vv::Values MainComponent::shown() const
{
    auto v = values;
    if (!shapeAllowed((int) std::lround(v[vv::shape]))) v[vv::shape] = 0;
    return v;
}

void MainComponent::apply()
{
    const auto v = shown();
    preview->show(v);
    if (display.isOn()) display.apply(v, devices());
    // The 60 Hz watch on the mouse and ZQSD runs only while it has something to do
    if (display.isOn() && (v[vv::spread] > 0 || v[vv::adsHide] > 0.5f)) { if (!fast.isTimerRunning()) fast.startTimerHz(60); }
    else { fast.stopTimer(); spreadK = 0; display.dynamic(0, false); }
}

// 60 Hz while dynamic: hide while aiming (right button), open the arms on fire or movement, close them at the chosen speed
void MainComponent::dynamicTick()
{
    const auto& v = values;
    const bool fire = v[vv::spreadFire] > 0.5f && vv::keyHeld(0x01);
    bool move = false;
    if (v[vv::spreadMove] > 0.5f)
        for (int k : { 'Z', 'Q', 'S', 'D', 'W', 'A' }) move = move || vv::keyHeld(k);  // AZERTY and QWERTY
    spreadK = fire || move ? std::min(1.0f, spreadK + 0.25f) : std::max(0.0f, spreadK - v[vv::recover] * 0.012f);
    display.dynamic((int) std::lround(v[vv::spread] * spreadK), v[vv::adsHide] > 0.5f && vv::keyHeld(0x02));
}

// Shape "Image" (Premium): a PNG or JPG from the computer, kept small; one picture for every profile
void MainComponent::pickImage()
{
    chooser = std::make_unique<juce::FileChooser>(tx("Choisis l'image du réticule"), juce::File::getSpecialLocation(juce::File::userPicturesDirectory), "*.png;*.jpg;*.jpeg");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (file == juce::File()) return;
        if (!loadImage(file))
        {
            dialog(tx("Image illisible"), tx("Choisis une image PNG ou JPG de moins de 4 Mo."), { "OK" });
            return;
        }
        props->setValue("image", file.getFullPathName());
        apply();
    });
}

bool MainComponent::loadImage(const juce::File& file)
{
    if (!file.existsAsFile() || file.getSize() > 4 * 1024 * 1024) return false;
    auto img = juce::ImageFileFormat::loadFrom(file);
    if (!img.isValid()) return false;
    if (img.getWidth() > 256 || img.getHeight() > 256)  // a crosshair never needs more; keeps the RAM tiny
        img = img.rescaled(juce::jmin(256, img.getWidth() * 256 / juce::jmax(img.getWidth(), img.getHeight())),
                           juce::jmin(256, img.getHeight() * 256 / juce::jmax(img.getWidth(), img.getHeight())), juce::Graphics::highResamplingQuality);
    vv::customImage() = juce::SoftwareImageType().convert(img.convertedToFormat(juce::Image::ARGB));
    return true;
}

void MainComponent::setActive(bool on)
{
    if (on && embedded && standaloneRunning())
    {
        dialog(tx("VX Cross est déjà ouvert"), tx("Le réticule est maintenant dans VX Optic. Quitte l'appli VX Cross (clic droit sur son icône près de l'horloge), "
                                                 "sinon tu verrais deux réticules."), { "OK" });
        return;
    }
    if (on) display.apply(values, devices());
    else display.off();
    const bool now = display.isOn();
    if (embedded) props->setValue("shown", now);
    power.setButtonText(now ? tx("■  Arrêter") : tx("▶  Activer"));
    power.setToggleState(true, juce::dontSendNotification);
    status->on = now;
    status->repaint();
    preview->setActive(now);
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
    const auto all = vv::monitors();
    screensBtn.setButtonText(tx("Écrans  ") + juce::String(devices().size()) + "/" + juce::String((int) all.size()));
}

void MainComponent::monitorMenu()
{
    auto panel = std::make_unique<ui::ScreensPanel>(
        vv::monitors(),
        [this](const juce::String& d) { return !monitorsOff.contains(d); },
        [this](const juce::String& d, bool add)
        {
            if (add)  // Ctrl + click: add or remove this one, but never leave no screen at all
            {
                if (monitorsOff.contains(d)) monitorsOff.removeString(d);
                else if (devices().size() > 1) monitorsOff.add(d);
            }
            else  // plain click: this screen only
            {
                monitorsOff.clear();
                for (auto& m : vv::monitors())
                    if (m.device != d) monitorsOff.add(m.device);
            }
            showScreens();
            apply();
            save();
        },
        [this]
        {
            monitorsOff.clear();
            showScreens();
            apply();
            save();
        },
        [this] { return display.linked(); });
    juce::CallOutBox::launchAsynchronously(std::move(panel), screensBtn.getBounds(), this);
}

void MainComponent::addMenu()
{
    juce::PopupMenu m;
    m.addItem(1, tx("Nouveau réticule avec les réglages actuels"));
    m.addItem(2, tx("Importer un réticule…"));
    m.addItem(3, tx("Coller un code de réticule…"));
    m.addItem(4, tx("Choisir l'image du réticule…  (Premium)"));
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&profiles->add), [this](int r)
    {
        if (r == 2) { importProfile(); return; }
        if (r == 4) { if (account->premium()) pickImage(); else askPremium(tx("Ton image comme réticule est réservée au Premium.")); return; }
        if (r == 3)
        {
            const auto clip = juce::SystemClipboard::getTextFromClipboard().trim();
            dialog(tx("Coller un code"), tx("Colle le code reçu (il commence par VXC1-)."), { tx("Ajouter"), tx("Annuler") }, [this](int b, const juce::StringArray& v)
            {
                vv::Values got {};
                if (b != 1 || v.isEmpty()) return;
                if (!vv::fromCode(v[0].toStdString(), got)) { dialog(tx("Code invalide"), tx("Ce n'est pas un code de réticule VX Cross."), { "OK" }); return; }
                juce::String name = tx("Code collé");
                for (int k = 2; names().contains(name); ++k) name = tx("Code collé ") + juce::String(k);
                user.push_back({ name, got });
                select(name);
            }, { { "Code", clip.startsWith("VXC1-") ? clip : juce::String() } });
            return;
        }
        if (r != 1) return;
        dialog(tx("Nouveau réticule"), {}, { tx("Créer"), tx("Annuler") }, [this](int b, const juce::StringArray& v)
        {
            if (b != 1 || v.isEmpty() || v[0].isEmpty()) return;
            auto name = v[0].substring(0, 40);
            for (int k = 2; names().contains(name); ++k) name = v[0].substring(0, 40) + " " + juce::String(k);
            user.push_back({ name, values });
            select(name);
        }, { { tx("Nom"), "" } });
    });
}

void MainComponent::profileMenu(const juce::String& name)
{
    juce::PopupMenu m;
    m.addItem(1, tx("Exporter…"));
    m.addItem(5, tx("Copier le code"));
    m.addItem(2, tx("Supprimer"), findUser(name) != nullptr);
    m.addSeparator();
    juce::String linked;
    for (auto& [exe, p] : games)
        if (p == name) linked = exe;
    m.addItem(3, tx("Lier à un jeu…  (Premium)"));
    if (linked.isNotEmpty()) m.addItem(4, tx("Délier de ") + linked);
    m.showMenuAsync(juce::PopupMenu::Options(), [this, name, linked](int r)
    {
        if (r == 1) exportProfile(name);
        if (r == 5)
        {
            juce::SystemClipboard::copyTextToClipboard(vv::toCode(valuesOf(name)));
            dialog(tx("Code copié"), tx("Colle-le sur Discord : tes amis l'ajoutent avec + puis « Coller un code de réticule ». L'image perso n'est pas dans le code."), { "OK" });
        }
        if (r == 3) linkGame(name);
        if (r == 4) { games.erase(linked); save(); }
        if (r != 2) return;
        dialog(tx("Supprimer le réticule ?"), tx("« ") + name + tx(" » sera supprimé de cet ordinateur."), { tx("Supprimer"), tx("Annuler") },
               [this, name](int b, const juce::StringArray&)
               {
                   if (b != 1) return;
                   user.erase(std::remove_if(user.begin(), user.end(), [&](auto& u) { return u.first == name; }), user.end());
                   select(selected == name ? customName() : selected);
               });
    });
}

void MainComponent::exportProfile(const juce::String& name)
{
    chooser = std::make_unique<juce::FileChooser>(tx("Exporter le réticule"),
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(juce::File::createLegalFileName(name) + ".vxcross"),
        "*.vxcross");
    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                         [this, name](const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (file == juce::File()) return;
        auto* o = new juce::DynamicObject();
        o->setProperty("app", "VX Cross");
        o->setProperty("nom", name);
        o->setProperty("reglages", toVar(valuesOf(name)));
        if (!file.replaceWithText(juce::JSON::toString(juce::var(o))))
            dialog(tx("Export impossible"), tx("Le fichier n'a pas pu être écrit à cet endroit."), { "OK" });
    });
}

void MainComponent::importProfile()
{
    chooser = std::make_unique<juce::FileChooser>(tx("Importer un réticule"), juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
                                                  "*.vxcross;*.json");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (file == juce::File()) return;
        const auto json = file.getSize() < 100000 ? juce::JSON::parse(file.loadFileAsString()) : juce::var();
        if (!json.hasProperty("reglages"))
        {
            dialog(tx("Profil illisible"), tx("Ce fichier n'est pas un réticule VX Cross."), { "OK" });
            return;
        }
        auto base = json["nom"].toString().trim().substring(0, 40);
        if (base.isEmpty()) base = file.getFileNameWithoutExtension().substring(0, 40);
        auto name = base;
        for (int k = 2; names().contains(name); ++k) name = base + " " + juce::String(k);
        user.push_back({ name, fromVar(json["reglages"]) });
        select(name);
    });
}

void MainComponent::save()
{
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
    props->setValue("selected", selected);
    props->setValue("monitorsOff", monitorsOff.joinIntoString("\n"));
    auto* g = new juce::DynamicObject();
    for (auto& [exe, p] : games) g->setProperty(exe, p);
    props->setValue("games", juce::JSON::toString(juce::var(g), true));
    auto* k = new juce::DynamicObject();
    for (auto& [id, key] : keysPage->keys) k->setProperty(id, key);
    props->setValue("hotkeys", juce::JSON::toString(juce::var(k), true));
}

void MainComponent::timerCallback()
{
    if (++ticks % 20 == 0 && display.isOn()) display.keep();
    pollKeys();
    if (ticks % 30 == 0) watchGames();
}

void MainComponent::dialog(const juce::String& title, const juce::String& message, const juce::StringArray& buttons,
                           std::function<void(int, const juce::StringArray&)> done,
                           const std::vector<std::pair<juce::String, juce::String>>& fields)
{
    // Deferred: a dialog opened from another one's answer is built once that one is gone (clean frosted backdrop)
    juce::Component::SafePointer<MainComponent> self(this);
    juce::MessageManager::callAsync([self, title, message, buttons, done, fields]
    {
        if (self == nullptr) return;
        auto* d = new ui::GlassDialog(*self, title, message, buttons, fields);
        auto values = d->values;
        self->addAndMakeVisible(d);
        d->enterModalState(true, juce::ModalCallbackFunction::create([done, values](int r) { if (done) done(r, *values); }), true);
        if (!d->editors.empty()) d->editors.front()->grabKeyboardFocus();
        else d->grabKeyboardFocus();
    });
}

// ---------------------------------------------------------------- Account and forum

void MainComponent::selectTab(int index)
{
    tab = index;
    tabSettings.setToggleState(index == 0, juce::dontSendNotification);
    tabForum.setToggleState(index == 1, juce::dontSendNotification);
    tabKeys.setToggleState(index == 2, juce::dontSendNotification);
    keysPage->setVisible(index == 2);
    if (index == 2) refreshKeyActions();
    for (juce::Component* c : { (juce::Component*) &heading, (juce::Component*) &sub, (juce::Component*) &editorView, (juce::Component*) preview.get() })
        c->setVisible(index == 0);
    forumPage->setVisible(index == 1);
    if (index == 1) forumRefresh();
}

void MainComponent::applyAccount()
{
    const bool premium = account->premium();
    forumPage->setPremium(premium);
    accountBtn.setButtonText(account->busy() ? tx("Connexion…")
                             : !account->connected() ? juce::String(tx("Se connecter"))
                             : account->displayName() + tx(" · ") + ui::gradeOf(account->grade()).name);
    accountBtn.setToggleState(account->grade() != "basic", juce::dontSendNotification);
    accountBtn.setTint(ui::gradeOf(account->grade()).colour);
    if (profiles != nullptr && heading.getText().isNotEmpty()) select(selected);  // sub text and the values on screen follow the grade
    accountBtn.setTooltip(account->connected() ? tx("Mon compte Visxeur (le même que dans Visxeur Audio)")
                                               : tx("Créer un compte ou se connecter (Google ou Discord)"));
}

void MainComponent::accountMenu()
{
    juce::PopupMenu m;
    if (!account->connected())
    {
        m.addItem(1, tx("Se connecter / créer un compte (Google ou Discord)"), !account->busy());
        m.addItem(4, tx("Passer Premium sur le Discord"));
    }
    else
    {
        m.addSectionHeader(account->displayName() + tx(" · ") + ui::gradeOf(account->grade()).name);
        m.addItem(2, tx("Mon compte (lier Discord, Google)…"));
        if (!account->premium()) m.addItem(4, tx("Passer Premium sur le Discord"));
        m.addItem(3, tx("Actualiser le statut Premium"));
        m.addSeparator();
        m.addItem(5, tx("Se déconnecter"));
    }
    juce::Component::SafePointer<MainComponent> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&accountBtn), [self](int r)
    {
        if (self == nullptr) return;
        auto& a = *self->account;
        if (r == 1) a.login();
        if (r == 2) juce::URL(a.accountUrl()).launchInDefaultBrowser();
        if (r == 3) a.refresh();
        if (r == 4) juce::URL(a.inviteUrl()).launchInDefaultBrowser();
        if (r == 5) a.logout();
    });
}

void MainComponent::askPremium(const juce::String& why)
{
    const bool connected = account->connected();
    dialog("Visxeur Premium",
           why + tx("\n\nPremium : le forum (publier et installer des réticules) et le réticule automatique par jeu. Il s'obtient sur le Discord Visstick "
                    "(rôle Premium), avec ton Discord lié à ton compte Visxeur. C'est le même compte que Visxeur Audio et VX Optic."),
           { connected ? tx("Passer Premium") : tx("Se connecter"), tx("Plus tard") },
           [this, connected](int r, const juce::StringArray&)
           {
               if (r != 1) return;
               if (connected) juce::URL(account->inviteUrl()).launchInDefaultBrowser();
               else account->login();
           });
}

void MainComponent::forumRefresh()
{
    juce::Component::SafePointer<MainComponent> self(this);
    account->call("/visxeur/api/forum?app=cross&" + forumPage->query(), {}, [self](int st, juce::var r)
    {
        if (self == nullptr) return;
        if (st != 200) { self->forumPage->setStatus(apiError(st, r)); return; }
        self->forumPage->setItems(r["configs"]);
        self->forumPage->setPremium(self->account->premium());
    });
}

void MainComponent::forumShare()
{
    if (!account->premium()) { askPremium(tx("Partager un réticule sur le forum est réservé au Premium.")); return; }
    dialog(tx("Partager mon réticule"),
           tx("Le réticule actuel (« ") + tx(selected) + tx(" ») partent sur le forum, visibles par tout le monde."),
           { tx("Publier"), tx("Annuler") },
           [this](int r, const juce::StringArray& v)
           {
               if (r != 1) return;
               if (v[0].isEmpty()) { dialog("Forum", tx("Donne un titre à ton réticule."), { "OK" }); return; }
               auto* o = new juce::DynamicObject();
               o->setProperty("type", "cross");
               o->setProperty("titre", v[0]);
               o->setProperty("reglages", toVar(values));
               juce::Component::SafePointer<MainComponent> self(this);
               account->call("/visxeur/api/forum", juce::var(o), [self](int st, juce::var res)
               {
                   if (self == nullptr) return;
                   self->dialog("Forum", st == 200 ? tx("Ton réticule est en ligne dans le forum.") : apiError(st, res), { "OK" });
                   self->forumRefresh();
               });
           },
           { { tx("Titre"), selected == customName() ? juce::String() : tx(selected) } });
}

// Installing adds the profile to the list on the left: nothing the user made is replaced
void MainComponent::forumInstall(int id, const juce::String& title)
{
    if (!account->premium()) { askPremium(tx("Installer les réticules des autres est réservé au Premium.")); return; }
    juce::Component::SafePointer<MainComponent> self(this);
    account->call("/visxeur/api/forum/" + juce::String(id), {}, [self, title](int st, juce::var res)
    {
        if (self == nullptr) return;
        if (st != 200 || res["type"].toString() != "cross" || !res["reglages"].isObject())
        {
            self->dialog("Forum", st != 200 ? apiError(st, res) : tx("Ce n'est pas un réticule VX Cross."), { "OK" });
            return;
        }
        const auto base = title.trim().substring(0, 40).isNotEmpty() ? title.trim().substring(0, 40) : juce::String("Forum");
        auto name = base;
        for (int k = 2; self->names().contains(name); ++k) name = base + " " + juce::String(k);
        self->user.push_back({ name, fromVar(res["reglages"]) });
        self->select(name);
        self->forumRefresh();
        self->dialog("Forum", tx("« ") + name + tx(" » est ajouté à tes réticules, et sélectionné."), { "OK" });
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
    if (embedded) { g.fillAll(ui::bg); return; }
    if (aura.isNull() || aura.getWidth() != getWidth() || aura.getHeight() != getHeight())
    {
        aura = juce::Image(juce::Image::RGB, juce::jmax(1, getWidth()), juce::jmax(1, getHeight()), true);
        juce::Graphics a(aura);
        a.fillAll(ui::bg);
        const float w = (float) getWidth(), h = (float) getHeight();
        a.setGradientFill(juce::ColourGradient(ui::cyan.withAlpha(0.08f), w * 0.5f, h * 0.1f,
                                               juce::Colours::transparentBlack, w * 0.95f, h * 0.1f, true));
        a.fillAll();
        a.setGradientFill(juce::ColourGradient(ui::magenta.withAlpha(0.09f), w * 0.12f, h * 0.9f,
                                               juce::Colours::transparentBlack, w * 0.55f, h * 0.9f, true));
        a.fillAll();
        a.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        a.drawImage(logo, { 20.0f, 13.0f, 32.0f, 32.0f }, juce::RectanglePlacement::centred);
        a.setColour(juce::Colours::white.withAlpha(0.06f));
        a.drawHorizontalLine(kHeader, 0.0f, w);
    }
    g.drawImageAt(aura, 0, 0);
}

void MainComponent::resized()
{
    const int w = getWidth();
    if (embedded)
    {
        auto r = getLocalBounds();
        auto top = r.removeFromTop(50);
        tabSettings.setBounds(top.removeFromLeft(100).withSizeKeepingCentre(100, 40));
        tabForum.setBounds(top.removeFromLeft(90).withSizeKeepingCentre(82, 40));
        tabKeys.setBounds(top.removeFromLeft(112).withSizeKeepingCentre(108, 40));
        power.setBounds(top.removeFromRight(160).withSizeKeepingCentre(160, 46));
        screensBtn.setBounds(top.removeFromRight(130).withSizeKeepingCentre(122, 46));
        status->setBounds(top.removeFromRight(120).withSizeKeepingCentre(112, 40));
        r.removeFromTop(14);
        forumPage->setBounds(r);
        keysPage->setBounds(r);
        auto left = r.removeFromLeft(juce::jmin(320, r.getWidth() * 3 / 8));
        r.removeFromLeft(18);
        preview->setBounds(left.removeFromTop(juce::jmin(left.getWidth() + 84, left.getHeight() * 11 / 20)));
        left.removeFromTop(14);
        profiles->setBounds(left);
        auto head = r.removeFromTop(60).withTrimmedLeft(6);
        heading.setBounds(head.removeFromTop(34));
        sub.setBounds(head.removeFromTop(22));
        r.removeFromTop(6);
        editorView.setBounds(r);
        editor->setSize(r.getWidth() - 10, editor->getHeight());
        editor->resized();
        return;
    }
    brand.setBounds(60, 0, 140, kHeader);
    accountBtn.setBounds(200, 11, 140, 38);  // three tabs must fit left of the update button at the 1260 px minimum
    tabSettings.setBounds(348, 11, 90, 38);
    tabForum.setBounds(444, 11, 74, 38);
    tabKeys.setBounds(524, 11, 100, 38);
    closeBtn.setBounds(w - 46, 0, 46, 34);
    maxBtn.setBounds(w - 92, 0, 46, 34);
    minBtn.setBounds(w - 138, 0, 46, 34);
    power.setBounds(w - 138 - 16 - 150, 11, 150, 38);
    screensBtn.setBounds(power.getX() - 10 - 120, 11, 120, 38);
    status->setBounds(screensBtn.getX() - 10 - 116, 11, 116, 38);
    updateBtn.setBounds(status->getX() - 8 - 42, 11, 42, 38);

    auto body = getLocalBounds().withTrimmedTop(kHeader + 18).reduced(24, 0).withTrimmedBottom(22);
    profiles->setBounds(body.removeFromLeft(250));
    body.removeFromLeft(18);
    forumPage->setBounds(body);
    keysPage->setBounds(body);
    preview->setBounds(body.removeFromRight(300));
    body.removeFromRight(18);
    auto head = body.removeFromTop(64).withTrimmedLeft(6);
    heading.setBounds(head.removeFromTop(34));
    sub.setBounds(head.removeFromTop(22));
    body.removeFromTop(8);
    editorView.setBounds(body);
    editor->setSize(body.getWidth() - 10, editor->getHeight());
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
    dragging = e.y < kHeader && !maximised && !embedded;
    if (dragging) dragger.startDraggingComponent(getTopLevelComponent(), e.getEventRelativeTo(getTopLevelComponent()));
}

void MainComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (dragging) dragger.dragComponent(getTopLevelComponent(), e.getEventRelativeTo(getTopLevelComponent()), nullptr);
}

void MainComponent::mouseDoubleClick(const juce::MouseEvent& e)
{
    if (e.y < kHeader && !embedded) toggleMaximise();
}

// ---------------------------------------------------------------- In-app update (GitHub releases tagged cross-v…, published by the CI)

static int versionKey(const juce::String& v)
{
    const auto p = juce::StringArray::fromTokens(v.fromLastOccurrenceOf("v", false, true), ".", "");  // "cross-v0.4.0" or "0.4.0"
    return p[0].getIntValue() * 1000000 + p[1].getIntValue() * 1000 + p[2].getIntValue();
}

void MainComponent::checkUpdate(bool manual)
{
    if (updateBusy) return;
    updateBusy = true;
    updateBtn.setButtonText(tx("…"));
    juce::Component::SafePointer<MainComponent> self(this);
    juce::Thread::launch([self, manual]
    {
        // VX Cross releases are never "latest" (that one is Visxeur Audio's), so take the newest cross-v… in the list
        int st = 0;
        auto in = juce::URL("https://api.github.com/repos/visstickccb/graphify/releases?per_page=40")
                      .createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
                                             .withExtraHeaders("User-Agent: VXCross\r\nAccept: application/vnd.github+json")
                                             .withConnectionTimeoutMs(10000)
                                             .withStatusCode(&st));
        const auto list = in != nullptr && st == 200 ? juce::JSON::parse(in->readEntireStreamAsString()) : juce::var();
        juce::String tag, url;
        bool reached = list.isArray();
        if (auto* rels = list.getArray())
            for (auto& r : *rels)
            {
                const auto t = r["tag_name"].toString();
                if (!t.startsWith("cross-v") || (bool) r["draft"] || (bool) r["prerelease"] || versionKey(t) <= versionKey(tag)) continue;
                if (auto* assets = r["assets"].getArray())
                    for (auto& a : *assets)
                        if (a["name"].toString().endsWithIgnoreCase(".exe")) { tag = t; url = a["browser_download_url"].toString(); }
            }
        juce::MessageManager::callAsync([self, manual, tag, url, reached]
        {
            if (self == nullptr) return;
            auto& m = *self;
            m.updateBusy = false;
            m.updateBtn.setButtonText(juce::String::fromUTF8("↻"));
            const auto mine = juce::JUCEApplication::getInstance()->getApplicationVersion();
            const bool newer = url.isNotEmpty() && versionKey(tag) > versionKey(mine);
            m.updateUrl = newer ? url : juce::String();
            m.updateVersion = newer ? tag.fromLastOccurrenceOf("v", false, true) : juce::String();
            m.updateBtn.setToggleState(newer, juce::dontSendNotification);
            m.updateBtn.setTooltip(newer ? tx("Version ") + m.updateVersion + tx(" disponible : clique pour l'installer")
                                         : tx("Rechercher une mise à jour"));
            if (newer && manual) m.downloadUpdate(url, m.updateVersion);
            else if (newer) ui::tellUpdate(m, m.tray.get(), *m.props, "VX Cross", m.updateVersion, [&m, url] { m.downloadUpdate(url, m.updateVersion); });
            else if (manual)
                m.dialog(tx("Mise à jour"), !reached ? tx("Impossible de joindre GitHub, vérifie ta connexion.")
                                                     : tx("Tu as déjà la dernière version (") + mine + ").", { "OK" });
        });
    });
}

void MainComponent::downloadUpdate(const juce::String& url, const juce::String& version)
{
    // Trust boundary: only this repository's release files
    if (!url.startsWith("https://github.com/visstickccb/graphify/releases/download/cross-v")) return;
    dialog(tx("Mise à jour ") + version,
           tx("VX Cross ") + version + tx(" va être téléchargé puis l'appli redémarre toute seule. Tes profils, tes réglages et ton compte sont gardés."),
           { tx("Mettre à jour"), tx("Plus tard") },
           [this, url](int r, const juce::StringArray&)
           {
               if (r != 1 || updateBusy) return;
               updateBusy = true;
               updateBtn.setButtonText(tx("…"));
               updateBtn.setTooltip(tx("Téléchargement de la mise à jour…"));
               juce::Component::SafePointer<MainComponent> self(this);
               juce::Thread::launch([self, url]
               {
                   const auto me = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
                   const auto fresh = me.getSiblingFile(me.getFileNameWithoutExtension() + ".new.exe");
                   fresh.deleteFile();
                   int st = 0;
                   bool ok = false;
                   if (auto in = juce::URL(url).createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
                                                                     .withExtraHeaders("User-Agent: VXCross")
                                                                     .withConnectionTimeoutMs(15000)
                                                                     .withStatusCode(&st)))
                   {
                       if (auto out = fresh.createOutputStream())
                       {
                           ok = st == 200 && out->writeFromInputStream(*in, -1) > 1000000;
                           out->flush();
                           ok = ok && out->getStatus().wasOk();
                       }
                   }
                   juce::MemoryBlock head;
                   ok = ok && fresh.loadFileAsData(head) && head.getSize() > 1000000 && head[0] == 'M' && head[1] == 'Z';  // a real Windows exe
                   juce::MessageManager::callAsync([self, ok, me, fresh]
                   {
                       if (self == nullptr) return;
                       auto& m = *self;
                       m.updateBusy = false;
                       m.updateBtn.setButtonText(juce::String::fromUTF8("↻"));
                       const auto old = me.getSiblingFile(me.getFileNameWithoutExtension() + ".old.exe");
                       old.deleteFile();
                       if (ok && me.moveFileTo(old))
                       {
                           if (fresh.moveFileTo(me))
                           {
                               // Filter off before the new copy starts, so it reads the screen's own ramp as its base
                               const bool wasOn = m.display.isOn();
                               m.props->setValue("resumeOn", wasOn);
                               m.save();
                               m.props->saveIfNeeded();
                               m.display.off();
                               if (me.startAsProcess("--updated")) { juce::JUCEApplication::getInstance()->systemRequestedQuit(); return; }
                               m.props->removeValue("resumeOn");
                               if (wasOn) m.setActive(true);
                           }
                           else old.moveFileTo(me);  // put the running version back
                       }
                       fresh.deleteFile();
                       m.dialog(tx("Mise à jour"), tx("La mise à jour n'a pas pu s'installer (connexion ou dossier protégé). "
                                                      "Réessaie, ou télécharge-la sur github.com/visstickccb/graphify/releases."), { "OK" });
                   });
               });
           });
}

// ---------------------------------------------------------------- Tray icon (the filter stays on with the window closed)

void MainComponent::hideToTray()
{
    getTopLevelComponent()->setVisible(false);
    vv::trimMemory();
    if (!toldTray && tray != nullptr)
    {
        toldTray = true;
        tray->showInfoBubble("VX Cross", tx("Le réticule reste affiché. Clic droit sur l'icône pour changer de réticule ou quitter."));
    }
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
    m.addItem(1, tx("Ouvrir VX Cross"));
    m.addSeparator();
    m.addItem(2, display.isOn() ? tx("Cacher le réticule") : tx("Afficher le réticule"));
    m.addSubMenu(tx("Réticule"), list);
    m.addSeparator();
    m.addItem(3, tx("Quitter"));
    juce::Process::makeForegroundProcess();  // so the menu closes when clicking elsewhere
    m.showMenuAsync(juce::PopupMenu::Options(), [this, all](int r)
    {
        if (r == 1) showWindow();
        if (r == 2) setActive(!display.isOn());
        if (r == 3) juce::JUCEApplication::getInstance()->systemRequestedQuit();
        if (r >= 100 && r - 100 < all.size()) profiles->onSelect(all[r - 100]);  // same Premium gate as a click in the list
    });
}

// ---------------------------------------------------------------- Profile per game (Premium)

void MainComponent::linkGame(const juce::String& profile)
{
    if (!account->premium()) { askPremium(tx("Lier un profil à un jeu est réservé au Premium.")); return; }
    chooser = std::make_unique<juce::FileChooser>(tx("Choisis le programme du jeu"), juce::File::getSpecialLocation(juce::File::globalApplicationsDirectory), "*.exe");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, profile](const juce::FileChooser& fc)
    {
        const auto exe = fc.getResult().getFileName().toLowerCase();
        if (!exe.endsWith(".exe")) return;
        games[exe] = profile;
        save();
        dialog(tx("Jeu lié"), tx("Quand ") + exe + tx(" tourne, VX Cross passe sur « ") + tx(profile)
                                  + tx(" » et affiche le réticule. À la fermeture du jeu, tout revient comme avant."), { "OK" });
    });
}

// Every 3 s: a linked game started or stopped? (one process snapshot, nothing when no game is linked)
void MainComponent::watchGames()
{
    if (games.empty() || !account->premium()) return;
    const auto running = vv::runningPrograms();
    juce::String found;
    for (auto& [exe, p] : games)
        if (running.contains(exe) && names().contains(p)) { found = exe; break; }
    if (found == gameOn) return;
    if (gameOn.isEmpty()) { beforeGame = selected; beforeOn = display.isOn(); }
    gameOn = found;
    if (found.isNotEmpty())
    {
        select(games[found]);
        setActive(true);
    }
    else
    {
        select(names().contains(beforeGame) ? beforeGame : customName());
        setActive(beforeOn);
    }
}

// ---------------------------------------------------------------- Hotkeys (Raccourcis tab)

void MainComponent::refreshKeyActions()
{
    juce::StringArray ids { "toggle" }, labels { tx("Afficher / cacher le réticule") };
    for (auto& n : names()) { ids.add("p:" + n); labels.add(tx("Réticule « ") + tx(n) + tx(" »")); }
    keysPage->setActions(ids, labels);
}

// Every 100 ms: a hotkey fires once when pressed, with exactly its Ctrl / Alt / Maj (so V alone does not fire Ctrl+V)
void MainComponent::pollKeys()
{
    if (keysPage->keys.empty() || keysPage->capturing >= 0) return;
    for (auto& [id, desc] : keysPage->keys)
    {
        const auto k = juce::KeyPress::createFromDescription(desc);
        const auto m = k.getModifiers();
        const bool down = vv::keyPressed(k.getKeyCode() & 0xffff) && m.isCtrlDown() == vv::keyHeld(0x11)
                          && m.isAltDown() == vv::keyHeld(0x12) && m.isShiftDown() == vv::keyHeld(0x10);
        const bool was = std::exchange(keyHeld[id], down);
        if (!down || was) continue;
        if (id == "toggle") setActive(!display.isOn());
        else if (const auto name = id.substring(2); names().contains(name))
        {
            profiles->onSelect(name);  // same Premium gate as a click
            if (selected == name) setActive(true);
        }
    }
}
