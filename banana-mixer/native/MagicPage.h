#pragma once
#include "Controls.h"
#include "Icons.h"
#include "Magic.h"
#include "Soundboard.h"
#include <thread>

namespace ui
{
// Over the effects page: three seconds of silence, six of voice, and the channel is set for that microphone. Nothing changes before "Garder"
struct MagicPage : juce::Component
{
    static constexpr double kQuiet = 3.0, kAll = 9.0, kHeardFrom = 2.2;  // what is played back starts with a little of the noise

    MagicPage(vx::Mixer& m, vx::Soundboard& b, vx::Take& t, double fs, bool compressor) : mixer(m), board(b), take(t), rate(fs), compAllowed(compressor)
    {
        styleLabel(title, 20.0f, text, true);
        title.setText(tx("Réglage magique"), juce::dontSendNotification);
        styleLabel(sub, 13.0f, muted);
        for (auto* p : { &back, &go, &again, &keep }) { momentary(*p); addChildComponent(p); }
        go.setToggleState(true, juce::dontSendNotification);
        keep.setToggleState(true, juce::dontSendNotification);
        back.onClick = [this] { if (onClose) onClose(); };
        go.onClick = again.onClick = [this] { begin(); };
        keep.onClick = [this] { if (onKeep) onKeep(result, take.channel(), take.both()); };
        for (int i = 0; i < 2; ++i)
        {
            sides[i].onClick = [this, i] { hear(i); };
            addChildComponent(sides[i]);
        }
        sides[0].name = tx("Avant");
        sides[1].name = tx("Après");
        for (auto* c : std::initializer_list<juce::Component*> { &title, &sub }) addAndMakeVisible(c);
        show(State::ready);
    }
    ~MagicPage() override { take.stop(); board.play(nullptr, true); }

    // 30 times a second while it is open
    void refresh()
    {
        if (state == State::recording)
        {
            if (take.done()) { think(); return; }
            const float p = take.progress();
            if (p <= 0.0f && juce::Time::getMillisecondCounterHiRes() - began > 2500.0) { fail(tx("Ton micro n'envoie rien : choisis-le dans l'onglet Sortie.")); return; }
            const bool speaking = p * kAll >= kQuiet;
            if (speaking != spoke) { spoke = speaking; if (speaking) board.blip(true); }
            level += (juce::jmin(1.0f, std::sqrt(take.loudness(juce::jmax(0.0f, p - 0.012f), 0.012f)) * 1.5f) - level) * 0.45f;
            repaint(stage);
        }
        if (state == State::thinking) { turn += 0.12f; repaint(stage); }
        if (state == State::result)
        {
            if (playing >= 0 && !board.isPassing()) playing = -1;
            for (int i = 0; i < 2; ++i)
            {
                const float at = playing == i ? juce::jlimit(0.0f, 1.0f, (float) (now() / sides[i].clip->seconds())) : -1.0f;
                if (at != sides[i].at) { sides[i].at = at; sides[i].repaint(); }
            }
        }
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(dark);
        paintCard(g, stage.toFloat());
        if (state == State::result) { paintResult(g); return; }
        const auto r = stage.toFloat();
        const juce::Point<float> c(r.getCentreX(), r.getY() + r.getHeight() * 0.40f);
        const float R = juce::jmin(110.0f, r.getHeight() * 0.25f);
        const float p = state == State::recording ? take.progress() : 0.0f;
        g.setColour(cyan.withAlpha(0.08f));
        g.fillEllipse(juce::Rectangle<float>(2.0f * R, 2.0f * R).withCentre(c).expanded(16.0f + 60.0f * level));
        g.setColour(cyan.withAlpha(0.16f));
        g.fillEllipse(juce::Rectangle<float>(2.0f * R, 2.0f * R).withCentre(c).expanded(4.0f + 26.0f * level));
        g.setColour(cardTop);
        g.fillEllipse(juce::Rectangle<float>(2.0f * R, 2.0f * R).withCentre(c));
        juce::Path track, done;
        track.addCentredArc(c.x, c.y, R - 5.0f, R - 5.0f, 0.0f, 0.0f, juce::MathConstants<float>::twoPi, true);
        g.setColour(juce::Colours::white.withAlpha(0.08f));
        g.strokePath(track, juce::PathStrokeType(7.0f));
        const float from = state == State::thinking ? turn : 0.0f, to = state == State::thinking ? turn + 1.6f : p * juce::MathConstants<float>::twoPi;
        if (to > from)
        {
            done.addCentredArc(c.x, c.y, R - 5.0f, R - 5.0f, 0.0f, from, to, true);
            g.setColour(state == State::recording && !spoke ? muted : cyan);
            g.strokePath(done, juce::PathStrokeType(7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        if (state == State::recording)
        {
            g.setColour(text);
            g.setFont(font(R * 0.72f, true));
            g.drawText(juce::String((int) std::ceil(juce::jmax(0.01, spoke ? kAll - p * kAll : kQuiet - p * kAll))), juce::Rectangle<float>(2.0f * R, 2.0f * R).withCentre(c), juce::Justification::centred, false);
        }
        else drawIcon(g, state == State::failed ? "mute" : "mic", juce::Rectangle<float>(R * 0.8f, R * 0.8f).withCentre(c), state == State::failed ? hot : cyan, 1.6f);
        auto words = r.withTop(c.y + R + 38.0f);
        g.setColour(text);
        g.setFont(font(26.0f, true));
        g.drawText(state == State::ready ? tx("9 secondes, et ton micro est réglé") : state == State::failed ? tx("On recommence ?") : state == State::thinking ? tx("Je règle tout…") : spoke ? tx("Parle !") : tx("Chut…"),
                   words.removeFromTop(34.0f), juce::Justification::centred, true);
        g.setColour(state == State::failed ? hot : muted);
        g.setFont(font(15.0f));
        g.drawText(state == State::ready ? tx("3 secondes de silence, puis tu parles normalement. Je m'occupe du volume, du bruit et du timbre.")
                   : state == State::failed ? why : state == State::thinking ? juce::String()
                   : spoke ? tx("Normalement, comme à tes potes. Raconte ta dernière partie.") : tx("Ne dis rien : j'écoute le bruit de ta pièce."),
                   words.removeFromTop(26.0f).reduced(20.0f, 0.0f), juce::Justification::centred, true);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        auto top = r.removeFromTop(48);
        back.setBounds(top.removeFromLeft(110).withSizeKeepingCentre(110, 40));
        top.removeFromLeft(14);
        title.setBounds(top.removeFromTop(26));
        sub.setBounds(top);
        r.removeFromTop(12);
        stage = r;
        go.setBounds(juce::Rectangle<int>(220, 46).withCentre({ r.getCentreX(), r.getBottom() - 52 }));
        auto in = r.reduced(20);
        auto foot = in.removeFromBottom(46);
        keep.setBounds(foot.removeFromRight(240));
        foot.removeFromRight(6);
        again.setBounds(foot.removeFromRight(130));
        in.removeFromBottom(16);
        list = in.removeFromRight(juce::jmax(330, in.getWidth() * 2 / 5));
        in.removeFromRight(20);
        for (int i = 0; i < 2; ++i) sides[i].setBounds(i == 0 ? in.removeFromTop((in.getHeight() - 14) / 2) : in.withTrimmedTop(14));
    }

    std::function<void()> onClose;
    std::function<void(const vx::Tuned&, int, bool)> onKeep;

private:
    enum class State { ready, recording, thinking, result, failed };

    // One of the two recordings, to click
    struct Side : juce::Component
    {
        Side() { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
        void set(std::shared_ptr<vx::Clip> c)
        {
            clip = std::move(c);
            for (size_t i = 0; i < std::size(bars); ++i)
            {
                bars[i] = 0.0f;
                const int a = (int) (i * (size_t) clip->frames / std::size(bars)), b = (int) ((i + 1) * (size_t) clip->frames / std::size(bars));
                for (int f = a; f < b; f += 3) bars[i] = juce::jmax(bars[i], std::abs(clip->at(f, 0)));
            }
        }
        void paint(juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat().reduced(1.0f);
            const auto tint = after ? cyan : text.withAlpha(0.75f);
            g.setColour(at >= 0.0f ? tint.withAlpha(0.13f) : juce::Colours::white.withAlpha(isMouseOver() ? 0.07f : 0.035f));
            g.fillRoundedRectangle(r, 18.0f);
            auto in = r.reduced(20.0f, 16.0f);
            auto head = in.removeFromTop(34.0f);
            const auto chip = head.removeFromLeft(34.0f);
            g.setColour(tint.withAlpha(at >= 0.0f ? 1.0f : 0.18f));
            g.fillRoundedRectangle(chip, 11.0f);
            drawIcon(g, at >= 0.0f ? "wave" : "play", chip.reduced(9.0f), at >= 0.0f ? dark : tint, 1.8f, at < 0.0f);
            g.setColour(text);
            g.setFont(font(18.0f, true));
            g.drawText(name, head.withTrimmedLeft(12.0f), juce::Justification::centredLeft, true);
            g.setColour(muted);
            g.setFont(font(13.0f));
            g.drawText(at >= 0.0f ? tx("Clique sur l'autre pour comparer") : tx("Écouter"), head, juce::Justification::centredRight, true);
            in.removeFromTop(8.0f);
            const float w = in.getWidth() / (float) std::size(bars);
            for (size_t i = 0; i < std::size(bars); ++i)
            {
                const float h = juce::jmax(2.0f, bars[i] * in.getHeight());
                g.setColour(tint.withAlpha(at < 0.0f || (float) i / (float) std::size(bars) <= at ? 1.0f : 0.35f));
                g.fillRoundedRectangle(in.getX() + (float) i * w, in.getCentreY() - h * 0.5f, w * 0.62f, h, w * 0.31f);
            }
        }
        void mouseEnter(const juce::MouseEvent&) override { repaint(); }
        void mouseExit(const juce::MouseEvent&) override { repaint(); }
        void mouseUp(const juce::MouseEvent& e) override { if (e.mouseWasClicked() && onClick) onClick(); }
        juce::String name;
        std::shared_ptr<vx::Clip> clip;
        float bars[110] {}, at = -1.0f;
        bool after = false;
        std::function<void()> onClick;
    };

    void show(State s)
    {
        state = s;
        back.setVisible(true);
        go.setVisible(s == State::ready || s == State::failed);
        for (auto* c : std::initializer_list<juce::Component*> { &again, &keep, &sides[0], &sides[1] }) c->setVisible(s == State::result);
        sub.setText(s == State::result ? tx("Écoute la différence dans ton casque. Rien ne change tant que tu n'as pas gardé.") : tx("Le micro s'accorde tout seul à ta voix et à ta pièce."), juce::dontSendNotification);
        repaint();
    }
    void begin()
    {
        board.play(nullptr, true);
        playing = -1;
        spoke = false;
        level = 0.0f;
        began = juce::Time::getMillisecondCounterHiRes();
        take.start(rate, kAll);
        show(State::recording);
    }
    void fail(const juce::String& reason)
    {
        take.stop();
        why = reason;
        level = 0.0f;
        show(State::failed);
    }

    void think()
    {
        level = 0.0f;
        show(State::thinking);
        struct Work { std::vector<float> x; vx::Strip now; vx::Tuned t; std::shared_ptr<vx::Clip> heard[2]; };
        auto w = std::make_shared<Work>();
        w->x = take.voice();
        w->now.like(mixer.strips[(size_t) take.channel()]);
        w->now.voiceOn.store(false);
        w->now.boost.on.store(false);  // the microphone is tuned, not the effect that comes after it
        juce::Component::SafePointer<MagicPage> self(this);
        juce::Thread::launch([self, w, fs = rate, comp = compAllowed, both = take.both()]
        {
            w->t = vx::tune(w->x, fs, kQuiet, w->now, comp, both);
            if (w->t.heard)
            {
                w->heard[0] = later(*vx::through(w->now, w->x, fs, 0.0), kHeardFrom);
                vx::Strip s;
                s.nrOn.store(w->t.nr);
                s.nrAmount.store(w->t.nrAmount);
                w->t.apply(s);
                w->heard[1] = later(*vx::through(s, w->x, fs, 0.0), kHeardFrom);
            }
            juce::MessageManager::callAsync([self, w]
            {
                if (self == nullptr) return;
                if (!w->t.heard) { self->fail(tx("Je ne t'ai presque pas entendu. Rapproche-toi du micro, ou monte-le dans Windows.")); return; }
                self->result = w->t;
                for (int i = 0; i < 2; ++i) self->sides[i].set(w->heard[i]);
                self->sides[1].after = true;
                self->describe();
                self->show(State::result);
            });
        });
    }

    // The end of a clip, from a moment on: the two sides can be swapped in the middle of a word
    static std::shared_ptr<vx::Clip> later(const vx::Clip& c, double from)
    {
        auto o = std::make_shared<vx::Clip>();
        const int a = juce::jlimit(0, c.frames, (int) (from * c.rate));
        o->rate = c.rate;
        o->channels = c.channels;
        o->frames = c.frames - a;
        o->pcm.assign(c.pcm.begin() + a * c.channels, c.pcm.end());
        return o;
    }
    double now() const { return startedAt + (juce::Time::getMillisecondCounterHiRes() - pressed) / 1000.0; }
    void hear(int side)
    {
        const bool going = playing >= 0 && board.isPassing();
        if (going && playing == side) { board.play(nullptr, true); playing = -1; return; }
        startedAt = going ? now() : 0.0;
        pressed = juce::Time::getMillisecondCounterHiRes();
        board.play(later(*sides[side].clip, startedAt), true);
        playing = side;
    }

    void describe()
    {
        lines.clear();
        const auto& t = result;
        const auto db = [](double v) { return juce::String(juce::roundToInt(std::abs(v))) + " dB"; };
        const double up = t.after - t.before;
        if (t.weak) lines.push_back({ "up", tx("Micro encore trop faible"), tx("Monte son volume dans le son de Windows, puis recommence."), true });
        else lines.push_back({ up < -1.5 ? "down" : up > 1.5 ? "up" : "check", up < -1.5 ? tx("Volume baissé de ") + db(up) : up > 1.5 ? tx("Volume monté de ") + db(up) : tx("Volume déjà parfait"), tx("Tes potes n'ont plus à toucher à ton curseur."), false });
        const double cleaner = juce::jmin(60.0, t.noiseAfter) - t.noiseBefore;
        const bool cleaned = (t.nr || t.gate) && cleaner > 3.0;
        lines.push_back({ cleaned ? "wave" : "check", cleaned ? tx("Bruit de fond : ") + db(cleaner) + tx(" de moins") : tx("Pas de bruit de fond"), cleaned ? tx("Ventilo, clavier et souffle s'effacent.") : tx("Ta pièce est déjà silencieuse."), false });
        juce::StringArray tone;
        if (t.eq[0] <= -2.0f || t.eq[1] <= -2.0f) tone.add(tx("basses calmées"));
        if (t.eq[1] >= 2.0f) tone.add(tx("voix plus chaude"));
        if (t.eq[3] >= 1.5f || t.eq[4] >= 1.5f) tone.add(tx("mots plus nets"));
        if (t.eq[4] <= -2.0f || t.eq[5] <= -2.0f) tone.add(tx("aigus adoucis"));
        lines.push_back({ "sliders", tx("Timbre accordé à ta voix"), tone.isEmpty() ? tx("À peine : ton micro sonne déjà bien.") : tone.joinIntoString(", ").substring(0, 1).toUpperCase() + tone.joinIntoString(", ").substring(1) + ".", false });
        if (compAllowed) lines.push_back({ "half", tx("Volume régulier"), tx("Tes cris et tes murmures se rapprochent."), false });
        else lines.push_back({ "lock", tx("Volume régulier"), tx("Le compresseur vient avec Booster ou Premium."), false });
        lines.push_back({ "check", tx("Plus de saturation"), tx("Le limiteur retient tout ce qui dépasse."), false });
    }
    void paintResult(juce::Graphics& g) const
    {
        auto r = list.toFloat();
        const float h = juce::jmin(72.0f, r.getHeight() / (float) juce::jmax(1, (int) lines.size()));
        for (auto& l : lines)
        {
            auto row = r.removeFromTop(h);
            const auto tint = l.bad ? hot : l.icon == "lock" ? muted : cyan;
            const auto chip = juce::Rectangle<float>(38.0f, 38.0f).withPosition(row.getX(), row.getY() + (h - 38.0f) * 0.5f);
            g.setColour(tint.withAlpha(0.15f));
            g.fillRoundedRectangle(chip, 12.0f);
            drawIcon(g, l.icon, chip.reduced(10.0f), tint, 1.8f);
            row.removeFromLeft(52.0f);
            g.setColour(l.icon == "lock" ? muted : text);
            g.setFont(font(15.5f, true));
            g.drawText(l.title, row.withHeight(22.0f).withY(row.getCentreY() - 21.0f), juce::Justification::centredLeft, true);
            g.setColour(muted);
            g.setFont(font(13.0f));
            g.drawFittedText(l.detail, row.withHeight(20.0f).withY(row.getCentreY() + 1.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.85f);
        }
    }

    struct Line { juce::String icon, title, detail; bool bad; };
    vx::Mixer& mixer;
    vx::Soundboard& board;
    vx::Take& take;
    const double rate;
    const bool compAllowed;
    State state = State::ready;
    vx::Tuned result;
    std::vector<Line> lines;
    juce::String why;
    juce::Rectangle<int> stage, list;
    bool spoke = false;
    int playing = -1;
    float level = 0.0f, turn = 0.0f;
    double began = 0.0, startedAt = 0.0, pressed = 0.0;
    juce::Label title, sub;
    Pill back { tx("Retour") }, go { tx("C'est parti"), Pill::Look::grad }, again { tx("Refaire") }, keep { tx("Garder ces réglages"), Pill::Look::grad };
    Side sides[2];
};
} // namespace ui
