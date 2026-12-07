#include "MainComponent.h"
#include <functional>
#include <initializer_list>
#include <memory>

namespace ui
{

inline juce::String db1(double v) { return juce::String(v, 1) + " dB"; }

inline void momentary(Pill& p) { p.setClickingTogglesState(false); }

// Rotary knob with name and value underneath, bound to one atomic in the DSP
struct Knob : juce::Component
{
    Knob(const juce::String& label, double lo, double hi, double step, double dflt,
         std::function<juce::String(double)> f, int dialSize = 66)
        : fmt(std::move(f)), dial(dialSize)
    {
        slider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        slider.setRotaryParameters(juce::degreesToRadians(-135.0f), juce::degreesToRadians(135.0f), true);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider.setRange(lo, hi, step);
        slider.setDoubleClickReturnValue(true, dflt);
        slider.setMouseDragSensitivity(160);
        slider.setLookAndFeel(&theme());
        slider.setValue(dflt, juce::dontSendNotification);
        slider.onValueChange = [this]
        {
            const double v = slider.getValue();
            if (target) target->store((float) v);
            value.setText(fmt(v), juce::dontSendNotification);
            if (onChange) onChange(v);
        };
        styleLabel(name, dial > 80 ? 14.0f : 12.0f, muted, false, juce::Justification::centred);
        styleLabel(value, dial > 80 ? 17.0f : 13.0f, text, dial > 80, juce::Justification::centred);
        name.setText(label, juce::dontSendNotification);
        value.setText(fmt(dflt), juce::dontSendNotification);
        name.setInterceptsMouseClicks(false, false);
        value.setInterceptsMouseClicks(false, false);
        addAndMakeVisible(slider);
        addAndMakeVisible(name);
        addAndMakeVisible(value);
    }

    void bind(std::atomic<float>* t)
    {
        target = t;
        slider.setValue(t->load(), juce::dontSendNotification);
        value.setText(fmt(slider.getValue()), juce::dontSendNotification);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        slider.setBounds(r.removeFromTop(dial).withSizeKeepingCentre(dial, dial));
        name.setBounds(r.removeFromTop(18));
        value.setBounds(r.removeFromTop(22));
    }

    juce::Slider slider;
    juce::Label name, value;
    std::function<juce::String(double)> fmt;
    std::function<void(double)> onChange;
    std::atomic<float>* target = nullptr;
    int dial;
};

inline void styleSlider(juce::Slider& s, juce::Slider::SliderStyle style, double lo, double hi, double step,
                        double value, double dflt, juce::Colour accent)
{
    s.setSliderStyle(style);
    s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    s.setRange(lo, hi, step);
    s.setDoubleClickReturnValue(true, dflt);
    s.setColour(juce::Slider::trackColourId, accent);
    s.setLookAndFeel(&theme());
    s.setValue(value, juce::dontSendNotification);
}

// Meter next to a vertical fader, 50 px wide in total (same as the .fader block of the Python page)
struct Fader : juce::Component
{
    Fader(double lo, double hi, double value)
    {
        styleSlider(slider, juce::Slider::LinearVertical, lo, hi, 0.5, value, 0.0, magenta);
        addAndMakeVisible(meter);
        addAndMakeVisible(slider);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        meter.setBounds(r.removeFromLeft(10));
        r.removeFromLeft(12);
        slider.setBounds(r);
    }

    juce::Slider slider;
    Meter meter;
};

// Card base: paints the gradient-rim glass, children are laid out by each subclass
struct Card : juce::Component
{
    void paint(juce::Graphics& g) override { paintCard(g, getLocalBounds().toFloat().reduced(0.5f)); }
};

// ---------------------------------------------------------------- Mixeur

struct StripView : Card
{
    StripView(vx::Strip& s, int index)
        : strip(s), fader(-60.0, 12.0, s.gainDb.load()), muteBtn("Muet", Pill::Look::hot)
    {
        styleLabel(name, 14.0f, text, true, juce::Justification::centred);
        name.setText(tx("Entrée ") + juce::String(index + 1), juce::dontSendNotification);
        styleLabel(db, 14.0f, text, false, juce::Justification::centred);
        db.setText(db1(s.gainDb.load()), juce::dontSendNotification);
        styleLabel(panLabel, 11.0f, muted, false, juce::Justification::centred);
        panLabel.setText("Panoramique", juce::dontSendNotification);

        fader.slider.onValueChange = [this]
        {
            const float g = (float) fader.slider.getValue();
            strip.gainDb.store(g);
            db.setText(db1(g), juce::dontSendNotification);
        };
        styleSlider(pan, juce::Slider::LinearHorizontal, -1.0, 1.0, 0.05, s.pan.load(), 0.0, cyan);
        pan.onValueChange = [this] { strip.pan.store((float) pan.getValue()); };
        muteBtn.setToggleState(s.mute.load(), juce::dontSendNotification);
        muteBtn.onClick = [this] { strip.mute.store(muteBtn.getToggleState()); };
        muteBtn.setTooltip("Raccourci : M (canal 1)");

        for (auto* c : std::initializer_list<juce::Component*> { &name, &fader, &db, &panLabel, &pan, &muteBtn })
            addAndMakeVisible(c);
    }

    void refresh()
    {
        fader.meter.setPeak(strip.peak.exchange(0.0f));
        const bool m = strip.mute.load();
        if (muteBtn.getToggleState() != m) muteBtn.setToggleState(m, juce::dontSendNotification);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(14, 18);
        name.setBounds(r.removeFromTop(20));
        r.removeFromTop(14);
        const int fh = juce::jlimit(160, 360, r.getHeight() - 150);
        fader.setBounds(r.removeFromTop(fh).withSizeKeepingCentre(50, fh));
        r.removeFromTop(12);
        db.setBounds(r.removeFromTop(18));
        r.removeFromTop(10);
        panLabel.setBounds(r.removeFromTop(14));
        pan.setBounds(r.removeFromTop(22));
        r.removeFromTop(10);
        muteBtn.setBounds(r.removeFromTop(36));
    }

    vx::Strip& strip;
    juce::Label name, db, panLabel;
    Fader fader;
    juce::Slider pan;
    Pill muteBtn;
};

struct MasterView : Card
{
    explicit MasterView(vx::Mixer& m)
        : mixer(m), fader(-60.0, 6.0, m.masterDb.load()), limiter("Limiteur", Pill::Look::grad)
    {
        styleLabel(name, 14.0f, text, true, juce::Justification::centred);
        name.setText("Master", juce::dontSendNotification);
        styleLabel(db, 14.0f, text, false, juce::Justification::centred);
        db.setText(db1(m.masterDb.load()), juce::dontSendNotification);
        styleLabel(clipLabel, 11.0f, muted, true, juce::Justification::centred);
        clipLabel.setText("CLIP", juce::dontSendNotification);
        styleLabel(ceilLabel, 12.0f, muted, false, juce::Justification::centred);
        ceilLabel.setText("Plafond " + db1(m.ceiling.load()), juce::dontSendNotification);

        fader.slider.onValueChange = [this]
        {
            const float g = (float) fader.slider.getValue();
            mixer.masterDb.store(g);
            db.setText(db1(g), juce::dontSendNotification);
        };
        limiter.setToggleState(m.limiterOn.load(), juce::dontSendNotification);
        limiter.onClick = [this] { mixer.limiterOn.store(limiter.getToggleState()); };
        styleSlider(ceil, juce::Slider::LinearHorizontal, -12.0, 0.0, 0.5, m.ceiling.load(), -1.0, cyan);
        ceil.onValueChange = [this]
        {
            const float c = (float) ceil.getValue();
            mixer.ceiling.store(c);
            ceilLabel.setText("Plafond " + db1(c), juce::dontSendNotification);
        };

        for (auto* c : std::initializer_list<juce::Component*> { &name, &fader, &db, &clipLabel, &limiter, &ceilLabel, &ceil })
            addAndMakeVisible(c);
    }

    // The clip label stays lit for about one second after a clip
    void refresh()
    {
        const float pk = mixer.masterPeak.exchange(0.0f);
        fader.meter.setPeak(pk);
        const int before = clipTicks;
        clipTicks = pk >= 0.98f ? 30 : juce::jmax(0, clipTicks - 1);
        if ((before > 0) != (clipTicks > 0))
            clipLabel.setColour(juce::Label::textColourId, clipTicks > 0 ? hot : muted);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(14, 18);
        name.setBounds(r.removeFromTop(20));
        r.removeFromTop(14);
        const int fh = juce::jlimit(160, 360, r.getHeight() - 170);
        fader.setBounds(r.removeFromTop(fh).withSizeKeepingCentre(50, fh));
        r.removeFromTop(12);
        db.setBounds(r.removeFromTop(18));
        r.removeFromTop(8);
        clipLabel.setBounds(r.removeFromTop(16));
        r.removeFromTop(8);
        limiter.setBounds(r.removeFromTop(36));
        r.removeFromTop(8);
        ceilLabel.setBounds(r.removeFromTop(16));
        ceil.setBounds(r.removeFromTop(22));
    }

    vx::Mixer& mixer;
    juce::Label name, db, clipLabel, ceilLabel;
    Fader fader;
    Pill limiter;
    juce::Slider ceil;
    int clipTicks = 0;
};

// Device pickers: microphone, output Discord listens to, headphones
struct Toolbar : Card
{
    Toolbar() : autostart(tx("Au démarrage"), Pill::Look::grad),
                link(tx("Télécharger VB-CABLE"), juce::URL("https://vb-audio.com/Cable/"))
    {
        const char* caps[] { "Micro", "Vers Discord (sortie)", "Casque (s'écouter)" };
        juce::ComboBox* boxes[] { &mic, &out, &mon };
        juce::Label* labels[] { &micCap, &outCap, &monCap };
        for (int i = 0; i < 3; ++i)
        {
            styleLabel(*labels[i], 11.0f, muted, true);
            labels[i]->setText(tx(caps[i]).toUpperCase(), juce::dontSendNotification);
            boxes[i]->setLookAndFeel(&theme());
            boxes[i]->onChange = [this] { if (!silent && onDevicesChanged) onDevicesChanged(); };
            addAndMakeVisible(*labels[i]);
            addAndMakeVisible(*boxes[i]);
        }
        styleLabel(hint, 13.0f, muted);
        link.setFont(font(13.0f, true), false, juce::Justification::centredRight);
        link.setColour(juce::HyperlinkButton::textColourId, cyan);
        autostart.setTooltip(tx("Lancer Visxeur Audio (réduit) quand Windows démarre"));
        addAndMakeVisible(hint);
        addAndMakeVisible(link);
        addAndMakeVisible(autostart);
    }

    static void fill(juce::ComboBox& box, const juce::StringArray& names, const juce::String& current)
    {
        box.clear(juce::dontSendNotification);
        box.addItemList(names, 1);
        const int i = names.indexOf(current);
        if (i >= 0) box.setSelectedItemIndex(i, juce::dontSendNotification);
    }

    void setLists(const juce::StringArray& ins, const juce::StringArray& outs,
                  const juce::String& curIn, const juce::String& curOut, const juce::String& curMon)
    {
        silent = true;
        fill(mic, ins, curIn);
        fill(out, outs, curOut);
        fill(mon, outs, curMon);
        silent = false;
        const bool cable = curOut.containsIgnoreCase("CABLE");
        hint.setText(cable ? tx("Sur Discord : Paramètres › Voix et vidéo › Micro = « CABLE Output (VB-Audio Virtual Cable) »")
                           : tx("Pour que Discord t'entende : installe VB-CABLE, relance, puis choisis « CABLE Input » ci-dessus."),
                     juce::dontSendNotification);
        hint.setColour(juce::Label::textColourId, cable ? muted : juce::Colour(0xffffb545));
        link.setVisible(!cable);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(18, 12);
        auto top = r.removeFromTop(48);
        autostart.setBounds(top.removeFromRight(150).withSizeKeepingCentre(150, 36).translated(0, 8));
        top.removeFromRight(16);
        const int gw = (top.getWidth() - 24) / 3;
        juce::ComboBox* boxes[] { &mic, &out, &mon };
        juce::Label* labels[] { &micCap, &outCap, &monCap };
        for (int i = 0; i < 3; ++i)
        {
            auto g = top.removeFromLeft(gw);
            labels[i]->setBounds(g.removeFromTop(16));
            boxes[i]->setBounds(g.removeFromTop(30));
            top.removeFromLeft(12);
        }
        r.removeFromTop(8);
        auto h = r.removeFromTop(20);
        if (link.isVisible()) link.setBounds(h.removeFromRight(180));
        hint.setBounds(h);
    }

    juce::Label micCap, outCap, monCap, hint;
    juce::ComboBox mic, out, mon;
    Pill autostart;
    juce::HyperlinkButton link;
    std::function<void()> onDevicesChanged;
    bool silent = false;
};

struct MixPage : juce::Component
{
    explicit MixPage(vx::Mixer& m) : master(m)
    {
        addAndMakeVisible(toolbar);
        for (int i = 0; i < vx::kStrips; ++i)
        {
            strips[i] = std::make_unique<StripView>(m.strips[i], i);
            addAndMakeVisible(*strips[i]);
        }
        addAndMakeVisible(master);
    }

    void refresh()
    {
        for (auto& s : strips) s->refresh();
        master.refresh();
    }

    void resized() override
    {
        auto r = getLocalBounds();
        toolbar.setBounds(r.removeFromTop(100));
        r.removeFromTop(16);
        master.setBounds(r.removeFromRight(170));
        r.removeFromRight(16);
        for (auto& s : strips)
        {
            s->setBounds(r.removeFromLeft(160));
            r.removeFromLeft(14);
        }
    }

    Toolbar toolbar;
    std::unique_ptr<StripView> strips[vx::kStrips];
    MasterView master;
};

// ---------------------------------------------------------------- Effets

// Six-band EQ response from the same RBJ biquads as the DSP. Each band has a node you can drag up and down.
struct EqCurve : juce::Component
{
    vx::Strip* strip = nullptr;
    std::function<void(int, double)> onBand;
    int dragBand = -1;

    float yOf(double d) const { return (float) juce::jlimit(0.0, (double) getHeight(), (90.0 - d / 18.0 * 80.0) * getHeight() / 180.0); }
    float xOf(double hz) const { return (float) (getWidth() * std::log10(hz / 20.0) / 3.0); }
    double dbAt(float y) const { return juce::jlimit(-12.0, 12.0, std::round((90.0 - y * 180.0 / getHeight()) * 18.0 / 80.0 * 2.0) / 2.0); }
    double gain(int b) const { return strip ? strip->eq[(size_t) b].load() : 0.0; }

    int nearest(float x) const
    {
        int best = 0;
        for (int b = 1; b < vx::kBands; ++b)
            if (std::abs(xOf(vx::kBandDefs[b].hz) - x) < std::abs(xOf(vx::kBandDefs[best].hz) - x)) best = b;
        return best;
    }

    void mouseDown(const juce::MouseEvent& e) override { dragBand = nearest((float) e.x); mouseDrag(e); }
    void mouseDrag(const juce::MouseEvent& e) override { if (dragBand >= 0 && onBand) onBand(dragBand, dbAt((float) e.y)); }
    void mouseUp(const juce::MouseEvent&) override { dragBand = -1; repaint(); }
    void mouseDoubleClick(const juce::MouseEvent& e) override { if (onBand) onBand(nearest((float) e.x), 0.0); }

    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        const float W = r.getWidth(), H = r.getHeight();
        g.setColour(juce::Colours::black.withAlpha(0.6f));
        g.fillRoundedRectangle(r, 16.0f);
        g.setColour(juce::Colours::white.withAlpha(0.06f));
        g.drawRoundedRectangle(r.reduced(0.5f), 16.0f, 1.0f);

        g.setColour(juce::Colours::white.withAlpha(0.06f));
        for (double d : { -12.0, -6.0, 6.0, 12.0 }) g.drawLine(0.0f, yOf(d), W, yOf(d));
        for (double hz : { 100.0, 1000.0, 10000.0 }) g.drawLine(xOf(hz), 0.0f, xOf(hz), H);
        g.setColour(juce::Colours::white.withAlpha(0.18f));
        const float dash[] { 4.0f, 4.0f };
        g.drawDashedLine(juce::Line<float>(0.0f, yOf(0.0), W, yOf(0.0)), dash, 2, 1.0f);
        g.setColour(muted.withAlpha(0.6f));
        g.setFont(font(11.0f));
        g.drawText("100", juce::Rectangle<float>(xOf(100.0) + 4.0f, H - 18.0f, 40.0f, 14.0f), juce::Justification::left);
        g.drawText("1k", juce::Rectangle<float>(xOf(1000.0) + 4.0f, H - 18.0f, 40.0f, 14.0f), juce::Justification::left);
        g.drawText("10k", juce::Rectangle<float>(xOf(10000.0) + 4.0f, H - 18.0f, 40.0f, 14.0f), juce::Justification::left);

        vx::Biquad bq[vx::kBands];
        for (int b = 0; b < vx::kBands; ++b) bq[b].set(vx::kBandDefs[b].kind, vx::kBandDefs[b].hz, gain(b), 48000.0);

        juce::Path line;
        for (int x = 0; x <= 600; x += 4)
        {
            const double hz = 20.0 * std::pow(1000.0, x / 600.0);
            double db = 0.0;
            for (auto& b : bq) db += b.magnitudeDb(hz, 48000.0);
            const float px = (float) x / 600.0f * W, py = yOf(db);
            if (x == 0) line.startNewSubPath(px, py);
            else line.lineTo(px, py);
        }
        juce::Path area(line);
        area.lineTo(W, yOf(0.0));
        area.lineTo(0.0f, yOf(0.0));
        area.closeSubPath();

        g.setGradientFill(juce::ColourGradient(cyan.withAlpha(0.16f), 0.0f, 0.0f, magenta.withAlpha(0.16f), W, 0.0f, false));
        g.fillPath(area);
        juce::Path stroke;
        juce::PathStrokeType(2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath(stroke, line);
        glow(g, stroke, magenta.withAlpha(0.5f), 8);
        g.setGradientFill(juce::ColourGradient(cyan, 0.0f, 0.0f, magenta, W, 0.0f, false));
        g.fillPath(stroke);

        for (int b = 0; b < vx::kBands; ++b)
        {
            const float x = xOf(vx::kBandDefs[b].hz), y = yOf(gain(b)), rad = b == dragBand ? 7.0f : 5.5f;
            g.setColour(b == dragBand ? magenta : text);
            g.fillEllipse(x - rad, y - rad, rad * 2.0f, rad * 2.0f);
            g.setColour(juce::Colours::black.withAlpha(0.6f));
            g.drawEllipse(x - rad, y - rad, rad * 2.0f, rad * 2.0f, 1.5f);
        }
    }
};

struct EqCard : Card
{
    EqCard()
    {
        styleLabel(title, 13.0f, text, true);
        title.setText(tx("ÉGALISEUR"), juce::dontSendNotification);
        styleLabel(tip, 12.0f, muted, false, juce::Justification::centredRight);
        tip.setText(tx("Glisse les points de la courbe · double-clic = 0 dB"), juce::dontSendNotification);
        addAndMakeVisible(title);
        addAndMakeVisible(tip);
        addAndMakeVisible(curve);
        curve.onBand = [this](int b, double db) { bands[b].setValue(db, juce::sendNotificationSync); };

        const char* hz[] { "80", "250", "800", "2.5k", "6k", "12k" };
        for (int b = 0; b < vx::kBands; ++b)
        {
            styleSlider(bands[b], juce::Slider::LinearVertical, -12.0, 12.0, 0.5, 0.0, 0.0, cyan);
            bands[b].onValueChange = [this, b]
            {
                const float v = (float) bands[b].getValue();
                if (bandTarget[b]) bandTarget[b]->store(v);
                bandDb[b].setText(db1(v), juce::dontSendNotification);
                curve.repaint();
            };
            styleLabel(bandDb[b], 12.0f, text, false, juce::Justification::centred);
            styleLabel(bandHz[b], 12.0f, muted, false, juce::Justification::centred);
            bandDb[b].setText(db1(0.0), juce::dontSendNotification);
            bandHz[b].setText(hz[b], juce::dontSendNotification);
            addAndMakeVisible(bands[b]);
            addAndMakeVisible(bandDb[b]);
            addAndMakeVisible(bandHz[b]);
        }
    }

    void bind(vx::Strip* s)
    {
        curve.strip = s;
        for (int b = 0; b < vx::kBands; ++b)
        {
            bandTarget[b] = s ? &s->eq[(size_t) b] : nullptr;
            const float v = s ? s->eq[(size_t) b].load() : 0.0f;
            bands[b].setValue(v, juce::dontSendNotification);
            bandDb[b].setText(db1(v), juce::dontSendNotification);
        }
        curve.repaint();
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(20);
        auto head = r.removeFromTop(28);
        tip.setBounds(head.removeFromRight(320));
        title.setBounds(head);
        r.removeFromTop(14);
        curve.setBounds(r.removeFromTop(juce::jlimit(160, 260, r.getHeight() / 2)));
        r.removeFromTop(14);
        const int cw = r.getWidth() / vx::kBands;
        const int sh = juce::jmax(90, r.getHeight() - 40);
        for (int b = 0; b < vx::kBands; ++b)
        {
            const int x = r.getX() + b * cw;
            bandDb[b].setBounds(x, r.getY(), cw, 16);
            bands[b].setBounds(x + (cw - 26) / 2, r.getY() + 20, 26, sh);
            bandHz[b].setBounds(x, r.getY() + 22 + sh, cw, 16);
        }
    }

    juce::Label title, tip;
    EqCurve curve;
    juce::Slider bands[vx::kBands];
    juce::Label bandDb[vx::kBands], bandHz[vx::kBands];
    std::atomic<float>* bandTarget[vx::kBands] {};
};

// Header with a title and an Off/On pill, used by the effect cards and the voice card
struct PowerHead
{
    juce::Label title;
    Pill power { "Off", Pill::Look::grad };
    std::atomic<bool>* flag = nullptr;
    std::function<void(bool)> onToggle;

    void init(juce::Component& owner, const juce::String& t)
    {
        styleLabel(title, 13.0f, text, true);
        title.setText(t.toUpperCase(), juce::dontSendNotification);
        power.onClick = [this]
        {
            const bool on = power.getToggleState();
            if (flag) flag->store(on);
            power.setButtonText(on ? "On" : "Off");
            if (onToggle) onToggle(on);
        };
        owner.addAndMakeVisible(title);
        owner.addAndMakeVisible(power);
    }

    void bind(std::atomic<bool>& f)
    {
        flag = &f;
        set(f.load());
    }

    void set(bool on)
    {
        power.setToggleState(on, juce::dontSendNotification);
        power.setButtonText(on ? "On" : "Off");
    }

    void layout(juce::Rectangle<int> head)
    {
        power.setBounds(head.removeFromRight(76).withSizeKeepingCentre(76, 34));
        title.setBounds(head);
    }
};

// Gate and compressor cards: power pill, then knobs bound to the channel's atomics
struct ModCard : Card
{
    explicit ModCard(const juce::String& t) { head.init(*this, t); }

    void addKnob(std::unique_ptr<Knob> k)
    {
        addAndMakeVisible(*k);
        knobs.push_back(std::move(k));
    }

    void bind(std::atomic<bool>& f, std::initializer_list<std::atomic<float>*> targets)
    {
        head.bind(f);
        size_t i = 0;
        for (auto* t : targets) knobs[i++]->bind(t);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(20);
        head.layout(r.removeFromTop(34));
        const int cw = r.getWidth() / juce::jmax(1, (int) knobs.size());
        const int y = r.getY() + juce::jmax(0, (r.getHeight() - 110) / 2);
        for (size_t i = 0; i < knobs.size(); ++i)
            knobs[i]->setBounds(r.getX() + (int) i * cw + (cw - 90) / 2, y, 90, 110);
    }

    PowerHead head;
    std::vector<std::unique_ptr<Knob>> knobs;
};

// Two "Entrée" chips; the page binds its controls to the chosen channel
struct ChannelPicker
{
    std::unique_ptr<Pill> chips[vx::kStrips];
    std::function<void(int)> onPick;

    void init(juce::Component& owner)
    {
        for (int c = 0; c < vx::kStrips; ++c)
        {
            chips[c] = std::make_unique<Pill>(tx("Entrée ") + juce::String(c + 1), Pill::Look::chan);
            chips[c]->onClick = [this, c] { pick(c); };
            owner.addAndMakeVisible(*chips[c]);
        }
    }

    void pick(int c)
    {
        for (int i = 0; i < vx::kStrips; ++i) chips[i]->setToggleState(i == c, juce::dontSendNotification);
        if (onPick) onPick(c);
    }

    void layout(juce::Rectangle<int> row)
    {
        for (auto& chip : chips)
        {
            chip->setBounds(row.removeFromLeft(116));
            row.removeFromLeft(8);
        }
    }
};

struct FxPage : juce::Component
{
    explicit FxPage(vx::Mixer& m) : mixer(m), gate("Porte"), comp("Compresseur")
    {
        const auto fdb = [](double v) { return db1(v); };
        const auto fms = [](double v) { return juce::String((int) std::round(v)) + " ms"; };
        const auto fratio = [](double v) { return juce::String(v, 1) + ":1"; };
        gate.addKnob(std::make_unique<Knob>("Seuil", -80.0, -10.0, 1.0, -45.0, fdb));
        gate.addKnob(std::make_unique<Knob>(tx("Relâche"), 20.0, 500.0, 5.0, 120.0, fms));
        comp.addKnob(std::make_unique<Knob>("Seuil", -40.0, 0.0, 0.5, -20.0, fdb));
        comp.addKnob(std::make_unique<Knob>("Ratio", 1.0, 20.0, 0.5, 3.0, fratio));
        comp.addKnob(std::make_unique<Knob>("Make-up", 0.0, 24.0, 0.5, 0.0, fdb));

        picker.init(*this);
        picker.onPick = [this](int c)
        {
            auto& s = mixer.strips[c];
            channel = c;
            eq.bind(&s);
            gate.bind(s.gateOn, { &s.gateThr, &s.gateRel });
            comp.bind(s.compOn, { &s.compThr, &s.compRatio, &s.compMakeup });
        };
        addAndMakeVisible(eq);
        addAndMakeVisible(gate);
        addAndMakeVisible(comp);
        picker.pick(0);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        picker.layout(r.removeFromTop(36));
        r.removeFromTop(16);
        const int leftW = (r.getWidth() - 16) * 17 / 27;
        eq.setBounds(r.removeFromLeft(leftW));
        r.removeFromLeft(16);
        gate.setBounds(r.removeFromTop(r.getHeight() / 2 - 8));
        r.removeFromTop(16);
        comp.setBounds(r);
    }

    vx::Mixer& mixer;
    ChannelPicker picker;
    EqCard eq;
    ModCard gate, comp;
    int channel = 0;
};

// ---------------------------------------------------------------- Soundboard

struct Pad : juce::Component
{
    Pad(int i, const vx::Clip& c) : index(i), del(tx("×"))
    {
        name = c.name;
        meta = juce::String(c.seconds(), 1) + " s" + (i < 9 ? tx(" · touche ") + juce::String(i + 1) : juce::String());
        momentary(del);
        del.setTooltip("Supprimer ce son");
        del.onClick = [this] { if (onDelete) onDelete(); };
        addAndMakeVisible(del);
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }

    void paint(juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced(6.0f);
        juce::Path shape;
        shape.addRoundedRectangle(r, 22.0f);
        if (playing) glow(g, shape, magenta.withAlpha(0.55f), 18);
        const auto tint = juce::Colour::fromHSV(std::fmod(0.86f + 0.13f * (float) index, 1.0f), 0.75f, 1.0f, 1.0f);
        g.setGradientFill(juce::ColourGradient(tint.withAlpha(playing ? 0.32f : over ? 0.22f : 0.14f), r.getX(), r.getY(),
                                               juce::Colour(0xe0060609), r.getRight(), r.getBottom(), false));
        g.fillPath(shape);
        if (playing) g.setGradientFill(gradientH(r));
        else g.setColour(juce::Colours::white.withAlpha(over ? 0.18f : 0.08f));
        g.strokePath(shape, juce::PathStrokeType(playing ? 2.0f : 1.0f));
        g.setColour(text);
        g.setFont(font(15.0f, true));
        g.drawText(name, r.reduced(14.0f).withTrimmedRight(26.0f).removeFromTop(22.0f), juce::Justification::centredLeft, true);
        g.setColour(muted);
        g.setFont(font(12.0f));
        g.drawText(playing ? tx("● lecture") : meta, r.reduced(14.0f).removeFromBottom(18.0f), juce::Justification::centredLeft, true);
    }

    void resized() override { del.setBounds(getWidth() - 40, 12, 28, 28); }
    void mouseEnter(const juce::MouseEvent&) override { over = true; repaint(); }
    void mouseExit(const juce::MouseEvent&) override { over = false; repaint(); }
    void mouseUp(const juce::MouseEvent& e) override { if (e.mouseWasClicked() && onPlay) onPlay(); }

    int index;
    juce::String name, meta;
    Pill del;
    bool playing = false, over = false;
    std::function<void()> onPlay, onDelete;
};

struct BoardPage : juce::Component, juce::FileDragAndDropTarget
{
    BoardPage(vx::Soundboard& b, std::function<double()> rateFn)
        : board(b), rate(std::move(rateFn)), importBtn("Importer"), testBtn("Test micro 5 s"), stopBtn(tx("Tout arrêter"))
    {
        for (auto* p : { &importBtn, &testBtn, &stopBtn }) momentary(*p);
        importBtn.onClick = [this] { choose(); };
        testBtn.onClick = [this] { if (board.testStatus() == 0) board.startTest(rate()); };
        testBtn.setTooltip(tx("Enregistre 5 s puis te les fait réécouter dans le casque"));
        stopBtn.onClick = [this] { board.stopAll(); };
        stopBtn.setTooltip("Raccourci : Espace");

        styleLabel(volLabel, 13.0f, muted);
        volLabel.setText("Volume", juce::dontSendNotification);
        styleSlider(vol, juce::Slider::LinearHorizontal, -60.0, 6.0, 0.5, board.gainDb.load(), 0.0, magenta);
        styleLabel(volVal, 13.0f, text);
        volVal.setText(db1(board.gainDb.load()), juce::dontSendNotification);
        vol.onValueChange = [this]
        {
            board.gainDb.store((float) vol.getValue());
            volVal.setText(db1(vol.getValue()), juce::dontSendNotification);
        };
        styleLabel(msg, 13.0f, muted, false, juce::Justification::centredRight);
        styleLabel(empty, 14.0f, muted);
        empty.setText(tx("Aucun son importé. Glisse un MP3, un WAV ou une vidéo ici."), juce::dontSendNotification);

        view.setViewedComponent(&grid, false);
        view.setScrollBarsShown(true, false);
        view.setScrollBarThickness(8);
        for (auto* c : std::initializer_list<juce::Component*> { &importBtn, &testBtn, &stopBtn, &volLabel, &vol, &volVal, &msg, &view, &empty })
            addAndMakeVisible(c);
        rebuild();
    }

    void choose()
    {
        chooser = std::make_unique<juce::FileChooser>(tx("Ajouter des sons"), juce::File(),
                                                      "*.mp3;*.wav;*.flac;*.ogg;*.aiff;*.aif;*.mp4;*.m4a;*.mov;*.mkv;*.webm;*.aac");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                                 | juce::FileBrowserComponent::canSelectMultipleItems,
                             [this](const juce::FileChooser& fc)
                             {
                                 juce::StringArray paths;
                                 for (auto& f : fc.getResults()) paths.add(f.getFullPathName());
                                 importFiles(paths);
                             });
    }

    // shortcut: import (and ffmpeg for video) runs on the UI thread, a long video freezes the window a few seconds
    void importFiles(const juce::StringArray& paths)
    {
        int ok = 0;
        juce::String err;
        for (auto& p : paths)
            if (board.import(juce::File(p), err)) ++ok;
        msg.setColour(juce::Label::textColourId, err.isEmpty() ? muted : hot);
        msg.setText(err.isNotEmpty() ? err : juce::String(ok) + (ok > 1 ? tx(" sons importés") : tx(" son importé")),
                    juce::dontSendNotification);
        rebuild();
    }

    bool isInterestedInFileDrag(const juce::StringArray&) override { return true; }
    void fileDragEnter(const juce::StringArray&, int, int) override { dragOver = true; repaint(); }
    void fileDragExit(const juce::StringArray&) override { dragOver = false; repaint(); }
    void filesDropped(const juce::StringArray& files, int, int) override
    {
        dragOver = false;
        repaint();
        importFiles(files);
    }

    void rebuild()
    {
        pads.clear();
        for (int i = 0; i < board.size(); ++i)
        {
            auto p = std::make_unique<Pad>(i, board.clip(i));
            p->onPlay = [this, i] { board.toggle(i); };
            juce::Component::SafePointer<BoardPage> self(this);
            p->onDelete = [this, i, self]
            {
                board.remove(i);
                // Rebuild after this click handler returns: it belongs to the pad that rebuild deletes
                juce::MessageManager::callAsync([self] { if (self != nullptr) self->rebuild(); });
            };
            grid.addAndMakeVisible(*p);
            pads.push_back(std::move(p));
        }
        empty.setVisible(pads.empty());
        layoutPads();
    }

    void trigger(int i) { if (i < board.size()) board.toggle(i); }

    void refresh()
    {
        for (size_t i = 0; i < pads.size(); ++i)
        {
            const bool p = board.isPlaying((int) i);
            if (pads[i]->playing != p) { pads[i]->playing = p; pads[i]->repaint(); }
        }
        const int t = board.testStatus();
        const juce::String label = t == 1 ? tx("● Enregistrement…") : t == 2 ? tx("Écoute du test…") : tx("Test micro 5 s");
        if (testBtn.getButtonText() != label) testBtn.setButtonText(label);
    }

    void paint(juce::Graphics& g) override
    {
        const auto r = drop.toFloat();
        paintCard(g, r);
        juce::Path outline, dashed;
        outline.addRoundedRectangle(r.reduced(6.0f), 18.0f);
        const float dashes[] { 6.0f, 6.0f };
        juce::PathStrokeType(1.5f).createDashedStroke(dashed, outline, dashes, 2);
        g.setColour(dragOver ? cyan : juce::Colours::white.withAlpha(0.16f));
        g.fillPath(dashed);
        auto t = drop.reduced(28, 0).withTrimmedRight(190);
        g.setColour(text);
        g.setFont(font(17.0f, true));
        g.drawText(dragOver ? tx("Lâche pour importer") : tx("Déposer des fichiers audio ou vidéo"),
                   t.withTrimmedBottom(t.getHeight() / 2).withTrimmedTop(18), juce::Justification::bottomLeft);
        g.setColour(muted);
        g.setFont(font(13.0f));
        g.drawText(tx("MP3, WAV, FLAC, OGG… gardés après redémarrage · MP4 / vidéo via ffmpeg"),
                   t.withTrimmedTop(t.getHeight() / 2 + 6), juce::Justification::topLeft);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        drop = r.removeFromTop(104);
        importBtn.setBounds(drop.getRight() - 178, drop.getCentreY() - 19, 150, 38);
        r.removeFromTop(16);
        auto bar = r.removeFromTop(38);
        stopBtn.setBounds(bar.removeFromRight(140));
        bar.removeFromRight(8);
        testBtn.setBounds(bar.removeFromRight(180));
        volLabel.setBounds(bar.removeFromLeft(60));
        vol.setBounds(bar.removeFromLeft(220));
        bar.removeFromLeft(10);
        volVal.setBounds(bar.removeFromLeft(80));
        msg.setBounds(bar.withTrimmedRight(12));
        r.removeFromTop(12);
        view.setBounds(r);
        empty.setBounds(r.removeFromTop(30).withTrimmedLeft(4));
        layoutPads();
    }

    void layoutPads()
    {
        const int w = juce::jmax(200, view.getWidth() - 10);
        const int cols = juce::jmax(1, w / 190);
        const int pw = w / cols, ph = 110;
        for (size_t i = 0; i < pads.size(); ++i)
            pads[i]->setBounds((int) (i % (size_t) cols) * pw, (int) (i / (size_t) cols) * ph, pw, ph);
        grid.setSize(w, (int) ((pads.size() + (size_t) cols - 1) / (size_t) cols) * ph);
    }

    vx::Soundboard& board;
    std::function<double()> rate;
    Pill importBtn, testBtn, stopBtn;
    juce::Label volLabel, volVal, msg, empty;
    juce::Slider vol;
    juce::Viewport view;
    juce::Component grid;
    std::vector<std::unique_ptr<Pad>> pads;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<int> drop;
    bool dragOver = false;
};

// ---------------------------------------------------------------- Voix

struct VoicePage : juce::Component
{
    explicit VoicePage(vx::Mixer& m)
        : mixer(m), knob("Hauteur", -12.0, 12.0, 1.0, 0.0, [](double v)
          {
              const int s = (int) std::round(v);
              return s == 0 ? tx("Voix normale") : (s > 0 ? "+" : "") + juce::String(s) + tx(" demi-tons");
          }, 132)
    {
        addAndMakeVisible(panel);
        head.init(panel, "Modificateur de voix");
        picker.init(panel);
        panel.addAndMakeVisible(knob);
        static const std::pair<const char*, int> list[] { { "Normal", 0 }, { "Grave", -5 }, { "Monstre", -9 }, { "Aigu", 5 }, { "Chipmunk", 9 } };
        for (auto& [label, st] : list)
        {
            auto p = std::make_unique<Pill>(label, Pill::Look::chan);
            const int semis = st;
            p->onClick = [this, semis]
            {
                knob.slider.setValue(semis, juce::sendNotificationSync);
                if (semis != 0 && head.flag && !head.flag->load()) { head.flag->store(true); head.set(true); }
                sync();
            };
            panel.addAndMakeVisible(*p);
            presets.push_back({ std::move(p), semis });
        }
        knob.onChange = [this](double) { sync(); };
        styleLabel(note, 13.0f, muted, false, juce::Justification::centred);
        note.setText(tx("Change la hauteur de ta voix en direct, sur Discord comme dans le casque. "
                       "Les grands décalages sonnent volontairement « monstre » ou « chipmunk »."),
                     juce::dontSendNotification);
        panel.addAndMakeVisible(note);
        picker.onPick = [this](int c)
        {
            auto& s = mixer.strips[c];
            knob.bind(&s.voiceSemis);
            head.bind(s.voiceOn);
            sync();
        };
        picker.pick(0);
    }

    void sync()
    {
        const int v = (int) std::round(knob.slider.getValue());
        for (auto& [pill, st] : presets) pill->setToggleState(st == v, juce::dontSendNotification);
    }

    void resized() override
    {
        auto p = getLocalBounds().withSizeKeepingCentre(juce::jmin(620, getWidth()), juce::jmin(500, getHeight()));
        panel.setBounds(p.withY(4));
        auto r = panel.getLocalBounds().reduced(28, 24);
        head.layout(r.removeFromTop(34));
        r.removeFromTop(14);
        picker.layout(r.removeFromTop(36).withSizeKeepingCentre(116 * vx::kStrips + 8, 36));
        r.removeFromTop(16);
        knob.setBounds(r.removeFromTop(176).withSizeKeepingCentre(220, 176));
        r.removeFromTop(16);
        auto row = r.removeFromTop(38);
        const int pw = 104, total = pw * (int) presets.size() + 8 * ((int) presets.size() - 1);
        row = row.withSizeKeepingCentre(total, 38);
        for (auto& pr : presets)
        {
            pr.first->setBounds(row.removeFromLeft(pw));
            row.removeFromLeft(8);
        }
        r.removeFromTop(16);
        note.setBounds(r.removeFromTop(44));
    }

    vx::Mixer& mixer;
    Card panel;
    PowerHead head;
    ChannelPicker picker;
    Knob knob;
    std::vector<std::pair<std::unique_ptr<Pill>, int>> presets;
    juce::Label note;
};

// ---------------------------------------------------------------- Tabs

// Glass tab bar with a gradient lens that slides under the active label, as in web/style.css
struct TabBar : juce::Component
{
    std::function<void(int)> onSelect;
    int selected = 0;
    float lens = 0.0f;

    void setSelected(int i)
    {
        selected = i;
        repaint();
    }

    // Called from the UI timer: eases the lens towards the selected tab, repaints only while moving
    void tick()
    {
        const float d = (float) selected - lens;
        if (std::abs(d) > 0.002f)
        {
            lens += d * 0.25f;
            repaint();
        }
        else lens = (float) selected;
    }

    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced(6.0f);
        const float h = r.getHeight(), lw = (r.getWidth() - 8.0f) / 4.0f, inner = h - 8.0f;
        g.setColour(juce::Colours::white.withAlpha(0.04f));
        g.fillRoundedRectangle(r, h * 0.5f);
        g.setColour(juce::Colours::white.withAlpha(0.10f));
        g.drawRoundedRectangle(r.reduced(0.5f), h * 0.5f, 1.0f);

        const juce::Rectangle<float> lensR(r.getX() + 4.0f + lens * lw, r.getY() + 4.0f, lw, inner);
        juce::Path lp;
        lp.addRoundedRectangle(lensR, inner * 0.5f);
        glow(g, lp, magenta.withAlpha(0.45f), 12);
        g.setGradientFill(gradientH(lensR));
        g.fillPath(lp);

        static const char* names[] { "Mixeur", "Effets", "Soundboard", "Voix" };
        for (int i = 0; i < 4; ++i)
        {
            g.setColour(i == selected ? dark : muted);
            g.setFont(font(14.0f, i == selected));
            g.drawText(names[i], juce::Rectangle<float>(r.getX() + 4.0f + (float) i * lw, r.getY() + 4.0f, lw, inner),
                       juce::Justification::centred, false);
        }
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        const float lw = ((float) getWidth() - 20.0f) / 4.0f;
        const int i = juce::jlimit(0, 3, (int) (((float) e.x - 10.0f) / lw));
        if (onSelect) onSelect(i);
    }
};

} // namespace ui

using ui::tx;

// ---------------------------------------------------------------- Autostart (Windows "Run" key)

namespace
{
const char* runKey = "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run\\VisxeurAudio";

bool autostartEnabled()
{
#if JUCE_WINDOWS
    return juce::WindowsRegistry::valueExists(runKey);
#else
    return false;
#endif
}

void setAutostart(bool on)
{
#if JUCE_WINDOWS
    if (on)
        juce::WindowsRegistry::setValue(runKey, "\"" + juce::File::getSpecialLocation(juce::File::currentExecutableFile).getFullPathName() + "\" --minimized");
    else
        juce::WindowsRegistry::deleteValue(runKey);
#else
    juce::ignoreUnused(on);
#endif
}

constexpr int kHeader = 58;
} // namespace

// ---------------------------------------------------------------- MainComponent

MainComponent::MainComponent()
{
    setOpaque(true);
    setWantsKeyboardFocus(true);

    juce::PropertiesFile::Options opts;
    opts.applicationName = "VisxeurAudio";
    opts.folderName = "VisxeurAudio";
    opts.filenameSuffix = ".settings";
    opts.osxLibrarySubFolder = "Application Support";
    props = std::make_unique<juce::PropertiesFile>(opts);
    loadSettings();  // before the pages exist: they read their initial values from the mixer
    board.loadSaved();

    ui::styleLabel(brand, 16.0f, ui::text, true);
    brand.setText("VISXEUR AUDIO", juce::dontSendNotification);
    brand.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(brand);

    listen.setToggleState(mixer.monitorOn.load(), juce::dontSendNotification);
    listen.setTooltip(tx("Entendre ta voix traitée dans le casque · raccourci F"));
    listen.onClick = [this] { mixer.monitorOn.store(listen.getToggleState()); };
    addAndMakeVisible(listen);

    minBtn.onClick = [this] { if (auto* w = getTopLevelComponent()->getPeer()) w->setMinimised(true); };
    maxBtn.onClick = [this] { toggleMaximise(); };
    closeBtn.onClick = [] { juce::JUCEApplication::getInstance()->systemRequestedQuit(); };
    minBtn.setTooltip(tx("Réduire"));
    maxBtn.setTooltip("Agrandir");
    closeBtn.setTooltip("Fermer");
    addAndMakeVisible(minBtn);
    addAndMakeVisible(maxBtn);
    addAndMakeVisible(closeBtn);

    tabs = std::make_unique<ui::TabBar>();
    tabs->onSelect = [this](int i) { selectTab(i); };
    addAndMakeVisible(*tabs);

    mixPage = std::make_unique<ui::MixPage>(mixer);
    fxPage = std::make_unique<ui::FxPage>(mixer);
    boardPage = std::make_unique<ui::BoardPage>(board, [this] { return rate; });
    voicePage = std::make_unique<ui::VoicePage>(mixer);
    addChildComponent(*mixPage);
    addChildComponent(*fxPage);
    addChildComponent(*boardPage);
    addChildComponent(*voicePage);
    selectTab(0);

    auto& tb = mixPage->toolbar;
    tb.autostart.setToggleState(autostartEnabled(), juce::dontSendNotification);
    tb.autostart.onClick = [this] { setAutostart(mixPage->toolbar.autostart.getToggleState()); };
    tb.onDevicesChanged = [this] { applyDevices(); };

    // Restore the last devices; on first run send to "CABLE Input" if VB-CABLE is installed
    auto saved = juce::parseXML(props->getValue("audioDevices"));
    setAudioChannels(2, 2, saved.get());
    monitorDevice = props->getValue("monitorDevice");
    if (auto* type = deviceManager.getCurrentDeviceTypeObject())
    {
        const auto outs = type->getDeviceNames(false);
        if (monitorDevice.isEmpty() && type->getDefaultDeviceIndex(false) >= 0)
            monitorDevice = outs[type->getDefaultDeviceIndex(false)];
        if (saved == nullptr)
            for (auto& n : outs)
                if (n.containsIgnoreCase("CABLE Input"))
                {
                    auto setup = deviceManager.getAudioDeviceSetup();
                    setup.outputDeviceName = n;
                    deviceManager.setAudioDeviceSetup(setup, true);
                    break;
                }
    }
    openMonitor();
    refreshDeviceLists();

    startTimerHz(30);
}

MainComponent::~MainComponent()
{
    saveSettings();
    monitor.close();
    shutdownAudio();
}

std::vector<std::pair<juce::String, std::atomic<float>*>> MainComponent::floatParams()
{
    std::vector<std::pair<juce::String, std::atomic<float>*>> v {
        { "masterDb", &mixer.masterDb }, { "ceiling", &mixer.ceiling }, { "boardDb", &board.gainDb } };
    for (int i = 0; i < vx::kStrips; ++i)
    {
        auto& s = mixer.strips[i];
        const juce::String p = "s" + juce::String(i) + ".";
        for (auto& kv : std::initializer_list<std::pair<const char*, std::atomic<float>*>> {
                 { "gain", &s.gainDb }, { "pan", &s.pan }, { "gateThr", &s.gateThr }, { "gateRel", &s.gateRel },
                 { "compThr", &s.compThr }, { "compRatio", &s.compRatio }, { "compMakeup", &s.compMakeup },
                 { "voiceSemis", &s.voiceSemis } })
            v.push_back({ p + kv.first, kv.second });
        for (int b = 0; b < vx::kBands; ++b) v.push_back({ p + "eq" + juce::String(b), &s.eq[(size_t) b] });
    }
    return v;
}

std::vector<std::pair<juce::String, std::atomic<bool>*>> MainComponent::boolParams()
{
    std::vector<std::pair<juce::String, std::atomic<bool>*>> v { { "limiter", &mixer.limiterOn }, { "monitor", &mixer.monitorOn } };
    for (int i = 0; i < vx::kStrips; ++i)
    {
        auto& s = mixer.strips[i];
        const juce::String p = "s" + juce::String(i) + ".";
        v.push_back({ p + "mute", &s.mute });
        v.push_back({ p + "gate", &s.gateOn });
        v.push_back({ p + "comp", &s.compOn });
        v.push_back({ p + "voice", &s.voiceOn });
    }
    return v;
}

void MainComponent::loadSettings()
{
    for (auto& [k, a] : floatParams())
        if (props->containsKey(k)) a->store((float) props->getDoubleValue(k));
    for (auto& [k, a] : boolParams())
        if (props->containsKey(k)) a->store(props->getBoolValue(k));
}

void MainComponent::saveSettings()
{
    for (auto& [k, a] : floatParams()) props->setValue(k, (double) a->load());
    for (auto& [k, a] : boolParams()) props->setValue(k, a->load());
    if (auto xml = deviceManager.createStateXml()) props->setValue("audioDevices", xml.get());
    props->setValue("monitorDevice", monitorDevice);
    props->saveIfNeeded();
}

void MainComponent::refreshDeviceLists()
{
    auto* type = deviceManager.getCurrentDeviceTypeObject();
    if (type == nullptr) return;
    const auto setup = deviceManager.getAudioDeviceSetup();
    mixPage->toolbar.setLists(type->getDeviceNames(true), type->getDeviceNames(false),
                              setup.inputDeviceName, setup.outputDeviceName, monitorDevice);
    mixPage->toolbar.resized();
}

void MainComponent::applyDevices()
{
    auto& tb = mixPage->toolbar;
    auto setup = deviceManager.getAudioDeviceSetup();
    if (tb.mic.getSelectedItemIndex() >= 0) setup.inputDeviceName = tb.mic.getText();
    if (tb.out.getSelectedItemIndex() >= 0) setup.outputDeviceName = tb.out.getText();
    if (tb.mon.getSelectedItemIndex() >= 0) monitorDevice = tb.mon.getText();
    setup.useDefaultInputChannels = setup.useDefaultOutputChannels = true;
    const auto err = deviceManager.setAudioDeviceSetup(setup, true);
    openMonitor();
    refreshDeviceLists();
    if (err.isNotEmpty())
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, tx("Périphérique audio"), err);
    saveSettings();
}

// Headphones on the same device as the output (no virtual cable): the output itself carries the monitor mix
void MainComponent::openMonitor()
{
    const auto setup = deviceManager.getAudioDeviceSetup();
    const bool same = monitorDevice.isEmpty() || monitorDevice == setup.outputDeviceName;
    mainIsMonitor.store(same);
    if (same)
    {
        monitor.close();
        return;
    }
    const auto err = monitor.open(deviceManager.getCurrentAudioDeviceType(), monitorDevice, rate);
    if (err.isNotEmpty()) DBG("monitor: " << err);
}

void MainComponent::prepareToPlay(int samplesPerBlockExpected, double sampleRate)
{
    rate = sampleRate;
    capacity = juce::jmax(512, samplesPerBlockExpected);
    scratch.assign((size_t) capacity * 6, 0.0f);
    mixer.prepare(sampleRate);
}

// Audio thread: soundboard -> mixer -> output, monitor mix -> headphones (or into the output if same device)
void MainComponent::getNextAudioBlock(const juce::AudioSourceChannelInfo& info)
{
    auto& buf = *info.buffer;
    if (buf.getNumChannels() < 2 || capacity == 0)
    {
        info.clearActiveBufferRegion();
        return;
    }
    float* const bL = scratch.data();
    float* const bR = bL + capacity;
    float* const xL = bR + capacity;
    float* const xR = xL + capacity;
    float* const mL = xR + capacity;
    float* const mR = mL + capacity;
    const bool sameDevice = mainIsMonitor.load(std::memory_order_relaxed);

    for (int done = 0; done < info.numSamples;)
    {
        const int n = juce::jmin(capacity, info.numSamples - done);
        float* outL = buf.getWritePointer(0, info.startSample + done);
        float* outR = buf.getWritePointer(1, info.startSample + done);
        const float* in[2] { outL, outR };  // input samples arrive in the same buffer, read before written
        board.render(bL, bR, xL, xR, n, rate);
        mixer.process(in, 2, outL, outR, mL, mR, bL, bR, xL, xR, n);
        board.capture(outL, outR, n);
        if (sameDevice)
        {
            juce::FloatVectorOperations::copy(outL, mL, n);
            juce::FloatVectorOperations::copy(outR, mR, n);
        }
        else
            monitor.push(mL, mR, n);
        done += n;
    }
    for (int ch = 2; ch < buf.getNumChannels(); ++ch) buf.clear(ch, info.startSample, info.numSamples);
}

void MainComponent::paint(juce::Graphics& g)
{
    if (aura.isNull() || aura.getWidth() != getWidth() || aura.getHeight() != getHeight())
    {
        aura = juce::Image(juce::Image::RGB, juce::jmax(1, getWidth()), juce::jmax(1, getHeight()), true);
        juce::Graphics a(aura);
        a.fillAll(ui::bg);
        const float w = (float) getWidth(), h = (float) getHeight();
        a.setGradientFill(juce::ColourGradient(ui::magenta.withAlpha(0.10f), w * 0.18f, h * 0.2f,
                                               juce::Colours::transparentBlack, w * 0.58f, h * 0.2f, true));
        a.fillAll();
        a.setGradientFill(juce::ColourGradient(ui::cyan.withAlpha(0.09f), w * 0.82f, h * 0.78f,
                                               juce::Colours::transparentBlack, w * 1.2f, h * 0.78f, true));
        a.fillAll();
        // Logo mark: gradient ring with three bars
        const juce::Rectangle<float> logo(22.0f, 15.0f, 28.0f, 28.0f);
        juce::Path ring;
        ring.addEllipse(logo.reduced(1.5f));
        a.setGradientFill(ui::gradientH(logo));
        a.strokePath(ring, juce::PathStrokeType(2.5f));
        const float heights[] { 8.0f, 14.0f, 10.0f };
        for (int i = 0; i < 3; ++i)
            a.fillRoundedRectangle(logo.getCentreX() - 6.5f + (float) i * 5.0f, logo.getCentreY() - heights[i] / 2.0f, 3.0f, heights[i], 1.5f);
        a.setColour(juce::Colours::white.withAlpha(0.06f));
        a.drawHorizontalLine(kHeader, 0.0f, w);
    }
    g.drawImageAt(aura, 0, 0);
}

void MainComponent::resized()
{
    const int w = getWidth();
    brand.setBounds(60, 0, 220, kHeader);
    closeBtn.setBounds(w - 46, 0, 46, 34);
    maxBtn.setBounds(w - 92, 0, 46, 34);
    minBtn.setBounds(w - 138, 0, 46, 34);
    listen.setBounds(w - 138 - 16 - 136, 11, 136, 38);
    tabs->setBounds((w - 500) / 2, 6, 500, 48);
    const auto pages = getLocalBounds().withTrimmedTop(kHeader + 18).reduced(24, 0).withTrimmedBottom(22);
    for (juce::Component* p : { (juce::Component*) mixPage.get(), (juce::Component*) fxPage.get(),
                                (juce::Component*) boardPage.get(), (juce::Component*) voicePage.get() })
        p->setBounds(pages);
}

void MainComponent::selectTab(int index)
{
    currentTab = index;
    tabs->setSelected(index);
    mixPage->setVisible(index == 0);
    fxPage->setVisible(index == 1);
    boardPage->setVisible(index == 2);
    voicePage->setVisible(index == 3);
}

void MainComponent::toggleMaximise()
{
    auto* window = getTopLevelComponent();
    if (maximised)
        window->setBounds(restoreBounds);
    else
    {
        restoreBounds = window->getBounds();
        if (auto* d = juce::Desktop::getInstance().getDisplays().getDisplayForRect(restoreBounds))
            window->setBounds(d->userArea);  // the work area, so the taskbar stays visible
    }
    maximised = !maximised;
    maxBtn.maximised = maximised;
    maxBtn.setTooltip(maximised ? "Restaurer" : "Agrandir");
    maxBtn.repaint();
}

// The header works as the title bar: drag to move, double-click to maximise
void MainComponent::mouseDown(const juce::MouseEvent& e)
{
    dragging = e.y < kHeader && !maximised;
    if (dragging) dragger.startDraggingComponent(getTopLevelComponent(), e.getEventRelativeTo(getTopLevelComponent()));
}

void MainComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (dragging) dragger.dragComponent(getTopLevelComponent(), e.getEventRelativeTo(getTopLevelComponent()), nullptr);
}

void MainComponent::mouseDoubleClick(const juce::MouseEvent& e)
{
    if (e.y < kHeader) toggleMaximise();
}

// Alt+1..4 tabs, Space stop sounds, F listen, M mute input 1, 1..9 pads on the Soundboard tab
bool MainComponent::keyPressed(const juce::KeyPress& key)
{
    const juce::juce_wchar c = key.getTextCharacter();
    if (key.getModifiers().isAltDown())
    {
        if (c >= '1' && c <= '4') { selectTab((int) (c - '1')); return true; }
        return false;
    }
    if (key == juce::KeyPress::spaceKey) { board.stopAll(); return true; }
    if (c == 'f' || c == 'F')
    {
        listen.setToggleState(!listen.getToggleState(), juce::sendNotificationSync);
        return true;
    }
    if (c == 'm' || c == 'M')
    {
        auto& m = mixer.strips[0].mute;
        m.store(!m.load());
        return true;
    }
    if (currentTab == 2 && c >= '1' && c <= '9') { boardPage->trigger((int) (c - '1')); return true; }
    return false;
}

// 30 frames per second, only for what is on screen
void MainComponent::timerCallback()
{
    if (!isShowing()) return;
    tabs->tick();
    if (currentTab == 0) mixPage->refresh();
    if (currentTab == 2) boardPage->refresh();
    if (listen.getToggleState() != mixer.monitorOn.load()) listen.setToggleState(mixer.monitorOn.load(), juce::dontSendNotification);
}
