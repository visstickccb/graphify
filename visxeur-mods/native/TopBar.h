#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "Layered.h"
#include "Media.h"

// A bar at the top of the main screen, like the macOS menu bar: date and time on the left, what is playing on the right
// with previous / play / next. A click on the title opens a small player card. Windows keeps other windows out of its space.
class TopBar
{
public:
    TopBar();
    ~TopBar();
    void show(bool on);                  // on: shows the bar, reserves its space and starts listening to the media controls
    void setHidden(bool hidden);         // a game in full screen: out of the way, the space stays reserved
    void tick();                         // the minute changed: redraw the date and time
    void raise() { bar.raise(); card.raise(); }

private:
    void setTrack(const vmedia::Track& t);
    void drawBar();
    void drawCard();
    void clickBar(int x, int y);
    void clickCard(int x, int y);
    void openCard(bool open);
    void watchCard();

    struct Hit { juce::Rectangle<int> area; int what; };  // what: 0 previous, 1 play, 2 next, 3 card toggle
    Layered bar { true, true }, card { true, true };
    vmedia::Track track;
    juce::Rectangle<int> spot;           // where the bar is on screen, physical pixels
    std::vector<Hit> barHits, cardHits;
    juce::Rectangle<int> cardSpot;
    float scale = 1.0f;
    bool on = false, hidden = false, cardOpen = false;
    int lastMinute = -1;
    int awayTicks = 0;
    juce::TimedCallback away { [this] { watchCard(); } };
    std::shared_ptr<bool> alive = std::make_shared<bool>(true);
};
