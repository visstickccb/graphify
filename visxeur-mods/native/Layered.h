#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// A picture shown on screen with per-pixel transparency, that the mouse goes through and that never takes focus.
// Physical pixels on Windows (the app is DPI aware). Used for the desktop clock (bottom) and the dock glass (top).
class Layered
{
public:
    explicit Layered(bool topmost);
    ~Layered();
    void show(const juce::Image& image, int x, int y);  // premultiplied ARGB, drawn 1:1
    void hide();
    void toBottom();
    // What is on screen there, without our own layered windows (opaque ARGB)
    static juce::Image grab(int x, int y, int w, int h);

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
