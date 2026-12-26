#pragma once
#include "Checkup.h"
#include "Screens.h"
#include "WeekPage.h"

namespace ui
{
// A screen left at 60 Hz while it can do more is the most common loss of all
struct SlowScreen { juce::String device, number; vv::Mode now, best; };
inline SlowScreen slowScreen()
{
    for (auto& m : sortedMonitors())
    {
        const auto now = vv::currentMode(m.device);
        if (!(now == vv::normalMode(m.device))) continue;
        for (auto& o : vv::usable(vv::modes(m.device)))
            if (o.w == now.w && o.h == now.h && o.hz > now.hz + 1) return { m.device, screenNumber(m), now, o };
    }
    return {};
}

// What is said of one check. fix: what its button does, "" without one
struct CheckLine { vv::Checked is; juce::String title, detail, fix; };
inline CheckLine lineOf(const vv::Checked& c, const vv::PcFacts& p)
{
    using C = vv::Check;
    const bool wrong = c.lost > 0;
    const auto n = [](double v) { return juce::String(juce::roundToInt(v)); };
    const auto runs = p.sticks.empty() ? juce::String() : juce::String(p.sticks[0].runs), rated = p.sticks.empty() ? juce::String() : juce::String(p.sticks[0].rated);
    const auto card = juce::String::fromUTF8(p.card.c_str());
    CheckLine l { c, {}, {}, {} };
    auto say = [&](const juce::String& bad, const juce::String& why, const juce::String& good, const juce::String& fix = {}) { l.title = wrong ? bad : good; if (wrong) { l.detail = why; l.fix = fix; } };
    switch (c.what)
    {
        case C::port: say(tx("Ton écran est branché sur la carte mère"), tx("Tes jeux passent par la petite puce vidéo. PC éteint, branche l'écran plus bas, sur ta ") + card + ".", tx("Écran sur la bonne carte")); break;
        case C::screen: say(tx("Ton écran tourne à ") + juce::String(p.hz) + tx(" Hz au lieu de ") + juce::String(p.bestHz), tx("Il peut afficher plus d'images. C'est gratuit, et ça se voit tout de suite."),
                            tx("Écran à fond : ") + juce::String(p.hz) + " Hz", tx("Passer à ") + juce::String(p.bestHz) + " Hz"); break;
        case C::ram: say(juce::String(p.ramGb) + tx(" Go de mémoire, c'est juste"), tx("Les jeux récents en demandent 16."), juce::String(p.ramGb) + tx(" Go de mémoire")); break;
        case C::stick: say(tx("Une seule barrette de mémoire"), tx("Avec deux barrettes pareilles, la mémoire va deux fois plus vite, et beaucoup de jeux aussi en profitent."), juce::String((int) p.sticks.size()) + tx(" barrettes de mémoire")); break;
        case C::speed: say(tx("Ta mémoire tourne à ") + runs + tx(" au lieu de ") + rated, tx("Dans le BIOS, active XMP (Intel) ou EXPO / DOCP (AMD)."), tx("Mémoire à pleine vitesse : ") + runs); break;
        case C::baseSpeed: say(tx("Ta mémoire est à sa vitesse de base : ") + runs, tx("Si tes barrettes sont vendues pour plus, active XMP, EXPO ou DOCP dans le BIOS."), {}); break;
        case C::battery: say(tx("Tu joues sur batterie"), tx("Branche le chargeur : sur batterie, la carte graphique est bridée."), tx("Chargeur branché")); break;
        case C::disk: say(tx("Il reste ") + n(p.freeGb) + tx(" Go sur le disque de Windows"), tx("Un disque plein ralentit Windows et fait saccader les jeux."), n(p.freeGb) + tx(" Go libres"), tx("Faire de la place")); break;
        case C::hdd: say(tx("Windows est sur un disque dur"), tx("Un SSD change tout : le démarrage, les chargements, les textures qui arrivent tard."), tx("Windows sur un SSD")); break;
        case C::windows: say(juce::String(p.windowsOff) + (p.windowsOff > 1 ? tx(" réglages de Windows à activer") : tx(" réglage de Windows à activer")), tx("Un clic, et tout se remet comme avant quand tu veux."),
                             tx("Windows réglé pour jouer"), tx("Tout optimiser")); break;
        case C::full: say(tx("Mémoire presque pleine : ") + juce::String(p.ramUsed) + " %", tx("Ferme ton navigateur et ce que tu n'utilises pas avant de jouer."), tx("Mémoire libre : ") + juce::String(100 - p.ramUsed) + " %"); break;
        case C::driver: say(tx("Pilote de la carte vieux de ") + juce::String(p.driverDays / 30) + tx(" mois"), tx("Les nouveaux jeux tournent mieux avec un pilote récent."), tx("Pilote récent"), tx("Le mettre à jour")); break;
        case C::restart: say(tx("PC allumé depuis ") + juce::String(p.upDays) + tx(" jours"), tx("Clique sur « Redémarrer », pas « Arrêter » : là, Windows repart vraiment à zéro."), tx("PC redémarré il y a peu")); break;
    }
    return l;
}

inline juce::Colour scoreColour(float score) { return score >= 80.0f ? juce::Colour(0xff5ee6a8) : score >= 55.0f ? juce::Colour(0xffffc857) : hot; }
inline juce::String scoreWords(int score) { return score >= 95 ? tx("Rien à redire") : score >= 80 ? tx("Presque parfait") : score >= 55 ? tx("Il peut faire mieux") : tx("PC bridé"); }

// The dial, for the page and the picture to post
inline void drawScore(juce::Graphics& g, juce::Rectangle<float> box, float score)
{
    const float d = juce::jmin(box.getWidth(), box.getHeight()), thick = d * 0.075f, from = juce::MathConstants<float>::pi * 1.25f, whole = juce::MathConstants<float>::pi * 1.5f;
    const auto c = box.getCentre();
    const float radius = (d - thick) * 0.5f;
    const juce::PathStrokeType pen(thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    juce::Path all, part;
    all.addCentredArc(c.x, c.y, radius, radius, 0.0f, from, from + whole, true);
    part.addCentredArc(c.x, c.y, radius, radius, 0.0f, from, from + whole * juce::jlimit(0.001f, 1.0f, score / 100.0f), true);
    g.setColour(juce::Colours::white.withAlpha(0.08f));
    g.strokePath(all, pen);
    g.setColour(scoreColour(score));
    g.strokePath(part, pen);
    g.setColour(text);
    g.setFont(font(d * 0.34f, true));
    g.drawText(juce::String(juce::roundToInt(score)), box.withSizeKeepingCentre(d, d * 0.4f).translated(0.0f, -d * 0.02f), juce::Justification::centred, false);
    g.setColour(muted);
    g.setFont(font(d * 0.095f));
    g.drawText(tx("sur 100"), box.withSizeKeepingCentre(d, d * 0.14f).translated(0.0f, d * 0.23f), juce::Justification::centred, false);
}

// The same, as a vertical picture for a story or TikTok
inline juce::Image checkPicture(const vv::PcFacts& p, const std::vector<CheckLine>& lines, int score)
{
    juce::Image out(juce::Image::RGB, 1080, 1920, true, juce::SoftwareImageType());
    juce::Graphics g(out);
    g.setGradientFill({ bg.interpolatedWith(scoreColour((float) score), 0.2f), 0.0f, 0.0f, bg, 0.0f, 1100.0f, false });
    g.fillAll();
    g.setColour(text);
    g.setFont(font(84.0f, true));
    g.drawText(tx("Mon PC, noté"), 90, 170, 900, 100, juce::Justification::centredLeft, false);
    g.setColour(muted);
    g.setFont(font(34.0f));
    g.drawFittedText(juce::String::fromUTF8(p.card.c_str()) + (p.card.empty() ? "" : juce::String::fromUTF8("  ·  ")) + juce::String(p.ramGb) + tx(" Go de mémoire"), 90, 276, 900, 44, juce::Justification::centredLeft, 1, 0.7f);
    drawScore(g, { 290.0f, 380.0f, 500.0f, 500.0f }, (float) score);
    g.setColour(text);
    g.setFont(font(52.0f, true));
    g.drawText(scoreWords(score), 90, 880, 900, 64, juce::Justification::centred, false);
    int y = 1010;
    for (auto& l : lines)
    {
        if (y > 1600) break;
        const bool fine = l.is.lost == 0;
        const auto c = fine ? juce::Colour(0xff5ee6a8) : l.is.lost >= 12 ? hot : juce::Colour(0xffffc857);
        const juce::Rectangle<float> disc(90.0f, (float) y, 48.0f, 48.0f);
        g.setColour(c.withAlpha(0.2f));
        g.fillEllipse(disc);
        drawIcon(g, fine ? "check" : "bolt", disc.reduced(12.0f), c, 3.0f);
        g.setColour(text);
        g.setFont(font(34.0f, !fine));
        g.drawFittedText(l.title, 164, y - 4, 826, 56, juce::Justification::centredLeft, 1, 0.7f);
        y += 74;
    }
    signPicture(g);
    return out;
}

// "Bilan", in the Performance tab: laid over the PC's side
struct CheckView : juce::Component
{
    CheckView()
    {
        setOpaque(true);
        for (auto* b : { &again, &post }) { momentary(*b); addAndMakeVisible(*b); }
        again.setToggleState(true, juce::dontSendNotification);  // filled look
        again.onClick = [this] { from = score = 0.0f; look(); };
        post.onClick = [this] { if (onPost && done) onPost(checkPicture(facts, lines, result)); };
        styleLabel(title, 21.0f, text, true, juce::Justification::centred);
        styleLabel(note, 13.5f, muted, false, juce::Justification::centredTop);
        note.setMinimumHorizontalScale(1.0f);
        addAndMakeVisible(title);
        addAndMakeVisible(note);
        title.setText(tx("Je regarde ton PC…"), juce::dontSendNotification);
    }

    void visibilityChanged() override { if (isVisible()) look(); }

    // Reads the PC again, away from the window's thread
    void look()
    {
        const int left = windowsLeft ? windowsLeft() : 0;
        juce::Thread::launch([self = juce::Component::SafePointer<CheckView>(this), left]
        {
            auto p = vv::readPc();
            const auto slow = slowScreen();
            p.windowsOff = left;
            p.hz = slow.now.hz;
            p.bestHz = slow.best.hz;
            if (slow.device.isEmpty()) for (auto& m : vv::monitors()) if (m.primary) p.hz = vv::currentMode(m.device).hz;
            juce::MessageManager::callAsync([self, p, slow] { if (self != nullptr) self->show(p, slow); });
        });
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(bg);
        paintCard(g, left.toFloat());
        paintCard(g, right.toFloat());
        drawScore(g, dial.toFloat(), score);
        for (size_t i = 0; i < lines.size(); ++i)
        {
            const auto& l = lines[i];
            auto r = rows[i].toFloat();
            if (r.isEmpty()) continue;
            const bool fine = l.is.lost == 0;
            const auto c = fine ? juce::Colour(0xff5ee6a8) : l.is.lost >= 12 ? hot : juce::Colour(0xffffc857);
            if (fine)
            {
                drawIcon(g, "check", r.removeFromLeft(14.0f).withSizeKeepingCentre(13.0f, 13.0f), c, 2.0f);
                g.setColour(muted);
                g.setFont(font(13.0f));
                g.drawText(l.title, r.withTrimmedLeft(10.0f), juce::Justification::centredLeft, true);
                continue;
            }
            const auto disc = r.removeFromLeft(34.0f).withSizeKeepingCentre(34.0f, 34.0f);
            g.setColour(c.withAlpha(0.16f));
            g.fillEllipse(disc);
            drawIcon(g, "bolt", disc.reduced(9.0f), c, 1.9f);
            r = r.withTrimmedLeft(14.0f).withTrimmedRight(l.fix.isEmpty() ? 0.0f : (float) kFix + 14.0f);
            const bool two = juce::GlyphArrangement::getStringWidth(font(12.5f), l.detail) > r.getWidth() && r.getHeight() >= 54.0f;
            r = r.withSizeKeepingCentre(r.getWidth(), two ? 53.0f : 38.0f);
            g.setColour(text);
            g.setFont(font(15.0f, true));
            g.drawText(l.title, r.removeFromTop(20.0f), juce::Justification::centredLeft, true);
            g.setColour(muted);
            g.setFont(font(12.5f));
            g.drawFittedText(l.detail, r.toNearestInt(), juce::Justification::centredLeft, two ? 2 : 1, 0.85f);
        }
        if (!fineAt.isEmpty())
        {
            g.setColour(muted);
            g.setFont(font(12.0f, true));
            g.drawText(tx("DÉJÀ BIEN"), fineAt, juce::Justification::centredLeft, false);
        }
    }

    void resized() override
    {
        auto r = getLocalBounds();
        left = r.removeFromLeft(r.getWidth() * 36 / 100);
        right = r.withTrimmedLeft(16);
        auto a = left.reduced(24, 20);
        auto foot = a.removeFromBottom(42);
        again.setBounds(foot.removeFromLeft((foot.getWidth() - 10) / 2));
        post.setBounds(foot.withTrimmedLeft(10));
        a.removeFromBottom(12);
        const int d = juce::jlimit(120, 230, a.getHeight() - 116);
        a = a.withSizeKeepingCentre(a.getWidth(), juce::jmin(a.getHeight(), d + 112));
        dial = a.removeFromTop(d + 6).withSizeKeepingCentre(d, d);
        title.setBounds(a.removeFromTop(32));
        note.setBounds(a.removeFromTop(74));

        auto b = right.reduced(22, 16);
        const int fine = (int) std::count_if(lines.begin(), lines.end(), [](auto& l) { return l.is.lost == 0; }), wrong = (int) lines.size() - fine;
        const int fineTall = fine == 0 ? 0 : 26 + (fine + 1) / 2 * 25;
        const int h = wrong == 0 ? 0 : juce::jlimit(40, 66, (b.getHeight() - fineTall - 8) / wrong);
        rows.assign(lines.size(), {});
        for (int i = 0; i < wrong; ++i)
        {
            rows[(size_t) i] = b.removeFromTop(h);
            if (auto& f = fixes[(size_t) i]; f != nullptr) f->setBounds(rows[(size_t) i].withTrimmedLeft(b.getWidth() - kFix).withSizeKeepingCentre(kFix, 36));
        }
        if (wrong > 0) b.removeFromTop(8);
        fineAt = fine == 0 ? juce::Rectangle<int>() : b.removeFromTop(24);
        for (int i = 0; i < fine; ++i)
        {
            if (i % 2 == 0) line = b.removeFromTop(25);
            rows[(size_t) (wrong + i)] = i % 2 == 0 ? line.withWidth(line.getWidth() / 2 - 8) : line.withTrimmedLeft(line.getWidth() / 2 + 8);
        }
    }

    std::function<int()> windowsLeft;                                // the switches of the "PC" side still off
    std::function<void()> onOptimize;
    std::function<void(const juce::String&, vv::Mode)> onFaster;
    std::function<void(const juce::Image&)> onPost;
    int result = 0;
    std::vector<CheckLine> lines;

private:
    static constexpr int kFix = 158;
    void show(const vv::PcFacts& p, const SlowScreen& slow)
    {
        facts = p;
        const auto all = vv::checkup(p);
        result = vv::scoreOf(all);
        lines.clear();
        fixes.clear();
        for (auto& c : all) lines.push_back(lineOf(c, p));
        for (auto& l : lines)
        {
            fixes.push_back(l.fix.isEmpty() ? nullptr : std::make_unique<Pill>(l.fix));
            if (fixes.back() == nullptr) continue;
            momentary(*fixes.back());
            fixes.back()->onClick = [this, slow, what = l.is.what] { mend(what, slow); };
            addAndMakeVisible(*fixes.back());
        }
        const int wrong = (int) std::count_if(lines.begin(), lines.end(), [](auto& l) { return l.is.lost > 0; }), quick = (int) std::count_if(lines.begin(), lines.end(), [](auto& l) { return l.fix.isNotEmpty(); });
        title.setText(scoreWords(result), juce::dontSendNotification);
        note.setText(wrong == 0 ? tx("Rien ne bride tes jeux. Le reste, c'est la puissance de ta carte.")
                     : (wrong == 1 ? tx("Une chose freine tes jeux.") : juce::String(wrong) + tx(" choses freinent tes jeux."))
                           + (quick == 0 ? juce::String() : quick == 1 ? tx(" Une se règle d'ici, d'un clic.") : " " + juce::String(quick) + tx(" se règlent d'ici, d'un clic.")), juce::dontSendNotification);
        from = score;
        way = still ? 1.0f : 0.0f;
        done = true;
        resized();
        if (!still && isShowing()) move.start(); else score = (float) result;
        repaint();
    }

    void mend(vv::Check what, const SlowScreen& slow)
    {
        if (what == vv::Check::screen && onFaster) onFaster(slow.device, slow.best);
        if (what == vv::Check::windows && onOptimize) onOptimize();
        if (what == vv::Check::disk) juce::URL("ms-settings:storagesense").launchInDefaultBrowser();
        if (what == vv::Check::driver)
            juce::URL(facts.card.find("NVIDIA") != std::string::npos ? "https://www.nvidia.com/Download/index.aspx" : facts.card.find("Intel") != std::string::npos ? "https://www.intel.com/content/www/us/en/download-center/home.html"
                      : "https://www.amd.com/en/support/download/drivers.html").launchInDefaultBrowser();
    }

    vv::PcFacts facts;
    std::vector<std::unique_ptr<Pill>> fixes;
    std::vector<juce::Rectangle<int>> rows;
    juce::Rectangle<int> left, right, dial, fineAt, line;
    juce::Label title, note;
    Pill again { tx("Refaire le bilan"), Pill::Look::grad }, post { tx("Image à poster") };
    bool done = false;
    float score = 0.0f, from = 0.0f, way = 1.0f;
    Motion move { *this, [this](float seconds)
    {
        way = juce::jmin(1.0f, way + seconds / 0.9f);
        score = from + ((float) result - from) * easeOut(way);
        repaint(dial.expanded(4));
        return way < 1.0f;
    } };
};
}
