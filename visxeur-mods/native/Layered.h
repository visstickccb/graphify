#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// A picture shown on screen with per-pixel transparency, that never takes focus. By default the mouse goes through it;
// a clickable one only lets clicks through where it is transparent. Physical pixels on Windows (the app is DPI aware).
// Used for the desktop clock (bottom), the dock glass and icons (top) and the top bar (top, reserves its space).
class Layered
{
public:
    explicit Layered(bool topmost, bool clickable = false);
    ~Layered();
    void show(const juce::Image& image, int x, int y);  // premultiplied ARGB, drawn 1:1
    void hide();
    void toBottom();
    void raise();  // back above the taskbar after it was clicked
    void onClick(std::function<void(int, int)> f);  // position inside the picture, clickable windows only
    // Top bar: tells Windows to keep other windows out of the top `height` pixels of the main screen.
    // Returns where the bar goes. release() gives the space back.
    juce::Rectangle<int> reserveTop(int height);
    void release();
    // What is on screen there, without our own layered windows (opaque ARGB)
    static juce::Image grab(int x, int y, int w, int h);

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
