#pragma once
#include "Flags.h"
#include "Icons.h"
#include <random>

// Choosing the theme (Theme.h), and what "Terminal" moves: the rain of the left bar, the command line at the top, the start
namespace ui
{
// An icon of the window's header
struct HeadButton : juce::Button
{
    HeadButton(const juce::String& i, const juce::String& what) : juce::Button(what), icon(i) { setTooltip(what); }
    void buttonStateChanged() override { feel.changed(); }
    void paintButton(juce::Graphics& g, bool, bool) override
    {
        const auto r = getLocalBounds().toFloat().reduced(3.0f);
        if (ring < 1.0f)
        {
            g.setColour(cyan.withAlpha(0.8f * (1.0f - ring)));
            g.drawEllipse(r.withSizeKeepingCentre(20.0f, 20.0f).expanded(7.0f * ring), 1.6f);
        }
        g.addTransform(feel.press(0.08f));
        g.setColour(juce::Colours::white.withAlpha(0.07f * feel.over));
        g.fillRoundedRectangle(r, code ? 4.0f : 10.0f);
        drawIcon(g, icon, r.withSizeKeepingCentre(20.0f, 20.0f), muted.interpolatedWith(ui::text, juce::jmax(feel.over, 0.4f)));
    }
    void call() { if (!still) { ring = 0.0f; beat.start(); } }  // "look here", once

    const juce::String icon;
    float ring = 1.0f;
    Feel feel { *this };
    Motion beat { *this, [this](float s) { ring = juce::jmin(1.0f, ring + s / 0.9f); repaint(); return ring < 1.0f; } };
};

// Lines of the app itself, as a terminal would show them
inline const juce::StringArray& codeLines()
{
    static const juce::StringArray lines {
        "for (int i = 0; i < 256; ++i) ramp[i] = tone(v, i / 255.0f);", "x = clamp01((x - 0.5f) * exp2(contrast) + 0.5f);", "if (dark > 0.6f) vision.open(dark);",
        "const float lum = 0.2126f * r + 0.7152f * g + 0.0722f * b;", "display.apply(screen, matrix * strength);", "while (game.running()) keep(filter);",
        "x += shadows * x * (1 - x) * (1 - x);", "return pow(x, exp2(-midtones * 0.6f));", "auto seen = need(lightOf(screen));", "m[r][c] = lum[c] + (r == c ? s : 0);",
        "if (key == F9) wheel.show(mouse);", "clip.save(last(30), 60);", "struct Profile { Matrix colour; Ramp light; };", "assert(fps(after) >= fps(before));",
        "auto x = towards(target, 0.06f);", "// 0 fps perdu", "send(monitor, ramp, 3 * 256);", "crosshair.draw(centre, colour);" };
    return lines;
}

inline void drawCode(juce::Graphics& g, juce::Rectangle<int> area, float alpha)
{
    static std::map<int, juce::GlyphArrangement> made;  // laid out once: drawing them again costs next to nothing
    constexpr int kLine = 18;
    const auto seen = g.getClipBounds().getIntersection(area);
    g.setColour(cyan.withAlpha(alpha));
    for (int n = juce::jmax(0, (seen.getY() - area.getY()) / kLine); area.getY() + n * kLine < seen.getBottom(); ++n)
        for (int c = 0, x = area.getX() + (n * 53) % 140; x < seen.getRight(); ++c, x += 460)
        {
            const int which = (n * 7 + c * 5) % codeLines().size();
            auto& line = made[which];
            if (line.getNumGlyphs() == 0) line.addLineOfText(juce::Font(juce::FontOptions().withName("Consolas").withHeight(13.0f)), codeLines()[which], 0.0f, 0.0f);
            line.draw(g, juce::AffineTransform::translation((float) x, (float) (area.getY() + n * kLine + 13)));
        }
}

// Falling signs, behind the entries of the left bar. Only while the mouse is over the window: nothing is drawn behind a game, nor left alone
struct Rain : juce::Component, private juce::Timer
{
    static constexpr int kW = 12, kH = 15;
    Rain() { setInterceptsMouseClicks(false, false); }

    void play() { if (!still && !isTimerRunning()) startTimer(80); }

    void resized() override
    {
        drops.resize((size_t) juce::jmax(0, getWidth() / kW));
        for (auto& d : drops) again(d, true);
    }

    void paint(juce::Graphics& g) override
    {
        const auto clip = g.getClipBounds();
        for (size_t c = 0; c < drops.size(); ++c)
        {
            const int x = (int) c * kW;
            if (x > clip.getRight() || x + kW < clip.getX()) continue;
            const auto& d = drops[c];
            for (int k = 0; k < d.tail; ++k)
            {
                const int row = (int) d.head - k, y = row * kH;
                if (row < 0 || y > clip.getBottom() || y + kH < clip.getY()) continue;
                g.setColour(k == 0 ? ui::text.withAlpha(0.5f) : cyan.withAlpha(0.28f * (1.0f - (float) k / (float) d.tail)));
                glyph((int) (((juce::uint32) (row * 7 + (int) c * 13 + d.sort) * 2654435761u) >> 27)).draw(g, juce::AffineTransform::translation((float) x + 2.0f, (float) (y + 12)));
            }
        }
    }

private:
    static constexpr int kSigns = 32;
    struct Drop { float head = 0, speed = 0; int tail = 0, sort = 0; };

    static juce::GlyphArrangement& glyph(int i)
    {
        static std::array<juce::GlyphArrangement, kSigns> made;
        auto& a = made[(size_t) i];
        if (a.getNumGlyphs() == 0) a.addLineOfText(juce::Font(juce::FontOptions().withName("Consolas").withHeight(14.0f)), juce::String("01VX{}<>=;+-*/0123456789ABCDEF#$%&").substring(i, i + 1), 0.0f, 0.0f);
        return a;
    }

    void again(Drop& d, bool anywhere)
    {
        const auto any = [this](int n) { return dice.nextInt(n); };
        d = { (float) (anywhere ? any(juce::jmax(1, getHeight() / kH)) : -any(12)), 5.0f + (float) any(9), 7 + any(12), any(1000) };
    }

    void timerCallback() override
    {
        if (!isShowing()) { stopTimer(); return; }
        if (!juce::Process::isForegroundProcess() || !getTopLevelComponent()->isMouseOver(true)) return;
        for (size_t c = 0; c < drops.size(); ++c)
        {
            auto& d = drops[c];
            const int was = (int) d.head;
            d.head += d.speed * 0.08f;
            if ((int) d.head == was) continue;
            repaint((int) c * kW, (was - d.tail) * kH, kW, (d.tail + 2) * kH);
            if (((int) d.head - d.tail) * kH > getHeight()) again(d, false);
        }
    }

    std::vector<Drop> drops;
    juce::Random dice;
};

// The command line at the top: what was just done, typed as a command
struct Prompt : juce::Component, private juce::Timer
{
    explicit Prompt(juce::String place) : root(std::move(place)) { setInterceptsMouseClicks(false, false); }

    void say(const juce::String& command)
    {
        if (command == said) return;
        said = command;
        typed = still ? (float) said.length() : 0.0f;
        if (!still) typing.start();
        play();
        repaint();
    }
    void play() { if (!still && !isTimerRunning()) startTimer(530); }

    void paint(juce::Graphics& g) override
    {
        const auto f = font(15.0f, true);
        auto r = getLocalBounds().toFloat();
        const auto part = [&](const juce::String& t, juce::Colour c)
        {
            g.setColour(c);
            g.setFont(f);
            g.drawText(t, r, juce::Justification::centredLeft, false);
            r.removeFromLeft(juce::GlyphArrangement::getStringWidth(f, t));
        };
        part(root + "> ", muted);
        part(said.substring(0, (int) typed), ui::text);
        if (lit) { g.setColour(cyan); g.fillRect(r.withWidth(8.0f).withSizeKeepingCentre(8.0f, 16.0f).translated(2.0f, 0.0f)); }
    }

private:
    void timerCallback() override
    {
        if (!isShowing()) { stopTimer(); lit = true; return; }
        const bool now = !lit || typing.running() || !juce::Process::isForegroundProcess();
        if (std::exchange(lit, now) != now) repaint();
    }
    const juce::String root;
    juce::String said;
    float typed = 0.0f;
    bool lit = true;
    Motion typing { *this, [this](float s)
    {
        const int was = (int) typed;
        typed = juce::jmin((float) said.length(), typed + s * 42.0f);
        if ((int) typed != was) repaint();
        return typed < (float) said.length();
    } };
};

// The start of "Terminal": what the app found on this PC, line after line, then the window. A click or a key goes straight to it
struct Boot : juce::Component
{
    using Lines = std::vector<std::pair<juce::String, juce::String>>;  // what, how it is
    Boot(juce::String t, Lines l) : title(std::move(t)), lines(std::move(l)) { setOpaque(true); }

    void play() { move.start(); }
    void mouseDown(const juce::MouseEvent&) override { spent = juce::jmax(spent, whole()); }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(bg);
        drawCode(g, getLocalBounds(), 0.16f);
        const float k = scale();
        auto r = box();
        g.setColour(bg);
        g.fillRect(r);
        g.setColour(cyan.withAlpha(0.5f));
        g.drawRect(r, 1.0f);
        r.reduce(26.0f, 20.0f);
        g.setColour(cyan);
        g.setFont(font(26.0f, true));
        g.drawText(title, r.removeFromTop(48.0f * k), juce::Justification::centredLeft, false);
        const auto f = font(16.0f), strong = font(16.0f, true);
        const float dot = juce::GlyphArrangement::getStringWidth(f, ".");
        for (size_t i = 0; i < lines.size(); ++i)
        {
            const float t = (spent - kLine * (float) i) / kLine;
            if (t <= 0.0f) break;
            auto row = r.removeFromTop(30.0f * k);
            const auto said = "> " + lines[i].first + " ";
            const float from = juce::GlyphArrangement::getStringWidth(f, said), to = row.getWidth() - juce::GlyphArrangement::getStringWidth(strong, lines[i].second) - 8.0f;
            g.setColour(ui::text);
            g.setFont(f);
            g.drawText(said, row, juce::Justification::centredLeft, false);
            g.setColour(muted.withAlpha(0.6f));
            g.drawText(juce::String::repeatedString(".", (int) (juce::jmax(0.0f, to - from) / dot * juce::jmin(1.0f, t))), row.withTrimmedLeft(from), juce::Justification::centredLeft, false);
            if (t < 1.0f) continue;
            g.setColour(cyan);
            g.setFont(strong);
            g.drawText(lines[i].second, row, juce::Justification::centredRight, false);
        }
    }

private:
    static constexpr float kLine = 0.11f, kRead = 0.45f, kOut = 0.25f;
    float scale() const { return juce::jmin(1.0f, (float) getHeight() / 760.0f); }
    juce::Rectangle<float> box() const { return getLocalBounds().toFloat().withSizeKeepingCentre(juce::jmin(692.0f, (float) getWidth() - 40.0f), ((float) lines.size() * 30.0f + 78.0f) * scale() + 40.0f); }
    float whole() const { return kLine * (float) lines.size() + kRead; }
    const juce::String title;
    const Lines lines;
    float spent = 0.0f;
    Motion move { *this, [this](float s)
    {
        spent += s;
        const float out = (spent - whole()) / kOut;
        if (out >= 1.0f) { setVisible(false); return false; }
        if (out > 0.0f) { if (isOpaque()) setOpaque(false); setAlpha(1.0f - out); }
        else repaint(box().getSmallestIntegerContainer());  // the code behind stays
        return true;
    } };
};
inline bool booted = false;  // once per start, and when the theme is chosen

// ---------------------------------------------------------------- Choosing

// A small window wearing a theme
inline void drawSkin(juce::Graphics& g, juce::Rectangle<float> r, const Skin& its)
{
    using C = juce::Colour;
    const auto first = C(its.accent != 0 ? its.accent : (juce::uint32) VX_ACCENT), second = C(its.accent != 0 ? its.second : (juce::uint32) VX_ACCENT);
    const float round = its.code ? 4.0f : 10.0f;
    g.setColour(C(its.bg));
    g.fillRoundedRectangle(r, round);
    {
        juce::Graphics::ScopedSaveState s(g);
        juce::Path shape;
        shape.addRoundedRectangle(r, round);
        g.reduceClipRegion(shape);
        auto in = r;
        const auto bar = in.removeFromLeft(20.0f);
        g.setColour(C(its.card));
        g.fillRect(bar);
        for (int i = 0; i < 4; ++i)
        {
            g.setColour(i == 0 ? first : C(its.muted).withAlpha(0.5f));
            g.fillEllipse(juce::Rectangle<float>(7.0f, 7.0f).withCentre({ bar.getCentreX(), bar.getY() + 14.0f + 15.0f * (float) i }));
        }
        in.reduce(9.0f, 9.0f);
        if (its.code)
        {
            g.setFont(juce::Font(juce::FontOptions().withName("Consolas").withHeight(10.0f)));
            const char* said[] { "> vx --filtre on", "screen[0] = ramp;", "x = clamp01(x);", "while (game)", "  keep(filter);", "> _" };
            for (int i = 0; i < 6; ++i)
            {
                g.setColour(first.withAlpha(i == 0 || i == 5 ? 1.0f : 0.55f));
                g.drawText(said[i], in.removeFromTop(11.0f), juce::Justification::centredLeft, false);
            }
        }
        else
        {
            auto top = in.removeFromTop(13.0f);
            g.setGradientFill(juce::ColourGradient(second, top.getRight() - 34.0f, 0, first, top.getRight(), 0, false));
            g.fillRoundedRectangle(top.removeFromRight(34.0f), 5.0f);
            g.setColour(C(its.text));
            g.fillRoundedRectangle(top.withWidth(40.0f).withSizeKeepingCentre(40.0f, 5.0f), 2.5f);
            in.removeFromTop(7.0f);
            g.setColour(C(its.card));
            g.fillRoundedRectangle(in, 6.0f);
            in.reduce(8.0f, 9.0f);
            for (float w : { 0.8f, 0.55f })
            {
                const auto line = in.removeFromTop(5.0f);
                g.setColour(C(its.muted).withAlpha(0.35f));
                g.fillRoundedRectangle(line, 2.5f);
                g.setColour(first);
                g.fillRoundedRectangle(line.withWidth(line.getWidth() * w), 2.5f);
                in.removeFromTop(8.0f);
            }
        }
    }
}

// A theme to pick
struct SkinCard : juce::Button
{
    explicit SkinCard(const Skin& s) : juce::Button(tx(s.name)), its(s) {}
    void buttonStateChanged() override { feel.changed(); }
    void paintButton(juce::Graphics& g, bool, bool) override
    {
        const bool used = skin == &its;
        g.addTransform(feel.press());
        auto r = getLocalBounds().toFloat().reduced(3.0f);
        const auto label = r.removeFromBottom(28.0f);
        const float round = its.code ? 4.0f : 10.0f;
        drawSkin(g, r, its);
        g.setColour(used ? cyan : juce::Colours::white.withAlpha(0.12f + 0.3f * feel.over));
        g.drawRoundedRectangle(r, round, used ? 2.0f : 1.0f);
        g.setColour(used ? ui::text : muted.interpolatedWith(ui::text, feel.over));
        g.setFont(font(13.5f, true));
        if (its.tier == 0) { g.drawText(getButtonText(), label, juce::Justification::centred, false); return; }
        // Kept for a grade: in its colour, with a padlock for the others
        const auto grade = gradeFor(its.tier);
        const float w = juce::GlyphArrangement::getStringWidth(font(13.5f, true), getButtonText());
        auto line = label.withSizeKeepingCentre(w + 22.0f, label.getHeight());
        drawIcon(g, locked ? "lock" : "check", line.removeFromLeft(15.0f).withSizeKeepingCentre(15.0f, 15.0f), grade.colour, 1.8f);
        g.setColour(grade.colour);
        g.drawText(getButtonText(), line, juce::Justification::centredRight, false);
    }
    const Skin& its;
    bool locked = false;
    Feel feel { *this };
};

struct SkinPicker : juce::Component
{
    // opens: does this account get that tier? ask: tells it how to
    SkinPicker(const std::function<bool(int tier)>& opens, std::function<void(const Skin&)> ask, std::function<void()> worn)
    {
        styleLabel(title, 16.0f, ui::text, true);
        title.setText(tx("Ton thème"), juce::dontSendNotification);
        addAndMakeVisible(title);
        for (auto& s : skins)
        {
            auto& c = *cards.emplace_back(std::make_unique<SkinCard>(s));
            c.locked = !opens(s.tier);
            c.onClick = [this, &s, worn, ask, locked = c.locked]
            {
                if (auto* box = findParentComponentOfClass<juce::CallOutBox>()) box->dismiss();
                if (skin == &s) return;
                if (locked) return ask(s);
                pickSkin(s);
                booted = false;
                worn();
            };
            addAndMakeVisible(c);
        }
        setSize(kCols * kW + 24, 34 + ((int) cards.size() + kCols - 1) / kCols * kH + 14);
    }
    void resized() override
    {
        title.setBounds(14, 6, 300, 26);
        for (int i = 0; i < (int) cards.size(); ++i) cards[(size_t) i]->setBounds(12 + i % kCols * kW, 36 + i / kCols * kH, kW, kH);
    }
    static constexpr int kW = 148, kH = 120, kCols = 4;
    juce::Label title;
    std::vector<std::unique_ptr<SkinCard>> cards;
};

// A page in plain words: what it is for, how to use it in three steps, and one good thing to know
struct Explained { int tab; const char* title; const char* what; std::array<const char*, 3> steps; const char* good; };
template <size_t N> const Explained& explainedIn(const Explained (&all)[N], int tab)
{
    for (auto& e : all) if (e.tab == tab) return e;
    return all[0];
}

// The card under the "?"
struct ExplainPanel : juce::Component
{
    static constexpr int kW = 372, kPad = 20;
    explicit ExplainPanel(const Explained& page) : it(page)
    {
        lay(what, tx(it.what), 14.0f, ui::text, kW - 2 * kPad);
        for (size_t i = 0; i < 3; ++i) lay(steps[i], tx(it.steps[i]), 13.5f, ui::text, kW - 2 * kPad - 38);
        lay(good, tx(it.good), 13.0f, muted, kW - 2 * kPad - 28);
        float h = 50.0f + what.getHeight() + 14.0f;
        for (auto& s : steps) h += juce::jmax(28.0f, s.getHeight()) + 10.0f;
        setSize(kW, juce::roundToInt(h + 8.0f + good.getHeight() + 34.0f));
        if (!still) { seen = 0.0f; move.start(); }
    }

    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced((float) kPad, 0.0f);
        r.removeFromTop(14.0f);
        g.setColour(ui::text);
        g.setFont(font(18.0f, true));
        g.drawText(tx(it.title), r.removeFromTop(30.0f), juce::Justification::centredLeft, false);
        r.removeFromTop(6.0f);
        what.draw(g, r.removeFromTop(what.getHeight() + 14.0f));
        for (size_t i = 0; i < 3; ++i)
        {
            const float in = juce::jlimit(0.0f, 1.0f, seen * 4.0f - (float) i);  // one after the other
            auto row = r.removeFromTop(juce::jmax(28.0f, steps[i].getHeight()) + 10.0f).translated(12.0f * (1.0f - in), 0.0f);
            if (in <= 0.0f) continue;
            g.saveState();
            g.beginTransparencyLayer(in);
            const auto dot = row.removeFromLeft(38.0f).withSize(26.0f, 26.0f).translated(0.0f, 1.0f);
            g.setColour(cyan);
            if (code) g.fillRoundedRectangle(dot, 3.0f); else g.fillEllipse(dot);
            g.setColour(dark);
            g.setFont(font(14.0f, true));
            g.drawText(juce::String(i + 1), dot, juce::Justification::centred, false);
            steps[i].draw(g, row.withTrimmedTop(juce::jmax(0.0f, (28.0f - steps[i].getHeight()) * 0.5f)));
            g.endTransparencyLayer();
            g.restoreState();
        }
        r.removeFromTop(2.0f);
        const auto box = r.removeFromTop(good.getHeight() + 18.0f).expanded(6.0f, 0.0f);
        g.setColour(cyan.withAlpha(0.10f));
        g.fillRoundedRectangle(box, code ? 3.0f : 10.0f);
        g.setColour(cyan);
        g.fillEllipse(juce::Rectangle<float>(7.0f, 7.0f).withCentre({ box.getX() + 16.0f, box.getY() + 18.0f }));
        good.draw(g, box.withTrimmedLeft(30.0f).withTrimmedTop(9.0f));
    }

private:
    static void lay(juce::TextLayout& t, const juce::String& said, float size, juce::Colour c, int w)
    {
        juce::AttributedString a;
        a.setWordWrap(juce::AttributedString::byWord);
        a.append(said, font(size), c);
        t.createLayout(a, (float) w);
    }
    const Explained& it;
    juce::TextLayout what, good;
    std::array<juce::TextLayout, 3> steps;
    float seen = 1.0f;
    Motion move { *this, [this](float s) { seen = juce::jmin(1.0f, seen + s / 0.6f); repaint(); return seen < 1.0f; } };
};
}
