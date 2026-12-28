#include "Display.h"
#include "GameTune.h"

#if !JUCE_WINDOWS
#include <juce_gui_basics/juce_gui_basics.h>
#endif

#if JUCE_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <malloc.h>
#include <shellapi.h>
#include <magnification.h>
#include <tlhelp32.h>
#include <powrprof.h>
#pragma comment(lib, "powrprof.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "Magnification.lib")
#pragma comment(lib, "shell32.lib")
#endif

namespace vv
{
juce::String gameKey(const juce::String& exe) { return juce::String::fromUTF8(programOf(exe.toLowerCase().toStdString()).c_str()); }

juce::StringArray runningGames()
{
    auto all = runningPrograms();
    for (auto& p : all) p = gameKey(p);
    return all;
}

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

void lowFootprint(bool on)
{
    SetPriorityClass(GetCurrentProcess(), on ? BELOW_NORMAL_PRIORITY_CLASS : NORMAL_PRIORITY_CLASS);
    // EcoQoS (Windows 10 1709+): Windows runs this process on efficient cores and low clocks, away from the game
    struct { ULONG version, controlMask, stateMask; } eco { 1, on ? 1u : 0u, on ? 1u : 0u };  // PROCESS_POWER_THROTTLING_EXECUTION_SPEED, or as Windows sees fit
    using SetInfo = BOOL (WINAPI*)(HANDLE, int, LPVOID, DWORD);
    if (auto f = (SetInfo) (void*) GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "SetProcessInformation"))
        f(GetCurrentProcess(), 4 /* ProcessPowerThrottling */, &eco, sizeof(eco));
}

// Windows only lets the screen be copied (VX Live, clips, FPS test) by a program on the card that drives it: the small one, which also leaves the
// big one to the game. A card the player chose in Windows' settings stays
void useScreenCard()
{
    const wchar_t* const list = L"Software\\Microsoft\\DirectX\\UserGpuPreferences";
    const auto me = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getFullPathName();
    wchar_t now[256] {};
    DWORD size = sizeof(now);
    if (RegGetValueW(HKEY_CURRENT_USER, list, me.toWideCharPointer(), RRF_RT_REG_SZ, nullptr, now, &size) == ERROR_SUCCESS && wcsstr(now, L"GpuPreference=") != nullptr) return;
    const auto next = juce::String(now) + "GpuPreference=1;";
    RegSetKeyValueW(HKEY_CURRENT_USER, list, me.toWideCharPointer(), REG_SZ, next.toWideCharPointer(), (DWORD) ((size_t) (next.length() + 1) * sizeof(wchar_t)));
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

void trimMemory()
{
    _heapmin();  // what was freed goes back to Windows
    SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T) -1, (SIZE_T) -1);
}

juce::StringArray windowsGames()
{
    juce::StringArray out;
    HKEY list = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"System\\GameConfigStore\\Children", 0, KEY_READ, &list) != ERROR_SUCCESS) return out;
    wchar_t name[256], path[1024];
    for (DWORD i = 0, n = 256; RegEnumKeyExW(list, i, name, &n, nullptr, nullptr, nullptr, nullptr) == ERROR_SUCCESS; ++i, n = 256)
        if (DWORD size = sizeof(path); RegGetValueW(list, name, L"MatchedExeFullPath", RRF_RT_REG_SZ, nullptr, path, &size) == ERROR_SUCCESS) out.addIfNotAlreadyThere(juce::String(path), true);
    RegCloseKey(list);
    return out;
}

juce::Image programIcon(const juce::String& path)
{
    wchar_t file[MAX_PATH] {};  // that function reads this many
    if (path.length() >= MAX_PATH) return {};
    path.copyToUTF16(file, sizeof(file));
    HICON icon = nullptr;
    if (PrivateExtractIconsW(file, 0, 64, 64, &icon, nullptr, 1, 0) != 1 || icon == nullptr) return {};
    ICONINFO info {};
    const bool ok = GetIconInfo(icon, &info) != 0;
    DestroyIcon(icon);
    if (!ok) return {};
    juce::Image out;
    if (BITMAP b {}; info.hbmColor != nullptr && GetObjectW(info.hbmColor, sizeof(b), &b) != 0)
    {
        BITMAPINFO bi {};
        bi.bmiHeader = { sizeof(BITMAPINFOHEADER), b.bmWidth, -b.bmHeight, 1, 32, BI_RGB, 0, 0, 0, 0, 0 };
        std::vector<juce::uint32> px((size_t) b.bmWidth * (size_t) b.bmHeight), mask(px.size());
        HDC dc = GetDC(nullptr);
        GetDIBits(dc, info.hbmColor, 0, (UINT) b.bmHeight, px.data(), &bi, DIB_RGB_COLORS);
        GetDIBits(dc, info.hbmMask, 0, (UINT) b.bmHeight, mask.data(), &bi, DIB_RGB_COLORS);
        ReleaseDC(nullptr, dc);
        const bool old = std::none_of(px.begin(), px.end(), [](auto p) { return p >> 24 != 0; });  // an icon without transparency of its own: its mask says it, white = nothing there
        out = juce::Image(juce::Image::ARGB, b.bmWidth, b.bmHeight, true, juce::SoftwareImageType());
        juce::Image::BitmapData to(out, juce::Image::BitmapData::writeOnly);
        for (size_t i = 0; i < px.size(); ++i)
            to.setPixelColour((int) i % b.bmWidth, (int) i / b.bmWidth, juce::Colour(old ? (px[i] & 0xffffffu) | ((mask[i] & 0xffffffu) != 0 ? 0u : 0xff000000u) : px[i]));
    }
    DeleteObject(info.hbmColor);
    DeleteObject(info.hbmMask);
    return out;
}

static bool exclusive()  // a game owns the screen (for ecrans.txt)
{
    QUERY_USER_NOTIFICATION_STATE st {};
    return SUCCEEDED(SHQueryUserNotificationState(&st)) && st == QUNS_RUNNING_D3D_FULL_SCREEN;
}

juce::String fullScreenGame()
{
    HWND fg = GetForegroundWindow();
    RECT r {};
    MONITORINFO mi {};
    mi.cbSize = sizeof(mi);
    wchar_t cls[32] {};
    if (fg == nullptr || !GetWindowRect(fg, &r) || !GetMonitorInfoW(MonitorFromWindow(fg, MONITOR_DEFAULTTONEAREST), &mi)) return {};
    GetClassNameW(fg, cls, 32);
    if (wcscmp(cls, L"Progman") == 0 || wcscmp(cls, L"WorkerW") == 0) return {};  // the desktop itself
    const auto& s = mi.rcMonitor;
    if (r.left > s.left || r.top > s.top || r.right < s.right || r.bottom < s.bottom) return {};
    return juce::String(cls) + " " + juce::String::toHexString((juce::int64) (intptr_t) fg) + " " + juce::String((int) (s.right - s.left)) + "x"
         + juce::String((int) (s.bottom - s.top)) + (exclusive() ? " exclusif" : "");
}

// Name of the program in front, without opening it (an anti-cheat watches who opens its game)
juce::String frontProgram()
{
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return {};
    PROCESSENTRY32W e {};
    e.dwSize = sizeof(e);
    juce::String name;
    for (BOOL ok = Process32FirstW(snap, &e); ok && name.isEmpty(); ok = Process32NextW(snap, &e))
        if (e.th32ProcessID == pid) name = e.szExeFile;
    CloseHandle(snap);
    return name;
}

// A picture copied anywhere (Win+Shift+S, "copy image" in a browser): Windows gives it as a bitmap whatever it was
juce::Image copiedPicture()
{
    juce::Image out;
    if (!IsClipboardFormatAvailable(CF_BITMAP) || !OpenClipboard(nullptr)) return out;
    BITMAP b {};
    if (auto h = (HBITMAP) GetClipboardData(CF_BITMAP); h != nullptr && GetObjectW(h, sizeof(b), &b) != 0 && b.bmWidth > 0 && b.bmHeight > 0 && (juce::int64) b.bmWidth * b.bmHeight <= 64000000)
    {
        BITMAPINFO info {};
        info.bmiHeader = { sizeof(BITMAPINFOHEADER), b.bmWidth, -b.bmHeight, 1, 32, BI_RGB, 0, 0, 0, 0, 0 };
        std::vector<juce::uint32> px((size_t) b.bmWidth * (size_t) b.bmHeight);
        HDC dc = GetDC(nullptr);
        if (GetDIBits(dc, h, 0, (UINT) b.bmHeight, px.data(), &info, DIB_RGB_COLORS) == b.bmHeight)
        {
            out = juce::Image(juce::Image::RGB, b.bmWidth, b.bmHeight, false, juce::SoftwareImageType());
            juce::Image::BitmapData to(out, juce::Image::BitmapData::writeOnly);
            for (int y = 0; y < b.bmHeight; ++y)
                for (int x = 0; x < b.bmWidth; ++x)
                {
                    const auto p = px[(size_t) y * (size_t) b.bmWidth + (size_t) x];
                    ((juce::PixelRGB*) to.getPixelPointer(x, y))->setARGB(255, (juce::uint8) (p >> 16), (juce::uint8) (p >> 8), (juce::uint8) p);
                }
        }
        ReleaseDC(nullptr, dc);
    }
    CloseClipboard();
    return out;
}

juce::String frontScreen()
{
    MONITORINFOEXW mi {};
    mi.cbSize = sizeof(mi);
    return GetMonitorInfoW(MonitorFromWindow(GetForegroundWindow(), MONITOR_DEFAULTTOPRIMARY), &mi) ? juce::String(mi.szDevice) : juce::String();
}

bool keyPressed(int vk) { return vk > 0 && vk < 256 && (GetAsyncKeyState(vk) & 0x8001) != 0; }
bool keyHeld(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

std::vector<Monitor> monitors()
{
    std::vector<Monitor> list;
    EnumDisplayMonitors(nullptr, nullptr, addMonitor, (LPARAM) &list);
    return list;
}

std::map<juce::String, juce::String> monitorNames()
{
    std::map<juce::String, juce::String> out;
    UINT32 np = 0, nm = 0;
    if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &np, &nm) != ERROR_SUCCESS) return out;
    std::vector<DISPLAYCONFIG_PATH_INFO> paths(np);
    std::vector<DISPLAYCONFIG_MODE_INFO> infos(nm);
    if (QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &np, paths.data(), &nm, infos.data(), nullptr) != ERROR_SUCCESS) return out;
    for (UINT32 i = 0; i < np; ++i)
    {
        DISPLAYCONFIG_SOURCE_DEVICE_NAME src {};
        src.header = { DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME, sizeof(src), paths[i].sourceInfo.adapterId, paths[i].sourceInfo.id };
        DISPLAYCONFIG_TARGET_DEVICE_NAME dst {};
        dst.header = { DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME, sizeof(dst), paths[i].targetInfo.adapterId, paths[i].targetInfo.id };
        if (DisplayConfigGetDeviceInfo(&src.header) != ERROR_SUCCESS || DisplayConfigGetDeviceInfo(&dst.header) != ERROR_SUCCESS) continue;
        if (const juce::String n(dst.monitorFriendlyDeviceName); n.isNotEmpty()) out[juce::String(src.viewGdiDeviceName)] = n;
    }
    return out;
}

static DEVMODEW devMode(const juce::String& device, DWORD index)
{
    DEVMODEW d {};
    d.dmSize = sizeof(d);
    if (!EnumDisplaySettingsExW(device.toWideCharPointer(), index, &d, 0)) d.dmPelsWidth = 0;
    return d;
}
static Mode toMode(const DEVMODEW& d) { return { (int) d.dmPelsWidth, (int) d.dmPelsHeight, (int) d.dmDisplayFrequency }; }

std::vector<Mode> modes(const juce::String& device)
{
    std::vector<Mode> out;
    for (DWORD i = 0;; ++i)
    {
        const auto d = devMode(device, i);
        if (d.dmPelsWidth == 0) return out;
        if (d.dmBitsPerPel == 32 && (d.dmDisplayFlags & DM_INTERLACED) == 0) out.push_back(toMode(d));
    }
}
Mode currentMode(const juce::String& device) { return toMode(devMode(device, ENUM_CURRENT_SETTINGS)); }
Mode normalMode(const juce::String& device) { return toMode(devMode(device, ENUM_REGISTRY_SETTINGS)); }

bool setMode(const juce::String& device, const Mode& m)
{
    auto d = devMode(device, ENUM_CURRENT_SETTINGS);
    if (d.dmPelsWidth == 0) return false;
    d.dmPelsWidth = (DWORD) m.w;
    d.dmPelsHeight = (DWORD) m.h;
    d.dmDisplayFrequency = (DWORD) m.hz;
    d.dmDisplayFixedOutput = DMDFO_STRETCH;
    const auto* name = device.toWideCharPointer();
    // Some drivers refuse to be told how to scale: the same size without asking, and their own panel decides
    for (DWORD stretch : { (DWORD) DM_DISPLAYFIXEDOUTPUT, (DWORD) 0 })
    {
        d.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT | DM_DISPLAYFREQUENCY | stretch;
        if (ChangeDisplaySettingsExW(name, &d, nullptr, CDS_TEST, nullptr) == DISP_CHANGE_SUCCESSFUL
            && ChangeDisplaySettingsExW(name, &d, nullptr, 0, nullptr) == DISP_CHANGE_SUCCESSFUL) return true;
    }
    return false;
}

bool restoreMode(const juce::String& device)
{
    return ChangeDisplaySettingsExW(device.toWideCharPointer(), nullptr, nullptr, 0, nullptr) == DISP_CHANGE_SUCCESSFUL;
}

bool saveMode(const juce::String& device)
{
    auto d = devMode(device, ENUM_CURRENT_SETTINGS);
    d.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT | DM_DISPLAYFREQUENCY;
    return d.dmPelsWidth != 0 && ChangeDisplaySettingsExW(device.toWideCharPointer(), &d, nullptr, CDS_UPDATEREGISTRY, nullptr) == DISP_CHANGE_SUCCESSFUL;
}

// The active path (screen and card output) of a monitor; false when it is not in use
static bool activePath(const juce::String& device, std::vector<DISPLAYCONFIG_PATH_INFO>& paths, std::vector<DISPLAYCONFIG_MODE_INFO>& infos, size_t& at)
{
    UINT32 np = 0, nm = 0;
    if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &np, &nm) != ERROR_SUCCESS) return false;
    paths.resize(np);
    infos.resize(nm);
    if (QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &np, paths.data(), &nm, infos.data(), nullptr) != ERROR_SUCCESS) return false;
    paths.resize(np);
    infos.resize(nm);
    for (at = 0; at < paths.size(); ++at)
    {
        DISPLAYCONFIG_SOURCE_DEVICE_NAME src {};
        src.header = { DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME, sizeof(src), paths[at].sourceInfo.adapterId, paths[at].sourceInfo.id };
        if (DisplayConfigGetDeviceInfo(&src.header) == ERROR_SUCCESS && juce::String(src.viewGdiDeviceName) == device) return true;
    }
    return false;
}

juce::StringArray hdrOn(const juce::StringArray& devices)
{
    juce::StringArray on;
    std::vector<DISPLAYCONFIG_PATH_INFO> paths;
    std::vector<DISPLAYCONFIG_MODE_INFO> infos;
    size_t i = 0;
    for (auto& d : devices)
    {
        if (!activePath(d, paths, infos, i)) continue;
        DISPLAYCONFIG_GET_ADVANCED_COLOR_INFO c {};
        c.header = { DISPLAYCONFIG_DEVICE_INFO_GET_ADVANCED_COLOR_INFO, sizeof(c), paths[i].targetInfo.adapterId, paths[i].targetInfo.id };
        if (DisplayConfigGetDeviceInfo(&c.header) == ERROR_SUCCESS && c.advancedColorEnabled) on.add(d);
    }
    return on;
}

void setHdr(const juce::StringArray& devices, bool on)
{
    std::vector<DISPLAYCONFIG_PATH_INFO> paths;
    std::vector<DISPLAYCONFIG_MODE_INFO> infos;
    size_t i = 0;
    for (auto& d : devices)
    {
        if (!activePath(d, paths, infos, i)) continue;
        DISPLAYCONFIG_SET_ADVANCED_COLOR_STATE s {};
        s.header = { DISPLAYCONFIG_DEVICE_INFO_SET_ADVANCED_COLOR_STATE, sizeof(s), paths[i].targetInfo.adapterId, paths[i].targetInfo.id };
        s.enableAdvancedColor = on ? 1 : 0;
        DisplayConfigSetDeviceInfo(&s.header);
    }
}

bool setScaling(const juce::String& device, int want)
{
    if (currentMode(device) == normalMode(device)) return true;
    std::vector<DISPLAYCONFIG_PATH_INFO> paths;
    std::vector<DISPLAYCONFIG_MODE_INFO> infos;
    size_t i = 0;
    auto now = [&] { return activePath(device, paths, infos, i) ? (int) paths[i].targetInfo.scaling : 0; };
    // As asked, then letting Windows choose the signal sent to the screen again, then with the card (AMD) allowed to scale at all.
    // Not saved in Windows, like the size itself
    for (int attempt = 0; attempt < 3; ++attempt)
    {
        const int is = now();
        if (is == want) return true;
        if (is == 0) return false;
        if (attempt == 2)
        {
            bool on = true;
            if (amdScaling(on, true) != Panel::set) return false;
        }
        paths[i].targetInfo.scaling = (DISPLAYCONFIG_SCALING) want;
        if (attempt > 0) paths[i].targetInfo.modeInfoIdx = DISPLAYCONFIG_PATH_MODE_IDX_INVALID;
        SetDisplayConfig((UINT32) paths.size(), paths.data(), (UINT32) infos.size(), infos.data(),
                         SDC_APPLY | SDC_USE_SUPPLIED_DISPLAY_CONFIG | (attempt > 0 ? SDC_ALLOW_CHANGES : 0));
    }
    return now() == want;
}

namespace
{
struct RegValue { const wchar_t *path, *name; DWORD on, off, missing; };  // missing: how Windows behaves without the value
const RegValue gameMode[] { { L"Software\\Microsoft\\GameBar", L"AutoGameModeEnabled", 1, 0, 1 }, { L"Software\\Microsoft\\GameBar", L"AllowAutoGameMode", 1, 0, 1 } };
const RegValue noCapture[] { { L"System\\GameConfigStore", L"GameDVR_Enabled", 0, 1, 1 }, { L"Software\\Microsoft\\Windows\\CurrentVersion\\GameDVR", L"AppCaptureEnabled", 0, 1, 1 } };
const RegValue opaque[] { { L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"EnableTransparency", 0, 1, 1 } };
std::vector<RegValue> regValues(int i)
{
    if (i == 0) return { std::begin(gameMode), std::end(gameMode) };
    if (i == 1) return { std::begin(noCapture), std::end(noCapture) };
    return { std::begin(opaque), std::end(opaque) };
}

bool readReg(const RegValue& r, DWORD& v)
{
    DWORD size = sizeof(v);
    return RegGetValueW(HKEY_CURRENT_USER, r.path, r.name, RRF_RT_REG_DWORD, nullptr, &v, &size) == ERROR_SUCCESS;
}
bool writeReg(const RegValue& r, DWORD v) { return RegSetKeyValueW(HKEY_CURRENT_USER, r.path, r.name, REG_DWORD, &v, sizeof(v)) == ERROR_SUCCESS; }

juce::String powerPlan()
{
    GUID* g = nullptr;
    wchar_t t[64] {};
    if (PowerGetActiveScheme(nullptr, &g) != ERROR_SUCCESS || g == nullptr) return {};
    StringFromGUID2(*g, t, 64);
    LocalFree(g);
    return juce::String(t);
}
bool setPowerPlan(const juce::String& id)
{
    GUID g {};
    return SUCCEEDED(CLSIDFromString(id.toWideCharPointer(), &g)) && PowerSetActiveScheme(nullptr, &g) == ERROR_SUCCESS;
}
const char *highPlan = "{8C5E7FDA-E8BF-4A96-9A85-A6E23A8C635C}", *balancedPlan = "{381B4222-F694-41F0-9685-FF5BB260DF2E}";
}

// Windows that slide when they are minimised. Not SPI_SETCLIENTAREAANIMATION: every app would lose its animations, this one too
static bool windowsSlide()
{
    ANIMATIONINFO a { sizeof(a), 0 };
    return SystemParametersInfoW(SPI_GETANIMATION, sizeof(a), &a, 0) && a.iMinAnimate != 0;
}

bool windowsOption(int i)
{
    if (i == 2) return powerPlan().equalsIgnoreCase(highPlan);
    if (i == 3) { int m[3] {}; return SystemParametersInfoW(SPI_GETMOUSE, 0, m, 0) && m[2] == 0; }
    if (i == 4 && windowsSlide()) return false;
    for (auto& r : regValues(i))
    {
        DWORD v = 0;
        if ((readReg(r, v) ? v : r.missing) != r.on) return false;
    }
    return true;
}

bool setWindowsOption(int i, bool on, juce::String& before)
{
    if (i == 2)
    {
        if (on) before = powerPlan();
        return setPowerPlan(on ? highPlan : before.isNotEmpty() && !before.equalsIgnoreCase(highPlan) ? before : juce::String(balancedPlan));
    }
    if (i == 3)
    {
        int m[3] { 6, 10, 1 };  // Windows' default
        if (on)
        {
            if (!SystemParametersInfoW(SPI_GETMOUSE, 0, m, 0)) return false;
            before = juce::String(m[0]) + "," + juce::String(m[1]) + "," + juce::String(m[2]);
            m[0] = m[1] = m[2] = 0;
        }
        else if (const auto old = juce::StringArray::fromTokens(before, ",", ""); old.size() == 3 && old[2] != "0")
            for (int k = 0; k < 3; ++k) m[k] = old[k].getIntValue();
        return SystemParametersInfoW(SPI_SETMOUSE, 0, m, SPIF_UPDATEINIFILE | SPIF_SENDCHANGE) != 0;
    }
    juce::StringArray was;
    const auto old = juce::StringArray::fromTokens(before, ",", "");
    const auto values = regValues(i);
    int k = 0;
    bool ok = true;
    for (auto& r : values)
    {
        DWORD v = 0;
        was.add(juce::String((int) (readReg(r, v) ? v : r.missing)));
        ok = writeReg(r, on ? r.on : k < old.size() ? (DWORD) old[k].getIntValue() : r.off) && ok;
        ++k;
    }
    if (i == 4)
    {
        was.add(windowsSlide() ? "1" : "0");
        ANIMATIONINFO a { sizeof(a), on ? 0 : k < old.size() ? old[k].getIntValue() : 1 };
        ok = SystemParametersInfoW(SPI_SETANIMATION, sizeof(a), &a, SPIF_UPDATEINIFILE | SPIF_SENDCHANGE) != 0 && ok;
        SendNotifyMessageW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM) L"ImmersiveColorSet");  // the taskbar redraws itself at once
    }
    if (on) before = was.joinIntoString(",");
    else if (before.isNotEmpty() && windowsOption(i)) before = {}, ok = setWindowsOption(i, false, before) && ok;  // it was already so before: off means off
    return ok;
}

bool pipeThere(const juce::String& name) { return WaitNamedPipeW(("\\\\.\\pipe\\" + name).toWideCharPointer(), 50) != 0; }
int processId() { return (int) GetCurrentProcessId(); }

void calmBackground(bool heavyOnes, const juce::StringArray& more)
{
    static std::vector<HANDLE> calmed;  // kept open: a number could belong to another program by then
    for (auto h : calmed) { SetPriorityClass(h, NORMAL_PRIORITY_CLASS); CloseHandle(h); }
    calmed.clear();
    if (!heavyOnes && more.isEmpty()) return;
    static const juce::StringArray heavy { "chrome.exe", "msedge.exe", "firefox.exe", "opera.exe", "brave.exe", "vivaldi.exe", "steamwebhelper.exe", "epicgameslauncher.exe", "epicwebhelper.exe",
                                           "eadesktop.exe", "upc.exe", "battle.net.exe", "onedrive.exe" };
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return;
    PROCESSENTRY32W e {};
    e.dwSize = sizeof(e);
    for (BOOL ok = Process32FirstW(snap, &e); ok; ok = Process32NextW(snap, &e))
    {
        if (const juce::String name(e.szExeFile); !(heavyOnes && heavy.contains(name, true)) && !more.contains(name, true)) continue;
        HANDLE h = OpenProcess(PROCESS_SET_INFORMATION | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, e.th32ProcessID);
        if (h == nullptr) continue;
        // One that chose its own priority keeps it
        if (GetPriorityClass(h) == NORMAL_PRIORITY_CLASS && SetPriorityClass(h, BELOW_NORMAL_PRIORITY_CLASS)) calmed.push_back(h);
        else CloseHandle(h);
    }
    CloseHandle(snap);
}

void pcLoad(int& cpu, int& ram)
{
    static ULONGLONG idleBefore = 0, allBefore = 0;
    FILETIME i, k, u;
    GetSystemTimes(&i, &k, &u);
    auto n = [](const FILETIME& f) { return ((ULONGLONG) f.dwHighDateTime << 32) | f.dwLowDateTime; };
    const auto idle = n(i), all = n(k) + n(u);  // the kernel time includes the idle time
    cpu = all > allBefore ? (int) (100 - (idle - idleBefore) * 100 / (all - allBefore)) : 0;
    idleBefore = idle;
    allBefore = all;
    MEMORYSTATUSEX m {};
    m.dwLength = sizeof(m);
    GlobalMemoryStatusEx(&m);
    ram = (int) m.dwMemoryLoad;
}

juce::StringArray graphicsCards()
{
    juce::StringArray out;
    DISPLAY_DEVICEW d {};
    d.cb = sizeof(d);
    for (DWORD i = 0; EnumDisplayDevicesW(nullptr, i, &d, 0); ++i)
        if ((d.StateFlags & DISPLAY_DEVICE_ATTACHED_TO_DESKTOP) != 0) out.addIfNotAlreadyThere(juce::String(d.DeviceString));
    return out;
}

Display::Display(juce::File savedRamps) : saved(std::move(savedRamps))
{
    // Left by a crash: give each monitor its own ramp back
    juce::StringArray lines;
    lines.addLines(saved.loadFileAsString());
    for (auto& line : lines)
    {
        if (line.startsWith("sat\t"))
        {
            float s = line.fromLastOccurrenceOf("\t", false, false).getFloatValue();
            driverSaturation(line.fromFirstOccurrenceOf("\t", false, false).upToFirstOccurrenceOf("\t", false, false), s, true);
            continue;
        }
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

// The strongest version of this curve Windows accepts, in fifths: 5 as asked, less when it is too far from neutral, 0 nothing
int Display::put(const juce::String& d, const Values& v)
{
    const auto r = ramp(v);
    const Words& b = base[d];
    Words out, w;
    for (int c = 0; c < 3; ++c)
        for (int i = 0; i < 256; ++i)
        {
            const float p = r[(size_t) c][(size_t) i] * 255.0f;
            const int j = juce::jmin(254, (int) p);
            const float lo = b[(size_t) (c * 256 + j)], hi = b[(size_t) (c * 256 + j + 1)];
            out[(size_t) (c * 256 + i)] = (uint16_t) juce::roundToInt(lo + (hi - lo) * (p - (float) j));
        }
    for (int k = 5; k > 0; --k)
    {
        for (size_t i = 0; i < w.size(); ++i) w[i] = (uint16_t) ((int) b[i] + ((int) out[i] - (int) b[i]) * k / 5);
        if (gammaRamp(d, w, true)) { mine[d] = w; return k; }
    }
    return 0;
}

static bool differ(const Display::Words& a, const Display::Words& b, int by)
{
    for (size_t i = 0; i < a.size(); ++i)
        if (std::abs((int) a[i] - (int) b[i]) > by) return true;
    return false;
}

bool Display::tone(const juce::String& d, const Values& v)
{
    if (mine.count(d) == 0) return true;
    const auto before = journal;
    const bool whole = put(d, v) == 5;
    journal = before;
    for (auto& [o, w] : mine)
        if (Words now; !oneLight && o != d && differ(w, mine[d], 4096) && gammaRamp(o, now, false) && differ(now, w, 2048) && !differ(now, mine[d], 2048)) oneLight = true;
    return whole;
}

bool Display::apply(const std::map<juce::String, Values>& wanted)
{
    juce::StringArray devices;
    for (auto& [d, v] : wanted) devices.add(d);
    journal = "Ecrans filtres : " + devices.joinIntoString(", ") + "\n";
    for (auto& m : monitors()) journal << "  " << m.device << (devices.contains(m.device) ? " : choisi" : " : non choisi") << "\n";
    bool newBase = false;
    for (auto it = base.begin(); it != base.end();)
    {
        if (devices.contains(it->first)) { ++it; continue; }
        gammaRamp(it->first, it->second, true);  // monitor taken off the list
        mine.erase(it->first);
        it = base.erase(it);
        newBase = true;
    }
    // The screens left out, as they are before we write: if one of them changes, the driver links the screens
    std::map<juce::String, Words> others;
    for (auto& m : monitors())
        if (!devices.contains(m.device) && gammaRamp(m.device, others[m.device], false)) {}
    bool ok = true;
    for (auto& [d, v] : wanted)
    {
        if (base.count(d) == 0)
        {
            Words w;
            if (!gammaRamp(d, w, false)) continue;  // unplugged since the list was made
            base[d] = w;
            newBase = true;
        }
        const int k = put(d, v);
        if (k < 5) ok = false;
        if (k == 0) mine.erase(d);
        else if (k < 5) journal << d << " : adouci a " << k * 20 << " %\n";
    }
    if (newBase) save();
    linkedScreens = false;
    for (auto& [d, before] : others)
    {
        Words now;
        if (!gammaRamp(d, now, false)) continue;
        if (differ(now, before, 512)) linkedScreens = true;
        if (linkedScreens) journal << d << " : modifie aussi (le pilote applique le filtre a tous ses ecrans)\n";
    }
    values = wanted.empty() ? defaults() : wanted.begin()->second;
    screens = devices;
    colours();
    // A slider being dragged comes here many times a second: only write what changed
    if (journal != std::exchange(written, journal)) saved.getSiblingFile("ecrans.txt").replaceWithText(journal);
    on = true;
    return ok;
}

void Display::colours()
{
    // The driver's saturation first: it shows in every full screen game and costs nothing, while Windows' colour effect may not
    // reach a game and recolours every frame. Windows does what the driver can't: hue, more than twice the colour, or all of it
    // without an NVIDIA/AMD setting. It covers every monitor at once, so never with a screen left out.
    everyScreen = screens.size() >= (int) monitors().size();
    const float s = saturationFactor(values);
    const bool coloured = std::abs(s - 1.0f) > 0.001f;
    bool driver = coloured && !screens.isEmpty();
    rest = 1.0f;
    by = {};
    if (driver)
    {
        for (auto& d : screens)
        {
            float was = 1.0f;
            if (driverBase.count(d) != 0 || driverSaturation(d, was, false) == nullptr) continue;
            driverBase[d] = was;
            save();  // before the change, so a crash can be undone
        }
        for (auto& d : screens)
        {
            const float full = driverBase.count(d) ? driverBase[d] * s : s;
            float want = juce::jlimit(0.0f, 2.0f, full);
            juce::String note;
            const bool known = driverBase.count(d) != 0;  // never write without knowing what to put back
            const auto* name = driverSaturation(d, want, known, &note);
            if (!known) name = nullptr;
            journal << d << (name != nullptr ? " : saturation par le pilote" : " : pas de saturation par le pilote") << note << "\n";
            driver = driver && name != nullptr;
            if (name != nullptr) by = name;
            rest = juce::jmax(rest, full / 2.0f);
        }
    }
    for (auto it = driverBase.begin(); it != driverBase.end();)
    {
        if (coloured && (driver || !everyScreen) && screens.contains(it->first)) { ++it; continue; }
        driverSaturation(it->first, it->second, true);
        it = driverBase.erase(it);
        save();
    }
    if (!driver) { by = coloured && everyScreen ? "Windows" : ""; rest = 1.0f; }
    auto left = values;
    if (driver) { left[saturation] = (rest - 1.0f) * 100.0f; left[vibrance] = 0.0f; }
    const auto m = everyScreen ? times(helpBlind(blind), matrix(left)) : matrix(defaults());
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
    there = mag ? left : defaults();
}

void Display::off()
{
    for (auto& [d, w] : base) gammaRamp(d, w, true);
    for (auto& [d, s] : driverBase) driverSaturation(d, s, true);
    base.clear();
    mine.clear();
    driverBase.clear();
    there = defaults();
    saved.deleteFile();
    if (mag)
    {
        colourEffect(matrix(defaults()));
        MagUninitialize();
        mag = false;
    }
    on = false;
}

void Display::keep(bool force)
{
    if (force)
    {
        const auto game = fullScreenGame();
        const bool news = game != std::exchange(lastGame, game);  // the repeats during a game write nothing to the disk
        const auto before = journal;
        if (journal.length() > 8000) journal = journal.getLastCharacters(4000);
        journal << juce::Time::getCurrentTime().toString(false, true) << " " << (game.isEmpty() ? juce::String("retour au bureau") : "plein ecran : " + game) << "\n";
        for (auto& [d, w] : mine)
        {
            w[128] ^= 1;  // invisible, but not the same ramp: a driver may skip one it thinks is already there
            gammaRamp(d, w, true);
        }
        colours();
        if (news) saved.getSiblingFile("ecrans.txt").replaceWithText(journal);
        else journal = before;
        return;
    }
    for (auto& [d, w] : mine)
    {
        Words now;
        if (!gammaRamp(d, now, false)) continue;
        // Some drivers read back a slightly rounded ramp: only a real reset (a game, sleep, display change) counts
        if (differ(now, w, 512)) gammaRamp(d, w, true);
    }
}

void Display::save()
{
    juce::StringArray lines;
    for (auto& [d, s] : driverBase) lines.add("sat\t" + d + "\t" + juce::String(s, 4));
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
std::map<juce::String, juce::String> monitorNames() { return { { "\\\\.\\DISPLAY1", "LG ULTRAGEAR" }, { "\\\\.\\DISPLAY2", "AOC 24G2" } }; }
static std::map<juce::String, Mode> fakeModes;
std::vector<Mode> modes(const juce::String& d)
{
    std::vector<Mode> out;
    for (auto& m : monitors())
        if (m.device == d)
            for (auto [w, h] : { std::pair<int, int> { 2560, 1440 }, { 1920, 1440 }, { 1920, 1200 }, { 1920, 1080 }, { 1728, 1080 }, { 1680, 1050 }, { 1600, 1200 }, { 1600, 900 },
                                 { 1440, 1080 }, { 1440, 900 }, { 1366, 768 }, { 1280, 1024 }, { 1280, 960 }, { 1280, 800 }, { 1280, 768 }, { 1280, 720 }, { 1024, 768 }, { 800, 600 }, { 640, 480 } })
                if (w <= m.width && h <= m.height) { out.push_back({ w, h, 60 }); out.push_back({ w, h, 144 }); }
    return out;
}
Mode normalMode(const juce::String& d)
{
    for (auto& m : monitors()) if (m.device == d) return { m.width, m.height, m.primary ? 144 : 60 };
    return {};
}
Mode currentMode(const juce::String& d) { return fakeModes.count(d) ? fakeModes[d] : normalMode(d); }
bool setMode(const juce::String& d, const Mode& m) { fakeModes[d] = m; return true; }
bool restoreMode(const juce::String& d) { fakeModes.erase(d); return true; }
bool saveMode(const juce::String&) { return true; }
static bool fakeOptions[5] { true, false, false, false, false };
bool windowsOption(int i) { return fakeOptions[i]; }
bool setWindowsOption(int i, bool on, juce::String&) { fakeOptions[i] = on; return true; }
void calmBackground(bool, const juce::StringArray&) {}
bool pipeThere(const juce::String& name) { return juce::File("/tmp/" + name + "_in").exists(); }
int processId() { return 1; }
void pcLoad(int& cpu, int& ram) { cpu = 23; ram = 61; }
bool setScaling(const juce::String&, int) { return true; }
juce::StringArray graphicsCards() { return { "NVIDIA GeForce RTX 4070" }; }
static std::map<uint32_t, uint32_t> fakePanel;
std::vector<DriverValue> nvidiaRead(const std::vector<uint32_t>& ids)
{
    std::vector<DriverValue> out;
    for (auto id : ids) out.push_back(fakePanel.count(id) == 0 ? DriverValue { Panel::notSet, 0 } : DriverValue { Panel::set, fakePanel[id] });
    return out;
}
bool nvidiaWrite(uint32_t id, const uint32_t* v) { if (v != nullptr) fakePanel[id] = *v; else fakePanel.erase(id); return true; }
Panel amdScaling(bool&, bool) { return Panel::missing; }
void lowFootprint(bool) {}
void useScreenCard() {}
void trimMemory() {}
// The function keys, while our window has the keyboard
bool keyHeld(int vk) { return vk >= 0x70 && vk < 0x7c && juce::KeyPress::isKeyCurrentlyDown(juce::KeyPress::F1Key + vk - 0x70); }
bool keyPressed(int vk) { return keyHeld(vk); }
// shortcut: on Linux builds the "running" programs come from VXOPTIC_FAKE_RUNNING (comma list), for testing only
juce::StringArray runningPrograms()  // a list, or the file that holds it: a game can then start and stop
{
    const auto said = juce::SystemStats::getEnvironmentVariable("VXOPTIC_FAKE_RUNNING", {});
    return juce::StringArray::fromTokens(said.startsWith("/") ? juce::File(said).loadFileAsString().trim() : said, ",", "");
}
// The same for VXOPTIC_FAKE_GAMES (paths between ";"), each with its icon beside it: "game.exe.png"
juce::StringArray windowsGames() { return juce::StringArray::fromTokens(juce::SystemStats::getEnvironmentVariable("VXOPTIC_FAKE_GAMES", {}), ";", ""); }
juce::Image programIcon(const juce::String& path) { return juce::ImageFileFormat::loadFrom(juce::File(path + ".png")); }
Display::Display(juce::File savedRamps) : saved(std::move(savedRamps)) {}
bool Display::apply(const std::map<juce::String, Values>& w)
{
    const float s = w.empty() ? 1.0f : saturationFactor(w.begin()->second);
    on = true;
    by = s != 1.0f ? "NVIDIA" : "";
    rest = juce::jmax(1.0f, s / 2.0f);
    everyScreen = w.size() >= monitors().size();
    return true;
}
bool Display::tone(const juce::String&, const Values&) { return true; }
int Display::put(const juce::String&, const Values&) { return 5; }
juce::String frontScreen() { return "\\\\.\\DISPLAY1"; }
void Display::off() { on = false; }
void Display::keep(bool) {}
void Display::save() {}
void Display::colours() {}
// shortcut: a make-believe game in front (VXOPTIC_FAKE_GAME="UnityWndClass RustClient.exe") and copied picture (VXOPTIC_FAKE_CLIP=file), for testing only
static juce::StringArray fakeGame()
{
    const auto v = juce::SystemStats::getEnvironmentVariable("VXOPTIC_FAKE_GAME", {});  // or the path of a file that says it, to start and stop the game
    return juce::StringArray::fromTokens(v.startsWithChar('/') ? juce::File(v).loadFileAsString().trim() : v, " ", "");
}
juce::String fullScreenGame() { return fakeGame().isEmpty() ? juce::String() : fakeGame()[0] + " 1 2560x1440"; }
juce::String frontProgram() { return fakeGame().size() > 1 ? fakeGame().joinIntoString(" ", 1) : juce::String(); }
juce::Image copiedPicture()
{
    const auto f = juce::SystemStats::getEnvironmentVariable("VXOPTIC_FAKE_CLIP", {});
    return f.isEmpty() ? juce::Image() : juce::ImageFileFormat::loadFrom(juce::File(f)).convertedToFormat(juce::Image::RGB);
}
// shortcut: a make-believe HDR (VXOPTIC_FAKE_HDR=1, or =stuck when Windows refuses to turn it off), for testing only
static const auto fakeHdr = juce::SystemStats::getEnvironmentVariable("VXOPTIC_FAKE_HDR", {});
static bool hdrNow = fakeHdr.isNotEmpty();
juce::StringArray hdrOn(const juce::StringArray& devices) { return hdrNow ? devices : juce::StringArray(); }
void setHdr(const juce::StringArray& devices, bool on)
{
    if (devices.isEmpty()) return;
    std::cerr << "hdr " << (on ? "on" : "off") << std::endl;
    if (fakeHdr != "stuck") hdrNow = on;
}
const char* driverSaturation(const juce::String&, float&, bool, juce::String*) { return nullptr; }
bool unlockGammaRange() { return false; }
#endif
}
