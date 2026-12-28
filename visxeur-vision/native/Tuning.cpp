#include "Tuning.h"
#include "Lang.h"

#if JUCE_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>

namespace vv
{
static const wchar_t *const kDone = L"Local\\VXOpticTuneDone", *const kKeep = L"Local\\VXOpticTuneKeep", *const kBack = L"Local\\VXOpticTuneBack";
constexpr int kNotKept = 2, kFailed = 100;  // the helper's exit codes; kFailed + the driver's error

int TuneTrial::helper(const juce::String& commandLine)
{
    const auto words = juce::StringArray::fromTokens(commandLine.fromFirstOccurrenceOf("--overclock", false, false).trim(), " ", "");
    const int core = words[0].getIntValue(), memory = words[1].getIntValue();
    const auto before = cardTune();
    HANDLE done = OpenEventW(EVENT_MODIFY_STATE, FALSE, kDone), answers[] { OpenEventW(SYNCHRONIZE, FALSE, kKeep), OpenEventW(SYNCHRONIZE, FALSE, kBack) };
    if (done == nullptr || answers[0] == nullptr || answers[1] == nullptr) return kFailed;  // nobody to answer: nothing is changed
    if (const int e = tuneCard(core, memory); e != 0) { tuneCard(before.core, before.memory, true); return kFailed + std::abs(e); }
    SetEvent(done);
    if (core <= 0 && memory <= 0) return 0;  // back to the factory setting: nothing to fear
    if (WaitForMultipleObjects(2, answers, FALSE, 22000) == WAIT_OBJECT_0) return 0;
    tuneCard(before.core, before.memory, true);
    return kNotKept;
}

juce::String TuneTrial::start(int core, int memory)
{
    close();
    done = CreateEventW(nullptr, TRUE, FALSE, kDone);
    keep = CreateEventW(nullptr, TRUE, FALSE, kKeep);
    back = CreateEventW(nullptr, TRUE, FALSE, kBack);
    for (auto* e : { done, keep, back }) if (e != nullptr) ResetEvent(e);
    const auto me = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getFullPathName();
    const auto words = "--overclock " + juce::String(core) + " " + juce::String(memory);
    const bool com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED));
    SHELLEXECUTEINFOW sei {};
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC;
    sei.lpVerb = L"runas";
    sei.lpFile = me.toWideCharPointer();
    sei.lpParameters = words.toWideCharPointer();
    sei.nShow = SW_HIDE;
    const bool started = ShellExecuteExW(&sei) && sei.hProcess != nullptr;
    if (com) CoUninitialize();
    if (!started) return vxlang::tx("Windows demande ton accord pour toucher à la carte. Sans lui, rien n'a changé.");
    process = sei.hProcess;
    HANDLE any[] { done, process };
    if (WaitForMultipleObjects(2, any, FALSE, 30000) == WAIT_OBJECT_0) return {};
    DWORD code = 0;
    GetExitCodeProcess(process, &code);
    const int e = code >= (DWORD) kFailed && code != STILL_ACTIVE ? (int) code - kFailed : 0;
    if (e == 104 || e == 3) return vxlang::tx("Cette carte est verrouillée par son fabricant : rien n'a changé.");
    if (e == kAmdError + 18)  // ADLX_RESET_NEEDED. Resetting it from here would also wipe the fans and the voltage its owner chose
        return vxlang::tx("AMD Software règle déjà ta carte tout seul. Mets son réglage sur « Personnalisé » ou « Par défaut » dans Performance, puis Réglage, et réessaie.");
    return (e >= kAmdError ? vxlang::tx("Le pilote AMD a refusé, rien n'a changé. Code ") : vxlang::tx("Le pilote NVIDIA a refusé, rien n'a changé. Code ")) + juce::String(e % kAmdError) + ".";
}

void TuneTrial::answer(bool yes)
{
    if (auto* e = yes ? keep : back) SetEvent(e);
    if (process != nullptr) WaitForSingleObject(process, 5000);
}

void TuneTrial::close()
{
    for (auto** h : { &process, &done, &keep, &back }) if (*h != nullptr) CloseHandle(std::exchange(*h, nullptr));
}
TuneTrial::~TuneTrial() { close(); }

// The build machine has no card to tune: the second VX Optic must say so, and nothing may stay behind
juce::String TuneTrial::selfTest()
{
    const auto card = cardTune();
    if (card.found) return "a real card here: not tried";
    TuneTrial t;
    const auto start = juce::Time::getMillisecondCounterHiRes();
    const auto said = t.start(60, 300);
    DWORD code = STILL_ACTIVE;
    if (t.process != nullptr) { WaitForSingleObject(t.process, 5000); GetExitCodeProcess(t.process, &code); }
    juce::String out;
    out << "no card to tune, the helper's code: " << (int) code << ", in " << (int) (juce::Time::getMillisecondCounterHiRes() - start) << " ms\n" << said << "\n";
    if (code != (DWORD) (kFailed + 3)) out << "FAILED\n";
    return out;
}
}
#else
namespace vv
{
// For testing only: a card that takes everything
static CardTune fake = []
{
    CardTune t;
    t.found = true;
    t.amd = juce::SystemStats::getEnvironmentVariable("VX_FAKE_CARD", {}) == "amd";
    t.coreMax = kCoreMost, t.memoryMax = t.amd ? 150 : kMemoryMost;
    t.coreNow = 1980, t.memoryNow = t.amd ? 2000 : 10501, t.heat = 61, t.load = 97;
    juce::String(t.amd ? "AMD Radeon RX 6700 XT" : "GeForce RTX 4070").copyToUTF8(t.name, sizeof(t.name));
    return t;
}();
CardTune cardTune()
{
    auto t = fake;
    t.coreNow += t.core + juce::Random::getSystemRandom().nextInt(15);
    t.memoryNow += t.memory;
    t.heat += t.core / 40;
    return t;
}
int tuneCard(int core, int memory, bool) { fake.core = core; fake.memory = memory; return 0; }
static CardTune fakeBefore;
juce::String TuneTrial::start(int core, int memory) { fakeBefore = fake; juce::Thread::sleep(700); tuneCard(core, memory); return {}; }
void TuneTrial::answer(bool yes) { if (!yes) fake = fakeBefore; }
void TuneTrial::close() {}
TuneTrial::~TuneTrial() {}
int TuneTrial::helper(const juce::String&) { return 0; }
juce::String TuneTrial::selfTest() { return "Windows only"; }
}
#endif
