#include "MainComponent.h"
#include "Theme.h"
#include <functional>
#include <initializer_list>
#include <memory>

namespace ui
{

inline juce::String db1(double v) { return juce::String(v, 1) + " dB"; }

// Rotary knob with name and value underneath, bound to one atomic in the DSP
struct Knob : juce::Component
{
    Knob(const juce::String& label, double lo, double hi, double step, double dflt, std::function<juce::String(double)> f)
        : fmt(std::move(f))
    {
        slider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        slider.setRotaryParameters(juce::degreesToRadians(-135.0f), juce::degreesToRadians(135.0f), true);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider.setRange(lo, hi, step);
        slider.setDoubleClickReturnValue(true, dflt);
        slider.setLookAndFeel(&theme());
        slider.setValue(dflt, juce::dontSendNotification);
        slider.onValueChange = [this]
        {
            const double v = slider.getValue();
            if (target) target->store((float) v);
            value.setText(fmt(v), juce::dontSendNotification);
        };
        styleLabel(name, 12.0f, muted, false, juce::Justification::centred);
        styleLabel(value, 13.0f, text, false, juce::Justification::centred);
        name.setText(label, juce::dontSendNotification);
        value.setText(fmt(dflt), juce::dontSendNotification);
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
        slider.setBounds(r.removeFromTop(66).withSizeKeepingCentre(66, 66));
        name.setBounds(r.removeFromTop(16));
        value.setBounds(r.removeFromTop(18));
    }

    juce::Slider slider;
    juce::Label name, value;
    std::function<juce::String(double)> fmt;
    std::atomic<float>* target = nullptr;
};

// Meter next to a vertical fader, 50 px wide in total (same as the .fader block of the Python page)
struct Fader : juce::Component
{
    Fader(juce::Colour accent, double lo, double hi, double dflt)
    {
        slider.setSliderStyle(juce::Slider::LinearVertical);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider.setRange(lo, hi, 0.5);
        slider.setDoubleClickReturnValue(true, dflt);
        slider.setColour(juce::Slider::trackColourId, accent);
        slider.setLookAndFeel(&theme());
        slider.setValue(dflt, juce::dontSendNotification);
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

struct StripView : Card
{
    StripView(vx::Strip& s, int index)
        : strip(s), fader(magenta, -60.0, 12.0, 0.0), muteBtn("Muet", Pill::Look::hot)
    {
        styleLabel(name, 14.0f, text, true, juce::Justification::centred);
        name.setText("Entrée " + juce::String(index + 1), juce::dontSendNotification);
        styleLabel(db, 14.0f, text, false, juce::Justification::centred);
        db.setText(db1(0.0), juce::dontSendNotification);

        fader.slider.onValueChange = [this]
        {
            const float g = (float) fader.slider.getValue();
            strip.gainDb.store(g);
            db.setText(db1(g), juce::dontSendNotification);
        };

        pan.setSliderStyle(juce::Slider::LinearHorizontal);
        pan.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        pan.setRange(-1.0, 1.0, 0.05);
        pan.setDoubleClickReturnValue(true, 0.0);
        pan.setColour(juce::Slider::trackColourId, cyan);
        pan.setLookAndFeel(&theme());
        pan.onValueChange = [this] { strip.pan.store((float) pan.getValue()); };

        muteBtn.onClick = [this] { strip.mute.store(muteBtn.getToggleState()); };

        addAndMakeVisible(name);
        addAndMakeVisible(fader);
        addAndMakeVisible(db);
        addAndMakeVisible(pan);
        addAndMakeVisible(muteBtn);
    }

    void refresh() { fader.meter.setPeak(strip.peak.load()); }

    void resized() override
    {
        auto r = getLocalBounds().reduced(14, 18);
        name.setBounds(r.removeFromTop(20));
        r.removeFromTop(14);
        fader.setBounds(r.removeFromTop(300).withSizeKeepingCentre(50, 300));
        r.removeFromTop(14);
        db.setBounds(r.removeFromTop(18));
        r.removeFromTop(14);
        pan.setBounds(r.removeFromTop(24));
        r.removeFromTop(14);
        muteBtn.setBounds(r.removeFromTop(30));
    }

    vx::Strip& strip;
    juce::Label name, db;
    Fader fader;
    juce::Slider pan;
    Pill muteBtn;
};

struct MasterView : Card
{
    explicit MasterView(vx::Mixer& m)
        : mixer(m), fader(magenta, -60.0, 6.0, 0.0), limiter("Limiteur", Pill::Look::grad)
    {
        styleLabel(name, 14.0f, text, true, juce::Justification::centred);
        name.setText("Master", juce::dontSendNotification);
        styleLabel(db, 14.0f, text, false, juce::Justification::centred);
        db.setText(db1(0.0), juce::dontSendNotification);
        styleLabel(clipLabel, 11.0f, muted, true, juce::Justification::centred);
        clipLabel.setText("Clip", juce::dontSendNotification);
        styleLabel(ceilLabel, 13.0f, muted, false, juce::Justification::centred);
        ceilLabel.setText("Plafond " + db1(-1.0), juce::dontSendNotification);

        fader.slider.onValueChange = [this]
        {
            const float g = (float) fader.slider.getValue();
            mixer.masterDb.store(g);
            db.setText(db1(g), juce::dontSendNotification);
        };

        limiter.onClick = [this] { mixer.limiterOn.store(limiter.getToggleState()); };

        ceil.setSliderStyle(juce::Slider::LinearHorizontal);
        ceil.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        ceil.setRange(-12.0, 0.0, 0.5);
        ceil.setValue(-1.0, juce::dontSendNotification);
        ceil.setDoubleClickReturnValue(true, -1.0);
        ceil.setColour(juce::Slider::trackColourId, cyan);
        ceil.setLookAndFeel(&theme());
        ceil.onValueChange = [this]
        {
            const float c = (float) ceil.getValue();
            mixer.ceiling.store(c);
            ceilLabel.setText("Plafond " + db1(c), juce::dontSendNotification);
        };

        addAndMakeVisible(name);
        addAndMakeVisible(fader);
        addAndMakeVisible(db);
        addAndMakeVisible(clipLabel);
        addAndMakeVisible(limiter);
        addAndMakeVisible(ceilLabel);
        addAndMakeVisible(ceil);
    }

    // The clip label stays lit for about one second after a clip
    void refresh()
    {
        const float pk = mixer.masterPeak.load();
        fader.meter.setPeak(pk);
        clipTicks = pk >= 0.98f ? 30 : juce::jmax(0, clipTicks - 1);
        clipLabel.setColour(juce::Label::textColourId, clipTicks > 0 ? hot : muted);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(14, 18);
        name.setBounds(r.removeFromTop(20));
        r.removeFromTop(14);
        fader.setBounds(r.removeFromTop(300).withSizeKeepingCentre(50, 300));
        r.removeFromTop(14);
        db.setBounds(r.removeFromTop(18));
        r.removeFromTop(14);
        clipLabel.setBounds(r.removeFromTop(16));
        r.removeFromTop(14);
        limiter.setBounds(r.removeFromTop(30));
        r.removeFromTop(14);
        ceilLabel.setBounds(r.removeFromTop(18));
        ceil.setBounds(r.removeFromTop(24));
    }

    vx::Mixer& mixer;
    juce::Label name, db, clipLabel, ceilLabel;
    Fader fader;
    Pill limiter;
    juce::Slider ceil;
    int clipTicks = 0;
};

struct MixPage : juce::Component
{
    explicit MixPage(vx::Mixer& m) : master(m)
    {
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
        master.setBounds(r.removeFromRight(160));
        r.removeFromRight(16);
        for (auto& s : strips)
        {
            s->setBounds(r.removeFromLeft(150));
            r.removeFromLeft(14);
        }
    }

    std::unique_ptr<StripView> strips[vx::kStrips];
    MasterView master;
};

// Six-band EQ response, drawn from the same RBJ biquads as the DSP
struct EqCurve : juce::Component
{
    vx::Strip* strip = nullptr;

    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        const float W = r.getWidth(), H = r.getHeight();
        g.setColour(juce::Colours::black.withAlpha(0.6f));
        g.fillRoundedRectangle(r, 16.0f);
        g.setColour(juce::Colours::white.withAlpha(0.06f));
        g.drawRoundedRectangle(r.reduced(0.5f), 16.0f, 1.0f);

        auto yOf = [H](double d) { return (float) juce::jlimit(0.0, (double) H, (90.0 - d / 18.0 * 80.0) * H / 180.0); };
        auto xOf = [W](double hz) { return (float) (W * std::log10(hz / 20.0) / 3.0); };

        g.setColour(juce::Colours::white.withAlpha(0.06f));
        for (double d : { -12.0, -6.0, 6.0, 12.0 }) g.drawLine(0.0f, yOf(d), W, yOf(d));
        for (double hz : { 100.0, 1000.0, 10000.0 }) g.drawLine(xOf(hz), 0.0f, xOf(hz), H);
        g.setColour(juce::Colours::white.withAlpha(0.18f));
        const float dash[] { 4.0f, 4.0f };
        g.drawDashedLine(juce::Line<float>(0.0f, yOf(0.0), W, yOf(0.0)), dash, 2, 1.0f);

        vx::Biquad bq[vx::kBands];
        for (int b = 0; b < vx::kBands; ++b)
        {
            const double db = strip ? strip->eq[(size_t) b].load() : 0.0;
            bq[b].set(vx::kBandDefs[b].kind, vx::kBandDefs[b].hz, db, 48000.0);
        }

        juce::Path line;
        for (int x = 0; x <= 600; x += 6)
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

        g.setGradientFill(juce::ColourGradient(cyan.withAlpha(0.14f), 0.0f, 0.0f, magenta.withAlpha(0.14f), W, 0.0f, false));
        g.fillPath(area);
        g.setGradientFill(juce::ColourGradient(cyan, 0.0f, 0.0f, magenta, W, 0.0f, false));
        g.strokePath(line, juce::PathStrokeType(2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
};

struct EqCard : Card
{
    EqCard()
    {
        styleLabel(title, 13.0f, text, true);
        title.setText("ÉGALISEUR", juce::dontSendNotification);
        addAndMakeVisible(title);
        addAndMakeVisible(curve);

        const char* hz[] { "80", "250", "800", "2.5k", "6k", "12k" };
        for (int b = 0; b < vx::kBands; ++b)
        {
            bands[b].setSliderStyle(juce::Slider::LinearVertical);
            bands[b].setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
            bands[b].setRange(-12.0, 12.0, 0.5);
            bands[b].setDoubleClickReturnValue(true, 0.0);
            bands[b].setColour(juce::Slider::trackColourId, cyan);
            bands[b].setLookAndFeel(&theme());
            bands[b].setValue(0.0, juce::dontSendNotification);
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
        title.setBounds(r.removeFromTop(28));
        r.removeFromTop(14);
        curve.setBounds(r.removeFromTop(180));
        r.removeFromTop(14);
        const int cw = r.getWidth() / vx::kBands;
        for (int b = 0; b < vx::kBands; ++b)
        {
            const int x = r.getX() + b * cw;
            bandDb[b].setBounds(x, r.getY(), cw, 16);
            bands[b].setBounds(x + (cw - 24) / 2, r.getY() + 18, 24, 130);
            bandHz[b].setBounds(x, r.getY() + 152, cw, 16);
        }
    }

    juce::Label title;
    EqCurve curve;
    juce::Slider bands[vx::kBands];
    juce::Label bandDb[vx::kBands], bandHz[vx::kBands];
    std::atomic<float>* bandTarget[vx::kBands] {};
};

// Gate and compressor cards: power pill, then knobs bound to the channel's atomics
struct ModCard : Card
{
    explicit ModCard(const juce::String& t) : power("Off", Pill::Look::grad)
    {
        styleLabel(title, 13.0f, text, true);
        title.setText(t.toUpperCase(), juce::dontSendNotification);
        power.onClick = [this]
        {
            if (flag) flag->store(power.getToggleState());
            power.setButtonText(power.getToggleState() ? "On" : "Off");
        };
        addAndMakeVisible(title);
        addAndMakeVisible(power);
    }

    void addKnob(std::unique_ptr<Knob> k)
    {
        addAndMakeVisible(*k);
        knobs.push_back(std::move(k));
    }

    void bind(std::atomic<bool>& f, std::initializer_list<std::atomic<float>*> targets)
    {
        flag = &f;
        power.setToggleState(f.load(), juce::dontSendNotification);
        power.setButtonText(f.load() ? "On" : "Off");
        size_t i = 0;
        for (auto* t : targets) knobs[i++]->bind(t);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(20);
        auto head = r.removeFromTop(28);
        power.setBounds(head.removeFromRight(64).withSizeKeepingCentre(64, 28));
        title.setBounds(head);
        r.removeFromTop(14);
        const int cw = r.getWidth() / juce::jmax(1, (int) knobs.size());
        for (size_t i = 0; i < knobs.size(); ++i)
            knobs[i]->setBounds(r.getX() + (int) i * cw + (cw - 84) / 2, r.getY(), 84, 104);
    }

    juce::Label title;
    Pill power;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::atomic<bool>* flag = nullptr;
};

struct FxPage : juce::Component
{
    explicit FxPage(vx::Mixer& m) : mixer(m), gate("Porte"), comp("Compresseur")
    {
        const auto fdb = [](double v) { return db1(v); };
        const auto fms = [](double v) { return juce::String((int) std::round(v)) + " ms"; };
        const auto fratio = [](double v) { return juce::String(v, 1) + ":1"; };
        gate.addKnob(std::make_unique<Knob>("Seuil", -80.0, -10.0, 1.0, -45.0, fdb));
        gate.addKnob(std::make_unique<Knob>("Relâche", 20.0, 500.0, 5.0, 120.0, fms));
        comp.addKnob(std::make_unique<Knob>("Seuil", -40.0, 0.0, 0.5, -20.0, fdb));
        comp.addKnob(std::make_unique<Knob>("Ratio", 1.0, 20.0, 0.5, 3.0, fratio));
        comp.addKnob(std::make_unique<Knob>("Make-up", 0.0, 24.0, 0.5, 0.0, fdb));

        for (int c = 0; c < vx::kStrips; ++c)
        {
            chan[c] = std::make_unique<Pill>("Entrée " + juce::String(c + 1), Pill::Look::chan);
            chan[c]->onClick = [this, c] { select(c); };
            addAndMakeVisible(*chan[c]);
        }
        addAndMakeVisible(eq);
        addAndMakeVisible(gate);
        addAndMakeVisible(comp);
        select(0);
    }

    // Points every control at the chosen input channel's settings
    void select(int c)
    {
        for (int i = 0; i < vx::kStrips; ++i) chan[i]->setToggleState(i == c, juce::dontSendNotification);
        auto& s = mixer.strips[c];
        eq.bind(&s);
        gate.bind(s.gateOn, { &s.gateThr, &s.gateRel });
        comp.bind(s.compOn, { &s.compThr, &s.compRatio, &s.compMakeup });
    }

    void resized() override
    {
        auto r = getLocalBounds();
        auto pick = r.removeFromTop(32);
        chan[0]->setBounds(pick.removeFromLeft(110));
        pick.removeFromLeft(8);
        chan[1]->setBounds(pick.removeFromLeft(110));
        r.removeFromTop(16);
        const int leftW = (r.getWidth() - 16) * 17 / 27;
        eq.setBounds(r.removeFromLeft(leftW));
        r.removeFromLeft(16);
        gate.setBounds(r.removeFromTop(r.getHeight() / 2 - 8));
        r.removeFromTop(16);
        comp.setBounds(r);
    }

    vx::Mixer& mixer;
    std::unique_ptr<Pill> chan[vx::kStrips];
    EqCard eq;
    ModCard gate, comp;
};

// Soundboard and Voix are not ported yet: the tab exists so the layout matches the Python app
struct Placeholder : Card
{
    Placeholder(const juce::String& heading, const juce::String& body)
    {
        styleLabel(head, 13.0f, text, true);
        head.setText(heading.toUpperCase(), juce::dontSendNotification);
        styleLabel(bodyLabel, 14.0f, muted, false, juce::Justification::topLeft);
        bodyLabel.setText(body, juce::dontSendNotification);
        addAndMakeVisible(head);
        addAndMakeVisible(bodyLabel);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(24);
        head.setBounds(r.removeFromTop(24));
        bodyLabel.setBounds(r.removeFromTop(60));
    }

    juce::Label head, bodyLabel;
};

// Glass tab bar with a gradient lens that slides under the active label, as in web/style.css
struct TabBar : juce::Component
{
    std::function<void(int)> onSelect;

    void setSelected(int i)
    {
        selected = i;
        repaint();
    }

    // Called from the UI timer: eases the lens towards the selected tab
    void tick()
    {
        const float d = (float) selected - lens;
        if (std::abs(d) > 0.002f)
        {
            lens += d * 0.2f;
            repaint();
        }
        else lens = (float) selected;
    }

    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        const float h = r.getHeight(), lw = (r.getWidth() - 8.0f) / 4.0f, inner = h - 8.0f;
        g.setColour(juce::Colours::white.withAlpha(0.04f));
        g.fillRoundedRectangle(r, h * 0.5f);
        g.setColour(juce::Colours::white.withAlpha(0.10f));
        g.drawRoundedRectangle(r.reduced(0.5f), h * 0.5f, 1.0f);

        const juce::Rectangle<float> lensR(4.0f + lens * lw, 4.0f, lw, inner);
        g.setGradientFill(gradientH(lensR));
        g.fillRoundedRectangle(lensR, inner * 0.5f);

        static const char* names[] { "Mixeur", "Effets", "Soundboard", "Voix" };
        for (int i = 0; i < 4; ++i)
        {
            g.setColour(i == selected ? dark : muted);
            g.setFont(juce::Font(juce::FontOptions().withName("Segoe UI").withHeight(14.0f)
                                     .withStyle(i == selected ? "Bold" : "Regular")));
            g.drawText(names[i], juce::Rectangle<float>(4.0f + (float) i * lw, 4.0f, lw, inner),
                       juce::Justification::centred, false);
        }
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        const float lw = ((float) getWidth() - 8.0f) / 4.0f;
        const int i = juce::jlimit(0, 3, (int) (((float) e.x - 4.0f) / lw));
        if (onSelect) onSelect(i);
    }

    int selected = 0;
    float lens = 0.0f;
};

} // namespace ui

MainComponent::MainComponent()
{
    setWantsKeyboardFocus(true);
    ui::styleLabel(brand, 17.0f, ui::text, true);
    brand.setText("VISXEUR AUDIO", juce::dontSendNotification);
    ui::styleLabel(status, 13.0f, ui::muted, false, juce::Justification::centredRight);
    status.setText("Niveau -90.0 dB", juce::dontSendNotification);
    addAndMakeVisible(brand);
    addAndMakeVisible(status);

    tabs = std::make_unique<ui::TabBar>();
    tabs->onSelect = [this](int i) { selectTab(i); };
    addAndMakeVisible(*tabs);

    mixPage = std::make_unique<ui::MixPage>(mixer);
    fxPage = std::make_unique<ui::FxPage>(mixer);
    boardPage = std::make_unique<ui::Placeholder>("Soundboard", "Pas encore porté en natif. Disponible dans la version Python.");
    voicePage = std::make_unique<ui::Placeholder>("Modificateur de voix", "Pas encore porté en natif. Disponible dans la version Python.");
    addAndMakeVisible(*mixPage);
    addAndMakeVisible(*fxPage);
    addAndMakeVisible(*boardPage);
    addAndMakeVisible(*voicePage);
    selectTab(0);

    setAudioChannels(2, 2);  // default input and output devices, stereo
    startTimerHz(30);
}

MainComponent::~MainComponent()
{
    shutdownAudio();
}

void MainComponent::prepareToPlay(int, double sampleRate)
{
    mixer.prepare(sampleRate);
}

// Audio thread: the mixer reads the input channels and writes output channels 0 and 1
void MainComponent::getNextAudioBlock(const juce::AudioSourceChannelInfo& info)
{
    mixer.process(*info.buffer, info.startSample, info.numSamples);
}

void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(ui::bg);
    // Faint colour behind the glass, as in the .aura layer
    auto b = getLocalBounds().toFloat();
    const float w = b.getWidth(), h = b.getHeight();
    g.setGradientFill(juce::ColourGradient(ui::magenta.withAlpha(0.10f), w * 0.18f, h * 0.2f,
                                           juce::Colours::transparentBlack, w * 0.58f, h * 0.2f, true));
    g.fillRect(b);
    g.setGradientFill(juce::ColourGradient(ui::cyan.withAlpha(0.09f), w * 0.82f, h * 0.78f,
                                           juce::Colours::transparentBlack, w * 1.2f, h * 0.78f, true));
    g.fillRect(b);
}

void MainComponent::resized()
{
    const int w = getWidth();
    brand.setBounds(24, 0, 200, 64);
    status.setBounds(w - 224, 0, 200, 64);
    tabs->setBounds((w - 536) / 2, 14, 536, 36);
    const auto pages = getLocalBounds().withTrimmedTop(64).reduced(24, 16);
    mixPage->setBounds(pages);
    fxPage->setBounds(pages);
    boardPage->setBounds(pages);
    voicePage->setBounds(pages);
}

void MainComponent::selectTab(int index)
{
    tabs->setSelected(index);
    mixPage->setVisible(index == 0);
    fxPage->setVisible(index == 1);
    boardPage->setVisible(index == 2);
    voicePage->setVisible(index == 3);
}

// Alt+1 to Alt+4 switch tabs, as in the Python dashboard
bool MainComponent::keyPressed(const juce::KeyPress& key)
{
    const juce::juce_wchar c = key.getTextCharacter();
    if (key.getModifiers().isAltDown() && c >= '1' && c <= '4')
    {
        selectTab((int) (c - '1'));
        return true;
    }
    return false;
}

void MainComponent::timerCallback()
{
    tabs->tick();
    mixPage->refresh();
    const float pk = mixer.masterPeak.load();
    status.setText("Niveau " + juce::String(juce::Decibels::gainToDecibels(pk, -90.0f), 1) + " dB",
                   juce::dontSendNotification);
}
