#pragma once
#include <juce_core/juce_core.h>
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
    bool refused() const;      // Windows does not let this screen be copied

private:
    LiveOrder* order = nullptr;
    void *memory = nullptr, *process = nullptr;
    Values last = defaults();
    bool visible = false;
};

int liveWindow();  // the second program
}
