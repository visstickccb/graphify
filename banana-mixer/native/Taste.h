#pragma once
#include "BinaryData.h"
#include "VoicePage.h"

// Beside the sign-in: a few voices of the app, tried in the headphones on a ready-made sentence or on one's own. Nothing of it reaches Discord
namespace ui
{
struct Taste : juce::Component, private juce::Timer
{
    static constexpr double kSentence = 4.0;

    Taste(vx::Soundboard& b, vx::Take& t, std::function<double()> r) : board(b), take(t), rate(std::move(r))
    {
        styleLabel(title, 22.0f, text, true);
        title.setText(tx("Essaie, avant de te connecter"), juce::dontSendNotification);
        styleLabel(said, 14.0f, muted, false, juce::Justification::centred);
        said.setText(tx("Mets ton casque et clique sur une voix"), juce::dontSendNotification);
        orb.set(0, true);
        for (auto* c : std::initializer_list<juce::Component*> { &title, &orb, &said, &own }) addAndMakeVisible(c);
        for (auto* id : { "grave", "demon", "robot", "chipmunk", "autotune", "fantome" })
        {
            const int i = vx::characterOf(id);
            auto* tile = tiles.emplace_back(std::make_unique<VoiceTile>(i)).get();
            tile->onClick = [this, i] { if (!recording) hear(i); };
            addAndMakeVisible(tile);
        }
        momentary(own);
        own.onClick = [this]
        {
            if (recording) return;
            board.play(nullptr, true);
            clip = nullptr;
            take.start(rate(), kSentence);
            recording = true;
            since = juce::Time::getMillisecondCounterHiRes();
            say(tx("Parle, je t'écoute…"));
            startTimerHz(30);
        };
    }
    ~Taste() override
    {
        take.stop();
        board.play(nullptr, true);
    }

    void paint(juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        juce::Path p;
        p.addRoundedRectangle(r, corner(14.0f));
        g.setColour(bg);
        g.fillPath(p);
        const juce::Colour glow(faces()[(size_t) who].colour);
        const auto c = orb.getBounds().toFloat().getCentre();
        g.setGradientFill({ glow.withAlpha(0.30f), c.x, c.y, glow.withAlpha(0.0f), c.x, c.y + r.getHeight() * 0.56f, true });
        g.fillPath(p);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(24, 22);
        title.setBounds(r.removeFromTop(30));
        own.setBounds(r.removeFromBottom(46).withSizeKeepingCentre(230, 46));
        r.removeFromBottom(14);
        auto row = r.removeFromBottom(88).expanded(6, 0);
        for (size_t i = 0; i < tiles.size(); ++i) tiles[i]->setBounds(row.removeFromLeft(row.getWidth() / (int) (tiles.size() - i)));
        r.removeFromBottom(8);
        said.setBounds(r.removeFromBottom(26));
        orb.setBounds(r.reduced(0, 6));
    }

private:
    // The sentence that comes with the app, as somebody would say it
    static std::vector<float> ready()
    {
        int size = 0;
        const auto* data = BinaryData::getNamedResource(vxlang::english() ? "saluten_ogg" : "salutfr_ogg", size);
        std::unique_ptr<juce::AudioFormatReader> r(juce::OggVorbisAudioFormat().createReaderFor(new juce::MemoryInputStream(data, (size_t) size, false), true));
        if (r == nullptr) return {};
        juce::AudioBuffer<float> b(1, (int) r->lengthInSamples);
        r->read(&b, 0, b.getNumSamples(), 0, true, false);
        return { b.getReadPointer(0), b.getReadPointer(0) + b.getNumSamples() };
    }

    void say(const juce::String& s)
    {
        said.setText(s, juce::dontSendNotification);
        for (auto& t : tiles) { t->heard = clip != nullptr && t->who == who; t->setEnabled(!recording); t->repaint(); }
        own.setButtonText(recording ? tx("J'écoute…") : mine.empty() ? tx("Avec ma voix, 4 secondes") : tx("Recommencer ma phrase"));
        repaint();
    }

    void hear(int i)  // through the same voice as in the app, on another thread
    {
        who = i;
        orb.set(i, true);
        juce::Thread::launch([self = juce::Component::SafePointer<Taste>(this), i, x = mine.empty() ? ready() : mine, fs = mine.empty() ? 48000.0 : hz]
        {
            vx::Strip s;
            const auto& c = vx::characters()[(size_t) i];
            s.voiceKind = (float) i;
            s.voiceSemis = c.semis;
            s.voiceTimbre = c.timbre;
            s.voiceOn = true;
            auto done = vx::through(s, x, fs, 1.2);
            juce::MessageManager::callAsync([self, done, i]
            {
                if (self == nullptr || self->recording || self->who != i) return;
                self->clip = done;
                self->since = juce::Time::getMillisecondCounterHiRes();
                self->board.play(done, true);
                self->say(tx(faces()[(size_t) i].name) + (i == VoicePage::kFree ? tx(", dans la version gratuite") : tx(", avec Premium")));
                self->startTimerHz(30);
            });
        });
    }

    void timerCallback() override
    {
        const double past = (juce::Time::getMillisecondCounterHiRes() - since) / 1000.0;
        if (recording)
        {
            const float at = take.progress();
            orb.hear(take.loudness(juce::jmax(0.0f, at - 0.02f), 0.02f), 0.0f);
            const bool stuck = past > kSentence + 1.5;  // no microphone at all: nothing comes in
            if (!take.done() && !stuck) return;
            take.stop();
            recording = false;
            stopTimer();
            if (stuck || take.loudest() < 0.01f) { say(tx("Je n'ai rien entendu : ton micro est coupé ou débranché")); return; }
            mine = take.voice();
            hz = take.rate();
            hear(who == 0 ? vx::characterOf("demon") : who);
            return;
        }
        const int from = (int) (past * (clip != nullptr ? clip->rate : 0.0)), to = clip != nullptr ? juce::jmin(clip->frames, from + (int) clip->rate / 30) : 0;
        float peak = 0.0f;
        for (int i = from; i < to; i += 4) peak = juce::jmax(peak, std::abs(clip->at(i, 0)));
        orb.hear(peak, 0.0f);
        if (from < to) return;
        clip = nullptr;
        stopTimer();
        say(said.getText());
    }

    vx::Soundboard& board;
    vx::Take& take;
    std::function<double()> rate;
    juce::Label title, said;
    Orb orb;
    std::vector<std::unique_ptr<VoiceTile>> tiles;
    Pill own { tx("Avec ma voix, 4 secondes"), Pill::Look::grad };
    std::shared_ptr<vx::Clip> clip;  // being played
    std::vector<float> mine;         // what the person said, instead of the ready-made sentence
    double hz = 48000.0, since = 0.0;
    int who = 0;
    bool recording = false;
};
} // namespace ui
