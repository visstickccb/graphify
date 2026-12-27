#include "MainComponent.h"
#include "Library.h"
#include "Controls.h"
#include "VoicePage.h"
#include "EqPage.h"
#include "Home.h"
#include "Taste.h"
#include "ListenCards.h"
#include "Scissors.h"
#include "MagicPage.h"
#include "BinaryData.h"
#include "Platform.h"
#include "Icons.h"
#include "Finder.h"
#include "RemoteView.h"
#include <algorithm>
#include <functional>
#include <utility>
#include <initializer_list>
#include <memory>

namespace ui
{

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

// ---------------------------------------------------------------- Mixeur

struct StripView : Card
{
    StripView(vx::Strip& s, int index)
        : strip(s), fader(-60.0, 12.0, s.gainDb.load()), muteBtn(tx("Muet"), Pill::Look::hot)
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
        muteBtn.setTooltip(tx("Raccourci : M (canal 1)"));

        // Mic only: a key that works anywhere, even in a game. Lit while it keeps the microphone closed
        ui::momentary(keyBtn);
        keyBtn.setWantsKeyboardFocus(false);
        keyBtn.setTooltip(tx("Une touche pour ton micro, même en jeu : maintenir pour couper, appuyer pour couper, ou maintenir pour parler"));
        keyBtn.onClick = [this] { if (onKey) onKey(); };

        for (auto* c : std::initializer_list<juce::Component*> { &name, &fader, &db, &muteBtn })
            addAndMakeVisible(c);
        addChildComponent(keyBtn);
        keyBtn.setVisible(index == 0);
    }

    void refresh()
    {
        fader.meter.setPeak(strip.peak.exchange(0.0f));
        const bool m = strip.mute.load();
        if (muteBtn.getToggleState() != m) muteBtn.setToggleState(m, juce::dontSendNotification);
        if (keyBtn.isVisible() && keyBtn.getToggleState() != strip.holdMute.load()) keyBtn.setToggleState(!keyBtn.getToggleState(), juce::dontSendNotification);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(14, 18);
        name.setBounds(r.removeFromTop(20));
        r.removeFromTop(14);
        const int fh = juce::jlimit(160, 420, r.getHeight() - 146);  // room for the key button of the mic strip
        fader.setBounds(r.removeFromTop(fh).withSizeKeepingCentre(50, fh));
        r.removeFromTop(12);
        db.setBounds(r.removeFromTop(18));
        r.removeFromTop(14);
        muteBtn.setBounds(r.removeFromTop(36));
        r.removeFromTop(8);
        keyBtn.setBounds(r.removeFromTop(32));
    }

    vx::Strip& strip;
    juce::Label name, db;
    Fader fader;
    Pill muteBtn, keyBtn { "", Pill::Look::hot };
    std::function<void()> onKey;
};

// Intellipan, as on VoiceMeeter: drag the dot. VOICE: left/right = Lo/Hi tone, up = brightness + echo.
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
        g.setColour(bg);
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
        g.setColour(cyan);
        g.fillEllipse(d.x - 9.0f, d.y - 9.0f, 18.0f, 18.0f);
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
        : mixer(m), fader(-60.0, 6.0, m.masterDb.load()), limiter(tx("Limiteur"), Pill::Look::grad), resetAll(tx("Tout remettre à 0"), Pill::Look::hot)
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
        ceilLabel.setText(tx("Plafond ") + db1(m.ceiling.load()), juce::dontSendNotification);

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
            ceilLabel.setText(tx("Plafond ") + db1(c), juce::dontSendNotification);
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
        const auto t = tx(caps[i]).toUpperCase() + tx("  ●  ") + why;
        if (labels[i]->getText() != t) labels[i]->setText(t, juce::dontSendNotification);
        labels[i]->setColour(juce::Label::textColourId, ok ? juce::Colour(0xff3ddc84) : hot);
    }

    void setLists(const juce::StringArray& ins, const juce::StringArray& outs,
                  const juce::String& curIn, const juce::String& curOut, const juce::String& curMon)
    {
        silent = true;
        fillBox(mic, ins, curIn);
        fillBox(out, outs, curOut);
        fillBox(mon, outs, curMon);
        silent = false;
    }

    void setCable(Cable c)
    {
        hint.setText(c == Cable::missing ? tx("Pour que Discord t'entende, il manque le micro de Visxeur (VB-CABLE).") : cableWords(c), juce::dontSendNotification);
        hint.setColour(juce::Label::textColourId, c == Cable::ready ? muted : juce::Colour(0xffffb545));
        link.setVisible(c != Cable::ready && !cableWorking(c));
        resized();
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
    OutPage() : fixBtn(tx("Tout régler maintenant")), autoBtn(tx("Automatique"), Pill::Look::grad),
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
        routeTitle.setText(tx("Qui t'écoute en ce moment"), juce::dontSendNotification);
        for (auto& l : route)
        {
            styleLabel(l, 14.0f, muted);
            routeCard.addAndMakeVisible(l);
        }
        setEars({});
        for (auto* c : std::initializer_list<juce::Component*> { &pcTitle, &pcStatus, &micStatus, &pcNote, &fixBtn, &autoBtn, &soundBtn })
            pcCard.addAndMakeVisible(c);
        routeCard.addAndMakeVisible(routeTitle);

        styleLabel(volTitle, 16.0f, text, true);
        volTitle.setText(tx("Volume du casque"), juce::dontSendNotification);
        styleLabel(volVal, 14.0f, muted, true);
        styleSlider(volHp, juce::Slider::LinearHorizontal, 0.0, 100.0, 1.0, 100.0, 100.0, cyan);
        volHp.onValueChange = [this] { volVal.setText(juce::String((int) volHp.getValue()) + " %", juce::dontSendNotification); if (onVol) onVol((float) volHp.getValue() / 100.0f); };
        addAndMakeVisible(volCard);
        for (auto* c : std::initializer_list<juce::Component*> { &volTitle, &volVal, &volHp }) volCard.addAndMakeVisible(c);

        styleLabel(sideTitle, 16.0f, text, true);
        sideTitle.setText(tx("Jeu ou potes"), juce::dontSendNotification);
        styleLabel(sideGame, 13.0f, muted, true);
        sideGame.setText(tx("Jeu"), juce::dontSendNotification);
        styleLabel(sideFriends, 13.0f, muted, true, juce::Justification::centredRight);
        side.getProperties().set("middle", true);
        styleSlider(side, juce::Slider::LinearHorizontal, -100.0, 100.0, 1.0, 0.0, 0.0, cyan);
        side.setTooltip(tx("À gauche, le jeu passe devant. À droite, tes potes sur Discord. Double-clic : pareil pour les deux."));
        duck.setTooltip(tx("Dès qu'un pote parle sur Discord, le jeu et la musique baissent, puis remontent tout seuls."));
        side.onValueChange = [this] { showSide(false); if (onSide) onSide((float) side.getValue() / 100.0f, duck.getToggleState()); };
        duck.onClick = [this] { side.onValueChange(); };
        addAndMakeVisible(sideCard);
        for (auto* c : std::initializer_list<juce::Component*> { &sideTitle, &sideGame, &sideFriends, &side, &duck }) sideCard.addAndMakeVisible(c);
    }

    // Three lines: the first who hears the wrong microphone gets the next one, to say what to do
    void setEars(const std::vector<Hearing>& all)
    {
        const auto line = [this](int i, const juce::String& t, juce::Colour c)
        {
            if (route[i].getText() != t) route[i].setText(t, juce::dontSendNotification);
            route[i].setColour(juce::Label::textColourId, c);
        };
        int at = 0;
        bool helped = false;
        for (size_t i = 0; i < all.size() && at < 3; ++i)
        {
            if (at == 2 && all.size() - i > 1) { line(at++, tx("et d'autres programmes : ") + juce::String((int) (all.size() - i)), muted); break; }
            line(at++, all[i].right ? juce::String::fromUTF8("✓  ") + all[i].who + tx(" entend Visxeur, avec tes effets")
                                    : all[i].who + tx(" écoute « ") + all[i].mic + tx(" », pas Visxeur"), all[i].right ? cyan : juce::Colour(0xffffb545));
            if (!all[i].right && !helped && at < 3) { helped = true; line(at++, hearingHelp(all[i]), text); }
        }
        if (all.empty()) line(at++, tx("Personne. Va dans un vocal Discord ou lance ton jeu : tu verras ici s'ils entendent Visxeur, ou ton micro tout nu."), muted);
        while (at < 3) line(at++, {}, muted);
    }

    void setSide(float v, bool lowers)
    {
        side.setValue(v * 100.0, juce::dontSendNotification);
        duck.setToggleState(lowers, juce::dontSendNotification);
        showSide(false);
    }
    void showSide(bool speaking)
    {
        const double v = side.getValue();
        sideGame.setColour(juce::Label::textColourId, v < 0 && !speaking ? text : muted);
        sideFriends.setColour(juce::Label::textColourId, speaking ? cyan : v > 0 ? text : muted);
        sideFriends.setText(speaking ? tx("On te parle") : tx("Potes"), juce::dontSendNotification);
    }

    void setVol(float v)
    {
        volHp.setValue(juce::jlimit(0.0, 100.0, v * 100.0), juce::dontSendNotification);
        volVal.setText(juce::String((int) (v * 100)) + " %", juce::dontSendNotification);
    }

    void setPcStatus(const juce::String& windowsOut, const juce::String& casque, const juce::String& windowsIn, const juce::String& micVx)
    {
        juce::String m = micVx.isEmpty() ? tx("Micro : il manque VB-CABLE pour que Visxeur soit ton micro partout.")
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
        auto both = r.removeFromTop(84);
        volCard.setBounds(both.removeFromLeft((both.getWidth() - 16) / 2));
        sideCard.setBounds(both.withTrimmedLeft(16));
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

        auto vc = volCard.getLocalBounds().reduced(24, 16);
        volTitle.setBounds(vc.removeFromTop(24));
        vc.removeFromTop(8);
        auto vr = vc.removeFromTop(24);
        volVal.setBounds(vr.removeFromRight(60));
        volHp.setBounds(vr);

        auto sc = sideCard.getLocalBounds().reduced(24, 16);
        auto top = sc.removeFromTop(24);
        duck.setBounds(top.removeFromRight(230).expanded(0, 4));
        sideTitle.setBounds(top);
        sc.removeFromTop(8);
        auto sr = sc.removeFromTop(24);
        sideGame.setBounds(sr.removeFromLeft(44));
        sideFriends.setBounds(sr.removeFromRight(96));
        side.setBounds(sr);
    }

    Toolbar toolbar;
    Card pcCard, routeCard, volCard, sideCard;
    juce::Label pcTitle, pcStatus, micStatus, pcNote, routeTitle, route[3], volTitle, volVal;
    juce::Label sideTitle, sideGame, sideFriends;
    juce::Slider volHp, side;
    Pill duck { tx("Baisse quand on me parle"), Pill::Look::chan };
    Pill fixBtn, autoBtn, soundBtn;
    std::function<void()> onFix;
    std::function<void(bool)> onAuto;
    std::function<void(float)> onVol;
    std::function<void(float, bool)> onSide;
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
        g.setColour(bg);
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
        title.setText(tx("TIMBRE"), juce::dontSendNotification);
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
    FxPage(vx::Mixer& m, vx::Soundboard& board, vx::Take& take, std::function<double()> rate) : mixer(m), gate(tx("Porte")), comp(tx("Compresseur")), denoise(tx("Antibruit"))
    {
        denoise.addKnob(std::make_unique<Knob>(tx("Intensité"), 0.0, 1.0, 0.05, 1.0,
                                               [](double v) { return juce::String((int) std::round(v * 100.0)) + " %"; }));
        denoise.bind(m.nrOn, { &m.nrAmount });  // every input: see vx::Mixer
        denoise.head.title.setTooltip(tx("Réseau neuronal RNNoise : garde ta voix, enlève ventilo, clavier, bruits de fond"));
        addAndMakeVisible(denoise);
        const auto fdb = [](double v) { return db1(v); };
        const auto fms = [](double v) { return juce::String((int) std::round(v)) + " ms"; };
        const auto fratio = [](double v) { return juce::String(v, 1) + ":1"; };
        gate.addKnob(std::make_unique<Knob>(tx("Seuil"), -80.0, -10.0, 1.0, -45.0, fdb));
        gate.addKnob(std::make_unique<Knob>(tx("Relâche"), 20.0, 500.0, 5.0, 120.0, fms));
        comp.addKnob(std::make_unique<Knob>(tx("Seuil"), -40.0, 0.0, 0.5, -20.0, fdb));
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
        addChildComponent(compLock);
        momentary(magicBtn);
        magicBtn.setToggleState(true, juce::dontSendNotification);
        magicBtn.setTooltip(tx("Parle 9 secondes : volume, bruit et timbre se règlent tout seuls"));
        magicBtn.onClick = [this, &board, &take, rate]
        {
            magic = std::make_unique<MagicPage>(mixer, board, take, rate(), !compLock.isVisible());
            juce::Component::SafePointer<FxPage> self(this);
            magic->onClose = [self] { juce::MessageManager::callAsync([self] { if (self != nullptr) self->magic = nullptr; }); };
            magic->onKeep = [self](const vx::Tuned& t, int c, bool both)
            {
                juce::MessageManager::callAsync([self, t, c, both]  // it closes the page its button is on
                {
                    if (self == nullptr) return;
                    auto& m = self->mixer;
                    for (int i = 0; i < vx::kStrips; ++i) if (i == c || both) t.apply(m.strips[i]);
                    m.nrOn.store(t.nr);
                    m.nrAmount.store(t.nrAmount);
                    m.limiterOn.store(true);
                    m.ceiling.store(-1.0f);
                    if (self->onTuned) self->onTuned();
                });
            };
            addAndMakeVisible(*magic);
            magic->setBounds(getLocalBounds());
        };
        addAndMakeVisible(magicBtn);
        compLock.onClick = [this] { if (onLocked) onLocked(tx("Le compresseur est réservé aux rôles Booster et Premium.")); };
        picker.pick(0);
    }

    // Basic accounts: the compressor is off and covered by a click catcher that explains why
    void setCompressorAllowed(bool ok)
    {
        if (!ok)
            for (auto& s : mixer.strips) s.compOn.store(false);
        comp.head.set(ok ? mixer.strips[(size_t) channel].compOn.load() : false);
        comp.setAlpha(ok ? 1.0f : 0.45f);
        compLock.setVisible(!ok);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        if (magic != nullptr) magic->setBounds(r);
        auto top = r.removeFromTop(36);
        magicBtn.setBounds(top.removeFromRight(180));
        picker.layout(top);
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
        compLock.setBounds(r);
    }

    vx::Mixer& mixer;
    ChannelPicker picker;
    EqCard eq;
    ModCard gate, comp, denoise;
    struct Catcher : juce::Component
    {
        std::function<void()> onClick;
        Catcher() { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
        void mouseDown(const juce::MouseEvent&) override { if (onClick) onClick(); }
    } compLock;
    Pill magicBtn { tx("Réglage magique"), Pill::Look::grad };
    std::unique_ptr<MagicPage> magic;
    std::function<void()> onTuned;  // every setting may have changed
    std::function<void(const juce::String&)> onLocked;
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
        del.setTooltip(tx("Supprimer ce son"));
        del.onClick = [this] { if (onDelete) onDelete(); };
        addAndMakeVisible(del);
        cut.setTooltip(tx("Couper ou renommer ce son"));
        cut.onClick = [this] { if (onCut) onCut(); };
        addAndMakeVisible(cut);
        momentary(key);
        key.setTooltip(tx("Choisir la touche qui joue ce son, même en jeu (Échap = retirer la touche)"));
        key.onClick = [this] { if (onBind) onBind(); };
        setKey(keyCode);
        addAndMakeVisible(key);
        word.setTooltip(tx("Mot magique : dis un mot, et ce son part"));
        word.onClick = [this] { if (onWord) onWord(); };
        addAndMakeVisible(word);
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }

    static juce::Colour tintOf(int i) { return juce::Colour::fromHSV(std::fmod(0.86f + 0.13f * (float) i, 1.0f), 0.5f, 1.0f, 1.0f); }

    void paint(juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced(6.0f);
        const auto tint = tintOf(index);
        const float dim = locked ? 0.45f : 1.0f;
        g.setColour(playing ? tint.withAlpha(0.16f) : over ? cardTop.brighter(0.06f) : cardTop);
        g.fillRoundedRectangle(r, 16.0f);
        const auto chip = juce::Rectangle<float>(34.0f, 34.0f).withPosition(r.getX() + 12.0f, r.getY() + 12.0f);
        g.setColour(tint.withAlpha((playing ? 1.0f : 0.16f) * dim));
        g.fillRoundedRectangle(chip, 10.0f);
        drawIcon(g, locked ? "lock" : playing ? "wave" : "play", chip.reduced(8.0f), playing ? dark : tint.withAlpha(dim), 1.8f, !locked && !playing);
        g.setColour(text.withAlpha(dim));
        g.setFont(font(14.0f, true));
        g.drawText(name, r.withTrimmedLeft(56.0f).withTrimmedRight(62.0f).withTrimmedTop(12.0f).withHeight(34.0f), juce::Justification::centredLeft, true);
        g.setColour(muted);
        g.setFont(font(12.0f));
        g.drawText(playing ? tx("Lecture…") : locked ? tx("Premium") : meta,
                   r.reduced(14.0f).withTrimmedRight(114.0f).removeFromBottom(18.0f), juce::Justification::centredLeft, true);
    }

    void setKey(int code)
    {
        key.setButtonText(code > 0 ? juce::KeyPress(code).getTextDescription().toUpperCase() : tx("+ Touche"));
        key.setToggleState(code > 0, juce::dontSendNotification);
    }

    void resized() override
    {
        del.setBounds(getWidth() - 40, 12, 28, 28);
        cut.setBounds(getWidth() - 67, 12, 28, 28);
        key.setBounds(getWidth() - 96, getHeight() - 40, 80, 26);
        word.setBounds(getWidth() - 125, getHeight() - 41, 28, 28);
    }
    void mouseEnter(const juce::MouseEvent&) override { over = true; repaint(); }
    void mouseExit(const juce::MouseEvent&) override { over = false; repaint(); }
    void mouseUp(const juce::MouseEvent& e) override { if (e.mouseWasClicked() && onPlay) onPlay(); }

    int index;
    juce::String name, meta;
    Pill del, key { "", Pill::Look::chan };
    struct Small : juce::Button  // lit: the sound has a word
    {
        Small(const char* i, const juce::String& n) : juce::Button(n), icon(i) { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
        void paintButton(juce::Graphics& g, bool hot, bool) override { drawIcon(g, icon, getLocalBounds().toFloat().reduced(7.0f), getToggleState() ? cyan : hot ? ui::text : muted, 1.7f); }
        const char* icon;
    } cut { "cut", tx("Couper ou renommer ce son") }, word { "mic", tx("Mot magique") };
    bool playing = false, over = false, locked = false;
    std::function<void()> onPlay, onDelete, onBind, onCut, onWord;
};

// The last tile of the soundboard: adds a file. With no sound yet, a second one puts three to start with
struct AddTile : juce::Component
{
    AddTile(const juce::String& t, const juce::String& h) : title(t), hint(h) { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
    const juce::String title, hint;
    juce::String busy;  // the file on its way in
    void paint(juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced(6.5f);
        juce::Path outline, dashed;
        outline.addRoundedRectangle(r, 16.0f);
        const float dashes[] { 6.0f, 6.0f };
        juce::PathStrokeType(1.5f).createDashedStroke(dashed, outline, dashes, 2);
        g.setColour(isMouseOver() ? cyan : juce::Colours::white.withAlpha(0.18f));
        g.fillPath(dashed);
        g.setColour(text);
        g.setFont(font(14.0f, true));
        g.drawText(busy.isEmpty() ? title : tx("Import en cours…"), r.withTrimmedBottom(r.getHeight() * 0.5f - 2.0f), juce::Justification::centredBottom, true);
        g.setColour(muted);
        g.setFont(font(12.0f));
        g.drawText(busy.isEmpty() ? hint : busy, r.withTrimmedTop(r.getHeight() * 0.5f + 4.0f).reduced(8.0f, 0.0f), juce::Justification::centredTop, true);
    }
    void mouseEnter(const juce::MouseEvent&) override { repaint(); }
    void mouseExit(const juce::MouseEvent&) override { repaint(); }
    void mouseUp(const juce::MouseEvent& e) override { if (e.mouseWasClicked() && onClick) onClick(); }
    std::function<void()> onClick;
};

struct BoardPage : juce::Component, juce::FileDragAndDropTarget
{
    BoardPage(vx::Soundboard& b, vx::Memory& mem, vx::Bed& bed, vx::Mixer& mixer, vx::WordEar& e, juce::PropertiesFile& p, std::function<double()> rateFn)
        : board(b), ear(e), props(p), rate(std::move(rateFn)), memory(mem), grab(mem, p), music(bed, mixer, p), testBtn(tx("Test micro 5 s")), stopBtn(tx("Tout arrêter"))
    {
        for (auto* p : { &readyBtn, &testBtn, &stopBtn, &voiceBtn, &sayBtn }) momentary(*p);
        grabKey = props.getIntValue("grabKey", 0);
        showGrabKey();
        grab.key.onClick = [this] { startCapture(kGrab); };
        grab.now.onClick = [this] { catchIt(true); };
        addTile.onClick = [this] { choose(); };
        startTile.onClick = [this]
        {
            juce::StringArray three;
            for (size_t i = 0; i < readySounds().size(); ++i) for (auto* k : { "corne", "talent", "triste" }) if (juce::String(readySounds()[i].first) == k) three.add(readyFile(i).getFullPathName());
            importFiles(three);
        };
        readyBtn.setToggleState(true, juce::dontSendNotification);
        readyBtn.onClick = [this] { openLibrary(); };
        sayBtn.setToggleState(true, juce::dontSendNotification);
        sayBtn.onClick = [this] { sayIt(phrase.getText()); };
        voiceBtn.onClick = [this] { chooseVoice(); };
        phrase.setFont(font(14.0f));
        phrase.setIndents(14, 0);
        phrase.setJustification(juce::Justification::centredLeft);
        phrase.setInputRestrictions(300);
        phrase.setTextToShowWhenEmpty(tx("Écris une phrase : une voix la lit dans ton micro"), muted);
        for (int id : { juce::TextEditor::backgroundColourId, juce::TextEditor::outlineColourId, juce::TextEditor::focusedOutlineColourId, juce::TextEditor::shadowColourId })
            phrase.setColour(id, juce::Colours::transparentBlack);  // the rounded field is drawn by paint
        phrase.onReturnKey = [this] { sayIt(phrase.getText()); };
        showVoice();
        testBtn.onClick = [this] { if (board.testStatus() == 0) board.startTest(rate()); };
        testBtn.setTooltip(tx("Enregistre 5 s puis te les fait réécouter dans le casque"));
        stopBtn.onClick = [this] { board.stopAll(); };
        stopBtn.setTooltip(tx("Raccourci : Espace"));
        board.even.store(props.getBoolValue("boardEven", true));
        evenBtn.setToggleState(board.even.load(), juce::dontSendNotification);
        evenBtn.setTooltip(tx("Les sons trop forts baissent, les trop faibles montent. Éteint, chacun garde le volume de son fichier"));
        evenBtn.onClick = [this] { board.even.store(evenBtn.getToggleState()); props.setValue("boardEven", evenBtn.getToggleState()); };

        ghostBtn.setTooltip(tx("Toutes les 1 à 4 minutes, un de tes sons part tout seul dans ton micro. S'éteint quand tu fermes l'appli"));
        tellBtn.setTooltip(tx("Tes potes demandent comment tu fais ? Colle-leur le lien : ils essaient dans leur navigateur."));
        tellBtn.onClick = [this]
        {
            juce::SystemClipboard::copyTextToClipboard(tx("Ta phrase en chanson, c'était Visxeur Audio. Essaie ici, sans rien installer : https://vx.visstickcb.workers.dev/tube"));
            tellBtn.setVisible(false);
            say(tx("Copié. Colle-le dans Discord."), false);
        };
        addChildComponent(tellBtn);  // shown once a song went to the friends
        ghostBtn.onClick = [this]
        {
            if (ghostBtn.getToggleState() && board.size() == 0) { ghostBtn.setToggleState(false, juce::dontSendNotification); say(tx("Ajoute d'abord un son."), true); return; }
            ghostIn = wait();
            say(ghostBtn.getToggleState() ? tx("Fantôme : le premier son part dans 1 à 4 minutes. Tes potes vont chercher longtemps.") : juce::String(), false);
        };

        styleLabel(volLabel, 13.0f, muted);
        volLabel.setText(tx("Volume"), juce::dontSendNotification);
        styleSlider(vol, juce::Slider::LinearHorizontal, -60.0, 6.0, 0.5, board.gainDb.load(), 0.0, magenta);
        styleLabel(volVal, 13.0f, text);
        volVal.setText(db1(board.gainDb.load()), juce::dontSendNotification);
        vol.onValueChange = [this]
        {
            board.gainDb.store((float) vol.getValue());
            volVal.setText(db1(vol.getValue()), juce::dontSendNotification);
        };
        styleLabel(msg, 13.0f, muted);
        grid.addAndMakeVisible(addTile);
        grid.addChildComponent(startTile);

        view.setViewedComponent(&grid, false);
        view.setScrollBarsShown(true, false);
        view.setScrollBarThickness(8);
        for (auto* c : std::initializer_list<juce::Component*> { &grab, &music, &readyBtn, &testBtn, &stopBtn, &evenBtn, &ghostBtn, &phrase, &voiceBtn, &sayBtn, &volLabel, &vol, &volVal, &msg, &view })
            addAndMakeVisible(c);
        rebuild();
    }

    void openLibrary()
    {
        library = std::make_unique<Library>(board);
        juce::Component::SafePointer<BoardPage> self(this);
        library->onClose = [self] { juce::MessageManager::callAsync([self] { if (self != nullptr) self->library = nullptr; }); };  // not from inside its own button
        library->onAdd = [this](const juce::File& f)
        {
            importFiles({ f.getFullPathName() });
        };
        addAndMakeVisible(*library);
        library->setBounds(getLocalBounds());
    }

    // The part of a sound a pad plays and its name. Saved per file name, like the keys
    void openScissors(int i)
    {
        scissors = std::make_unique<Scissors>(board, i);
        juce::Component::SafePointer<BoardPage> self(this);
        scissors->onClose = [self] { juce::MessageManager::callAsync([self] { if (self != nullptr) self->scissors = nullptr; }); };
        scissors->onKeep = [self, i](double from, double to, const juce::String& name)
        {
            juce::MessageManager::callAsync([self, i, from, to, name]
            {
                if (self == nullptr || i >= self->board.size()) return;
                self->scissors = nullptr;
                const int key = self->keys[(size_t) i];
                const auto oldBind = self->bindKey(i), oldCut = cutKey(self->board.clip(i).file), oldWord = wordOf(self->board.clip(i));
                juce::String err;
                const bool ok = self->board.recut(i, from, to, name, err);
                self->props.removeValue(oldBind);
                self->props.removeValue(oldCut);
                if (key > 0) self->props.setValue(self->bindKey(i), key);
                const auto& c = self->board.clip(i);
                self->ear.move(oldWord, wordOf(c));
                if (c.to > c.from) self->props.setValue(cutKey(c.file), juce::String(c.from, 3) + " " + juce::String(c.to, 3));
                self->props.saveIfNeeded();
                self->say(ok ? tx("Son enregistré : ") + c.name : err, !ok);
                self->rebuild();
            });
        };
        scissors->onSong = [self](std::shared_ptr<vx::Clip> c, double from, double to, int style, const juce::String& name)
        {
            juce::MessageManager::callAsync([self, c, from, to, style, name]
            {
                if (self == nullptr) return;
                self->scissors = nullptr;
                self->sing(c, from, to, style, name + " " + songStyle(style), false);
            });
        };
        addAndMakeVisible(*scissors);
        scissors->setBounds(getLocalBounds());
    }

    static juce::String cutKey(const juce::File& f) { return "cut/" + f.getFileName(); }
    static juce::String wordOf(const vx::Clip& c) { return "son/" + c.file.getFileName(); }
    static std::pair<double, double> cutOf(const juce::PropertiesFile& p, const juce::File& f)
    {
        const auto v = p.getValue(cutKey(f));
        return { v.upToFirstOccurrenceOf(" ", false, false).getDoubleValue(), v.fromFirstOccurrenceOf(" ", false, false).getDoubleValue() };
    }

    // The last thing said becomes a pad. The 30 seconds stay in its file: the scissors can take more of them
    void catchIt(bool show)
    {
        if (!grab.on) return;
        if (const auto song = onAir.lock(); song != nullptr && board.isPassing(song.get())) { board.play(nullptr, false); say({}, false); return; }  // the same key cuts the song
        std::shared_ptr<vx::Clip> c = memory.take();
        if (c == nullptr) { say(tx("Rien entendu ces 30 dernières secondes."), true); board.blip(false); return; }
        const auto [a, b] = vx::lastMoment(c->pcm.data(), c->frames, (int) c->rate);
        if (grab.song.getToggleState())
        {
            lastStyle = (lastStyle + 1 + dice.nextInt(2)) % 3;  // never twice the same in a row
            board.blip(true);
            sing(c, juce::jmax(a / c->rate, b / c->rate - 7.0), b / c->rate, lastStyle, tx("Chanson ") + juce::Time::getCurrentTime().formatted(tx("%Hh%M")), true);
            return;
        }
        const int before = board.size();
        add(*c, tx("Attrapé ") + juce::Time::getCurrentTime().formatted(tx("%Hh%M")), a / c->rate, b / c->rate);
        if (board.size() == before) { board.blip(false); return; }
        board.blip(true);
        if (show) openScissors(before);
    }

    // A sentence of a sound becomes a song, away from the UI thread, then a pad. live: it goes to the friends at once, else to the headphones only
    void sing(std::shared_ptr<vx::Clip> c, double from, double to, int style, const juce::String& title, bool live)
    {
        if (singing) return;
        singing = true;
        say(tx("Je compose…"), false);
        juce::Component::SafePointer<BoardPage> self(this);
        juce::Thread::launch([self, c, from, to, style, title, live]
        {
            auto song = vx::sing(*c, from, to, style);
            juce::MessageManager::callAsync([self, song, title, live]
            {
                if (self == nullptr) return;
                self->singing = false;
                if (song != nullptr)
                {
                    self->board.play(song, !live);
                    if (live) { self->onAir = song; self->tellBtn.setVisible(true); }
                    if (live && self->limit >= 0 && self->board.size() >= self->limit) return self->say(tx("La chanson passe dans ton micro. Soundboard pleine : elle n'est pas gardée."), false);
                    self->sung = live ? tx("La chanson passe dans ton micro. Rappuie pour la couper.") : tx("Ta chanson est prête, toi seul l'entends. Clique dessus pour l'envoyer à tes potes.");
                    return self->add(*song, title);
                }
                self->say(tx("Je n'entends pas de phrase dans ce son."), true);
                self->board.blip(false);
            });
        });
    }

    void say(const juce::String& t, bool bad)
    {
        msg.setColour(juce::Label::textColourId, bad ? hot : muted);
        msg.setText(t, juce::dontSendNotification);
    }

    // The voice's own name, without its maker: "Hortense"
    static juce::String shortName(const vx::Speaker& s) { return juce::String::fromUTF8(s.name.c_str()).replace("Microsoft ", "").upToFirstOccurrenceOf(" - ", false, false).replace(" Desktop", "").trim(); }
    void showVoice()
    {
        if (voices.empty()) voices = vx::speakers();
        const auto id = props.getValue("speaker").toStdString();
        auto it = std::find_if(voices.begin(), voices.end(), [&](auto& v) { return v.id == id; });
        if (it == voices.end()) it = voices.begin();
        speaker = it == voices.end() ? std::string() : it->id;
        voiceBtn.setButtonText(it == voices.end() ? juce::String(tx("Aucune voix")) : shortName(*it));
    }
    void chooseVoice()
    {
        juce::PopupMenu m;
        for (size_t i = 0; i < voices.size(); ++i)
            m.addItem((int) i + 1, shortName(voices[i]) + tx("  ·  ") + juce::String::fromUTF8(voices[i].name.c_str()).fromFirstOccurrenceOf(" - ", false, false), true, voices[i].id == speaker);
        juce::Component::SafePointer<BoardPage> self(this);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(voiceBtn).withStandardItemHeight(32), [self](int r)
        {
            if (self == nullptr || r < 1) return;
            self->props.setValue("speaker", juce::String(self->voices[(size_t) r - 1].id));
            self->showVoice();
        });
    }

    // Read on another thread, then played like a sound of the board: Discord and the headphones hear it
    bool canSay() const { return !voices.empty(); }
    void sayIt(const juce::String& asked)
    {
        const auto words = asked.trim();
        if (words.isEmpty() || saying) return;
        saying = true;
        sayBtn.setEnabled(false);
        juce::Component::SafePointer<BoardPage> self(this);
        juce::Thread::launch([self, words = words.toStdString(), who = speaker]
        {
            auto c = std::make_shared<vx::Clip>();
            const bool ok = vx::speak(words, who, c->pcm);
            c->frames = (int) c->pcm.size();
            juce::MessageManager::callAsync([self, c, ok]
            {
                if (self == nullptr) return;
                self->saying = false;
                self->sayBtn.setEnabled(true);
                self->msg.setColour(juce::Label::textColourId, ok ? muted : hot);
                self->msg.setText(ok ? juce::String() : tx("Aucune voix : ajoute-en une dans Windows (Heure et langue, Voix)"), juce::dontSendNotification);
                if (!ok) return;
                self->board.play(c, false);
                self->phrase.selectAll();  // ready for the next sentence
            });
        });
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

    // One after the other, away from the UI thread: a long video does not freeze the window. ours: made by this app, deleted once it is in
    void importFiles(const juce::StringArray& paths, double from = 0.0, double to = 0.0, bool ours = false)
    {
        for (auto& p : paths) coming.push_back({ juce::File(p), from, to, ours });
        if (addTile.busy.isNotEmpty() || coming.empty()) return;
        came = 0;
        trouble = note = {};
        bringNext();
    }

    void bringNext()
    {
        if (!coming.empty() && limit >= 0 && board.size() >= limit)
        {
            trouble = tx("Version gratuite : ") + juce::String(limit) + tx(" sons maximum. Premium = sons illimités.");
            if (onLocked) onLocked(trouble);
            for (auto& c : coming) if (c.ours) c.file.deleteFile();
            coming.clear();
        }
        const bool over = coming.empty();
        addTile.busy = over ? juce::String() : coming.front().file.getFileName();
        addTile.repaint();
        if (over)
        {
            const auto song = std::exchange(sung, {});
            say(trouble.isNotEmpty() ? trouble : song.isNotEmpty() ? song : juce::String(came) + (came > 1 ? tx(" sons importés") : tx(" son importé")) + note, trouble.isNotEmpty());
            rebuild();
            if (library != nullptr) { library->say(msg.getText(), trouble.isNotEmpty()); library->refresh(); }
            else if (came == 1 && scissors == nullptr && video) openScissors(board.size() - 1);  // the moment to keep is somewhere in there
            return;
        }
        say(tx("Import en cours…"), false);
        const auto c = coming.front();
        coming.erase(coming.begin());
        juce::Component::SafePointer<BoardPage> self(this);
        juce::Thread::launch([self, c]
        {
            juce::String err;
            auto clip = vx::Soundboard::bring(c.file, err, c.from, c.to);
            if (c.ours) c.file.deleteFile();
            juce::MessageManager::callAsync([self, c, clip, err]
            {
                if (self == nullptr) return;
                if (clip == nullptr) self->trouble = err;
                else
                {
                    self->board.add(clip);
                    ++self->came;
                    self->video = clip->seconds() > 10.0 && !c.file.hasFileExtension(clip->file.getFileExtension());
                    if (clip->seconds() > vx::Soundboard::kMaxSeconds - 0.01) self->note = tx(". Un son dure 2 minutes au plus : le début est gardé.");
                    if (c.to > c.from)
                    {
                        self->props.setValue(cutKey(clip->file), juce::String(c.from, 3) + " " + juce::String(c.to, 3));
                        self->props.saveIfNeeded();
                    }
                }
                self->bringNext();
            });
        });
    }

    // A sound made here (a sentence of the booth, a moment of Discord) becomes a pad, with the limit of the free version
    void add(const vx::Clip& c, const juce::String& title, double from = 0.0, double to = 0.0)
    {
        const auto f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("VisxeurSons").getChildFile(juce::File::createLegalFileName(title) + ".wav");
        juce::String err;
        if (vx::saveWav(c, f)) importFiles({ f.getFullPathName() }, from, to, true);
        else say(tx("Impossible d'enregistrer le son sur le disque."), true);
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
            p->onCut = [this, i] { openScissors(i); };
            p->onWord = [this, i] { if (onMagic) onMagic(wordOf(board.clip(i)), board.clip(i).name); };
            p->word.setToggleState(ear.has(wordOf(board.clip(i))), juce::dontSendNotification);
            juce::Component::SafePointer<BoardPage> self(this);
            p->onDelete = [this, i, self]
            {
                props.removeValue(bindKey(i));
                props.removeValue(cutKey(board.clip(i).file));
                ear.drop(wordOf(board.clip(i)));
                board.remove(i);
                // Rebuild after this click handler returns: it belongs to the pad that rebuild deletes
                juce::MessageManager::callAsync([self] { if (self != nullptr) self->rebuild(); });
            };
            grid.addAndMakeVisible(*p);
            pads.push_back(std::move(p));
        }
        layoutPads();
        if (onChange) onChange();
    }
    std::function<void()> onChange;  // the list of sounds is another one
    int keyOf(int i) const { return keys[(size_t) i]; }
    void flipGrab()  // on without a key yet: it asks for one
    {
        grab.turn(!grab.on);
        if (grab.on && grabKey <= 0) startCapture(kGrab);
    }

    // Binds are saved per file name, so they follow the sound across restarts and reordering
    juce::String bindKey(int i) const { return "bind/" + board.clip(i).file.getFileName(); }

    void startCapture(int i)
    {
        if (capturing >= 0 && capturing < (int) pads.size()) pads[(size_t) capturing]->setKey(keys[(size_t) capturing]);
        showGrabKey();
        capturing = i;
        (i == kGrab ? grab.key : pads[(size_t) i]->key).setButtonText(tx("Appuie…"));
        setWantsKeyboardFocus(true);
        grabKeyboardFocus();
        msg.setColour(juce::Label::textColourId, cyan);
        msg.setText(tx("Appuie sur la touche pour « ") + (i == kGrab ? grab.title : board.clip(i).name) + tx(" » · Échap pour retirer"), juce::dontSendNotification);
    }

    bool keyPressed(const juce::KeyPress& k) override
    {
        if (capturing == kGrab)
        {
            capturing = -1;
            grabKey = k == juce::KeyPress::escapeKey ? 0 : k.getKeyCode();
            grabHeld = true;
            props.setValue("grabKey", grabKey);
            props.saveIfNeeded();
            showGrabKey();
            if (grabKey > 0 && !grab.on) grab.turn(true);
            say(grabKey > 0 ? tx("Appuie dessus quand un pote sort une dinguerie, même en jeu.") : tx("Touche retirée"), false);
            return true;
        }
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
    void pollKeys(bool typing)  // typing in this window: letters are text
    {
        for (size_t i = 0; i < keys.size(); ++i)
        {
            if (keys[i] <= 0 || (int) i == capturing) continue;
            const bool down = vx::keyDown(keys[i]);
            if (down && !held[i] && !typing) trigger((int) i);
            held[i] = down;
        }
        if (grabKey <= 0 || capturing == kGrab) return;
        const bool down = vx::keyDown(grabKey);
        if (down && !grabHeld && !typing) catchIt(false);
        grabHeld = down;
    }
    void showGrabKey()
    {
        grab.key.setButtonText(grabKey > 0 ? tx("Touche : ") + juce::KeyPress(grabKey).getTextDescription().toUpperCase() : tx("+ Touche"));
        grab.key.setToggleState(grabKey > 0, juce::dontSendNotification);
    }

    // The app is locked: it listens to no program. Afterwards the 30 seconds come back as they were set, the music waits for a click
    void hold(bool on)
    {
        if (on) { memory.listenTo({}); music.turn(false); }
        else grab.turn(grab.on);
    }
    bool isBound(int keyCode) const { return keyCode > 0 && (keyCode == grabKey || std::find(keys.begin(), keys.end(), keyCode) != keys.end()); }

    void trigger(int i)
    {
        if (limit >= 0 && i >= limit) { if (onLocked) onLocked(tx("Ce son est au-delà des ") + juce::String(limit) + tx(" sons de la version gratuite.")); }
        else if (i < board.size()) board.toggle(i);
    }

    // 30 Hz from the main timer. "Fantôme": now and then one of the sounds leaves by itself, never twice the same in a row.
    // A microphone the player has closed stays silent: the sound waits until it opens
    void haunt(bool shut)
    {
        if (!ghostBtn.getToggleState() || --ghostIn > 0 || shut) return;
        ghostIn = wait();
        const int n = limit >= 0 ? juce::jmin(limit, board.size()) : board.size();
        if (n == 0) return;
        int i = dice.nextInt(n);
        if (n > 1 && i == lastGhost) i = (i + 1) % n;
        lastGhost = i;
        if (!board.isPlaying(i)) board.toggle(i);
    }
    int wait() { return 30 * (60 + dice.nextInt(180)); }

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
        if (library != nullptr) library->refresh();
        if (scissors != nullptr) scissors->refresh();
        grab.refresh();
        music.refresh();
        const int t = board.testStatus();
        const juce::String label = t == 1 ? tx("● Enregistrement…") : t == 2 ? tx("Écoute du test…") : tx("Test micro 5 s");
        if (testBtn.getButtonText() != label) testBtn.setButtonText(label);
    }

    void paint(juce::Graphics& g) override
    {
        paintCard(g, speech.toFloat());
        g.setColour(juce::Colours::white.withAlpha(0.05f));
        g.fillRoundedRectangle(phrase.getBounds().toFloat(), 12.0f);
    }
    void paintOverChildren(juce::Graphics& g) override
    {
        if (!dragOver) return;
        const auto r = getLocalBounds().toFloat().reduced(2.0f);
        g.setColour(dark.withAlpha(0.86f));
        g.fillRoundedRectangle(r, 18.0f);
        g.setColour(cyan);
        g.drawRoundedRectangle(r, 18.0f, 2.0f);
        g.setFont(font(24.0f, true));
        g.drawText(tx("Lâche pour importer"), r, juce::Justification::centred, false);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        if (library != nullptr) library->setBounds(r);
        if (scissors != nullptr) scissors->setBounds(r);
        auto cards = r.removeFromTop(118);
        grab.setBounds(cards.removeFromLeft((cards.getWidth() - 12) / 2));
        cards.removeFromLeft(12);
        music.setBounds(cards);
        r.removeFromTop(12);
        speech = r.removeFromTop(62);
        auto s = speech.reduced(16, 11);
        sayBtn.setBounds(s.removeFromRight(110).expanded(3, 0));
        s.removeFromRight(8);
        voiceBtn.setBounds(s.removeFromRight(150).expanded(3, 0));
        s.removeFromRight(8);
        phrase.setBounds(s);
        r.removeFromTop(12);
        auto bar = r.removeFromTop(38);
        readyBtn.setBounds(bar.removeFromLeft(140));
        bar.removeFromLeft(4);
        testBtn.setBounds(bar.removeFromLeft(160));
        bar.removeFromLeft(4);
        stopBtn.setBounds(bar.removeFromLeft(130));
        bar.removeFromLeft(4);
        evenBtn.setBounds(bar.removeFromLeft(140));
        bar.removeFromLeft(4);
        ghostBtn.setBounds(bar.removeFromLeft(110));
        volVal.setBounds(bar.removeFromRight(64));
        bar.removeFromRight(6);
        vol.setBounds(bar.removeFromRight(juce::jmin(220, bar.getWidth() - 74)));
        volLabel.setBounds(bar.removeFromRight(58));
        auto line = r.removeFromTop(28).withTrimmedLeft(4);
        tellBtn.setBounds(line.removeFromRight(240));
        msg.setBounds(line);
        view.setBounds(r);
        layoutPads();
    }

    void layoutPads()
    {
        const int w = juce::jmax(200, view.getWidth() - 10);
        const int cols = juce::jmax(1, w / 190);
        const int pw = w / cols, ph = 110;
        for (size_t i = 0; i < pads.size(); ++i)
            pads[i]->setBounds((int) (i % (size_t) cols) * pw, (int) (i / (size_t) cols) * ph, pw, ph);
        addTile.setBounds((int) (pads.size() % (size_t) cols) * pw, (int) (pads.size() / (size_t) cols) * ph, pw, ph);
        startTile.setBounds(addTile.getBounds().translated(pw, 0).withWidth(pw * 2));
        startTile.setVisible(pads.empty());
        grid.setSize(w, (int) (pads.size() / (size_t) cols + 1) * ph);
    }

    vx::Soundboard& board;
    vx::WordEar& ear;
    std::function<void(const juce::String&, const juce::String&)> onMagic;  // teach a word that plays this sound
    juce::PropertiesFile& props;
    std::function<double()> rate;
    std::vector<int> keys;
    std::vector<bool> held;
    static constexpr int kGrab = 1 << 20;  // "capturing": a pad, the grab key, or -1
    int capturing = -1, grabKey = 0;
    bool grabHeld = true;
    vx::Memory& memory;
    GrabCard grab;
    MusicCard music;
    AddTile addTile { tx("+ Ajouter un son"), tx("MP3, WAV, vidéo… ou glisse-le ici") }, startTile { tx("Commencer avec 3 sons"), tx("Corne de stade, Skill issue, Trombone triste") };
    struct Coming { juce::File file; double from, to; bool ours; };
    std::vector<Coming> coming;
    juce::String trouble, note, sung;
    std::weak_ptr<vx::Clip> onAir;  // the last song sent by the key
    bool singing = false;
    int lastStyle = 0;
    int came = 0;
    bool video = false;
    Pill readyBtn { tx("Sons prêts"), Pill::Look::grad }, testBtn, stopBtn, evenBtn { tx("Même volume"), Pill::Look::chan }, ghostBtn { tx("Fantôme"), Pill::Look::chan }, tellBtn { tx("Copier le lien pour tes potes") }, voiceBtn { {} }, sayBtn { tx("Parler"), Pill::Look::grad };
    juce::TextEditor phrase;
    std::vector<vx::Speaker> voices;
    std::string speaker;
    bool saying = false;
    juce::Rectangle<int> speech;
    std::unique_ptr<Library> library;
    std::unique_ptr<Scissors> scissors;
    juce::Label volLabel, volVal, msg;
    juce::Slider vol;
    Scroller view;
    juce::Component grid;
    std::vector<std::unique_ptr<Pad>> pads;
    std::unique_ptr<juce::FileChooser> chooser;
    bool dragOver = false;
    juce::Random dice;
    int ghostIn = 0, lastGhost = -1;
    int limit = -1;
    std::function<void(const juce::String&)> onLocked;
};

} // namespace ui

using ui::tx;
using ui::apiError;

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

constexpr int kHeader = 56, kRail = 92;

const ui::Explained& explained(int tab)
{
    static const ui::Explained all[] {
        { 7, "Accueil", "Ta voix, tes sons et l'essentiel, au même endroit. En haut, tu vois si tes potes t'entendent.",
          { "La ligne du haut est verte ? Tout marche. Sinon, son bouton répare.", "Clique sur une voix : elle est en place, partout.", "Clique sur un son : il part dans ton micro." },
          "« Test 5 s » t'enregistre et te fait écouter ce que tes potes entendent." },
        { 0, "Mixeur", "Règle le volume de tout ce que Discord entend : ta voix, tes sons, ta musique.",
          { "Monte ou baisse un curseur.", "« Muet » fait taire une voie. Tu peux donner une touche à ton micro pour le couper en jeu.", "« S'écouter », en haut, te fait entendre ta voix dans ton casque." },
          "Si ça passe dans le rouge, baisse un peu : ta voix reste propre." },
        { 1, "Effets", "Nettoie ta voix : moins de bruit de clavier, de ventilateur et de souffle.",
          { "Clique sur « Réglage magique ».", "Tais-toi, puis parle : 9 secondes suffisent.", "Écoute avant et après, puis garde les réglages si ça te plaît." },
          "Tu peux tout affiner ensuite, un bouton à la fois." },
        { 6, "Égaliseur", "Change le son du jeu dans ton casque, et ta voix pour Discord. Chacun a son réglage.",
          { "Choisis « Son du jeu » ou « Ton micro ».", "Clique sur un réglage tout prêt : Entendre les pas, Bass boost…", "Bouge un curseur : à gauche les basses, à droite les aigus." },
          "« Désactivé » te rend le son normal tout de suite." },
        { 4, "Voix", "Change ta voix en direct : Discord et tes jeux entendent le personnage.",
          { "Clique sur une voix.", "Écoute-toi dans la cabine d'essai.", "Donne-lui une touche ou un mot magique pour l'allumer en jeu." },
          "« Normal » te rend ta vraie voix." },
        { 3, "Soundboard", "Joue des sons dans ton micro : tes amis les entendent.",
          { "Prends un son dans « Sons prêts », ou ajoute un fichier.", "Donne-lui une touche ou un mot magique.", "Appuie dessus ou dis-le, même en jeu." },
          "« Attrape ça » récupère les 30 dernières secondes de Discord." },
        { 2, "Sortie", "Dit à Visxeur quel micro et quel casque utiliser.",
          { "Choisis ton vrai micro et ton casque.", "Installe VB-CABLE d'un clic s'il manque.", "Dans Discord, laisse le micro sur « Par défaut »." },
          "Tes potes trop bas ? « Jeu ou potes » les met devant, ou baisse le jeu quand ils parlent." },
        { 5, "Forum", "Les réglages et les soundboards de la communauté.",
          { "Regarde les récents ou les populaires.", "Clique sur « Installer » : c'est chez toi.", "« Config » et « Soundboard » partagent les tiens." },
          "Publier et installer demande le Premium. Regarder et aimer, non." } };
    return ui::explainedIn(all, tab);
}
} // namespace

// ---------------------------------------------------------------- MainComponent

static bool sharedBool(const juce::String& key);

// One end of VB-CABLE among these devices: "CABLE Input", "CABLE Output". Windows also knows the first one as "Speakers (VB-Audio Virtual Cable)", in its own
// language. "CABLE In 16 Ch" is another way in
static juce::String cableEnd(const juce::StringArray& names, const char* known)
{
    for (const auto* k : { known, "VB-Audio Virtual Cable" })
        for (auto& n : names)
            if (n.containsIgnoreCase(k) && !n.containsIgnoreCase("16 Ch")) return n;
    return {};
}

MainComponent::MainComponent()
{
    setOpaque(true);
    setWantsKeyboardFocus(true);
    ui::still = vx::animationsOff();
    ui::wear();
    ui::theme().dress();
    juce::LookAndFeel::setDefaultLookAndFeel(&ui::theme());  // dialogs and menus in the app's colours

    juce::PropertiesFile::Options opts;
    opts.applicationName = "VisxeurAudio";
    opts.folderName = "VisxeurAudio";
    opts.filenameSuffix = ".settings";
    opts.osxLibrarySubFolder = "Application Support";
    props = std::make_unique<juce::PropertiesFile>(opts);
    ear = std::make_unique<vx::WordEar>(*props, [](double fs) -> vx::WordEar::Clean  // its own: the words stay the same whatever the effects are set to, and a keyboard is no word
    {
        auto d = std::make_shared<vx::Denoise>();
        d->prepare(fs);
        return [d](float v) { return (float) d->process(v, 1.0); };
    });
    ear->onWord = [this](const juce::String& to) { wordSaid(to); };
    loadSettings();  // before the pages exist: they read their initial values from the mixer
    game = std::make_unique<ui::GameSound>(*props);
    levels = std::make_unique<vx::Levels>(props->getFile().getSiblingFile("volumes.txt").getFullPathName().toStdString());
    balance();
    currentTab = juce::jlimit(0, (int) kHome, props->getIntValue("startTab", kHome));  // only the build machine's tests write it
    pcAuto = props->getBoolValue("pcAuto", true);
    board.loadSaved([this](const juce::File& f) { return ui::BoardPage::cutOf(*props, f); });
    logo = juce::ImageCache::getFromMemory(BinaryData::logo_png, BinaryData::logo_pngSize);

    brand.setText("VISXEUR AUDIO", juce::dontSendNotification);
    brand.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(brand);

    listen.setToggleState(mixer.monitorOn.load(), juce::dontSendNotification);
    listen.setTooltip(tx("Entendre ta voix traitée dans le casque · raccourci F"));
    listen.onClick = [this] { mixer.monitorOn.store(listen.getToggleState()); };
    addAndMakeVisible(listen);
    addAndMakeVisible(flags);
    skinBtn.onClick = [this] { juce::CallOutBox::launchAsynchronously(std::make_unique<ui::SkinPicker>([this](int tier) { return account->opens(tier); }, [this](const ui::Skin& s) { askPremium(tx("Le thème ") + tx(s.name) + (s.tier == 1 ? tx(" est réservé aux Boosters et au Premium.") : tx(" est réservé au Premium.")), s.tier); }, [this] { reskin(); }), skinBtn.getBounds(), this); };
    helpBtn.onClick = [this] { juce::CallOutBox::launchAsynchronously(std::make_unique<ui::ExplainPanel>(explained(currentTab)), helpBtn.getBounds(), this); };
    addAndMakeVisible(skinBtn);
    addAndMakeVisible(helpBtn);
    findBtn.onClick = [this] { find(); };
    addAndMakeVisible(findBtn);
    remote = std::make_unique<vx::Remote>(*props);
    remote->onDo = [self = juce::Component::SafePointer<MainComponent>(this)](const juce::var& v) { if (self != nullptr) self->phoneAsks(v); };
    ui::momentary(phoneBtn);
    ui::momentary(setupBtn);
    setupBtn.onClick = [this] { openSetup(); };
    phoneBtn.setTooltip(tx("Tes sons, tes voix et ton micro sur ton téléphone"));
    phoneBtn.onClick = [this] { openRemote(); };
    phoneBtn.setToggleState(props->getBoolValue("remoteOn") && remote->start(), juce::dontSendNotification);

    vx::Account::installCrashHandler();
    account = std::make_unique<vx::Account>(*props);
    account->sendCrash("audio");
    account->onChange = [this] { applyAccount(); };
    account->onMessage = [this](const juce::String& m) { if (sheet != nullptr) sheet->say(m); else dialog(tx("Compte Visxeur"), m, { "OK" }); };
    // The mixer's values and the mute key; not what belongs to this PC (devices, sounds, keys of the sounds)
    juce::StringArray kept { "muteKey", "muteMode", "boardEven", "boostKey", "boostSets", "gameKey", "gameEq" };
    for (auto& [k, a] : floatParams(mixer, board.gainDb)) kept.add(k);
    for (auto& [k, a] : boolParams(mixer)) if (sharedBool(k)) kept.add(k);
    backup = std::make_unique<vx::Backup>(*account, "audio", std::vector<vx::Backup::Source> { { props.get(), [kept](const juce::String& k) { return kept.contains(k); } } });
    backup->beforeSave = [this] { saveSettings(); };
    backup->onFound = [this](juce::Time t, std::function<void(bool)> answer)
    {
        dialog(tx("Tes réglages t'attendent"), tx("Ton compte garde ceux de ton autre PC, du ") + t.formatted(tx("%d/%m à %Hh%M")) + tx(" : volumes, égaliseur, antibruit, compresseur et voix. Les mettre ici ?"),
               { tx("Les récupérer"), tx("Garder ceux d'ici") }, [answer](int r, const juce::StringArray&) { if (r > 0) answer(r == 1); });  // closed without an answer: asked again next time
    };
    backup->onRestore = [this]
    {
        ui::remake(*this, [] { vx::Backup::putBack(); });
    };
    ui::momentary(accountBtn);
    accountBtn.onClick = [this] { accountMenu(); };
    addAndMakeVisible(accountBtn);

    // Leftover of the last in-app update (Windows lets a running exe be renamed, not deleted)
    juce::File::getSpecialLocation(juce::File::currentExecutableFile).getSiblingFile("VisxeurAudio.old.exe").deleteFile();
    ui::startMenuEntry("Visxeur Audio");
    ui::momentary(updateBtn);
    updateBtn.setTooltip(tx("Rechercher une mise à jour"));
    updateBtn.onClick = [this] { if (updateUrl.isNotEmpty()) downloadUpdate(updateUrl, updateVersion); else checkUpdate(true); };
    addAndMakeVisible(updateBtn);
    checkUpdate(false);
    updateTimer.startTimer(60 * 60 * 1000);  // the apps stay open for days in the tray

    minBtn.onClick = [this] { if (auto* w = getTopLevelComponent()->getPeer()) w->setMinimised(true); };
    maxBtn.onClick = [this] { toggleMaximise(); };
    // Close = hide in the tray: Discord keeps hearing the mic through the CABLE
    struct Tray : juce::SystemTrayIconComponent
    {
        std::function<void()> show;
        std::function<void(juce::PopupMenu&)> voices;  // fills the voice items (ids from 100)
        std::function<void(int)> pickVoice;
        juce::PropertiesFile* props = nullptr;
        void mouseDown(const juce::MouseEvent& e) override
        {
            if (!e.mods.isPopupMenu()) { show(); return; }
            juce::PopupMenu m, v;
            voices(v);
            m.addItem(1, tx("Ouvrir Visxeur Audio"));
            m.addSeparator();
            m.addSubMenu(tx("Voix"), v, v.getNumItems() > 0);
            m.addItem(3, tx("Mises à jour toutes seules"), true, props->getBoolValue("updateAlone"));
            m.addSeparator();
            m.addItem(2, tx("Quitter"));
            juce::Process::makeForegroundProcess();
            m.showMenuAsync(juce::PopupMenu::Options(), [this](int r)
            {
                if (r == 1) show();
                if (r == 2) juce::JUCEApplication::getInstance()->systemRequestedQuit();
                if (r == 3) props->setValue("updateAlone", !props->getBoolValue("updateAlone"));
                if (r >= 100) pickVoice(r - 100);
            });
        }
    };
    auto t = std::make_unique<Tray>();
    t->props = props.get();
    t->show = [this]
    {
        auto* w = getTopLevelComponent();
        w->setVisible(true);
        if (auto* peer = w->getPeer()) peer->setMinimised(false);
        w->toFront(true);
    };
    // Voices from the tray, same Premium rule as the Voix tab (locked ones are greyed)
    t->voices = [this](juce::PopupMenu& m)
    {
        if (barred) return;
        for (int i = 0; i < (int) ui::faces().size(); ++i)
        {
            const bool ok = voicePage->allowed(i);
            m.addItem(100 + i, tx(ui::faces()[(size_t) i].name) + (ok ? "" : "  (Premium)"), ok, voicePage->active(i));
        }
    };
    t->pickVoice = [this](int i)
    {
        if (i < (int) ui::faces().size()) voicePage->choose(i);
    };
    tray = std::move(t);
    {
        const auto icon = juce::ImageCache::getFromMemory(BinaryData::logo_png, BinaryData::logo_pngSize);
        tray->setIconImage(icon, icon);
    }
    tray->setIconTooltip("Visxeur Audio");
    closeBtn.onClick = [this]
    {
        getTopLevelComponent()->setVisible(false);
        if (!toldTray && tray != nullptr)
        {
            toldTray = true;
            tray->showInfoBubble("Visxeur Audio", tx("Visxeur tourne toujours ici : ta voix passe encore sur Discord. Clic droit sur l'icône pour quitter."));
        }
    };
    minBtn.setTooltip(tx("Réduire"));
    maxBtn.setTooltip(tx("Agrandir"));
    closeBtn.setTooltip(tx("Fermer"));
    addAndMakeVisible(minBtn);
    addAndMakeVisible(maxBtn);
    addAndMakeVisible(closeBtn);

    const std::tuple<const char*, const char*, int> bar[] { { "home", "Accueil", kHome }, { "mic", "Voix", 4 }, { "grid", "Soundboard", 3 }, { "bass", "Égaliseur", 6 },
                                                            { "wave", "Effets", 1 }, { "faders", "Mixeur", 0 }, { "head", "Sortie", 2 }, { "chat", "Forum", 5 } };
    for (auto& [icon, label, index] : bar)
    {
        nav.push_back(std::make_unique<ui::NavButton>(icon, tx(label)));
        nav.back()->tab = index;
        nav.back()->setWantsKeyboardFocus(false);  // Space stops the sounds, it must not press the last tab again
        nav.back()->onClick = [this, i = index] { leaveSetup(); selectTab(i); };
        addAndMakeVisible(*nav.back());
    }
    addAndMakeVisible(heading);
    addAndMakeVisible(sub);
    addChildComponent(phoneBtn);  // over the page's title
    addChildComponent(setupBtn);

    dress();
    createPages();

    // Restore the last devices
    auto saved = juce::parseXML(props->getValue("audioDevices"));
    const auto& types = deviceManager.getAvailableDeviceTypes();
    if (const auto was = saved != nullptr ? saved->getStringAttribute("audioOutputDeviceName") : juce::String(); was == "Primary Sound Driver") saved = nullptr;  // what 2.8 kept on a PC that had no device yet
    else if (was.containsIgnoreCase("CABLE") && !types.isEmpty())  // the cable has another name than last time: opened under a missing one, the microphone would go back to the default too
    {
        const auto outs = types[0]->getDeviceNames(false);
        const auto in = cableEnd(outs, "CABLE Input");
        if (!outs.contains(was) && in.isNotEmpty()) saved->setAttribute("audioOutputDeviceName", in);
    }
    setAudioChannels(2, 2, saved.get());
    monitorDevice = props->getValue("monitorDevice");
    monitorVolume = (float) props->getDoubleValue("monitorVolume", 1.0);
    if (monitorDevice == "Primary Sound Driver") monitorDevice.clear();
    if (deviceManager.getCurrentAudioDeviceType().isEmpty() && !types.isEmpty())
        deviceManager.setCurrentAudioDeviceType(types[0]->getTypeName(), false);  // nothing plugged in yet
    pickDevices(saved == nullptr);
    deviceManager.addChangeListener(this);
    if (!props->containsKey("metSetup")) props->setValue("metSetup", saved != nullptr && chosen.outputDeviceName.containsIgnoreCase("CABLE"));  // who had it all before never sees the first steps
    openMonitor();
    refreshDeviceLists();
    routePcSound(false);

    startTimerHz(30);
}

// Real headphones, Windows' own first; never the cable, which Windows takes as its default when it is installed
void MainComponent::pickPhones()
{
    auto* type = deviceManager.getCurrentDeviceTypeObject();
    if (type == nullptr || (monitorDevice.isNotEmpty() && !monitorDevice.containsIgnoreCase("CABLE"))) return;
    monitorDevice.clear();
    for (auto& n : type->getDeviceNames(false))
        if (!n.containsIgnoreCase("CABLE")) { monitorDevice = n; break; }
}

// At start, or when the first device of this PC comes. cable: nothing was chosen yet, so it is taken if it is there
void MainComponent::pickDevices(bool cable)
{
    auto* type = deviceManager.getCurrentDeviceTypeObject();
    if (type == nullptr) return;
    const auto outs = type->getDeviceNames(false);
    pickPhones();
    auto setup = deviceManager.getAudioDeviceSetup();
    const auto before = setup;
    if (setup.outputDeviceName.isEmpty()) setup.outputDeviceName = outs[0];
    if (const auto in = cableEnd(outs, "CABLE Input"); cable && in.isNotEmpty())
    {
        setup.outputDeviceName = in;
        picked = true;
    }
    // Once Visxeur is the Windows mic, "default input" is CABLE Output: that would loop our own output back in
    if (setup.inputDeviceName.isEmpty() || setup.inputDeviceName.containsIgnoreCase("CABLE"))
        for (auto& n : type->getDeviceNames(true))
            if (!n.containsIgnoreCase("CABLE")) { setup.inputDeviceName = n; break; }
    if (setup != before) deviceManager.setAudioDeviceSetup(setup, true);
    chosen = setup;
}

// Something was plugged in or out: the lists show it
void MainComponent::changeListenerCallback(juce::ChangeBroadcaster*)
{
    if (chosen.inputDeviceName.isEmpty() && chosen.outputDeviceName.isEmpty())
    {
        pickDevices(true);
        openMonitor();
    }
    else if (chosen.outputDeviceName.containsIgnoreCase("CABLE") && !there(chosen.outputDeviceName, false)) takeCable();  // Windows gave it another name
    if (monitorDevice.isEmpty())
    {
        pickPhones();
        openMonitor();
    }
    refreshDeviceLists();
}

// (Re)builds the four pages from the current mixer values: at start and after "Réinitialiser"
void MainComponent::createPages()
{
    mixPage = std::make_unique<ui::MixPage>(mixer);
    fxPage = std::make_unique<ui::FxPage>(mixer, board, take, [this] { return rate; });
    fxPage->onTuned = [this] { saveSettings(); createPages(); };
    outPage = std::make_unique<ui::OutPage>();
    boardPage = std::make_unique<ui::BoardPage>(board, memory, bed, mixer, *ear, *props, [this] { return rate; });
    voicePage = std::make_unique<ui::VoicePage>(mixer, board, take, *ear, song, *props, [this] { return rate; });
    voicePage->taken = [this](int code) { return code == muteKey || boardPage->isBound(code) || eqPage->isBound(code); };
    voicePage->onKeep = [this](std::shared_ptr<vx::Clip> c, const juce::String& name) { boardPage->add(*c, name); selectTab(3); };
    eqPage = std::make_unique<ui::EqPage>(mixer, *game, board, *props);
    eqPage->taken = [this](int code) { return code == muteKey || boardPage->isBound(code) || voicePage->isBound(code); };
    eqPage->onSave = [this]
    {
        dialog(tx("Enregistrer ce réglage"), tx("Il reste sur ton compte, à un clic en haut de la page. Le même nom remplace l'ancien."), { tx("Enregistrer"), tx("Annuler") },
               [this](int r, const juce::StringArray& v) { if (r == 1) eqPage->save(v[0]); }, { { tx("Nom"), "" } });
    };
    eqPage->onInstall = [this](bool on)
    {
        if (!on) return installApo(false);  // its own button
        dialog(tx("Il manque Equalizer APO"), tx("C'est le moteur gratuit qui change le son de ton PC, le même que Peace. Visxeur l'installe et le règle tout seul.\n\n"
                  "Ferme ton jeu, puis accepte la fenêtre de Windows. Le son se coupe un instant."),
               { tx("Installer"), tx("Plus tard") }, [this](int r, const juce::StringArray&) { if (r == 1) installApo(true); });
    };
    forumPage = std::make_unique<ui::ForumPage>();
    addChildComponent(*forumPage);
    forumPage->onReload = [this] { forumRefresh(); };
    forumPage->onShare = [this](bool sound) { sound ? forumShareSound() : forumShare(); };
    forumPage->onInstall = [this](int id, juce::String title, bool sound) { sound ? forumInstallSound(id, title) : forumInstall(id, title); };
    forumPage->onDelete = [this](int id, juce::String title) { forumDelete(id, title); };
    forumPage->call = [this](const juce::String& p, const juce::var& b, std::function<void(int, juce::var)> done) { account->call(p, b, done); };
    forumPage->onError = [this](const juce::String& m) { dialog("Forum", m, { "OK" }); };
    addChildComponent(*mixPage);
    muteKey = props->getIntValue("muteKey", 0);
    muteMode = juce::jlimit(0, 2, props->getIntValue("muteMode", holdToMute));
    mixPage->strips[0]->onKey = [this] { if (muteCapture) { muteCapture = false; showMuteKey(); } else micMenu(); };
    showMuteKey();
    addChildComponent(*fxPage);
    addChildComponent(*outPage);
    addChildComponent(*boardPage);
    addChildComponent(*voicePage);
    addChildComponent(*eqPage);
    outPage->autoBtn.setToggleState(pcAuto, juce::dontSendNotification);
    outPage->onAuto = [this](bool on) { pcAuto = on; saveSettings(); routePcSound(false); };
    outPage->onFix = [this] { routePcSound(true); };
    outPage->setVol(monitorVolume);
    outPage->setSide((float) props->getDoubleValue("side"), props->getBoolValue("sideDuck"));
    outPage->onSide = [this](float v, bool duck) { props->setValue("side", v); props->setValue("sideDuck", duck); balance(); };
    outPage->onVol = [this](float g) { monitor.setVolume(g); monitorVolume = g; saveSettings(); };

    auto& tb = outPage->toolbar;
    tb.autostart.setToggleState(autostartEnabled(), juce::dontSendNotification);
    tb.autostart.onClick = [this] { setAutostart(outPage->toolbar.autostart.getToggleState()); };
    tb.onDevicesChanged = [this, &tb]
    {
        if (tb.mic.getSelectedItemIndex() >= 0) chosen.inputDeviceName = tb.mic.getText();
        if (tb.out.getSelectedItemIndex() >= 0) chosen.outputDeviceName = tb.out.getText();
        if (tb.mon.getSelectedItemIndex() >= 0) monitorDevice = tb.mon.getText();
        applyDevices();
    };
    tb.onInstallCable = [this] { installCable(); };
    tb.onReset = mixPage->master.onReset = [this]
    {
        dialog(tx("Réinitialiser les paramètres ?"),
               tx("Volumes, effets, antibruit, égaliseur, voix et Intellipan reviennent à leurs valeurs par défaut. "
                  "Tes périphériques, tes sons et ton compte sont gardés."),
               { tx("Réinitialiser"), tx("Annuler") },
               [this](int r, const juce::StringArray&) { if (r == 1) resetSettings(); });
    };
    const auto locked = [this](const juce::String& why) { askPremium(why); };
    boardPage->onLocked = locked;
    voicePage->onLocked = locked;
    fxPage->onLocked = locked;
    homePage = std::make_unique<ui::HomePage>(mixer, board);
    addChildComponent(*homePage);
    homePage->onVoice = [this](int i) { voicePage->choose(i); };
    homePage->onSound = [this](int i) { boardPage->trigger(i); };
    homePage->act.onClick = [this] { if (quiet || mixer.strips[0].mute.load()) toggleMic(); else openSetup(); homeStatus(); };
    homePage->voices.onClick = [this] { selectTab(4); };
    homePage->sounds.onClick = [this] { selectTab(3); };
    homePage->more.onClick = [this] { selectTab(3); boardPage->openLibrary(); };
    homePage->start.onClick = [this] { boardPage->startTile.onClick(); };
    homePage->micBtn.onClick = [this] { toggleMic(); homeStatus(); };
    homePage->testBtn.onClick = [this] { boardPage->testBtn.onClick(); };
    auto& [noise, steps, duck, grab] = homePage->switches;
    noise.isOn = [this] { return mixer.nrOn.load(); };
    noise.flip = [this] { fxPage->denoise.head.power.triggerClick(); };
    steps.isOn = [this] { return eqPage->hearsSteps(); };
    steps.flip = [this] { eqPage->flipSteps(); };
    duck.isOn = [this] { return outPage->duck.getToggleState(); };
    duck.flip = [this] { outPage->duck.triggerClick(); };
    grab.isOn = [this] { return boardPage->grab.on; };
    grab.flip = [this] { boardPage->flipGrab(); if (boardPage->capturing >= 0) selectTab(3); };
    voicePage->onChange = [this]
    {
        homePage->setVoice(voicePage->shownVoice(), voicePage->shownName(), [this](int i) { return voicePage->active(i); }, [this](int i) { return voicePage->allowed(i); });
    };
    voicePage->onChange();
    boardPage->onChange = [this] { homeSounds(); };
    homeSounds();
    boardPage->onMagic = voicePage->onMagic = [this](const juce::String& to, const juce::String& name) { openWord(to, name); };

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
    game->reset();
    props->removeValue("side");
    props->removeValue("sideDuck");
    balance();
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
    const bool premium = account->premium(), booster = account->booster();
    if (!premium)  // free: clamp what Premium allowed before (saved settings, expired role)
    {
        const int uhq = vx::characterOf("uhq"), kind = (int) mixer.voiceKind.load();
        const bool plain = kind == 0 && mixer.voiceSemis.load() == 0.0f && mixer.voiceTimbre.load() == 0.0f;
        const int kept = plain ? 0 : kind == uhq && booster ? uhq : ui::VoicePage::kFree;  // Booster keeps UHQ
        const auto& c = vx::characters()[(size_t) kept];
        mixer.voiceKind.store((float) kept);
        mixer.voiceSemis.store(c.semis);
        mixer.voiceTimbre.store(c.timbre);
        mixer.uhq.store(kept == uhq);
    }
    fxPage->setCompressorAllowed(premium || booster);
    boardPage->setLimit(premium ? -1 : booster ? 5 : 3);
    forumPage->setPremium(premium);
    voicePage->setPremium(premium, booster);
    accountBtn.setButtonText(account->busy() ? tx("Connexion…")
                             : !account->connected() ? juce::String(tx("Se connecter"))
                             : account->displayName() + (account->grade() == "basic" ? juce::String() : tx(" · ") + ui::gradeOf(account->grade()).name));
    accountBtn.setToggleState(account->grade() != "basic", juce::dontSendNotification);
    accountBtn.setTint(ui::gradeOf(account->grade()).colour);
    accountBtn.setTooltip(account->connected() ? tx("Mon compte Visxeur") : tx("Se connecter avec Discord"));
    if (account->connected() && account->known() && !account->opens(ui::skin->tier)) { ui::pickSkin(ui::skins[0]); reskin(); }  // the grade that gave this theme has ended
    gate();
}

// Visxeur Audio works with a Discord account: until there is one, its sign-in covers the window and nothing of the app runs.
// Only the bare microphone still reaches Discord, so nobody goes mute in the middle of a call. Offline, the account of the last time still counts
void MainComponent::gate()
{
    const bool now = !account->connected() || (account->known() && account->discordName().isEmpty());
    if (now == barred.load()) return;
    barred.store(now);
    listen.setVisible(!now);
    boardPage->hold(now);
    balance();
    repaint();
    if (now)
    {
        board.stopAll();
        if (sheet == nullptr) accountMenu();
        insist();  // signed out from the window itself: the same one stays
    }
    else
    {
        routePcSound(false);
        juce::Timer::callAfterDelay(1300, [self = juce::Component::SafePointer<MainComponent>(this)] { if (self != nullptr && !self->barred) self->sheet = nullptr; });  // the time to see who it is
    }
}

// "Jeu ou potes": the volumes of the other programs in Windows
void MainComponent::balance()
{
    levels->set(barred ? 0.0f : (float) props->getDoubleValue("side"), !barred && props->getBoolValue("sideDuck"));
}

void MainComponent::insist()
{
    sheet->onClose = nullptr;
    sheet->insist(tx("Visxeur Audio s'utilise avec ton compte Discord. En attendant, ton micro passe tel quel, sans effets."),
                  [this] { return std::make_unique<ui::Taste>(board, take, [this] { return rate; }); });
}

// The account window, under the title bar so the app can still be moved while the browser is open
void MainComponent::accountMenu()
{
    auto shut = [self = juce::Component::SafePointer<MainComponent>(this)] { juce::MessageManager::callAsync([self] { if (self != nullptr) self->sheet = nullptr; }); };
    if (sheet != nullptr) { if (!barred) shut(); return; }
    using S = ui::AccountSheet;
    sheet = std::make_unique<S>(*account, true, std::vector<S::Perk> {
          { tx("Mixeur, voix Grave, 3 sons à la soundboard"), S::basic }, { tx("Réglages gardés sur ton compte, d'un PC à l'autre"), S::basic }, { tx("Voix UHQ, compresseur, 5 sons"), S::booster },
          { tx("Toutes les voix, sons illimités, forum"), S::premium } });
    if (barred) insist();
    else sheet->onClose = shut;
    addAndMakeVisible(*sheet);
    resized();
    sheet->grabKeyboardFocus();
}

void MainComponent::askPremium(const juce::String& why, int tier)
{
    const bool connected = account->connected();
    dialog(tier == 1 ? tx("Réservé aux Boosters") : tx("Réservé au Premium"),
           why + tx("\n\nPremium : sons illimités, toutes les voix, UHQ, le compresseur, le forum des configs et le thème Or. Il s'obtient sur le Discord "
                    "Visxeur (rôle Premium), avec ton Discord lié à ton compte Visxeur.\n\nBooster : 5 sons, la voix UHQ, le compresseur et le thème Galaxie. Booste le Discord Visxeur, ton grade arrive tout seul."),
           { connected ? (tier == 1 ? tx("Devenir Booster") : tx("Passer Premium")) : tx("Se connecter"), tx("Plus tard") },
           [this, connected](int r, const juce::StringArray&)
           {
               if (r != 1) return;
               if (connected) juce::URL(account->inviteUrl()).launchInDefaultBrowser();
               else accountMenu();
           });
}

// ---------------------------------------------------------------- VB-CABLE

// Downloads the official driver pack from vb-audio.com (not bundled: VB-Audio's licence), runs its setup (Windows asks for admin rights),
// then watches the device list for it and selects it. No restart: Windows shows it a few seconds later
void MainComponent::installCable()
{
    if (takeCable() || cableBusy.exchange(true)) return;
    sayCable(ui::Cable::fetching);
    auto* window = getPeer() != nullptr ? getPeer()->getNativeHandle() : nullptr;
    juce::Component::SafePointer<MainComponent> self(this);
    jobs.addJob([self, window, net = account->net]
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
            const auto in = net->get(juce::URL(url), {}, 15000, &status);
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
        auto done = vx::ApoDone::failed;
        if (setup.existsAsFile())
        {
            juce::MessageManager::callAsync([self] { if (self != nullptr) self->sayCable(ui::Cable::asking); });
            done = vx::runAsAdmin(setup.getFullPathName().toStdString(), "-i -h", window, [] { return !juce::ThreadPoolJob::getCurrentThreadPoolJob()->shouldExit(); });
        }
        juce::MessageManager::callAsync([self, done]
        {
            if (self == nullptr) return;
            self->cableBusy = false;
            if (self->takeCable()) return;
            self->cableWatchTicks = done == vx::ApoDone::refused ? 0 : done == vx::ApoDone::works ? 30 * 60 : 30 * 60 * 5;  // 30 a second: a minute, or five to install it by hand
            self->sayCable(done == vx::ApoDone::refused ? ui::Cable::refused : done == vx::ApoDone::works ? ui::Cable::waiting : ui::Cable::failed);
            if (done == vx::ApoDone::failed) juce::URL("https://vb-audio.com/Cable/").launchInDefaultBrowser();
        });
    });
}

void MainComponent::sayCable(ui::Cable c)
{
    cable = c;
    outPage->toolbar.setCable(c);
    if (setupView != nullptr) setupView->setCable(c);
}

// The voice goes into the cable, if Windows has it
bool MainComponent::takeCable()
{
    auto* type = deviceManager.getCurrentDeviceTypeObject();
    if (type == nullptr) return false;
    type->scanForDevices();
    const auto in = cableEnd(type->getDeviceNames(false), "CABLE Input");
    if (in.isEmpty() || cableEnd(type->getDeviceNames(true), "CABLE Output").isEmpty()) return false;  // its two ends do not come at the same moment
    if (monitorDevice.isEmpty() && !chosen.outputDeviceName.containsIgnoreCase("CABLE")) monitorDevice = chosen.outputDeviceName;
    chosen.outputDeviceName = in;
    picked = true;
    deviceManager.setAudioDeviceSetup(chosen, true);
    openMonitor();
    refreshDeviceLists();
    routePcSound(false);
    saveSettings();
    return true;
}

// ---------------------------------------------------------------- Equalizer APO

// On the headphones without a single window of its own (vx::setUpApo), with its official installer when it is missing or too old (not bundled: 12 MB,
// and another licence). on: the player was switching the game's equalizer on, so it comes on at the end
void MainComponent::installApo(bool on)
{
    if (apoBusy.exchange(true)) return;
    const bool fetch = game->look() == ui::GameSound::State::refused || !vx::apoPlace().recent;
    eqPage->busy(fetch ? tx("Téléchargement d'Equalizer APO…") : tx("Accepte la fenêtre de Windows."));
    auto* window = getPeer() != nullptr ? getPeer()->getNativeHandle() : nullptr;
    juce::Component::SafePointer<MainComponent> self(this);
    jobs.addJob([self, window, fetch, on, net = account->net]
    {
        const auto say = [self](const juce::String& t) { juce::MessageManager::callAsync([self, t] { if (self != nullptr) self->eqPage->busy(t); }); };
        const auto setup = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("VisxeurEqualizerAPO.exe");
        auto done = vx::ApoDone::works;
        if (fetch)
        {
            done = vx::ApoDone::failed;
            for (int i = 0; i < 3 && done == vx::ApoDone::failed && !juce::ThreadPoolJob::getCurrentThreadPoolJob()->shouldExit(); ++i)  // each try gets another mirror
            {
                if (i > 0) juce::Thread::sleep(1500);
                setup.deleteFile();
                int status = 0;
                const auto in = net->get(juce::URL("https://downloads.sourceforge.net/project/equalizerapo/1.4.2/EqualizerAPO-x64-1.4.2.exe"),
                                         "User-Agent: VisxeurAudio", 15000, &status);
                juce::FileOutputStream out(setup);  // whether it is genuine is checked by vx::setUpApo
                if (in != nullptr && status == 200 && out.openedOk() && out.writeFromInputStream(*in, -1) > 5000000) done = vx::ApoDone::works;  // 12 MB
            }
            if (done == vx::ApoDone::works) say(tx("Accepte la fenêtre de Windows."));
        }
        if (done == vx::ApoDone::works)
            done = vx::setUpApo(fetch ? setup.getFullPathName().toStdString() : std::string(), window, [&, told = false]() mutable
            {
                if (!std::exchange(told, true)) say(tx("Installation… Le son se coupe un instant."));
                return !juce::ThreadPoolJob::getCurrentThreadPoolJob()->shouldExit();
            });
        setup.deleteFile();
        juce::MessageManager::callAsync([self, done, on] { if (self != nullptr) self->apoInstalled(done, on); });
    });
}

void MainComponent::apoInstalled(vx::ApoDone done, bool on)
{
    using Done = vx::ApoDone;
    apoBusy = false;
    eqPage->busy({});
    if (done == Done::works || done == Done::restart)
    {
        reopenSound();
        if (on && game->state() != ui::GameSound::State::missing) eqPage->gameOn();
        if (done == Done::restart) dialog(tx("Redémarre ton PC"), tx("Equalizer APO est en place, mais Windows ne s'en servira qu'après un redémarrage."), { "OK" });
        return;
    }
    const auto again = [this, on](int r, const juce::StringArray&)
    {
        if (r == 1) installApo(on);
        if (r == 2) juce::URL("https://sourceforge.net/projects/equalizerapo/").launchInDefaultBrowser();
    };
    if (done == Done::refused)
        dialog(tx("Il manque ton accord"), tx("Windows le demande une seule fois, pour mettre Equalizer APO sur ton casque."), { tx("Réessayer"), tx("Plus tard") }, [again](int r, const juce::StringArray& v) { if (r == 1) again(r, v); });
    else
        dialog(tx("L'installation n'a pas marché"), tx("Vérifie ta connexion et réessaie. Sinon, tu peux installer Equalizer APO depuis sa page."), { tx("Réessayer"), tx("Ouvrir la page"), tx("Plus tard") }, again);
}

// Every 2 s once the installer has run
void MainComponent::watchCable()
{
    if (cableWatchTicks <= 0 || --cableWatchTicks % 60 != 0) return;
    if (takeCable()) cableWatchTicks = 0;
    else if (cableWatchTicks == 0 && cable == ui::Cable::waiting) sayCable(ui::Cable::restart);
}

// Windows defaults, "partout" for every app:
//  - output (Spotify, games, notifications) = the headphones, never CABLE Input (VB-CABLE takes it when installed)
//  - input (Discord, games, OBS, browser...) = CABLE Output, i.e. the voice processed by Visxeur
// force: the buttons; otherwise only when the "Automatique" toggle is on.
void MainComponent::routePcSound(bool force)
{
    if (barred) return;
    const auto winName = [](bool input) { return juce::String::fromUTF8(vx::defaultDeviceName(input).c_str()); };

    const auto casque = monitorDevice.isNotEmpty() ? monitorDevice : chosen.outputDeviceName;
    auto out = winName(false);
    if (out != casque && (force || pcAuto) && casque.isNotEmpty() && !casque.containsIgnoreCase("CABLE")
        && (force || out.containsIgnoreCase("CABLE")) && vx::setDefaultDevice(casque.toStdString(), false))
        out = winName(false);

    // The mic every app should use: the cable's recording side, if Visxeur actually plays into the cable
    micVx.clear();
    if (chosen.outputDeviceName.containsIgnoreCase("CABLE"))
        if (auto* type = deviceManager.getCurrentDeviceTypeObject()) micVx = cableEnd(type->getDeviceNames(true), "CABLE Output");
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

// Who listens, and to what. Discord set on the bare microphone is the usual reason why friends hear no effect, and nothing said it: told once per start
void MainComponent::askEars()
{
    if (jobs.getNumJobs() > 0) return;
    jobs.addJob([self = juce::Component::SafePointer<MainComponent>(this), works = micWorks()]
    {
        juce::MessageManager::callAsync([self, ears = vx::listeners(), refused = !works && vx::micRefused()]
        {
            if (self == nullptr || self->barred) return;
            self->micBarred(refused);
            const auto all = ui::hearings(ears, self->micVx);
            self->outPage->setEars(all);
            self->homePage->ears = all;
            if (self->setupView != nullptr) self->setupView->setEars(all);
            if (self->deaf < 0) return;
            const auto bad = std::find_if(all.begin(), all.end(), [](auto& h) { return h.chat && !h.right; });
            self->deaf = bad != all.end() && self->micVx.isNotEmpty() ? self->deaf + 1 : 0;
            if (self->deaf < 2 || (self->isShowing() && (self->currentTab == 2 || self->currentTab == kHome || self->setupView != nullptr))) return;  // seen twice: Windows may just be changing its microphone
            self->deaf = -1;
            self->bubble.say(ui::hot, [](auto& g, auto box) { ui::drawIcon(g, "mic", box, ui::dark); }, bad->who + tx(" n'entend pas Visxeur : ouvre l'onglet Sortie"), 6000);
        });
    });
}

// Windows' privacy settings: said once, with the button that opens them. Allowed again, the app starts again by itself: Windows asks for it
void MainComponent::micBarred(bool now)
{
    if (!now)
    {
        const int was = std::exchange(micBar, 0);
        if (was > 0) lost = 0;
        if (was < 2) return;
        micIsBack();
        if (auto* d = juce::Component::getCurrentlyModalComponent(); d != nullptr && d->getName() == tx("Windows bloque ton micro")) d->exitModalState(0);
        return;
    }
    if (micRight.back())
    {
        saveSettings();
        if (juce::File::getSpecialLocation(juce::File::currentExecutableFile).startAsProcess(isShowing() ? "--updated --mic" : "--updated --mic --minimized")) { juce::JUCEApplication::getInstance()->systemRequestedQuit(); return; }
    }
    micBar = juce::jmax(1, micBar);
    if (!isShowing() && micBar == 1)
    {
        micBar = 2;
        bubble.say(ui::hot, [](auto& g, auto box) { ui::drawIcon(g, "mic", box, ui::dark); }, tx("Windows bloque ton micro : ouvre Visxeur"), 6000);
    }
    if (!isShowing() || micBar == 3 || setupView != nullptr || sheet != nullptr || juce::ModalComponentManager::getInstance()->getNumModalComponents() > 0) return;
    micBar = 3;
    dialog(tx("Windows bloque ton micro"), tx("Personne ne peut t'entendre pour l'instant. Allume « Autoriser les applications de bureau à accéder à votre microphone », en bas de la page des réglages : Visxeur retrouve ton micro tout seul."),
           { tx("Autoriser dans Windows"), tx("Plus tard") }, [](int r, const juce::StringArray&) { if (r == 1) juce::URL("ms-settings:privacy-microphone").launchInDefaultBrowser(); });
}

void MainComponent::micIsBack() { bubble.say(juce::Colour(0xff5ee6a8), [](auto& g, auto box) { ui::drawIcon(g, "mic", box, ui::dark); }, tx("Micro autorisé par Windows"), 2500); }

// ---------------------------------------------------------------- Forum

// Allowed range of each shared setting (configs come from other people: never trust their values)
static juce::Range<float> configRange(const juce::String& key)
{
    if (key == "masterDb" || key == "boardDb") return { -60.0f, 6.0f };
    if (key == "musicDb") return { -40.0f, 6.0f };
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
    if (k == "boostPre" || k.startsWith("boostDb")) return { -30.0f, 30.0f };
    if (k.startsWith("boostHz")) return { 10.0f, 20000.0f };
    if (k.startsWith("boostQ")) return { 0.1f, 10.0f };
    if (k == "voiceSemis" || k == "voiceTimbre" || k.startsWith("eq")) return { -12.0f, 12.0f };
    if (k == "voiceKind") return { 0.0f, (float) (vx::characters().size() - 1) };
    return {};
}

// Settings from before the characters: the pitch alone said which voice it was, and the timbre followed it
static void adoptOldVoice(vx::Mixer& m)
{
    const float semis = m.voiceSemis.load();
    const int kind = m.uhq.load() ? vx::characterOf("uhq") : semis == -5.0f ? 1 : semis == -10.0f ? 2 : semis == 5.0f ? 3 : semis == 9.0f ? 4 : 0;
    const auto& c = vx::characters()[(size_t) kind];
    m.voiceKind.store((float) kind);
    m.voiceSemis.store(kind == 0 ? semis : c.semis);
    m.voiceTimbre.store(kind == 0 ? semis : c.timbre);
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
    if (!r.hasProperty("voiceKind")) adoptOldVoice(mixer);
    if (!r.hasProperty("boost")) mixer.boost.on.store(false);  // shared before the big equalizer existed
    saveSettings();
    createPages();
}

void MainComponent::forumRefresh()
{
    juce::Component::SafePointer<MainComponent> self(this);
    account->call("/visxeur/api/forum?" + forumPage->query(), {}, [self](int st, juce::var r)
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
           { tx("Publier"), tx("Annuler") },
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
           { { tx("Titre"), "" }, { tx("Ton micro"), setup.inputDeviceName }, { tx("Ton casque"), monitorDevice } });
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
           { tx("Publier"), tx("Annuler") },
           [this](int r, const juce::StringArray& v)
           {
               if (r != 1) return;
               if (v[0].isEmpty()) { dialog("Forum", tx("Donne un titre à ta soundboard."), { "OK" }); return; }
               juce::Array<juce::var> sons;
               juce::int64 total = 0;
               for (int i = 0; i < board.size(); ++i)
               {
                   const auto& clip = board.clip(i);
                   auto f = clip.file;
                   juce::MemoryBlock mb;
                   const bool part = clip.to > clip.from;  // only what the pad plays leaves this PC, not the rest of its file
                   if (part) { f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("VisxeurSons").getChildFile(clip.name + ".wav"); vx::saveWav(clip, f); }
                   const bool read = f.loadFileAsData(mb);
                   if (part) f.deleteFile();
                   if (!read) { dialog("Forum", tx("Un son est introuvable sur ton PC : ") + f.getFileName(), { "OK" }); return; }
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
           { { tx("Titre"), "" } });
}

// Adds the shared sounds to the soundboard; the file names are cleaned and only audio extensions are accepted
void MainComponent::forumInstallSound(int id, const juce::String& title)
{
    if (!account->premium()) { askPremium(tx("Installer les soundboards des autres est réservé au Premium.")); return; }
    dialog(tx("Installer « ") + title + tx(" » ?"),
           tx("Ses sons sont ajoutés à ta soundboard. Tes sons actuels, tes réglages et tes périphériques ne changent pas."),
           { tx("Installer"), tx("Annuler") },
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
           { tx("Installer"), tx("Annuler") },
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
    dialog(tx("Supprimer « ") + title + tx(" » ?"), tx("Elle disparaît du forum pour tout le monde."), { tx("Supprimer"), tx("Annuler") },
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
    account->net->stop();
    jobs.removeAllJobs(true, 20000);
    // Visxeur closed: hand Windows back the real mic, otherwise every app would record the silent cable
    if (pcAuto)
    {
        const auto mic = chosen.inputDeviceName;
        if (juce::String::fromUTF8(vx::defaultDeviceName(true).c_str()).containsIgnoreCase("CABLE")
            && mic.isNotEmpty() && !mic.containsIgnoreCase("CABLE"))
            vx::setDefaultDevice(mic.toStdString(), true);
    }
    deviceManager.removeChangeListener(this);
    remoteView = nullptr;
    setupView = nullptr;
    wordView = nullptr;
    remote = nullptr;
    backup = nullptr;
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
        { "voiceSemis", &mixer.voiceSemis }, { "voiceTimbre", &mixer.voiceTimbre }, { "voiceKind", &mixer.voiceKind }, { "nrAmount", &mixer.nrAmount }, { "musicDb", &mixer.musicDb }, { "boostPre", &mixer.boost.pre } };
    for (size_t b = 0; b < vx::kBoost; ++b)
        for (auto [name, a] : { std::pair { "boostDb", &mixer.boost.db }, { "boostHz", &mixer.boost.hz }, { "boostQ", &mixer.boost.q } }) v.push_back({ name + juce::String(b), &(*a)[b] });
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
        { "voice", &mixer.voiceOn }, { "uhq", &mixer.uhq }, { "nr", &mixer.nrOn }, { "musicDuck", &mixer.musicDuck },
        { "boost", &mixer.boost.on }, { "boostSafe", &mixer.boost.safe } };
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
        if (props->containsKey(k)) a->store(configRange(k).isEmpty() ? (float) props->getDoubleValue(k) : configRange(k).clipValue((float) props->getDoubleValue(k)));
    for (auto& [k, a] : boolParams(mixer))
        if (props->containsKey(k)) a->store(props->getBoolValue(k));
    if (props->containsKey("voiceSemis") && !props->containsKey("voiceKind")) adoptOldVoice(mixer);
}

void MainComponent::saveSettings()
{
    for (auto& [k, a] : floatParams(mixer, board.gainDb)) props->setValue(k, (double) a->load());
    for (auto& [k, a] : boolParams(mixer)) props->setValue(k, a->load());
    game->save();
    auto xml = deviceManager.createStateXml();
    if (picked && chosen.outputDeviceName.isNotEmpty())  // the manager only knows what it managed to open: a choice stays, even for a device that sleeps right now
    {
        if (xml == nullptr) (xml = std::make_unique<juce::XmlElement>("DEVICESETUP"))->setAttribute("deviceType", deviceManager.getCurrentAudioDeviceType());
        xml->setAttribute("audioOutputDeviceName", chosen.outputDeviceName);
        xml->setAttribute("audioInputDeviceName", chosen.inputDeviceName);
    }
    if (xml != nullptr) props->setValue("audioDevices", xml.get());
    props->setValue("monitorDevice", monitorDevice);
    props->setValue("monitorVolume", monitorVolume);
    props->setValue("pcAuto", pcAuto);
    if (auto* w = dynamic_cast<juce::ResizableWindow*>(getTopLevelComponent()))
        if (w->isOnDesktop() && !w->isMinimised()) props->setValue("window", w->getWindowStateAsString());
    props->saveIfNeeded();
}

void MainComponent::refreshDeviceLists()
{
    auto* type = deviceManager.getCurrentDeviceTypeObject();
    if (type == nullptr) return;
    juce::StringArray ins;  // our own cable is never a mic for Visxeur itself (it would loop)
    for (auto& n : type->getDeviceNames(true))
        if (!n.containsIgnoreCase("CABLE")) ins.add(n);
    outPage->toolbar.setLists(ins, type->getDeviceNames(false),
                              chosen.inputDeviceName, chosen.outputDeviceName, monitorDevice);
    if (setupView != nullptr) setupView->setDevices(ins, type->getDeviceNames(false), chosen.inputDeviceName, monitorDevice);
    sayCable(chosen.outputDeviceName.containsIgnoreCase("CABLE") ? ui::Cable::ready : cable == ui::Cable::ready ? ui::Cable::missing : cable);
}

void MainComponent::applyDevices()
{
    chosen.useDefaultInputChannels = chosen.useDefaultOutputChannels = picked = true;
    const auto err = deviceManager.setAudioDeviceSetup(chosen, true);
    openMonitor();
    refreshDeviceLists();
    routePcSound(true);  // choix explicite : les périphériques choisis deviennent les périphériques Windows par défaut
    if (err.isNotEmpty())
        dialog(tx("Périphérique audio"), err, { "OK" });
    saveSettings();
}

// Headphones on the same device as the output (no virtual cable): the output itself carries the monitor mix
void MainComponent::openMonitor()
{
    const bool same = monitorDevice == chosen.outputDeviceName || (monitorDevice.isEmpty() && !chosen.outputDeviceName.containsIgnoreCase("CABLE"));
    mainIsMonitor.store(same);
    if (same || monitorDevice.isEmpty())
    {
        monitor.close();
        return;
    }
    const auto err = monitor.open(deviceManager.getCurrentAudioDeviceType(), monitorDevice, rate);
    if (err.isNotEmpty()) DBG("monitor: " << err);
    monitor.setVolume(monitorVolume);  // shortcut: le volume casque agit sur le monitor séparé (cas CABLE + casque) ; sans CABLE le casque EST la sortie principale et suit Windows
}

bool MainComponent::there(const juce::String& device, bool input) const
{
    auto* type = deviceManager.getCurrentDeviceTypeObject();
    return type != nullptr && device.isNotEmpty() && type->getDeviceNames(input).contains(device);
}

// All that plays or listens, made again
void MainComponent::reopenSound()
{
    deviceManager.closeAudioDevice();
    auto setup = chosen;
    for (auto& mic : { chosen.inputDeviceName, juce::String() })  // rather without the microphone than no sound at all: watchSound() brings it back
    {
        setup.inputDeviceName = mic;
        if (deviceManager.setAudioDeviceSetup(setup, false).isEmpty()) break;
    }
    openMonitor();
    memory.again();
    bed.again();
    song.again();
}

// Every 5 s. Windows' sound can be restarted at any time (Equalizer APO, a driver): the devices still look open, but they stop or run wild. Or the manager
// took others, or no microphone, because Windows hid them for a moment. Opened again, less and less often if that changes nothing
void MainComponent::watchSound()
{
    const auto now = juce::Time::getMillisecondCounterHiRes();
    const auto speed = (double) played.exchange(0) / (rate * 0.001 * (now - std::exchange(looked, now)));  // 1: real time
    const auto open = deviceManager.getAudioDeviceSetup();
    auto* dev = deviceManager.getCurrentAudioDevice();
    auto* type = deviceManager.getCurrentDeviceTypeObject();
    const bool dead = speed < 0.2 || speed > 3.0, otherOut = open.outputDeviceName != chosen.outputDeviceName;
    const bool otherMic = open.inputDeviceName != chosen.inputDeviceName || (dev != nullptr && open.inputDeviceName.isNotEmpty() && dev->getActiveInputChannels().isZero());
    const bool noPhones = !mainIsMonitor.load() && monitorDevice.isNotEmpty() && !monitor.isOpen();
    if (type != nullptr && (dead || otherOut || otherMic || noPhones)) type->scanForDevices();
    const bool out = there(chosen.outputDeviceName, false), mic = there(chosen.inputDeviceName, true);
    const bool main = (dead && (out || mic)) || (otherOut && out) || (otherMic && mic);
    lost = main || (noPhones && there(monitorDevice, false)) ? lost + 1 : 0;
    if (lost <= 0 || !juce::isPowerOfTwo(lost)) return;
    if (main) reopenSound();
    else openMonitor();
}

void MainComponent::prepareToPlay(int samplesPerBlockExpected, double sampleRate)
{
    rate = sampleRate;
    capacity = juce::jmax(512, samplesPerBlockExpected);
    scratch.assign((size_t) capacity * 8, 0.0f);
    mixer.prepare(sampleRate);
    ear->prepare(sampleRate);
}

// Audio thread: soundboard -> mixer -> output, monitor mix -> headphones (or into the output if same device)
void MainComponent::getNextAudioBlock(const juce::AudioSourceChannelInfo& info)
{
    juce::ScopedNoDenormals noDenormals;  // biquads/echo/pitch leave tiny values that otherwise stall the FPU
    played.fetch_add(info.numSamples, std::memory_order_relaxed);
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
    float* const tL = mR + capacity;
    float* const tR = tL + capacity;
    const bool music = bed.wanted();
    const bool sameDevice = mainIsMonitor.load(std::memory_order_relaxed);
    if (barred.load(std::memory_order_relaxed))
    {
        // Only the bare microphone leaves. What is tried beside the sign-in (Taste) is for the headphones
        for (int done = 0; done < info.numSamples;)
        {
            const int n = juce::jmin(capacity, info.numSamples - done);
            float* outL = buf.getWritePointer(0, info.startSample + done);
            float* outR = buf.getWritePointer(1, info.startSample + done);
            const float* in[2] { outL, outR };
            take.push(in, n);
            board.render(bL, bR, xL, xR, n, rate);
            if (sameDevice)  // no cable: the microphone would be your own voice in your ears
            {
                juce::FloatVectorOperations::copy(outL, xL, n);
                juce::FloatVectorOperations::copy(outR, xR, n);
            }
            else
            {
                for (int s = 0; s < 2; ++s) if (mixer.strips[s].mute.load(std::memory_order_relaxed)) in[s] = nullptr;
                vx::bareMic(in, 2, outL, outR, n);
                monitor.push(xL, xR, n);
            }
            done += n;
        }
        for (int ch = 2; ch < buf.getNumChannels(); ++ch) buf.clear(ch, info.startSample, info.numSamples);
        return;
    }

    for (int done = 0; done < info.numSamples;)
    {
        const int n = juce::jmin(capacity, info.numSamples - done);
        float* outL = buf.getWritePointer(0, info.startSample + done);
        float* outR = buf.getWritePointer(1, info.startSample + done);
        const float* in[2] { outL, outR };  // input samples arrive in the same buffer, read before written
        take.push(in, n);
        bool open[2];
        for (int s = 0; s < 2; ++s) open[s] = !mixer.strips[s].mute.load(std::memory_order_relaxed) && !mixer.strips[s].holdMute.load(std::memory_order_relaxed);
        ear->push(in, open, n);  // a closed microphone hears no word either
        for (size_t s = 0; s < heard.size(); ++s)
        {
            const auto r = juce::FloatVectorOperations::findMinAndMax(in[s], n);
            heard[s].store(juce::jmax(heard[s].load(std::memory_order_relaxed), -r.getStart(), r.getEnd()), std::memory_order_relaxed);
        }
        board.render(bL, bR, xL, xR, n, rate);
        if (music) bed.render(tL, tR, n, rate);
        mixer.process(in, 2, outL, outR, mL, mR, bL, bR, xL, xR, n, music ? tL : nullptr, music ? tR : nullptr);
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
    g.fillAll(ui::bg);
    g.setColour(ui::cardTop);
    if (!barred) g.fillRect(0, 0, kRail, getHeight());
    if (ui::code && !barred) ui::drawCode(g, getLocalBounds().withTrimmedLeft(kRail).withTrimmedTop(kHeader + 66), currentTab == 3 || currentTab == 5 ? 0.04f : 0.11f);  // fainter where words are straight on it
    g.setOpacity(1.0f);
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    g.drawImage(logo, { (float) kRail * 0.5f - 19.0f, 14.0f, 38.0f, 38.0f }, juce::RectanglePlacement::centred);
}

void MainComponent::resized()
{
    const int w = getWidth();
    if (sheet != nullptr) sheet->setBounds(getLocalBounds().withTrimmedTop(kHeader));
    for (size_t i = 0; i < nav.size(); ++i) nav[i]->setBounds(4, 72 + (int) i * 74, kRail - 8, 60);
    brand.setBounds(kRail + 24, 0, 160, kHeader);
    closeBtn.setBounds(w - 46, 0, 46, 34);
    maxBtn.setBounds(w - 92, 0, 46, 34);
    minBtn.setBounds(w - 138, 0, 46, 34);
    accountBtn.setBounds(w - 138 - 14 - 200, 9, 200, 40);
    const int news = updateUrl.isNotEmpty() && !updateBusy ? 164 : 44;
    updateBtn.setBounds(accountBtn.getX() - 6 - news, 9, news, 40);
    listen.setBounds(updateBtn.getX() - 6 - 136, 9, 136, 40);
    flags.setBounds(listen.getX() - 12 - 68, 9, 68, 40);
    skinBtn.setBounds(flags.getX() - 4 - 44, 9, 44, 40);
    helpBtn.setBounds(flags.getX() - 4 - 88, 9, 44, 40);
    if (rain != nullptr) rain->setBounds(0, 60, kRail, getHeight() - 60);
    findBtn.setBounds(flags.getX() - 4 - 132, 9, 44, 40);
    findBtn.setVisible(findBtn.getX() >= brand.getRight());  // a small window with an update to say: the keyboard still opens it
    if (prompt != nullptr) prompt->setBounds(kRail + 24, 0, findBtn.getX() - 8 - kRail - 24, kHeader);
    auto body = getLocalBounds().withTrimmedLeft(kRail).withTrimmedTop(kHeader + 6).reduced(28, 0).withTrimmedBottom(20);
    forumPage->setBounds(body);
    if (remoteView != nullptr) remoteView->setBounds(body);
    if (setupView != nullptr) setupView->setBounds(body);
    if (wordView != nullptr) wordView->setBounds(body);
    phoneBtn.setBounds(body.withHeight(40).removeFromRight(150));
    setupBtn.setBounds(body.withHeight(40).removeFromRight(210));
    heading.setBounds(body.removeFromTop(36));
    sub.setBounds(body.removeFromTop(22));
    body.removeFromTop(14);
    for (juce::Component* p : { (juce::Component*) mixPage.get(), (juce::Component*) fxPage.get(), (juce::Component*) outPage.get(),
                                (juce::Component*) boardPage.get(), (juce::Component*) voicePage.get(), (juce::Component*) eqPage.get(), (juce::Component*) homePage.get() })
        p->setBounds(body);
}

void MainComponent::selectTab(int index)
{
    currentTab = index;
    remoteView = nullptr;
    wordView = nullptr;
    setupView = nullptr;  // the first time it comes back by itself, until the player closes it
    phoneBtn.setVisible(index == 3 || index == 4);
    setupBtn.setVisible(index == 2);
    static const char* titles[][2] { { "Mixeur", "Les volumes, le panoramique et la sortie générale." }, { "Effets", "Nettoie ta voix : antibruit, timbre, porte et compresseur." },
                                     { "Sortie", "Ton micro, ton casque et ce que Discord entend." }, { "Soundboard", "Tes sons, sur la touche de ton choix, même en jeu." },
                                     { "Voix", "Change ta voix en direct, partout dans Windows." }, { "Forum", "" },
                                     { "Égaliseur", "Le son du jeu et ta voix, chacun son réglage, jusqu'au gros son saturé." },
                                     { "Accueil", "Ta voix, tes sons et l'essentiel, au même endroit." } };
    for (auto& b : nav) b->setToggleState(b->tab == index, juce::dontSendNotification);
    heading.setText(tx(titles[index][0]), juce::dontSendNotification);
    sub.setText(tx(titles[index][1]), juce::dontSendNotification);
    heading.setVisible(index != 5);  // the forum has its own
    sub.setVisible(index != 5);
    mixPage->setVisible(index == 0);
    fxPage->setVisible(index == 1);
    outPage->setVisible(index == 2);
    boardPage->setVisible(index == 3);
    voicePage->setVisible(index == 4);
    eqPage->setVisible(index == 6);
    forumPage->setVisible(index == 5);
    homePage->setVisible(index == kHome);
    if (index == kHome) homeStatus();
    if (index == 5) forumRefresh();
    if (index == 2) deviceStatus();
    if (ui::code) repaint();
    if (prompt != nullptr) prompt->say("cd " + tx(titles[index][0]).toLowerCase());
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
    maxBtn.setTooltip(maximised ? tx("Restaurer") : tx("Agrandir"));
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

// Ctrl+K search, Alt+1..7 tabs, Space stop sounds, F listen, M mute input 1. Soundboard keys are polled in timerCallback.
void MainComponent::showMuteKey()
{
    mixPage->strips[0]->keyBtn.setButtonText(muteCapture ? tx("Appuie sur une touche…")
                                             : muteKey > 0 ? (muteMode == holdToTalk ? tx("Parler : ") : muteMode == pressToMute ? tx("Micro : ") : tx("Couper : ")) + juce::KeyPress(muteKey).getTextDescription().toUpperCase()
                                                           : tx("+ Touche du micro"));
}

void MainComponent::setMicKey(int code, int mode)
{
    quiet = false;
    props->setValue("muteKey", muteKey = code);
    props->setValue("muteMode", muteMode = mode);
    showMuteKey();
}

void MainComponent::micMenu()
{
    juce::PopupMenu m;
    m.addItem(1, tx("Maintenir la touche pour couper"), true, muteKey > 0 && muteMode == holdToMute);
    m.addItem(2, tx("Appuyer pour couper, puis pour rouvrir"), true, muteKey > 0 && muteMode == pressToMute);
    m.addItem(3, tx("Maintenir la touche pour parler"), true, muteKey > 0 && muteMode == holdToTalk);
    if (muteKey > 0)
    {
        m.addSeparator();
        m.addItem(4, tx("Changer de touche"));
        m.addItem(5, tx("Enlever la touche"));
    }
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(mixPage->strips[0]->keyBtn).withStandardItemHeight(34), [self = juce::Component::SafePointer<MainComponent>(this)](int r)
    {
        if (self == nullptr || r == 0) return;
        if (r == 5) return self->setMicKey(0, holdToMute);
        if (r <= 3) self->setMicKey(self->muteKey, r - 1);
        if (r <= 3 && self->muteKey > 0) return;
        self->muteCapture = true;
        self->showMuteKey();
        self->grabKeyboardFocus();
    });
}

// 30 times a second, in a game too. It closes both inputs: some microphones come in on the two
void MainComponent::micKey(bool typing)
{
    const bool down = muteKey > 0 && !muteCapture && !typing && vx::keyDown(muteKey);
    const auto now = juce::Time::getMillisecondCounter();
    if (down) spoke = now;
    if (muteMode == pressToMute && down && !micDown)
    {
        quiet = !quiet;
        board.blip(!quiet);
        bubble.say(quiet ? ui::hot : juce::Colour(0xff5ee6a8), [icon = quiet ? "mute" : "mic"](auto& g, auto box) { ui::drawIcon(g, icon, box, ui::dark); }, quiet ? tx("Micro coupé") : tx("Micro ouvert"));
    }
    micDown = down;
    const bool cut = muteKey > 0 && !muteCapture && (muteMode == holdToMute ? down : muteMode == pressToMute ? quiet : now - spoke > 250);  // the last word is not cut
    for (auto& s : mixer.strips) s.holdMute.store(cut);

    // Speaking into a microphone closed and forgotten: said once each time
    bool closed = false, loud = false, open = false;
    micPeak = 0.0f;
    for (size_t i = 0; i < heard.size(); ++i)
    {
        const float peak = heard[i].exchange(0.0f);
        micPeak = juce::jmax(micPeak, peak);
        const bool shut = quiet || mixer.strips[i].mute.load();
        closed = closed || shut;
        if (shut) loud = loud || peak > 0.03f;
        else open = open || peak > 0.003f;
    }
    if (!closed) { talked = 0; return; }
    if (talked < 0) return;
    talked = loud && !open ? talked + 1 : juce::jmax(0, talked - 1);
    if (talked < 45) return;
    talked = -1;
    bubble.say(ui::hot, [](auto& g, auto box) { ui::drawIcon(g, "mute", box, ui::dark); }, tx("Tu parles, mais ton micro est coupé"), 3500);
}

// Both inputs, as the key does: some microphones come in on the two
void MainComponent::toggleMic()
{
    auto &first = mixer.strips[0].mute, &second = mixer.strips[1].mute;
    if (quiet || first.load())
    {
        quiet = false;
        first.store(false);
        if (std::exchange(both, false)) second.store(false);
        return;
    }
    first.store(true);
    if (!second.exchange(true)) both = true;
}

// ---------------------------------------------------------------- The phone as a remote (Remote.h)

void MainComponent::openRemote()
{
    if (barred) return;
    remoteView = std::make_unique<ui::RemoteView>(*remote);
    remoteView->onPower = [this](bool on) { props->setValue("remoteOn", on); props->saveIfNeeded(); phoneBtn.setToggleState(on, juce::dontSendNotification); };
    remoteView->onClose = [self = juce::Component::SafePointer<MainComponent>(this)] { juce::MessageManager::callAsync([self] { if (self != nullptr) self->remoteView = nullptr; }); };  // not from inside its own button
    addAndMakeVisible(*remoteView);
    resized();
}

// ---------------------------------------------------------------- "Mot magique" (WordView.h)

void MainComponent::openWord(const juce::String& to, const juce::String& name)
{
    if (barred) return;
    wordView = nullptr;  // before the new one: on its way out it lets go of the ear
    wordView = std::make_unique<ui::WordView>(*ear, [this](bool good) { board.blip(good); }, to, name);
    wordView->onClose = [self = juce::Component::SafePointer<MainComponent>(this)]
    {
        juce::MessageManager::callAsync([self]
        {
            if (self == nullptr) return;
            self->wordView = nullptr;
            self->boardPage->rebuild();
            self->voicePage->sync();
        });
    };
    addAndMakeVisible(*wordView);
    resized();
}

void MainComponent::wordSaid(const juce::String& to)
{
    if (barred) return;
    for (int i = 0; i < board.size(); ++i) if (ui::BoardPage::wordOf(board.clip(i)) == to) return boardPage->trigger(i);
    for (int i = 0; i < (int) ui::faces().size(); ++i) if (ui::VoicePage::wordOf(i) == to) return voicePage->flip(i);
}

// The first steps: by themselves for a new player, then from the Sortie page
void MainComponent::openSetup()
{
    if (barred) return;
    setupView = std::make_unique<ui::SetupView>(board);
    setupView->onInstall = [this] { installCable(); };
    setupView->onPick = [this](const juce::String& mic, const juce::String& phones)
    {
        if (mic.isNotEmpty()) chosen.inputDeviceName = mic;
        if (phones.isNotEmpty()) monitorDevice = phones;
        if (phones.isNotEmpty() && !chosen.outputDeviceName.containsIgnoreCase("CABLE")) chosen.outputDeviceName = phones;  // no cable yet: the voice must not come out of the speakers
        applyDevices();
    };
    setupView->onClose = [self = juce::Component::SafePointer<MainComponent>(this)] { juce::MessageManager::callAsync([self] { if (self != nullptr) self->leaveSetup(); }); };
    addAndMakeVisible(*setupView);
    refreshDeviceLists();
    resized();
}

void MainComponent::leaveSetup()
{
    if (setupView == nullptr) return;
    setupView = nullptr;
    props->setValue("metSetup", true);
    saveSettings();
}

// What the phone shows (assets/remote.html)
void MainComponent::tellPhone()
{
    auto css = [](juce::Colour c) { return "#" + c.toDisplayString(false); };
    auto thing = [](std::initializer_list<std::pair<const char*, juce::var>> all)
    {
        auto* o = new juce::DynamicObject();
        for (auto& [k, v] : all) o->setProperty(k, v);
        return juce::var(o);
    };
    juce::Array<juce::var> sounds, voices;
    if (!barred)
    {
        for (int i = 0; i < board.size(); ++i)
            sounds.add(thing({ { "nom", board.clip(i).name }, { "teinte", css(ui::Pad::tintOf(i)) }, { "ferme", boardPage->pads[(size_t) i]->locked }, { "la", board.isPlaying(i) } }));
        for (int i = 0; i < (int) ui::faces().size(); ++i)
        {
            const auto& f = ui::faces()[(size_t) i];
            voices.add(thing({ { "nom", tx(f.name) }, { "teinte", css(juce::Colour(f.colour)) }, { "dessin", f.svg }, { "ferme", !voicePage->allowed(i) }, { "la", voicePage->active(i) } }));
        }
    }
    remote->tell(juce::JSON::toString(thing({ { "en", vxlang::english().load() }, { "ferme", barred.load() }, { "coupe", quiet || mixer.strips[0].mute.load() }, { "attrape", boardPage->grab.on }, { "dire", boardPage->canSay() },
        { "couleurs", thing({ { "fond", css(ui::bg) }, { "carte", css(ui::cardTop) }, { "texte", css(ui::text) }, { "gris", css(ui::muted) }, { "accent", css(ui::cyan) } }) },
        { "sons", sounds }, { "voix", voices } }), true));
}

// Everything it may ask, checked again here: the phone only knows what it was shown a moment ago
void MainComponent::phoneAsks(const juce::var& what)
{
    if (barred) return;
    const auto it = what["quoi"].toString();
    const int n = what["n"].isInt() ? (int) what["n"] : -1;
    if (it == "micro") toggleMic();
    if (it == "stop") board.stopAll();
    if (it == "attrape") boardPage->catchIt(false);
    if (it == "dire") boardPage->sayIt(what["texte"].toString().substring(0, 300));
    if (it == "son")  // by its name too: a sound may have gone since
        if (n >= 0 && n < board.size() && board.clip(n).name == what["nom"].toString() && !boardPage->pads[(size_t) n]->locked) boardPage->trigger(n);
    if (it == "voix")
        if (n >= 0 && n < (int) ui::faces().size() && voicePage->allowed(n)) voicePage->choose(voicePage->active(n) ? 0 : n);
}

// ---------------------------------------------------------------- "Chercher": everything the app has, by its name

void MainComponent::find()
{
    if (barred || sheet != nullptr || juce::ModalComponentManager::getInstance()->getNumModalComponents() > 0) return;
    std::vector<ui::Found> all;
    auto add = [&](const juce::String& name, const juce::String& where, const juce::String& words, const char* icon, std::function<void()> go) { all.push_back({ name, where, words, icon, {}, std::move(go) }); };
    for (auto& b : nav) add(tx(explained(b->tab).title), tx("Page"), tx(explained(b->tab).what), b->icon.toRawUTF8(), [this, t = b->tab] { selectTab(t); });
    for (int i = 0; i < (int) ui::faces().size(); ++i)
    {
        const auto& f = ui::faces()[(size_t) i];
        const bool on = voicePage->active(i), locked = !voicePage->allowed(i);
        all.push_back({ tx(f.name), on ? tx("Déjà en place") : locked ? tx("Voix (Premium)") : tx("Mettre cette voix"), tx("voix personnage"), {}, juce::Colour(f.colour), [this, i] { if (!voicePage->active(i)) voicePage->choose(i); } });
    }
    add(tx("Karaoké"), tx("Voix"), tx("chanter juste autotune musique gamme spotify"), "note", [this] { selectTab(4); voicePage->choose(vx::characterOf("autotune")); });
    for (int i = 0; i < board.size(); ++i)
        add(board.clip(i).name, tx("Jouer ce son"), tx("son soundboard"), "play", [this, file = board.clip(i).file] { for (int k = 0; k < board.size(); ++k) if (board.clip(k).file == file) boardPage->trigger(k); });
    add(tx("Réglage magique"), tx("Effets"), tx("micro bruit volume automatique"), "spark", [this] { selectTab(1); fxPage->magicBtn.triggerClick(); });
    add(tx("Touche du micro"), tx("Mixeur"), tx("couper muet push to talk parler"), "mic", [this] { selectTab(0); micMenu(); });
    add(tx("S'écouter"), tx("Appli"), tx("retour casque entendre ma voix"), "head", [this] { listen.triggerClick(); });
    add(tx("Volume du casque"), tx("Sortie"), tx("son écoute périphérique"), "head", [this] { selectTab(2); });
    add(tx("Jeu ou potes"), tx("Sortie"), tx("volume discord baisser quand on me parle équilibre musique"), "pad", [this] { selectTab(2); });
    add(tx("Vérifier mon installation"), tx("Sortie"), tx("discord m'entend pas installer vb-cable micro casque étapes"), "check", [this] { selectTab(2); openSetup(); });
    add(tx("Qui t'écoute en ce moment"), tx("Sortie"), tx("discord m'entend pas effets micro brut jeu obs"), "mic", [this] { selectTab(2); });
    add(tx("Micro et casque utilisés"), tx("Sortie"), tx("périphérique entrée sortie câble"), "mic", [this] { selectTab(2); });
    add(tx("Sons prêts"), "Soundboard", tx("bibliothèque ajouter"), "note", [this] { selectTab(3); boardPage->openLibrary(); });
    add(tx("Tout arrêter"), "Soundboard", tx("stop silence sons"), "mute", [this] { board.stopAll(); });
    add(tx("Attrape ça"), "Soundboard", tx("discord ami enregistrer dernières secondes"), "clip", [this] { selectTab(3); });
    add(tx("En chanson"), "Soundboard", tx("chanson tube chanter phrase pote discord musique autotune"), "note", [this] { selectTab(3); });
    add(tx("Fantôme"), "Soundboard", tx("son au hasard tout seul blague piège"), "note", [this] { selectTab(3); });
    add(tx("Mot magique"), "Soundboard", tx("dire un mot parler commande vocale sans touche"), "mic", [this] { selectTab(3); });
    add(tx("Télécommande sur ton téléphone"), "Soundboard", tx("qr code wifi iphone android sons voix micro à distance"), "phone", [this] { openRemote(); });
    add(tx("Bass boost"), tx("Égaliseur"), tx("basses jeu casque"), "bass", [this] { selectTab(6); });
    add(tx("Entendre les pas"), tx("Égaliseur"), tx("bruits de pas ennemis jeu rust valorant cs2"), "bass", [this] { selectTab(6); });
    add(tx("Changer de thème"), tx("Appli"), tx("couleurs apparence terminal"), "palette", [this] { skinBtn.triggerClick(); });
    add(tx("Mon compte"), tx("Appli"), tx("discord premium déconnexion grade"), "lock", [this] { accountMenu(); });
    add(tx("Rechercher une mise à jour"), tx("Appli"), "version update", "down", [this] { updateBtn.triggerClick(); });
    new ui::Finder(*this, std::move(all));
}

bool MainComponent::keyPressed(const juce::KeyPress& key)
{
    if (barred) return false;
    if (!muteCapture && key == juce::KeyPress('k', juce::ModifierKeys::commandModifier, 0)) { find(); return true; }
    if (muteCapture)
    {
        if (key != juce::KeyPress::escapeKey && (boardPage->isBound(key.getKeyCode()) || voicePage->isBound(key.getKeyCode()) || eqPage->isBound(key.getKeyCode()))) return true;  // a pad or a voice has it: pick another
        muteCapture = false;
        micDown = true;  // the press that chooses it does not count as one
        setMicKey(key == juce::KeyPress::escapeKey ? 0 : key.getKeyCode(), muteMode);
        return true;
    }
    if (boardPage->isBound(key.getKeyCode()) || voicePage->isBound(key.getKeyCode()) || eqPage->isBound(key.getKeyCode()) || (muteKey > 0 && key.getKeyCode() == muteKey)) return true;  // the poll handles it: do not also run a shortcut
    const juce::juce_wchar c = key.getTextCharacter();
    if (key.getModifiers().isAltDown())
    {
        if (c >= '1' && c <= '8') { leaveSetup(); selectTab((int) (c - '1')); return true; }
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
        toggleMic();
        return true;
    }
    return false;
}

// 30 frames per second, only for what is on screen
void MainComponent::timerCallback()
{
    if (++ticks % 30 == 0) tellUpdate();
    if (ticks % 1800 == 0) updateQuietly();
    if (ticks % 150 == 0) watchSound();
    game->tick(!barred);
    if (isShowing() != (tips != nullptr))  // it looks at the mouse 8 times a second: never while the window is hidden
    {
        tips = isShowing() ? std::make_unique<juce::TooltipWindow>(this, 600) : nullptr;
        if (tips != nullptr) tips->setOpaque(false);  // its corners are round
        if (rain != nullptr) { rain->play(); prompt->play(); }
        if (tips != nullptr && !props->getBoolValue("metSkins")) { props->setValue("metSkins", true); skinBtn.call(); }  // the button beats once, the first time
    }
    if (barred)
    {
        if (ticks % 30 == 0 && remote->someone()) tellPhone();
        if (!toldBarred && ticks > 90 && !isShowing())  // started with Windows, straight near the clock
        {
            toldBarred = true;
            tray->showInfoBubble("Visxeur Audio", tx("Connecte ton Discord pour continuer : clique sur l'icône de Visxeur Audio."));
        }
        return;
    }
    watchCable();
    if (ticks % 3 == 0 && remote->someone()) tellPhone();
    const bool typing = juce::Process::isForegroundProcess() && dynamic_cast<juce::TextEditor*>(juce::Component::getCurrentlyFocusedComponent()) != nullptr;
    boardPage->pollKeys(typing);
    voicePage->pollKeys(typing);
    eqPage->pollKeys(typing);
    for (auto& s : mixer.strips) s.watched.store((currentTab == 4 || currentTab == kHome) && isShowing());
    micKey(typing);
    boardPage->haunt(mixer.strips[0].mute.load() || mixer.strips[0].holdMute.load());
    if (ticks % 6 == 0) voicePage->tune();
    if (ticks % 60 == 0) { memory.tick(); bed.tick(); song.tick(); }  // every 2 s, and only what is on: the program may have been opened or closed
    if (ticks % 600 == 0) saveSettings();       // every 20 s: changes survive a crash or a forced close
    if (ticks % 150 == 0) routePcSound(false);  // every 5 s: catches VB-CABLE or Windows taking the default back
    if (ticks % (micBar > 0 || (isShowing() && (currentTab == 2 || currentTab == kHome || setupView != nullptr)) ? 60 : 450) == 0) askEars();  // every 2 s where it is written or while the microphone is awaited, 15 s elsewhere
    if (!isShowing()) return;
    if (remoteView != nullptr) remoteView->refresh();
    if (setupView != nullptr) setupView->refresh(micPeak);
    else if (ticks % 30 == 0 && sheet == nullptr && !props->getBoolValue("metSetup") && juce::ModalComponentManager::getInstance()->getNumModalComponents() == 0) openSetup();
    if (currentTab == 0) mixPage->refresh();
    if (currentTab == 1 && fxPage->magic != nullptr) fxPage->magic->refresh();
    if (currentTab == 3) boardPage->refresh();
    if (currentTab == 4) voicePage->refresh();
    if (currentTab == 6) eqPage->refresh();
    if (currentTab == 2 && ticks % 15 == 0) deviceStatus();
    if (currentTab == kHome) homePage->refresh(quiet || mixer.strips[0].mute.load());
    if (currentTab == kHome && ticks % 15 == 0) homeStatus();
    if (currentTab == 2) outPage->showSide(levels->speaking());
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
    if (manual) showUpdate();
    juce::Component::SafePointer<MainComponent> self(this);
    jobs.addJob([self, manual, net = account->net]
    {
        int st = 0;
        const auto in = net->get(juce::URL("https://api.github.com/repos/visstickccb/graphify/releases/latest"),
                                 "User-Agent: VisxeurAudio\r\nAccept: application/vnd.github+json", 10000, &st);
        const auto r = in != nullptr && st == 200 ? juce::JSON::parse(in->readEntireStreamAsString()) : juce::var();
        juce::String tag = r["tag_name"].toString(), url;
        if (auto* assets = r["assets"].getArray())
            for (auto& a : *assets)
                if (a["name"].toString().endsWithIgnoreCase(".exe")) url = a["browser_download_url"].toString();
        juce::MessageManager::callAsync([self, manual, tag, url, offline = st == 0]
        {
            if (self == nullptr) return;
            auto& m = *self;
            m.updateBusy = false;
            m.updateTimer.startTimer(offline ? 30 * 1000 : 60 * 60 * 1000);  // started with Windows, before the connection: ask again soon
            if (tag.isEmpty() && !manual) return m.showUpdate();  // no connection: what was known still holds
            const auto mine = juce::JUCEApplication::getInstance()->getApplicationVersion();
            const bool newer = url.isNotEmpty() && versionKey(tag) > versionKey(mine);
            m.updateUrl = newer ? url : juce::String();
            m.updateVersion = newer ? tag.trimCharactersAtStart("vV") : juce::String();
            m.updateBtn.setToggleState(newer, juce::dontSendNotification);
            m.updateBtn.setTooltip(newer ? tx("Version ") + m.updateVersion + tx(" disponible : clique pour l'installer")
                                         : tx("Rechercher une mise à jour"));
            m.showUpdate();
            if (newer && manual) m.downloadUpdate(url, m.updateVersion);
            else if (manual)
                m.dialog(tx("Mise à jour"), tag.isEmpty() ? tx("Impossible de joindre GitHub, vérifie ta connexion.")
                                                           : tx("Tu as déjà la dernière version (") + mine + ").", { "OK" });
        });
    });
}

void MainComponent::showUpdate()
{
    updateBtn.setButtonText(updateBusy ? tx("…") : updateUrl.isNotEmpty() ? tx("Mise à jour ") + updateVersion : juce::String::fromUTF8("↻"));
    resized();
}

// Every second: in the window as soon as it is the one in use (once per version), else on the screen, over the game too,
// when it is found and then every 3 hours until it is installed
void MainComponent::tellUpdate()
{
    if (updateUrl.isEmpty() || updateBusy || ui::updatesAlone(*props, updateVersion)) return;
    if (isShowing() && juce::Process::isForegroundProcess())
    {
        if (props->getValue("updateAsked") != updateVersion && juce::Component::getCurrentlyModalComponent() == nullptr)  // never over a question or a menu already open
            downloadUpdate(updateUrl, updateVersion);
        return;
    }
    const auto now = juce::Time::getMillisecondCounter();
    if (updateTold != 0 && now - updateTold < 3 * 60 * 60 * 1000) return;
    updateTold = now;
    bubble.say(ui::cyan, [](auto& g, auto box) { ui::drawIcon(g, "down", box, ui::dark); }, tx("Mise à jour ") + updateVersion + tx(" disponible : ouvre Visxeur Audio pour l'installer"), 8000);
}

void MainComponent::downloadUpdate(const juce::String& url, const juce::String& version)
{
    props->setValue("updateAsked", version);
    updateTold = juce::Time::getMillisecondCounter();  // "later" is not a second later on the screen
    const bool alone = props->getBoolValue("updateAlone");
    dialog(tx("Mise à jour ") + version,
           tx("Visxeur Audio ") + version + tx(" va être téléchargé puis l'appli redémarre toute seule. Tes réglages, tes sons et ton compte sont gardés.")
               + (alone ? juce::String() : tx("\n\n« Toujours toute seule » : les prochaines s'installeront quand tu n'es pas devant ton PC.")),
           alone ? juce::StringArray { tx("Mettre à jour"), tx("Plus tard") } : juce::StringArray { tx("Mettre à jour"), tx("Toujours toute seule"), tx("Plus tard") },
           [this, url, alone](int r, const juce::StringArray&)
           {
               if (r == 2 && !alone) props->setValue("updateAlone", true);
               if (r == 1 || (r == 2 && !alone)) installUpdate(url, false);
           });
}

// Is this a moment when the sound can stop for two seconds without anyone noticing? Also the first minutes after Windows started the app near the clock
bool MainComponent::unseen() const
{
    return !remote->someone() && (vv::nobodyHere(10) || (!isShowing() && ticks < 5400 && !vx::fullScreen()));
}

// Never while Discord or a game listens: talking needs neither the mouse nor the keyboard. VX Optic only keeps clips, and is not a listener
void MainComponent::updateQuietly()
{
    if (updateBusy || !ui::updatesAlone(*props, updateVersion) || !unseen()) return;
    jobs.addJob([self = juce::Component::SafePointer<MainComponent>(this)]
    {
        const auto ears = vx::listeners();
        if (std::any_of(ears.begin(), ears.end(), [](auto& e) { return !juce::String::fromUTF8(e.exe.c_str()).startsWithIgnoreCase("VXOptic"); })) return;
        juce::MessageManager::callAsync([self] { if (self != nullptr) self->installUpdate(self->updateUrl, true); });
    });
}

// quiet: nobody is there to read a dialog, and the window stays where it was
void MainComponent::installUpdate(const juce::String& url, bool quiet)
{
    // Trust boundary: only this repository's release files
    if (updateBusy || !url.startsWith("https://github.com/visstickccb/graphify/releases/download/")) return;
    if (quiet) { props->setValue("updateTried", updateVersion); props->saveIfNeeded(); }
    updateBusy = true;
    showUpdate();
    updateBtn.setTooltip(tx("Téléchargement de la mise à jour…"));
    juce::Component::SafePointer<MainComponent> self(this);
    jobs.addJob([self, url, quiet, net = account->net]
    {
        const auto me = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
        const auto fresh = me.getSiblingFile("VisxeurAudio.new.exe");
        const bool ok = net->program(url, fresh, "VisxeurAudio");
        juce::MessageManager::callAsync([self, ok, me, fresh, quiet]
        {
            if (self == nullptr) return;
            auto& m = *self;
            m.updateBusy = false;
            m.showUpdate();
            const auto old = me.getSiblingFile("VisxeurAudio.old.exe");
            old.deleteFile();
            if (ok && (!quiet || m.unseen()) && me.moveFileTo(old))
            {
                if (fresh.moveFileTo(me))
                {
                    m.saveSettings();
                    if (me.startAsProcess(quiet && !m.isShowing() ? "--updated --minimized" : "--updated")) { juce::JUCEApplication::getInstance()->systemRequestedQuit(); return; }
                }
                old.moveFileTo(me);  // put the running version back
            }
            fresh.deleteFile();
            if (quiet) return;
            m.dialog(tx("Mise à jour"), tx("La mise à jour n'a pas pu s'installer (connexion ou dossier protégé). "
                                           "Réessaie, ou télécharge-la sur github.com/visstickccb/graphify/releases."), { "OK" });
        });
    });
}

// The flags at the top: every text is set when the window is made
void MainComponent::speak(bool english)
{
    vxlang::save(english);
    ui::remake(*this, [english] { vxlang::english() = english; });
}

// What the theme changes around the pages
void MainComponent::dress()
{
    ui::styleLabel(brand, 14.0f, ui::muted, true);
    ui::styleLabel(heading, 26.0f, ui::text, true);
    ui::styleLabel(sub, 13.5f, ui::muted);
    brand.setVisible(!ui::code);
    rain = ui::code ? std::make_unique<ui::Rain>() : nullptr;
    prompt = ui::code ? std::make_unique<ui::Prompt>("VX:\\audio") : nullptr;
    if (!ui::code) return;
    addAndMakeVisible(*rain, 0);  // under the entries
    addAndMakeVisible(*prompt);
    rain->play();
}

// Another theme. Only the pages are made again: the sound goes on, nobody on Discord hears it
void MainComponent::reskin()
{
    juce::MessageManager::callAsync([self = juce::Component::SafePointer<MainComponent>(this)]  // once the list of themes is gone
    {
        if (self == nullptr) return;
        auto was = ui::Leaving::of(*self);
        ui::wear();
        ui::theme().dress();
        self->sheet = nullptr;
        self->dress();
        self->createPages();
        if (self->barred) self->accountMenu();  // its sign-in stays in front, in the new colours
        self->sendLookAndFeelChange();
        self->repaint();
        if (was != nullptr) was->over(*self);
        self->leaving = std::move(was);
    });
}

bool MainComponent::micWorks() const
{
    auto* dev = deviceManager.getCurrentAudioDevice();
    return dev != nullptr && dev->isOpen() && dev->isPlaying() && there(chosen.inputDeviceName, true) && dev->getActiveInputChannels().countNumberOfSetBits() > 0;
}

// Sortie tab: is each chosen device actually there and running?
// The first thing between the voice and the friends, for the first page
void MainComponent::homeStatus()
{
    auto* dev = deviceManager.getCurrentAudioDevice();
    const bool out = dev != nullptr && dev->isOpen() && dev->isPlaying() && there(chosen.outputDeviceName, false);
    ui::Health h;
    h.mic = micWorks();
    h.cable = out && chosen.outputDeviceName.containsIgnoreCase("CABLE");
    h.phones = mainIsMonitor.load() ? out : monitor.isOpen() && there(monitorDevice, false);
    const auto chat = !homePage->ears.empty() && homePage->ears.front().chat ? homePage->ears.front() : ui::Hearing { {}, {}, true, false };
    h.act = tx("Réparer");
    if (micBar > 0) { h.title = tx("Windows bloque ton micro"); h.why = tx("Clique sur « Réparer » : on te montre où l'autoriser."); }
    else if (!h.mic) { h.title = tx("Ton micro ne répond pas"); h.why = tx("Il est débranché, éteint, ou ce n'est pas le bon."); }
    else if (!h.cable) { h.title = tx("Tes potes n'entendent pas encore Visxeur"); h.why = tx("Il manque le micro virtuel. C'est gratuit, et Visxeur l'installe pour toi."); }
    else if (!h.phones) { h.title = tx("Ton casque ne répond pas"); h.why = tx("Il est débranché, éteint, ou ce n'est pas le bon."); }
    else if (quiet || mixer.strips[0].mute.load()) { h.title = tx("Ton micro est coupé"); h.why = tx("Tes potes ne t'entendent pas."); h.act = tx("Rouvrir"); }
    else if (!chat.right) { h.title = chat.who + tx(" écoute un autre micro"); h.why = ui::hearingHelp(chat); h.act = {}; }
    else
    {
        h.good = true;
        h.act = {};
        h.title = chat.who.isNotEmpty() ? chat.who + tx(" t'entend, avec tes effets") : tx("Tout est prêt");
        h.why = chat.who.isNotEmpty() ? tx("Change de voix ou lance un son : ça passe en direct.") : tx("Va dans un vocal : tes potes entendront la voix que tu choisis ici.");
    }
    homePage->setHealth(h);
}

void MainComponent::homeSounds()
{
    std::vector<std::unique_ptr<ui::QuickSound>> all;
    for (int i = 0; i < board.size() && i < 24; ++i)
    {
        const int key = boardPage->keyOf(i);
        all.push_back(std::make_unique<ui::QuickSound>(board.clip(i).name, ui::Pad::tintOf(i), key > 0 ? juce::KeyPress(key).getTextDescription().toUpperCase() : juce::String(), boardPage->pads[(size_t) i]->locked));
    }
    homePage->setSounds(std::move(all));
}

void MainComponent::deviceStatus()
{
    auto& tb = outPage->toolbar;
    auto* dev = deviceManager.getCurrentAudioDevice();
    const bool running = dev != nullptr && dev->isOpen() && dev->isPlaying();

    const bool micOk = micWorks();
    tb.setStatus(0, micOk, micOk ? tx("connecté") : micBar > 0 ? tx("bloqué par Windows") : chosen.inputDeviceName.isEmpty() ? tx("aucun choisi") : tx("non détecté ou éteint"));
    const bool outOk = running && there(chosen.outputDeviceName, false);
    tb.setStatus(1, outOk, outOk ? tx("connecté") : chosen.outputDeviceName.isEmpty() ? tx("aucun choisi") : tx("non détecté"));
    const bool monOk = mainIsMonitor.load() ? outOk : monitor.isOpen() && there(monitorDevice, false);
    tb.setStatus(2, monOk, monOk ? tx("connecté") : tx("non détecté ou éteint"));
}
