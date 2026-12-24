#pragma once
#include "Theme.h"

// Shared by VX Optic and Visxeur Audio: a word on the screen, over the game too
namespace vv
{
// A picture laid over the game, that lets the mouse and the keyboard through. Nothing is drawn in the game itself
class Overlay
{
public:
    Overlay();
    ~Overlay();
    void show(const juce::Image& image, juce::Point<int> corner, float opacity);  // in the screen's own pixels
    void hide();  // the window goes too: one left over a game would cost it images

private:
    struct Window;
    std::unique_ptr<Window> window;
};

juce::Rectangle<int> frontArea();  // the screen of the window in front, in its own pixels
}

namespace ui
{
// A line at the top of the screen for a second and a half: what a key just changed, without leaving the game
class Bubble : private juce::Timer
{
public:
    using Draw = std::function<void(juce::Graphics&, juce::Rectangle<float>)>;  // the little picture, on a disc of that colour
    void say(juce::Colour, const Draw&, const juce::String& line, double forMs = 1500);

private:
    void timerCallback() override;
    vv::Overlay overlay;
    juce::Image image;
    juce::Point<int> corner;
    double since = 0, stay = 1500;
};
}
