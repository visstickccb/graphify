#pragma once
#include "Icons.h"
#include "Soundboard.h"

namespace ui
{
// The styles of a song, in the order of vx::tube::styles()
inline juce::String songStyle(int i) { return i == 0 ? "Club" : i == 1 ? "Trap" : tx("Triste"); }

// Over the soundboard page: which part of a sound the pad plays, and its name. The file keeps everything
struct Scissors : juce::Component
{
    Scissors(vx::Soundboard& b, int i) : board(b), index(i)
    {
        juce::String error;
        const auto& c = board.clip(i);
        all = board.decode(c.file, error);
        if (all != nullptr)
        {
            length = all->seconds();
            from = juce::jlimit(0.0, length, c.from);
            to = c.to > c.from ? juce::jmin(length, c.to) : length;
            const int bins = all->frames / kBin + 1;
            peaks.assign((size_t) bins, 0.0f);
            for (int f = 0; f < all->frames; f += 2)
                for (int ch = 0; ch < all->channels; ++ch) peaks[(size_t) (f / kBin)] = juce::jmax(peaks[(size_t) (f / kBin)], std::abs(all->at(f, ch)));
            // Opened on the part it plays, with some room on both sides
            const double room = juce::jmax(1.0, (to - from) * 0.35);
            left = juce::jmax(0.0, from - room);
            right = juce::jmin(length, to + room);
        }
        styleLabel(title, 20.0f, text, true);
        title.setText(tx("Couper le son"), juce::dontSendNotification);
        styleLabel(help, 13.0f, muted);
        help.setText(tx("Glisse les deux bords. Molette : zoomer. Rien n'est perdu, tu peux recouper plus tard."), juce::dontSendNotification);
        name.setFont(font(15.0f));
        name.setIndents(14, 0);
        name.setJustification(juce::Justification::centredLeft);
        name.setInputRestrictions(60);
        name.setText(c.name, false);
        for (int id : { juce::TextEditor::backgroundColourId, juce::TextEditor::outlineColourId, juce::TextEditor::focusedOutlineColourId, juce::TextEditor::shadowColourId })
            name.setColour(id, juce::Colours::transparentBlack);
        for (auto* p : { &back, &song, &hear, &keep }) momentary(*p);
        keep.setToggleState(true, juce::dontSendNotification);
        back.onClick = [this] { if (onClose) onClose(); };
        hear.onClick = [this] { listen(); };
        song.setTooltip(tx("La phrase choisie devient une chanson, chantée avec la même voix"));
        song.onClick = [this]
        {
            juce::PopupMenu m;
            for (int i = 0; i < 3; ++i) m.addItem(i + 1, songStyle(i));
            juce::Component::SafePointer<Scissors> self(this);
            m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(song).withStandardItemHeight(34), [self](int r)
            {
                if (self != nullptr && r > 0 && self->all != nullptr && self->onSong) self->onSong(self->all, self->from, self->to, r - 1, self->name.getText().trim());
            });
        };
        keep.onClick = [this] { if (onKeep) onKeep(from < 0.01 && to > length - 0.01 ? 0.0 : from, from < 0.01 && to > length - 0.01 ? 0.0 : to, name.getText().trim()); };
        for (auto* c2 : std::initializer_list<juce::Component*> { &back, &title, &help, &name, &song, &hear, &keep }) addAndMakeVisible(c2);
    }
    ~Scissors() override { board.play(nullptr, true); }

    void listen()
    {
        if (all == nullptr) return;
        if (playing && board.isPassing()) { board.play(nullptr, true); return; }
        auto c = std::make_shared<vx::Clip>();
        const int a = (int) (from * all->rate), b = juce::jmin(all->frames, (int) (to * all->rate));
        c->channels = all->channels;
        c->rate = all->rate;
        c->frames = b - a;
        c->pcm.assign(all->pcm.begin() + a * all->channels, all->pcm.begin() + b * all->channels);
        board.play(c, true);
        playing = true;
        playedAt = juce::Time::getMillisecondCounterHiRes();
        playedFrom = from;
    }

    // 30 times a second while it is open
    void refresh()
    {
        if (!playing) return;
        if (!board.isPassing()) playing = false;
        hear.setButtonText(playing ? tx("Arrêter") : tx("Écouter"));
        repaint(wave);
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(dark);
        paintCard(g, wave.toFloat());
        g.setColour(juce::Colours::white.withAlpha(0.05f));
        g.fillRoundedRectangle(name.getBounds().toFloat(), 12.0f);
        if (all == nullptr) return;
        const auto r = inner();
        juce::Graphics::ScopedSaveState clip(g);
        g.reduceClipRegion(wave);
        const float a = xOf(from), b = xOf(to);
        g.setColour(cyan.withAlpha(0.10f));
        g.fillRect(juce::Rectangle<float>(a, r.getY(), b - a, r.getHeight()));
        for (float x = r.getX(); x < r.getRight(); x += 4.0f)
        {
            const int first = (int) (timeAt(x) * all->rate) / kBin, last = (int) (timeAt(x + 4.0f) * all->rate) / kBin;
            float top = 0.0f;
            for (int i = juce::jmax(0, first); i <= last && i < (int) peaks.size(); ++i) top = juce::jmax(top, peaks[(size_t) i]);
            const float h = juce::jmax(2.0f, top * r.getHeight() * 0.92f);
            g.setColour(x + 1.0f >= a && x < b ? cyan : juce::Colours::white.withAlpha(0.18f));
            g.fillRoundedRectangle(x, r.getCentreY() - h * 0.5f, 2.6f, h, 1.3f);
        }
        for (float x : { a, b })
        {
            g.setColour(text);
            g.fillRect(juce::Rectangle<float>(x - 1.0f, r.getY(), 2.0f, r.getHeight()));
            g.fillRoundedRectangle(x - 5.0f, r.getCentreY() - 22.0f, 10.0f, 44.0f, 5.0f);
        }
        if (playing)
        {
            g.setColour(hot);
            g.fillRect(juce::Rectangle<float>(xOf(playedFrom + (juce::Time::getMillisecondCounterHiRes() - playedAt) / 1000.0), r.getY(), 2.0f, r.getHeight()));
        }
        g.setColour(muted);
        g.setFont(font(12.5f, true));
        g.drawText(clock(from), juce::Rectangle<float>(80.0f, 18.0f).withCentre({ juce::jlimit(r.getX() + 40.0f, r.getRight() - 40.0f, a), r.getBottom() + 14.0f }), juce::Justification::centred, false);
        if (b - a > 70.0f || b >= r.getRight() - 40.0f)
            g.drawText(clock(to), juce::Rectangle<float>(80.0f, 18.0f).withCentre({ juce::jlimit(r.getX() + 40.0f, r.getRight() - 40.0f, b), r.getBottom() + 14.0f }), juce::Justification::centred, false);
        g.setColour(text);
        g.drawText(comma(juce::String(to - from, 1)) + " s", wave.toFloat().removeFromTop(30.0f), juce::Justification::centred, false);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        auto top = r.removeFromTop(48);
        back.setBounds(top.removeFromLeft(110).withSizeKeepingCentre(110, 40));
        top.removeFromLeft(14);
        title.setBounds(top.removeFromTop(26));
        help.setBounds(top);
        r.removeFromTop(12);
        auto foot = r.removeFromBottom(56).withTrimmedTop(12);
        keep.setBounds(foot.removeFromRight(150));
        foot.removeFromRight(6);
        hear.setBounds(foot.removeFromRight(130));
        foot.removeFromRight(6);
        song.setBounds(foot.removeFromRight(130));
        foot.removeFromRight(12);
        name.setBounds(foot);
        wave = r;
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (all == nullptr || !wave.contains(e.getPosition())) { holding = 0; return; }
        const float x = e.position.x;
        holding = std::abs(x - xOf(from)) <= std::abs(x - xOf(to)) ? 1 : 2;
        mouseDrag(e);
    }
    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (holding == 0) return;
        const double t = juce::jlimit(0.0, length, timeAt(e.position.x));
        if (holding == 1) from = juce::jlimit(0.0, juce::jmax(0.0, to - 0.1), t);
        else to = juce::jlimit(juce::jmin(length, from + 0.1), length, t);
        repaint(wave);
    }
    void mouseUp(const juce::MouseEvent&) override { if (std::exchange(holding, 0) != 0) { board.play(nullptr, true); playing = false; listen(); } }  // heard at once: no guessing
    void mouseMove(const juce::MouseEvent& e) override
    {
        const bool near = all != nullptr && wave.contains(e.getPosition()) && juce::jmin(std::abs(e.position.x - xOf(from)), std::abs(e.position.x - xOf(to))) < 12.0f;
        setMouseCursor(near ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
    }
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (all == nullptr) return;
        const double at = juce::jlimit(0.0, length, timeAt(e.position.x)), k = std::exp(-(double) w.deltaY * 1.2);
        const double wide = juce::jlimit(0.4, length, (right - left) * k), part = (at - left) / (right - left);
        left = juce::jlimit(0.0, juce::jmax(0.0, length - wide), at - part * wide);
        right = left + wide;
        repaint(wave);
    }

    std::function<void()> onClose;
    std::function<void(double, double, const juce::String&)> onKeep;
    std::function<void(std::shared_ptr<vx::Clip>, double, double, int, const juce::String&)> onSong;
    const int index;

private:
    static constexpr int kBin = 256;
    juce::Rectangle<float> inner() const { return wave.toFloat().reduced(26.0f, 34.0f); }
    float xOf(double t) const { const auto r = inner(); return r.getX() + r.getWidth() * (float) ((t - left) / juce::jmax(0.001, right - left)); }
    double timeAt(float x) const { const auto r = inner(); return left + (right - left) * (x - r.getX()) / r.getWidth(); }
    static juce::String clock(double t) { return juce::String((int) t / 60) + ":" + comma(juce::String(std::fmod(t, 60.0), 1).paddedLeft('0', 4)); }

    vx::Soundboard& board;
    std::shared_ptr<vx::Clip> all;
    std::vector<float> peaks;
    double length = 0.1, from = 0.0, to = 0.1, left = 0.0, right = 0.1, playedAt = 0.0, playedFrom = 0.0;
    int holding = 0;
    bool playing = false;
    juce::Rectangle<int> wave;
    juce::Label title, help;
    juce::TextEditor name;
    Pill back { tx("Retour") }, song { tx("En chanson") }, hear { tx("Écouter") }, keep { tx("Garder"), Pill::Look::grad };
};
} // namespace ui
