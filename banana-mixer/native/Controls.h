#pragma once
#include "Theme.h"
#include <atomic>
#include <functional>

// The controls the pages share: a knob, a slider in the app's style, a card, and the title with its On / Off button
namespace ui
{

inline juce::String db1(double v) { return juce::String(v, 1) + " dB"; }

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

// Card base: paints the gradient-rim glass, children are laid out by each subclass
struct Card : juce::Component
{
    void paint(juce::Graphics& g) override { paintCard(g, getLocalBounds().toFloat().reduced(0.5f)); }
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

} // namespace ui
