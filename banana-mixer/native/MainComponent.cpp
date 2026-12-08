#include "MainComponent.h"
#include "BinaryData.h"
#include "Platform.h"
#include <algorithm>
#include <functional>
#include <utility>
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

        fader.slider.onValueChange = [this]
        {
            const float g = (float) fader.slider.getValue();
            strip.gainDb.store(g);
            db.setText(db1(g), juce::dontSendNotification);
        };
        muteBtn.setToggleState(s.mute.load(), juce::dontSendNotification);
        muteBtn.onClick = [this] { strip.mute.store(muteBtn.getToggleState()); };
        muteBtn.setTooltip("Raccourci : M (canal 1)");

        for (auto* c : std::initializer_list<juce::Component*> { &name, &fader, &db, &muteBtn })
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
        const int fh = juce::jlimit(160, 420, r.getHeight() - 100);
        fader.setBounds(r.removeFromTop(fh).withSizeKeepingCentre(50, fh));
        r.removeFromTop(12);
        db.setBounds(r.removeFromTop(18));
        r.removeFromTop(14);
        muteBtn.setBounds(r.removeFromTop(36));
    }

    vx::Strip& strip;
    juce::Label name, db;
    Fader fader;
    Pill muteBtn;
};

// Intellipan, as on VoiceMeeter: drag the orange dot. VOICE: left/right = Lo/Hi tone, up = brightness + echo.
// PAN: left/right = panoramic. Double-click puts the dot back in the middle.
struct IntelliPad : Card
{
    IntelliPad(vx::Strip& s, int index) : strip(s), voiceBtn("VOICE", Pill::Look::chan), panBtn("PAN", Pill::Look::chan)
    {
        styleLabel(title, 14.0f, text, true);
        title.setText(tx("Intellipan · Entrée ") + juce::String(index + 1), juce::dontSendNotification);
        for (auto* b : { &voiceBtn, &panBtn })
        {
            b->setRadioGroupId(100 + index);
            b->onClick = [this] { strip.ipVoice.store(voiceBtn.getToggleState()); repaint(); };
            addAndMakeVisible(*b);
        }
        (s.ipVoice.load() ? voiceBtn : panBtn).setToggleState(true, juce::dontSendNotification);
        voiceBtn.setTooltip(tx("Couleur de la voix : grave/aigu, brillance et écho"));
        panBtn.setTooltip(tx("Position gauche/droite dans le mix"));
        addAndMakeVisible(title);
        setMouseCursor(juce::MouseCursor::CrosshairCursor);
    }

    bool voiceMode() const { return strip.ipVoice.load(); }

    juce::Point<float> dot() const
    {
        const float x = voiceMode() ? strip.ipX.load() : strip.pan.load();
        const float y = voiceMode() ? strip.ipY.load() : 0.5f;
        return { pad.getX() + (x + 1.0f) * 0.5f * pad.getWidth(), pad.getBottom() - y * pad.getHeight() };
    }

    void paint(juce::Graphics& g) override
    {
        Card::paint(g);
        g.setColour(juce::Colour(0xff0b0b12));
        g.fillRoundedRectangle(pad, 16.0f);
        g.setColour(juce::Colours::white.withAlpha(0.06f));
        for (int i = 1; i < 4; ++i)
        {
            g.drawVerticalLine((int) (pad.getX() + pad.getWidth() * (float) i / 4.0f), pad.getY() + 8.0f, pad.getBottom() - 8.0f);
            g.drawHorizontalLine((int) (pad.getY() + pad.getHeight() * (float) i / 4.0f), pad.getX() + 8.0f, pad.getRight() - 8.0f);
        }
        g.setColour(juce::Colours::white.withAlpha(0.12f));
        g.drawRoundedRectangle(pad, 16.0f, 1.0f);
        const auto edge = pad.reduced(12.0f, 8.0f);
        g.setFont(font(12.0f, true));
        g.setColour(muted);
        if (voiceMode())
        {
            g.drawText("fx echo / brightness", edge, juce::Justification::centredTop);
            g.drawText("Lo", edge, juce::Justification::bottomLeft);
            g.drawText("Hi", edge, juce::Justification::bottomRight);
        }
        else
        {
            g.drawText("L", edge, juce::Justification::centredLeft);
            g.drawText("R", edge, juce::Justification::centredRight);
        }
        const auto d = dot();
        const juce::Colour orange(0xffffa31a);
        juce::Path c;
        c.addEllipse(d.x - 9.0f, d.y - 9.0f, 18.0f, 18.0f);
        glow(g, c, orange.withAlpha(0.7f), 16);
        g.setColour(orange);
        g.fillPath(c);
        g.setColour(juce::Colours::white.withAlpha(0.9f));
        g.fillEllipse(d.x - 3.0f, d.y - 3.0f, 6.0f, 6.0f);
    }

    void moveTo(juce::Point<float> p)
    {
        const float x = juce::jlimit(-1.0f, 1.0f, (p.x - pad.getX()) / pad.getWidth() * 2.0f - 1.0f);
        const float y = juce::jlimit(0.0f, 1.0f, (pad.getBottom() - p.y) / pad.getHeight());
        if (voiceMode()) { strip.ipX.store(x); strip.ipY.store(y); }
        else strip.pan.store(std::abs(x) < 0.04f ? 0.0f : x);  // snap to centre
        repaint();
    }

    void mouseDown(const juce::MouseEvent& e) override { if (pad.contains(e.position)) { grabbed = true; moveTo(e.position); } }
    void mouseDrag(const juce::MouseEvent& e) override { if (grabbed) moveTo(e.position); }
    void mouseUp(const juce::MouseEvent&) override { grabbed = false; }
    void mouseDoubleClick(const juce::MouseEvent& e) override
    {
        if (!pad.contains(e.position)) return;
        if (voiceMode()) { strip.ipX.store(0.0f); strip.ipY.store(0.0f); }
        else strip.pan.store(0.0f);
        repaint();
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(18, 18);
        auto top = r.removeFromTop(34);
        panBtn.setBounds(top.removeFromRight(70));
        voiceBtn.setBounds(top.removeFromRight(82));
        title.setBounds(top);
        r.removeFromTop(14);
        const int side = juce::jmin(r.getWidth(), r.getHeight());
        pad = r.withSizeKeepingCentre(r.getWidth(), side).withY(r.getY()).toFloat();
    }

    vx::Strip& strip;
    juce::Label title;
    Pill voiceBtn, panBtn;
    juce::Rectangle<float> pad;
    bool grabbed = false;
};

struct MasterView : Card
{
    explicit MasterView(vx::Mixer& m)
        : mixer(m), fader(-60.0, 6.0, m.masterDb.load()), limiter("Limiteur", Pill::Look::grad), resetAll(tx("Tout remettre à 0"), Pill::Look::hot)
    {
        momentary(resetAll);
        resetAll.setTooltip(tx("Remettre tous les réglages par défaut (confirmation demandée)"));
        resetAll.onClick = [this] { if (onReset) onReset(); };
        addAndMakeVisible(resetAll);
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
        resetAll.setBounds(r.removeFromBottom(36));
        r.removeFromBottom(12);
        const int fh = juce::jlimit(140, 360, r.getHeight() - 170);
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
    Pill limiter, resetAll;
    juce::Slider ceil;
    int clipTicks = 0;
    std::function<void()> onReset;
};

// Device pickers: microphone, output Discord listens to, headphones
struct Toolbar : Card
{
    Toolbar() : autostart(tx("Au démarrage"), Pill::Look::grad), reset(tx("Réinitialiser")),
                link(tx("Installer VB-CABLE automatiquement"), juce::URL())
    {
        const char* caps[] { "Micro", "Vers Discord (CABLE Input)", "Casque" };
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
        momentary(reset);
        reset.setTooltip(tx("Remettre tous les réglages par défaut (les périphériques et les sons sont gardés)"));
        reset.onClick = [this] { if (onReset) onReset(); };
        link.onClick = [this] { if (onInstallCable) onInstallCable(); };
        addAndMakeVisible(reset);
        addAndMakeVisible(hint);
        addAndMakeVisible(link);
        addAndMakeVisible(autostart);
    }

    // Status next to each device caption: green = running, red = missing, off or failed to open
    void setStatus(int i, bool ok, const juce::String& why)
    {
        static const char* caps[] { "Micro", "Vers Discord (CABLE Input)", "Casque" };
        juce::Label* labels[] { &micCap, &outCap, &monCap };
        const auto t = (tx(caps[i]) + tx("  ●  ") + why).toUpperCase();
        if (labels[i]->getText() != t) labels[i]->setText(t, juce::dontSendNotification);
        labels[i]->setColour(juce::Label::textColourId, ok ? juce::Colour(0xff3ddc84) : hot);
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
        hint.setText(cable ? tx("Discord, jeux, OBS : laisse leur micro sur « Par défaut », Visxeur est le micro de Windows.")
                           : tx("Pour que Discord t'entende : installe VB-CABLE, relance, puis choisis « CABLE Input » ci-dessus."),
                     juce::dontSendNotification);
        hint.setColour(juce::Label::textColourId, cable ? muted : juce::Colour(0xffffb545));
        link.setVisible(!cable);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(18, 12);
        auto top = r.removeFromTop(48);
        reset.setBounds(top.removeFromRight(130).withSizeKeepingCentre(130, 36).translated(0, 8));
        top.removeFromRight(8);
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
        if (link.isVisible()) link.setBounds(h.removeFromRight(250));
        hint.setBounds(h);
    }

    juce::Label micCap, outCap, monCap, hint;
    juce::ComboBox mic, out, mon;
    Pill autostart, reset;
    juce::HyperlinkButton link;
    std::function<void()> onDevicesChanged, onReset, onInstallCable;
    bool silent = false;
};

struct MixPage : juce::Component
{
    explicit MixPage(vx::Mixer& m) : master(m)
    {
        for (int i = 0; i < vx::kStrips; ++i)
        {
            strips[i] = std::make_unique<StripView>(m.strips[i], i);
            addAndMakeVisible(*strips[i]);
            pads[i] = std::make_unique<IntelliPad>(m.strips[i], i);
            addAndMakeVisible(*pads[i]);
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
        master.setBounds(r.removeFromRight(170));
        r.removeFromRight(16);
        for (auto& s : strips)
        {
            s->setBounds(r.removeFromLeft(160));
            r.removeFromLeft(14);
        }
        r.removeFromLeft(2);
        const int pw = (r.getWidth() - 14 * (vx::kStrips - 1)) / vx::kStrips;
        for (auto& p : pads)
        {
            p->setBounds(r.removeFromLeft(pw));
            r.removeFromLeft(14);
        }
    }

    std::unique_ptr<StripView> strips[vx::kStrips];
    std::unique_ptr<IntelliPad> pads[vx::kStrips];
    MasterView master;
};

// ---------------------------------------------------------------- Sortie

// Devices, and the Windows default output: the PC's own sound (Spotify, games, notifications) must go to the
// headphones, not into CABLE Input (VB-CABLE makes itself the default when installed).
struct OutPage : juce::Component
{
    OutPage() : fixBtn(tx("Tout régler maintenant")), autoBtn("Automatique", Pill::Look::grad),
                soundBtn(tx("Paramètres son de Windows"))
    {
        addAndMakeVisible(toolbar);
        addAndMakeVisible(pcCard);
        addAndMakeVisible(routeCard);
        momentary(fixBtn);
        momentary(soundBtn);
        fixBtn.onClick = [this] { if (onFix) onFix(); };
        autoBtn.onClick = [this] { if (onAuto) onAuto(autoBtn.getToggleState()); };
        autoBtn.setTooltip(tx("Garder tout seul : son du PC sur le casque, et Visxeur comme micro de Windows"));
        soundBtn.onClick = [] { juce::URL("ms-settings:sound").launchInDefaultBrowser(); };
        styleLabel(pcTitle, 16.0f, text, true);
        pcTitle.setText(tx("Partout dans Windows"), juce::dontSendNotification);
        styleLabel(pcStatus, 14.0f, muted, true);
        styleLabel(micStatus, 14.0f, muted, true);
        styleLabel(pcNote, 13.0f, muted);
        pcNote.setText(tx("Le casque reçoit tout le son du PC (Spotify, jeux, notifications), et ta voix traitée par Visxeur "
                          "devient le micro de Windows : Discord, jeux, OBS, navigateur l'utilisent sans rien régler."),
                       juce::dontSendNotification);
        styleLabel(routeTitle, 16.0f, text, true);
        routeTitle.setText(tx("Le trajet du son"), juce::dontSendNotification);
        static const char* lines[] {
            "Ton micro  ›  Visxeur (effets, voix, soundboard)  ›  CABLE Input  ›  micro de Windows « CABLE Output » (Discord, jeux…)",
            "Spotify, jeux, notifications  ›  Windows  ›  Casque",
            "S'écouter (bouton en haut, touche F)  ›  ta voix traitée  ›  Casque" };
        for (int i = 0; i < 3; ++i)
        {
            styleLabel(route[i], 14.0f, i == 0 ? text : muted);
            route[i].setText(tx(lines[i]), juce::dontSendNotification);
            routeCard.addAndMakeVisible(route[i]);
        }
        for (auto* c : std::initializer_list<juce::Component*> { &pcTitle, &pcStatus, &micStatus, &pcNote, &fixBtn, &autoBtn, &soundBtn })
            pcCard.addAndMakeVisible(c);
        routeCard.addAndMakeVisible(routeTitle);
    }

    void setPcStatus(const juce::String& windowsOut, const juce::String& casque, const juce::String& windowsIn, const juce::String& micVx)
    {
        juce::String m = micVx.isEmpty() ? tx("Micro : installe VB-CABLE et choisis « CABLE Input » ci-dessus pour que Visxeur soit ton micro partout.")
                       : windowsIn == micVx ? tx("✓  Micro de Windows : Visxeur (« ") + micVx + tx(" »), dans toutes les applis")
                                            : tx("Micro de Windows : « ") + windowsIn + tx(" », pas Visxeur : tes applis entendent ta voix brute.");
        if (micStatus.getText() != m) micStatus.setText(m, juce::dontSendNotification);
        micStatus.setColour(juce::Label::textColourId, micVx.isNotEmpty() && windowsIn == micVx ? cyan : juce::Colour(0xffffb545));
        const bool micOk = micVx.isEmpty() || windowsIn == micVx;
        juce::String t;
        juce::Colour c = muted;
        if (windowsOut.isEmpty()) t = tx("Sortie de Windows illisible : vérifie-la dans les paramètres son.");
        else if (windowsOut == casque) { t = tx("✓  Le son du PC sort sur « ") + casque + tx(" »"); c = cyan; }
        else if (windowsOut.containsIgnoreCase("CABLE"))
        {
            t = tx("Attention : le son du PC part dans « ") + windowsOut + tx(" ». Tu ne l'entends pas et Discord l'entend.");
            c = juce::Colour(0xffffb545);
        }
        else t = tx("Le son du PC sort sur « ") + windowsOut + tx(" », pas sur le casque choisi ici.");
        if (pcStatus.getText() != t) pcStatus.setText(t, juce::dontSendNotification);
        pcStatus.setColour(juce::Label::textColourId, c);
        const bool allOk = windowsOut == casque && micOk;
        fixBtn.setEnabled(!allOk);
        fixBtn.setAlpha(allOk ? 0.5f : 1.0f);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        toolbar.setBounds(r.removeFromTop(108));
        r.removeFromTop(16);
        pcCard.setBounds(r.removeFromTop(228));
        r.removeFromTop(16);
        routeCard.setBounds(r.removeFromTop(170));

        auto p = pcCard.getLocalBounds().reduced(24, 20);
        pcTitle.setBounds(p.removeFromTop(24));
        p.removeFromTop(8);
        pcStatus.setBounds(p.removeFromTop(24));
        micStatus.setBounds(p.removeFromTop(24));
        p.removeFromTop(6);
        pcNote.setBounds(p.removeFromTop(40));
        p.removeFromTop(12);
        auto row = p.removeFromTop(40);
        fixBtn.setBounds(row.removeFromLeft(230));
        row.removeFromLeft(10);
        autoBtn.setBounds(row.removeFromLeft(150));
        row.removeFromLeft(10);
        soundBtn.setBounds(row.removeFromLeft(240));

        auto q = routeCard.getLocalBounds().reduced(24, 20);
        routeTitle.setBounds(q.removeFromTop(24));
        q.removeFromTop(12);
        for (auto& l : route) { l.setBounds(q.removeFromTop(26)); q.removeFromTop(6); }
    }

    Toolbar toolbar;
    Card pcCard, routeCard;
    juce::Label pcTitle, pcStatus, micStatus, pcNote, routeTitle, route[3];
    Pill fixBtn, autoBtn, soundBtn;
    std::function<void()> onFix;
    std::function<void(bool)> onAuto;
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
    explicit FxPage(vx::Mixer& m) : mixer(m), gate("Porte"), comp("Compresseur"), denoise("Antibruit")
    {
        denoise.addKnob(std::make_unique<Knob>(tx("Intensité"), 0.0, 1.0, 0.05, 1.0,
                                               [](double v) { return juce::String((int) std::round(v * 100.0)) + " %"; }));
        denoise.bind(m.nrOn, { &m.nrAmount });  // every input: see vx::Mixer
        denoise.head.title.setTooltip(tx("Réseau neuronal RNNoise : garde ta voix, enlève ventilo, clavier, bruits de fond"));
        addAndMakeVisible(denoise);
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
        const int h = (r.getHeight() - 24) / 3;
        denoise.setBounds(r.removeFromTop(h));
        r.removeFromTop(12);
        gate.setBounds(r.removeFromTop(h));
        r.removeFromTop(12);
        comp.setBounds(r);
    }

    vx::Mixer& mixer;
    ChannelPicker picker;
    EqCard eq;
    ModCard gate, comp, denoise;
    int channel = 0;
};

// ---------------------------------------------------------------- Soundboard

struct Pad : juce::Component
{
    Pad(int i, const vx::Clip& c, int keyCode) : index(i), del(tx("×"))
    {
        name = c.name;
        meta = juce::String(c.seconds(), 1) + " s";
        momentary(del);
        del.setTooltip("Supprimer ce son");
        del.onClick = [this] { if (onDelete) onDelete(); };
        addAndMakeVisible(del);
        momentary(key);
        key.setTooltip(tx("Choisir la touche qui joue ce son, même en jeu (Échap = retirer la touche)"));
        key.onClick = [this] { if (onBind) onBind(); };
        setKey(keyCode);
        addAndMakeVisible(key);
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }

    void paint(juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced(6.0f);
        juce::Path shape;
        shape.addRoundedRectangle(r, 22.0f);
        if (playing) glow(g, shape, magenta.withAlpha(0.55f), 18);
        if (locked) g.setOpacity(0.45f);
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
        g.drawText(playing ? tx("● lecture") : locked ? tx("Premium · son verrouillé") : meta,
                   r.reduced(14.0f).withTrimmedRight(84.0f).removeFromBottom(18.0f), juce::Justification::centredLeft, true);
    }

    void setKey(int code)
    {
        key.setButtonText(code > 0 ? juce::KeyPress(code).getTextDescription().toUpperCase() : tx("+ Touche"));
        key.setToggleState(code > 0, juce::dontSendNotification);
    }

    void resized() override
    {
        del.setBounds(getWidth() - 40, 12, 28, 28);
        key.setBounds(getWidth() - 96, getHeight() - 40, 80, 26);
    }
    void mouseEnter(const juce::MouseEvent&) override { over = true; repaint(); }
    void mouseExit(const juce::MouseEvent&) override { over = false; repaint(); }
    void mouseUp(const juce::MouseEvent& e) override { if (e.mouseWasClicked() && onPlay) onPlay(); }

    int index;
    juce::String name, meta;
    Pill del, key { "", Pill::Look::chan };
    bool playing = false, over = false, locked = false;
    std::function<void()> onPlay, onDelete, onBind;
};

struct BoardPage : juce::Component, juce::FileDragAndDropTarget
{
    BoardPage(vx::Soundboard& b, juce::PropertiesFile& p, std::function<double()> rateFn)
        : board(b), props(p), rate(std::move(rateFn)), importBtn("Importer"), testBtn("Test micro 5 s"), stopBtn(tx("Tout arrêter"))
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
        {
            if (limit >= 0 && board.size() >= limit)
            {
                err = tx("Version gratuite : ") + juce::String(limit) + tx(" sons maximum. Premium = sons illimités.");
                if (onLocked) onLocked(err);
                break;
            }
            if (board.import(juce::File(p), err)) ++ok;
        }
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
        keys.assign((size_t) board.size(), 0);
        held.assign((size_t) board.size(), true);  // a key already down when the page is built does not fire
        capturing = -1;
        for (int i = 0; i < board.size(); ++i)
        {
            keys[(size_t) i] = props.getIntValue(bindKey(i), 0);
            auto p = std::make_unique<Pad>(i, board.clip(i), keys[(size_t) i]);
            p->locked = limit >= 0 && i >= limit;
            p->onPlay = [this, i] { trigger(i); };
            p->onBind = [this, i] { startCapture(i); };
            juce::Component::SafePointer<BoardPage> self(this);
            p->onDelete = [this, i, self]
            {
                props.removeValue(bindKey(i));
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

    // Binds are saved per file name, so they follow the sound across restarts and reordering
    juce::String bindKey(int i) const { return "bind/" + board.clip(i).file.getFileName(); }

    void startCapture(int i)
    {
        if (capturing >= 0 && capturing < (int) pads.size()) pads[(size_t) capturing]->setKey(keys[(size_t) capturing]);
        capturing = i;
        pads[(size_t) i]->key.setButtonText(tx("Appuie…"));
        setWantsKeyboardFocus(true);
        grabKeyboardFocus();
        msg.setColour(juce::Label::textColourId, cyan);
        msg.setText(tx("Appuie sur la touche pour « ") + board.clip(i).name + tx(" » · Échap pour retirer"), juce::dontSendNotification);
    }

    bool keyPressed(const juce::KeyPress& k) override
    {
        if (capturing < 0 || capturing >= (int) pads.size()) return false;
        const int i = std::exchange(capturing, -1);
        const int code = k == juce::KeyPress::escapeKey ? 0 : k.getKeyCode();
        keys[(size_t) i] = code;
        held[(size_t) i] = true;
        if (code > 0) props.setValue(bindKey(i), code); else props.removeValue(bindKey(i));
        props.saveIfNeeded();
        pads[(size_t) i]->setKey(code);
        msg.setColour(juce::Label::textColourId, muted);
        msg.setText(code > 0 ? tx("Touche ") + pads[(size_t) i]->key.getButtonText() + tx(" liée à « ") + board.clip(i).name + tx(" »")
                             : tx("Touche retirée"), juce::dontSendNotification);
        return true;
    }

    // 30 Hz from the main timer, focused or not: a bound key plays its sound even while a game has the focus.
    // The low 16 bits of a JUCE key code are the Windows virtual key.
    void pollKeys()
    {
        for (size_t i = 0; i < keys.size(); ++i)
        {
            if (keys[i] <= 0 || (int) i == capturing) continue;
            const bool down = vx::keyDown(keys[i] & 0xffff);
            if (down && !held[i]) trigger((int) i);
            held[i] = down;
        }
    }

    bool isBound(int keyCode) const { return keyCode > 0 && std::find(keys.begin(), keys.end(), keyCode) != keys.end(); }

    void trigger(int i)
    {
        if (limit >= 0 && i >= limit) { if (onLocked) onLocked(tx("Ce son est au-delà des ") + juce::String(limit) + tx(" sons de la version gratuite.")); }
        else if (i < board.size()) board.toggle(i);
    }

    // -1 = unlimited (Premium)
    void setLimit(int l)
    {
        if (l == limit) return;
        limit = l;
        if (l >= 0) for (int i = l; i < board.size(); ++i) if (board.isPlaying(i)) board.toggle(i);
        rebuild();
    }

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
    juce::PropertiesFile& props;
    std::function<double()> rate;
    std::vector<int> keys;
    std::vector<bool> held;
    int capturing = -1;
    Pill importBtn, testBtn, stopBtn;
    juce::Label volLabel, volVal, msg, empty;
    juce::Slider vol;
    juce::Viewport view;
    juce::Component grid;
    std::vector<std::unique_ptr<Pad>> pads;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<int> drop;
    bool dragOver = false;
    int limit = -1;
    std::function<void(const juce::String&)> onLocked;
};

// ---------------------------------------------------------------- Voix

struct VoicePage : juce::Component
{
    struct Preset { const char* label; int semis; bool uhq; };
    static constexpr int kFreeSemis = -5;  // "Grave", the only voice in the free version

    explicit VoicePage(vx::Mixer& m)
        : mixer(m), knob("Hauteur", -12.0, 12.0, 1.0, 0.0, [](double v)
          {
              const int s = (int) std::round(v);
              return s == 0 ? tx("Hauteur normale") : (s > 0 ? "+" : "") + juce::String(s) + tx(" demi-tons");
          }, 132)
    {
        addAndMakeVisible(panel);
        head.init(panel, "Modificateur de voix");
        head.bind(m.voiceOn);
        head.onToggle = [this](bool) { sync(); };
        panel.addAndMakeVisible(knob);
        knob.bind(&m.voiceSemis);
        static const Preset list[] { { "Normal", 0, false }, { "Grave", kFreeSemis, false }, { "Monstre", -10, false },
                                     { "Aigu", 5, false }, { "Chipmunk", 9, false }, { "UHQ", 0, true } };
        for (auto& pr : list)
        {
            auto p = std::make_unique<Pill>(pr.label, Pill::Look::chan);
            const Preset preset = pr;
            p->onClick = [this, preset] { choose(preset); };
            if (preset.uhq) p->setTooltip(tx("Voix saturée façon micro UHQ, tous les bruits autour coupés"));
            panel.addAndMakeVisible(*p);
            presets.push_back({ std::move(p), preset });
        }
        knob.onChange = [this](double) { mixer.uhq.store(false); sync(); };
        styleLabel(note, 13.0f, muted, false, juce::Justification::centred);
        note.setText(tx("S'applique en direct à ton micro, partout (Discord, jeux…) et dans le casque avec « S'écouter ». "
                       "UHQ : voix saturée, bruits coupés."),
                     juce::dontSendNotification);
        panel.addAndMakeVisible(note);
        styleLabel(free, 13.0f, juce::Colour(0xffffb545), true, juce::Justification::centred);
        free.setText(tx("Version gratuite : voix Grave uniquement · les autres voix, UHQ et le réglage fin sont Premium"), juce::dontSendNotification);
        panel.addChildComponent(free);
        sync();
    }

    bool allowed(const Preset& p) const { return premium || (!p.uhq && (p.semis == 0 || p.semis == kFreeSemis)); }

    void choose(const Preset& p)
    {
        if (!allowed(p))
        {
            sync();
            if (onLocked) onLocked(tx("Cette voix est réservée au Premium. En gratuit : voix Grave."));
            return;
        }
        knob.slider.setValue(p.semis, juce::sendNotificationSync);
        mixer.uhq.store(p.uhq);
        const bool on = p.uhq || p.semis != 0;  // picking a voice switches the effect on, "Normal" switches it off
        mixer.voiceOn.store(on);
        head.set(on);
        sync();
    }

    void sync()
    {
        const int v = (int) std::round(knob.slider.getValue());
        const bool uhq = mixer.uhq.load(), on = mixer.voiceOn.load();
        for (auto& [pill, pr] : presets)
        {
            const bool active = pr.uhq ? (uhq && on) : (!uhq && pr.semis == v && (on || pr.semis == 0));
            pill->setToggleState(active, juce::dontSendNotification);
            pill->setAlpha(allowed(pr) ? 1.0f : 0.45f);
        }
    }

    // Free: knob locked, only Normal and Grave (the caller already clamped the stored values)
    void setPremium(bool p)
    {
        premium = p;
        knob.setEnabled(p);
        knob.setAlpha(p ? 1.0f : 0.6f);
        knob.bind(&mixer.voiceSemis);
        head.set(mixer.voiceOn.load());
        free.setVisible(!p);
        sync();
    }

    void resized() override
    {
        auto p = getLocalBounds().withSizeKeepingCentre(juce::jmin(760, getWidth()), juce::jmin(470, getHeight()));
        panel.setBounds(p.withY(4));
        auto r = panel.getLocalBounds().reduced(28, 24);
        head.layout(r.removeFromTop(34));
        r.removeFromTop(16);
        knob.setBounds(r.removeFromTop(176).withSizeKeepingCentre(220, 176));
        r.removeFromTop(18);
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
        r.removeFromTop(6);
        free.setBounds(r.removeFromTop(20));
    }

    vx::Mixer& mixer;
    Card panel;
    PowerHead head;
    Knob knob;
    std::vector<std::pair<std::unique_ptr<Pill>, Preset>> presets;
    juce::Label note, free;
    bool premium = true;
    std::function<void(const juce::String&)> onLocked;
};

// ---------------------------------------------------------------- Forum

inline const juce::Colour ceoRed { 0xffff2b2b }, premiumGold { 0xffffd23f };

// Small crown, the Premium prefix
inline void drawCrown(juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    juce::Path p;
    const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();
    p.startNewSubPath(x, y + h * 0.85f);
    p.lineTo(x, y + h * 0.25f);
    p.lineTo(x + w * 0.3f, y + h * 0.55f);
    p.lineTo(x + w * 0.5f, y);
    p.lineTo(x + w * 0.7f, y + h * 0.55f);
    p.lineTo(x + w, y + h * 0.25f);
    p.lineTo(x + w, y + h * 0.85f);
    p.closeSubPath();
    g.setColour(c);
    g.fillPath(p);
    g.fillRect(x, y + h * 0.9f, w, h * 0.1f);
}

// Author with rank: CEO in thick red, Premium in gold with a crown prefix, others grey
inline void drawAuthor(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& name, const juce::String& rank)
{
    if (rank == "ceo")
    {
        const auto t = "CEO  " + name;
        g.setColour(ceoRed);
        g.setFont(font(15.0f, true).withExtraKerningFactor(0.02f));
        g.drawText(t, r, juce::Justification::centredLeft, true);
        g.drawText(t, r.translated(0.6f, 0.0f), juce::Justification::centredLeft, true);  // extra weight
    }
    else if (rank == "premium")
    {
        drawCrown(g, r.removeFromLeft(16.0f).withSizeKeepingCentre(16.0f, 12.0f), premiumGold);
        r.removeFromLeft(6.0f);
        g.setColour(premiumGold);
        g.setFont(font(15.0f, true));
        g.drawText(name, r, juce::Justification::centredLeft, true);
    }
    else
    {
        g.setColour(muted);
        g.setFont(font(15.0f));
        g.drawText(name, r, juce::Justification::centredLeft, true);
    }
}

// Round icon button that draws a trash can; used by the CEO to remove a config
struct TrashButton : juce::Button
{
    TrashButton() : juce::Button("Supprimer") { setClickingTogglesState(false); }
    void paintButton(juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced(3.0f);
        g.setColour(hot.withAlpha(down ? 0.32f : over ? 0.22f : 0.14f));
        g.fillRoundedRectangle(r, r.getHeight() * 0.5f);
        g.setColour(hot.withAlpha(over ? 0.9f : 0.6f));
        g.drawRoundedRectangle(r, r.getHeight() * 0.5f, 1.0f);
        auto c = r.getCentre();
        const float w = 11.0f, h = 12.0f;
        juce::Rectangle<float> body(c.x - w / 2, c.y - h / 2 + 2.0f, w, h - 2.0f);
        g.setColour(hot);
        g.drawRoundedRectangle(body, 1.5f, 1.4f);                              // can
        g.drawLine(c.x - w / 2 - 2.0f, body.getY(), c.x + w / 2 + 2.0f, body.getY(), 1.4f);  // lid
        g.drawLine(c.x - 2.0f, body.getY() - 3.0f, c.x + 2.0f, body.getY() - 3.0f, 1.4f);    // handle
        for (float dx : { -3.0f, 0.0f, 3.0f }) g.drawLine(c.x + dx, body.getY() + 3.0f, c.x + dx, body.getBottom() - 2.0f, 1.0f);  // ribs
    }
    std::function<void()> onPress;
};

struct ForumItem : juce::Component
{
    explicit ForumItem(const juce::var& c) : installBtn("Installer", Pill::Look::grad)
    {
        id = (int) c["id"];
        title = c["titre"].toString();
        author = c["auteur"].toString();
        rank = c["rang"].toString();
        sound = c["type"].toString() == "soundboard";
        const auto when = juce::Time((juce::int64) (double) c["cree"]);
        const auto tail = juce::String("   ·   ") + juce::String((int) c["installs"]) + tx(" installation(s)   ·   ") + when.formatted("%d/%m/%Y");
        info = sound ? tx("Soundboard   ·   ") + juce::String((int) c["sons"]) + tx(" son(s)") + tail
                     : tx("Micro : ") + (c["micro"].toString().isNotEmpty() ? c["micro"].toString() : juce::String("?"))
                       + tx("   ·   Casque : ") + (c["casque"].toString().isNotEmpty() ? c["casque"].toString() : juce::String("?")) + tail;
        momentary(installBtn);
        installBtn.setToggleState(true, juce::dontSendNotification);  // filled gradient look
        installBtn.onClick = [this] { if (onInstall) onInstall(id, title, sound); };
        delBtn.setTooltip(tx("Supprimer cette config"));
        delBtn.onClick = [this] { if (onDelete) onDelete(id, title); };
        addAndMakeVisible(installBtn);
        addChildComponent(delBtn);
        delBtn.setVisible((bool) c["supprimable"]);
    }

    void paint(juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced(2.0f, 6.0f);
        paintCard(g, r);
        auto t = r.reduced(22.0f, 14.0f).withTrimmedRight(260.0f);
        g.setColour(text);
        g.setFont(font(17.0f, true));
        g.drawText(title, t.removeFromTop(24.0f), juce::Justification::centredLeft, true);
        drawAuthor(g, t.removeFromTop(22.0f), author, rank);
        g.setColour(muted);
        g.setFont(font(12.5f));
        g.drawText(info, t.removeFromTop(20.0f), juce::Justification::centredLeft, true);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(20, 0);
        installBtn.setBounds(r.removeFromRight(120).withSizeKeepingCentre(120, 38));
        r.removeFromRight(8);
        delBtn.setBounds(r.removeFromRight(44).withSizeKeepingCentre(40, 40));
    }

    int id = 0;
    bool sound = false;
    juce::String title, author, rank, info;
    Pill installBtn;
    TrashButton delBtn;
    std::function<void(int, juce::String, bool)> onInstall;
    std::function<void(int, juce::String)> onDelete;
};

// Everyone reads; Premium (and the CEO) share their config with "Config" and install the others'
struct ForumPage : juce::Component
{
    ForumPage() : shareBtn("Config", Pill::Look::grad), soundBtn("Soundboard", Pill::Look::grad), reloadBtn("Actualiser")
    {
        styleLabel(heading, 22.0f, text, true);
        heading.setText("Forum", juce::dontSendNotification);
        styleLabel(sub, 13.0f, muted);
        sub.setText(tx("Les réglages et les soundboards partagés par la communauté. Publier et installer : Premium."), juce::dontSendNotification);
        styleLabel(status, 14.0f, muted, false, juce::Justification::centred);
        for (auto* b : { &shareBtn, &soundBtn, &reloadBtn }) momentary(*b);
        shareBtn.setTooltip(tx("Partager ta config (titre, micro, casque et tous tes réglages)"));
        soundBtn.setTooltip(tx("Partager ta soundboard (10 sons max, 8 Mo au total)"));
        shareBtn.onClick = [this] { if (onShare) onShare(false); };
        soundBtn.onClick = [this] { if (onShare) onShare(true); };
        reloadBtn.onClick = [this] { if (onReload) onReload(); };
        view.setViewedComponent(&list, false);
        view.setScrollBarsShown(true, false);
        view.setScrollBarThickness(8);
        for (auto* c : std::initializer_list<juce::Component*> { &heading, &sub, &shareBtn, &soundBtn, &reloadBtn, &view, &status })
            addAndMakeVisible(c);
        setStatus(tx("Chargement…"));
    }

    void setStatus(const juce::String& t) { status.setText(t, juce::dontSendNotification); status.setVisible(t.isNotEmpty()); }

    void setItems(const juce::var& configs)
    {
        items.clear();
        if (auto* arr = configs.getArray())
            for (auto& c : *arr)
            {
                auto it = std::make_unique<ForumItem>(c);
                it->onInstall = [this](int i, juce::String t, bool snd) { if (onInstall) onInstall(i, t, snd); };
                it->onDelete = [this](int i, juce::String t) { if (onDelete) onDelete(i, t); };
                list.addAndMakeVisible(*it);
                items.push_back(std::move(it));
            }
        setStatus(items.empty() ? tx("Rien pour l'instant. Sois le premier à partager ta config ou ta soundboard.") : juce::String());
        layoutItems();
    }

    void setPremium(bool p)
    {
        shareBtn.setAlpha(p ? 1.0f : 0.55f);
        soundBtn.setAlpha(p ? 1.0f : 0.55f);
        for (auto& it : items) it->installBtn.setAlpha(p ? 1.0f : 0.55f);
        premium = p;
    }

    void resized() override
    {
        auto r = getLocalBounds();
        auto top = r.removeFromTop(64);
        reloadBtn.setBounds(top.removeFromRight(130).withSizeKeepingCentre(130, 40));
        top.removeFromRight(8);
        shareBtn.setBounds(top.removeFromRight(130).withSizeKeepingCentre(130, 40));
        top.removeFromRight(8);
        soundBtn.setBounds(top.removeFromRight(130).withSizeKeepingCentre(130, 40));
        heading.setBounds(top.removeFromTop(34));
        sub.setBounds(top);
        r.removeFromTop(12);
        view.setBounds(r);
        status.setBounds(r.removeFromTop(60));
        layoutItems();
    }

    void layoutItems()
    {
        const int w = juce::jmax(300, view.getWidth() - 12), h = 104;
        for (size_t i = 0; i < items.size(); ++i) items[i]->setBounds(0, (int) i * h, w, h);
        list.setSize(w, (int) items.size() * h);
        setPremium(premium);
    }

    juce::Label heading, sub, status;
    Pill shareBtn, soundBtn, reloadBtn;
    juce::Viewport view;
    juce::Component list;
    std::vector<std::unique_ptr<ForumItem>> items;
    bool premium = false;
    std::function<void(bool)> onShare;  // true = soundboard
    std::function<void()> onReload;
    std::function<void(int, juce::String, bool)> onInstall;
    std::function<void(int, juce::String)> onDelete;
};

// ---------------------------------------------------------------- Liquid glass dialog

// Modal dialog drawn inside the window: frosted (blurred) copy of what is behind, glass tint, light sheen,
// neon rim. Result: 1 for the first button, 2 for the second..., 0 for Escape.
struct GlassDialog : juce::Component
{
    using Fields = std::vector<std::pair<juce::String, juce::String>>;  // caption, initial text

    GlassDialog(juce::Component& host, const juce::String& title, const juce::String& message,
                const juce::StringArray& buttons, const Fields& fields)
    {
        // Frosted backdrop: shrink, blur, and draw it back stretched (cheap, and smoother than a full-size blur)
        const auto snap = host.createComponentSnapshot(host.getLocalBounds(), true, 1.0f);
        frosted = snap.rescaled(juce::jmax(1, snap.getWidth() / 8), juce::jmax(1, snap.getHeight() / 8), juce::Graphics::mediumResamplingQuality);
        juce::ImageConvolutionKernel k(7);
        k.createGaussianBlur(2.2f);
        k.applyToImage(frosted, frosted, frosted.getBounds());
        k.applyToImage(frosted, frosted, frosted.getBounds());

        styleLabel(titleL, 21.0f, text, true, juce::Justification::centred);
        titleL.setText(title, juce::dontSendNotification);
        styleLabel(msgL, 14.0f, juce::Colours::white.withAlpha(0.78f), false, juce::Justification::centredTop);
        msgL.setText(message, juce::dontSendNotification);
        msgL.setMinimumHorizontalScale(1.0f);
        addAndMakeVisible(titleL);
        addAndMakeVisible(msgL);
        for (auto& [caption, value] : fields)
        {
            auto cap = std::make_unique<juce::Label>();
            styleLabel(*cap, 12.0f, muted, true);
            cap->setText(caption.toUpperCase(), juce::dontSendNotification);
            auto ed = std::make_unique<juce::TextEditor>();
            ed->setFont(font(15.0f));
            ed->setText(value, false);
            ed->setIndents(14, 9);
            ed->setColour(juce::TextEditor::backgroundColourId, juce::Colours::white.withAlpha(0.06f));
            ed->setColour(juce::TextEditor::outlineColourId, juce::Colours::white.withAlpha(0.16f));
            ed->setColour(juce::TextEditor::focusedOutlineColourId, cyan.withAlpha(0.8f));
            ed->setColour(juce::TextEditor::textColourId, text);
            ed->setColour(juce::TextEditor::highlightColourId, magenta.withAlpha(0.35f));
            ed->setColour(juce::CaretComponent::caretColourId, cyan);
            ed->onReturnKey = [this] { finish(1); };
            ed->onEscapeKey = [this] { finish(0); };
            addAndMakeVisible(*cap);
            addAndMakeVisible(*ed);
            captions.push_back(std::move(cap));
            editors.push_back(std::move(ed));
        }
        for (int i = 0; i < buttons.size(); ++i)
        {
            auto b = std::make_unique<Pill>(buttons[i], i == 0 ? Pill::Look::grad : Pill::Look::plain);
            momentary(*b);
            b->setToggleState(i == 0, juce::dontSendNotification);  // main action filled
            b->onClick = [this, i] { finish(i + 1); };
            addAndMakeVisible(*b);
            btns.push_back(std::move(b));
        }
        setWantsKeyboardFocus(true);
        // Message height from its wrapped width
        const float w = (float) kWidth - 64.0f;
        juce::GlyphArrangement ga;
        ga.addJustifiedText(font(14.0f), message, 0.0f, 0.0f, w, juce::Justification::centred);
        msgH = message.isEmpty() ? 0 : (int) std::ceil(ga.getBoundingBox(0, -1, true).getHeight()) + 6;
        panelH = 30 + 30 + 10 + msgH + (int) editors.size() * 64 + 22 + 44 + 28;
        setBounds(host.getLocalBounds());
    }

    static constexpr int kWidth = 480;

    std::shared_ptr<juce::StringArray> values = std::make_shared<juce::StringArray>();

    void finish(int r)
    {
        values->clear();
        for (auto& e : editors) values->add(e->getText().trim());
        exitModalState(r);
    }

    bool keyPressed(const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey) { finish(0); return true; }
        if (k == juce::KeyPress::returnKey) { finish(1); return true; }
        return false;
    }

    juce::Rectangle<float> panel() const
    {
        return getLocalBounds().toFloat().withSizeKeepingCentre((float) kWidth, (float) panelH).translated(0.0f, -10.0f);
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colours::black.withAlpha(0.45f));
        const auto r = panel();
        const float rad = 30.0f;
        juce::Path shape;
        shape.addRoundedRectangle(r, rad);
        juce::DropShadow(juce::Colours::black.withAlpha(0.7f), 40, { 0, 14 }).drawForPath(g, shape);
        glow(g, shape, magenta.withAlpha(0.18f), 30);
        {
            juce::Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(shape);
            g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
            g.drawImage(frosted, getLocalBounds().toFloat());
            // tint: dark glass, a touch of the brand colours bleeding through
            g.setGradientFill(juce::ColourGradient(juce::Colour(0x8c14141e), r.getX(), r.getY(), juce::Colour(0xb006060b), r.getX(), r.getBottom(), false));
            g.fillRect(r);
            g.setGradientFill(juce::ColourGradient(magenta.withAlpha(0.10f), r.getX(), r.getY(), juce::Colours::transparentBlack, r.getCentreX(), r.getCentreY(), true));
            g.fillRect(r);
            g.setGradientFill(juce::ColourGradient(cyan.withAlpha(0.08f), r.getRight(), r.getBottom(), juce::Colours::transparentBlack, r.getCentreX(), r.getCentreY(), true));
            g.fillRect(r);
            // liquid sheen across the top
            juce::Path sheen;
            sheen.addEllipse(r.getX() - r.getWidth() * 0.1f, r.getY() - r.getHeight() * 0.55f, r.getWidth() * 1.2f, r.getHeight() * 0.85f);
            g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.13f), r.getCentreX(), r.getY(),
                                                   juce::Colours::white.withAlpha(0.0f), r.getCentreX(), r.getY() + r.getHeight() * 0.3f, false));
            g.fillPath(sheen);
        }
        // inner light edge (bright on top, fading down) and neon rim
        g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.35f), r.getX(), r.getY(),
                                               juce::Colours::white.withAlpha(0.04f), r.getX(), r.getBottom(), false));
        g.drawRoundedRectangle(r.reduced(1.5f), rad - 1.5f, 1.2f);
        juce::ColourGradient rim(magenta.withAlpha(0.75f), r.getTopLeft(), cyan.withAlpha(0.6f), r.getBottomRight(), false);
        g.setGradientFill(rim);
        g.drawRoundedRectangle(r, rad, 1.3f);
    }

    void resized() override
    {
        auto r = panel().toNearestInt().reduced(32, 28);
        titleL.setBounds(r.removeFromTop(30));
        r.removeFromTop(10);
        msgL.setBounds(r.removeFromTop(msgH));
        for (size_t i = 0; i < editors.size(); ++i)
        {
            r.removeFromTop(8);
            captions[i]->setBounds(r.removeFromTop(16));
            editors[i]->setBounds(r.removeFromTop(38));
            r.removeFromTop(2);
        }
        r.removeFromTop(22);
        auto row = r.removeFromTop(44);
        const int bw = 150, total = bw * (int) btns.size() + 10 * ((int) btns.size() - 1);
        row = row.withSizeKeepingCentre(total, 44);
        for (auto& b : btns) { b->setBounds(row.removeFromLeft(bw)); row.removeFromLeft(10); }
    }

    void mouseDown(const juce::MouseEvent& e) override { if (!panel().contains(e.position)) finish(0); }

    juce::Image frosted;
    juce::Label titleL, msgL;
    std::vector<std::unique_ptr<juce::Label>> captions;
    std::vector<std::unique_ptr<juce::TextEditor>> editors;
    std::vector<std::unique_ptr<Pill>> btns;
    int msgH = 0, panelH = 200;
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
        const float h = r.getHeight(), lw = (r.getWidth() - 8.0f) / 6.0f, inner = h - 8.0f;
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

        static const char* names[] { "Mixeur", "Effets", "Sortie", "Soundboard", "Voix", "Forum" };
        for (int i = 0; i < 6; ++i)
        {
            g.setColour(i == selected ? dark : i == hover ? text : muted);
            g.setFont(font(13.5f, i == selected));
            g.drawText(names[i], juce::Rectangle<float>(r.getX() + 4.0f + (float) i * lw, r.getY() + 4.0f, lw, inner),
                       juce::Justification::centred, false);
        }
    }

    int tabAt(int x) const { return juce::jlimit(0, 5, (int) (((float) x - 10.0f) / (((float) getWidth() - 20.0f) / 6.0f))); }
    void mouseDown(const juce::MouseEvent& e) override { if (onSelect) onSelect(tabAt(e.x)); }
    void mouseMove(const juce::MouseEvent& e) override { if (tabAt(e.x) != hover) { hover = tabAt(e.x); repaint(); } }
    void mouseExit(const juce::MouseEvent&) override { hover = -1; repaint(); }
    int hover = -1;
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
    juce::LookAndFeel::setDefaultLookAndFeel(&ui::theme());  // dialogs and menus in the app's colours

    juce::PropertiesFile::Options opts;
    opts.applicationName = "VisxeurAudio";
    opts.folderName = "VisxeurAudio";
    opts.filenameSuffix = ".settings";
    opts.osxLibrarySubFolder = "Application Support";
    props = std::make_unique<juce::PropertiesFile>(opts);
    loadSettings();  // before the pages exist: they read their initial values from the mixer
    currentTab = juce::jlimit(0, 5, props->getIntValue("tab", 0));
    pcAuto = props->getBoolValue("pcAuto", true);
    board.loadSaved();
    logo = juce::ImageCache::getFromMemory(BinaryData::logo_png, BinaryData::logo_pngSize);

    ui::styleLabel(brand, 16.0f, ui::text, true);
    brand.setText("VISXEUR AUDIO", juce::dontSendNotification);
    brand.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(brand);

    listen.setToggleState(mixer.monitorOn.load(), juce::dontSendNotification);
    listen.setTooltip(tx("Entendre ta voix traitée dans le casque · raccourci F"));
    listen.onClick = [this] { mixer.monitorOn.store(listen.getToggleState()); };
    addAndMakeVisible(listen);

    account = std::make_unique<vx::Account>(*props);
    account->onChange = [this] { applyAccount(); };
    account->onMessage = [this](const juce::String& m) { dialog("Compte Visxeur", m, { "OK" }); };
    ui::momentary(accountBtn);
    accountBtn.onClick = [this] { accountMenu(); };
    addAndMakeVisible(accountBtn);

    // Leftover of the last in-app update (Windows lets a running exe be renamed, not deleted)
    juce::File::getSpecialLocation(juce::File::currentExecutableFile).getSiblingFile("VisxeurAudio.old.exe").deleteFile();
    ui::momentary(updateBtn);
    updateBtn.setTooltip(tx("Rechercher une mise à jour"));
    updateBtn.onClick = [this] { if (updateUrl.isNotEmpty()) downloadUpdate(updateUrl, updateVersion); else checkUpdate(true); };
    addAndMakeVisible(updateBtn);
    checkUpdate(false);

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

    createPages();

    // Restore the last devices; on first run send to "CABLE Input" if VB-CABLE is installed
    auto saved = juce::parseXML(props->getValue("audioDevices"));
    setAudioChannels(2, 2, saved.get());
    monitorDevice = props->getValue("monitorDevice");
    if (auto* type = deviceManager.getCurrentDeviceTypeObject())
    {
        const auto outs = type->getDeviceNames(false);
        if (monitorDevice.isEmpty() && type->getDefaultDeviceIndex(false) >= 0)
            monitorDevice = outs[type->getDefaultDeviceIndex(false)];
        if (monitorDevice.containsIgnoreCase("CABLE"))  // Windows default taken by VB-CABLE: real headphones instead
            for (auto& n : outs)
                if (!n.containsIgnoreCase("CABLE")) { monitorDevice = n; break; }
        auto setup = deviceManager.getAudioDeviceSetup();
        const auto before = setup;
        if (saved == nullptr)
            for (auto& n : outs)
                if (n.containsIgnoreCase("CABLE Input")) { setup.outputDeviceName = n; break; }
        // Once Visxeur is the Windows mic, "default input" is CABLE Output: that would loop our own output back in
        if (setup.inputDeviceName.isEmpty() || setup.inputDeviceName.containsIgnoreCase("CABLE"))
            for (auto& n : type->getDeviceNames(true))
                if (!n.containsIgnoreCase("CABLE")) { setup.inputDeviceName = n; break; }
        if (setup != before) deviceManager.setAudioDeviceSetup(setup, true);
    }
    openMonitor();
    refreshDeviceLists();
    routePcSound(false);

    startTimerHz(30);
}

// (Re)builds the four pages from the current mixer values: at start and after "Réinitialiser"
void MainComponent::createPages()
{
    mixPage = std::make_unique<ui::MixPage>(mixer);
    fxPage = std::make_unique<ui::FxPage>(mixer);
    outPage = std::make_unique<ui::OutPage>();
    boardPage = std::make_unique<ui::BoardPage>(board, *props, [this] { return rate; });
    voicePage = std::make_unique<ui::VoicePage>(mixer);
    forumPage = std::make_unique<ui::ForumPage>();
    addChildComponent(*forumPage);
    forumPage->onReload = [this] { forumRefresh(); };
    forumPage->onShare = [this](bool sound) { sound ? forumShareSound() : forumShare(); };
    forumPage->onInstall = [this](int id, juce::String title, bool sound) { sound ? forumInstallSound(id, title) : forumInstall(id, title); };
    forumPage->onDelete = [this](int id, juce::String title) { forumDelete(id, title); };
    addChildComponent(*mixPage);
    addChildComponent(*fxPage);
    addChildComponent(*outPage);
    addChildComponent(*boardPage);
    addChildComponent(*voicePage);
    outPage->autoBtn.setToggleState(pcAuto, juce::dontSendNotification);
    outPage->onAuto = [this](bool on) { pcAuto = on; saveSettings(); routePcSound(false); };
    outPage->onFix = [this] { routePcSound(true); };

    auto& tb = outPage->toolbar;
    tb.autostart.setToggleState(autostartEnabled(), juce::dontSendNotification);
    tb.autostart.onClick = [this] { setAutostart(outPage->toolbar.autostart.getToggleState()); };
    tb.onDevicesChanged = [this] { applyDevices(); };
    tb.onInstallCable = [this] { installCable(); };
    tb.onReset = mixPage->master.onReset = [this]
    {
        dialog(tx("Réinitialiser les paramètres ?"),
               tx("Volumes, effets, antibruit, égaliseur, voix et Intellipan reviennent à leurs valeurs par défaut. "
                  "Tes périphériques, tes sons et ton compte sont gardés."),
               { tx("Réinitialiser"), "Annuler" },
               [this](int r, const juce::StringArray&) { if (r == 1) resetSettings(); });
    };
    const auto locked = [this](const juce::String& why) { askPremium(why); };
    boardPage->onLocked = locked;
    voicePage->onLocked = locked;

    if (getWidth() > 0) resized();
    if (deviceManager.getCurrentDeviceTypeObject() != nullptr) { refreshDeviceLists(); routePcSound(false); }
    selectTab(currentTab);
    applyAccount();
}

void MainComponent::resetSettings()
{
    auto fresh = std::make_unique<vx::Mixer>();
    std::atomic<float> freshBoard { 0.0f };
    const auto now = floatParams(mixer, board.gainDb), def = floatParams(*fresh, freshBoard);
    for (size_t i = 0; i < now.size(); ++i) now[i].second->store(def[i].second->load());
    const auto nowB = boolParams(mixer), defB = boolParams(*fresh);
    for (size_t i = 0; i < nowB.size(); ++i) nowB[i].second->store(defB[i].second->load());
    saveSettings();
    createPages();
}

// One liquid-glass dialog for every message, question and form of the app
void MainComponent::dialog(const juce::String& title, const juce::String& message, const juce::StringArray& buttons,
                           std::function<void(int, const juce::StringArray&)> done,
                           const std::vector<std::pair<juce::String, juce::String>>& fields)
{
    // Deferred: a dialog opened from another one's answer is built once that one is gone (clean frosted backdrop)
    juce::Component::SafePointer<MainComponent> self(this);
    juce::MessageManager::callAsync([self, title, message, buttons, done, fields]
    {
        if (self == nullptr) return;
        auto* d = new ui::GlassDialog(*self, title, message, buttons, fields);
        auto values = d->values;
        self->addAndMakeVisible(d);
        d->enterModalState(true, juce::ModalCallbackFunction::create([done, values](int r) { if (done) done(r, *values); }), true);
        if (!d->editors.empty()) d->editors.front()->grabKeyboardFocus();
        else d->grabKeyboardFocus();
    });
}

// ---------------------------------------------------------------- Account and Premium

void MainComponent::applyAccount()
{
    const bool premium = account->premium();
    if (!premium)  // free: clamp what Premium allowed before (saved settings, expired role)
    {
        const float v = mixer.voiceSemis.load();
        if (v != 0.0f && v != (float) ui::VoicePage::kFreeSemis) mixer.voiceSemis.store((float) ui::VoicePage::kFreeSemis);
        mixer.uhq.store(false);
    }
    boardPage->setLimit(premium ? -1 : 3);
    forumPage->setPremium(premium);
    voicePage->setPremium(premium);
    accountBtn.setButtonText(account->busy() ? tx("Connexion…")
                             : !account->connected() ? juce::String("Se connecter")
                             : account->displayName() + (account->ceo() ? tx(" · CEO") : premium ? tx(" · Premium") : juce::String()));
    accountBtn.setToggleState(premium, juce::dontSendNotification);
    accountBtn.setTooltip(account->connected() ? "Mon compte Visxeur" : tx("Créer un compte ou se connecter (Google ou Discord)"));
}

void MainComponent::accountMenu()
{
    juce::PopupMenu m;
    m.setLookAndFeel(&ui::theme());
    if (!account->connected())
    {
        m.addItem(1, tx("Se connecter / créer un compte (Google ou Discord)"), !account->busy());
        m.addItem(4, tx("Passer Premium sur le Discord"));
    }
    else
    {
        m.addSectionHeader(account->displayName() + (account->ceo() ? tx(" · CEO, accès complet") : account->premium() ? tx(" · Premium ✓") : tx(" · Gratuit")));
        m.addItem(2, tx("Mon compte (lier Discord, Google)…"));
        if (!account->premium()) m.addItem(4, tx("Passer Premium sur le Discord"));
        m.addItem(3, tx("Actualiser le statut Premium"));
        m.addSeparator();
        m.addItem(5, tx("Se déconnecter"));
    }
    juce::Component::SafePointer<MainComponent> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&accountBtn), [self](int r)
    {
        if (self == nullptr) return;
        auto& a = *self->account;
        if (r == 1) a.login();
        if (r == 2) juce::URL(a.accountUrl()).launchInDefaultBrowser();
        if (r == 3) a.refresh();
        if (r == 4) juce::URL(a.inviteUrl()).launchInDefaultBrowser();
        if (r == 5) a.logout();
    });
}

void MainComponent::askPremium(const juce::String& why)
{
    const bool connected = account->connected();
    dialog("Visxeur Premium",
           why + tx("\n\nPremium : sons illimités, toutes les voix, UHQ et le forum des configs. Il s'obtient sur le Discord "
                    "Visstick (rôle Premium), avec ton Discord lié à ton compte Visxeur."),
           { connected ? tx("Passer Premium") : tx("Se connecter"), "Plus tard" },
           [this, connected](int r, const juce::StringArray&)
           {
               if (r != 1) return;
               if (connected) juce::URL(account->inviteUrl()).launchInDefaultBrowser();
               else account->login();
           });
}

// ---------------------------------------------------------------- VB-CABLE

// Downloads the official driver pack from vb-audio.com (not bundled: VB-Audio's licence), runs its setup
// (Windows asks for admin rights), then watches the device list for "CABLE Input" and selects it.
void MainComponent::installCable()
{
    if (cableBusy.exchange(true)) return;
    auto& hint = outPage->toolbar.hint;
    hint.setText(tx("Téléchargement de VB-CABLE depuis vb-audio.com…"), juce::dontSendNotification);
    juce::Component::SafePointer<MainComponent> self(this);
    jobs.addJob([self]
    {
        const auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("VisxeurVBCABLE");
        dir.deleteRecursively();
        dir.createDirectory();
        const auto zip = dir.getChildFile("vbcable.zip");
        juce::File setup;
        for (auto* url : { "https://download.vb-audio.com/Download_CABLE/VBCABLE_Driver_Pack45.zip",
                           "https://download.vb-audio.com/Download_CABLE/VBCABLE_Driver_Pack43.zip" })
        {
            int status = 0;
            auto in = juce::URL(url).createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
                                                           .withConnectionTimeoutMs(15000).withStatusCode(&status));
            if (in == nullptr || status != 200) continue;
            {
                zip.deleteFile();
                juce::FileOutputStream out(zip);
                if (!out.openedOk() || out.writeFromInputStream(*in, -1) < 100000) continue;
            }
            juce::ZipFile z(zip);
            if (z.getNumEntries() == 0 || z.uncompressTo(dir).failed()) continue;
            const auto found = dir.findChildFiles(juce::File::findFiles, true, "VBCABLE_Setup_x64.exe");
            if (!found.isEmpty()) { setup = found[0]; break; }
        }
        juce::MessageManager::callAsync([self, setup]
        {
            if (self == nullptr) return;
            self->cableBusy = false;
            auto& h = self->outPage->toolbar.hint;
            // startAsProcess goes through ShellExecute, so the setup's admin manifest brings up the Windows prompt
            if (setup.existsAsFile() && setup.startAsProcess("-i -h"))
            {
                h.setText(tx("Accepte la fenêtre Windows (administrateur) et clique « Install Driver ». "
                             "« CABLE Input » sera choisi tout seul (sinon redémarre le PC)."),
                          juce::dontSendNotification);
                self->cableWatchTicks = 30 * 60 * 5;  // 5 minutes at 30 Hz
            }
            else
            {
                h.setText(tx("Téléchargement impossible : la page VB-CABLE s'est ouverte, installe-le depuis là."),
                          juce::dontSendNotification);
                juce::URL("https://vb-audio.com/Cable/").launchInDefaultBrowser();
            }
        });
    });
}

// Every 2 s while the installer may be running: rescan, and route the output to CABLE Input once it exists
void MainComponent::watchCable()
{
    if (cableWatchTicks <= 0 || --cableWatchTicks % 60 != 0) return;
    auto* type = deviceManager.getCurrentDeviceTypeObject();
    if (type == nullptr) return;
    type->scanForDevices();
    for (auto& n : type->getDeviceNames(false))
        if (n.containsIgnoreCase("CABLE Input"))
        {
            cableWatchTicks = 0;
            auto setup = deviceManager.getAudioDeviceSetup();
            if (monitorDevice.isEmpty() || monitorDevice == setup.outputDeviceName) monitorDevice = setup.outputDeviceName;
            setup.outputDeviceName = n;
            deviceManager.setAudioDeviceSetup(setup, true);
            openMonitor();
            refreshDeviceLists();
            routePcSound(false);
            saveSettings();
            return;
        }
}

// Windows defaults, "partout" for every app:
//  - output (Spotify, games, notifications) = the headphones, never CABLE Input (VB-CABLE takes it when installed)
//  - input (Discord, games, OBS, browser...) = CABLE Output, i.e. the voice processed by Visxeur
// force: the buttons; otherwise only when the "Automatique" toggle is on.
void MainComponent::routePcSound(bool force)
{
    const auto winName = [](bool input) { return juce::String::fromUTF8(vx::defaultDeviceName(input).c_str()); };
    const auto setup = deviceManager.getAudioDeviceSetup();

    const auto casque = monitorDevice.isNotEmpty() ? monitorDevice : setup.outputDeviceName;
    auto out = winName(false);
    if (out != casque && (force || pcAuto) && casque.isNotEmpty() && !casque.containsIgnoreCase("CABLE")
        && (force || out.containsIgnoreCase("CABLE")) && vx::setDefaultDevice(casque.toStdString(), false))
        out = winName(false);

    // The mic every app should use: the cable's recording side, if Visxeur actually plays into the cable
    juce::String micVx;
    if (setup.outputDeviceName.containsIgnoreCase("CABLE"))
        if (auto* type = deviceManager.getCurrentDeviceTypeObject())
            for (auto& n : type->getDeviceNames(true))
                if (n.containsIgnoreCase("CABLE Output")) { micVx = n; break; }
    auto in = winName(true);
    if (micVx.isNotEmpty() && in != micVx && (force || pcAuto) && vx::setDefaultDevice(micVx.toStdString(), true))
        in = winName(true);

    outPage->setPcStatus(out, casque, in, micVx);
    if (force && (out != casque || (micVx.isNotEmpty() && in != micVx)))
        dialog(tx("Windows"),
               tx("Windows n'a pas accepté le changement. Dans les paramètres son de Windows, choisis « ") + casque
                   + tx(" » en sortie et « CABLE Output » en entrée."),
               { "OK" });
}

// ---------------------------------------------------------------- Forum

// Allowed range of each shared setting (configs come from other people: never trust their values)
static juce::Range<float> configRange(const juce::String& key)
{
    if (key == "masterDb" || key == "boardDb") return { -60.0f, 6.0f };
    if (key == "ceiling") return { -12.0f, 0.0f };
    const auto k = key.containsChar('.') ? key.fromFirstOccurrenceOf(".", false, false) : key;
    if (k == "gain") return { -60.0f, 12.0f };
    if (k == "pan" || k == "ipX") return { -1.0f, 1.0f };
    if (k == "ipY" || k == "nrAmount") return { 0.0f, 1.0f };
    if (k == "gateThr") return { -80.0f, -10.0f };
    if (k == "gateRel") return { 20.0f, 500.0f };
    if (k == "compThr") return { -40.0f, 0.0f };
    if (k == "compRatio") return { 1.0f, 20.0f };
    if (k == "compMakeup") return { 0.0f, 24.0f };
    if (k == "voiceSemis" || k.startsWith("eq")) return { -12.0f, 12.0f };
    return {};
}

static bool sharedBool(const juce::String& key) { return key != "monitor" && !key.endsWith(".mute"); }

juce::var MainComponent::currentConfig()
{
    auto* o = new juce::DynamicObject();
    for (auto& [k, a] : floatParams(mixer, board.gainDb)) o->setProperty(k, (double) a->load());
    for (auto& [k, a] : boolParams(mixer)) if (sharedBool(k)) o->setProperty(k, a->load());
    return juce::var(o);
}

void MainComponent::applyConfig(const juce::var& r)
{
    for (auto& [k, a] : floatParams(mixer, board.gainDb))
    {
        const auto v = r[juce::Identifier(k)];
        const auto range = configRange(k);
        if ((v.isDouble() || v.isInt() || v.isInt64()) && !range.isEmpty() && std::isfinite((double) v))
            a->store(range.clipValue((float) (double) v));
    }
    for (auto& [k, a] : boolParams(mixer))
        if (sharedBool(k) && r[juce::Identifier(k)].isBool()) a->store((bool) r[juce::Identifier(k)]);
    saveSettings();
    createPages();
}

static juce::String apiError(int status, const juce::var& r)
{
    if (r["erreur"].toString().isNotEmpty()) return r["erreur"].toString();
    return status == 0 ? tx("Pas de connexion au site Visxeur.") : tx("Erreur du site (") + juce::String(status) + ")";
}

void MainComponent::forumRefresh()
{
    juce::Component::SafePointer<MainComponent> self(this);
    account->call("/visxeur/api/forum", {}, [self](int st, juce::var r)
    {
        if (self == nullptr) return;
        if (st != 200) { self->forumPage->setStatus(apiError(st, r)); return; }
        self->forumPage->setItems(r["configs"]);
        self->forumPage->setPremium(self->account->premium());
    });
}

void MainComponent::forumShare()
{
    if (!account->premium()) { askPremium(tx("Partager ta config sur le forum est réservé au Premium.")); return; }
    const auto setup = deviceManager.getAudioDeviceSetup();
    dialog(tx("Partager ma config"),
           tx("Tout ce que tu as réglé part avec : gain et volumes, égaliseur, antibruit, porte, compresseur, voix, "
              "Intellipan, limiteur et volume de la soundboard. Visible par tout le monde dans l'onglet Forum."),
           { "Publier", "Annuler" },
           [this](int r, const juce::StringArray& v)
           {
               if (r != 1) return;
               if (v[0].isEmpty()) { dialog("Forum", tx("Donne un titre à ta config."), { "OK" }); return; }
               auto* o = new juce::DynamicObject();
               o->setProperty("titre", v[0]);
               o->setProperty("micro", v[1]);
               o->setProperty("casque", v[2]);
               o->setProperty("reglages", currentConfig());
               juce::Component::SafePointer<MainComponent> self(this);
               account->call("/visxeur/api/forum", juce::var(o), [self](int st, juce::var res)
               {
                   if (self == nullptr) return;
                   if (st != 200) self->dialog("Forum", apiError(st, res), { "OK" });
                   else self->dialog("Forum", tx("Ta config est en ligne dans le forum."), { "OK" });
                   self->forumRefresh();
               });
           },
           { { "Titre", "" }, { "Ton micro", setup.inputDeviceName }, { "Ton casque", monitorDevice } });
}

// Sends every sound of the soundboard (as base64 files, 10 max, 8 MB in all). The server keeps them in pieces.
void MainComponent::forumShareSound()
{
    if (!account->premium()) { askPremium(tx("Partager ta soundboard sur le forum est réservé au Premium.")); return; }
    if (board.size() == 0) { dialog("Forum", tx("Ta soundboard est vide : importe des sons avant de la partager."), { "OK" }); return; }
    if (board.size() > 10) { dialog("Forum", tx("Une soundboard partagée compte 10 sons au maximum. Retire-en quelques-uns."), { "OK" }); return; }
    dialog(tx("Partager ma soundboard"),
           tx("Les ") + juce::String(board.size()) + tx(" sons de ta soundboard sont envoyés au forum (8 Mo au total). "
              "Tout le monde pourra les installer dans sa soundboard."),
           { "Publier", "Annuler" },
           [this](int r, const juce::StringArray& v)
           {
               if (r != 1) return;
               if (v[0].isEmpty()) { dialog("Forum", tx("Donne un titre à ta soundboard."), { "OK" }); return; }
               juce::Array<juce::var> sons;
               juce::int64 total = 0;
               for (int i = 0; i < board.size(); ++i)
               {
                   const auto& f = board.clip(i).file;
                   juce::MemoryBlock mb;
                   if (!f.loadFileAsData(mb)) { dialog("Forum", tx("Un son est introuvable sur ton PC : ") + f.getFileName(), { "OK" }); return; }
                   total += (juce::int64) mb.getSize();
                   if (total > 8 * 1024 * 1024) { dialog("Forum", tx("Soundboard trop lourde (8 Mo au total). Retire un son ou raccourcis-les."), { "OK" }); return; }
                   auto* o = new juce::DynamicObject();
                   o->setProperty("nom", f.getFileNameWithoutExtension().substring(0, 45) + f.getFileExtension());
                   o->setProperty("data", juce::Base64::toBase64(mb.getData(), mb.getSize()));
                   sons.add(juce::var(o));
               }
               auto* o = new juce::DynamicObject();
               o->setProperty("type", "soundboard");
               o->setProperty("titre", v[0]);
               o->setProperty("sons", juce::var(sons));
               juce::Component::SafePointer<MainComponent> self(this);
               account->call("/visxeur/api/forum", juce::var(o), [self](int st, juce::var res)
               {
                   if (self == nullptr) return;
                   if (st != 200) self->dialog("Forum", apiError(st, res), { "OK" });
                   else self->dialog("Forum", tx("Ta soundboard est en ligne dans le forum."), { "OK" });
                   self->forumRefresh();
               });
           },
           { { "Titre", "" } });
}

// Adds the shared sounds to the soundboard; the file names are cleaned and only audio extensions are accepted
void MainComponent::forumInstallSound(int id, const juce::String& title)
{
    if (!account->premium()) { askPremium(tx("Installer les soundboards des autres est réservé au Premium.")); return; }
    dialog(tx("Installer « ") + title + tx(" » ?"),
           tx("Ses sons sont ajoutés à ta soundboard. Tes sons actuels, tes réglages et tes périphériques ne changent pas."),
           { "Installer", "Annuler" },
           [this, id, title](int r, const juce::StringArray&)
           {
               if (r != 1) return;
               juce::Component::SafePointer<MainComponent> self(this);
               account->call("/visxeur/api/forum/" + juce::String(id), {}, [self, title](int st, juce::var res)
               {
                   if (self == nullptr) return;
                   auto* arr = res["sons"].getArray();
                   if (st != 200 || arr == nullptr) { self->dialog("Forum", apiError(st, res), { "OK" }); return; }
                   const auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("VisxeurAudio-" + juce::Uuid().toString());
                   dir.createDirectory();
                   static const juce::StringArray okExt { ".wav", ".mp3", ".flac", ".ogg", ".aif", ".aiff" };  // never a video: no ffmpeg on shared files
                   int added = 0;
                   for (auto& son : *arr)
                   {
                       juce::MemoryBlock mb;
                       const auto name = son["nom"].toString();
                       const auto ext = juce::File::createFileWithoutCheckingPath(name).getFileExtension().toLowerCase();
                       if (!okExt.contains(ext) || !mb.fromBase64Encoding(son["data"].toString())) continue;
                       const auto f = dir.getChildFile(juce::File::createLegalFileName(juce::File(name).getFileNameWithoutExtension()) + ext);
                       juce::String err;
                       if (f.replaceWithData(mb.getData(), mb.getSize()) && self->board.import(f, err)) ++added;
                   }
                   dir.deleteRecursively();
                   self->boardPage->rebuild();
                   self->dialog("Forum", added > 0 ? tx("« ") + title + tx(" » installée : ") + juce::String(added) + tx(" son(s) ajoutés à ta soundboard.")
                                                    : tx("Aucun son n'a pu être lu."), { "OK" });
               });
           });
}

void MainComponent::forumInstall(int id, const juce::String& title)
{
    if (!account->premium()) { askPremium(tx("Installer les configs des autres est réservé au Premium.")); return; }
    dialog(tx("Installer « ") + title + tx(" » ?"),
           tx("Tous tes réglages (gain, volumes, effets, antibruit, égaliseur, voix, Intellipan) sont remplacés par les siens. "
              "Tes périphériques et tes sons ne changent pas."),
           { "Installer", "Annuler" },
           [this, id, title](int r, const juce::StringArray&)
           {
               if (r != 1) return;
               juce::Component::SafePointer<MainComponent> self(this);
               account->call("/visxeur/api/forum/" + juce::String(id), {}, [self, title](int st, juce::var res)
               {
                   if (self == nullptr) return;
                   if (st != 200 || !res["reglages"].isObject()) { self->dialog("Forum", apiError(st, res), { "OK" }); return; }
                   self->applyConfig(res["reglages"]);
                   self->forumRefresh();
                   self->dialog("Forum", tx("Config « ") + title + tx(" » installée."), { "OK" });
               });
           });
}

void MainComponent::forumDelete(int id, const juce::String& title)
{
    dialog(tx("Supprimer « ") + title + tx(" » ?"), tx("Elle disparaît du forum pour tout le monde."), { "Supprimer", "Annuler" },
           [this, id](int r, const juce::StringArray&)
           {
               if (r != 1) return;
               juce::Component::SafePointer<MainComponent> self(this);
               account->call("/visxeur/api/forum/" + juce::String(id) + "/supprimer", juce::var(new juce::DynamicObject()),
                             [self](int st, juce::var res)
                             {
                                 if (self == nullptr) return;
                                 if (st != 200) self->dialog("Forum", apiError(st, res), { "OK" });
                                 self->forumRefresh();
                             });
           });
}

juce::String MainComponent::windowState() const { return props->getValue("window"); }

MainComponent::~MainComponent()
{
    jobs.removeAllJobs(true, 20000);
    // Visxeur closed: hand Windows back the real mic, otherwise every app would record the silent cable
    if (pcAuto)
    {
        const auto mic = deviceManager.getAudioDeviceSetup().inputDeviceName;
        if (juce::String::fromUTF8(vx::defaultDeviceName(true).c_str()).containsIgnoreCase("CABLE")
            && mic.isNotEmpty() && !mic.containsIgnoreCase("CABLE"))
            vx::setDefaultDevice(mic.toStdString(), true);
    }
    account = nullptr;
    saveSettings();
    monitor.close();
    shutdownAudio();
    juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
}

std::vector<std::pair<juce::String, std::atomic<float>*>> MainComponent::floatParams(vx::Mixer& mixer, std::atomic<float>& boardDb)
{
    std::vector<std::pair<juce::String, std::atomic<float>*>> v {
        { "masterDb", &mixer.masterDb }, { "ceiling", &mixer.ceiling }, { "boardDb", &boardDb },
        { "voiceSemis", &mixer.voiceSemis }, { "nrAmount", &mixer.nrAmount } };
    for (int i = 0; i < vx::kStrips; ++i)
    {
        auto& s = mixer.strips[i];
        const juce::String p = "s" + juce::String(i) + ".";
        for (auto& kv : std::initializer_list<std::pair<const char*, std::atomic<float>*>> {
                 { "gain", &s.gainDb }, { "pan", &s.pan }, { "gateThr", &s.gateThr }, { "gateRel", &s.gateRel },
                 { "compThr", &s.compThr }, { "compRatio", &s.compRatio }, { "compMakeup", &s.compMakeup },
                 { "ipX", &s.ipX }, { "ipY", &s.ipY } })
            v.push_back({ p + kv.first, kv.second });
        for (int b = 0; b < vx::kBands; ++b) v.push_back({ p + "eq" + juce::String(b), &s.eq[(size_t) b] });
    }
    return v;
}

std::vector<std::pair<juce::String, std::atomic<bool>*>> MainComponent::boolParams(vx::Mixer& mixer)
{
    std::vector<std::pair<juce::String, std::atomic<bool>*>> v { { "limiter", &mixer.limiterOn }, { "monitor", &mixer.monitorOn },
        { "voice", &mixer.voiceOn }, { "uhq", &mixer.uhq }, { "nr", &mixer.nrOn } };
    for (int i = 0; i < vx::kStrips; ++i)
    {
        auto& s = mixer.strips[i];
        const juce::String p = "s" + juce::String(i) + ".";
        v.push_back({ p + "mute", &s.mute });
        v.push_back({ p + "gate", &s.gateOn });
        v.push_back({ p + "comp", &s.compOn });
        v.push_back({ p + "ipVoice", &s.ipVoice });
    }
    return v;
}

void MainComponent::loadSettings()
{
    for (auto& [k, a] : floatParams(mixer, board.gainDb))
        if (props->containsKey(k)) a->store((float) props->getDoubleValue(k));
    for (auto& [k, a] : boolParams(mixer))
        if (props->containsKey(k)) a->store(props->getBoolValue(k));
}

void MainComponent::saveSettings()
{
    for (auto& [k, a] : floatParams(mixer, board.gainDb)) props->setValue(k, (double) a->load());
    for (auto& [k, a] : boolParams(mixer)) props->setValue(k, a->load());
    if (auto xml = deviceManager.createStateXml()) props->setValue("audioDevices", xml.get());
    props->setValue("monitorDevice", monitorDevice);
    props->setValue("tab", currentTab);
    props->setValue("pcAuto", pcAuto);
    if (auto* w = dynamic_cast<juce::ResizableWindow*>(getTopLevelComponent()))
        if (w->isOnDesktop() && !w->isMinimised()) props->setValue("window", w->getWindowStateAsString());
    props->saveIfNeeded();
}

void MainComponent::refreshDeviceLists()
{
    auto* type = deviceManager.getCurrentDeviceTypeObject();
    if (type == nullptr) return;
    const auto setup = deviceManager.getAudioDeviceSetup();
    juce::StringArray ins;  // our own cable is never a mic for Visxeur itself (it would loop)
    for (auto& n : type->getDeviceNames(true))
        if (!n.containsIgnoreCase("CABLE")) ins.add(n);
    outPage->toolbar.setLists(ins, type->getDeviceNames(false),
                              setup.inputDeviceName, setup.outputDeviceName, monitorDevice);
    outPage->toolbar.resized();
}

void MainComponent::applyDevices()
{
    auto& tb = outPage->toolbar;
    auto setup = deviceManager.getAudioDeviceSetup();
    if (tb.mic.getSelectedItemIndex() >= 0) setup.inputDeviceName = tb.mic.getText();
    if (tb.out.getSelectedItemIndex() >= 0) setup.outputDeviceName = tb.out.getText();
    if (tb.mon.getSelectedItemIndex() >= 0) monitorDevice = tb.mon.getText();
    setup.useDefaultInputChannels = setup.useDefaultOutputChannels = true;
    const auto err = deviceManager.setAudioDeviceSetup(setup, true);
    openMonitor();
    refreshDeviceLists();
    routePcSound(false);
    if (err.isNotEmpty())
        dialog(tx("Périphérique audio"), err, { "OK" });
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
    juce::ScopedNoDenormals noDenormals;  // biquads/echo/pitch leave tiny values that otherwise stall the FPU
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
        a.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        a.drawImage(logo, { 20.0f, 13.0f, 32.0f, 32.0f }, juce::RectanglePlacement::centred);
        a.setColour(juce::Colours::white.withAlpha(0.06f));
        a.drawHorizontalLine(kHeader, 0.0f, w);
    }
    g.drawImageAt(aura, 0, 0);
}

void MainComponent::resized()
{
    const int w = getWidth();
    brand.setBounds(60, 0, 150, kHeader);
    accountBtn.setBounds(210, 11, 160, 38);
    closeBtn.setBounds(w - 46, 0, 46, 34);
    maxBtn.setBounds(w - 92, 0, 46, 34);
    minBtn.setBounds(w - 138, 0, 46, 34);
    listen.setBounds(w - 138 - 16 - 136, 11, 136, 38);
    updateBtn.setBounds(w - 138 - 16 - 136 - 8 - 42, 11, 42, 38);
    const int left = 382, right = w - 138 - 16 - 136 - 8 - 42 - 12, tw = juce::jmin(640, right - left);
    tabs->setBounds(left + (right - left - tw) / 2, 6, tw, 48);
    const auto pages = getLocalBounds().withTrimmedTop(kHeader + 18).reduced(24, 0).withTrimmedBottom(22);
    for (juce::Component* p : { (juce::Component*) mixPage.get(), (juce::Component*) fxPage.get(), (juce::Component*) outPage.get(),
                                (juce::Component*) boardPage.get(), (juce::Component*) voicePage.get(), (juce::Component*) forumPage.get() })
        p->setBounds(pages);
}

void MainComponent::selectTab(int index)
{
    currentTab = index;
    tabs->setSelected(index);
    mixPage->setVisible(index == 0);
    fxPage->setVisible(index == 1);
    outPage->setVisible(index == 2);
    boardPage->setVisible(index == 3);
    voicePage->setVisible(index == 4);
    forumPage->setVisible(index == 5);
    if (index == 5) forumRefresh();
    if (index == 2) deviceStatus();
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

// Alt+1..6 tabs, Space stop sounds, F listen, M mute input 1. Soundboard keys are polled in timerCallback.
bool MainComponent::keyPressed(const juce::KeyPress& key)
{
    if (boardPage->isBound(key.getKeyCode())) return true;  // the poll plays it: do not also run a shortcut
    const juce::juce_wchar c = key.getTextCharacter();
    if (key.getModifiers().isAltDown())
    {
        if (c >= '1' && c <= '6') { selectTab((int) (c - '1')); return true; }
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
    return false;
}

// 30 frames per second, only for what is on screen
void MainComponent::timerCallback()
{
    watchCable();
    boardPage->pollKeys();
    ++ticks;
    if (ticks % 600 == 0) saveSettings();       // every 20 s: changes survive a crash or a forced close
    if (ticks % 150 == 0) routePcSound(false);  // every 5 s: catches VB-CABLE or Windows taking the default back
    if (!isShowing()) return;
    tabs->tick();
    if (currentTab == 0) mixPage->refresh();
    if (currentTab == 3) boardPage->refresh();
    if (currentTab == 2 && ticks % 15 == 0) deviceStatus();
    if (listen.getToggleState() != mixer.monitorOn.load()) listen.setToggleState(mixer.monitorOn.load(), juce::dontSendNotification);
}

// ---------------------------------------------------------------- In-app update (GitHub releases, published by the CI)

static int versionKey(juce::String v)
{
    const auto p = juce::StringArray::fromTokens(v.trimCharactersAtStart("vV"), ".", "");
    return p[0].getIntValue() * 1000000 + p[1].getIntValue() * 1000 + p[2].getIntValue();
}

void MainComponent::checkUpdate(bool manual)
{
    if (updateBusy) return;
    updateBusy = true;
    updateBtn.setButtonText(tx("…"));
    juce::Component::SafePointer<MainComponent> self(this);
    jobs.addJob([self, manual]
    {
        int st = 0;
        auto in = juce::URL("https://api.github.com/repos/visstickccb/graphify/releases/latest")
                      .createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
                                             .withExtraHeaders("User-Agent: VisxeurAudio\r\nAccept: application/vnd.github+json")
                                             .withConnectionTimeoutMs(10000)
                                             .withStatusCode(&st));
        const auto r = in != nullptr && st == 200 ? juce::JSON::parse(in->readEntireStreamAsString()) : juce::var();
        juce::String tag = r["tag_name"].toString(), url;
        if (auto* assets = r["assets"].getArray())
            for (auto& a : *assets)
                if (a["name"].toString().endsWithIgnoreCase(".exe")) url = a["browser_download_url"].toString();
        juce::MessageManager::callAsync([self, manual, tag, url]
        {
            if (self == nullptr) return;
            auto& m = *self;
            m.updateBusy = false;
            m.updateBtn.setButtonText(juce::String::fromUTF8("↻"));
            const auto mine = juce::JUCEApplication::getInstance()->getApplicationVersion();
            const bool newer = url.isNotEmpty() && versionKey(tag) > versionKey(mine);
            m.updateUrl = newer ? url : juce::String();
            m.updateVersion = newer ? tag.trimCharactersAtStart("vV") : juce::String();
            m.updateBtn.setToggleState(newer, juce::dontSendNotification);
            m.updateBtn.setTooltip(newer ? tx("Version ") + m.updateVersion + tx(" disponible : clique pour l'installer")
                                         : tx("Rechercher une mise à jour"));
            if (newer && manual) m.downloadUpdate(url, m.updateVersion);
            else if (manual)
                m.dialog(tx("Mise à jour"), tag.isEmpty() ? tx("Impossible de joindre GitHub, vérifie ta connexion.")
                                                           : tx("Tu as déjà la dernière version (") + mine + ").", { "OK" });
        });
    });
}

void MainComponent::downloadUpdate(const juce::String& url, const juce::String& version)
{
    // Trust boundary: only this repository's release files
    if (!url.startsWith("https://github.com/visstickccb/graphify/releases/download/")) return;
    dialog(tx("Mise à jour ") + version,
           tx("Visxeur Audio ") + version + tx(" va être téléchargé puis l'appli redémarre toute seule. Tes réglages, tes sons et ton compte sont gardés."),
           { tx("Mettre à jour"), "Plus tard" },
           [this, url](int r, const juce::StringArray&)
           {
               if (r != 1 || updateBusy) return;
               updateBusy = true;
               updateBtn.setButtonText(tx("…"));
               updateBtn.setTooltip(tx("Téléchargement de la mise à jour…"));
               juce::Component::SafePointer<MainComponent> self(this);
               jobs.addJob([self, url]
               {
                   const auto me = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
                   const auto fresh = me.getSiblingFile("VisxeurAudio.new.exe");
                   fresh.deleteFile();
                   int st = 0;
                   bool ok = false;
                   if (auto in = juce::URL(url).createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
                                                                     .withExtraHeaders("User-Agent: VisxeurAudio")
                                                                     .withConnectionTimeoutMs(15000)
                                                                     .withStatusCode(&st)))
                   {
                       if (auto out = fresh.createOutputStream())
                       {
                           ok = st == 200 && out->writeFromInputStream(*in, -1) > 1000000;
                           out->flush();
                           ok = ok && out->getStatus().wasOk();
                       }
                   }
                   juce::MemoryBlock head;
                   ok = ok && fresh.loadFileAsData(head) && head.getSize() > 1000000 && head[0] == 'M' && head[1] == 'Z';  // a real Windows exe
                   juce::MessageManager::callAsync([self, ok, me, fresh]
                   {
                       if (self == nullptr) return;
                       auto& m = *self;
                       m.updateBusy = false;
                       m.updateBtn.setButtonText(juce::String::fromUTF8("↻"));
                       const auto old = me.getSiblingFile("VisxeurAudio.old.exe");
                       old.deleteFile();
                       if (ok && me.moveFileTo(old))
                       {
                           if (fresh.moveFileTo(me))
                           {
                               m.saveSettings();
                               if (me.startAsProcess("--updated")) { juce::JUCEApplication::getInstance()->systemRequestedQuit(); return; }
                           }
                           else old.moveFileTo(me);  // put the running version back
                       }
                       fresh.deleteFile();
                       m.dialog(tx("Mise à jour"), tx("La mise à jour n'a pas pu s'installer (connexion ou dossier protégé). "
                                                      "Réessaie, ou télécharge-la sur github.com/visstickccb/graphify/releases."), { "OK" });
                   });
               });
           });
}

// Sortie tab: is each chosen device actually there and running?
void MainComponent::deviceStatus()
{
    auto& tb = outPage->toolbar;
    const auto setup = deviceManager.getAudioDeviceSetup();
    auto* dev = deviceManager.getCurrentAudioDevice();
    auto* type = deviceManager.getCurrentDeviceTypeObject();
    const bool running = dev != nullptr && dev->isOpen() && dev->isPlaying();
    const auto present = [type](const juce::String& n, bool input) { return type != nullptr && n.isNotEmpty() && type->getDeviceNames(input).contains(n); };

    const bool micOk = running && present(setup.inputDeviceName, true) && dev->getActiveInputChannels().countNumberOfSetBits() > 0;
    tb.setStatus(0, micOk, micOk ? tx("connecté") : setup.inputDeviceName.isEmpty() ? tx("aucun choisi") : tx("non détecté ou éteint"));
    const bool outOk = running && present(setup.outputDeviceName, false);
    tb.setStatus(1, outOk, outOk ? tx("connecté") : setup.outputDeviceName.isEmpty() ? tx("aucun choisi") : tx("non détecté"));
    const bool monOk = mainIsMonitor.load() ? outOk : monitor.isOpen() && present(monitorDevice, false);
    tb.setStatus(2, monOk, monOk ? tx("connecté") : tx("non détecté ou éteint"));
}
