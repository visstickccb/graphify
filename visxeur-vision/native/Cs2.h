#pragma once
#include "GamesPage.h"
#include "Moments.h"
#include <optional>

namespace vv
{
// What Counter-Strike 2 says of the round, the way Valve made for it ("Game State Integration", the one of tournament screens and of keyboards
// that light up): a small text file in the game's folder asks CS2 to write to this PC. Nothing is read in the game nor changed in it, and only
// this very PC can write here, with the key of that file
class Cs2 : private juce::Thread
{
public:
    explicit Cs2(juce::PropertiesFile& p) : juce::Thread("CS2"), props(p) {}
    ~Cs2() override { stop(); }

    std::function<void(const GameSays&)> onSay;  // on the UI thread, when it changes

    static juce::File file()  // {}: CS2 is not on this PC
    {
        const auto cfg = ui::inSteam("Counter-Strike Global Offensive/game/csgo/cfg");
        return cfg == juce::File() ? cfg : cfg.getChildFile("gamestate_integration_vxoptic.cfg");
    }

    bool isOn() const { return listener != nullptr; }
    // It wrote a moment ago (every 30 s at least while it runs)
    bool talks() const { return isOn() && seen.load() > 0 && juce::Time::currentTimeMillis() - seen.load() < 45000; }

    bool start()
    {
        if (isOn()) return true;
        if (props.getValue("cs2Key").isEmpty()) props.setValue("cs2Key", juce::Uuid().toString());
        key = props.getValue("cs2Key");
        auto s = std::make_unique<juce::StreamingSocket>();
        for (port = kPort; port < kPort + 10; ++port)
        {
            if (!s->createListener(port, "127.0.0.1")) continue;
            listener = std::move(s);
            startThread();
            return true;
        }
        return false;
    }

    void stop()
    {
        if (!isOn()) return;
        signalThreadShouldExit();
        listener->close();
        stopThread(5000);
        listener = nullptr;
        seen = 0;
    }

    // False: the folder refuses it
    bool write() const
    {
        const auto f = file();
        if (f == juce::File()) return false;
        const juce::String wanted = "\"VX Optic\"\n{\n\t\"uri\"\t\t\"http://127.0.0.1:" + juce::String(port) + "\"\n\t\"timeout\"\t\"1.1\"\n\t\"buffer\"\t\"0.1\"\n\t\"throttle\"\t\"0.1\"\n\t\"heartbeat\"\t\"30.0\"\n"
                                    "\t\"auth\"\n\t{\n\t\t\"token\"\t\"" + key + "\"\n\t}\n"
                                    "\t\"data\"\n\t{\n\t\t\"provider\"\t\"1\"\n\t\t\"map\"\t\"1\"\n\t\t\"player_id\"\t\"1\"\n\t\t\"player_state\"\t\"1\"\n\t}\n}\n";
        return f.loadFileAsString() == wanted || f.replaceWithText(wanted, false, false, "\n");
    }

    // What one message says. {}: not from the game
    static std::optional<GameSays> read(const juce::String& text, const juce::String& key)
    {
        if (key.isEmpty() || !text.contains(key)) return {};  // before it is parsed: any web page can send something here, and "[[[[…" would fill the stack
        const auto v = juce::JSON::parse(text);
        if (v["auth"]["token"].toString() != key) return {};
        const auto& map = v["map"];
        const auto& player = v["player"];
        const auto id = player["steamid"].toString();
        GameSays s;
        s.mine = id.isNotEmpty() && id == v["provider"]["steamid"].toString();
        s.alive = (int) player["state"]["health"] > 0;
        s.kills = (int) player["state"]["round_kills"];
        // Where one comes back at once, a "round" is the whole game
        s.rounds = map["phase"].toString() == "live" && player["activity"].toString() != "menu"
                   && !juce::StringArray { "deathmatch", "gungameprogressive", "training", "custom" }.contains(map["mode"].toString());
        return s;
    }

private:
    static constexpr int kPort = 47830;

    void run() override
    {
        write();
        std::optional<GameSays> last;
        while (!threadShouldExit())
        {
            const std::unique_ptr<juce::StreamingSocket> s(listener->waitForNextConnection());
            if (s == nullptr) { wait(100); continue; }
            const auto said = read(receive(*s), key);
            if (!said.has_value()) continue;
            seen = juce::Time::currentTimeMillis();
            // Money, bullets, armour: most messages change nothing here
            if (last.has_value() && last->mine == said->mine && last->alive == said->alive && last->rounds == said->rounds && last->kills == said->kills) continue;
            last = said;
            juce::MessageManager::callAsync([f = onSay, said = *said] { if (f) f(said); });
        }
    }

    // The text of one message, answered at once: the game waits for it before the next one
    juce::String receive(juce::StreamingSocket& s) const
    {
        std::string in;
        size_t head = std::string::npos, size = 0;
        for (const auto end = juce::Time::getMillisecondCounter() + 1000; head == std::string::npos || in.size() < head + 4 + size;)
        {
            const int ready = s.waitUntilReady(true, 200);
            if (ready < 0 || threadShouldExit() || in.size() > 65536 || juce::Time::getMillisecondCounter() > end) return {};
            if (ready == 0) continue;
            char some[4096];
            const int n = s.read(some, sizeof some, false);
            if (n <= 0) return {};
            in.append(some, (size_t) n);
            if (head != std::string::npos || (head = in.find("\r\n\r\n")) == std::string::npos) continue;
            for (auto& l : juce::StringArray::fromLines(juce::String::fromUTF8(in.data(), (int) head)))
                if (l.startsWithIgnoreCase("Content-Length:")) size = (size_t) juce::jlimit(0, 65536, l.fromFirstOccurrenceOf(":", false, false).getIntValue());
        }
        static constexpr char ok[] = "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
        s.write(ok, (int) sizeof ok - 1);
        return juce::String::fromUTF8(in.data() + head + 4, (int) size);
    }

    juce::PropertiesFile& props;
    std::unique_ptr<juce::StreamingSocket> listener;
    juce::String key;
    int port = kPort;
    std::atomic<juce::int64> seen { 0 };
};
} // namespace vv

namespace ui
{
// On the game's page, for CS2: the clip and the replay that come by themselves
struct Cs2Panel : GamesPage::Extra
{
    Cs2Panel(const vv::Cs2& c, juce::PropertiesFile& p, std::function<void()> set) : Extra(104), cs2(c), props(p)
    {
        for (auto& [s, name] : switches())
        {
            s->onClick = [this, s = s, name = name, set] { props.setValue(name, s->getToggleState()); set(); refresh(); };
            addAndMakeVisible(s);
        }
        death.detail = tx("Tu la revois au ralenti en attendant la manche suivante.");
    }
    void refresh() override
    {
        const bool here = vv::Cs2::file() != juce::File();
        clip.detail = !here ? tx("CS2 n'est pas trouvé sur ce PC.") : cs2.talks() ? tx("Branché : CS2 prévient VX Optic.")
                      : cs2.isOn() ? tx("Prêt. Si CS2 est déjà ouvert, relance-le.") : tx("Par la voie officielle de Valve, sans toucher au jeu.");
        for (auto& [s, name] : switches())
        {
            s->setToggleState(here && props.getBoolValue(name), juce::dontSendNotification);
            s->setEnabled(here);
            s->setAlpha(here ? 1.0f : 0.4f);
            s->repaint();
        }
    }
    void resized() override
    {
        auto r = getLocalBounds();
        for (auto* s : { &clip, &death }) s->setBounds(r.removeFromTop(getHeight() / 2).withSizeKeepingCentre(r.getWidth(), 36));
    }

private:
    std::array<std::pair<Switch*, const char*>, 2> switches() { return { { { &clip, "cs2Clip" }, { &death, "cs2Killcam" } } }; }
    const vv::Cs2& cs2;
    juce::PropertiesFile& props;
    Switch clip { tx("3 kills ou plus : le clip se garde tout seul") }, death { tx("Killcam dès que tu meurs") };
};
} // namespace ui
