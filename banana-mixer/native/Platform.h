#pragma once
// Windows default playback device ("Son du PC"). JUCE-free so Platform.cpp can include <windows.h> on its own.
#include <string>

namespace vx {
std::string defaultOutputName();                    // friendly name (UTF-8) of the Windows default output, "" elsewhere
bool setDefaultOutput(const std::string& nameUtf8);  // makes that output the Windows default for every role
}
