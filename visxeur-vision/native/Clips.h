#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "Cut.h"
#include "Auto.h"

namespace vv
{
struct ClipSettings
{
    int seconds = 30, height = 1080, fps = 60;
    bool mic = false;
    int ear = 0;  // the clip that saves itself: 0 off, 1 rarely, 2 normal, 3 often. It listens to the microphone too, without keeping it unless `mic` says so
    bool operator==(const ClipSettings& o) const { return seconds == o.seconds && height == o.height && fps == o.fps && mic == o.mic && ear == o.ear; }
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
    bool heard();                  // something strong since the last call (ClipSettings::ear)
    int froze();                   // ms, the longest wait for a new picture since the last call, 0 when none was felt

    // Writes the clip on a background thread; done(true / false) comes back on the message thread
    void save(const juce::File& mp4, std::function<void(bool)> done, int last = 0);  // last: that many seconds only

private:
    friend class Eye;
    struct Impl;
    std::unique_ptr<Impl> impl;
};

// The microphone alone, for the word that keeps the clip (WordView.h): made, called and let go on one thread; each call adds what came since the last one, at 48 kHz
std::function<void(std::vector<float>&)> micReader();
// Windows' privacy settings keep the microphone from every desktop program (it only answers "access denied")
bool micRefused();

// Vision auto's look at the screen: how bright the picture is, three times a second. A few lines of it are copied on the
// card, never the whole picture, and nothing waits for them. Windows gives a program one copy of a screen, not two: when the
// recorder already has that screen, the look is taken there.
class Eye
{
public:
    explicit Eye(Recorder& r);
    ~Eye();
    void watch(const juce::String& device);  // "" : at rest, everything is given back to the card
    bool look(Light& l);                      // a new measure since the last call?
    static juce::String selfTest();           // build machine: a dark window then a bright one over the whole screen

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
    Recorder& recorder;
    juce::String watched;
};

// A clip made again with the filter in its pictures (the recorder saves the game as it is, without it)
struct Reel
{
    bool vertical = true;             // 1080 x 1920 for TikTok, without the filter on top and with it below; else the clip's own format
    Values look = defaults();         // the profile
    bool automatic = false;           // Vision auto follows the light of the clip
    float force = 0.5f;               // its force, 0..1
    std::vector<juce::Image> marks;   // vertical: laid over the middle, from before the filter comes in to after
    std::function<bool(float)> progress;  // 0..1, for each picture; false stops there
};
bool filterClip(const juce::File& from, const juce::File& to, const Reel& how);  // slow (about the clip's own length), not on the message thread

// A clip as the user cut it and dressed it up
struct Edit
{
    enum Shape { same, bands, zoomed };  // the clip's own format; upright for TikTok, whole between blurred bands or filling the screen
    Cut cut;
    int shape = same;
    std::shared_ptr<const Table> filter;  // none: the game as it is
    juce::Image caption;                  // laid over the picture, as wide as the video
    float captionAt = 0.15f;              // its middle, from the top (0..1)
    std::function<bool(float)> progress;  // 0..1; false stops there
};
inline juce::Point<int> editSize(int shape, int w, int h) { return shape == Edit::same ? juce::Point<int>(w & ~1, h & ~1) : juce::Point<int>(1080, 1920); }
bool editClip(const juce::File& from, const juce::File& to, const Edit& how);  // slow, not on the message thread

// A video made of the strong moments of several clips, cut on the beat of a music (Montage.h)
struct BestOf
{
    std::vector<juce::File> clips;        // in the order they were recorded
    double seconds = 30;                  // about: it ends on a bar
    int shape = Edit::zoomed;             // `same` is 1920 x 1080
    bool own = true;                      // the app's music, unless there is another one
    juce::File music;
    std::vector<std::shared_ptr<const Table>> filters;  // one for each clip, or none at all
    juce::Image title, mark;              // over the first bar and the last one, centred
    std::function<bool(float)> progress;  // 0..1; false stops there
};
bool makeBestOf(const juce::File&, const juce::File& to, const BestOf& how);  // slow, not on the message thread; the first file is only there to look like the others

// The clip being edited: its pictures (as wide as asked at most) and its sound. Every callback comes on the message thread
class ClipPlayer
{
public:
    explicit ClipPlayer(const juce::File& f, int wide = 640);
    ~ClipPlayer();
    std::function<void(bool ok)> onReady;             // the four below can be read from here on
    std::function<void(const juce::Image&)> onPicture;
    std::function<void()> onEnd;                      // played to the end
    double length() const;
    juce::Point<int> size() const;
    const std::vector<int16_t>& sound() const;

    void setFilter(std::shared_ptr<const Table> t);   // shown from the next picture on
    void show(double t);                              // stops; the picture at that second of the clip
    void play(double made, const Cut& c);             // from that second of the cut video, with its sound
    void stop();
    bool isPlaying() const;
    double position() const;                          // seconds of the cut video, while playing

private:
    struct Impl;
    std::shared_ptr<Impl> impl;
};

// A lighter copy, at most maxBytes; slow (a few seconds), not on the message thread. seconds: the clip's length
bool shrinkClip(const juce::File& from, const juce::File& to, juce::int64 maxBytes, double& seconds, int maxHeight = 0);
juce::Image videoThumbnail(const juce::File& file);  // Windows' own preview picture; slow, not on the message thread
void savedSound();
// Used by the build: made-up pictures and sound through the encoder, the buffer and the file, then read back. "" when all is well
juce::String clipSelfTest(const juce::File& mp4);
}
