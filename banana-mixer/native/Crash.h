#pragma once
#include <juce_core/juce_core.h>

namespace vx
{
// Called while the app dies: where, then what called what, one line each
juce::String crashPlace(void* info);
}
