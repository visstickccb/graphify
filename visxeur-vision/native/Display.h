#pragma once
#include <juce_core/juce_core.h>
#include <map>
#include "Filter.h"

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

// Puts the filter on the screen and takes it off (Windows only; does nothing elsewhere).
// The tone curve goes in each chosen monitor's gamma ramp, on top of the ramp the monitor had before (its colour
// calibration), which is put back at the end. Those ramps are also kept in a file, so a crash is undone at the next launch.
// Saturation and hue go in the desktop's colour matrix (Magnification API), which Windows drops when the app exits.
class Display
{
public:
    explicit Display(juce::File savedRamps);
    ~Display() { off(); }

    // false: Windows refused a ramp (by default it only accepts ramps close to neutral)
    bool apply(const Values& v, const juce::StringArray& devices);
    void off();
    void keep();  // puts our ramp back after a game, a sleep or a display change reset it
    bool isOn() const { return on; }
    // true: the graphics driver put our ramp on a screen left out too (one ramp for every screen of the card)
    bool linked() const { return linkedScreens; }

    using Words = std::array<uint16_t, 768>;  // the WORD[3][256] of Get/SetDeviceGammaRamp

private:
    void save();
    juce::File saved;
    std::map<juce::String, Words> base, mine;
    bool on = false, mag = false, linkedScreens = false;
};

// Lifts that limit: GdiIcmGammaRange = 256 in HKLM (asks for admin rights). Takes effect after a restart.
bool unlockGammaRange();
}
