#pragma once
// Windows default playback and recording devices ("Son du PC", "Micro partout"). JUCE-free so Platform.cpp can include <windows.h> on its own.
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace vx {
// input = recording devices (micro), otherwise playback devices (casque)
bool fullScreen();                                              // a game, or a video, fills the screen
std::string defaultDeviceName(bool input);                         // friendly name (UTF-8) of the Windows default, "" elsewhere
bool setDefaultDevice(const std::string& nameUtf8, bool input);  // makes it the Windows default for every role
bool keyDown(int keyCode);  // key held anywhere in Windows, even while a game has the focus (soundboard binds)
bool animationsOff();        // Windows' setting "animation effects"
std::string wayOut();       // this PC's address on the network it goes out by ("192.168.1.20"), "" without one

// Equalizer APO, the engine that changes what the PC plays (Apo.h): where it reads its settings ("" when it is not installed), whether the
// default output goes through it, and whether it is recent enough for setUpApo() without its installer
struct ApoPlace { std::string config; bool here = false, recent = false; };
ApoPlace apoPlace();

// Puts it on the default output, none of its own windows opened. installer: its official file, just downloaded; "": it is already on this PC.
// Windows asks the player once, in front of the window given here; then a second Visxeur, with administrator rights, does the work: apoWork(), whose
// result is its exit code. Takes up to a minute, not on the UI thread. going: called while it works, false stops waiting for it
enum class ApoDone { failed, works, restart, refused };  // restart: it is in place, but only a restart of the PC will tell
// A setup, with administrator rights, followed to its end: works then only means that it ran
ApoDone runAsAdmin(const std::string& file, const std::string& arguments, void* window, const std::function<bool()>& going);
ApoDone setUpApo(const std::string& installer, void* window, const std::function<bool()>& going);
ApoDone apoWork(const std::string& output, const std::string& installer);

// The voices installed with Windows, French ones first, and one of them reading a sentence (48 kHz mono; takes a moment, not on the UI thread)
struct Speaker { std::string id, name; };
std::vector<Speaker> speakers();
bool speak(const std::string& textUtf8, const std::string& speakerId, std::vector<int16_t>& pcm);

// The sound of a video, or of any file Windows can play (MP4, M4A, MOV, MKV, AAC...): its first seconds, on one or two channels. Takes a moment, not on the UI thread
bool soundOf(const std::string& pathUtf8, double seconds, std::vector<int16_t>& pcm, int& channels, double& rate);

// The programs that have a sound open in Windows ("Spotify.exe"), and the first process of one of them (0: not running).
// Names come from the list of processes: none of them is opened
std::vector<std::string> soundPrograms();
uint32_t findProgram(const std::string& exe);

// The programs that listen to a microphone right now, and the name of that microphone. Takes a moment, not on the UI thread
struct Ear { std::string exe, mic; };
std::vector<Ear> listeners();
// Windows' privacy settings keep the microphone from every desktop program (it only answers "access denied")
bool micRefused();

// "Jeu ↔ Potes" (Balance.h): the volumes of the other programs, in Windows' own mixer. On its own thread, asleep when both are off.
// file: where each program's own volume is kept while another is in place; they are given back when both are off, at the end, or at the next start after a crash
class Levels
{
public:
    explicit Levels(const std::string& fileUtf8);
    ~Levels();
    void set(float side, bool duck);  // side: -1 the game first, 1 the friends first. duck: the rest goes down while a friend speaks
    bool speaking() const;            // a friend speaks, and the rest is down

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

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
