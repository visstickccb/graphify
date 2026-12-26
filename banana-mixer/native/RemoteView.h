#pragma once
#include "Icons.h"
#include "Qr.h"
#include "Remote.h"

namespace ui
{
// "Ton téléphone, ta télécommande": over the page, the code to point the phone's camera at (Remote.h)
struct RemoteView : juce::Component
{
    explicit RemoteView(vx::Remote& r) : remote(r)
    {
        for (auto* p : { &back, &power, &fresh, &other }) momentary(*p);
        back.onClick = [this] { if (onClose) onClose(); };
        power.onClick = [this]
        {
            const bool on = !remote.isOn();
            if (on && !remote.start()) { failed = true; return show(); }
            if (!on) remote.stop();
            failed = false;
            if (onPower) onPower(on);
            show();
        };
        fresh.setTooltip(tx("Les téléphones d'avant ne marchent plus : il faut viser le nouveau code"));
        fresh.onClick = [this] { remote.renew(); show(); };
        other.setTooltip(tx("Ton PC a plusieurs réseaux. Si ton téléphone ne trouve rien, essaie le code suivant"));
        other.onClick = [this] { ++which; show(); };
        styleLabel(title, 20.0f, text, true);
        title.setText(tx("Ton téléphone, ta télécommande"), juce::dontSendNotification);
        styleLabel(sub, 13.0f, muted);
        sub.setText(tx("Tes sons, tes voix et ton micro au bout du doigt, sans quitter ton jeu."), juce::dontSendNotification);
        for (auto* c : std::initializer_list<juce::Component*> { &back, &title, &sub, &power, &fresh, &other }) addAndMakeVisible(c);
        show();
    }

    void show()
    {
        const auto all = remote.isOn() ? remote.links() : juce::StringArray();
        const auto link = all.isEmpty() ? juce::String() : all[which % all.size()];
        drawn = link.isNotEmpty() && vx::qrCode(link.toStdString(), code);
        address = link.fromFirstOccurrenceOf("//", false, false).upToFirstOccurrenceOf("/", false, false);
        seen = remote.someone();
        power.setButtonText(remote.isOn() ? tx("Éteindre") : tx("Allumer la télécommande"));
        power.setToggleState(!remote.isOn(), juce::dontSendNotification);
        fresh.setVisible(remote.isOn());
        other.setVisible(all.size() > 1);
        resized();
        repaint();
    }

    void refresh() { if (seen != remote.someone()) show(); }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(bg);
        const auto s = square.toFloat();
        if (drawn)
        {
            // Black on white in every theme, with its border: a camera needs both
            g.setColour(juce::Colours::white);
            g.fillRoundedRectangle(s, 18.0f);
            const int dot = square.getWidth() / (33 + 8);
            const int x0 = square.getCentreX() - dot * 33 / 2, y0 = square.getCentreY() - dot * 33 / 2;
            g.setColour(juce::Colours::black);
            for (int y = 0; y < 33; ++y) for (int x = 0; x < 33; ++x) if (code[(size_t) y][(size_t) x]) g.fillRect(x0 + x * dot, y0 + y * dot, dot, dot);
        }
        else
        {
            g.setColour(cardTop);
            g.fillRoundedRectangle(s, 18.0f);
            drawIcon(g, "phone", s.withSizeKeepingCentre(96.0f, 96.0f), cyan, 1.3f);
        }

        static const char* steps[] { "Mets ton téléphone sur le même Wi-Fi que ton PC.", "Vise ce code avec l'appareil photo, puis ouvre le lien.", "Garde la page sur ton écran d'accueil : elle remarche à chaque fois." };
        auto r = words;
        for (int i = 0; i < 3; ++i)
        {
            auto line = r.removeFromTop(52);
            const auto chip = line.removeFromLeft(34).toFloat().withSizeKeepingCentre(30.0f, 30.0f);
            g.setColour(cyan.withAlpha(0.16f));
            g.fillRoundedRectangle(chip, 10.0f);
            g.setColour(cyan);
            g.setFont(font(14.0f, true));
            g.drawText(juce::String(i + 1), chip, juce::Justification::centred, false);
            g.setColour(text);
            g.setFont(font(15.0f));
            g.drawFittedText(tx(steps[i]), line.withTrimmedLeft(12), juce::Justification::centredLeft, 2, 1.0f);
        }
        const bool bad = failed || (remote.isOn() && !drawn);
        g.setColour(bad ? hot : seen ? juce::Colour(0xff5ee6a8) : muted);
        g.setFont(font(14.0f, seen || bad));
        g.drawFittedText(failed ? tx("Impossible d'allumer la télécommande : un autre programme prend sa place. Redémarre le PC.")
                         : bad ? tx("Ton PC n'est sur aucun réseau : branche-le à ta box ou au Wi-Fi.")
                         : seen ? tx("Ton téléphone est connecté")
                         : remote.isOn() ? tx("En attente de ton téléphone sur ") + address
                                         : tx("Éteinte : personne ne peut s'y connecter."),
                         note.withHeight(40), juce::Justification::centredLeft, 2, 1.0f);
        g.setColour(muted);
        g.setFont(font(13.0f));
        g.drawFittedText(tx("Windows te demande une autorisation la première fois : accepte-la, sinon ton téléphone ne trouve rien. Tout reste chez toi, rien ne passe par internet."),
                         note.withTrimmedTop(44), juce::Justification::topLeft, 3, 1.0f);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        auto top = r.removeFromTop(48);
        back.setBounds(top.removeFromLeft(110).withSizeKeepingCentre(110, 40));
        top.removeFromLeft(14);
        title.setBounds(top.removeFromTop(26));
        sub.setBounds(top);
        r.removeFromTop(16);
        r = r.withSizeKeepingCentre(juce::jmin(900, r.getWidth()), juce::jmin(410, r.getHeight()));
        const int side = juce::jlimit(200, 369, juce::jmin(r.getHeight(), r.getWidth() * 45 / 100));
        square = r.removeFromLeft(side).withSizeKeepingCentre(side, side);
        r.removeFromLeft(32);
        r = r.withSizeKeepingCentre(r.getWidth(), juce::jmin(r.getHeight(), 334));
        words = r.removeFromTop(156);
        r.removeFromTop(12);
        auto b = r.removeFromTop(44);
        power.setBounds(b.removeFromLeft(remote.isOn() ? 116 : 230));
        b.removeFromLeft(6);
        fresh.setBounds(b.removeFromLeft(136));
        b.removeFromLeft(6);
        other.setBounds(b.removeFromLeft(140));
        r.removeFromTop(8);
        note = r;
    }

    std::function<void()> onClose;
    std::function<void(bool)> onPower;

private:
    vx::Remote& remote;
    vx::QrCode code {};
    bool drawn = false, seen = false, failed = false;
    int which = 0;
    juce::String address;
    juce::Label title, sub;
    Pill back { tx("Retour") }, power { "", Pill::Look::grad }, fresh { tx("Nouveau code"), Pill::Look::chan }, other { tx("Autre réseau"), Pill::Look::chan };
    juce::Rectangle<int> square, words, note;
};
}
