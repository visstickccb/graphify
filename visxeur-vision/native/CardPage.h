#pragma once
#include "Screens.h"

namespace ui
{
// "Carte" tab: the NVIDIA / AMD panel's settings that count in game
struct CardPage : juce::Component
{
    explicit CardPage(juce::PropertiesFile& p) : props(p)
    {
        styleLabel(heading, 26.0f, text, true);
        heading.setText("Carte graphique", juce::dontSendNotification);
        styleLabel(sub, 13.5f, muted);
        sub.setText(tx("Les réglages du panneau NVIDIA et AMD, sans ouvrir le panneau. Ils valent pour tous les jeux et restent après la fermeture."), juce::dontSendNotification);
        styleLabel(name, 18.0f, text, true);
        styleLabel(note, 13.0f, muted, false, juce::Justification::topLeft);
        note.setMinimumHorizontalScale(1.0f);
        for (auto* c : { &heading, &sub, &name, &note }) addAndMakeVisible(c);
        for (size_t i = 0; i < rows.size(); ++i)
        {
            rows[i] = std::make_unique<Switch>(tx(vv::nvidiaOptions[i].label));
            rows[i]->detail = tx(vv::nvidiaOptions[i].detail);
            rows[i]->onClick = [this, i] { flip(i); };
            addChildComponent(*rows[i]);
        }
        amd.detail = tx("La carte étire l'image à la place de l'écran (utile pour les résolutions étirées)");
        amd.onClick = [this]
        {
            bool on = amd.getToggleState();
            const bool ok = vv::amdScaling(on, true) == vv::Panel::set;
            refresh(ok ? juce::String() : tx("Le pilote AMD a refusé ce réglage."));
        };
        addChildComponent(amd);
    }

    void flip(size_t i)
    {
        const auto& o = vv::nvidiaOptions[i];
        const auto key = "nvBefore" + juce::String::toHexString((int) o.id);
        bool ok;
        if (rows[i]->getToggleState())
        {
            uint32_t was = 0;
            // The player's own value, to give it back when this is switched off
            if (vv::nvidiaRead(o.id, was) == vv::Panel::set) props.setValue(key, juce::String((juce::int64) was));
            else props.removeValue(key);
            ok = vv::nvidiaWrite(o.id, &o.value);
        }
        else
        {
            const auto was = (uint32_t) props.getValue(key).getLargeIntValue();
            ok = vv::nvidiaWrite(o.id, props.containsKey(key) && was != o.value ? &was : nullptr);
        }
        refresh(ok ? juce::String() : tx("Le pilote NVIDIA a refusé ce réglage. Essaie en lançant VX Optic en administrateur."));
    }

    void refresh(const juce::String& error = {})
    {
        const auto cards = vv::graphicsCards();
        name.setText(cards.isEmpty() ? tx("Carte graphique inconnue") : cards.joinIntoString(tx("  ·  ")), juce::dontSendNotification);
        bool any = false;
        for (size_t i = 0; i < rows.size(); ++i)
        {
            uint32_t v = 0;
            const auto p = vv::nvidiaRead(vv::nvidiaOptions[i].id, v);
            rows[i]->setVisible(p != vv::Panel::missing);
            rows[i]->setToggleState(p != vv::Panel::missing && v == vv::nvidiaOptions[i].value, juce::dontSendNotification);
            any = any || p != vv::Panel::missing;
        }
        bool on = false;
        amd.setVisible(vv::amdScaling(on, false) != vv::Panel::missing);
        amd.setToggleState(on, juce::dontSendNotification);
        note.setColour(juce::Label::textColourId, error.isNotEmpty() ? hot : muted);
        note.setText(error.isNotEmpty() ? error
                     : !any && !amd.isVisible() ? tx("Aucun réglage NVIDIA ou AMD trouvé sur ce PC. Le filtre et les résolutions marchent quand même.")
                     : tx("Un jeu déjà ouvert doit être relancé pour prendre un nouveau réglage.\n"
                          "Les couleurs du panneau se règlent dans l'onglet Filtre, la mise à l'échelle dans l'onglet Résolution."), juce::dontSendNotification);
        resized();
        repaint();
    }

    void paint(juce::Graphics& g) override { paintCard(g, box.toFloat()); }

    void resized() override
    {
        auto r = getLocalBounds();
        heading.setBounds(r.removeFromTop(36));
        sub.setBounds(r.removeFromTop(22));
        r.removeFromTop(18);
        const auto top = r;
        auto in = r.withWidth(juce::jmin(760, r.getWidth())).reduced(24, 18);
        name.setBounds(in.removeFromTop(30));
        in.removeFromTop(10);
        for (auto& s : rows) if (s->isVisible()) s->setBounds(in.removeFromTop(58).reduced(4, 9));
        if (amd.isVisible()) amd.setBounds(in.removeFromTop(58).reduced(4, 9));
        in.removeFromTop(10);
        note.setBounds(in.removeFromTop(56));
        box = top.withWidth(juce::jmin(760, top.getWidth())).withBottom(juce::jmin(top.getBottom(), in.getY() + 14));
    }

private:
    juce::PropertiesFile& props;
    juce::Label heading, sub, name, note;
    std::array<std::unique_ptr<Switch>, 4> rows;
    Switch amd { tx("Mise à l'échelle par la carte") };
    juce::Rectangle<int> box;
};
}
