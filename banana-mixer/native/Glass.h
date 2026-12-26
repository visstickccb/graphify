#pragma once
#include "Theme.h"
#include <juce_gui_extra/juce_gui_extra.h>

// Shared by the Visxeur apps
namespace ui
{
// A new version was found: ask in the window when it is the one in use, else a balloon near the clock (never over a game).
// Each only once per version; after that the update button stays lit.
inline void tellUpdate(juce::Component& window, juce::SystemTrayIconComponent* tray, juce::PropertiesFile& props,
                       const juce::String& app, const juce::String& version, const std::function<void()>& ask)
{
    const bool inUse = window.isShowing() && juce::Process::isForegroundProcess();
    if (!inUse && tray == nullptr) return;
    const auto key = inUse ? "updateAsked" : "updateBalloon";
    if (props.getValue(key) == version) return;
    props.setValue(key, version);
    if (inUse) ask();
    else tray->showInfoBubble(app + " " + version, tx("Une mise à jour est disponible. Ouvre l'appli et clique sur ↻ pour l'installer."));
}

// Modal dialog drawn inside the window: frosted (blurred) copy of what is behind, glass tint, light sheen,
// neon rim. Result: 1 for the first button, 2 for the second..., 0 for Escape.
struct GlassDialog : juce::Component
{
    using Fields = std::vector<std::pair<juce::String, juce::String>>;  // caption, initial text

    GlassDialog(juce::Component& host, const juce::String& title, const juce::String& message,
                const juce::StringArray& buttons, const Fields& fields)
    {
        setName(title);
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
            ed->setSelectAllWhenFocused(true);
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
#ifdef VX_OPTIC_PALETTE
        g.setColour(raised);
        g.fillRoundedRectangle(r, corner(18.0f));
        if (code) { g.setColour(cyan.withAlpha(0.35f)); g.drawRoundedRectangle(r, 5.0f, 1.0f); }
        return;
#endif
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
        const int n = (int) btns.size(), bw = juce::jmin(150, (r.getWidth() - 10 * (n - 1)) / n), total = bw * n + 10 * (n - 1);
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
} // namespace ui
