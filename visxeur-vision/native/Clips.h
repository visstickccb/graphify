#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "ClipBuffer.h"

namespace vv
{
struct ClipSettings
{
    int seconds = 30, height = 1080, fps = 60;
    bool mic = false;
    bool operator==(const ClipSettings& o) const { return seconds == o.seconds && height == o.height && fps == o.fps && mic == o.mic; }
};

// Keeps the last seconds of one screen in memory, ready to be saved.
// Windows hands over the picture already on the graphics card (Desktop Duplication: nothing is put into the game), the card
// shrinks it and compresses it on its video chip (NVENC, AMD VCE, Intel Quick Sync), which games don't use. Only the
// compressed video comes back to memory; nothing is written to the disk before a clip is saved.
class Recorder
{
public:
    Recorder();
    ~Recorder();
    void start(const juce::String& device, const ClipSettings& s);
    void stop();
    bool isRunning() const;
    void setPaused(bool p);  // out of the game: nothing is captured, what was before stays ready to save
    juce::String device() const;
    juce::String encoder() const;  // name of the video chip's encoder, "" until it runs
    juce::String error() const;    // why it stopped by itself

    // Writes the clip on a background thread; done(true / false) comes back on the message thread
    void save(const juce::File& mp4, std::function<void(bool)> done);

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

// A lighter copy, at most maxBytes; slow (a few seconds), not on the message thread. seconds: the clip's length
bool shrinkClip(const juce::File& from, const juce::File& to, juce::int64 maxBytes, double& seconds, int maxHeight = 0);
juce::Image videoThumbnail(const juce::File& file);  // Windows' own preview picture; slow, not on the message thread
void savedSound();
// Used by the build: made-up pictures and sound through the encoder, the buffer and the file, then read back. "" when all is well
juce::String clipSelfTest(const juce::File& mp4);
}
