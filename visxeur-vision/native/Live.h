#pragma once
#include <juce_graphics/juce_graphics.h>
#include "LiveOrder.h"

namespace vv
{
// The filter only exists on the player's screen: every live or recording program films the game before it. "VX Live" is a window that
// shows the game with the filter in its pictures, for TikTok LIVE Studio, OBS or Discord to film instead.
// It is a second VXOptic.exe (--live): a program of its own, so that it can copy the screen while the clips do too, and gives everything back once closed
class LiveWindow
{
public:
    ~LiveWindow() { close(); }
    bool open(const juce::String& device, int height, int fps);
    void close();
    bool isOpen() const;       // the player can close the window too
    void show(bool visible);   // else it stays at the edge of the screen: it is filmed all the same
    void look(const Values& v);  // what the screen has now; costs nothing when it did not change
    int pictures() const;      // drawn since it is open
    long refused() const;      // Windows' answer while it does not let this screen be copied, else 0
    void mirror(void* appWindow, juce::Rectangle<int> place);  // what viewers get, drawn by Windows itself over this part of the app: it costs the app nothing. Empty: hidden

private:
    LiveOrder* order = nullptr;
    void *memory = nullptr, *process = nullptr, *thumbnail = nullptr;
    juce::Rectangle<int> mirrored;
    Values last = defaults();
    bool visible = false;
};

int liveWindow();  // the second program
}
