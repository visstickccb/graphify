#pragma once
#include "Icons.h"
#include "Soundboard.h"
#include "BinaryData.h"

namespace ui
{
// The sounds that come with the app (assets/sons.py makes them): file in BinaryData, name on the pad. The first eight are lines said by its own voices
inline const std::vector<std::pair<const char*, const char*>>& readySounds()
{
    static const std::vector<std::pair<const char*, const char*>> all {
        { "derriere", "Il est derrière toi" }, { "talent", "Skill issue" }, { "porte", "Ouvre la porte" }, { "lag", "C'est le lag" },
        { "venir", "Pas dû venir ici" }, { "mission", "Mission échouée" }, { "encore", "Encore raté" }, { "respire", "Respire" },
        { "corne", "Corne de stade" }, { "applaudir", "Applaudissements" }, { "tada", "Tada" }, { "badum", "Ba dum tss" },
        { "roulement", "Roulement" }, { "suspense", "Suspense" }, { "triste", "Trombone triste" }, { "violon", "Violon triste" },
        { "juste", "Bonne réponse" }, { "faux", "Mauvaise réponse" }, { "grillons", "Grillons" }, { "bip", "Bip censure" },
        { "prout", "Prout" }, { "canard", "Canard" }, { "boing", "Boing" }, { "scratch", "Scratch" },
        { "basse", "Grosse basse" }, { "explosion", "Explosion" }, { "laser", "Laser" }, { "souffle", "Whoosh" },
        { "alarme", "Alarme" }, { "sirene", "Sirène" }, { "telephone", "Vieux téléphone" }, { "gong", "Gong" },
        { "coeur", "Battement de cœur" }, { "piece", "Pièce" }, { "niveau", "Niveau supérieur" }, { "gameover", "Game over" } };
    return all;
}

// The sound as a file, named like its pad
inline juce::File readyFile(size_t i)
{
    int size = 0;
    const juce::String key(readySounds()[i].first);
    const auto* data = BinaryData::getNamedResource((key + "_ogg").toRawUTF8(), size);
    if (data == nullptr) data = BinaryData::getNamedResource((key + (vxlang::english() ? "en_ogg" : "fr_ogg")).toRawUTF8(), size);  // a line, in the language of the app
    const auto f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("VisxeurSons").getChildFile(tx(readySounds()[i].second) + ".ogg");
    f.getParentDirectory().createDirectory();
    f.replaceWithData(data, (size_t) size);
    return f;
}

// Over the soundboard page: try a sound in the headphones, add it in one click
struct Library : juce::Component
{
    struct Tile : juce::Component
    {
        explicit Tile(size_t i) : index(i)
        {
            momentary(add);
            add.onClick = [this] { if (!mine && onAdd) onAdd(); };
            addAndMakeVisible(add);
            setMouseCursor(juce::MouseCursor::PointingHandCursor);
        }
        void set(bool added) { mine = added; add.setButtonText(added ? tx("Ajouté") : tx("Ajouter")); add.setEnabled(!added); }
        void paint(juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat().reduced(5.0f);
            const auto tint = juce::Colour::fromHSV(std::fmod(0.86f + 0.13f * (float) index, 1.0f), 0.5f, 1.0f, 1.0f);
            g.setColour(playing ? tint.withAlpha(0.16f) : over ? cardTop.brighter(0.06f) : cardTop);
            g.fillRoundedRectangle(r, 14.0f);
            const auto chip = juce::Rectangle<float>(34.0f, 34.0f).withCentre({ r.getX() + 29.0f, r.getCentreY() });
            g.setColour(tint.withAlpha(playing ? 1.0f : 0.16f));
            g.fillRoundedRectangle(chip, 10.0f);
            drawIcon(g, playing ? "wave" : "play", chip.reduced(8.0f), playing ? dark : tint, 1.8f, !playing);
            g.setColour(text);
            g.setFont(font(14.0f, true));
            g.drawText(tx(readySounds()[index].second), r.withTrimmedLeft(58.0f).withTrimmedRight(98.0f), juce::Justification::centredLeft, true);
        }
        void resized() override { add.setBounds(getWidth() - 101, getHeight() / 2 - 17, 90, 34); }
        void mouseEnter(const juce::MouseEvent&) override { over = true; repaint(); }
        void mouseExit(const juce::MouseEvent&) override { over = false; repaint(); }
        void mouseUp(const juce::MouseEvent& e) override { if (e.mouseWasClicked() && onTry) onTry(); }

        const size_t index;
        bool playing = false, over = false, mine = false;
        Pill add { tx("Ajouter"), Pill::Look::chan };
        std::function<void()> onTry, onAdd;
    };

    explicit Library(vx::Soundboard& b) : board(b)
    {
        momentary(back);
        back.onClick = [this] { if (onClose) onClose(); };
        styleLabel(title, 20.0f, text, true);
        title.setText(tx("Sons prêts à l'emploi"), juce::dontSendNotification);
        styleLabel(sub, 13.0f, muted);
        for (size_t i = 0; i < readySounds().size(); ++i)
        {
            auto t = std::make_unique<Tile>(i);
            t->onTry = [this, i]
            {
                juce::String error;
                const bool stop = tiles[i]->playing;
                board.play(stop ? nullptr : board.decode(readyFile(i), error), true);
                trying = stop ? -1 : (int) i;
            };
            t->onAdd = [this, i] { if (onAdd) onAdd(readyFile(i)); refresh(); };
            grid.addAndMakeVisible(*t);
            tiles.push_back(std::move(t));
        }
        view.setViewedComponent(&grid, false);
        view.setScrollBarsShown(true, false);
        view.setScrollBarThickness(8);
        for (auto* c : std::initializer_list<juce::Component*> { &back, &title, &sub, &view }) addAndMakeVisible(c);
        say(tx("Clique sur un son pour l'écouter dans ton casque, toi seul l'entends."), false);
        refresh();
    }
    ~Library() override { board.play(nullptr, true); }

    void say(const juce::String& t, bool bad) { sub.setColour(juce::Label::textColourId, bad ? hot : muted); sub.setText(t, juce::dontSendNotification); }

    void refresh()
    {
        for (auto& t : tiles)
        {
            bool mine = false;
            for (int k = 0; k < board.size(); ++k) mine = mine || board.clip(k).name == tx(readySounds()[t->index].second) || board.clip(k).name == raw(readySounds()[t->index].second);
            if (t->mine != mine) t->set(mine);
            const bool p = (int) t->index == trying && board.isPassing();
            if (t->playing != p) { t->playing = p; t->repaint(); }
        }
    }

    void paint(juce::Graphics& g) override { g.fillAll(dark); }
    void resized() override
    {
        auto r = getLocalBounds();
        auto top = r.removeFromTop(48);
        back.setBounds(top.removeFromLeft(110).withSizeKeepingCentre(110, 40));
        top.removeFromLeft(14);
        title.setBounds(top.removeFromTop(26));
        sub.setBounds(top);
        r.removeFromTop(12);
        view.setBounds(r);
        const int w = r.getWidth() - 10, cols = juce::jmax(1, w / 280), tw = w / cols, th = 68;
        for (size_t i = 0; i < tiles.size(); ++i) tiles[i]->setBounds((int) i % cols * tw, (int) i / cols * th, tw, th);
        grid.setSize(w, ((int) tiles.size() + cols - 1) / cols * th);
    }

    std::function<void()> onClose;
    std::function<void(const juce::File&)> onAdd;

private:
    vx::Soundboard& board;
    int trying = -1;
    Pill back { tx("Retour") };
    juce::Label title, sub;
    Scroller view;
    juce::Component grid;
    std::vector<std::unique_ptr<Tile>> tiles;
};
}
