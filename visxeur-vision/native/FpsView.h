#pragma once
#include "ClipEditor.h"
#include "FpsMeter.h"
#include "WeekPage.h"

namespace ui
{
// A game measured before its settings were changed (the first time), then after (the last time)
struct FpsPair { juce::String game; vv::Fps before, after; };

inline juce::String gainText(const vv::Gain& g) { return g.percent == 0 ? juce::String("=") : (g.percent > 0 ? "+" : "-") + juce::String(std::abs(g.percent)) + " %"; }

// The page and the picture to post draw the same thing, k times bigger. grow: 0..1, the curves run from left to right
inline void drawFps(juce::Graphics& g, juce::Rectangle<float> r, const FpsPair& p, float k, float grow, bool tall)
{
    const bool both = p.after.mean > 0;
    const auto gain = vv::gainOf(p.before, p.after);
    const auto was = muted.withAlpha(0.9f);
    auto line = [&](juce::Rectangle<float> box, const juce::String& s, float size, juce::Colour c, bool bold = false, juce::Justification j = juce::Justification::centredLeft)
    {
        g.setColour(c);
        g.setFont(font(size * k, bold));
        g.drawFittedText(s, box.toNearestInt(), j, 1, 0.7f);
    };
    line(r.removeFromTop(22.0f * k), p.game.toUpperCase(), 15.0f, muted, true);
    auto top = r.removeFromTop(66.0f * k);
    if (both) line(top, gainText(gain), 58.0f, gain.percent < 0 ? hot : text, true);
    else line(top, juce::String(p.before.mean) + " FPS", 58.0f, text, true);
    line(r.removeFromTop(24.0f * k), !both ? tx("« Avant » est gardé. Change tes réglages, puis refais le test au même endroit.")
                                     : gain.percent == 0 ? tx("Pareil : l'écart est trop petit pour compter.")
                                     : gain.percent < 0 ? tx("Moins bien cette fois. Refais le test au même endroit du jeu.")
                                     : gain.onLow ? tx("dans les moments les plus lents : ton écran est déjà au maximum (") + juce::String(p.before.hz) + " Hz)"
                                     : tx("d'images par seconde, mesuré pour de vrai"), 14.5f, muted);
    r.removeFromTop(16.0f * k);

    // Three figures, before then after
    auto facts = r.removeFromBottom((tall ? 216.0f : 74.0f) * k);
    r.removeFromBottom(18.0f * k);
    const std::tuple<juce::String, int, int, const char*> rows[] {
        { tx("FPS moyens"), p.before.mean, p.after.mean, "" }, { tx("1 % les plus lents"), p.before.low, p.after.low, "" }, { tx("Plus long gel"), p.before.freeze, p.after.freeze, " ms" } };
    const float w = (facts.getWidth() - 24.0f * k) / 3.0f, h = (facts.getHeight() - 24.0f * k) / 3.0f;
    for (auto& [name, a, b, unit] : rows)
    {
        auto box = tall ? facts.removeFromTop(h) : facts.removeFromLeft(w);
        if (tall) facts.removeFromTop(12.0f * k); else facts.removeFromLeft(12.0f * k);
        g.setColour(juce::Colours::white.withAlpha(0.045f));
        g.fillRoundedRectangle(box, 14.0f * k);
        box = box.reduced(16.0f * k, 11.0f * k);
        auto words = tall ? box.removeFromLeft(box.getWidth() * 0.45f) : box.removeFromTop(20.0f * k);
        line(words, name, tall ? 16.0f : 13.0f, muted);
        const auto j = tall ? juce::Justification::centredRight : juce::Justification::centredLeft;
        juce::AttributedString s;
        s.setJustification(j);
        if (both) s.append(juce::String(a) + juce::String::fromUTF8("  →  "), font(20.0f * k), muted);
        s.append(juce::String(both ? b : a) + unit, font((tall ? 27.0f : 23.0f) * k, true), text);
        s.draw(g, box);
    }

    // The two curves on one scale that starts at 0
    auto legend = r.removeFromTop(22.0f * k);
    for (int i = both ? 1 : 0; i >= 0; --i)
    {
        const juce::String name = i == 1 ? tx("Après") : tx("Avant");
        auto box = legend.removeFromRight(juce::GlyphArrangement::getStringWidth(font(13.0f * k, true), name) + 34.0f * k);
        g.setColour(i == 1 ? cyan : was);
        g.fillEllipse(box.removeFromLeft(26.0f * k).withSizeKeepingCentre(9.0f * k, 9.0f * k));
        line(box, name, 13.0f, text, true);
    }
    line(legend, tx("Images par seconde, pendant 20 secondes"), 13.0f, muted);
    r.removeFromTop(8.0f * k);
    int most = 30;
    for (auto* f : { &p.before, &p.after }) for (int v : f->curve) most = juce::jmax(most, v);
    most = (most / 30 + 1) * 30;
    auto plot = r.withTrimmedLeft(38.0f * k).reduced(0.0f, 6.0f * k);
    for (int i = 0; i <= 2; ++i)
    {
        const float y = plot.getBottom() - plot.getHeight() * (float) i / 2.0f;
        g.setColour(juce::Colours::white.withAlpha(0.07f));
        g.fillRect(plot.getX(), y, plot.getWidth(), juce::jmax(1.0f, k * 0.6f));
        line({ r.getX(), y - 9.0f * k, 32.0f * k, 18.0f * k }, juce::String(most * i / 2), 11.5f, muted, false, juce::Justification::centredRight);
    }
    const juce::Graphics::ScopedSaveState clip(g);
    g.reduceClipRegion(plot.withWidth(plot.getWidth() * grow).expanded(3.0f * k, 6.0f * k).toNearestInt());
    for (auto* f : { &p.before, &p.after })
    {
        if (f->curve.size() < 2) continue;
        juce::Path path;
        for (size_t i = 0; i < f->curve.size(); ++i)
        {
            const juce::Point<float> at { plot.getX() + plot.getWidth() * (float) i / (float) (f->curve.size() - 1), plot.getBottom() - plot.getHeight() * (float) f->curve[i] / (float) most };
            if (i == 0) path.startNewSubPath(at); else path.lineTo(at);
        }
        if (f == &p.after)
        {
            auto under = path;
            under.lineTo(plot.getBottomRight());
            under.lineTo(plot.getBottomLeft());
            under.closeSubPath();
            g.setGradientFill({ cyan.withAlpha(0.28f), 0.0f, plot.getY(), cyan.withAlpha(0.0f), 0.0f, plot.getBottom(), false });
            g.fillPath(under);
        }
        g.setColour(f == &p.after ? cyan : was);
        g.strokePath(path, juce::PathStrokeType(2.0f * k, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

// The same, as a vertical picture for a story or TikTok
inline juce::Image fpsPicture(const FpsPair& p)
{
    juce::Image out(juce::Image::RGB, 1080, 1920, true, juce::SoftwareImageType());
    juce::Graphics g(out);
    g.setGradientFill({ bg.interpolatedWith(cyan, 0.22f), 0.0f, 0.0f, bg, 0.0f, 1100.0f, false });
    g.fillAll();
    g.setColour(text);
    g.setFont(font(84.0f, true));
    g.drawText(tx("Mes FPS, prouvés"), 90, 200, 900, 100, juce::Justification::centredLeft, false);
    drawFps(g, { 90.0f, 360.0f, 900.0f, 1270.0f }, p, 1.9f, 1.0f, true);
    drawEye(g, { 90.0f, 1700.0f, 84.0f, 84.0f }, 0.7f, cyan);
    g.setColour(text);
    g.setFont(font(40.0f, true));
    g.drawText("VX OPTIC", 196, 1700, 500, 84, juce::Justification::centredLeft, false);
    return out;
}

// "Test FPS", in the Performance tab: laid over the PC's side
struct FpsView : juce::Component
{
    enum State { idle, waiting, counting };

    explicit FpsView(juce::PropertiesFile& p) : props(p)
    {
        setOpaque(true);
        const auto saved = juce::JSON::parse(props.getValue("fps"));  // kept alive: the list below belongs to it
        if (auto* a = saved.getArray())
            for (auto& v : *a) if (const FpsPair one { v["game"].toString(), read(v["before"]), read(v["after"]) }; one.before.mean > 0) tests.push_back(one);
        styleLabel(note, 13.0f, muted, false, juce::Justification::topLeft);
        note.setMinimumHorizontalScale(1.0f);
        for (auto* b : { &go, &post, &again, &pick }) { momentary(*b); addAndMakeVisible(*b); }
        go.setToggleState(true, juce::dontSendNotification);  // filled look
        go.onClick = [this] { if (onTest) onTest(); };
        post.onClick = [this] { if (onPost && !tests.empty()) onPost(fpsPicture(tests[(size_t) shown])); };
        again.onClick = [this] { if (!tests.empty()) tests.erase(tests.begin() + shown); shown = 0; save(); refresh(); };
        pick.onClick = [this] { otherGame(); };
        addAndMakeVisible(note);
        say(idle);
        refresh();
    }

    void say(State s, const juce::String& words = {})
    {
        go.setButtonText(s == idle ? tx("Lancer le test") : tx("Annuler le test"));
        note.setColour(juce::Label::textColourId, s == idle ? muted : text);
        note.setText(words.isNotEmpty() ? words
                     : s == waiting ? tx("Retourne dans ton jeu, en plein écran : la mesure part toute seule.")
                     : s == counting ? tx("Mesure en cours : joue normalement.")
                     : tx("On compte les images que ton écran affiche vraiment, sans rien mettre dans le jeu. Le maximum, c'est donc les Hz de ton écran."), juce::dontSendNotification);
    }

    // The first measure of a game stays its "before"; the answer is the line said over the game
    juce::String add(const juce::String& game, const vv::Fps& f)
    {
        const auto it = std::find_if(tests.begin(), tests.end(), [&](auto& t) { return t.game == game; });
        FpsPair p { game, f, {} };
        if (it != tests.end()) { p = *it; p.after = f; tests.erase(it); }
        tests.insert(tests.begin(), p);
        tests.resize(juce::jmin<size_t>(tests.size(), 12));
        shown = 0;
        save();
        refresh();
        return p.after.mean == 0 ? tx("Avant : ") + juce::String(f.mean) + " FPS"
                                 : tx("Après : ") + juce::String(f.mean) + juce::String::fromUTF8(" FPS  ·  ") + gainText(vv::gainOf(p.before, p.after));
    }

    void visibilityChanged() override { if (isVisible()) refresh(); }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(bg);
        paintCard(g, left.toFloat());
        paintCard(g, right.toFloat());
        auto r = left.toFloat().reduced(24.0f, 20.0f);
        g.setColour(text);
        g.setFont(font(19.0f, true));
        g.drawText(tx("Prouve ton gain"), r.removeFromTop(30.0f), juce::Justification::centredLeft, false);
        r.removeFromTop(12.0f);
        const juce::String steps[] { tx("Lance le test, retourne dans ton jeu et joue 20 secondes."), tx("Clique sur « Tout optimiser », ou mets le jeu en mode potato."), tx("Refais le test au même endroit du jeu.") };
        for (int i = 0; i < 3; ++i)
        {
            auto line = r.removeFromTop(48.0f);
            const auto disc = line.removeFromLeft(28.0f).withSizeKeepingCentre(28.0f, 28.0f);
            g.setColour(cyan.withAlpha(0.18f));
            g.fillEllipse(disc);
            g.setColour(text);
            g.setFont(font(14.0f, true));
            g.drawText(juce::String(i + 1), disc, juce::Justification::centred, false);
            g.setFont(font(14.0f));
            g.drawFittedText(steps[i], line.withTrimmedLeft(14.0f).toNearestInt(), juce::Justification::centredLeft, 2, 1.0f);
        }
        const auto box = right.toFloat().reduced(26.0f, 20.0f);
        if (!tests.empty()) { drawFps(g, box, tests[(size_t) shown], 1.0f, easeOut(grow), false); return; }
        drawIcon(g, "gauge", box.withSizeKeepingCentre(84.0f, 84.0f).translated(0.0f, -20.0f), muted.withAlpha(0.5f), 1.4f);
        g.setColour(muted);
        g.setFont(font(14.0f));
        g.drawText(tx("Ton avant / après s'affichera ici."), box.withSizeKeepingCentre(box.getWidth(), 24.0f).translated(0.0f, 44.0f), juce::Justification::centred, false);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        left = r.removeFromLeft(r.getWidth() * 36 / 100);
        right = r.withTrimmedLeft(16);
        auto a = left.reduced(24, 20).withTrimmedTop(200);
        go.setBounds(a.removeFromTop(46));
        note.setBounds(a.withTrimmedTop(10));
        auto row = right.reduced(20, 16).removeFromTop(38);
        for (auto* b : { &post, &again, &pick }) if (b->isVisible()) { b->setBounds(row.removeFromRight(b == &pick ? 130 : 150)); row.removeFromRight(8); }
    }

    std::function<void()> onTest;                       // start, or give up
    std::function<void(const juce::Image&)> onPost;
    std::vector<FpsPair> tests;                         // the last one measured first

private:
    void otherGame()
    {
        juce::PopupMenu m;
        for (int i = 0; i < (int) tests.size(); ++i) m.addItem(i + 1, tests[(size_t) i].game, true, i == shown);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(pick).withStandardItemHeight(32), [self = juce::Component::SafePointer<FpsView>(this)](int i)
        {
            if (self == nullptr || i == 0) return;
            self->shown = i - 1;
            self->refresh();
        });
    }

    void refresh()
    {
        const bool some = !tests.empty();
        post.setVisible(some && tests[(size_t) shown].after.mean > 0);
        again.setVisible(some);
        pick.setVisible(tests.size() > 1);
        resized();
        grow = still ? 1.0f : 0.0f;
        if (!still && isShowing()) move.start(); else grow = 1.0f;
        repaint();
    }

    static vv::Fps read(const juce::var& v)
    {
        vv::Fps f { (int) v["mean"], (int) v["low"], (int) v["freeze"], (int) v["hz"], {} };
        if (auto* a = v["curve"].getArray()) for (auto& x : *a) f.curve.push_back(juce::jmax(0, (int) x));
        return f;
    }
    void save()
    {
        auto one = [](const vv::Fps& f)
        {
            auto* o = new juce::DynamicObject();
            juce::Array<juce::var> curve;
            for (int v : f.curve) curve.add(v);
            for (auto& [name, v] : std::initializer_list<std::pair<const char*, juce::var>> { { "mean", f.mean }, { "low", f.low }, { "freeze", f.freeze }, { "hz", f.hz }, { "curve", curve } }) o->setProperty(name, v);
            return juce::var(o);
        };
        juce::Array<juce::var> all;
        for (auto& t : tests)
        {
            auto* o = new juce::DynamicObject();
            o->setProperty("game", t.game);
            o->setProperty("before", one(t.before));
            if (t.after.mean > 0) o->setProperty("after", one(t.after));
            all.add(juce::var(o));
        }
        props.setValue("fps", juce::JSON::toString(all, true));
        props.saveIfNeeded();
    }

    juce::PropertiesFile& props;
    int shown = 0;
    Pill go { "", Pill::Look::grad }, post { tx("Image à poster") }, again { tx("Recommencer") }, pick { tx("Autre jeu") };
    juce::Label note;
    juce::Rectangle<int> left, right;
    float grow = 1.0f;
    Motion move { *this, [this](float seconds) { grow = juce::jmin(1.0f, grow + seconds / 0.9f); repaint(right); return grow < 1.0f; } };
};
}
