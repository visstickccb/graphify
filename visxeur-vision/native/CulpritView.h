#pragma once
#include "BestCard.h"
#include "Culprit.h"
#include "WeekPage.h"

namespace ui
{
// A match that is over, and what got in its way
struct OneMatch
{
    juce::String game;
    juce::int64 when = 0;  // when it began
    vv::MatchLine is;
    juce::StringArray titles;  // of its culprits' programs, in the same order

    juce::var toVar() const
    {
        juce::Array<juce::var> all;
        for (size_t i = 0; i < is.culprits.size(); ++i)
        {
            const auto& c = is.culprits[i];
            all.add(juce::Array<juce::var> { (int) c.what, juce::String::fromUTF8(c.name.c_str()), titles[(int) i], c.seconds, c.worst, c.freezes, c.disk });
        }
        juce::String line;
        for (int s : is.line) line << (s < 0 ? "." : juce::String(s));
        auto* o = new juce::DynamicObject();
        o->setProperty("g", game);
        o->setProperty("t", when);
        o->setProperty("s", is.seconds);
        o->setProperty("f", is.freezes);
        o->setProperty("c", all);
        o->setProperty("l", line);
        return juce::var(o);
    }
    static OneMatch from(const juce::var& v)
    {
        OneMatch m;
        m.game = v["g"].toString();
        m.when = (juce::int64) v["t"];
        m.is.seconds = v["s"];
        m.is.freezes = v["f"];
        if (const auto* list = v["c"].getArray())
            for (auto& c : *list)
            {
                if (!c.isArray() || c.size() != 7) continue;
                m.is.culprits.push_back({ (vv::Blame) juce::jlimit(0, (int) vv::Blame::battery, (int) c[0]), c[1].toString().toStdString(), c[3], c[4], c[5], c[6] });
                m.titles.add(c[2].toString());
            }
        const auto line = v["l"].toString();
        for (int i = 0; i < vv::kSlices; ++i) { const int s = line[i] - '0'; m.is.line.push_back(s >= 0 && s < (int) m.is.culprits.size() ? s : -1); }
        return m;
    }
};

// Names a player knows, not Windows' own
inline juce::String titleOf(const std::string& exe, const std::string& said)
{
    const auto r = vv::remedyFor(exe);
    if (exe == "msmpeng.exe" || exe == "mpcmdrun.exe") return "Windows Defender";
    if (exe.rfind("steam", 0) == 0) return "Steam";
    if (r == vv::Remedy::update) return "Windows Update";
    if (r == vv::Remedy::windows) return "Windows";
    if (r == vv::Remedy::ours) return "VX Optic";
    const auto plain = juce::String::fromUTF8(exe.c_str()).upToLastOccurrenceOf(".", false, false);
    return said.empty() ? plain.substring(0, 1).toUpperCase() + plain.substring(1) : juce::String::fromUTF8(said.c_str());
}

inline juce::String lasted(int s) { return s < 60 ? juce::String(s) + " s" : s < 3600 ? juce::String(s / 60) + " min" : juce::String(s / 3600) + " h " + juce::String(s / 60 % 60).paddedLeft('0', 2); }
inline juce::Colour blameColour(int place) { static const juce::Colour all[] { hot, juce::Colour(0xffffc857), juce::Colour(0xff7fd0ff), juce::Colour(0xffb69cff), juce::Colour(0xff8b93a3) }; return all[juce::jlimit(0, 4, place)]; }

struct BlameWords { juce::String title, detail, advice; const char* icon; };
inline BlameWords wordsOf(const vv::Culprit& c, const juce::String& title)
{
    using B = vv::Blame;
    using R = vv::Remedy;
    const auto n = juce::String(juce::roundToInt(c.worst));
    BlameWords w { title, {}, {}, "bolt" };
    switch (c.what)
    {
        case B::program:
            w.detail = c.disk ? tx("Il occupait ton disque, jusqu'à ") + n + tx(" Mo/s") : tx("Il a pris jusqu'à ") + n + tx(" % de ton processeur");
            switch (vv::remedyFor(c.name))
            {
                case R::calm: w.advice = tx("Ferme-le avant de jouer, ou laisse VX Optic le faire passer derrière ton jeu."); break;
                case R::antivirus: w.advice = tx("Il analysait ton PC. Laisse-lui dix minutes après l'allumage, puis joue."); break;
                case R::update: w.advice = tx("Dans Windows Update, règle les « heures d'activité » sur tes heures de jeu."); break;
                case R::windows: w.advice = tx("Une tâche de Windows. Si ça revient souvent, redémarre ton PC avant de jouer."); break;
                case R::cheat: w.advice = tx("C'est l'anti-triche du jeu : on n'y touche pas."); break;
                case R::voice: w.advice = tx("Il te sert pendant que tu joues : baisse plutôt sa qualité d'image, ou coupe son partage d'écran."); break;
                case R::ours: w.advice = tx("C'est nous. Baisse la qualité des clips, ou coupe-les, page Clips."); break;
            }
            break;
        case B::memory:
            w.title = tx("Mémoire pleine");
            w.icon = "grid";
            w.detail = tx("Remplie à ") + n + " %";
            w.advice = (title.isEmpty() ? juce::String() : tx("Le plus gourmand : ") + title + ". ") + tx("Ferme ce qui ne te sert pas avant de jouer.");
            break;
        case B::box:
            w.title = tx("La box ou le Wi-Fi");
            w.icon = "net";
            w.detail = c.worst <= 0 ? tx("Plus de réponse entre ton PC et ta box") : tx("Ton ping est monté à ") + n + " ms";
            w.advice = tx("Ça se passe chez toi : passe par un câble, ou rapproche-toi de la box.");
            break;
        case B::internet:
            w.title = tx("La connexion internet");
            w.icon = "net";
            w.detail = c.worst <= 0 ? tx("Coupé après ta box") : tx("Ton ping est monté à ") + n + " ms";
            w.advice = tx("Rien à régler dans le PC. Si ça revient tous les jours, appelle ton opérateur.");
            break;
        case B::heat:
            w.title = tx("Processeur ralenti");
            w.icon = "flame";
            w.detail = tx("Descendu à ") + n + tx(" % de sa vitesse");
            w.advice = tx("Souvent la chaleur : dépoussière le PC, et soulève un portable pour qu'il respire.");
            break;
        case B::battery:
            w.title = tx("Partie sur batterie");
            w.icon = "bolt";
            w.detail = tx("Processeur à ") + n + tx(" % de sa vitesse");
            w.advice = tx("Branche le chargeur : sur batterie, tout est bridé.");
            break;
    }
    w.detail << ", " << tx("en tout ") << lasted(c.seconds);
    if (c.freezes > 0) w.detail << (c.freezes == 1 ? tx(". Ton jeu a gelé au même moment") : tx(". Ton jeu a gelé ") + juce::String(c.freezes) + tx(" fois au même moment"));
    return w;
}

// The match from end to end, the bad moments in the colour of who made them
inline void drawMatch(juce::Graphics& g, juce::Rectangle<float> r, const vv::MatchLine& m)
{
    const float w = r.getWidth() / (float) vv::kSlices;
    for (size_t i = 0; i < m.line.size(); ++i)
    {
        const int who = m.line[i];
        const float tall = who < 0 ? r.getHeight() * 0.28f : r.getHeight();
        g.setColour(who < 0 ? juce::Colours::white.withAlpha(0.13f) : blameColour(who));
        g.fillRoundedRectangle(juce::Rectangle<float>(r.getX() + w * (float) i, r.getCentreY() - tall * 0.5f, juce::jmax(1.5f, w - juce::jmax(1.0f, w * 0.3f)), tall), juce::jmin(w * 0.35f, 6.0f));
    }
}

// The same, as a vertical picture for a story or TikTok
inline juce::Image matchPicture(const OneMatch& m)
{
    juce::Image out(juce::Image::RGB, 1080, 1920, true, juce::SoftwareImageType());
    juce::Graphics g(out);
    const bool clean = m.is.culprits.empty();
    g.setGradientFill({ bg.interpolatedWith(clean ? juce::Colour(0xff5ee6a8) : hot, 0.22f), 0.0f, 0.0f, bg, 0.0f, 1100.0f, false });
    g.fillAll();
    g.setColour(muted);
    g.setFont(font(40.0f));
    g.drawFittedText(m.game + juce::String::fromUTF8("  ·  ") + lasted(m.is.seconds), 90, 190, 900, 50, juce::Justification::centredLeft, 1, 0.7f);
    g.setColour(text);
    g.setFont(font(76.0f, true));
    g.drawFittedText(clean ? tx("Rien n'a gêné mon jeu") : tx("Ce qui gênait mon jeu"), 90, 250, 900, 180, juce::Justification::topLeft, 2, 0.8f);
    if (!clean)
    {
        g.setColour(hot);
        g.setFont(font(112.0f, true));
        g.drawFittedText(wordsOf(m.is.culprits[0], m.titles[0]).title, 90, 440, 900, 270, juce::Justification::topLeft, 2, 0.6f);
    }
    drawMatch(g, { 90.0f, 760.0f, 900.0f, 150.0f }, m.is);
    int y = 1000;
    for (size_t i = 0; i < m.is.culprits.size() && i < 4; ++i, y += 160)
    {
        const auto w = wordsOf(m.is.culprits[i], m.titles[(int) i]);
        const juce::Rectangle<float> disc(90.0f, (float) y + 8.0f, 84.0f, 84.0f);
        g.setColour(blameColour((int) i).withAlpha(0.2f));
        g.fillEllipse(disc);
        drawIcon(g, w.icon, disc.reduced(22.0f), blameColour((int) i), 2.4f);
        g.setColour(text);
        g.setFont(font(42.0f, true));
        g.drawFittedText(w.title, 206, y, 784, 52, juce::Justification::centredLeft, 1, 0.7f);
        g.setColour(muted);
        g.setFont(font(29.0f));
        g.drawFittedText(w.detail, 206, y + 52, 784, 74, juce::Justification::topLeft, 2, 0.8f);
    }
    signPicture(g);
    return out;
}

// In a corner once the game is closed, when somebody did take something from it
struct CulpritCard : CornerCard
{
    explicit CulpritCard(const OneMatch& m) : said(wordsOf(m.is.culprits[0], m.titles[0]))
    {
        momentary(see);
        see.setToggleState(true, juce::dontSendNotification);
        see.onClick = [this] { const auto go = onSee; leave(); if (go) go(); };
        addAndMakeVisible(see);
        appear(388, 152);
    }
    void paint(juce::Graphics& g) override
    {
        CornerCard::paint(g);
        const juce::Rectangle<float> disc(18.0f, 20.0f, 44.0f, 44.0f);
        g.setColour(hot.withAlpha(0.18f));
        g.fillEllipse(disc);
        drawIcon(g, said.icon, disc.reduced(11.0f), hot, 2.0f);
        g.setColour(muted);
        g.setFont(font(13.0f));
        g.drawText(tx("Ce qui a gêné ton jeu"), 76, 18, 250, 20, juce::Justification::centredLeft, true);
        g.setColour(text);
        g.setFont(font(18.0f, true));
        g.drawText(said.title, 76, 38, 294, 26, juce::Justification::centredLeft, true);
        g.setColour(muted);
        g.setFont(font(13.5f));
        g.drawFittedText(said.detail, 18, 68, 352, 36, juce::Justification::topLeft, 2, 0.9f);
    }
    void resized() override { CornerCard::resized(); see.setBounds(getLocalBounds().reduced(12, 12).removeFromBottom(38).removeFromRight(140)); }
    std::function<void()> onSee;

private:
    const BlameWords said;
    Pill see { tx("Quoi faire"), Pill::Look::grad };
};

// One of the last matches, to open it
struct MatchRow : juce::Button
{
    explicit MatchRow(const OneMatch& m) : juce::Button(m.game), match(m) { setTooltip(m.game); }
    void paintButton(juce::Graphics& g, bool over, bool) override
    {
        auto r = getLocalBounds().toFloat().reduced(0.0f, 2.0f);
        if (over || getToggleState() || hasKeyboardFocus(true))
        {
            g.setColour(getToggleState() ? cyan.withAlpha(0.16f) : juce::Colours::white.withAlpha(0.06f));
            g.fillRoundedRectangle(r, corner(12.0f));
        }
        r.reduce(12.0f, 0.0f);
        drawMatch(g, r.removeFromRight(r.getWidth() * 0.42f).withSizeKeepingCentre(r.getWidth() * 0.72f, 16.0f), match.is);
        g.setColour(ui::text);
        g.setFont(font(13.5f, true));
        g.drawText(match.game, r.withTrimmedBottom(r.getHeight() * 0.5f - 1.0f).withTrimmedRight(8.0f), juce::Justification::bottomLeft, true);
        g.setColour(muted);
        g.setFont(font(12.0f));
        g.drawText(juce::Time(match.when).formatted(tx("%d/%m à %Hh%M")), r.withTrimmedTop(r.getHeight() * 0.5f + 1.0f), juce::Justification::topLeft, true);
    }
    const OneMatch match;
};

// "Coupable", in the Performance tab: laid over the PC's side
struct CulpritView : juce::Component
{
    static constexpr int kKept = 10;
    explicit CulpritView(juce::PropertiesFile& p) : props(p)
    {
        setOpaque(true);
        if (const auto saved = juce::JSON::parse(props.getValue("matches")); const auto* list = saved.getArray())
            for (auto& v : *list) if ((int) matches.size() < kKept) matches.push_back(OneMatch::from(v));
        momentary(post);
        addAndMakeVisible(post);
        post.setToggleState(true, juce::dontSendNotification);  // filled look
        post.onClick = [this] { if (onPost && at < (int) matches.size()) onPost(matchPicture(matches[(size_t) at])); };
        on.detail = tx("Une lecture par seconde. Le résultat reste sur ton PC");
        on.setToggleState(props.getBoolValue("culprit", true), juce::dontSendNotification);
        on.onClick = [this] { props.setValue("culprit", on.getToggleState()); };
        addAndMakeVisible(on);
        styleLabel(title, 21.0f, text, true);
        styleLabel(note, 14.5f, muted, false, juce::Justification::topLeft);
        title.setMinimumHorizontalScale(0.7f);
        note.setMinimumHorizontalScale(1.0f);
        addAndMakeVisible(title);
        addAndMakeVisible(note);
        listMatches();
    }

    void add(OneMatch m)
    {
        matches.insert(matches.begin(), std::move(m));
        if ((int) matches.size() > kKept) matches.resize(kKept);
        juce::Array<juce::var> all;
        for (auto& one : matches) all.add(one.toVar());
        props.setValue("matches", juce::JSON::toString(juce::var(all), true));
        listMatches();
    }

    // Programs put behind the games
    juce::StringArray calmed() const { return juce::StringArray::fromTokens(props.getValue("calmList"), "\n", ""); }

    void show(int which)
    {
        at = juce::jlimit(0, juce::jmax(0, (int) matches.size() - 1), which);
        fixes.clear();
        for (int i = 0; i < (int) rows.size(); ++i) rows[(size_t) i]->setToggleState(i == at, juce::dontSendNotification);
        post.setVisible(!matches.empty());
        if (matches.empty())
        {
            title.setText(tx("Ton jeu lague ? On cherche qui"), juce::dontSendNotification);
            note.setText(tx("Joue normalement. À la fin de ta partie, VX Optic te dit quel programme a pris ton processeur ou ton disque, et si ton internet a coupé. Il lit ce que montre le Gestionnaire des tâches, jamais dans le jeu."), juce::dontSendNotification);
        }
        else
        {
            const auto& m = matches[(size_t) at];
            const auto froze = juce::String(m.is.freezes) + (m.is.freezes == 1 ? tx(" seule fois") : tx(" fois"));
            if (m.is.culprits.empty())
            {
                title.setText(m.is.freezes > 0 ? tx("Personne d'autre que le jeu") : tx("Rien à signaler"), juce::dontSendNotification);
                note.setText(m.is.freezes > 0 ? tx("Ton jeu a gelé ") + froze + tx(", mais rien d'autre ne le gênait. Ça vient de lui (chargements, textures) ou de ta carte : essaie le mode potato, page Jeux.")
                                              : tx("Aucun programme n'a gêné ton jeu, et ton internet a tenu."), juce::dontSendNotification);
            }
            else
            {
                const auto& c = m.is.culprits[0];
                const auto w = wordsOf(c, m.titles[0]);
                int times = 0;
                for (auto& o : matches) times += std::any_of(o.is.culprits.begin(), o.is.culprits.end(), [&](auto& k) { return k.what == c.what && (k.name == c.name || c.what != vv::Blame::program); });
                title.setText(w.title, juce::dontSendNotification);
                note.setText(w.advice + (times > 1 ? "\n\n" + tx("Déjà vu dans ") + juce::String(times) + tx(" de tes ") + juce::String((int) matches.size()) + tx(" dernières parties.") : juce::String()), juce::dontSendNotification);
            }
            for (auto& c : m.is.culprits)
            {
                fixes.push_back(nullptr);
                if (c.what != vv::Blame::program || c.disk || vv::remedyFor(c.name) != vv::Remedy::calm) continue;
                const auto exe = juce::String::fromUTF8(c.name.c_str());
                fixes.back() = std::make_unique<Pill>("");
                auto* b = fixes.back().get();
                auto word = [this, b, exe] { const bool is = calmed().contains(exe); b->setToggleState(is, juce::dontSendNotification); b->setButtonText(is ? tx("Derrière le jeu") : tx("Le mettre derrière")); };
                momentary(*b);
                word();
                b->setTooltip(tx("Pendant que tu joues, ton jeu passe avant lui. Reclique pour annuler."));
                b->onClick = [this, exe, word]
                {
                    auto list = calmed();
                    if (list.contains(exe)) list.removeString(exe); else list.add(exe);
                    props.setValue("calmList", list.joinIntoString("\n"));
                    word();
                };
                addAndMakeVisible(*b);
            }
        }
        resized();
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(bg);
        paintCard(g, left.toFloat());
        paintCard(g, right.toFloat());
        const bool none = matches.empty(), clean = !none && matches[(size_t) at].is.culprits.empty();
        const auto tint = none ? cyan : clean ? juce::Colour(0xff5ee6a8) : hot;
        const auto disc = left.toFloat().reduced(24.0f, 22.0f).withSize(44.0f, 44.0f);
        g.setColour(tint.withAlpha(0.18f));
        g.fillEllipse(disc);
        drawIcon(g, none ? "search" : clean ? "check" : wordsOf(matches[(size_t) at].is.culprits[0], {}).icon, disc.reduced(11.0f), tint, 2.2f);

        // The match in view; before the first one, an example that says it is one
        const auto example = [] { OneMatch m; m.game = tx("Exemple"); m.is.seconds = 4320; m.titles.add("Google Chrome"); m.is.culprits.push_back({ vv::Blame::program, "chrome.exe", 219, 38.0f, 2, false }); m.is.line.assign(vv::kSlices, -1); for (int i = 34; i < 39; ++i) m.is.line[(size_t) i] = 0; m.is.line[58] = 0; return m; };
        const auto m = none ? example() : matches[(size_t) at];
        juce::Graphics::ScopedSaveState s(g);
        if (none) g.setOpacity(0.5f);
        const float dim = none ? 0.5f : 1.0f;
        g.setColour(text.withMultipliedAlpha(dim));
        g.setFont(font(16.0f, true));
        g.drawText(m.game, head, juce::Justification::topLeft, true);
        g.setColour(muted);
        g.setFont(font(12.5f));
        g.drawText((none ? juce::String() : juce::Time(m.when).formatted(tx("%d/%m à %Hh%M")) + juce::String::fromUTF8("  ·  ")) + lasted(m.is.seconds)
                       + (m.is.freezes > 0 ? juce::String::fromUTF8("  ·  ") + juce::String(m.is.freezes) + (m.is.freezes == 1 ? tx(" gel") : tx(" gels")) : juce::String()), head, juce::Justification::bottomLeft, true);
        if (none) g.beginTransparencyLayer(0.45f);
        drawMatch(g, bar.toFloat(), m.is);
        const int tall = rowHeight((int) m.is.culprits.size());
        for (size_t i = 0; i < m.is.culprits.size(); ++i)
        {
            auto r = juce::Rectangle<int>(list.getX(), list.getY() + (int) i * tall, list.getWidth(), tall).toFloat();
            const auto w = wordsOf(m.is.culprits[i], m.titles[(int) i]);
            const auto c = blameColour((int) i);
            const auto spot = r.removeFromLeft(36.0f).withSizeKeepingCentre(36.0f, 36.0f);
            g.setColour(c.withAlpha(0.18f));
            g.fillEllipse(spot);
            drawIcon(g, w.icon, spot.reduced(9.5f), c, 1.9f);
            r = r.withTrimmedLeft(14.0f).withTrimmedRight(i < fixes.size() && fixes[i] != nullptr ? (float) kFix + 14.0f : 0.0f);
            const bool wide = i > 0 && r.getHeight() >= 62.0f;  // the first one's advice is on the left
            r = r.withSizeKeepingCentre(r.getWidth(), wide ? 58.0f : 40.0f);
            g.setColour(text);
            g.setFont(font(15.0f, true));
            g.drawText(w.title, r.removeFromTop(21.0f), juce::Justification::centredLeft, true);
            g.setColour(muted);
            g.setFont(font(12.5f));
            g.drawFittedText(w.detail, r.removeFromTop(18.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
            if (wide) g.drawFittedText(w.advice, r.toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
        }
        if (none) g.endTransparencyLayer();
        g.setColour(muted.withAlpha(0.8f));
        g.setFont(font(12.0f));
        g.drawFittedText(tx("Ce qui gêne n'est pas toujours ce qui fait laguer : regarde surtout ce qui revient. Les gels du jeu se voient quand les clips enregistrent."), foot, juce::Justification::centredLeft, 2, 0.9f);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        left = r.removeFromLeft(r.getWidth() * 36 / 100);
        right = r.withTrimmedLeft(16);
        auto a = left.reduced(24, 22);
        on.setBounds(a.removeFromBottom(38));
        a.removeFromBottom(14);
        if (post.isVisible()) { post.setBounds(a.removeFromBottom(42)); a.removeFromBottom(12); }
        a.removeFromTop(56);
        title.setBounds(a.removeFromTop(34));
        // The last matches at the bottom, as many as there is room for under what is said
        const int fit = juce::jlimit(0, (int) rows.size(), (a.getHeight() - 130) / 46);
        for (int i = (int) rows.size(); --i >= 0;)
        {
            rows[(size_t) i]->setVisible(i < fit);
            if (i < fit) rows[(size_t) i]->setBounds(a.removeFromBottom(46).expanded(12, 0));
        }
        note.setBounds(a);
        auto b = right.reduced(24, 18);
        foot = b.removeFromBottom(36);
        b.removeFromBottom(8);
        head = b.removeFromTop(42);
        b.removeFromTop(12);
        bar = b.removeFromTop(juce::jlimit(28, 52, b.getHeight() / 7));
        b.removeFromTop(14);
        list = b;
        const int tall = rowHeight((int) fixes.size());
        for (size_t i = 0; i < fixes.size(); ++i)
            if (fixes[i] != nullptr) fixes[i]->setBounds(juce::Rectangle<int>(list.getRight() - kFix, list.getY() + (int) i * tall, kFix, tall).withSizeKeepingCentre(kFix, 36));
    }

    std::function<void(const juce::Image&)> onPost;
    std::vector<OneMatch> matches;  // the last one first

private:
    static constexpr int kFix = 158;
    void listMatches()
    {
        rows.clear();
        if (matches.size() > 1)  // alone, it is already on the right
            for (int i = 0; i < (int) matches.size(); ++i)
            {
                rows.push_back(std::make_unique<MatchRow>(matches[(size_t) i]));
                rows.back()->onClick = [this, i] { show(i); };
                addAndMakeVisible(*rows.back());
            }
        show(0);
    }
    int rowHeight(int n) const { return n == 0 ? 0 : juce::jlimit(42, 72, list.getHeight() / n); }
    juce::PropertiesFile& props;
    int at = 0;
    std::vector<std::unique_ptr<Pill>> fixes;
    std::vector<std::unique_ptr<MatchRow>> rows;
    juce::Rectangle<int> left, right, head, bar, list, foot;
    juce::Label title, note;
    Pill post { tx("Image à poster"), Pill::Look::grad };
    Switch on { tx("Chercher pendant mes parties") };
};
}
