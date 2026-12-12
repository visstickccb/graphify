#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <map>
#include "Crosshair.h"

namespace vv
{
struct Monitor { juce::String device; int width = 0, height = 0; bool primary = false; int x = 0, y = 0; };
std::vector<Monitor> monitors();

// Low priority and Windows' efficiency mode for this process, so it never takes CPU time from a game
void lowFootprint();

// Lower-case exe names of the programs running now (one snapshot, a few ms)
juce::StringArray runningPrograms();

// Gives Windows back the memory the app is not using (when it goes to the tray)
void trimMemory();
bool keyPressed(int vk);  // pressed since the last poll or held, anywhere in Windows (hotkeys in game)
bool keyHeld(int vk);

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

    bool apply(const Values& v, const juce::StringArray& devices);  // true: shown on every chosen monitor
    void off();
    void keep();  // back on top, in case a game or another window went over it
    void dynamic(int extra, bool hidden);  // spread in pixels and aim hiding; redraws only when one of them changed
    bool isOn() const { return on; }
    bool linked() const { return false; }  // the screen picker's warning is about filters, never true here

private:
    struct Overlay;
    std::map<juce::String, std::unique_ptr<Overlay>> windows;  // per monitor device name
    bool on = false;
    Values current = defaults();
    int extraNow = 0;
    bool hiddenNow = false;
};
}
