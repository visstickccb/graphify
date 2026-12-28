#pragma once
#include "Apo.h"
#include "Platform.h"
#include "Theme.h"
#include <optional>

namespace ui
{
// The values of a big equalizer (vx::Boost), with a name: a ready-made setting, a saved one
struct BoostSet
{
    using Bands = std::array<float, vx::kBoost>;
    juce::String name;
    float pre = 0.0f;
    bool safe = false;
    Bands db {}, hz {}, q {};

    BoostSet() { std::copy(std::begin(vx::kBoostHz), std::end(vx::kBoostHz), hz.begin()); q.fill(1.0f); }
    BoostSet(const char* n, float level, bool held, const Bands& gains) : BoostSet() { name = tx(n); pre = level; safe = held; db = gains; }
    explicit BoostSet(const vx::Boost& b) : pre(b.pre.load()), safe(b.safe.load())
    {
        for (size_t i = 0; i < vx::kBoost; ++i) { db[i] = b.db[i].load(); hz[i] = b.hz[i].load(); q[i] = b.q[i].load(); }
    }
    explicit BoostSet(const juce::var& v) : BoostSet()
    {
        name = v["n"].toString();
        pre = decibels(v["p"]);
        safe = v["s"];
        for (int i = 0; i < vx::kBoost; ++i) { db[(size_t) i] = decibels(v["g"][i]); hz[(size_t) i] = hertz(v["h"][i]); q[(size_t) i] = width(v["q"][i]); }
    }
    juce::var toVar() const
    {
        auto* o = new juce::DynamicObject();
        o->setProperty("n", name);
        o->setProperty("p", pre);
        o->setProperty("s", safe);
        for (auto [key, from] : { std::pair { "g", &db }, { "h", &hz }, { "q", &q } })
        {
            juce::Array<juce::var> a;
            for (float x : *from) a.add(x);
            o->setProperty(key, a);
        }
        return juce::var(o);
    }
    void put(vx::Boost& b) const
    {
        b.pre.store(pre);
        b.safe.store(safe);
        for (size_t i = 0; i < vx::kBoost; ++i) { b.db[i].store(db[i]); b.hz[i].store(hz[i]); b.q[i].store(q[i]); }
    }
    bool sounds(const BoostSet& o) const  // the same, whatever the name
    {
        const auto near = [](const Bands& a, const Bands& b) { return std::equal(a.begin(), a.end(), b.begin(), [](float x, float y) { return std::abs(x - y) < 0.01f; }); };
        return std::abs(pre - o.pre) < 0.01f && safe == o.safe && near(db, o.db) && near(hz, o.hz) && near(q, o.q);
    }

    static float decibels(double v) { return (float) juce::jlimit(-30.0, 30.0, v); }
    static float hertz(double v) { return (float) juce::jlimit(10.0, 20000.0, v); }
    static float width(double v) { return (float) juce::jlimit(0.1, 10.0, v); }
};

// What the PC plays, through the big equalizer: keeps the files of Equalizer APO (Apo.h) as the settings say, and knows what stands in the way
class GameSound
{
public:
    enum class State { missing, elsewhere, refused, peace, cut, ready };
    vx::Boost boost;

    explicit GameSound(juce::PropertiesFile& p) : props(p)
    {
        const auto kept = juce::JSON::parse(props.getValue("gameEq"));
        (kept.isObject() ? BoostSet(kept) : bassBoost()).put(boost);
        boost.on.store(props.getBoolValue("gameOn", false));
        inGame = props.getBoolValue("gameFull", false);
        look();
    }
    ~GameSound() { write(false); }  // the app is closed: the PC sounds as before

    static BoostSet bassBoost() { return { "Bass boost", 0.0f, true, { 0, 4, 9, 11, 8, 2, -1, -1, 0, 2, 3, 2, 0 } }; }

    // Footsteps and reloads live around 2 to 5 kHz, shots and engines under 100 Hz. The level goes down as much as the bells go up: nothing is cut flat
    static BoostSet steps() { return { "Entendre les pas", -7.0f, true, { -10, -10, -9, -7, -2, 1, 0, 1, 5, 5, 1, -2, -4 } }; }

    void save()
    {
        props.setValue("gameEq", juce::JSON::toString(BoostSet(boost).toVar(), true));
        props.setValue("gameOn", boost.on.load());
        props.setValue("gameFull", inGame);
    }
    void reset()
    {
        boost.on.store(false);
        bassBoost().put(boost);
        inGame = false;
    }

    // 30 times a second. A slider that moves is written 10 times a second at most, and nothing is when nothing changed
    void tick(bool allowed)
    {
        if (++ticks % 30 == 0) full = inGame && vx::fullScreen();
        if (ticks % 3 == 0) write(allowed && (full || !inGame));
    }

    // What the page says. Peace can be opened, a device ticked or the engine installed at any time
    State look()
    {
        const auto place = vx::apoPlace();
        folder = place.config.empty() ? juce::File() : juce::File(juce::String::fromUTF8(place.config.c_str()));
        if (folder == juce::File()) return now = State::missing;
        const auto config = read("config.txt");
        return now = refused                                             ? State::refused
                   : !place.here                                         ? State::elsewhere
                   : vx::apo::peaceIsOn(config, read("peace.txt"))       ? State::peace
                   : vx::apo::peaceIsCut(config)                         ? State::cut
                                                                         : State::ready;
    }
    State state() const { return now; }
    bool waits() const { return inGame && !full; }
    bool inGame = false;  // only while something fills the screen: music keeps its own sound on the desktop
    void peace(bool on) { put("config.txt", vx::apo::withPeace(read("config.txt"), on)); }

private:
    std::string read(const char* name) const
    {
        juce::MemoryBlock b;
        folder.getChildFile(name).loadFileAsData(b);
        return { (const char*) b.getData(), b.getSize() };
    }
    // The file as a whole or not at all: the engine reads it as soon as it changes
    void put(const char* name, const std::string& text) { refused = !folder.getChildFile(name).replaceWithData(text.data(), text.size()); }

    void write(bool allowed)
    {
        const bool on = allowed && boost.on.load();
        const BoostSet set(boost);
        const bool same = wasOn == on && (!on || set.sounds(was));
        if (folder == juce::File() || (same && !(on && ticks % 60 == 0))) return;
        if (!same)
        {
            const auto file = folder.getChildFile("visxeur.txt");
            if (on || file.existsAsFile()) put("visxeur.txt", vx::apo::text(boost, on));
            wasOn = on;
            was = set;
        }
        if (!on || refused) return;
        const auto config = read("config.txt");  // every 2 s too: another program may have written it again
        const auto wanted = vx::apo::joined(config);
        if (wanted != config && config.find('\0') == std::string::npos) put("config.txt", wanted);
    }

    juce::PropertiesFile& props;
    juce::File folder;
    State now = State::missing;
    std::optional<bool> wasOn;  // nothing written yet: what a crash left on is switched off
    BoostSet was;
    int ticks = 0;
    bool refused = false, full = false;
};
} // namespace ui
