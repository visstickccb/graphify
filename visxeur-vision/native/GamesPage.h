#pragma once
#include "ClipEditor.h"
#include "Account.h"
#include "Display.h"
#include "Forum.h"
#include "Games.h"
#include "Sens.h"
#include "Screens.h"
#include "WeekPage.h"

namespace ui
{
inline juce::File steamFolder()
{
#if JUCE_WINDOWS
    return juce::WindowsRegistry::getValue("HKEY_CURRENT_USER\\Software\\Valve\\Steam\\SteamPath");
#else
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Steam");
#endif
}
// A file or folder of a game of Steam, on whichever drive it is. {}: not here
inline juce::File inSteam(const juce::String& path)
{
    const auto steam = steamFolder();
    if (!steam.isDirectory()) return {};
    auto libraries = vv::steamLibraries(steam.getChildFile("steamapps/libraryfolders.vdf").loadFileAsString().toStdString());
    libraries.push_back(steam.getFullPathName().toStdString());
    for (auto& l : libraries)
        if (const auto folder = juce::String::fromUTF8(l.c_str()); juce::File::isAbsolutePath(folder))
            if (const auto f = juce::File(folder).getChildFile("steamapps/common/" + path); f.exists()) return f;
    return {};
}

// Where each game keeps its settings. On Linux builds: the same folders under ~/.config, to try the page
inline juce::File gameFile(const juce::String& game, vv::Format f)
{
    const auto roaming = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
#if JUCE_WINDOWS
    const auto local = juce::File::getSpecialLocation(juce::File::windowsLocalAppData);
#else
    const auto local = roaming;
#endif
    auto newest = [](const juce::Array<juce::File>& accounts, const juce::StringArray& inside)  // one folder per account: the one that played last
    {
        juce::File last;
        for (auto& account : accounts)
            for (auto& name : inside)
                if (const auto f = account.getChildFile(name); f.getLastModificationTime() > last.getLastModificationTime()) last = f;
        return last;
    };
    if (game == "Apex Legends") return juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("Saved Games/Respawn/Apex/local/settings.cfg");
    if (game == "Valorant") return newest(local.getChildFile("VALORANT/Saved/Config").findChildFiles(juce::File::findDirectories, false), { "Windows/RiotUserSettings.ini", "WindowsClient/RiotUserSettings.ini" });
    if (game == "GTA V Legacy") return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Rockstar Games/GTA V/settings.xml");
    if (f == vv::Format::minecraft) return roaming.getChildFile(".minecraft/options.txt");
    if (f == vv::Format::gta) return roaming.getChildFile("CitizenFX/gta5_settings.xml");
    if (f == vv::Format::fivem) return roaming.getChildFile("CitizenFX/fivem.cfg");
    if (f == vv::Format::ini) return local.getChildFile("FortniteGame/Saved/Config/WindowsClient/GameUserSettings.ini");
    if (f == vv::Format::roblox) return local.getChildFile("Roblox/GlobalBasicSettings_13.xml");
    if (f == vv::Format::source || f == vv::Format::convar)
        return newest(steamFolder().getChildFile("userdata").findChildFiles(juce::File::findDirectories, false), { f == vv::Format::source ? "730/local/cfg/cs2_video.txt" : "730/local/cfg/cs2_user_convars_0_slot0.vcfg" });
    return inSteam("Rust/cfg/client.cfg");
}

// A game's settings files: what they say, and what VX Optic changed in them. Written while the game is closed, and given back to the byte
struct GameFiles
{
    juce::String game, exe;
    juce::PropertiesFile& props;

    bool read(vv::Format f, std::string& out, bool& wide) const
    {
        juce::MemoryBlock b;
        if (!gameFile(game, f).loadFileAsData(b)) return false;
        const auto* d = static_cast<const juce::uint8*>(b.getData());
        wide = b.getSize() >= 2 && d[0] == 0xff && d[1] == 0xfe;  // Unreal writes UTF-16 when a name in the file has accents
        out = wide ? juce::String::createStringFromData(b.getData(), (int) b.getSize()).toStdString() : std::string(static_cast<const char*>(b.getData()), b.getSize());
        return true;
    }

    juce::String key(const juce::String& part) const { return "tune" + game + part; }
    std::vector<vv::Given> kept(const juce::String& part) const
    {
        std::vector<vv::Given> out;
        for (auto& line : juce::StringArray::fromLines(props.getValue(key(part))))
            if (const auto p = juce::StringArray::fromTokens(line, "\t", ""); p.size() == 3) out.push_back({ p[0].toStdString(), p[1].toStdString(), p[2].toStdString() });
        return out;
    }
    void keep(const juce::String& part, const std::vector<vv::Given>& given)
    {
        juce::StringArray lines;
        for (auto& g : given) lines.add(juce::String(g.key) + "\t" + juce::String(g.before) + "\t" + juce::String(g.after));
        if (lines.isEmpty()) props.removeValue(key(part)); else props.setValue(key(part), lines.joinIntoString("\n"));
        props.saveIfNeeded();
    }

    // What was changed before goes back first, so the player's own values are never lost. Nothing wanted: it stops there.
    // Answers what to say, and whether it went wrong
    std::pair<juce::String, bool> set(vv::Format f, const juce::String& part, const std::vector<vv::Tweak>& wanted)
    {
        for (auto& p : vv::runningPrograms())
            if (p.startsWith(exe)) return { tx("Ferme d'abord le jeu : il réécrit ses réglages en se fermant."), true };
        std::string was;
        bool wide = false;
        if (!read(f, was, wide)) return {};
        const auto old = kept(part);
        std::vector<vv::Given> given;
        auto now = vv::giveBack(was, f, old);
        if (!wanted.empty()) now = vv::tune(now, f, wanted, given);
        if (now == was && wanted.empty()) { keep(part, {}); return {}; }
        if (now == was) return { tx("Déjà réglé comme ça dans le jeu."), false };
        const auto file = gameFile(game, f);
        const auto copy = props.getFile().getSiblingFile("jeux").getChildFile(game + " " + file.getFileName());  // the file as it was before VX Optic ever touched it
        if (!copy.existsAsFile()) { copy.getParentDirectory().createDirectory(); file.copyFileTo(copy); }
        keep(part, given);  // before the file: whatever happens next, the player's values are known
        if (!(wide ? file.replaceWithText(juce::String::fromUTF8(now.c_str()), true, true, nullptr) : file.replaceWithData(now.data(), now.size())))
        {
            keep(part, old);
            return { tx("Windows n'a pas laissé changer le fichier du jeu (il est peut-être en lecture seule)."), true };
        }
        return { wanted.empty() ? tx("Tes réglages d'avant sont revenus.") : tx("C'est fait. Lance le jeu pour le voir."), false };
    }
};

// Lighter graphics for a game, and its FOV or its frame limit
struct TunePanel : juce::Component
{
    TunePanel(const vv::GameTune& g, juce::PropertiesFile& p) : game(g), files { g.name, g.exe, p }
    {
        styleLabel(note, 12.5f, muted, false, juce::Justification::topLeft);
        note.setMinimumHorizontalScale(1.0f);
        note.setBorderSize({});
        potato.detail = tx("Ombres, effets et textures au plus léger");
        potato.onClick = [this] { set(game.format, "potato", potato.getToggleState() ? game.potato : std::vector<vv::Tweak>()); };
        for (auto* c : std::initializer_list<juce::Component*> { &note, &potato }) addAndMakeVisible(c);
        if (game.answers.empty()) return;
        juce::StringArray answers { tx("Le mien") };
        for (auto* a : game.answers) answers.add(a);
        choice = std::make_unique<Choice>(game.format == vv::Format::roblox ? "FPS max" : "FOV", answers, [this](int i) { choose(i); });
        choice->label.setBorderSize({});  // in line with the texts above
        addAndMakeVisible(*choice);
    }

    void choose(int i)
    {
        set(game.choiceFormat, "choice", i > 0 ? std::vector<vv::Tweak> { { game.choice, game.answers[(size_t) i - 1], true } } : std::vector<vv::Tweak>());
    }

    void refresh(const juce::String& said = {}, bool bad = false)
    {
        std::string file;
        bool wide = false;
        const bool here = files.read(game.format, file, wide);
        size_t at = 0, length = 0;
        const auto given = files.kept("potato");
        potato.setToggleState(here && std::any_of(given.begin(), given.end(), [&](auto& g) { return vv::stillOurs(file, game.format, g, at, length); }), juce::dontSendNotification);
        potato.setEnabled(here);
        if (choice != nullptr)
        {
            const bool there = files.read(game.choiceFormat, file, wide);
            int now = there ? 0 : -1;
            if (there && vv::findValue(file, game.choiceFormat, game.choice, at, length))
                for (size_t i = 0; i < game.answers.size(); ++i)
                    if (vv::sameValue(file.substr(at, length), game.answers[i])) now = (int) i + 1;
            choice->set(now);
            choice->setEnabled(there);
        }
        for (auto* c : std::initializer_list<juce::Component*> { &potato, choice.get() }) if (c != nullptr) c->setAlpha(c->isEnabled() ? 1.0f : 0.4f);
        note.setColour(juce::Label::textColourId, bad ? hot : muted);
        note.setText(said.isNotEmpty() ? said
                     : !here ? tx("Ses réglages ne sont pas encore sur ce PC : lance le jeu une fois, puis reviens ici.")
                     : tx(game.note), juce::dontSendNotification);
    }

    int height() const { return choice != nullptr ? 128 : 84; }
    void resized() override
    {
        auto r = getLocalBounds();
        potato.setBounds(r.removeFromTop(44).withSizeKeepingCentre(r.getWidth(), 38));
        if (choice != nullptr) choice->setBounds(r.removeFromTop(44).withSizeKeepingCentre(r.getWidth(), 36));
        note.setBounds(r.withTrimmedTop(2));
    }

    std::function<void()> onSet;
    const vv::GameTune& game;
    Switch potato { tx("Mode potato") };
    std::unique_ptr<Choice> choice;
    juce::Label note;

private:
    void set(vv::Format f, const juce::String& part, const std::vector<vv::Tweak>& wanted) { const auto [said, bad] = files.set(f, part, wanted); refresh(said, bad); if (onSet) onSet(); }
    GameFiles files;
};

// "Aim here as in another game": its sensitivity is read in its settings file, turned into this one's number, and written here or given to type in
struct SensPanel : juce::Component
{
    SensPanel(const vv::SensGame& g, juce::PropertiesFile& p) : game(g), props(p)
    {
        styleLabel(note, 13.5f, text, true);
        note.setMinimumHorizontalScale(1.0f);
        note.setBorderSize({});
        momentary(copy);
        copy.onClick = [this] { menu(); };
        for (auto* c : std::initializer_list<juce::Component*> { &note, &copy }) addAndMakeVisible(c);
    }

    void refresh(const juce::String& said = {}, bool bad = false)
    {
        const double now = valueIn(game);
        note.setColour(juce::Label::textColourId, bad ? hot : text);
        note.setText(said.isNotEmpty() ? said
                     : now <= 0 ? tx("Ta sensi, la même que dans un autre jeu")
                     : tx("Ta sensi : ") + shown(game, now) + (&game == rust() ? tx(", avec un FOV de ") + juce::String(rustFov()) : juce::String()), juce::dontSendNotification);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        copy.setBounds(r.removeFromRight(214).withSizeKeepingCentre(214, 38));
        note.setBounds(r.withTrimmedRight(12));
    }

    double valueIn(const vv::SensGame& g) const { return numberIn(g, g.key); }
    void write(const std::vector<vv::Tweak>& wanted) { const auto [said, bad] = filesOf(game).set(game.format, "sens", wanted); refresh(said, bad); }
    const vv::SensGame& game;

private:
    static const vv::SensGame* rust() { return &vv::sensGames().front(); }
    static juce::String shown(const vv::SensGame& g, double value)
    {
        const juce::String s(vv::rounded(g, value), g.decimals);
        return g.decimals > 0 ? s.trimCharactersAtEnd("0").trimCharactersAtEnd(".") : s;
    }
    GameFiles filesOf(const vv::SensGame& g) const { return { g.name, g.exe, props }; }

    double numberIn(const vv::SensGame& g, const char* key) const
    {
        std::string file;
        bool wide = false;
        size_t at = 0, length = 0;
        double value = 0;
        return *key != 0 && filesOf(g).read(g.format, file, wide) && vv::findValue(file, g.format, key, at, length) && vv::isNumber(file.substr(at, length), value) && value > 0 && value < 1000 ? value : 0;
    }
    double rustFov() const { const double fov = numberIn(*rust(), "graphics.fov"); return fov > 0 ? fov : 75; }  // 75: the game's own

    // Our number is still in the file: the one from before, to put it back
    juce::String before() const
    {
        std::string file;
        bool wide = false;
        size_t at = 0, length = 0;
        if (const auto given = filesOf(game).kept("sens"); !given.empty() && filesOf(game).read(game.format, file, wide) && vv::stillOurs(file, game.format, given[0], at, length)) return given[0].before;
        return {};
    }

    void menu()
    {
        juce::PopupMenu m;
        std::vector<std::pair<const vv::SensGame*, double>> list;
        for (auto& g : vv::sensGames())
            if (const double value = valueIn(g); value > 0 && &g != &game)
            {
                list.push_back({ &g, vv::sameAim(g, value, game, rustFov()) });
                m.addItem((int) list.size(), tx("Comme dans ") + g.name + " (" + shown(g, value) + tx(") : ") + shown(game, list.back().second) + tx(" ici"));
            }
        if (list.empty()) m.addItem(-1, tx("Rust, CS2, Apex ou Valorant : aucun autre sur ce PC"), false);
        m.addSeparator();
        if (const auto mine = before(); mine.isNotEmpty()) m.addItem(100, tx("Remettre ma sensi d'avant") + " (" + mine + ")");
        m.addItem(101, tx("Trouver la mienne : une minute de tirs, en ligne"));
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&copy).withStandardItemHeight(32), [self = juce::Component::SafePointer<SensPanel>(this), list](int r)
        {
            if (self == nullptr || r <= 0) return;
            if (r == 101) { juce::URL(juce::String(vx::Account::site) + "/visxeur/" + tx("sensi")).launchInDefaultBrowser(); return; }
            if (r == 100) return self->write({});
            const auto value = shown(self->game, list[(size_t) r - 1].second);
            if (self->game.writes && self->valueIn(self->game) > 0) return self->write({ { self->game.key, value.toStdString(), true } });
            juce::SystemClipboard::copyTextToClipboard(value);
            self->refresh(tx("C'est copié : mets ") + value + tx(" dans les réglages de ") + self->game.name + ".");
        });
    }

    juce::PropertiesFile& props;
    juce::Label note;
    Pill copy { tx("Comme dans un autre jeu…"), Pill::Look::plain };
};

// A game of this PC
struct Game { juce::String program, name, path; juce::Image icon; juce::Colour tint; };  // program: what vv::gameKey says

inline const vv::GameTune* tuneOf(const juce::String& program)
{
    for (auto& t : vv::gameTunes()) if (program == t.exe) return &t;
    return nullptr;
}

// The main colour of an icon, for what is drawn around it
inline juce::Colour tintOf(const juce::Image& icon)
{
    float red = 0, green = 0, blue = 0, all = 0;
    for (int y = 0; y < icon.getHeight(); y += 2)
        for (int x = 0; x < icon.getWidth(); x += 2)
        {
            const auto c = icon.getPixelAt(x, y);
            const float w = c.getFloatAlpha() * c.getSaturation() * c.getBrightness();
            red += w * c.getFloatRed(); green += w * c.getFloatGreen(); blue += w * c.getFloatBlue(); all += w;
        }
    if (all < 12.0f) return juce::Colour(0xffb8c0cc);  // black and white
    const auto c = juce::Colour::fromFloatRGBA(red / all, green / all, blue / all, 1.0f);
    return c.withBrightness(juce::jmax(0.75f, c.getBrightness()));
}

// The games of this PC: those Windows saw running, those whose settings file is here, those played, added or linked. Reads the disk: never from the window's own thread
inline std::vector<Game> gamesHere(const juce::StringArray& mine, const juce::StringArray& linked, const juce::StringArray& hidden)
{
    std::vector<Game> out;
    auto add = [&](const juce::String& exe, juce::String name, const juce::String& path)
    {
        const auto program = vv::gameKey(exe);
        if (program.isEmpty() || (hidden.contains(program) && !linked.contains(program))) return;
        if (const auto* t = tuneOf(program)) name = t->name;
        for (auto& g : out) if (g.program == program) { if (g.path.isEmpty()) g.path = path; return; }
        out.push_back({ program, name, path, {}, {} });
    };
    for (auto& path : vv::windowsGames())
        if (const juce::File f(path); f.existsAsFile() && !vv::notAGame(f.getFileName().toStdString())) add(f.getFileName(), raw(vv::gameNamed(path.toStdString()).c_str()), path);
    for (auto& line : mine)
        if (const auto t = juce::StringArray::fromTokens(line, "|", ""); t.size() == 3) add(t[0], t[1], t[2]);
    for (auto& t : vv::gameTunes())
        if (gameFile(t.name, t.format).existsAsFile() || gameFile(t.name, t.choiceFormat).existsAsFile()) add(t.exe, t.name, {});
    for (auto& p : linked) add(p, raw(vv::gameNamed(p.toStdString()).c_str()), {});
    for (auto& g : out)
    {
        if (g.path.isNotEmpty()) g.icon = vv::programIcon(g.path);
        g.tint = g.icon.isValid() ? tintOf(g.icon) : juce::Colour::fromHSV((float) (g.name.hashCode() & 0xff) / 256.0f, 0.5f, 0.95f, 1.0f);
    }
    return out;
}

inline void drawGame(juce::Graphics& g, const Game& game, juce::Rectangle<float> box)
{
    g.setOpacity(1.0f);
    if (game.icon.isValid()) { g.drawImage(game.icon, box, juce::RectanglePlacement::centred); return; }
    g.setColour(game.tint.withAlpha(0.18f));
    g.fillRoundedRectangle(box, corner(box.getWidth() * 0.26f));
    g.setColour(game.tint);
    g.setFont(font(box.getHeight() * 0.5f, true));
    g.drawText(game.name.substring(0, 1).toUpperCase(), box, juce::Justification::centred, false);
}

// One line of the list: its icon, its name, and what is set for it
struct GameRow : juce::Button
{
    GameRow(const Game& g, const juce::String& l, bool set) : juce::Button(g.name), game(g), line(l), linked(set) {}
    void buttonStateChanged() override { feel.changed(); }
    void paintButton(juce::Graphics& g, bool, bool) override
    {
        g.addTransform(feel.press(0.02f));
        auto r = getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(juce::Colours::white.withAlpha(0.06f * feel.over).overlaidWith(cyan.withAlpha(0.16f * feel.on)));
        g.fillRoundedRectangle(r, corner(14.0f));
        r = r.reduced(10.0f, 8.0f);
        const float size = r.getHeight() * (1.0f + 0.06f * feel.over);
        drawGame(g, game, r.removeFromLeft(r.getHeight()).withSizeKeepingCentre(size, size));
        r.removeFromLeft(12.0f);
        g.setColour(ui::text);
        g.setFont(font(14.5f, true));
        g.drawText(game.name, r.removeFromTop(r.getHeight() * 0.54f), juce::Justification::bottomLeft, true);
        g.setColour(linked ? cyan : muted);
        g.setFont(font(12.0f));
        g.drawText(line, r, juce::Justification::topLeft, true);
    }
    const Game game;
    const juce::String line;
    const bool linked;
    Feel feel { *this };
};

// What changes with the game, shown: a click opens the choices
struct PickCard : juce::Button
{
    PickCard(const char* i, const juce::String& label) : juce::Button(label), icon(i) {}
    void buttonStateChanged() override { feel.changed(); }
    void paintButton(juce::Graphics& g, bool, bool) override
    {
        g.addTransform(feel.press(0.03f));
        auto r = getLocalBounds().toFloat().reduced(1.0f);
        const bool set = value.isNotEmpty();
        juce::Path round;
        round.addRoundedRectangle(r, corner(16.0f));
        g.setColour(juce::Colours::white.withAlpha(0.05f + 0.04f * feel.over));
        g.fillPath(round);
        auto words = r.removeFromBottom(56.0f).reduced(14.0f, 8.0f);
        {
            juce::Graphics::ScopedSaveState s(g);
            g.reduceClipRegion(round);
            g.reduceClipRegion(r.toNearestInt());
            if (set && draw) draw(g, r);
            else drawIcon(g, icon, r.withSizeKeepingCentre(34.0f, 34.0f).translated(0.0f, -3.0f * feel.over), muted.withAlpha(0.45f + 0.4f * feel.over), 1.6f);
        }
        g.setColour(cyan.withAlpha(set ? 0.8f : 0.5f * feel.over));
        g.strokePath(round, juce::PathStrokeType(1.5f));
        drawIcon(g, locked ? "lock" : "right", words.removeFromRight(16.0f).withSizeKeepingCentre(15.0f, 15.0f).translated(locked ? 0.0f : 3.0f * feel.over, 0.0f), locked ? gradeFor(2).colour : muted, 1.6f);
        words.removeFromRight(8.0f);
        g.setColour(muted);
        g.setFont(font(12.0f, true));
        g.drawText(getButtonText(), words.removeFromTop(16.0f), juce::Justification::centredLeft, false);
        g.setColour(set ? ui::text : muted);
        g.setFont(font(15.0f, true));
        g.drawText(set ? value : tx("Ne rien changer"), words, juce::Justification::centredLeft, true);
    }
    const juce::String icon;
    juce::String value;
    std::function<void(juce::Graphics&, juce::Rectangle<float>)> draw;  // what was chosen
    bool locked = false;
    Feel feel { *this };
};

// A screen in this shape
inline void drawShape(juce::Graphics& g, const vv::Mode& m, juce::Rectangle<float> r)
{
    g.setGradientFill({ cyan.withAlpha(0.20f), r.getX(), r.getY(), cyan.withAlpha(0.03f), r.getX(), r.getBottom(), false });
    g.fillRect(r);
    const float ratio = (float) m.w / (float) juce::jmax(1, m.h), h = juce::jmin(r.getHeight() - 30.0f, (r.getWidth() - 40.0f) / juce::jmax(ratio, 1.78f));
    const auto wide = r.withSizeKeepingCentre(h * 1.78f, h), box = r.withSizeKeepingCentre(h * ratio, h);
    g.setColour(text.withAlpha(0.18f));
    g.drawRoundedRectangle(wide, 4.0f, 1.5f);
    g.setColour(cyan.withAlpha(0.22f));
    g.fillRoundedRectangle(box, 4.0f);
    g.setColour(cyan);
    g.drawRoundedRectangle(box, 4.0f, 2.0f);
    g.setColour(text);
    g.setFont(font(juce::jmin(24.0f, h * 0.36f), true));
    g.drawText(tx(vv::ratioOf(m.w, m.h)), box, juce::Justification::centred, false);
}

// "Jeux" tab: the games of this PC, and for each one what VX Optic puts on when it starts and takes off when it closes
struct GamesPage : juce::Component
{
    struct Set
    {
        juce::String filter, cross;
        vv::Mode mode;
        int dpi = 0;
        juce::String speed() const { return dpi > 0 ? juce::String(dpi) + " DPI" : juce::String(); }
        juce::String size() const { return mode.w > 0 ? sizeText(mode.w, mode.h) : juce::String(); }
        bool any() const { return filter.isNotEmpty() || cross.isNotEmpty() || mode.w > 0 || dpi > 0; }
    };
    enum What { itsFilter, itsCross, itsSize, itsDpi };

    GamesPage(juce::PropertiesFile& p) : props(p)
    {
        styleLabel(heading, 26.0f, text, true);
        heading.setText(tx("Jeux"), juce::dontSendNotification);
        styleLabel(sub, 13.5f, muted);
        sub.setText(tx("Choisis un jeu : tout se met en place quand tu le lances, et revient quand tu le fermes."), juce::dontSendNotification);
        for (auto* l : { &empty, &said }) { styleLabel(*l, 13.5f, muted, false, juce::Justification::topLeft); l->setMinimumHorizontalScale(1.0f); l->setBorderSize({}); }
        empty.setText(tx("Aucun jeu trouvé pour l'instant. Lance un jeu une fois et il apparaît ici, ou ajoute-le toi-même."), juce::dontSendNotification);
        momentary(add);
        add.onClick = [this] { if (onAdd) onAdd(); };
        momentary(week);
        remove.setTooltip(tx("Retirer de la liste"));
        remove.setAlpha(0.6f);
        remove.onClick = [this] { if (const auto* g = current(); g != nullptr && onRemove) onRemove(*g); };
        for (size_t i = 0; i < rows.size(); ++i) rows[i]->onClick = [this, i] { if (const auto* g = current(); g != nullptr && onPick) onPick((int) i, *g, *rows[i]); };
        view.setViewedComponent(&grid, false);
        view.setScrollBarsShown(true, false);
        view.setScrollBarThickness(6);
        for (auto* c : std::initializer_list<juce::Component*> { &heading, &sub, &week, &view, &add, &remove, &said }) addAndMakeVisible(c);
        addChildComponent(empty);
        for (auto& r : rows) addChildComponent(*r);
    }

    std::function<Set(const juce::String& program)> setFor;
    std::function<juce::StringArray()> linked;                       // every program something is linked to
    std::function<decltype(Week::games)()> played;                   // this week, with the names vv::gameOf gives
    std::function<void(int what, const Game&, juce::Component& from)> onPick;
    std::function<juce::Image(const juce::String& filter)> pictureOf;  // the game through it
    std::function<void(juce::Graphics&, const juce::String& cross, juce::Rectangle<float>)> drawCrosshair;
    std::function<void(const Game&)> onRemove;
    std::function<void()> onAdd;
    struct Extra : juce::Component { explicit Extra(int h) : tall(h) {} virtual void refresh() = 0; const int tall; };
    std::function<std::unique_ptr<Extra>(const juce::String& program)> extraFor;  // what this game alone can do

    // Looks again at what is on this PC, then shows it
    void refresh()
    {
        update();
        juce::Thread::launch([self = juce::Component::SafePointer<GamesPage>(this), n = ++looks, mine = lines("myGames"), hidden = lines("hiddenGames"), links = linked()]
        {
            auto found = std::make_shared<std::vector<Game>>(gamesHere(mine, links, hidden));
            juce::MessageManager::callAsync([self, n, found]
            {
                if (self == nullptr || self->looks != n) return;
                self->list = std::move(*found);
                self->looked = true;
                self->update();
            });
        });
    }

    // What is set changed, or the list
    void update()
    {
        lately = played();
        std::stable_sort(list.begin(), list.end(), [this](auto& a, auto& b)
        {
            const int x = secondsOf(a), y = secondsOf(b);
            return x != y ? x > y : a.name.compareNatural(b.name) < 0;
        });
        games.clear();
        for (auto& g : list)
        {
            const auto set = setFor(g.program);
            juce::StringArray on { tx(set.filter), tx(set.cross), set.size(), set.speed() };
            on.removeEmptyStrings();
            const int s = secondsOf(g);
            games.push_back(std::make_unique<GameRow>(g, set.any() ? on.joinIntoString(tx("  ·  ")) : s > 0 ? playTime(s) + tx(" cette semaine") : tx("Rien de réglé"), set.any()));
            games.back()->onClick = [this, program = g.program] { show(program); };
            grid.addAndMakeVisible(*games.back());
        }
        empty.setVisible(looked && list.empty());
        show(current() != nullptr || list.empty() ? chosen : list.front().program);
    }

    void show(const juce::String& program)
    {
        chosen = program;
        for (auto& row : games) row->setToggleState(row->game.program == chosen, juce::dontSendNotification);
        const auto* g = current();
        const auto* its = g != nullptr ? tuneOf(g->program) : nullptr;
        if (its == nullptr) tune = nullptr;
        else if (tune == nullptr || &tune->game != its)
        {
            addAndMakeVisible(*(tune = std::make_unique<TunePanel>(*its, props)));
            tune->onSet = [this] { if (sens != nullptr) sens->refresh(); };  // Rust turns faster with a wider FOV
        }
        if (tune != nullptr) tune->refresh();
        const auto* aim = g != nullptr ? vv::sensOf(g->program.toStdString()) : nullptr;
        if (aim == nullptr) sens = nullptr;
        else if (sens == nullptr || &sens->game != aim) addAndMakeVisible(*(sens = std::make_unique<SensPanel>(*aim, props)));
        if (sens != nullptr) sens->refresh();
        if (const auto now = g != nullptr ? g->program : juce::String(); now != extraOf && (extra = extraFor(extraOf = now)) != nullptr) addAndMakeVisible(*extra);
        if (extra != nullptr) extra->refresh();
        const auto set = g != nullptr ? setFor(g->program) : Set();
        rows[itsFilter]->value = tx(set.filter);
        rows[itsCross]->value = tx(set.cross);
        rows[itsSize]->value = set.size();
        rows[itsDpi]->value = set.speed();
        rows[itsFilter]->draw = nullptr;
        if (set.filter.isNotEmpty()) rows[itsFilter]->draw = [img = pictureOf(set.filter)](juce::Graphics& gr, juce::Rectangle<float> r) { gr.setOpacity(1.0f); gr.drawImage(img, r, juce::RectanglePlacement::fillDestination); };
        rows[itsCross]->draw = [this, name = set.cross](juce::Graphics& gr, juce::Rectangle<float> r) { drawCrosshair(gr, name, r); };
        rows[itsSize]->draw = [m = set.mode](juce::Graphics& gr, juce::Rectangle<float> r) { drawShape(gr, m, r); };
        rows[itsDpi]->draw = [n = set.dpi](juce::Graphics& gr, juce::Rectangle<float> r)
        {
            gr.setColour(cyan);
            gr.setFont(font(juce::jmin(40.0f, r.getWidth() * 0.27f), true));
            gr.drawText(juce::String(n), r, juce::Justification::centred, false);
        };
        for (auto& r : rows) { r->setVisible(g != nullptr && (r != rows[itsDpi] || hasMouse())); r->repaint(); }
        remove.setVisible(g != nullptr);
        said.setVisible(g != nullptr);
        if (g != nullptr)
        {
            juce::StringArray on;
            if (set.filter.isNotEmpty()) on.add(tx("le filtre « ") + tx(set.filter) + tx(" »"));
            if (set.cross.isNotEmpty()) on.add(tx("le réticule « ") + tx(set.cross) + tx(" »"));
            if (set.mode.w > 0) on.add(tx("ton écran en ") + set.size());
            if (set.dpi > 0) on.add(tx("ta souris à ") + set.speed());
            said.setColour(juce::Label::textColourId, set.any() ? text : muted);
            said.setText(set.any() ? tx("Quand tu lances ") + g->name + tx(" : ") + on.joinIntoString(", ") + tx(". Quand tu le fermes, tout revient comme avant.")
                                   : tx("Rien ne change encore quand tu lances ") + g->name + tx(". Choisis un filtre, un réticule ou une résolution."), juce::dontSendNotification);
        }
        resized();
        repaint();
    }

    void refreshExtra() { if (extra != nullptr && isShowing()) extra->refresh(); }
    void forget() { for (auto& r : rows) r->draw = nullptr; }  // out of sight: refresh() makes the pictures again

    void lock(bool on) { for (auto& r : rows) { r->locked = on; r->repaint(); } }

    // A game played or added: kept with its name. path: where it is, when it is known
    void remember(const juce::String& exe, const juce::String& name, const juce::String& path = {})
    {
        const auto program = vv::gameKey(exe);
        auto mine = lines("myGames"), hidden = lines("hiddenGames");
        const auto known = std::find_if(mine.begin(), mine.end(), [&](auto& l) { return l.startsWith(program + "|"); });
        if (path.isEmpty() && (known != mine.end() || hidden.contains(program))) return;
        if (known != mine.end()) mine.remove((int) std::distance(mine.begin(), known));
        mine.add(program + "|" + name + "|" + path);
        hidden.removeString(program);
        props.setValue("myGames", mine.joinIntoString("\n"));
        props.setValue("hiddenGames", hidden.joinIntoString("\n"));
        if (path.isNotEmpty()) chosen = program;
        if (isVisible()) refresh();
    }

    void forget(const juce::String& program)
    {
        auto mine = lines("myGames"), hidden = lines("hiddenGames");
        for (int i = mine.size(); --i >= 0;) if (mine[i].startsWith(program + "|")) mine.remove(i);
        hidden.addIfNotAlreadyThere(program);
        props.setValue("myGames", mine.joinIntoString("\n"));
        props.setValue("hiddenGames", hidden.joinIntoString("\n"));
        refresh();
    }

    void paint(juce::Graphics& g) override
    {
        paintCard(g, left.toFloat());
        paintCard(g, right.toFloat());
        const auto* game = current();
        if (game == nullptr)
        {
            if (looked) paintNone(g);
            return;
        }
        auto r = right.toFloat();
        juce::Path round;
        round.addRoundedRectangle(r, corner(20.0f));
        {
            juce::Graphics::ScopedSaveState s(g);
            g.reduceClipRegion(round);
            g.setGradientFill({ game->tint.withAlpha(0.24f), r.getX(), r.getY(), game->tint.withAlpha(0.0f), r.getX(), r.getY() + 150.0f, false });
            g.fillRect(r.removeFromTop(150.0f));
        }
        auto top = title.toFloat();
        drawGame(g, *game, top.removeFromLeft(top.getHeight()));
        top.removeFromLeft(18.0f);
        const int s = secondsOf(*game);
        g.setColour(text);
        g.setFont(font(24.0f, true));
        g.drawText(game->name, top.removeFromTop(top.getHeight() * 0.58f), juce::Justification::bottomLeft, true);
        g.setColour(muted);
        g.setFont(font(13.0f));
        g.drawText(s > 0 ? playTime(s) + tx(" cette semaine") : tx("Pas joué cette semaine"), top, juce::Justification::topLeft, true);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        auto head = r.removeFromTop(58);
        week.setBounds(head.removeFromRight(170).withSizeKeepingCentre(170, 50));
        heading.setBounds(head.removeFromTop(36));
        sub.setBounds(head);
        r.removeFromTop(16);
        left = r.removeFromLeft(juce::jlimit(230, 340, r.getWidth() * 3 / 10));
        r.removeFromLeft(16);
        right = r;
        auto l = left.reduced(12);
        add.setBounds(l.removeFromBottom(46));
        l.removeFromBottom(8);
        view.setBounds(l);
        empty.setBounds(l.reduced(10));
        const int w = l.getWidth() - ((int) games.size() * 60 > l.getHeight() ? 10 : 0);  // room for the scroll bar
        for (int i = 0; i < (int) games.size(); ++i) games[(size_t) i]->setBounds(0, i * 60, w, 56);
        grid.setSize(w, juce::jmax(1, (int) games.size() * 60));

        auto d = right.reduced(24, 20);
        title = d.removeFromTop(58);
        remove.setBounds(title.removeFromRight(36).withSizeKeepingCentre(36, 36));
        d.removeFromTop(16);
        const int shown = hasMouse() ? 4 : 3, side = (d.getWidth() - 12 * (shown - 1)) / shown, under = 12 + 40 + 14 + (tune != nullptr ? tune->height() : 0) + (sens != nullptr ? 44 : 0) + (extra != nullptr ? extra->tall : 0);
        const bool tight = d.getHeight() < 112 + under;  // a small window: the switches before the sentence
        auto cards = d.removeFromTop(juce::jlimit(tight ? 96 : 112, side + 24, d.getHeight() - under + (tight ? 54 : 0)));
        for (auto& p : rows) { p->setBounds(cards.removeFromLeft(side)); cards.removeFromLeft(12); }
        d.removeFromTop(12);
        said.setBounds(tight ? juce::Rectangle<int>() : d.removeFromTop(40));
        if (!tight) d.removeFromTop(14);
        if (extra != nullptr) extra->setBounds(d.removeFromTop(juce::jmin(extra->tall, d.getHeight() - under + 66 + extra->tall)));
        if (sens != nullptr) sens->setBounds(d.removeFromTop(44));
        if (tune != nullptr) tune->setBounds(d.removeFromTop(tune->height()));
    }

    Pill week { tx("Ta semaine de jeu") };

private:
    // No game yet: what one of them will bring
    void paintNone(juce::Graphics& g) const
    {
        auto c = right.toFloat().withSizeKeepingCentre(juce::jmin(520.0f, (float) right.getWidth() - 40.0f), 250.0f);
        auto discs = c.removeFromTop(110.0f);
        const float w = discs.getWidth() / 3.0f;
        for (auto& row : rows)
        {
            if (row == rows[itsDpi]) break;
            auto one = discs.removeFromLeft(w);
            const auto disc = one.removeFromTop(72.0f).withSizeKeepingCentre(72.0f, 72.0f);
            g.setColour(raised);
            g.fillEllipse(disc);
            drawIcon(g, row->icon, disc.reduced(21.0f), cyan, 1.8f);
            g.setColour(muted);
            g.setFont(font(13.5f, true));
            g.drawText(row->getButtonText(), one, juce::Justification::centred, false);
        }
        g.setColour(text);
        g.setFont(font(19.0f, true));
        g.drawText(tx("Un jeu se lance, tout se met en place"), c.removeFromTop(58.0f), juce::Justification::centredBottom, true);
        g.setColour(muted);
        g.setFont(font(13.5f));
        g.drawFittedText(tx("Tu choisis une fois pour chaque jeu. Quand tu le fermes, ton écran redevient comme avant."), c.removeFromTop(48.0f).toNearestInt(), juce::Justification::centred, 2, 1.0f);
    }
    bool hasMouse() const { return props.getBoolValue("mouseSeen"); }  // one whose DPI we can set (MousePage)
    juce::StringArray lines(const char* key) const { auto all = juce::StringArray::fromLines(props.getValue(key)); all.removeEmptyStrings(); return all; }
    const Game* current() const { for (auto& g : list) if (g.program == chosen) return &g; return nullptr; }
    int secondsOf(const Game& g) const
    {
        const auto its = raw(vv::gameOf(g.program.toStdString(), "Engine").c_str());
        for (auto& [name, s] : lately) if (name == its || (tuneOf(g.program) != nullptr && g.name.startsWith(name))) return s;  // "Minecraft" is counted for "Minecraft Java"
        return 0;
    }

    juce::PropertiesFile& props;
    std::vector<Game> list;
    decltype(Week::games) lately;
    juce::String chosen;
    int looks = 0;
    bool looked = false;
    juce::Label heading, sub, empty, said;
    Pill add { tx("Ajouter un jeu…") };
    TrashButton remove;
    Scroller view;
    juce::Component grid;
    std::vector<std::unique_ptr<GameRow>> games;
    std::array<std::unique_ptr<PickCard>, 4> rows { std::make_unique<PickCard>("sliders", tx("Filtre")), std::make_unique<PickCard>("cross", tx("Réticule")), std::make_unique<PickCard>("stretch", tx("Résolution")), std::make_unique<PickCard>("pointer", tx("Souris")) };
    std::unique_ptr<TunePanel> tune;
    std::unique_ptr<SensPanel> sens;
    std::unique_ptr<Extra> extra;
    juce::String extraOf;
    juce::Rectangle<int> left, right, title;
};
}
