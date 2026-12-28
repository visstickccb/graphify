#pragma once
#include "ClipEditor.h"
#include "Wheel.h"

namespace ui
{
// At the end of a best-of, over the last bar: who made it
inline juce::Image bestMark()
{
    juce::Image img(juce::Image::ARGB, 640, 104, true, juce::SoftwareImageType());
    juce::Graphics g(img);
    const auto words = tx("Monté tout seul par VX Optic");
    const auto f = font(30.0f, true);
    const float w = juce::GlyphArrangement::getStringWidth(f, words);
    auto r = img.getBounds().toFloat().withSizeKeepingCentre(w + 112.0f, 76.0f);
    g.setColour(dark.withAlpha(0.86f));
    g.fillRoundedRectangle(r, 38.0f);
    drawEye(g, r.removeFromLeft(84.0f).reduced(20.0f).withTrimmedLeft(4.0f), 0.7f, cyan);
    g.setColour(text);
    g.setFont(f);
    g.drawText(words, r, juce::Justification::centredLeft, false);
    return img;
}

// "Best-of": the clips on the left, taken or not, how the video will be on the right
struct BestOfView : juce::Component
{
    using Filter = std::function<std::shared_ptr<const vv::Table>(const juce::File&)>;  // the one in use, for that clip; none when it is neutral
    struct Tile : juce::Component
    {
        Tile(BestOfView& o, juce::File f, bool yes) : owner(o), file(std::move(f)), on(yes) { setMouseCursor(juce::MouseCursor::PointingHandCursor); setRepaintsOnMouseActivity(true); }
        void paint(juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat().reduced(2.0f);
            juce::Path p;
            p.addRoundedRectangle(r, corner(10.0f));
            {
                juce::Graphics::ScopedSaveState s(g);
                g.reduceClipRegion(p);
                g.setColour(juce::Colours::black.withAlpha(0.4f));
                g.fillRect(r);
                g.setOpacity(on ? 1.0f : 0.35f);
                if (const auto img = owner.thumb(file); img.isValid()) g.drawImage(img, r, juce::RectanglePlacement::fillDestination);
            }
            if (on || isMouseOver()) { g.setColour(on ? cyan : juce::Colours::white.withAlpha(0.3f)); g.strokePath(p, juce::PathStrokeType(2.0f)); }
            const auto disc = juce::Rectangle<float>(24.0f, 24.0f).withPosition(r.getRight() - 32.0f, r.getY() + 8.0f);
            g.setColour(on ? cyan : juce::Colours::black.withAlpha(0.5f));
            g.fillEllipse(disc);
            if (on) drawIcon(g, "check", disc.reduced(6.0f), dark, 2.4f);
        }
        void mouseUp(const juce::MouseEvent& e) override { if (getLocalBounds().contains(e.getPosition())) { on = !on; repaint(); owner.counted(); } }
        BestOfView& owner;
        const juce::File file;
        bool on;
    };

    // files: newest first. taken: how many of them are ticked from the start
    BestOfView(const juce::Array<juce::File>& files, int taken, std::function<juce::Image(const juce::File&)> pictures, Filter inUse, bool free)
        : thumb(std::move(pictures)), filter(std::move(inUse)), filtering(filter({}) != nullptr), unsigned_(free)
    {
        styleLabel(heading, 26.0f, text, true);
        heading.setText("Best-of", juce::dontSendNotification);
        styleLabel(sub, 13.5f, muted);
        sub.setText(tx("Choisis tes clips. L'appli trouve l'action dedans, et monte la vidéo sur le rythme de la musique."), juce::dontSendNotification);
        styleLabel(count, 13.5f, text, true);
        styleLabel(song, 12.0f, muted);
        styleLabel(wordsTitle, 13.5f, text, true);
        wordsTitle.setText(tx("Titre au début"), juce::dontSendNotification);
        for (auto* b : { &back, &go }) momentary(*b);
        go.setToggleState(true, juce::dontSendNotification);
        back.onClick = [this] { if (onClose) onClose(); };
        go.onClick = [this] { if (onMake) onMake(result()); };
        words.setMultiLine(false);
        words.setFont(font(14.0f));
        words.setIndents(12, 10);
        words.setInputRestrictions(40);
        words.setText("BEST-OF", false);
        words.setColour(juce::TextEditor::backgroundColourId, juce::Colours::white.withAlpha(0.05f));
        words.setColour(juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
        words.setColour(juce::TextEditor::focusedOutlineColourId, cyan);
        coloured.detail = filtering ? tx("Celui que tu as en ce moment") : tx("Ton filtre est au neutre en ce moment");
        coloured.setEnabled(filtering);
        coloured.setAlpha(filtering ? 1.0f : 0.5f);
        sign.detail = tx("« Monté tout seul par VX Optic », à la fin");
        sign.setToggleState(true, juce::dontSendNotification);
        sign.onClick = [this] { if (!sign.getToggleState() && !unsigned_) { sign.setToggleState(true, juce::dontSendNotification); if (onReserved) onReserved(); } };
        after.detail = tx("Dès 2 clips, quand tu fermes ton jeu");
        view.setViewedComponent(&grid, false);
        view.setScrollBarsShown(true, false);
        view.setScrollBarThickness(6);
        for (auto& f : files)
        {
            tiles.push_back(std::make_unique<Tile>(*this, f, (int) tiles.size() < taken));
            grid.addAndMakeVisible(*tiles.back());
        }
        for (auto* c : std::initializer_list<juce::Component*> { &back, &heading, &sub, &count, &view, &length, &format, &music, &song, &wordsTitle, &words, &coloured, &sign, &after, &go }) addAndMakeVisible(c);
        length.set(1); format.set(2); chose(0);
        counted();
        setWantsKeyboardFocus(true);
    }
    bool keyPressed(const juce::KeyPress& k) override { if (k != juce::KeyPress::escapeKey) return false; back.onClick(); return true; }

    // The video is being made: 0..1; below 0, it is over
    void told(float at)
    {
        making = at >= 0.0f;
        go.setButtonText(making ? tx("Montage… ") + juce::String(juce::roundToInt(at * 100.0f)) + " %" : tx("Monter mon best-of"));
        counted();
    }

    vv::BestOf result() const
    {
        vv::BestOf b;
        for (auto t = tiles.rbegin(); t != tiles.rend(); ++t) if ((*t)->on) b.clips.push_back((*t)->file);  // the oldest first
        b.seconds = seconds;
        b.shape = shape;
        b.own = tune != 2;
        if (tune == 1) b.music = file;
        if (coloured.getToggleState()) for (auto& f : b.clips) b.filters.push_back(filter(f));
        b.title = captionImage(words.getText(), vv::editSize(shape, 1920, 1080));
        if (sign.getToggleState()) b.mark = bestMark();
        return b;
    }

    void paint(juce::Graphics& g) override
    {
        g.setColour(dark);
        g.fillRect(getLocalBounds());
        paintCard(g, left.toFloat());
        paintCard(g, right.toFloat());
    }

    void resized() override
    {
        auto r = getLocalBounds();
        auto top = r.removeFromTop(48);
        back.setBounds(top.removeFromLeft(110).withSizeKeepingCentre(116, 40));
        top.removeFromLeft(14);
        heading.setBounds(top.removeFromTop(28));
        sub.setBounds(top);
        r.removeFromTop(12);
        right = r.removeFromRight(juce::jmin(350, r.getWidth() * 2 / 5));
        r.removeFromRight(16);
        left = r;
        auto l = left.reduced(18, 14);
        count.setBounds(l.removeFromTop(28));
        l.removeFromTop(6);
        view.setBounds(l);
        const int cols = juce::jmax(1, l.getWidth() / 190), w = (l.getWidth() - 10 - (cols - 1) * 8) / cols, h = w * 9 / 16;
        for (int i = 0; i < (int) tiles.size(); ++i) tiles[(size_t) i]->setBounds((i % cols) * (w + 8), (i / cols) * (h + 8), w, h);
        grid.setSize(l.getWidth() - 10, ((int) tiles.size() + cols - 1) / cols * (h + 8));
        auto q = right.reduced(20, 16);
        go.setBounds(q.removeFromBottom(46).expanded(3, 0));
        for (auto* c : { &length, &format, &music }) { c->setBounds(q.removeFromTop(36)); q.removeFromTop(6); }
        song.setBounds(q.removeFromTop(20));
        q.removeFromTop(8);
        wordsTitle.setBounds(q.removeFromTop(24));
        words.setBounds(q.removeFromTop(40));
        q.removeFromTop(14);
        coloured.setBounds(q.removeFromTop(36));
        q.removeFromTop(12);
        sign.setBounds(q.removeFromTop(36));
        q.removeFromTop(12);
        after.setBounds(q.removeFromTop(36));
    }

    Switch after { tx("Tout seul après une partie") };
    std::function<void()> onClose, onReserved;
    std::function<void(const vv::BestOf&)> onMake;

private:
    void counted()
    {
        const int n = (int) std::count_if(tiles.begin(), tiles.end(), [](auto& t) { return t->on; });
        count.setText(n == 0 ? tx("Choisis au moins un clip") : n == 1 ? tx("1 clip choisi") : juce::String(n) + tx(" clips choisis"), juce::dontSendNotification);
        go.setEnabled(n > 0 && !making);
    }
    void sing(int i)
    {
        if (i == 1)
        {
            chooser = std::make_unique<juce::FileChooser>(tx("Choisis ta musique"), juce::File::getSpecialLocation(juce::File::userMusicDirectory), "*.mp3;*.m4a;*.wav;*.flac;*.wma;*.aac;*.mp4");
            chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& fc)
            {
                if (fc.getResult() != juce::File()) { file = fc.getResult(); chose(1); }
            });
            return;
        }
        chose(i);
    }
    void chose(int i)
    {
        tune = i;
        music.set(i);
        song.setText(i == 0 ? tx("Faite par Visxeur : pas de droits d'auteur, tu peux la poster.")
                     : i == 1 ? file.getFileName() : tx("Seulement le son du jeu : pour mettre un son TikTok après."), juce::dontSendNotification);
    }

    const std::function<juce::Image(const juce::File&)> thumb;
    const Filter filter;
    const bool filtering, unsigned_;  // this account may leave the signature out
    double seconds = 30;
    int shape = vv::Edit::zoomed, tune = 0;
    bool making = false;
    juce::File file;  // the player's own music
    std::unique_ptr<juce::FileChooser> chooser;
    Pill back { tx("Retour") }, go { tx("Monter mon best-of"), Pill::Look::grad };
    juce::Label heading, sub, count, song, wordsTitle;
    Scroller view;
    juce::Component grid;
    std::vector<std::unique_ptr<Tile>> tiles;
    Choice length { tx("Durée"), { "15 s", "30 s", "1 min" }, [this](int i) { seconds = i == 0 ? 15 : i == 1 ? 30 : 60; length.set(i); } };
    Choice format { "Format", { tx("Écran"), "TikTok", "Zoom" }, [this](int i) { shape = i; format.set(i); } };
    Choice music { tx("Musique"), { "Visxeur", tx("La tienne"), tx("Sans") }, [this](int i) { sing(i); } };
    juce::TextEditor words;
    Switch coloured { tx("Avec le filtre VX Optic") }, sign { "Signature" };
    juce::Rectangle<int> left, right;
};
}
