#pragma once
// Windows default playback and recording devices ("Son du PC", "Micro partout"). JUCE-free so Platform.cpp can include <windows.h> on its own.
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace vx {
// input = recording devices (micro), otherwise playback devices (casque)
std::string defaultDeviceName(bool input);                         // friendly name (UTF-8) of the Windows default, "" elsewhere
bool setDefaultDevice(const std::string& nameUtf8, bool input);  // makes it the Windows default for every role
bool keyDown(int keyCode);  // key held anywhere in Windows, even while a game has the focus (soundboard binds)
bool animationsOff();        // Windows' setting "animation effects"

// Equalizer APO, the engine that changes what the PC plays (Apo.h): where it reads its settings ("" when it is not installed), and whether the
// default output goes through it. Its own window is where the devices are ticked
struct ApoPlace { std::string config; bool here = false; };
ApoPlace apoPlace();
void openApoWindow();

// The voices installed with Windows, French ones first, and one of them reading a sentence (48 kHz mono; takes a moment, not on the UI thread)
struct Speaker { std::string id, name; };
std::vector<Speaker> speakers();
bool speak(const std::string& textUtf8, const std::string& speakerId, std::vector<int16_t>& pcm);

// The programs that have a sound open in Windows ("Spotify.exe"), and the first process of one of them (0: not running).
// Names come from the list of processes: none of them is opened
std::vector<std::string> soundPrograms();
uint32_t findProgram(const std::string& exe);

// What one program plays, with all it started, while it still comes out of the headphones as usual. pid 0: all the PC but this app.
// Windows 10 version 2004 or later
class Loopback
{
public:
    using Heard = std::function<void(const float* stereo, int frames)>;  // 48 kHz, on its own thread
    enum class State { off, starting, on, refused };
    Loopback();
    ~Loopback();
    void start(uint32_t pid, Heard);
    void stop();
    State state() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
}
