// VX Cross and VX Optic use the same names for different things (ui::Editor, vv::Values, MainComponent):
// VX Cross gets its own here. Everything both share without change (JUCE, Account.h) is included first.
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "Account.h"
#define vv crossv
#define ui crossui
#define MainComponent CrossMain
