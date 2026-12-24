#pragma once
#include "ClipEditor.h"
#include "GameTune.h"

namespace ui
{
// Where each game keeps its settings. On Linux builds: the same folders under ~/.config, to try the page
inline juce::File gameFile(vv::Format f)
{
    const auto roaming = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
#if JUCE_WINDOWS
    const auto local = juce::File::getSpecialLocation(juce::File::windowsLocalAppData);
    const juce::File steam(juce::WindowsRegistry::getValue("HKEY_CURRENT_USER\\Software\\Valve\\Steam\\SteamPath"));
#else
    const auto local = roaming, steam = roaming.getChildFile("Steam");
#endif
    if (f == vv::Format::gta) return roaming.getChildFile("CitizenFX/gta5_settings.xml");
    if (f == vv::Format::fivem) return roaming.getChildFile("CitizenFX/fivem.cfg");
    if (f == vv::Format::ini) return local.getChildFile("FortniteGame/Saved/Config/WindowsClient/GameUserSettings.ini");
    if (f == vv::Format::roblox) return local.getChildFile("Roblox/GlobalBasicSettings_13.xml");
    if (!steam.isDirectory()) return {};
    auto libraries = vv::steamLibraries(steam.getChildFile("steamapps/libraryfolders.vdf").loadFileAsString().toStdString());
    libraries.push_back(steam.getFullPathName().toStdString());
    for (auto& l : libraries)
        if (const auto path = juce::String::fromUTF8(l.c_str()); juce::File::isAbsolutePath(path))
            if (const auto cfg = juce::File(path).getChildFile("steamapps/common/Rust/cfg/client.cfg"); cfg.existsAsFile()) return cfg;
    return {};
}

// One game: lighter graphics, and its FOV or its frame limit. Written in its own settings file while it is closed, and given back to the byte
struct GameCard : juce::Component
{
    GameCard(const vv::GameTune& g, juce::PropertiesFile& p) : game(g), props(p)
    {
        styleLabel(name, 16.0f, text, true);
        name.setText(game.name, juce::dontSendNotification);
        styleLabel(note, 12.5f, muted, false, juce::Justification::topLeft);
        note.setMinimumHorizontalScale(1.0f);
        potato.detail = tx("Ombres, effets et textures au plus léger");
        potato.onClick = [this] { set(game.format, "potato", potato.getToggleState() ? game.potato : std::vector<vv::Tweak>()); };
        for (auto* c : std::initializer_list<juce::Component*> { &name, &note, &potato }) addAndMakeVisible(c);
        if (game.answers.empty()) return;
        juce::StringArray answers { tx("Le mien") };
        for (auto* a : game.answers) answers.add(a);
        choice = std::make_unique<Choice>(game.format == vv::Format::roblox ? "FPS max" : "FOV", answers, [this](int i) { choose(i); });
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
        const bool here = read(game.format, file, wide);
        size_t at = 0, length = 0;
        const auto given = kept("potato");
        potato.setToggleState(here && std::any_of(given.begin(), given.end(), [&](auto& g) { return vv::stillOurs(file, game.format, g, at, length); }), juce::dontSendNotification);
        potato.setEnabled(here);
        if (choice != nullptr)
        {
            const bool there = read(game.choiceFormat, file, wide);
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
                     : !here ? tx("Pas trouvé sur ce PC. S'il est installé, lance-le une fois puis reviens ici.")
                     : game.format == vv::Format::rust ? tx("Tu vois les joueurs et les bases d'aussi loin qu'avant.")
                     : game.format == vv::Format::gta ? tx("Le FOV compte en première personne. Un serveur peut imposer le sien.")
                     : game.format == vv::Format::ini ? tx("Fortnite ne laisse personne changer le FOV.")
                     : tx("Roblox reste ouvert en fond : quitte-le aussi près de l'horloge."), juce::dontSendNotification);
    }

    void paint(juce::Graphics& g) override { paintCard(g, getLocalBounds().toFloat()); }
    void resized() override
    {
        auto r = getLocalBounds().reduced(20, 14);
        name.setBounds(r.removeFromTop(28));
        potato.setBounds(r.removeFromTop(46).withSizeKeepingCentre(r.getWidth(), 38));
        if (choice != nullptr) choice->setBounds(r.removeFromTop(46).withSizeKeepingCentre(r.getWidth(), 36));
        r.removeFromTop(4);
        note.setBounds(r.withHeight(juce::jmin(36, r.getHeight())));
    }

    const vv::GameTune& game;
    Switch potato { tx("Mode potato") };
    std::unique_ptr<Choice> choice;
    juce::Label name, note;

private:
    static bool read(vv::Format f, std::string& out, bool& wide)
    {
        juce::MemoryBlock b;
        if (!gameFile(f).loadFileAsData(b)) return false;
        const auto* d = static_cast<const juce::uint8*>(b.getData());
        wide = b.getSize() >= 2 && d[0] == 0xff && d[1] == 0xfe;  // Unreal writes UTF-16 when a name in the file has accents
        out = wide ? juce::String::createStringFromData(b.getData(), (int) b.getSize()).toStdString() : std::string(static_cast<const char*>(b.getData()), b.getSize());
        return true;
    }

    juce::String key(const juce::String& part) const { return "tune" + juce::String(game.name) + part; }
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

    // What was changed before goes back first, so the player's own values are never lost. Nothing wanted: it stops there
    void set(vv::Format f, const juce::String& part, const std::vector<vv::Tweak>& wanted)
    {
        for (auto& p : vv::runningPrograms())
            if (p.startsWith(game.exe)) return refresh(tx("Ferme d'abord le jeu : il réécrit ses réglages en se fermant."), true);
        std::string was;
        bool wide = false;
        if (!read(f, was, wide)) return refresh();
        const auto old = kept(part);
        std::vector<vv::Given> given;
        auto now = vv::giveBack(was, f, old);
        if (!wanted.empty()) now = vv::tune(now, f, wanted, given);
        if (now == was && wanted.empty()) { keep(part, {}); return refresh(); }
        if (now == was) return refresh(tx("Déjà réglé comme ça dans le jeu."));
        const auto file = gameFile(f);
        const auto copy = props.getFile().getSiblingFile("jeux").getChildFile(juce::String(game.name) + " " + file.getFileName());  // the file as it was before VX Optic ever touched it
        if (!copy.existsAsFile()) { copy.getParentDirectory().createDirectory(); file.copyFileTo(copy); }
        keep(part, given);  // before the file: whatever happens next, the player's values are known
        if (!(wide ? file.replaceWithText(juce::String::fromUTF8(now.c_str()), true, true, nullptr) : file.replaceWithData(now.data(), now.size())))
        {
            keep(part, old);
            return refresh(tx("Windows n'a pas laissé changer le fichier du jeu (il est peut-être en lecture seule)."), true);
        }
        refresh(wanted.empty() ? tx("Tes réglages d'avant sont revenus.") : tx("C'est fait. Lance le jeu pour le voir."));
    }

    juce::PropertiesFile& props;
};

// "Jeux", in the Performance tab: laid over the PC's side
struct GamesView : juce::Component
{
    explicit GamesView(juce::PropertiesFile& p)
    {
        setOpaque(true);
        for (auto& g : vv::gameTunes()) addAndMakeVisible(*cards.emplace_back(std::make_unique<GameCard>(g, p)));
        styleLabel(note, 12.5f, muted, false, juce::Justification::topLeft);
        note.setText(tx("VX Optic n'ouvre pas le jeu et n'y ajoute rien : il écrit dans son fichier de réglages, avec des valeurs de ses propres menus."), juce::dontSendNotification);
        addAndMakeVisible(note);
    }
    void visibilityChanged() override { if (isVisible()) for (auto& c : cards) c->refresh(); }
    void paint(juce::Graphics& g) override { g.fillAll(bg); }
    void resized() override
    {
        auto r = getLocalBounds();
        const int w = (r.getWidth() - 16) / 2, h = juce::jmin(196, (r.getHeight() - 16 - 40) / 2);
        for (size_t i = 0; i < cards.size(); ++i) cards[i]->setBounds((int) (i % 2) * (w + 16), (int) (i / 2) * (h + 16), w, h);
        note.setBounds(r.withTop(2 * h + 16 + 10).withHeight(30));
    }
    std::vector<std::unique_ptr<GameCard>> cards;
    juce::Label note;
};
}
