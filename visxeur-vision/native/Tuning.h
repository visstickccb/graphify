#pragma once
#include <juce_core/juce_core.h>
#include "Overclock.h"

namespace vv
{
CardTune cardTune();                                          // what the card's driver says now, NVIDIA's or AMD's
// MHz to add; the driver's answer, 0 when it is done (AMD's: -200 and further). Windows may ask for an administrator.
// giveBack: what there was before, even slower than the factory setting
int tuneCard(int core, int memory, bool giveBack = false);
constexpr int kAmdError = 200;

// A change of the card is made by a second VX Optic, started as administrator. It waits to be told that all is well,
// and puts back what there was if nobody answers: the screen went black, the app or the driver crashed
class TuneTrial
{
public:
    ~TuneTrial();
    juce::String start(int core, int memory);  // waits for the card's answer, away from the window's thread. Empty: it is done, now `answer`
    void answer(bool keep);

    static int helper(const juce::String& commandLine);  // the second VX Optic's whole life
    static juce::String selfTest();

private:
    void close();
    void *process = nullptr, *done = nullptr, *keep = nullptr, *back = nullptr;
};
}
