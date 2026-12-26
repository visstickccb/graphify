#pragma once
#include "Icons.h"
#include "Match.h"

// "Chercher" (Ctrl + K), the same in both apps: a page, a setting, a profile, a sound… by its name, from the keyboard
namespace ui
{
struct Found
{
    juce::String name, where;    // where: the page it is on, or what it does. Shown after the name
    juce::String words;          // what else a player may type for it
    juce::String icon;           // empty: a dot of that colour
    juce::Colour colour;
    std::function<void()> go;
};

inline std::string plain(const juce::String& s)  // small letters, no accents
{
    return s.toLowerCase().replaceCharacters(juce::String::fromUTF8("àâäéèêëîïôöùûüç’"), "aaaeeeeiioouuuc'").toStdString();
}

inline std::vector<std::string> wordsOf(const juce::String& s)
{
    std::vector<std::string> out(1);
    for (char c : plain(s)) if (std::isalnum((unsigned char) c) || (c & 0x80) != 0) out.back() += c; else if (!out.back().empty()) out.emplace_back();
    if (out.back().empty()) out.pop_back();
    return out;
}

struct Finder : juce::Component, private juce::KeyListener
{
    static constexpr int kW = 580, kTop = 64, kRow = 46, kRows = 8;

    Finder(juce::Component& host, std::vector<Found> found) : all(std::move(found))
    {
        for (auto& f : all) read.push_back({ wordsOf(f.name), wordsOf(f.where + " " + f.words) });
        box.setFont(font(18.0f));
        box.setIndents(0, 0);
        box.setJustification(juce::Justification::centredLeft);
        for (int id : { juce::TextEditor::backgroundColourId, juce::TextEditor::outlineColourId, juce::TextEditor::focusedOutlineColourId, juce::TextEditor::shadowColourId }) box.setColour(id, juce::Colours::transparentBlack);
        box.setColour(juce::TextEditor::textColourId, text);
        box.setColour(juce::TextEditor::highlightColourId, cyan.withAlpha(0.3f));
        box.setColour(juce::CaretComponent::caretColourId, cyan);
        box.onTextChange = [this] { look(); };
        box.addKeyListener(this);
        addAndMakeVisible(box);
        setWantsKeyboardFocus(true);
        look();
        host.addAndMakeVisible(this);
        setBounds(host.getLocalBounds());
        enterModalState(true, nullptr, true);  // deletes itself when it is left
        box.grabKeyboardFocus();
        if (!still) { in = 0.0f; move.start(); }
    }

    void parentSizeChanged() override { if (auto* p = getParentComponent()) setBounds(p->getLocalBounds()); }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colours::black.withAlpha(0.55f * in));
        g.beginTransparencyLayer(in);
        const auto r = panel().toFloat();
        g.setColour(raised);
        g.fillRoundedRectangle(r, corner(18.0f));
        g.setColour(code ? cyan.withAlpha(0.35f) : juce::Colours::white.withAlpha(0.08f));
        g.drawRoundedRectangle(r.reduced(0.5f), corner(18.0f), 1.0f);
        drawIcon(g, "search", r.withSize((float) kTop, (float) kTop).withSizeKeepingCentre(22.0f, 22.0f), cyan, 1.9f);
        g.setColour(juce::Colours::white.withAlpha(0.07f));
        g.fillRect(r.getX(), r.getY() + (float) kTop, r.getWidth(), 1.0f);
        if (box.isEmpty())  // the field's own hint goes away as soon as it can be typed in
        {
            g.setColour(muted);
            g.setFont(font(16.0f));
            g.drawText(tx("Que cherches-tu ? Une page, un réglage, une action…"), box.getBounds().withTrimmedLeft(4), juce::Justification::centredLeft, true);
        }
        if (seen.empty())
        {
            g.setColour(muted);
            g.setFont(font(14.0f));
            g.drawFittedText(tx("Rien à ce nom. Essaie un mot plus simple."), panel().withTrimmedTop(kTop).reduced(24, 0), juce::Justification::centredLeft, 2, 1.0f);
        }
        for (int i = 0; i < (int) seen.size(); ++i)
        {
            const auto& f = all[(size_t) seen[(size_t) i]];
            auto row = line(i).toFloat();
            if (i == at)
            {
                g.setColour(cyan.withAlpha(0.14f));
                g.fillRoundedRectangle(row, corner(11.0f));
            }
            row = row.reduced(14.0f, 0.0f);
            const auto mark = row.removeFromLeft(22.0f).withSizeKeepingCentre(20.0f, 20.0f);
            if (f.icon.isNotEmpty()) drawIcon(g, f.icon, mark, i == at ? cyan : muted, 1.7f);
            else { g.setColour(f.colour); g.fillEllipse(mark.reduced(4.0f)); }
            row.removeFromLeft(14.0f);
            const auto bold = font(15.0f, true);
            const float w = juce::jmin(row.getWidth() * 0.62f, juce::GlyphArrangement::getStringWidth(bold, f.name) + 2.0f);
            g.setColour(text);
            g.setFont(bold);
            g.drawText(f.name, row.removeFromLeft(w), juce::Justification::centredLeft, true);
            g.setColour(muted);
            g.setFont(font(13.0f));
            g.drawText(f.where, row.withTrimmedLeft(14.0f), juce::Justification::centredRight, true);
        }
        g.endTransparencyLayer();
    }

    void resized() override { box.setBounds(panel().withHeight(kTop).withTrimmedLeft(kTop).withTrimmedRight(20)); }
    void mouseMove(const juce::MouseEvent& e) override
    {
        const auto was = std::exchange(mouse, e.getScreenPosition());
        if (!was.has_value() || *was == e.getScreenPosition()) return;  // it was there before: the list came under it
        if (const int i = rowAt(e.getPosition()); i >= 0 && i != at) { at = i; repaint(); }
    }
    void mouseUp(const juce::MouseEvent& e) override
    {
        if (!panel().contains(e.getPosition())) leave();
        else if (const int i = rowAt(e.getPosition()); i >= 0) { at = i; choose(); }
    }
    bool keyPressed(const juce::KeyPress& k) override { return keyPressed(k, this); }

private:
    bool keyPressed(const juce::KeyPress& k, juce::Component*) override
    {
        const int n = (int) seen.size();
        if (k == juce::KeyPress::escapeKey) leave();
        else if (k == juce::KeyPress::returnKey) choose();
        else if (k == juce::KeyPress::downKey && n > 0) { at = (at + 1) % n; repaint(); }
        else if (k == juce::KeyPress::upKey && n > 0) { at = (at + n - 1) % n; repaint(); }
        else return false;
        return true;
    }

    void look()
    {
        const auto typed = wordsOf(box.getText());
        std::vector<std::pair<int, int>> good;  // how close, then its place in the list
        for (int i = 0; i < (int) all.size(); ++i)
            if (const int s = match(typed, read[(size_t) i].first, read[(size_t) i].second); s >= 0) good.push_back({ s, i });
        std::sort(good.begin(), good.end());
        seen.clear();
        for (auto& [s, i] : good) if ((int) seen.size() < kRows) seen.push_back(i);
        at = 0;
        repaint();
    }

    void choose()
    {
        if (seen.empty()) return;
        juce::MessageManager::callAsync([go = all[(size_t) seen[(size_t) at]].go, host = juce::Component::SafePointer<juce::Component>(getParentComponent())] { if (host != nullptr) go(); });  // once this is gone
        leave();
    }
    void leave() { box.removeKeyListener(this); exitModalState(0); }

    juce::Rectangle<int> panel() const
    {
        const int h = kTop + (seen.empty() ? 64 : (int) seen.size() * kRow + 18);
        return { (getWidth() - kW) / 2, juce::jmax(20, (getHeight() - kTop - kRows * kRow - 18) / 3), kW, h };
    }
    juce::Rectangle<int> line(int i) const { return panel().withTrimmedTop(kTop + 9 + i * kRow).withHeight(kRow).reduced(10, 1); }
    int rowAt(juce::Point<int> p) const { for (int i = 0; i < (int) seen.size(); ++i) if (line(i).contains(p)) return i; return -1; }

    std::vector<Found> all;
    std::vector<std::pair<std::vector<std::string>, std::vector<std::string>>> read;  // the words of each: its name's, the others
    std::vector<int> seen;
    int at = 0;
    std::optional<juce::Point<int>> mouse;
    juce::TextEditor box;
    float in = 1.0f;
    Motion move { *this, [this](float s) { in = juce::jmin(1.0f, in + s / 0.12f); repaint(); return in < 1.0f; } };
};
}
