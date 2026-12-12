#include "Display.h"

#if JUCE_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#include <magnification.h>
#include <tlhelp32.h>
#pragma comment(lib, "Magnification.lib")
#pragma comment(lib, "shell32.lib")
#endif

namespace vv
{
#if JUCE_WINDOWS
namespace
{
juce::String journal;  // what Windows answered for each screen at the last apply (ecrans.txt, for support)

bool gammaRamp(const juce::String& device, Display::Words& w, bool write)
{
    // The monitor's device name as the driver: a DC for that one monitor ("DISPLAY" as the driver reaches every monitor)
    HDC dc = CreateDCW(device.toWideCharPointer(), nullptr, nullptr, nullptr);
    const BOOL ok = dc != nullptr && (write ? SetDeviceGammaRamp(dc, w.data()) : GetDeviceGammaRamp(dc, w.data()));
    if (write) journal << device << (dc == nullptr ? " : ecran introuvable" : ok ? " : filtre pose" : " : refuse par Windows") << "\n";
    if (dc != nullptr) DeleteDC(dc);
    return ok != FALSE;
}

BOOL CALLBACK addMonitor(HMONITOR h, HDC, LPRECT, LPARAM list)
{
    MONITORINFOEXW info {};
    info.cbSize = sizeof(info);
    if (GetMonitorInfoW(h, &info))
        reinterpret_cast<std::vector<Monitor>*>(list)->push_back({ juce::String(info.szDevice), (int) (info.rcMonitor.right - info.rcMonitor.left),
                                                                   (int) (info.rcMonitor.bottom - info.rcMonitor.top), (info.dwFlags & MONITORINFOF_PRIMARY) != 0,
                                                                   (int) info.rcMonitor.left, (int) info.rcMonitor.top });
    return TRUE;
}

void colourEffect(const Matrix& m)
{
    MAGCOLOREFFECT e {};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) e.transform[i][j] = m[(size_t) (j * 3 + i)];  // Windows multiplies a row vector: [input][output]
    e.transform[3][3] = e.transform[4][4] = 1.0f;
    MagSetFullscreenColorEffect(&e);
}
}

void lowFootprint()
{
    SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS);
    // EcoQoS (Windows 10 1709+): Windows runs this process on efficient cores and low clocks, away from the game
    struct { ULONG version, controlMask, stateMask; } eco { 1, 1, 1 };  // PROCESS_POWER_THROTTLING_EXECUTION_SPEED
    using SetInfo = BOOL (WINAPI*)(HANDLE, int, LPVOID, DWORD);
    if (auto f = (SetInfo) (void*) GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "SetProcessInformation"))
        f(GetCurrentProcess(), 4 /* ProcessPowerThrottling */, &eco, sizeof(eco));
}

juce::StringArray runningPrograms()
{
    juce::StringArray out;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return out;
    PROCESSENTRY32W e {};
    e.dwSize = sizeof(e);
    for (BOOL ok = Process32FirstW(snap, &e); ok; ok = Process32NextW(snap, &e))
        out.addIfNotAlreadyThere(juce::String(e.szExeFile).toLowerCase());
    CloseHandle(snap);
    return out;
}

void trimMemory() { SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T) -1, (SIZE_T) -1); }
bool keyPressed(int vk) { return vk > 0 && vk < 256 && (GetAsyncKeyState(vk) & 0x8001) != 0; }
bool keyHeld(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

std::vector<Monitor> monitors()
{
    std::vector<Monitor> list;
    EnumDisplayMonitors(nullptr, nullptr, addMonitor, (LPARAM) &list);
    return list;
}

Display::Display(juce::File savedRamps) : saved(std::move(savedRamps))
{
    // Left by a crash: give each monitor its own ramp back
    juce::StringArray lines;
    lines.addLines(saved.loadFileAsString());
    for (auto& line : lines)
    {
        juce::MemoryBlock mb;
        Words w;
        if (mb.fromBase64Encoding(line.fromFirstOccurrenceOf("\t", false, false)) && mb.getSize() == sizeof(w))
        {
            std::memcpy(w.data(), mb.getData(), sizeof(w));
            gammaRamp(line.upToFirstOccurrenceOf("\t", false, false), w, true);
        }
    }
    saved.deleteFile();
}

bool Display::apply(const Values& v, const juce::StringArray& devices)
{
    journal = "Ecrans filtres : " + devices.joinIntoString(", ") + "\n";
    for (auto& m : monitors()) journal << "  " << m.device << (devices.contains(m.device) ? " : choisi" : " : non choisi") << "\n";
    for (auto it = base.begin(); it != base.end();)
    {
        if (devices.contains(it->first)) { ++it; continue; }
        gammaRamp(it->first, it->second, true);  // monitor taken off the list
        mine.erase(it->first);
        it = base.erase(it);
    }
    // The screens left out, as they are before we write: if one of them changes, the driver links the screens
    std::map<juce::String, Words> others;
    for (auto& m : monitors())
        if (!devices.contains(m.device) && gammaRamp(m.device, others[m.device], false)) {}
    const auto r = ramp(v);
    bool ok = true;
    for (auto& d : devices)
    {
        if (base.count(d) == 0)
        {
            Words w;
            if (!gammaRamp(d, w, false)) continue;  // unplugged since the list was made
            base[d] = w;
        }
        const Words& b = base[d];
        Words out;
        for (int c = 0; c < 3; ++c)
            for (int i = 0; i < 256; ++i)
            {
                const float p = r[(size_t) c][(size_t) i] * 255.0f;
                const int j = juce::jmin(254, (int) p);
                const float lo = b[(size_t) (c * 256 + j)], hi = b[(size_t) (c * 256 + j + 1)];
                out[(size_t) (c * 256 + i)] = (uint16_t) juce::roundToInt(lo + (hi - lo) * (p - (float) j));
            }
        if (gammaRamp(d, out, true)) mine[d] = out;
        else { ok = false; mine.erase(d); }
    }
    save();
    linkedScreens = false;
    for (auto& [d, before] : others)
    {
        Words now;
        if (!gammaRamp(d, now, false)) continue;
        for (size_t i = 0; i < now.size(); ++i)
            if (std::abs((int) now[i] - (int) before[i]) > 512) { linkedScreens = true; break; }
        if (linkedScreens) journal << d << " : modifie aussi (le pilote applique le filtre a tous ses ecrans)\n";
    }
    saved.getSiblingFile("ecrans.txt").replaceWithText(journal);

    // Windows' colour effect covers every monitor at once: with a screen left out, saturation and hue stay off
    const bool everyScreen = devices.size() >= (int) monitors().size();
    const auto m = everyScreen ? matrix(v) : matrix(defaults());
    if (isIdentity(m))
    {
        // Neutral colours: drop the effect entirely, so Windows stops running a colour pass over every frame
        if (mag) { colourEffect(m); MagUninitialize(); mag = false; }
    }
    else
    {
        if (!mag) mag = MagInitialize() != FALSE;
        if (mag) colourEffect(m);
    }
    on = true;
    return ok;
}

void Display::off()
{
    for (auto& [d, w] : base) gammaRamp(d, w, true);
    base.clear();
    mine.clear();
    saved.deleteFile();
    if (mag)
    {
        colourEffect(matrix(defaults()));
        MagUninitialize();
        mag = false;
    }
    on = false;
}

void Display::keep()
{
    for (auto& [d, w] : mine)
    {
        Words now;
        if (!gammaRamp(d, now, false)) continue;
        // Some drivers read back a slightly rounded ramp: only a real reset (a game, sleep, display change) counts
        for (size_t i = 0; i < now.size(); ++i)
            if (std::abs((int) now[i] - (int) w[i]) > 512) { gammaRamp(d, w, true); break; }
    }
}

void Display::save()
{
    juce::StringArray lines;
    for (auto& [d, w] : base) lines.add(d + "\t" + juce::MemoryBlock(w.data(), sizeof(w)).toBase64Encoding());
    saved.getParentDirectory().createDirectory();
    saved.replaceWithText(lines.joinIntoString("\n"));
}

bool unlockGammaRange()
{
    SHELLEXECUTEINFOW sei {};
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_NOCLOSEPROCESS;
    sei.lpVerb = L"runas";
    sei.lpFile = L"reg.exe";
    sei.lpParameters = L"add \"HKLM\\SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\ICM\" /v GdiIcmGammaRange /t REG_DWORD /d 256 /f";
    sei.nShow = SW_HIDE;
    if (!ShellExecuteExW(&sei) || sei.hProcess == nullptr) return false;  // refused at the admin prompt
    WaitForSingleObject(sei.hProcess, 10000);
    DWORD code = 1;
    GetExitCodeProcess(sei.hProcess, &code);
    CloseHandle(sei.hProcess);
    return code == 0;
}

#else
std::vector<Monitor> monitors()
{
    // shortcut: test screens for the picker on Linux builds (VXOPTIC_FAKE_SCREENS=1), none otherwise
    if (juce::SystemStats::getEnvironmentVariable("VXOPTIC_FAKE_SCREENS", {}).isEmpty()) return {};
    return { { "\\\\.\\DISPLAY1", 2560, 1440, true, 0, 0 }, { "\\\\.\\DISPLAY2", 1920, 1080, false, 2560, 200 } };
}
void lowFootprint() {}
void trimMemory() {}
bool keyPressed(int) { return false; }
bool keyHeld(int) { return false; }
// shortcut: on Linux builds the "running" programs come from VXOPTIC_FAKE_RUNNING (comma list), for testing only
juce::StringArray runningPrograms() { return juce::StringArray::fromTokens(juce::SystemStats::getEnvironmentVariable("VXOPTIC_FAKE_RUNNING", {}), ",", ""); }
Display::Display(juce::File savedRamps) : saved(std::move(savedRamps)) {}
bool Display::apply(const Values&, const juce::StringArray&) { on = true; return true; }
void Display::off() { on = false; }
void Display::keep() {}
void Display::save() {}
bool unlockGammaRange() { return false; }
#endif
}
