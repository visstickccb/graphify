#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace vx
{
// Windows' privacy settings for the microphone. A program that was refused once stays refused until it starts again, even when the player allows it
// (tests/windows.ps1: the same program still refused, a new one let in): so the app starts again by itself when these settings go from no to yes
class MicRight
{
public:
    // To ask now and then while the microphone is refused. True once: starting again brings it back
    bool back()
    {
        if (allowed()) return std::exchange(no, false);
        no = true;
        return false;
    }

private:
    static bool allowed()
    {
       #if JUCE_WINDOWS
        for (const char* whose : { "HKEY_LOCAL_MACHINE", "HKEY_CURRENT_USER" })
            for (const char* who : { "", "NonPackaged\\" })
                if (juce::WindowsRegistry::getValue(juce::String(whose) + "\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\CapabilityAccessManager\\ConsentStore\\microphone\\" + who + "Value") == "Deny") return false;
        return true;
       #else
        const char* f = std::getenv("VISXEUR_NO_MIC");
        return f == nullptr || !juce::File(f).existsAsFile();
       #endif
    }

    bool no = !allowed();
};
} // namespace vx
