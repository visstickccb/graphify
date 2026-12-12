#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// Big desktop clock: day name in wide spaced capitals, the date, the time. Sits behind every window, ignores the mouse.
class DeskClock
{
public:
    DeskClock();
    ~DeskClock();
    void show(bool on);
    void tick();  // redraws when the minute changed, and puts the clock back at the bottom of the window stack
    static juce::Image render(juce::Time now, float scale);

private:
    struct Window;
    std::unique_ptr<Window> window;
    int lastMinute = -1;
};
