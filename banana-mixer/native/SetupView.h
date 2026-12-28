#pragma once
#include "Controls.h"
#include "Ears.h"
#include "Icons.h"
#include "Soundboard.h"

namespace ui
{
// Where the virtual microphone (VB-CABLE) is: MainComponent::installCable
enum class Cable { missing, fetching, asking, waiting, refused, failed, restart, ready };

inline juce::String cableWords(Cable c)
{
    switch (c)
    {
        case Cable::missing: return tx("C'est lui que Discord et tes jeux écoutent. Gratuit (VB-CABLE), Visxeur l'installe pour toi.");
        case Cable::fetching: return tx("Téléchargement de VB-CABLE depuis vb-audio.com…");
        case Cable::asking: return tx("Windows te demande ton accord : clique « Oui », puis « Installer » s'il le propose.");
        case Cable::waiting: return tx("Installé. Windows le prépare, encore quelques secondes…");
        case Cable::refused: return tx("Il manque ton accord. Réessaie, puis clique « Oui » dans la fenêtre de Windows.");
        case Cable::failed: return tx("Ça n'a pas marché. Réessaie, ou installe-le depuis la page VB-CABLE qui s'est ouverte : Visxeur le trouvera tout seul.");
        case Cable::restart: return tx("Installé, mais Windows ne le montre pas encore : redémarre ton PC, puis rouvre Visxeur.");
        case Cable::ready: break;
    }
    return tx("Discord, jeux, OBS : laisse leur micro sur « Par défaut », Visxeur est le micro de Windows.");
}
inline bool cableWorking(Cable c) { return c == Cable::fetching || c == Cable::asking || c == Cable::waiting; }

inline void fillBox(juce::ComboBox& box, const juce::StringArray& names, const juce::String& now)
{
    bool same = box.getNumItems() == names.size() && box.getText() == (names.contains(now) ? now : juce::String());
    for (int i = 0; same && i < names.size(); ++i) same = box.getItemText(i) == names[i];
    if (same) return;  // its list may be open
    box.clear(juce::dontSendNotification);
    box.addItemList(names, 1);
    box.setSelectedItemIndex(names.indexOf(now), juce::dontSendNotification);
}

// The first steps, over the page: the microphone is heard, Discord gets it, the headphones play. Each one is checked for real, not only explained
struct SetupView : juce::Component
{
    explicit SetupView(vx::Soundboard& b) : board(b)
    {
        setOpaque(true);
        styleLabel(title, 24.0f, text, true);
        title.setText(tx("Trois étapes, et tes potes t'entendent"), juce::dontSendNotification);
        styleLabel(sub, 13.5f, muted);
        sub.setText(tx("Une minute, une seule fois. Tu peux revenir ici depuis l'onglet Sortie."), juce::dontSendNotification);
        for (auto* p : { &install, &allow, &play, &heard, &done }) momentary(*p);
        for (auto* p : { &install, &play, &heard }) p->setToggleState(true, juce::dontSendNotification);
        for (auto* c : { &mic, &phones })
        {
            c->setLookAndFeel(&theme());
            c->onChange = [this, c]
            {
                ok[c == &mic ? 0 : 2] = false;
                if (c == &mic) loud = still = 0;
                else played = false;
                if (onPick) onPick(mic.getText(), phones.getText());
                show();
            };
        }
        mic.setTitle(tx("Micro"));
        phones.setTitle(tx("Casque"));
        install.onClick = [this] { if (onInstall) onInstall(); };
        allow.onClick = [] { juce::URL("ms-settings:privacy-microphone").launchInDefaultBrowser(); };
        play.onClick = [this] { board.play(tune(), true); played = true; show(); };
        heard.onClick = [this] { ok[2] = true; show(); };
        done.onClick = [this] { if (onClose) onClose(); };
        for (auto* c : std::initializer_list<juce::Component*> { &title, &sub, &mic, &phones, &done }) addAndMakeVisible(c);
        for (auto* c : { &install, &allow, &play, &heard }) addChildComponent(c);
        show();
    }
    ~SetupView() override { for (auto* c : { &mic, &phones }) c->setLookAndFeel(nullptr); }

    void setDevices(const juce::StringArray& mics, const juce::StringArray& outs, const juce::String& nowMic, const juce::String& nowPhones)
    {
        juce::StringArray real;
        for (auto& n : outs) if (!n.containsIgnoreCase("CABLE")) real.add(n);
        fillBox(mic, mics, nowMic);
        fillBox(phones, real, nowPhones);
    }
    void setCable(Cable c) { cable = c; ok[1] = c == Cable::ready; show(); }

    // The voice chat that listens now: the only real proof
    void setEars(const std::vector<Hearing>& all)
    {
        const auto was = chat;
        chat = !all.empty() && all.front().chat ? all.front().right ? all.front().who + tx(" t'entend, avec tes effets.") : all.front().who + tx(" écoute un autre micro. ") + hearingHelp(all.front()) : juce::String();
        astray = chat.isNotEmpty() && !all.front().right;
        if (chat != was) repaint();
    }

    // 30 times a second. peak: the loudest the microphone gave since the last time
    void refresh(float peak)
    {
        const float was = level;
        level += (juce::jmin(1.0f, std::sqrt(peak) * 1.4f) - level) * 0.4f;
        if (std::abs(level - was) > 0.002f) repaint(bar.expanded(2));
        const bool silent = still >= kSilent;
        still = peak > 0.003f ? 0 : juce::jmin(kSilent, still + 1);
        const bool hears = !ok[0] && peak > 0.03f && ++loud >= 12;  // 12 loud moments: a voice, not a knock on the desk
        if (hears) ok[0] = true;
        if (hears || silent != (still >= kSilent)) show();
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(bg);
        static const char* icons[] { "mic", "chat", "head" };
        const juce::String names[] { tx("Ton micro"), tx("Le micro de Visxeur"), tx("Ton casque") };
        const juce::String words[] { ok[0] ? tx("On t'entend bien.") : allow.isVisible() ? tx("Rien n'arrive. Choisis un autre micro dans la liste, ou autorise-le dans Windows.") : tx("Dis quelque chose : la barre doit bouger."),
                                     ok[1] && chat.isNotEmpty() ? chat : cableWords(cable), ok[2] ? tx("Le son arrive au bon endroit.") : played ? tx("Tu l'as entendu ? Sinon, choisis un autre casque dans la liste.") : tx("Appuie sur le bouton : tu dois entendre quatre notes.") };
        for (int i = 0; i < 3; ++i)
        {
            const auto card = cards[i].toFloat();
            paintCard(g, card);
            auto r = card.reduced(22.0f, 0.0f);
            const auto chip = r.removeFromLeft(48.0f).withSizeKeepingCentre(48.0f, 48.0f);
            g.setColour(ok[i] ? kGreen : cyan.withAlpha(0.16f));
            g.fillRoundedRectangle(chip, corner(15.0f));
            drawIcon(g, ok[i] ? "check" : icons[i], chip.reduced(13.0f), ok[i] ? dark : cyan, 2.0f);
            r.removeFromLeft(18.0f);
            r.removeFromRight((float) kSide + 20.0f);
            const bool two = juce::GlyphArrangement::getStringWidth(font(13.5f), words[i]) > r.getWidth();
            r = r.withSizeKeepingCentre(r.getWidth(), two ? 66.0f : 48.0f);
            g.setColour(text);
            g.setFont(font(17.0f, true));
            g.drawText(names[i], r.removeFromTop(26.0f), juce::Justification::centredLeft, true);
            g.setColour(i == 1 && (cable == Cable::refused || cable == Cable::failed || (ok[1] && astray)) ? hot : muted);
            g.setFont(font(13.5f));
            g.drawFittedText(words[i], r.toNearestInt(), juce::Justification::topLeft, 2, 1.0f);
        }
        if (!allow.isVisible())
        {
            const auto b = bar.toFloat();
            g.setColour(juce::Colours::white.withAlpha(0.08f));
            g.fillRoundedRectangle(b, 4.0f);
            g.setColour(ok[0] ? kGreen : cyan);
            if (level > 0.01f) g.fillRoundedRectangle(b.withWidth(juce::jmax(8.0f, b.getWidth() * level)), 4.0f);
        }
        if (ok[1])
        {
            g.setColour(kGreen);
            g.setFont(font(14.0f, true));
            g.drawText(tx("Installé"), install.getBounds(), juce::Justification::centred, false);
        }
    }

    void resized() override
    {
        auto r = getLocalBounds();
        r = r.withSizeKeepingCentre(juce::jmin(940, r.getWidth()), juce::jmin(560, r.getHeight()));
        title.setBounds(r.removeFromTop(34));
        sub.setBounds(r.removeFromTop(24));
        r.removeFromTop(16);
        const auto foot = r.removeFromBottom(46);
        done.setBounds(foot.withSizeKeepingCentre(220, 46));
        r.removeFromBottom(16);
        const int h = (r.getHeight() - 28) / 3;
        for (auto& c : cards) { c = r.removeFromTop(h); r.removeFromTop(14); }
        const auto side = [&](int i) { return cards[i].reduced(22, 0).removeFromRight(kSide).withSizeKeepingCentre(kSide, 78); };
        auto a = side(0);
        mic.setBounds(a.removeFromTop(32));
        bar = a.withSizeKeepingCentre(kSide, 8);
        allow.setBounds(a.withTrimmedTop(6));
        install.setBounds(side(1).withSizeKeepingCentre(kSide, 44));
        auto c = side(2);
        phones.setBounds(c.removeFromTop(32));
        c.removeFromTop(6);
        heard.setBounds(heard.isVisible() ? c.removeFromLeft(kSide / 2) : c);
        play.setBounds(c);
    }

    std::function<void()> onClose, onInstall;
    std::function<void(const juce::String& mic, const juce::String& phones)> onPick;

private:
    static constexpr int kSide = 300, kSilent = 180;  // 6 seconds
    const juce::Colour kGreen { 0xff5ee6a8 };

    void show()
    {
        const bool working = cableWorking(cable), all = ok[0] && ok[1] && ok[2];
        allow.setVisible(!ok[0] && still >= kSilent);
        install.setVisible(!ok[1]);
        install.setEnabled(!working);
        install.setAlpha(working ? 0.45f : 1.0f);
        install.setDescription(cableWords(cable));  // painted, so said here for a screen reader
        install.setButtonText(working ? tx("Installation…") : cable == Cable::missing ? tx("Installer") : tx("Réessayer"));
        heard.setVisible(played && !ok[2]);
        play.setVisible(true);
        play.setButtonText(played ? tx("Rejouer") : tx("Jouer un son"));
        play.setToggleState(!played, juce::dontSendNotification);
        done.setButtonText(all ? tx("C'est parti") : tx("Plus tard"));
        done.setToggleState(all, juce::dontSendNotification);
        resized();
        repaint();
    }

    static std::shared_ptr<vx::Clip> tune()
    {
        auto c = std::make_shared<vx::Clip>();
        const int note = 48000 * 18 / 100;
        c->frames = note * 6;  // the last one rings
        c->pcm.resize((size_t) c->frames);
        for (int i = 0; i < c->frames; ++i)
        {
            static const double hz[] { 523.25, 659.25, 783.99, 1046.5 };
            const int n = juce::jmin(3, i / note);
            const double t = (i - n * note) / 48000.0;
            c->put(i, 0, (float) (0.22 * std::sin(juce::MathConstants<double>::twoPi * hz[n] * t) * juce::jmin(1.0, t * 200.0) * std::exp(-t * 9.0)));
        }
        return c;
    }

    vx::Soundboard& board;
    Cable cable = Cable::missing;
    bool ok[3] {}, played = false, astray = false;
    juce::String chat;
    int loud = 0, still = 0;
    float level = 0.0f;
    juce::Rectangle<int> cards[3], bar;
    juce::Label title, sub;
    juce::ComboBox mic, phones;
    Pill install { tx("Installer"), Pill::Look::grad }, allow { tx("Autoriser dans Windows") }, play { tx("Jouer un son"), Pill::Look::grad }, heard { tx("Je l'entends"), Pill::Look::grad }, done { tx("Plus tard"), Pill::Look::grad };
};
} // namespace ui
