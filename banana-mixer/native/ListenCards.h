#pragma once
#include "Controls.h"
#include "Icons.h"
#include "Listen.h"

namespace ui
{
// "Spotify.exe" -> "Spotify"
inline juce::String programName(const juce::String& exe)
{
    const auto n = exe.upToFirstOccurrenceOf("|", false, false).upToLastOccurrenceOf(".", false, false);
    return n.equalsIgnoreCase("RustClient") ? "Rust" : n.startsWithIgnoreCase("obs") ? "OBS" : n.substring(0, 1).toUpperCase() + n.substring(1);
}

// A card with a picture that lights up with the sound, a title, a line that says what is going on, and room for the buttons
struct ListenCard : Card
{
    ListenCard(const juce::String& i, const juce::String& t) : icon(i), title(t) { addAndMakeVisible(power); }

    void set(bool isOn)
    {
        on = isOn;
        power.setToggleState(on, juce::dontSendNotification);
        power.setButtonText(on ? "On" : "Off");
        repaint();
    }
    void say(const juce::String& t, bool bad)
    {
        if (line == t && wrong == bad) return;
        line = t;
        wrong = bad;
        repaint();
    }
    void hear(float peak)
    {
        const float l = juce::jmax(peak, light * 0.82f);
        if (std::abs(l - light) < 0.01f) return;
        light = l < 0.012f ? 0.0f : l;
        repaint(16, 14, 48, 48);
    }

    void paint(juce::Graphics& g) override
    {
        Card::paint(g);
        const juce::Rectangle<float> chip(18.0f, 16.0f, 44.0f, 44.0f);
        g.setColour(cyan.withAlpha(0.14f + 0.6f * juce::jmin(1.0f, light * 1.6f)));
        g.fillRoundedRectangle(chip, 13.0f);
        drawIcon(g, icon, chip.reduced(11.0f), light > 0.25f ? dark : cyan);
        const auto r = getLocalBounds().toFloat().withTrimmedLeft(76.0f).withTrimmedRight(98.0f);
        g.setColour(text);
        g.setFont(font(16.0f, true));
        g.drawText(title, r.withTop(15.0f).withHeight(22.0f), juce::Justification::centredLeft, true);
        g.setColour(wrong ? hot : muted);
        g.setFont(font(13.0f));
        g.drawText(line, r.withTop(38.0f).withHeight(20.0f), juce::Justification::centredLeft, true);
    }
    juce::Rectangle<int> layoutTop()  // returns the row of the buttons
    {
        auto r = getLocalBounds().reduced(16, 14);
        power.setBounds(r.removeFromTop(38).removeFromRight(76).withSizeKeepingCentre(76, 36));
        return r.removeFromBottom(38);
    }

    const juce::String icon, title;
    Pill power { "Off", Pill::Look::grad };
    bool on = false;

private:
    juce::String line;
    bool wrong = false;
    float light = 0.0f;
};

// The key and the button that turn what was just heard into a pad
struct GrabCard : ListenCard
{
    static constexpr const char* discord = "Discord.exe|DiscordPTB.exe|DiscordCanary.exe";

    GrabCard(vx::Memory& m, juce::PropertiesFile& p) : ListenCard("bolt", tx("Attrape ça")), memory(m), props(p)
    {
        from = props.getValue("grabFrom", discord);
        song.setToggleState(props.getBoolValue("grabSong", false), juce::dontSendNotification);
        song.setTooltip(tx("Ce que ton pote vient de dire devient une chanson, avec sa voix, et part dans ton micro. Rappuie pour la couper."));
        song.onClick = [this] { props.setValue("grabSong", song.getToggleState()); refresh(); };
        addAndMakeVisible(song);
        for (auto* b : { &source, &key, &now }) { momentary(*b); addAndMakeVisible(b); }
        power.setTooltip(tx("Préviens tes potes : quand c'est allumé, leurs 30 dernières secondes restent sur ton PC."));
        now.setTooltip(tx("Les dernières paroles deviennent un son de ta soundboard"));
        power.onClick = [this] { turn(power.getToggleState()); };
        source.onClick = [this] { menu(); };
        turn(props.getBoolValue("grabOn", false));
    }

    void turn(bool isOn)
    {
        set(isOn);
        props.setValue("grabOn", isOn);
        memory.listenTo(isOn ? from.toStdString() : std::string());
        source.setButtonText(nameOf(from));
        now.setEnabled(isOn);
        now.setAlpha(isOn ? 1.0f : 0.5f);
        refresh();
    }

    void refresh()
    {
        using S = vx::Follower::State;
        const auto s = memory.state();
        hear(on ? memory.level() : 0.0f);
        say(s == S::refused ? tx("Il faut Windows 10 (version 2004) ou plus récent.") : s == S::waiting ? tx("J'attends que l'appli s'ouvre : ") + nameOf(from)
            : on && song.getToggleState() ? tx("Une touche : sa phrase passe en chanson dans le vocal.")
            : on ? tx("Je garde les 30 dernières secondes, sur ton PC seulement.") : tx("Un pote sort une dinguerie ? Une touche, et c'est dans ta soundboard."), s == S::refused);
    }

    void resized() override
    {
        auto r = layoutTop();
        now.setBounds(r.removeFromRight(106));
        r.removeFromRight(4);
        song.setBounds(r.removeFromRight(118));
        r.removeFromRight(4);
        source.setBounds(r.removeFromLeft(juce::jmin(150, r.getWidth() / 2)));
        r.removeFromLeft(4);
        key.setBounds(r.withWidth(juce::jmin(r.getWidth(), 190)));
    }

    Pill source { {} }, key { {}, Pill::Look::chan }, song { tx("En chanson"), Pill::Look::chan }, now { tx("Attraper") };

private:
    static juce::String nameOf(const juce::String& exe) { return exe == "*" ? tx("Tout le PC") : programName(exe); }
    void menu()
    {
        juce::StringArray choices { discord, "*" };
        for (auto& p : vx::soundPrograms()) if (!juce::String(p).startsWithIgnoreCase("Discord")) choices.add(juce::String::fromUTF8(p.c_str()));
        juce::PopupMenu m;
        for (int i = 0; i < choices.size(); ++i) m.addItem(i + 1, nameOf(choices[i]), true, choices[i] == from);
        juce::Component::SafePointer<GrabCard> self(this);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(source).withStandardItemHeight(32), [self, choices](int r)
        {
            if (self == nullptr || r < 1) return;
            self->from = choices[r - 1];
            self->props.setValue("grabFrom", self->from);
            self->turn(self->on);
        });
    }
    vx::Memory& memory;
    juce::PropertiesFile& props;
    juce::String from;
};

// The music of another program, for Discord only
struct MusicCard : ListenCard
{
    MusicCard(vx::Bed& b, vx::Mixer& m, juce::PropertiesFile& p) : ListenCard("note", tx("Ta musique dans ton micro")), bed(b), mixer(m), props(p)
    {
        exe = props.getValue("musicApp");
        momentary(source);
        styleSlider(volume, juce::Slider::LinearHorizontal, -40.0, 6.0, 0.5, m.musicDb.load(), -12.0, magenta);
        volume.setTooltip(tx("Le volume de la musique pour tes potes. Dans ton casque, rien ne change."));
        volume.onValueChange = [this] { mixer.musicDb.store((float) volume.getValue()); };
        duck.setToggleState(m.musicDuck.load(), juce::dontSendNotification);
        duck.setTooltip(tx("La musique baisse toute seule dès que tu parles"));
        duck.onClick = [this] { mixer.musicDuck.store(duck.getToggleState()); };
        power.onClick = [this] { if (exe.isEmpty() && power.getToggleState()) { set(false); menu(true); } else turn(power.getToggleState()); };
        source.onClick = [this] { menu(false); };
        for (auto* c : std::initializer_list<juce::Component*> { &source, &volume, &duck }) addAndMakeVisible(c);
        turn(bed.state() != vx::Follower::State::off);  // never on by itself when the app starts
    }

    void turn(bool isOn)
    {
        set(isOn);
        bed.listenTo(isOn ? exe.toStdString() : std::string());
        source.setButtonText(exe.isEmpty() ? tx("Choisir l'appli") : programName(exe));
        refresh();
    }

    void refresh()
    {
        using S = vx::Follower::State;
        const auto s = bed.state();
        const float l = on ? bed.level() : 0.0f;
        hear(l);
        if (l > 0.003f) quiet = 0; else ++quiet;
        say(s == S::refused ? tx("Il faut Windows 10 (version 2004) ou plus récent.") : s == S::waiting ? tx("J'attends que l'appli s'ouvre : ") + programName(exe)
            : !on ? tx("Spotify, YouTube… tes potes l'entendent avec ta voix.") : quiet > 60 ? tx("Lance un morceau : il part dans ton micro.") : tx("Discord l'entend. Coupe-la ici quand tu veux."), s == S::refused);
    }

    void resized() override
    {
        auto r = layoutTop();
        source.setBounds(r.removeFromLeft(juce::jmin(150, r.getWidth() / 3)));
        duck.setBounds(r.removeFromRight(juce::jmin(170, r.getWidth() / 2)));
        volume.setBounds(r.reduced(8, 0));
    }

private:
    void menu(bool thenOn)
    {
        juce::StringArray choices;
        for (auto& p : vx::soundPrograms()) if (!juce::String(p).startsWithIgnoreCase("Discord")) choices.add(juce::String::fromUTF8(p.c_str()));
        juce::PopupMenu m;
        for (int i = 0; i < choices.size(); ++i) m.addItem(i + 1, programName(choices[i]), true, choices[i] == exe);
        if (choices.isEmpty()) m.addItem(1000, tx("Lance d'abord ta musique, puis reviens ici"), false);
        juce::Component::SafePointer<MusicCard> self(this);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(source).withStandardItemHeight(32), [self, choices, thenOn](int r)
        {
            if (self == nullptr || r < 1) return;
            self->exe = choices[r - 1];
            self->props.setValue("musicApp", self->exe);
            self->turn(self->on || thenOn);
        });
    }
    vx::Bed& bed;
    vx::Mixer& mixer;
    juce::PropertiesFile& props;
    juce::String exe;
    int quiet = 0;
    Pill source { {} }, duck { tx("Baisse si je parle"), Pill::Look::chan };
    juce::Slider volume;
};
} // namespace ui
