#include "MainComponent.h"
#include "BinaryData.h"
#include "Preview.h"

namespace ui
{
// This app's look: full-width sliders under their name, their track showing what they do to the picture
struct VisionLook : Theme
{
    VisionLook()
    {
        setColour(juce::Slider::textBoxTextColourId, text);
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::white.withAlpha(0.05f));
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::white.withAlpha(0.12f));
        setColour(juce::Slider::textBoxHighlightColourId, magenta.withAlpha(0.35f));
        setColour(juce::TextEditor::textColourId, text);
        setColour(juce::TextEditor::highlightColourId, magenta.withAlpha(0.35f));
        setColour(juce::CaretComponent::caretColourId, cyan);
        setColour(juce::ScrollBar::thumbColourId, juce::Colours::white.withAlpha(0.16f));
        setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xf81c1540));
        setColour(juce::PopupMenu::highlightedBackgroundColourId, magenta.withAlpha(0.35f));
        setColour(juce::TooltipWindow::backgroundColourId, juce::Colour(0xf81c1540));
    }

    juce::Slider::SliderLayout getSliderLayout(juce::Slider& s) override
    {
        auto r = s.getLocalBounds();
        const auto box = r.removeFromTop(26).removeFromRight(58);
        return { r.reduced(8, 0), box };
    }

    static juce::ColourGradient trackColours(int id, juce::Rectangle<float> t)
    {
        using C = juce::Colour;
        auto two = [&](C a, C b) { return juce::ColourGradient(a, t.getX(), 0, b, t.getRight(), 0, false); };
        const C low(0xff3a3358);
        switch (id)
        {
            case vv::hue: { auto g = two(C(0xffff4d4d), C(0xffff4d4d)); for (int i = 1; i < 6; ++i) g.addColour(i / 6.0, C::fromHSV((float) i / 6.0f, 0.7f, 1.0f, 1.0f)); return g; }
            case vv::saturation:
            case vv::vibrance: { auto g = two(C(0xff77758a), C(0xffff3d7f)); g.addColour(0.5, C(0xff7d86b8)); g.addColour(0.7, C(0xff36c5e8)); g.addColour(0.85, C(0xffffc247)); return g; }
            case vv::temperature: { auto g = two(C(0xff3f8cff), C(0xffff9a3d)); g.addColour(0.5, C(0xffded7e6)); return g; }
            case vv::tint: { auto g = two(C(0xff3ccf7a), C(0xffe04fd0)); g.addColour(0.5, C(0xffded7e6)); return g; }
            case vv::red: return two(low, C(0xffff4d5e));
            case vv::green: return two(low, C(0xff3fd97f));
            case vv::blue: return two(low, C(0xff4a8dff));
            default: return two(low, C(0xffcfc8ea));
        }
    }

    void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                          juce::Slider::SliderStyle, juce::Slider& s) override
    {
        const float on = s.isEnabled() ? 1.0f : 0.35f;
        const juce::Rectangle<float> track((float) x - 7.0f, (float) y + (float) h * 0.5f - 3.0f, (float) w + 14.0f, 6.0f);
        const int id = s.getProperties().getWithDefault("id", vv::brightness);
        const bool coloured = id == vv::hue || id == vv::saturation || id == vv::vibrance || id >= vv::temperature;
        auto grad = trackColours(id, track);
        grad.multiplyOpacity((coloured ? 0.9f : 0.4f) * on);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(track, 3.0f);
        const float zero = (float) x + (float) s.valueToProportionOfLength(s.getDoubleClickReturnValue()) * (float) w;
        if (!coloured)
        {
            g.setGradientFill(gradientH(track));
            g.setOpacity(on);
            g.fillRoundedRectangle(track.withLeft(juce::jmin(zero, pos)).withRight(juce::jmax(zero, pos)), 3.0f);
        }
        g.setColour(juce::Colours::white.withAlpha(0.45f * on));
        g.fillRect(zero - 0.5f, track.getY() - 4.0f, 1.0f, 14.0f);
        juce::Path thumb;
        thumb.addEllipse(pos - 8.0f, track.getCentreY() - 8.0f, 16.0f, 16.0f);
        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.fillEllipse(pos - 9.0f, track.getCentreY() - 7.5f, 18.0f, 18.0f);
        g.setColour(s.isEnabled() ? text : muted);
        g.fillPath(thumb);
    }

    void drawCallOutBoxBackground(juce::CallOutBox&, juce::Graphics& g, const juce::Path& path, juce::Image&) override
    {
        const auto b = path.getBounds();
        g.setColour(juce::Colour(0xf81c1540));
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

    void paintButton(juce::Graphics& g, bool over, bool) override
    {
        auto r = getLocalBounds().toFloat();
        const auto track = r.removeFromRight(44.0f).withSizeKeepingCentre(44.0f, 24.0f);
        const bool on = getToggleState();
        if (on) g.setGradientFill(gradientH(track));
        else g.setColour(juce::Colours::white.withAlpha(over ? 0.15f : 0.09f));
        g.fillRoundedRectangle(track, 12.0f);
        g.setColour(ui::text);  // qualified: juce::Button has its own private 'text' member
        g.fillEllipse(on ? track.getRight() - 21.0f : track.getX() + 3.0f, track.getY() + 3.0f, 18.0f, 18.0f);
        g.setFont(font(13.0f, true));
        g.drawText(getButtonText(), r.withTrimmedRight(8.0f), juce::Justification::centredLeft, true);
    }
};

struct Card : juce::Component
{
    void paint(juce::Graphics& g) override { paintCard(g, getLocalBounds().toFloat().reduced(0.5f)); }
};

// What is on the screen: on or off, how the colours get there, and the light curve
struct FilterCard : Card
{
    void set(bool isOn, const juce::String& by, const vv::Values& v)
    {
        const float s = vv::saturationFactor(v);
        juce::String how = std::abs(s - 1.0f) < 0.001f ? tx("Couleurs : saturation et vibrance au neutre")
                         : !isOn ? tx("Couleurs : x") + juce::String(s, 2) + tx(" une fois le filtre activé")
                         : by.isEmpty() ? tx("Couleurs : impossible sur un seul écran avec cette carte graphique")
                         : by == "Windows" ? tx("Couleurs : x") + juce::String(s, 2) + tx(" par Windows, certains jeux en plein écran ne les montrent pas")
                         : tx("Couleurs : x") + juce::String(s, 2) + tx(" par ta carte ") + by + tx(", jeux en plein écran compris");
        if (on == isOn && line == how && values == v) return;
        on = isOn;
        line = how;
        values = v;
        ramp = vv::ramp(v);
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        Card::paint(g);
        auto r = getLocalBounds().toFloat().reduced(18.0f);
        const auto plot = r.removeFromRight(juce::jmin(r.getHeight() * 1.5f, 220.0f));
        g.setColour(juce::Colours::black.withAlpha(0.25f));
        g.fillRoundedRectangle(plot, 10.0f);
        const auto p = plot.reduced(8.0f);
        g.setColour(juce::Colours::white.withAlpha(0.18f));
        g.drawLine(p.getX(), p.getBottom(), p.getRight(), p.getY(), 1.0f);
        const juce::Colour ink[] { juce::Colour(0xffff5d6c), juce::Colour(0xff4be08c), juce::Colour(0xff5a9bff) };
        const bool same = ramp[0] == ramp[1] && ramp[1] == ramp[2];
        for (int c = 0; c < (same ? 1 : 3); ++c)
        {
            juce::Path line2;
            for (int i = 0; i < 256; i += 5)
            {
                const juce::Point<float> q(p.getX() + p.getWidth() * (float) i / 255.0f, p.getBottom() - p.getHeight() * ramp[(size_t) c][(size_t) i]);
                if (i == 0) line2.startNewSubPath(q); else line2.lineTo(q);
            }
            if (same) g.setGradientFill(gradientH(p)); else g.setColour(ink[c]);
            g.strokePath(line2, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        r.removeFromRight(18.0f);
        const auto dot = juce::Rectangle<float>(r.getX(), r.getY() + 7.0f, 10.0f, 10.0f);
        g.setColour(on ? juce::Colour(0xff4be08c) : muted);
        g.fillEllipse(dot);
        g.setColour(text);
        g.setFont(font(17.0f, true));
        g.drawText(on ? tx("Filtre actif") : tx("Filtre arrêté"), r.removeFromTop(24.0f).withTrimmedLeft(20.0f), juce::Justification::centredLeft, true);
        r.removeFromTop(6.0f);
        g.setColour(muted);
        g.setFont(font(13.0f));
        g.drawFittedText(line, r.removeFromTop(36.0f).toNearestInt(), juce::Justification::topLeft, 2);
    }

    bool on = false;
    juce::String line;
    vv::Values values = vv::defaults();
    vv::Ramp ramp = vv::ramp(vv::defaults());
};

// ---------------------------------------------------------------- Sliders

struct Row : juce::Component
{
    Row(int i, std::function<void(int, float)> onChange) : id(i)
    {
        const auto& p = vv::params[(size_t) id];
        styleLabel(name, 13.5f, text.withAlpha(0.9f));
        name.setText(tx(p.label), juce::dontSendNotification);
        slider.setSliderStyle(juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 58, 26);
        slider.getProperties().set("id", id);
        slider.setRange(p.lo, p.hi, id == vv::gamma ? 0.01 : 1.0);
        slider.setDoubleClickReturnValue(true, p.def);
        slider.setValue(p.def, juce::dontSendNotification);
        if (id == vv::hue) slider.setTextValueSuffix(tx("°"));
        slider.setTooltip(tx("Double-clic : valeur neutre"));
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

    void paint(juce::Graphics& g) override
    {
        if (current != this) return;
        g.setColour(juce::Colours::white.withAlpha(0.07f));
        g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(0.0f, 1.0f), 12.0f);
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

    Section(const vv::Section& s, std::function<void(int, float)> onChange) : name(tx(s.title)), premiumOnly(vv::premiumParam(s.first)), folded(s.first >= vv::shadows)  // the first two open, the rest one click away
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
            addChildComponent(*rows.back());
            rows.back()->setVisible(!folded);
        }
    }

    int preferredHeight() const { return folded ? kHead : kHead + (int) rows.size() * kRow + 12; }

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
        title.setColour(juce::Label::textColourId, locked ? juce::Colour(0xffffd23f) : text);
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
    bool folded, locked = false;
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
    ~Editor() override { juce::Desktop::getInstance().removeGlobalMouseListener(&unpick); }

    explicit Editor(std::function<void(int, float)> onChange)
    {
        juce::Desktop::getInstance().addGlobalMouseListener(&unpick);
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
            y += c->preferredHeight() + 10;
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
        g.drawText(tx("Écrans filtrés"), 24, 18, getWidth() - 48, 22, juce::Justification::centredLeft);
        g.setColour(muted);
        g.setFont(font(12.5f));
        g.drawText(tx("Clique sur un écran pour ne filtrer que lui · Ctrl + clic pour en ajouter ou en retirer"), 24, 40, getWidth() - 48, 18,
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
            g.drawFittedText(tx("Avec un écran décoché, la saturation et la vibrance passent par ta carte NVIDIA ou AMD. "
                                "La teinte s'applique seulement quand tous les écrans sont filtrés."), foot, juce::Justification::topLeft, 3);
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
    explicit ProfileRow(const juce::String& name) : Pill(name, Look::chan) { momentary(*this); }
    std::function<void(bool menu)> onPick;
    juce::Image picture;  // the chosen scene through this profile
    bool locked = false;

    void paintButton(juce::Graphics& g, bool over, bool) override
    {
        const auto r = getLocalBounds().toFloat().reduced(1.0f);
        const bool on = getToggleState();
        if (on)
        {
            auto fill = gradientH(r);
            fill.multiplyOpacity(0.3f);
            g.setGradientFill(fill);
            g.fillRoundedRectangle(r, 12.0f);
            g.setGradientFill(gradientH(r));
            g.drawRoundedRectangle(r.reduced(0.5f), 12.0f, 1.4f);
        }
        else if (over)
        {
            g.setColour(juce::Colours::white.withAlpha(0.07f));
            g.fillRoundedRectangle(r, 12.0f);
        }
        const auto pic = r.withWidth(60.0f).reduced(5.0f, 5.0f);
        {
            juce::Path shape;
            shape.addRoundedRectangle(pic, 8.0f);
            juce::Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(shape);
            g.setOpacity(1.0f);
            g.drawImage(picture, pic, juce::RectanglePlacement::fillDestination);
        }
        auto t = r.withTrimmedLeft(66.0f).withTrimmedRight(8.0f);
        if (locked)
        {
            g.setColour(juce::Colour(0xffffd23f));
            g.setFont(font(10.0f, true));
            g.drawText("PREMIUM", t.removeFromRight(52.0f), juce::Justification::centredRight, false);
        }
        g.setColour(on || over ? ui::text : ui::text.withAlpha(0.8f));
        g.setFont(font(13.5f, on));
        g.drawText(getButtonText(), t, juce::Justification::centredLeft, true);
    }

    void clicked(const juce::ModifierKeys& m) override { if (onPick) onPick(m.isPopupMenu()); }
};

struct ProfilesPanel : Card
{
    ProfilesPanel()
    {
        styleLabel(title, 12.5f, text, true);
        title.setText("PROFILS", juce::dontSendNotification);
        addAndMakeVisible(title);
        momentary(add);
        add.setTooltip(tx("Nouveau profil, ou importer un profil"));
        addAndMakeVisible(add);
        list.setViewedComponent(&content, false);
        list.setScrollBarsShown(true, false);
        list.setScrollBarThickness(6);
        addAndMakeVisible(list);
        autoApply.setTooltip(tx("Lance VX Optic avec Windows et active le filtre tout de suite"));
        addAndMakeVisible(autoApply);
    }

    void setNames(const juce::StringArray& names, const juce::String& selected)
    {
        if (names == shown)
        {
            for (auto& row : rows) row->setToggleState(row->getButtonText() == selected, juce::dontSendNotification);
            return;
        }
        shown = names;
        rows.clear();
        for (auto& n : names)
        {
            rows.push_back(std::make_unique<ProfileRow>(n));
            auto& row = *rows.back();
            row.setToggleState(n == selected, juce::dontSendNotification);
            row.locked = !premium && vv::premiumPreset(n.toStdString());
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
        for (size_t i = 0; i < rows.size(); ++i) rows[i]->setBounds(0, (int) i * 48, w, 46);
        content.setSize(w, (int) rows.size() * 48);
    }

    juce::Label title;
    Pill add { "+" };
    juce::Viewport list;
    juce::Component content;
    std::vector<std::unique_ptr<ProfileRow>> rows;
    void setPremium(bool p)
    {
        premium = p;
        for (auto& row : rows) { row->locked = !premium && vv::premiumPreset(row->getButtonText().toStdString()); row->repaint(); }
    }

    bool premium = false;
    juce::StringArray shown;
    Switch autoApply { "Application automatique" };
    std::function<void(const juce::String&)> onSelect, onMenu;
};

// "Raccourcis" tab: the user gives each action a key of their own (Ctrl / Alt / Maj allowed); polled even in game
struct KeysPage : juce::Component
{
    KeysPage()
    {
        styleLabel(heading, 22.0f, text, true);
        heading.setText("Raccourcis", juce::dontSendNotification);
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

juce::String customName() { return tx("Personnalisé"); }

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
        if (tx(p.name) == name) return &p;
    return nullptr;
}
} // namespace

// ---------------------------------------------------------------- MainComponent

MainComponent::MainComponent()
    : display(juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("VisxeurVision").getChildFile("ramps.txt"))
{
    setOpaque(true);
    vv::lowFootprint();
    juce::LookAndFeel::setDefaultLookAndFeel(&ui::look());

    juce::PropertiesFile::Options opts;
    opts.applicationName = "VisxeurVision";
    opts.folderName = "VisxeurVision";
    opts.filenameSuffix = ".settings";
    opts.osxLibrarySubFolder = "Application Support";
    props = std::make_unique<juce::PropertiesFile>(opts);
    custom = fromVar(juce::JSON::parse(props->getValue("custom")));
    const auto saved = juce::JSON::parse(props->getValue("profiles"));  // kept alive: the object below belongs to it
    if (auto* list = saved.getArray())
        for (auto& p : *list)
            if (p["name"].toString().isNotEmpty()) user.push_back({ p["name"].toString(), fromVar(p["values"]) });
    monitorsOff.addLines(props->getValue("monitorsOff"));
    monitorsOff.removeEmptyStrings();
    selected = props->getValue("selected", customName());
    if (!names().contains(selected)) selected = customName();
    values = valuesOf(selected);
    logo = juce::ImageCache::getFromMemory(BinaryData::logo_png, BinaryData::logo_pngSize);

    ui::styleLabel(brand, 16.0f, ui::text, true);
    brand.setText("VX OPTIC", juce::dontSendNotification);
    brand.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(brand);
    ui::styleLabel(heading, 24.0f, ui::text, true);
    ui::styleLabel(sub, 13.0f, ui::muted);
    addAndMakeVisible(heading);
    addAndMakeVisible(sub);

    card = std::make_unique<ui::FilterCard>();
    addAndMakeVisible(*card);
    ui::momentary(screensBtn);
    screensBtn.setTooltip(tx("Choisir les écrans filtrés"));
    screensBtn.onClick = [this] { monitorMenu(); };
    addAndMakeVisible(screensBtn);
    ui::momentary(power);
    power.onClick = [this] { setActive(!display.isOn()); };
    addAndMakeVisible(power);
    minBtn.setTooltip(tx("Réduire"));
    minBtn.onClick = [this] { if (auto* w = getPeer()) w->setMinimised(true); };
    maxBtn.setTooltip("Agrandir");
    maxBtn.onClick = [this] { toggleMaximise(); };
    closeBtn.setTooltip("Fermer");
    closeBtn.setTooltip(tx("Fermer la fenêtre (le filtre reste actif près de l'horloge)"));
    closeBtn.onClick = [this] { hideToTray(); };
    for (auto* b : { &minBtn, &maxBtn, &closeBtn }) addAndMakeVisible(b);

    profiles = std::make_unique<ui::ProfilesPanel>();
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
    editorView.setViewedComponent(editor.get(), false);
    editorView.setScrollBarsShown(true, false);
    editorView.setScrollBarThickness(6);
    addAndMakeVisible(editorView);

    shots = std::make_unique<ui::Preview>();
    juce::StringArray files;
    files.addLines(props->getValue("shots"));
    for (auto& f : files)
        if (f.isNotEmpty()) shots->add(juce::File(f));
    shots->onChange = [this](bool filesChanged) { picturesStale = previewDirty = true; if (filesChanged) save(); };
    shots->onImport = [this] { importShots(); };
    addAndMakeVisible(*shots);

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

    vx::Account::installCrashHandler();
    account = std::make_unique<vx::Account>(*props);
    account->sendCrash("optic");
    account->onChange = [this] { applyAccount(); };
    account->onMessage = [this](const juce::String& m) { dialog("Compte Visxeur", m, { "OK" }); };
    ui::momentary(accountBtn);
    accountBtn.onClick = [this] { accountMenu(); };
    addAndMakeVisible(accountBtn);
    for (auto& c : editor->cards) c->onLocked = [this] { askPremium(tx("Les sections Visibilité, Tonalité et Balance des blancs sont réservées au Premium.")); };
    applyAccount();
    selectTab(0);

    // Leftover of the last in-app update (Windows lets a running exe be renamed, not deleted)
    const auto me = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
    me.getSiblingFile(me.getFileNameWithoutExtension() + ".old.exe").deleteFile();
    ui::startMenuEntry("VX Optic (Visxeur)");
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

    const auto savedGames = juce::JSON::parse(props->getValue("games"));  // kept alive: the object below belongs to it
    if (auto* o = savedGames.getDynamicObject())
        for (auto& p : o->getProperties()) games[p.name.toString()] = p.value.toString();
    struct Tray : juce::SystemTrayIconComponent
    {
        explicit Tray(MainComponent& m) : owner(m) {}
        void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) owner.trayMenu(); else owner.showWindow(); }
        MainComponent& owner;
    };
    tray = std::make_unique<Tray>(*this);
    tray->setIconImage(logo, logo);
    tray->setIconTooltip("VX Optic");
    startTimer(100);
}

MainComponent::~MainComponent()
{
    display.off();
    save();
    props->saveIfNeeded();
}

// ---------------------------------------------------------------- Profiles and values

juce::StringArray MainComponent::names() const
{
    juce::StringArray list { customName() };
    for (auto& p : vv::presets) list.add(tx(p.name));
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
    picturesStale = true;
    heading.setText(selected, juce::dontSendNotification);
    sub.setText(findPreset(selected) != nullptr ? tx("Profil intégré · un réglage modifié passe dans « Personnalisé »")
                : findUser(selected) != nullptr ? tx("Ton profil · les réglages sont enregistrés dedans")
                                                : tx("Tes réglages · enregistre-les comme profil avec +"),
                juce::dontSendNotification);
    if (effective() != values)
        sub.setText(tx("Certains réglages de ce profil sont Premium : ils ne s'appliquent pas avec un compte Basic"), juce::dontSendNotification);
    apply();
    save();
}

// A slider moved: built-in profiles never change, the edit goes to the user's profile or to "Personnalisé"
void MainComponent::changed(int id, float value)
{
    const float cap = colourCap();
    if ((id == vv::saturation || id == vv::vibrance) && value > cap && !account->premium())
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

// What reaches the screen: Basic accounts get the free part only; the built-in profiles (except Mode nuit) stay whole
vv::Values MainComponent::effective() const
{
    const bool freePreset = findPreset(selected) != nullptr && !vv::premiumPreset(selected.toStdString());
    return freePreset || (account != nullptr && account->premium()) ? values : vv::basic(values, colourCap());
}

// Saturation and vibrance limit of this account: 50 Basic, 62 Booster
float MainComponent::colourCap() const { return account != nullptr && account->booster() ? 62.0f : 50.0f; }

// A slider being dragged asks for this far more often than a screen can show it: 40 times a second is enough
void MainComponent::apply()
{
    if (!refresh.isTimerRunning()) refresh.startTimer(25);
}

void MainComponent::flush()
{
    refresh.stopTimer();
    if (display.isOn() && !display.apply(effective(), devices())) askUnlock();
    tellLinked();
    showPreview();
    save();
}

// Nothing is drawn while the window is in the tray: the timer catches up when it comes back
void MainComponent::showPreview()
{
    previewDirty = !isShowing();
    if (previewDirty) return;
    const auto v = effective();
    shots->show(v, display.isOn());
    card->set(display.isOn(), display.colourBy(), v);
    for (auto& row : profiles->rows)
        if (picturesStale || row->getToggleState())
        {
            row->picture = shots->swatch(row->getToggleState() ? values : valuesOf(row->getButtonText()));
            row->repaint();
        }
    picturesStale = false;
}

// Said once per launch: on some cards one ramp drives every screen, so a single screen can't be filtered alone
void MainComponent::tellLinked()
{
    if (!display.isOn() || !display.linked() || askedLinked) return;
    askedLinked = true;
    dialog(tx("Un seul écran : pas possible ici"),
           tx("Ta carte graphique applique le filtre à tous ses écrans en même temps, même ceux que tu as décochés. "
              "C'est son pilote qui fonctionne comme ça : VX Optic ne peut pas filtrer un seul écran sur ce PC."),
           { "OK" });
}

void MainComponent::setActive(bool on)
{
    if (on)
    {
        if (!display.apply(effective(), devices())) askUnlock();
        tellLinked();
        if (!askedHdr && vv::hdrOn(devices()))
        {
            askedHdr = true;
            dialog(tx("Le HDR est activé"),
                   tx("Avec le HDR de Windows, la luminosité, le contraste et les ombres de VX Optic peuvent ne pas s'appliquer. "
                      "Coupe « Utiliser HDR » dans les paramètres d'affichage pour que le filtre marche en jeu."),
                   { tx("Ouvrir les paramètres"), "Plus tard" },
                   [](int r, const juce::StringArray&) { if (r == 1) juce::URL("ms-settings:display").launchInDefaultBrowser(); });
        }
    }
    else
        display.off();
    const bool now = display.isOn();
    power.setButtonText(now ? tx("■  Arrêter") : tx("▶  Activer"));
    power.setToggleState(true, juce::dontSendNotification);
    previewDirty = true;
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
           { "Lever la limite", "Plus tard" },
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
            flush();
        },
        [this]
        {
            monitorsOff.clear();
            showScreens();
            flush();
        },
        [this] { return display.linked(); });
    juce::CallOutBox::launchAsynchronously(std::move(panel), screensBtn.getBounds(), this);
}

void MainComponent::addMenu()
{
    juce::PopupMenu m;
    m.addItem(1, tx("Nouveau profil avec les réglages actuels"));
    m.addItem(2, tx("Importer un profil…"));
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&profiles->add), [this](int r)
    {
        if (r == 2) { importProfile(); return; }
        if (r != 1) return;
        dialog("Nouveau profil", {}, { tx("Créer"), "Annuler" }, [this](int b, const juce::StringArray& v)
        {
            if (b != 1 || v.isEmpty() || v[0].isEmpty()) return;
            auto name = v[0].substring(0, 40);
            for (int k = 2; names().contains(name); ++k) name = v[0].substring(0, 40) + " " + juce::String(k);
            user.push_back({ name, values });
            select(name);
        }, { { "Nom", "" } });
    });
}

void MainComponent::profileMenu(const juce::String& name)
{
    juce::PopupMenu m;
    m.addItem(1, tx("Exporter…"));
    m.addItem(2, "Supprimer", findUser(name) != nullptr);
    m.addSeparator();
    juce::String linked;
    for (auto& [exe, p] : games)
        if (p == name) linked = exe;
    m.addItem(3, tx("Lier à un jeu…  (Premium)"));
    if (linked.isNotEmpty()) m.addItem(4, tx("Délier de ") + linked);
    m.showMenuAsync(juce::PopupMenu::Options(), [this, name, linked](int r)
    {
        if (r == 1) exportProfile(name);
        if (r == 3) linkGame(name);
        if (r == 4) { games.erase(linked); save(); }
        if (r != 2) return;
        dialog("Supprimer le profil ?", tx("« ") + name + tx(" » sera supprimé de cet ordinateur."), { "Supprimer", "Annuler" },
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
    chooser = std::make_unique<juce::FileChooser>("Exporter le profil",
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
        o->setProperty("reglages", toVar(valuesOf(name)));
        if (!file.replaceWithText(juce::JSON::toString(juce::var(o))))
            dialog("Export impossible", tx("Le fichier n'a pas pu être écrit à cet endroit."), { "OK" });
    });
}

void MainComponent::importProfile()
{
    chooser = std::make_unique<juce::FileChooser>("Importer un profil", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
                                                  "*.vxvision;*.json");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (file == juce::File()) return;
        const auto json = file.getSize() < 100000 ? juce::JSON::parse(file.loadFileAsString()) : juce::var();
        if (!json.hasProperty("reglages"))
        {
            dialog("Profil illisible", tx("Ce fichier n'est pas un profil VX Optic."), { "OK" });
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

void MainComponent::importShots()
{
    chooser = std::make_unique<juce::FileChooser>("Importer des captures", juce::File::getSpecialLocation(juce::File::userPicturesDirectory),
                                                  "*.png;*.jpg;*.jpeg");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                             | juce::FileBrowserComponent::canSelectMultipleItems,
                         [this](const juce::FileChooser& fc)
    {
        int bad = 0;
        for (auto& f : fc.getResults())
            if (!shots->files().contains(f.getFullPathName()) && !shots->add(f)) ++bad;
        if (bad > 0) dialog("Image illisible", juce::String(bad) + tx(" fichier(s) n'ont pas pu être ouverts (PNG ou JPG seulement)."), { "OK" });
        shots->pick((int) shots->shots.size() - 1);
        shots->onChange(true);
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
    props->setValue("shots", shots->files().joinIntoString("\n"));
    auto* g = new juce::DynamicObject();
    for (auto& [exe, p] : games) g->setProperty(exe, p);
    props->setValue("games", juce::JSON::toString(juce::var(g), true));
    auto* k = new juce::DynamicObject();
    for (auto& [id, key] : keysPage->keys) k->setProperty(id, key);
    props->setValue("hotkeys", juce::JSON::toString(juce::var(k), true));
}

void MainComponent::timerCallback()
{
    // Ten times a second only while there are hotkeys to watch, twice otherwise
    const int step = keysPage->keys.empty() ? 5 : 1;
    if (getTimerInterval() != step * 100)
    {
        ticks -= ticks % 5;
        gameTicks -= gameTicks % 5;
        startTimer(step * 100);
    }
    if (previewDirty && isShowing()) showPreview();
    ticks += step;
    if (ticks % 20 == 0 && display.isOn()) display.keep();
    // A game taking or leaving the screen can drop the filter without Windows saying so: put it back now, then twice
    // more, as the screen mode takes a few seconds to settle
    if (display.isOn())
    {
        if (ticks % 5 == 0)
            if (const auto now = vv::fullScreenGame(); now != game) { game = now; gameTicks = 0; }
        if (gameTicks == 0 || gameTicks == 20 || gameTicks == 50) { display.keep(true); previewDirty = true; }
        if (gameTicks < 1000) gameTicks += step;
    }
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
    for (juce::Component* c : { (juce::Component*) &heading, (juce::Component*) &sub, (juce::Component*) &editorView, (juce::Component*) shots.get(),
                                (juce::Component*) card.get(), (juce::Component*) &screensBtn })
        c->setVisible(index == 0);
    forumPage->setVisible(index == 1);
    if (index == 1) forumRefresh();
}

void MainComponent::applyAccount()
{
    const bool premium = account->premium();
    forumPage->setPremium(premium);
    accountBtn.setButtonText(account->busy() ? tx("Connexion…")
                             : !account->connected() ? juce::String("Se connecter")
                             : account->displayName() + (account->ceo() ? tx(" · CEO") : premium ? tx(" · Premium") : account->booster() ? tx(" · Booster") : tx(" · Basic")));
    accountBtn.setToggleState(premium || account->booster(), juce::dontSendNotification);
    accountBtn.setTint(account->booster() ? ui::violet : juce::Colours::transparentBlack);
    for (auto& c : editor->cards) c->setLocked(!premium);
    profiles->setPremium(premium);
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
        m.addSectionHeader(account->displayName() + (account->ceo() ? tx(" · CEO, accès complet") : account->premium() ? tx(" · Premium ✓") : account->booster() ? tx(" · Booster ✓") : tx(" · Basic")));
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
           why + tx("\n\nPremium : les sections Visibilité, Tonalité et Balance des blancs, la saturation et la vibrance au-delà de 50, les profils Mode nuit et Rust nuit, le profil automatique par jeu, et le forum (publier et installer des profils). Il s'obtient sur le Discord Visstick "
                    "(rôle Premium), avec ton Discord lié à ton compte Visxeur. C'est le même compte que Visxeur Audio.\n\nBooster : la saturation et la vibrance montent jusqu'à 62 (Basic : 50)."),
           { connected ? tx("Passer Premium") : tx("Se connecter"), "Plus tard" },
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
    account->call("/visxeur/api/forum?app=vision&" + forumPage->query(), {}, [self](int st, juce::var r)
    {
        if (self == nullptr) return;
        if (st != 200) { self->forumPage->setStatus(apiError(st, r)); return; }
        self->forumPage->setItems(r["configs"]);
        self->forumPage->setPremium(self->account->premium());
    });
}

void MainComponent::forumShare()
{
    if (!account->premium()) { askPremium(tx("Partager un profil sur le forum est réservé au Premium.")); return; }
    dialog(tx("Partager mon profil"),
           tx("Les réglages actuels (profil « ") + selected + tx(" ») partent sur le forum, visibles par tout le monde."),
           { "Publier", "Annuler" },
           [this](int r, const juce::StringArray& v)
           {
               if (r != 1) return;
               if (v[0].isEmpty()) { dialog("Forum", tx("Donne un titre à ton profil."), { "OK" }); return; }
               auto* o = new juce::DynamicObject();
               o->setProperty("type", "vision");
               o->setProperty("titre", v[0]);
               o->setProperty("reglages", toVar(values));
               juce::Component::SafePointer<MainComponent> self(this);
               account->call("/visxeur/api/forum", juce::var(o), [self](int st, juce::var res)
               {
                   if (self == nullptr) return;
                   self->dialog("Forum", st == 200 ? tx("Ton profil est en ligne dans le forum.") : apiError(st, res), { "OK" });
                   self->forumRefresh();
               });
           },
           { { "Titre", selected == customName() ? juce::String() : selected } });
}

// Installing adds the profile to the list on the left: nothing the user made is replaced
void MainComponent::forumInstall(int id, const juce::String& title)
{
    if (!account->premium()) { askPremium(tx("Installer les profils des autres est réservé au Premium.")); return; }
    juce::Component::SafePointer<MainComponent> self(this);
    account->call("/visxeur/api/forum/" + juce::String(id), {}, [self, title](int st, juce::var res)
    {
        if (self == nullptr) return;
        if (st != 200 || res["type"].toString() != "vision" || !res["reglages"].isObject())
        {
            self->dialog("Forum", st != 200 ? apiError(st, res) : tx("Ce n'est pas un profil VX Optic."), { "OK" });
            return;
        }
        const auto base = title.trim().substring(0, 40).isNotEmpty() ? title.trim().substring(0, 40) : juce::String("Forum");
        auto name = base;
        for (int k = 2; self->names().contains(name); ++k) name = base + " " + juce::String(k);
        self->user.push_back({ name, fromVar(res["reglages"]) });
        self->select(name);
        self->forumRefresh();
        self->dialog("Forum", tx("« ") + name + tx(" » est ajouté à tes profils, et sélectionné."), { "OK" });
    });
}

void MainComponent::forumDelete(int id, const juce::String& title)
{
    dialog(tx("Supprimer « ") + title + tx(" » ?"), tx("Il disparaît du forum pour tout le monde."), { "Supprimer", "Annuler" },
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
    if (aura.isNull() || aura.getWidth() != getWidth() || aura.getHeight() != getHeight())
    {
        aura = juce::Image(juce::Image::RGB, juce::jmax(1, getWidth()), juce::jmax(1, getHeight()), true);
        juce::Graphics a(aura);
        a.fillAll(ui::bg);
        const float w = (float) getWidth(), h = (float) getHeight();
        a.setGradientFill(juce::ColourGradient(ui::cyan.withAlpha(0.16f), w * 0.98f, h * 0.02f,
                                               juce::Colours::transparentBlack, w * 0.45f, h * 0.02f, true));
        a.fillAll();
        a.setGradientFill(juce::ColourGradient(ui::magenta.withAlpha(0.24f), w * 0.02f, h * 0.98f,
                                               juce::Colours::transparentBlack, w * 0.6f, h * 0.98f, true));
        a.fillAll();
        a.setGradientFill(juce::ColourGradient(juce::Colour(0xff5b4bff).withAlpha(0.22f), w * 0.4f, 0.0f,
                                               juce::Colours::transparentBlack, w * 0.9f, h * 0.5f, true));
        a.fillAll();
        a.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        a.drawImage(logo, { 20.0f, 13.0f, 32.0f, 32.0f }, juce::RectanglePlacement::centred);
    }
    g.drawImageAt(aura, 0, 0);
}

void MainComponent::resized()
{
    const int w = getWidth();
    brand.setBounds(60, 0, 140, kHeader);
    tabSettings.setBounds(196, 11, 100, 38);
    tabForum.setBounds(302, 11, 80, 38);
    tabKeys.setBounds(388, 11, 110, 38);
    closeBtn.setBounds(w - 46, 0, 46, 34);
    maxBtn.setBounds(w - 92, 0, 46, 34);
    minBtn.setBounds(w - 138, 0, 46, 34);
    accountBtn.setBounds(w - 138 - 16 - 190, 11, 190, 38);
    updateBtn.setBounds(accountBtn.getX() - 8 - 42, 11, 42, 38);

    auto body = getLocalBounds().withTrimmedTop(kHeader + 10).reduced(22, 0).withTrimmedBottom(20);
    auto side = body.removeFromLeft(236);
    power.setBounds(side.removeFromBottom(56));
    side.removeFromBottom(8);
    profiles->setBounds(side);
    body.removeFromLeft(16);
    forumPage->setBounds(body);
    keysPage->setBounds(body);
    editorView.setBounds(body.removeFromRight(366));
    body.removeFromRight(12);
    auto head = body.removeFromTop(58).withTrimmedLeft(2);
    screensBtn.setBounds(head.removeFromRight(130).withSizeKeepingCentre(130, 40));
    heading.setBounds(head.removeFromTop(32));
    sub.setBounds(head.removeFromTop(20));
    // The picture keeps its 16:9 when there is room, and never pushes the card below 116 px
    shots->setBounds(body.removeFromTop(juce::jmin(body.getWidth() * 9 / 16 + 82, body.getHeight() - 14 - 116)));
    body.removeFromTop(14);
    card->setBounds(body);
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
    maxBtn.setTooltip(maximised ? "Restaurer" : "Agrandir");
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
    updateBtn.setButtonText(tx("…"));
    juce::Component::SafePointer<MainComponent> self(this);
    juce::Thread::launch([self, manual]
    {
        // VX Optic releases are never "latest" (that one is Visxeur Audio's), so take the newest optic-v… in the list
        int st = 0;
        auto in = juce::URL("https://api.github.com/repos/visstickccb/graphify/releases?per_page=40")
                      .createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
                                             .withExtraHeaders("User-Agent: VXOptic\r\nAccept: application/vnd.github+json")
                                             .withConnectionTimeoutMs(10000)
                                             .withStatusCode(&st));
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
            else if (newer) ui::tellUpdate(m, m.tray.get(), *m.props, "VX Optic", m.updateVersion, [&m, url] { m.downloadUpdate(url, m.updateVersion); });
            else if (manual)
                m.dialog(tx("Mise à jour"), !reached ? tx("Impossible de joindre GitHub, vérifie ta connexion.")
                                                     : tx("Tu as déjà la dernière version (") + mine + ").", { "OK" });
        });
    });
}

void MainComponent::downloadUpdate(const juce::String& url, const juce::String& version)
{
    // Trust boundary: only this repository's release files
    if (!url.startsWith("https://github.com/visstickccb/graphify/releases/download/optic-v")) return;
    dialog(tx("Mise à jour ") + version,
           tx("VX Optic ") + version + tx(" va être téléchargé puis l'appli redémarre toute seule. Tes profils, tes réglages et ton compte sont gardés."),
           { tx("Mettre à jour"), "Plus tard" },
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
                                                                     .withExtraHeaders("User-Agent: VXOptic")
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
        tray->showInfoBubble("VX Optic", tx("Le filtre reste actif ici. Clic droit sur l'icône pour changer de profil ou quitter."));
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
    for (int i = 0; i < all.size(); ++i) list.addItem(100 + i, all[i], true, all[i] == selected);
    m.addItem(1, tx("Ouvrir VX Optic"));
    m.addSeparator();
    m.addItem(2, display.isOn() ? tx("Arrêter le filtre") : tx("Activer le filtre"));
    m.addSubMenu("Profil", list);
    m.addSeparator();
    m.addItem(3, "Quitter");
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
        dialog(tx("Jeu lié"), tx("Quand ") + exe + tx(" tourne, VX Optic passe sur « ") + profile
                                  + tx(" » et allume le filtre. À la fermeture du jeu, tout revient comme avant."), { "OK" });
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
    juce::StringArray ids { "toggle" }, labels { tx("Activer / arrêter le filtre") };
    for (auto& n : names()) { ids.add("p:" + n); labels.add(tx("Profil « ") + n + tx(" »")); }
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
