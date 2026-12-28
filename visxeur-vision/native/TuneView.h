#pragma once
#include "ClipEditor.h"
#include "Tuning.h"

namespace ui
{
// "Overclock", in the Performance tab: laid over the PC's side
struct TuneView : juce::Component, private juce::Timer
{
    TuneView()
    {
        setOpaque(true);
        styleLabel(name, 16.0f, text, true);
        styleLabel(title, 16.0f, text, true);
        title.setText(tx("Plus vite que d'origine"), juce::dontSendNotification);
        styleLabel(note, 12.5f, muted, false, juce::Justification::topLeft);
        styleLabel(rules, 13.0f, muted, false, juce::Justification::topLeft);
        for (auto* l : { &note, &rules }) l->setMinimumHorizontalScale(1.0f);
        rules.setText(tx("1. Fais un Test FPS pour avoir ton score d'avant.\n"
                         "2. Essaie « Doux », garde, puis joue dix minutes.\n"
                         "3. Tout va bien ? Monte un peu, et refais le test.\n"
                         "4. Des points à l'écran ou un jeu qui plante : redescends."), juce::dontSendNotification);
        momentary(go);
        momentary(stock);
        go.onClick = [this] { attempt((int) core.slider.getValue(), (int) memory.slider.getValue()); };
        stock.onClick = [this] { core.slider.setValue(0, juce::dontSendNotification); memory.slider.setValue(0, juce::dontSendNotification); attempt(0, 0); };
        for (auto* s : { &core, &memory })
        {
            s->slider.setTextValueSuffix(" MHz");
            s->slider.setDoubleClickReturnValue(true, 0);
            s->slider.onValueChange = [this] { say({}); };
        }
        for (auto* c : std::initializer_list<juce::Component*> { &name, &title, &rules, &level, &core, &memory, &go, &stock, &note }) addAndMakeVisible(c);
        show();
    }

    // "Keep it?": the answer, or false when there is none
    std::function<void(const juce::String& what, std::function<void(bool)>)> onAsk;

    void visibilityChanged() override { if (isVisible()) { first = true; read(); startTimer(1000); } else stopTimer(); }
    void timerCallback() override { if (isShowing()) read(); }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(bg);
        const std::tuple<juce::String, juce::String, float> facts[] {
            { tx("Température"), card.heat > 0 ? juce::String(card.heat) + tx(" °C") : juce::String("?"), (float) card.heat / 100.0f },
            { tx("Travail de la carte"), juce::String(card.load) + " %", (float) card.load / 100.0f },
            { tx("Cœur"), juce::String(card.coreNow) + " MHz", -1.0f }, { tx("Mémoire vidéo"), juce::String(card.memoryNow) + " MHz", -1.0f } };
        auto t = tiles.toFloat();
        const float w = (t.getWidth() - 48.0f) / 4.0f;
        for (auto& [label, value, part] : facts)
        {
            auto r = t.removeFromLeft(w);
            t.removeFromLeft(16.0f);
            paintCard(g, r);
            r = r.reduced(20.0f, 14.0f);
            g.setColour(muted);
            g.setFont(font(12.5f));
            g.drawText(label, r, juce::Justification::topLeft, false);
            g.setColour(text);
            g.setFont(font(22.0f, true));
            g.drawText(card.found ? value : juce::String("-"), r.withTrimmedTop(18.0f), juce::Justification::topLeft, false);
            if (part < 0 || !card.found) continue;
            auto bar = r.removeFromBottom(4.0f);
            g.setColour(juce::Colours::white.withAlpha(0.08f));
            g.fillRoundedRectangle(bar, 2.0f);
            g.setColour(&label == &std::get<0>(facts[0]) && card.heat >= 83 ? hot : cyan);
            g.fillRoundedRectangle(bar.withWidth(juce::jlimit(4.0f, bar.getWidth(), bar.getWidth() * part)), 2.0f);
        }
        paintCard(g, left.toFloat());
        paintCard(g, right.toFloat());
    }

    void resized() override
    {
        auto r = getLocalBounds();
        tiles = r.removeFromTop(86);
        r.removeFromTop(14);
        r = r.withHeight(juce::jmin(330, r.getHeight()));
        right = r.removeFromRight((r.getWidth() - 16) * 2 / 5);
        left = r.withTrimmedRight(16);
        auto a = left.reduced(20, 14);
        name.setBounds(a.removeFromTop(28));
        a.removeFromTop(8);
        level.setBounds(a.removeFromTop(40));
        a.removeFromTop(6);
        core.setBounds(a.removeFromTop(42));
        memory.setBounds(a.removeFromTop(42));
        a.removeFromTop(10);
        auto buttons = a.removeFromTop(44);
        go.setBounds(buttons.removeFromLeft((buttons.getWidth() - 12) / 2));
        stock.setBounds(buttons.withTrimmedLeft(12));
        a.removeFromTop(10);
        note.setBounds(a);
        auto b = right.reduced(20, 14);
        title.setBounds(b.removeFromTop(28));
        b.removeFromTop(8);
        rules.setBounds(b);
    }

private:
    struct Level { const char* name; int core, memory; };
    static constexpr Level levels[] { { "Doux", 60, 300 }, { "Fort", 120, 700 } }, levelsAmd[] { { "Doux", 60, 40 }, { "Fort", 120, 80 } };  // AMD counts the memory's real clock, about a tenth of NVIDIA's
    const Level* list() const { return card.amd ? levelsAmd : levels; }

    void read()
    {
        juce::Thread::launch([self = juce::Component::SafePointer<TuneView>(this)]
        {
            const auto t = vv::cardTune();
            juce::MessageManager::callAsync([self, t] { if (self != nullptr) self->take(t); });
        });
    }

    void take(const vv::CardTune& t)
    {
        const bool moved = t.core != card.core || t.memory != card.memory || t.found != card.found || t.coreMax != card.coreMax;
        card = t;
        if (moved || std::exchange(first, false))
        {
            core.slider.setRange(0, juce::jmax(15, t.coreMax), t.amd ? 10.0 : 15.0);
            memory.slider.setRange(0, juce::jmax(50, t.memoryMax), t.amd ? 10.0 : 50.0);
            core.slider.setValue(t.core, juce::dontSendNotification);
            memory.slider.setValue(t.memory, juce::dontSendNotification);
            show();
        }
        repaint(tiles);
    }

    void attempt(int c, int m)
    {
        if (busy) return;
        busy = true;
        say(tx("Windows te demande ton accord…"));
        auto trial = std::make_shared<vv::TuneTrial>();
        juce::Thread::launch([self = juce::Component::SafePointer<TuneView>(this), trial, c, m]
        {
            const auto error = trial->start(c, m);
            juce::MessageManager::callAsync([self, trial, error, c, m] { if (self != nullptr) self->answered(trial, error, c, m); });
        });
    }

    void answered(std::shared_ptr<vv::TuneTrial> trial, const juce::String& error, int c, int m)
    {
        read();
        if (error.isNotEmpty() || (c <= 0 && m <= 0) || onAsk == nullptr)
        {
            busy = false;
            return say(error.isNotEmpty() ? error : tx("Ta carte est revenue à son réglage d'origine."), error.isNotEmpty());
        }
        onAsk("+" + juce::String(c) + tx(" MHz sur le cœur, +") + juce::String(m) + tx(" MHz sur la mémoire"), [self = juce::Component::SafePointer<TuneView>(this), trial](bool keep)
        {
            juce::Thread::launch([self, trial, keep]
            {
                trial->answer(keep);
                juce::MessageManager::callAsync([self, keep]
                {
                    if (self == nullptr) return;
                    self->busy = false;
                    self->read();
                    self->say(keep ? (self->card.amd ? tx("Gardé. Joue dix minutes, puis refais un Test FPS. Pour revenir : « Remettre d'origine ».")
                                                     : tx("Gardé, jusqu'au prochain redémarrage du PC. Joue dix minutes, puis refais un Test FPS."))
                                   : tx("Annulé : la carte est revenue comme avant."));
                });
            });
        });
    }

    void say(const juce::String& s, bool bad = false) { said = s; wrong = bad; show(); }

    void show()
    {
        const bool can = card.found && card.coreMax + card.memoryMax > 0;
        name.setText(card.found ? juce::String(card.name) : tx("Pas de carte NVIDIA ou AMD trouvée"), juce::dontSendNotification);
        int now = -1;
        for (int i = 0; i < (int) std::size(levels); ++i) if ((int) core.slider.getValue() == list()[i].core && (int) memory.slider.getValue() == list()[i].memory) now = i;
        level.set(now);
        core.setEnabled(card.coreMax > 0);
        memory.setEnabled(card.memoryMax > 0);
        go.setEnabled(can && !busy);
        go.setToggleState(true, juce::dontSendNotification);
        stock.setEnabled(can && !busy && (card.core != 0 || card.memory != 0));
        for (auto* c : std::initializer_list<juce::Component*> { &level, &core, &memory, &go, &stock }) c->setAlpha(can && c->isEnabled() ? 1.0f : 0.4f);
        level.setEnabled(can);
        note.setColour(juce::Label::textColourId, wrong ? hot : muted);
        note.setText(said.isNotEmpty() ? said
                     : !card.found ? tx("Il faut une carte NVIDIA ou AMD avec son pilote à jour.")
                     : !can && card.amd ? tx("Cette carte AMD ne se règle pas d'ici : il faut une RX 5000 ou plus récente, avec AMD Software à jour.")
                     : !can ? tx("Cette carte est verrouillée par son fabricant. C'est le cas de beaucoup de PC portables.")
                     : card.amd ? tx("La tension n'est jamais touchée. Sans réponse de ta part, ou si l'écran devient noir, tout revient seul en 22 secondes. Tes ventilateurs et tes autres réglages AMD ne bougent pas.")
                     : tx("La tension n'est jamais touchée. Sans réponse de ta part, ou si l'écran devient noir, tout revient seul en 22 secondes. Un redémarrage du PC remet aussi la carte d'origine."),
                     juce::dontSendNotification);
    }

    vv::CardTune card;
    bool first = true, busy = false, wrong = false;
    juce::String said;
    juce::Label name, title, note, rules;
    Choice level { tx("Niveau"), { tx("Doux"), tx("Fort") }, [this](int i)
    {
        core.slider.setValue(juce::jmin(list()[i].core, card.coreMax), juce::dontSendNotification);
        memory.slider.setValue(juce::jmin(list()[i].memory, card.memoryMax), juce::dontSendNotification);
        say({});
    } };
    Slide core { tx("Cœur") }, memory { tx("Mémoire") };
    Pill go { tx("Essayer"), Pill::Look::grad }, stock { tx("Remettre d'origine"), Pill::Look::plain };
    juce::Rectangle<int> tiles, left, right;
};
}
