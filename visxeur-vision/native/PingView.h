#pragma once
#include "ClipEditor.h"
#include "Ping.h"

namespace ui
{
// "Réseau", in the Performance tab: laid over the PC's side
struct PingView : juce::Component
{
    explicit PingView(juce::PropertiesFile& p) : props(p)
    {
        setOpaque(true);
        const auto saved = juce::JSON::parse(props.getValue("net"));
        for (auto& r : rows) if (const auto v = saved[r.id]; v.isArray() && v.size() == 3) r.is = { v[0], v[1], v[2] };
        way = (vv::Way) juce::jlimit(0, (int) vv::Way::unknown, (int) saved.getProperty("way", (int) vv::Way::unknown));
        momentary(go);
        go.setToggleState(true, juce::dontSendNotification);  // filled look
        go.onClick = [this] { running() ? stop() : start(); };
        addAndMakeVisible(go);
        styleLabel(title, 19.0f, text, true);
        styleLabel(note, 13.5f, muted, false, juce::Justification::topLeft);
        note.setMinimumHorizontalScale(1.0f);
        addAndMakeVisible(title);
        addAndMakeVisible(note);
        say();
    }
    ~PingView() override { stop(); }

    void start()
    {
        if (running()) return;
        quit = std::make_shared<std::atomic<bool>>(false);
        for (auto& r : rows) { r.was = r.is; r.is = {}; r.each.clear(); }
        say();
        const juce::Component::SafePointer<PingView> self(this);
        const auto mine = quit;
        juce::Thread::launch([self, mine]
        {
            std::vector<std::string> hosts;
            for (auto& c : cities) hosts.push_back(c.host);
            const auto way = vv::wayOut();
            const std::function<void(size_t, float)> said = [self, mine](size_t which, float ms)
            {
                juce::MessageManager::callAsync([self, mine, which, ms] { if (self != nullptr && self->quit == mine) self->heard(which, ms); });
            };
            vv::ping(hosts, 443, said, *mine);
            juce::MessageManager::callAsync([self, mine, way] { if (self != nullptr && self->quit == mine) self->finish(way); });
        });
    }

    void visibilityChanged() override { if (!isVisible()) stop(); }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(bg);
        paintCard(g, left.toFloat());
        paintCard(g, right.toFloat());
        if (const auto c = tint(); !running() && nearest() >= 0)
        {
            const auto disc = left.toFloat().reduced(24.0f, 22.0f).withSize(44.0f, 44.0f);
            g.setColour(c.withAlpha(0.18f));
            g.fillEllipse(disc);
            drawIcon(g, what == vv::Verdict::good ? "check" : "net", disc.reduced(11.0f), c, 2.2f);
        }
        else drawIcon(g, "net", left.toFloat().reduced(24.0f, 22.0f).withSize(44.0f, 44.0f).reduced(6.0f), cyan, 1.8f);

        auto r = right.toFloat().reduced(24.0f, 16.0f);
        const float h = r.getHeight() / (float) rows.size();
        const int best = running() ? -1 : nearest();
        for (size_t i = 0; i < rows.size(); ++i)
        {
            const auto& row = rows[i];
            const auto now = running() ? vv::pingOf(row.each) : row.is;
            auto line = r.removeFromTop(h);
            if (i > 0) { g.setColour(juce::Colours::white.withAlpha(0.06f)); g.fillRect(line.withHeight(1.0f)); }
            auto name = line.removeFromLeft(juce::jmin(190.0f, line.getWidth() * 0.32f)).withSizeKeepingCentre(juce::jmin(190.0f, line.getWidth()), 40.0f).withX(line.getX() - juce::jmin(190.0f, line.getWidth() * 0.32f));
            name.setX(right.toFloat().getX() + 24.0f);
            g.setColour(text);
            g.setFont(font(15.0f, true));
            g.drawText(tx(cities[i].name), name.removeFromTop(21.0f), juce::Justification::centredLeft, true);
            g.setColour((int) i == best ? cyan : muted);
            g.setFont(font(12.5f, (int) i == best));
            g.drawText(i == 0 ? throughWhat() : (int) i == best ? tx("Le plus rapide pour toi") : tx(cities[i].place), name, juce::Justification::centredLeft, true);

            auto facts = line.removeFromRight(150.0f).withSizeKeepingCentre(150.0f, 44.0f);
            const bool quiet = now.ms < 0;
            g.setColour(quiet ? muted : colourOf(i, now));
            g.setFont(font(21.0f, true));
            g.drawText(quiet ? juce::String::fromUTF8(running() && row.each.empty() ? "…" : "–") : now.ms < 1 ? "< 1 ms" : juce::String(now.ms) + " ms", facts.removeFromTop(25.0f), juce::Justification::centredRight, false);
            g.setColour(muted);
            g.setFont(font(12.0f));
            g.drawText(quiet ? (running() ? juce::String() : i == 0 && nearest() >= 0 ? tx("muette, c'est normal") : row.each.empty() ? tx("pas encore mesuré") : tx("pas de réponse"))
                             : (now.lost > 0 ? juce::String(now.lost) + tx(" % perdus") : tx("bouge de ") + juce::String(now.shake) + " ms")
                                   + (!running() && row.was.ms >= 0 && row.was.ms != now.ms ? tx("  ·  avant ") + juce::String(row.was.ms) : juce::String()), facts, juce::Justification::centredRight, false);

            // One bar an answer, on one scale for all; a gap where none came
            auto plot = line.reduced(16.0f, h * 0.24f);
            if (plot.getWidth() < 60.0f || (row.each.empty() && !running())) continue;
            const float w = plot.getWidth() / (float) vv::kPings;
            for (size_t k = 0; k < (size_t) vv::kPings; ++k)
            {
                const auto x = plot.getX() + w * (float) k;
                const float ms = k < row.each.size() ? row.each[k] : 0.0f;
                const float tall = k >= row.each.size() ? 2.0f : ms < 0 ? plot.getHeight() : juce::jmax(3.0f, plot.getHeight() * juce::jmin(1.0f, std::sqrt(ms / 200.0f)));
                g.setColour(k >= row.each.size() ? juce::Colours::white.withAlpha(0.07f) : ms < 0 ? hot.withAlpha(0.35f) : cyan.withAlpha(0.75f));
                g.fillRoundedRectangle(x + 1.0f, plot.getBottom() - tall, juce::jmax(2.0f, w - 3.0f), tall, juce::jmin(2.0f, tall * 0.5f));
            }
        }
    }

    void resized() override
    {
        auto r = getLocalBounds();
        left = r.removeFromLeft(r.getWidth() * 36 / 100);
        right = r.withTrimmedLeft(16);
        auto a = left.reduced(24, 22).withTrimmedTop(56);
        title.setBounds(a.removeFromTop(48));
        note.setBounds(a.removeFromTop(juce::jmin(102, a.getHeight() - 58)));
        a.removeFromTop(12);
        go.setBounds(a.removeFromTop(46));
    }

private:
    struct City { const char* id; const char* name; const char* place; const char* host; };
    // Where the games that rent their servers have them. The box first: what goes wrong there is not the internet's fault
    static constexpr std::array<City, 6> cities {{
        { "home", "Ta box", "", "" },
        { "paris", "Paris", "France", "dynamodb.eu-west-3.amazonaws.com" },
        { "london", "Londres", "Royaume-Uni", "dynamodb.eu-west-2.amazonaws.com" },
        { "frankfurt", "Francfort", "Allemagne", "dynamodb.eu-central-1.amazonaws.com" },
        { "stockholm", "Stockholm", "Suède", "dynamodb.eu-north-1.amazonaws.com" },
        { "virginia", "Virginie", "États-Unis", "dynamodb.us-east-1.amazonaws.com" },
    }};
    struct Line { const char* id; vv::Ping is, was; std::vector<float> each; };

    bool running() const { return quit != nullptr; }
    void stop()
    {
        if (!running()) return;
        *quit = true;
        quit = nullptr;
        for (auto& r : rows) { r.is = r.was; r.was = {}; r.each.clear(); }
        say();
    }
    void heard(size_t which, float ms)
    {
        rows[which].each.push_back(ms);
        size_t most = 0;
        for (auto& r : rows) most = juce::jmax(most, r.each.size());
        go.setButtonText(tx("Arrêter  ·  ") + juce::String(juce::jmax(0, (vv::kPings - (int) most + 3) / 4)) + " s");
        repaint(right);
    }
    void finish(vv::Way w)
    {
        quit = nullptr;
        way = w;
        auto* o = new juce::DynamicObject();
        o->setProperty("way", (int) way);
        for (auto& r : rows)
        {
            r.is = vv::pingOf(r.each);
            o->setProperty(r.id, juce::Array<juce::var> { r.is.ms, r.is.shake, r.is.lost });
        }
        if (nearest() >= 0) props.setValue("net", juce::JSON::toString(juce::var(o), true));
        say();
    }
    int nearest() const
    {
        int best = -1;
        for (int i = 1; i < (int) rows.size(); ++i)
            if (rows[(size_t) i].is.ms >= 0 && (best < 0 || rows[(size_t) i].is.ms < rows[(size_t) best].is.ms)) best = i;
        return best;
    }
    juce::String throughWhat() const { return way == vv::Way::wifi ? tx("en Wi-Fi") : way == vv::Way::cable ? tx("par câble") : way == vv::Way::vpn ? tx("par un VPN") : tx("chez toi"); }
    static juce::Colour colourOf(size_t i, const vv::Ping& p) { return p.lost >= 5 || p.shake > (i == 0 ? 5 : 8) ? hot : text; }
    juce::Colour tint() const { return what == vv::Verdict::good ? juce::Colour(0xff5ee6a8) : what == vv::Verdict::far ? juce::Colour(0xffffc857) : hot; }

    void say()
    {
        const int best = nearest();
        what = vv::verdictOf(way, rows[0].is, best < 0 ? vv::Ping() : rows[(size_t) best].is);
        const auto city = best < 0 ? juce::String() : tx(cities[(size_t) best].name);
        const bool tried = std::any_of(rows.begin(), rows.end(), [](auto& r) { return !r.each.empty() || r.is.ms >= 0; });
        const std::pair<juce::String, juce::String> said =
            running() ? std::pair { tx("Je mesure…"), tx("Six secondes. Laisse tourner ce qui tourne d'habitude quand tu joues.") }
            : what == vv::Verdict::offline ? (tried ? std::pair { tx("Personne ne répond"), tx("Vérifie ta connexion, ou ton pare-feu, puis recommence.") }
                                                    : std::pair { tx("Ça lague ? Voyons d'où ça vient"), tx("Le test mesure ton ping vers les villes où sont les serveurs de jeu, et vers ta box. Tu sais si le problème vient de chez toi ou d'Internet.") })
            : what == vv::Verdict::vpn ? std::pair { tx("Ton VPN te ralentit"), tx("Coupe-le pendant que tu joues, puis refais le test.") }
            : what == vv::Verdict::wifi ? std::pair { tx("C'est ton Wi-Fi"), tx("Ça se perd entre ton PC et ta box. Le mieux : un câble. Sinon rapproche-toi, ou passe en Wi-Fi 5 GHz.") }
            : what == vv::Verdict::box ? std::pair { tx("Ça coince chez toi"), tx("Ta box met du temps à répondre : quelqu'un télécharge, ou elle a besoin d'être redémarrée.") }
            : what == vv::Verdict::line && rows[0].is.ms < 0 ? std::pair { tx("Ta ligne est irrégulière"), tx("Ta box ne répond pas au test : ça peut venir d'elle ou d'Internet. Coupe les téléchargements, redémarre-la, puis refais le test.") }
            : what == vv::Verdict::line ? std::pair { tx("Ta ligne est irrégulière"), tx("Chez toi tout va bien, c'est après la box. Coupe les téléchargements et les vidéos. Si ça dure, appelle ton opérateur.") }
            : what == vv::Verdict::far ? std::pair { tx("Stable, mais loin"), tx("Ta connexion tient bien. Dans tes jeux, choisis la région la plus proche de ") + city + "." }
                                       : std::pair { tx("Ta connexion est bonne"), tx("Dans tes jeux, choisis la région de ") + city + tx(". Si ça lague quand même, c'est le serveur du jeu ou tes FPS.") };
        title.setText(said.first, juce::dontSendNotification);
        note.setText(said.second, juce::dontSendNotification);
        go.setButtonText(running() ? tx("Arrêter") : best >= 0 ? tx("Refaire le test") : tx("Tester ma connexion"));
        repaint();
    }

    juce::PropertiesFile& props;
    std::array<Line, 6> rows {{ { "home", {}, {}, {} }, { "paris", {}, {}, {} }, { "london", {}, {}, {} }, { "frankfurt", {}, {}, {} }, { "stockholm", {}, {}, {} }, { "virginia", {}, {}, {} } }};
    vv::Way way = vv::Way::unknown;
    vv::Verdict what = vv::Verdict::offline;
    std::shared_ptr<std::atomic<bool>> quit;  // the test under way (null: none), and how to end it
    Pill go { "", Pill::Look::grad };
    juce::Label title, note;
    juce::Rectangle<int> left, right;
};
}
