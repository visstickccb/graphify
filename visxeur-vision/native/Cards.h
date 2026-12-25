#pragma once
#include "Icons.h"

namespace ui
{
// How the cards of a list look: the drawing of each one, its colour, and whether this account can use it
struct CardLook
{
    std::function<void(juce::Graphics&, const juce::String& name, juce::Rectangle<float> box, juce::Colour)> draw;
    std::function<juce::Colour(const juce::String& name)> colour;
    std::function<bool(const juce::String& name)> locked;
};

// Its drawing in its own colour. Click selects it, right-click opens its menu
struct ProfileRow : juce::Button
{
    ProfileRow(const juce::String& name, const CardLook& l) : juce::Button(name), look(l) {}
    const CardLook& look;
    std::function<void(bool menu)> onPick;
    bool locked = false;
    Feel feel { *this };
    void buttonStateChanged() override { feel.changed(); }

    void paintButton(juce::Graphics& g, bool, bool) override
    {
        g.addTransform(feel.press(0.05f));
        auto r = getLocalBounds().toFloat().reduced(1.0f);
        const float on = feel.on, over = feel.over * (1.0f - on), size = 30.0f * (1.0f + 0.16f * feel.over);
        const auto c = look.colour(getButtonText());
        g.setColour(cardTop.interpolatedWith(raised.brighter(0.05f), over).interpolatedWith(skin->accent != 0 ? cyan : c, on));
        g.fillRoundedRectangle(r, corner(16.0f));
        if (locked) drawIcon(g, "lock", { r.getRight() - 24.0f, r.getY() + 9.0f, 15.0f, 15.0f }, muted.interpolatedWith(dark, on), 1.4f);
        look.draw(g, getButtonText(), r.removeFromTop(58.0f).withTrimmedTop(14.0f).withSizeKeepingCentre(size, size).translated(0.0f, -2.0f * feel.over), c.interpolatedWith(dark, on));
        g.setColour(ui::text.withAlpha(0.85f).interpolatedWith(dark, on));
        g.setFont(font(12.0f, true));
        g.drawFittedText(tx(getButtonText()), r.reduced(6.0f, 0.0f).withTrimmedBottom(5.0f).toNearestInt(), juce::Justification::centred, 2, 1.0f);
    }

    void clicked(const juce::ModifierKeys& m) override { if (onPick) onPick(m.isPopupMenu()); }
};

struct ProfilesPanel : juce::Component
{
    static constexpr int kTile = 104, kGap = 8, kHeight = 100;

    ProfilesPanel(CardLook l, const juce::String& addHelp) : look(std::move(l))
    {
        add.setTooltip(addHelp);
        addAndMakeVisible(add);
        list.setViewedComponent(&content, false);
        list.setScrollBarsShown(false, true, false, true);
        list.setScrollBarThickness(6);
        addAndMakeVisible(list);
    }

    void setNames(const juce::StringArray& names, const juce::String& selected)
    {
        if (names != shown)
        {
            shown = names;
            rows.clear();
            for (auto& n : names)
            {
                rows.push_back(std::make_unique<ProfileRow>(n, look));
                auto& row = *rows.back();
                row.getProperties().set("chime", (int) rows.size() - 1);
                row.locked = look.locked(n);
                row.setTooltip(tx(n) + tx("  ·  clic droit : exporter, supprimer, lier à un jeu"));
                row.onPick = [this, n](bool menu) { if (menu) { if (onMenu) onMenu(n); } else if (onSelect) onSelect(n); };
                content.addAndMakeVisible(row);
            }
            resized();
        }
        for (auto& row : rows)
        {
            const bool on = row->getButtonText() == selected, fresh = on && !row->getToggleState();
            row->setToggleState(on, juce::dontSendNotification);
            if (fresh) bringIntoView(*row);
        }
    }

    void bringIntoView(const ProfileRow& row)
    {
        if (list.getWidth() > 0)  // 0: not laid out yet, resized() does it
            list.setViewPosition(juce::jlimit(juce::jmax(0, row.getRight() - list.getWidth()), juce::jmax(0, row.getX()), list.getViewPositionX()), 0);
    }

    // Tiles stretch to fill the row, and scroll sideways once they no longer fit
    void resized() override
    {
        auto r = getLocalBounds();
        add.setBounds(r.removeFromRight(56).withHeight(kHeight));
        r.removeFromRight(kGap);
        list.setBounds(r);
        const int n = juce::jmax(1, (int) rows.size()), w = juce::jlimit(kTile, 150, (r.getWidth() + kGap) / n - kGap);
        for (int i = 0; i < (int) rows.size(); ++i) rows[(size_t) i]->setBounds(i * (w + kGap), 0, w, kHeight);
        content.setSize(n * (w + kGap) - kGap, kHeight);
        for (auto& row : rows) if (row->getToggleState()) bringIntoView(*row);
    }

    void refresh() { for (auto& row : rows) { row->locked = look.locked(row->getButtonText()); row->repaint(); } }  // the account or a drawing changed

    struct AddButton : juce::Button
    {
        AddButton() : juce::Button("+") {}
        void paintButton(juce::Graphics& g, bool over, bool) override
        {
            const auto r = getLocalBounds().toFloat().reduced(1.0f);
            g.setColour(juce::Colours::white.withAlpha(over ? 0.1f : 0.05f));
            g.fillRoundedRectangle(r, corner(16.0f));
            drawIcon(g, "plus", r.withSizeKeepingCentre(24.0f, 24.0f), over ? ui::text : muted);
        }
    } add;
    const CardLook look;
    Scroller list;
    juce::Component content;
    std::vector<std::unique_ptr<ProfileRow>> rows;
    juce::StringArray shown;
    std::function<void(const juce::String&)> onSelect, onMenu;
};
// A shape to pick: its drawing over its name
struct Tile : juce::Button
{
    Tile(const juce::String& name, std::function<void(juce::Graphics&, juce::Rectangle<float>)> d) : juce::Button(name), draw(std::move(d)) { setTooltip(name); }
    void buttonStateChanged() override { feel.changed(); }
    void paintButton(juce::Graphics& g, bool, bool) override
    {
        auto r = getLocalBounds().toFloat().reduced(1.0f);
        const bool on = getToggleState();
        g.setColour(on ? cyan.withAlpha(0.16f) : juce::Colours::white.withAlpha(0.05f + 0.04f * feel.over));
        g.fillRoundedRectangle(r, corner(14.0f));
        if (on) { g.setColour(cyan); g.drawRoundedRectangle(r, corner(14.0f), 1.5f); }
        if (locked) drawIcon(g, "lock", { r.getRight() - 20.0f, r.getY() + 7.0f, 13.0f, 13.0f }, gradeFor(tier).colour.brighter(0.2f), 1.5f);
        g.setColour(on ? ui::text : muted);
        g.setFont(font(12.0f, true));
        if (r.getHeight() > 60.0f) g.drawText(getButtonText(), r.removeFromBottom(24.0f), juce::Justification::centredTop, false);  // the smallest window keeps the drawing alone
        draw(g, r);
    }
    const std::function<void(juce::Graphics&, juce::Rectangle<float>)> draw;
    bool locked = false;
    int tier = 2;  // who has the key
    Feel feel { *this };
};

// A colour to pick
struct Ink : juce::Button
{
    explicit Ink(juce::Colour c) : juce::Button(juce::String()), colour(c) {}
    void buttonStateChanged() override { feel.changed(); }
    void paintButton(juce::Graphics& g, bool, bool) override
    {
        const auto r = getLocalBounds().toFloat();
        g.setColour(colour);
        g.fillEllipse(r.withSizeKeepingCentre(20.0f + 2.0f * feel.over, 20.0f + 2.0f * feel.over));
        const bool on = getToggleState();
        g.setColour(on ? cyan : juce::Colours::white.withAlpha(0.18f));
        g.drawEllipse(r.withSizeKeepingCentre(on ? 27.0f : 21.0f, on ? 27.0f : 21.0f), on ? 2.0f : 1.0f);
    }
    const juce::Colour colour;
    Feel feel { *this };
};

// Along a line, from edge to edge
template <class T> void spread(std::vector<std::unique_ptr<T>>& list, juce::Rectangle<int> r, int size)
{
    for (int i = 0; i < (int) list.size(); ++i) list[(size_t) i]->setBounds(r.getX() + i * (r.getWidth() - size) / juce::jmax(1, (int) list.size() - 1), r.getY(), size, size);
}
}
