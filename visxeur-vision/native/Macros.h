#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include "Macro.h"

namespace vv
{
juce::String keyName(int vk);
int vkOf(int juceKeyCode);  // JUCE names the top row of a French keyboard by its symbols (& é "), Windows by its digits

// Listens to the keyboard (raw input: nothing runs until a key moves, no hook in the games) and sends the macros' keys.
// Its thread only exists while a macro is ready or a key is being picked.
class MacroRunner : private juce::Thread
{
public:
    MacroRunner();
    ~MacroRunner() override;

    // onlyFull: only when a game covers the screen. everywhere: also in the games that can ban for it
    void set(const std::vector<Macro>& list, bool onlyFull, bool everywhere);
    void setTesting(bool on) { testing = on; }  // the Macros page is in front: works in our own window too
    void capture(std::function<void(int)> done, bool mouse);  // the next key pressed, 0 for Escape; replaces the last request
    void tap(int vk, bool down);  // a key seen by our window (Linux builds, where there is no raw input)
    int progress(int macro) const;
    juce::String refusedBy() const;  // the competitive game a macro was last refused in

    std::function<void(int vk)> onSent;  // message thread
    static juce::String selfTest();      // build machine: a real key press in, real key presses out. Empty when all went well

private:
    void run() override;
    void wakeUp();
    bool allowed();
    void sync(bool stop);
    void sent(int vk, bool down);
    void captured(int vk);

    struct Order { std::vector<Macro> list; bool onlyFull = false, everywhere = false; };
    mutable juce::CriticalSection lock;  // everything the two threads share
    std::optional<Order> order;
    std::function<void(int)> wanted;
    bool wantedMouse = false;
    std::vector<std::pair<int, bool>> taps;
    std::vector<int> progresses;
    juce::String refused;

    MacroEngine engine;  // the thread's own
    bool onlyFull = false, everywhere = false;
    std::atomic<bool> testing { false }, takeInjected { false };
    void* wake = nullptr;  // Windows event
    juce::WaitableEvent wakeLinux;
    JUCE_DECLARE_WEAK_REFERENCEABLE(MacroRunner)
};
}
