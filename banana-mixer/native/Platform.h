#pragma once
// Windows default playback and recording devices ("Son du PC", "Micro partout"). JUCE-free so Platform.cpp can include <windows.h> on its own.
#include <cstdint>
#include <string>
#include <vector>

namespace vx {
// input = recording devices (micro), otherwise playback devices (casque)
std::string defaultDeviceName(bool input);                         // friendly name (UTF-8) of the Windows default, "" elsewhere
bool setDefaultDevice(const std::string& nameUtf8, bool input);  // makes it the Windows default for every role
bool keyDown(int keyCode);  // key held anywhere in Windows, even while a game has the focus (soundboard binds)
bool animationsOff();        // Windows' setting "animation effects"

// The voices installed with Windows, French ones first, and one of them reading a sentence (48 kHz mono; takes a moment, not on the UI thread)
struct Speaker { std::string id, name; };
std::vector<Speaker> speakers();
bool speak(const std::string& textUtf8, const std::string& speakerId, std::vector<int16_t>& pcm);
}
