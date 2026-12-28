#pragma once
#include <juce_core/juce_core.h>
#include "Fps.h"

namespace vv
{
// The waits (ms) between the pictures this screen shows, for that long: Windows says when each one came, nothing is put into the game.
// Blocks: never on the window's thread. Empty: the screen could not be read (a program gets one copy of a screen, not two)
std::vector<double> pictureWaits(const juce::String& device, double seconds, const std::atomic<bool>& stop);
juce::String fpsSelfTest();  // build machine: a window that changes 30 times a second and freezes once
}
