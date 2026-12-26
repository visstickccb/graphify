#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "Crosshair.h"
#include "Display.h"

namespace aim
{
// The crosshair as an image, `zoom` pixels per setting pixel: colour and outline already blended, transparent elsewhere.
// Square, odd side (2 * radius + 1), the crosshair's centre on the middle pixel.
// `extra`: pixels added to the gap by the dynamic spread (the image keeps the same size).
juce::Image render(const Values& v, float zoom = 1.0f, float extra = 0.0f);

// The user's own crosshair picture (shape "Image", Premium); invalid: that shape falls back to the cross
juce::Image& customImage();

// Shows the crosshair in a small transparent window at the centre of each chosen monitor, always on top and
// click-through (the game keeps the mouse and the keyboard). Nothing is drawn into the game itself.
class Display
{
public:
    Display();
    ~Display();

    void apply(const Values& v, const juce::StringArray& devices);
    void off();
    void keep();  // back on top, in case a game or another window went over it
    void dynamic(int extra, bool hidden);  // spread in pixels and aim hiding; redraws only when one of them changed
    bool isOn() const { return on; }

private:
    struct Overlay;
    std::map<juce::String, std::unique_ptr<Overlay>> windows;  // per monitor device name
    bool on = false;
    Values current = defaults();
    int extraNow = 0;
    bool hiddenNow = false;
};
}
