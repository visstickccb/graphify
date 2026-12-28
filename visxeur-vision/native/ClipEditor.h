#pragma once
#include "Clips.h"
#include "Screens.h"

namespace ui
{
// A question and its possible answers, one picked
struct Choice : juce::Component
{
    Choice(const juce::String& title, const juce::StringArray& answers, std::function<void(int)> pick)
    {
        styleLabel(label, 13.5f, text, true);
        label.setText(title, juce::dontSendNotification);
        addAndMakeVisible(label);
        for (int i = 0; i < answers.size(); ++i)
        {
            pills.push_back(std::make_unique<Pill>(answers[i], Pill::Look::chan));
            momentary(*pills.back());
            pills.back()->onClick = [this, pick, i] { if (kept.contains(i) && onKept) onKept(); else pick(i); };
            addAndMakeVisible(*pills.back());
        }
    }
    // An answer kept for Boosters and Premium: a padlock, and onKept instead of the choice
    void keep(int i, bool on) { if (on) kept.add(i); else kept.removeValue(i); repaint(); }
    void paintOverChildren(juce::Graphics& g) override
    {
        for (const int i : kept)
        {
            const auto dot = juce::Rectangle<float>(17.0f, 17.0f).withCentre(pills[(size_t) i]->getBounds().toFloat().getTopRight().translated(-7.0f, 7.0f));  // on the corner: the pill is too narrow for both
            g.setColour(raised);
            g.fillEllipse(dot);
            drawIcon(g, "lock", dot.reduced(3.0f), gradeFor(1).colour.brighter(0.3f), 1.5f);
        }
    }
    void set(int i) { for (size_t k = 0; k < pills.size(); ++k) pills[k]->setToggleState((int) k == i, juce::dontSendNotification); }
    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds(r.removeFromLeft(74));
        const int w = r.getWidth() / juce::jmax(1, (int) pills.size());
        for (auto& p : pills) p->setBounds(r.removeFromLeft(w).reduced(2, 0));
    }
    juce::Label label;
    std::vector<std::unique_ptr<Pill>> pills;
    juce::SortedSet<int> kept;
    std::function<void()> onKept;
};

// A name, its slider and its value
struct Slide : juce::Component
{
    explicit Slide(const juce::String& label)
    {
        styleLabel(name, 13.5f, text.withAlpha(0.9f));
        name.setText(label, juce::dontSendNotification);
        slider.setSliderStyle(juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 58, 26);
        slider.setScrollWheelEnabled(false);
        slider.setSliderSnapsToMousePosition(false);
        name.setInterceptsMouseClicks(false, false);
        addAndMakeVisible(slider);
        addAndMakeVisible(name);
    }
    void resized() override { slider.setBounds(getLocalBounds()); name.setBounds(getLocalBounds().withHeight(26).withTrimmedRight(62)); }
    juce::Label name;
    juce::Slider slider;
};

// The words laid over a video of that size: dark on a white label, on as many lines as needed (four at most)
inline juce::Image captionImage(const juce::String& words, juce::Point<int> video)
{
    if (words.trim().isEmpty()) return {};
    const float size = (float) juce::jmin(video.x, video.y) * 0.062f, pad = size * 0.55f;
    juce::AttributedString s;
    s.append(words.trim(), font(size, true), dark);
    s.setJustification(juce::Justification::horizontallyCentred);
    s.setWordWrap(juce::AttributedString::byWord);
    juce::TextLayout lines;
    lines.createLayout(s, (float) video.x * 0.8f);
    float wide = 0;
    for (auto& l : lines) wide = juce::jmax(wide, l.getLineBoundsX().getLength());
    juce::Image img(juce::Image::ARGB, video.x & ~1, juce::jmin(video.y, juce::roundToInt(juce::jmin(lines.getHeight(), size * 5.0f) + pad * 1.4f)) & ~1, true, juce::SoftwareImageType());
    juce::Graphics g(img);
    const auto area = img.getBounds().toFloat();
    g.setColour(juce::Colours::white);
    g.fillRoundedRectangle(area.withSizeKeepingCentre(juce::jmin(area.getWidth(), wide + pad * 2), area.getHeight()), size * 0.4f);
    lines.draw(g, area.withSizeKeepingCentre(lines.getWidth(), lines.getHeight()));
    return img;
}

inline juce::String clock(double s) { return juce::String((int) s / 60) + ":" + juce::String((int) s % 60).paddedLeft('0', 2) + "," + juce::String((int) (s * 10) % 10); }

// The sound of the clip, what is kept of it (white handles) and its slowed part (coloured band)
struct Timeline : juce::Component, juce::SettableTooltipClient
{
    static constexpr float kEdge = 9.0f;
    float x(double t) const { return kEdge + (float) (t / length) * ((float) getWidth() - 2 * kEdge); }
    double at(float px) const { return juce::jlimit(0.0, length, (double) (px - kEdge) / (getWidth() - 2 * kEdge) * length); }

    void paint(juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced(0, 6);
        g.setColour(juce::Colours::white.withAlpha(0.04f));
        g.fillRoundedRectangle(r, 10.0f);
        const float a = x(cut.start), b = x(cut.end), mid = r.getCentreY();
        g.setColour(cyan.withAlpha(0.12f));
        g.fillRect(juce::Rectangle<float>(a, r.getY(), b - a, r.getHeight()));
        if (cut.speed < 1)
        {
            const auto z = juce::Rectangle<float>(x(cut.from()), r.getY(), x(cut.to()) - x(cut.from()), r.getHeight());
            g.setColour(magenta.withAlpha(0.28f));
            g.fillRect(z);
            g.setColour(magenta);
            g.fillRect(z.withWidth(3.0f));
            g.fillRect(z.withLeft(z.getRight() - 3.0f));
            g.setFont(font(11.0f, true));
            if (z.getWidth() > 54) g.drawText(tx("ralenti"), z.reduced(8, 3), juce::Justification::topLeft, false);
        }
        for (size_t i = 0; i < wave.size(); ++i)
        {
            const double t = length * ((double) i + 0.5) / (double) wave.size();
            const float px = x(t), h = juce::jmax(2.0f, std::sqrt(wave[i]) * (r.getHeight() - 16));
            g.setColour(juce::Colours::white.withAlpha(t < cut.start || t > cut.end ? 0.14f : 0.62f));
            g.fillRect(px - 1.0f, mid - h * 0.5f, 2.0f, h);
        }
        for (const float e : { a, b })
        {
            const auto h = juce::Rectangle<float>(8.0f, r.getHeight()).withCentre({ e, mid });
            g.setColour(juce::Colours::white);
            g.fillRoundedRectangle(h, 4.0f);
            g.setColour(dark.withAlpha(0.5f));
            g.fillRoundedRectangle(h.withSizeKeepingCentre(2.0f, 14.0f), 1.0f);
        }
        const float p = x(head);
        g.setColour(hot);
        g.fillRect(p - 1.0f, 0.0f, 2.0f, (float) getHeight());
        g.fillEllipse(p - 5.0f, 0.0f, 10.0f, 10.0f);
    }

    // The nearest handle under the mouse; those of the slowed part first, they are inside
    int handleAt(float px) const
    {
        const float d[] { std::abs(px - x(cut.start)), std::abs(px - x(cut.end)), cut.speed < 1 ? std::abs(px - x(cut.from())) : 1e9f, cut.speed < 1 ? std::abs(px - x(cut.to())) : 1e9f };
        int best = 2;
        for (int i : { 3, 0, 1 }) if (d[i] < d[best]) best = i;
        return d[best] <= 10.0f ? best : -1;
    }
    void mouseMove(const juce::MouseEvent& e) override { setMouseCursor(handleAt(e.position.x) >= 0 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::PointingHandCursor); }
    void mouseDown(const juce::MouseEvent& e) override { held = handleAt(e.position.x); mouseDrag(e); }
    void mouseDrag(const juce::MouseEvent& e) override
    {
        const double t = at(e.position.x), least = juce::jmin(1.0, length);
        if (held == 0) cut.start = juce::jlimit(0.0, cut.end - least, t);
        if (held == 1) cut.end = juce::jlimit(cut.start + least, length, t);
        if (held == 2) cut.slowFrom = juce::jlimit(cut.start, juce::jmax(cut.start, cut.to() - 0.3), t);
        if (held == 3) cut.slowTo = juce::jlimit(juce::jmin(cut.end, cut.from() + 0.3), cut.end, t);
        head = held < 0 ? juce::jlimit(cut.start, cut.end, t) : held == 0 ? cut.start : held == 1 ? cut.end : held == 2 ? cut.from() : cut.to();
        repaint();
        if (onMove) onMove();
    }

    double length = 1, head = 0;
    vv::Cut cut;
    std::vector<float> wave;
    std::function<void()> onMove;

private:
    int held = -1;
};

// The video as it will be: its format, its filter (already in the picture) and its words
struct EditView : juce::Component
{
    void paint(juce::Graphics& g) override
    {
        const auto size = vv::editSize(shape, video.x, video.y);
        const auto r = juce::RectanglePlacement(juce::RectanglePlacement::centred).appliedTo(juce::Rectangle<float>((float) size.x, (float) size.y), getLocalBounds().toFloat());
        juce::Path round;
        round.addRoundedRectangle(r, 10.0f);
        g.reduceClipRegion(round);
        g.fillAll(juce::Colours::black);
        if (picture.isValid())
        {
            if (shape == vv::Edit::bands)
            {
                const int w = picture.getWidth(), h = picture.getHeight(), cw = juce::jmin(w, h * 9 / 16);
                g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
                g.drawImage(picture.getClippedImage({ (w - cw) / 2, 0, cw, h }).rescaled(18, 32).rescaled(72, 128), r, juce::RectanglePlacement::stretchToFit);
                g.setColour(juce::Colours::black.withAlpha(0.5f));
                g.fillRect(r);
                g.setOpacity(1.0f);
                g.drawImage(picture, r, juce::RectanglePlacement::centred);
            }
            else g.drawImage(picture, r, juce::RectanglePlacement::fillDestination);
        }
        if (caption.isValid())
        {
            const float k = r.getWidth() / (float) caption.getWidth(), h = k * (float) caption.getHeight();
            g.drawImage(caption, { r.getX(), juce::jlimit(r.getY(), r.getBottom() - h, r.getY() + captionAt * r.getHeight() - h * 0.5f), r.getWidth(), h });
        }
    }
    void mouseUp(const juce::MouseEvent&) override { if (onClick) onClick(); }

    juce::Image picture, caption;
    juce::Point<int> video { 1920, 1080 };
    int shape = 0;
    float captionAt = 0.15f;
    std::function<void()> onClick;
};

// Over the clips page: cut, slow down, write on it, then make the video
struct ClipEditor : juce::Component, private juce::Timer
{
    using Filter = std::shared_ptr<const vv::Table>;

    ClipEditor(const juce::File& f, Filter inUse) : file(f), filter(std::move(inUse)), player(f)
    {
        styleLabel(heading, 26.0f, text, true);
        heading.setText(tx("Modifier le clip"), juce::dontSendNotification);
        styleLabel(times, 13.5f, muted, false, juce::Justification::centredRight);
        styleLabel(help, 12.5f, muted);
        help.setText(tx("Tire les poignées blanches pour couper le début et la fin."), juce::dontSendNotification);
        styleLabel(wordsTitle, 13.5f, text, true);
        wordsTitle.setText(tx("Texte"), juce::dontSendNotification);
        for (auto* b : { &back, &playing, &make }) momentary(*b);
        back.onClick = [this] { if (onClose) onClose(); };
        playing.onClick = view.onClick = [this] { toggle(); };
        make.onClick = [this] { if (onMake) onMake(result()); };
        make.setToggleState(true, juce::dontSendNotification);
        make.setEnabled(false);
        line.onMove = [this] { player.show(line.head); told(); };
        words.setMultiLine(false);
        words.setFont(font(14.0f));
        words.setIndents(12, 10);
        words.setTextToShowWhenEmpty(tx("Écris sur ta vidéo"), muted);
        words.setInputRestrictions(90);
        words.setColour(juce::TextEditor::backgroundColourId, juce::Colours::white.withAlpha(0.05f));
        words.setColour(juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
        words.setColour(juce::TextEditor::focusedOutlineColourId, cyan);
        words.onTextChange = [this] { dress(); };
        words.onReturnKey = [this] { grabKeyboardFocus(); };
        coloured.detail = filter ? tx("Celui que tu as en ce moment") : tx("Ton filtre est au neutre en ce moment");
        coloured.setEnabled(filter != nullptr);
        coloured.setAlpha(filter ? 1.0f : 0.5f);
        coloured.onClick = [this] { player.setFilter(coloured.getToggleState() ? filter : nullptr); if (!player.isPlaying()) player.show(line.head); };
        for (auto* c : std::initializer_list<juce::Component*> { &back, &heading, &view, &line, &playing, &times, &help, &format, &slow, &wordsTitle, &words, &place, &coloured, &make }) addAndMakeVisible(c);
        format.set(0); slow.set(0); place.set(0);

        player.onPicture = [this](const juce::Image& i) { view.picture = i; view.repaint(); };
        player.onEnd = [this] { line.head = line.cut.start; stopped(); };
        player.onReady = [this](bool ok)
        {
            if (!ok) { times.setText(tx("Windows n'arrive pas à lire ce clip."), juce::dontSendNotification); return; }
            view.video = player.size();
            line.length = juce::jmax(0.1, player.length());
            line.cut.start = 0;
            line.cut.end = line.length;
            line.wave = vv::peaks(player.sound(), 160);
            make.setEnabled(true);
            player.show(0);
            line.repaint();
            told();
        };
        setWantsKeyboardFocus(true);
    }

    bool keyPressed(const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::spaceKey) { toggle(); return true; }
        if (k == juce::KeyPress::escapeKey) { back.onClick(); return true; }
        return false;
    }

    vv::Edit result() const
    {
        vv::Edit e;
        e.cut = line.cut;
        e.shape = view.shape;
        e.filter = coloured.getToggleState() ? filter : nullptr;
        e.caption = view.caption;
        e.captionAt = view.captionAt;
        return e;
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
        auto top = r.removeFromTop(40);
        back.setBounds(top.removeFromLeft(110).expanded(3, 0));
        top.removeFromLeft(14);
        heading.setBounds(top);
        r.removeFromTop(14);
        right = r.removeFromRight(juce::jmin(330, r.getWidth() * 2 / 5));
        r.removeFromRight(16);
        left = r;
        auto l = left.reduced(18, 16);
        help.setBounds(l.removeFromBottom(20));
        line.setBounds(l.removeFromBottom(74));
        l.removeFromBottom(6);
        auto bar = l.removeFromBottom(40);
        playing.setBounds(bar.removeFromLeft(120).expanded(3, 0));
        times.setBounds(bar);
        l.removeFromBottom(10);
        view.setBounds(l);
        auto q = right.reduced(20, 16);
        make.setBounds(q.removeFromBottom(46).expanded(3, 0));
        format.setBounds(q.removeFromTop(36));
        q.removeFromTop(8);
        slow.setBounds(q.removeFromTop(36));
        q.removeFromTop(14);
        wordsTitle.setBounds(q.removeFromTop(24));
        words.setBounds(q.removeFromTop(40));
        q.removeFromTop(8);
        place.setBounds(q.removeFromTop(36));
        q.removeFromTop(18);
        coloured.setBounds(q.removeFromTop(36));
    }

    const juce::File file;
    std::function<void()> onClose;
    std::function<void(const vv::Edit&)> onMake;

private:
    void toggle()
    {
        if (!make.isEnabled()) return;
        if (player.isPlaying()) { player.stop(); stopped(); return; }
        const auto& c = line.cut;
        if (line.head >= c.end - 0.05 || line.head < c.start) line.head = c.start;
        player.play(c.made(line.head), c);
        playing.setButtonText("Pause");
        startTimerHz(30);
    }
    void stopped()
    {
        stopTimer();
        playing.setButtonText(tx("Lire"));
        told();
        line.repaint();
    }
    void timerCallback() override
    {
        if (!player.isPlaying()) { stopped(); return; }
        line.head = line.cut.source(juce::jmin(player.position(), line.cut.length()));
        line.repaint();
        told();
    }
    void told()
    {
        if (!player.isPlaying() && isTimerRunning()) { stopTimer(); playing.setButtonText(tx("Lire")); }
        const auto& c = line.cut;
        times.setText(clock(juce::jlimit(0.0, c.length(), c.made(line.head))) + "  /  " + clock(c.length()), juce::dontSendNotification);
    }
    void dress()
    {
        view.caption = captionImage(words.getText(), vv::editSize(view.shape, view.video.x, view.video.y));
        view.repaint();
    }
    // The slowed part starts on the loudest second: that is usually where it happens
    void slowDown(int i)
    {
        auto& c = line.cut;
        if (c.speed == 1 && i > 0)
        {
            size_t top = 0;
            double t = line.head;
            for (size_t k = 0; k < line.wave.size(); ++k)
                if (const double m = line.length * ((double) k + 0.5) / (double) line.wave.size(); m > c.start && m < c.end && line.wave[k] > line.wave[top]) { top = k; t = m; }
            c.slowFrom = juce::jlimit(c.start, juce::jmax(c.start, c.end - 2), t - 1);
            c.slowTo = juce::jmin(c.end, c.slowFrom + 2);
        }
        c.speed = i == 0 ? 1 : i == 1 ? 0.5 : 0.25;
        slow.set(i);
        help.setText(i == 0 ? tx("Tire les poignées blanches pour couper le début et la fin.") : tx("La bande de couleur est au ralenti : tire ses bords pour la déplacer."), juce::dontSendNotification);
        player.show(line.head);
        line.repaint();
        told();
    }

    Filter filter;
    vv::ClipPlayer player;
    Pill back { tx("Retour") }, playing { tx("Lire") }, make { tx("Créer la vidéo"), Pill::Look::grad };
    juce::Label heading, times, help, wordsTitle;
    EditView view;
    Timeline line;
    Choice format { "Format", { tx("Écran"), "TikTok", "Zoom" }, [this](int i) { view.shape = i; format.set(i); dress(); } };
    Choice slow { tx("Ralenti"), { tx("Non"), tx("× 0,5"), tx("× 0,25") }, [this](int i) { slowDown(i); } };
    Choice place { tx("Place"), { tx("Haut"), tx("Milieu"), tx("Bas") }, [this](int i) { view.captionAt = i == 0 ? 0.15f : i == 1 ? 0.5f : 0.82f; place.set(i); view.repaint(); } };
    juce::TextEditor words;
    Switch coloured { tx("Avec le filtre VX Optic") };
    juce::Rectangle<int> left, right;
};
}
