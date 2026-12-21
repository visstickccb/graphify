#pragma once
#include <juce_core/juce_core.h>
#include <map>
#include "Filter.h"
#include "Modes.h"

namespace vv
{
struct Monitor { juce::String device; int width = 0, height = 0; bool primary = false; int x = 0, y = 0; };
std::vector<Monitor> monitors();
std::map<juce::String, juce::String> monitorNames();  // device -> what is written on the screen ("LG ULTRAGEAR")

// Resolution of one screen. Nothing is saved in Windows, so its own resolution is back after a restart at the latest
std::vector<Mode> modes(const juce::String& device);
Mode currentMode(const juce::String& device);
Mode normalMode(const juce::String& device);                // the one saved in Windows' settings
bool setMode(const juce::String& device, const Mode& m);    // stretched over the whole screen
bool restoreMode(const juce::String& device);

// Low priority and Windows' efficiency mode for this process, so it never takes CPU time from a game
void lowFootprint();

// Lower-case exe names of the programs running now (one snapshot, a few ms)
juce::StringArray runningPrograms();

// Gives Windows back the memory the app is not using (when it goes to the tray)
void trimMemory();
// What fills the screen now ("" when it is only the desktop or a normal window): changes when a game opens, closes or switches mode
juce::String fullScreenGame();
bool hdrOn(const juce::StringArray& devices);  // Windows may ignore the tone curve on an HDR screen
// The graphics driver's own saturation for one screen (1 = untouched, up to 2): the driver's name, or nullptr when there is no
// NVIDIA/AMD setting there or it did not hold. note: what the driver answered
const char* driverSaturation(const juce::String& device, float& s, bool write, juce::String* note = nullptr);
bool keyPressed(int vk);  // pressed since the last poll or held, anywhere in Windows (hotkeys in game)
bool keyHeld(int vk);

// Puts the filter on the screen and takes it off (Windows only; does nothing elsewhere).
// The tone curve goes in each chosen monitor's gamma ramp, on top of the ramp the monitor had before (its colour
// calibration), which is put back at the end. Those ramps are also kept in a file, so a crash is undone at the next launch.
// Saturation goes through the graphics driver; hue, and saturation without a driver setting, in the desktop's colour matrix
// (Magnification API, dropped by Windows when the app exits), which may skip a full screen game and can't leave a screen out.
class Display
{
public:
    explicit Display(juce::File savedRamps);
    ~Display() { off(); }

    // false: Windows refused a ramp (by default it only accepts ramps close to neutral), so a softer one is on
    bool apply(const Values& v, const juce::StringArray& devices);
    void off();
    // Puts our ramp back after a game, a sleep or a display change reset it. force: without trusting what Windows reads back
    // (a game can change the screen behind it), and the colours are redone too
    void keep(bool force = false);
    bool isOn() const { return on; }
    // true: the graphics driver put our ramp on a screen left out too (one ramp for every screen of the card)
    bool linked() const { return linkedScreens; }

    // Who puts the saturation on: "NVIDIA", "AMD", "Windows", or "" (neutral, or impossible with a screen left out)
    juce::String colourBy() const { return by; }

    using Words = std::array<uint16_t, 768>;  // the WORD[3][256] of Get/SetDeviceGammaRamp

private:
    void save();
    void colours();
    juce::File saved;
    Values values = defaults();
    juce::StringArray screens;
    juce::String by, lastGame, written;  // written: ecrans.txt as it is on disk
    std::map<juce::String, float> driverBase;  // the driver's saturation before ours, per screen
    std::map<juce::String, Words> base, mine;
    bool on = false, mag = false, linkedScreens = false;
};

// Lifts that limit: GdiIcmGammaRange = 256 in HKLM (asks for admin rights). Takes effect after a restart.
bool unlockGammaRange();
}
