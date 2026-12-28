#include "Crash.h"

#if JUCE_WINDOWS
 #define NOMINMAX
 #include <windows.h>

// Addresses inside each file, for example "VXOptic.exe+0x1a2b3c": a player's PC has no names for ours, the .map file kept by the build does (tests/crash.py)
juce::String vx::crashPlace(void* info)
{
    juce::String text;
    const auto add = [&text](void* at)
    {
        HMODULE file = nullptr;
        wchar_t path[MAX_PATH] {};
        if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR) at, &file))
            GetModuleFileNameW(file, path, MAX_PATH);
        text << juce::String(path).fromLastOccurrenceOf("\\", false, false) << "+0x" << juce::String::toHexString((juce::int64) ((char*) at - (char*) file)) << "\n";
    };
    if (auto* e = static_cast<EXCEPTION_POINTERS*>(info); e != nullptr && e->ExceptionRecord != nullptr)
    {
        text << "code 0x" << juce::String::toHexString((juce::int64) e->ExceptionRecord->ExceptionCode) << " at ";
        add(e->ExceptionRecord->ExceptionAddress);
    }
    void* stack[64];
    const int n = CaptureStackBackTrace(0, 64, stack, nullptr);
    for (int i = 0; i < n; ++i) add(stack[i]);
    return text;
}
#else
juce::String vx::crashPlace(void*) { return juce::SystemStats::getStackBacktrace(); }
#endif
