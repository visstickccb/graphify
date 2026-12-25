#include "Checkup.h"
#include <juce_core/juce_core.h>

#if JUCE_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dxgi.h>
#include <winioctl.h>
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "advapi32.lib")

namespace vv
{
static juce::String registryText(HKEY key, const juce::String& path, const wchar_t* name)
{
    wchar_t text[256] {};
    DWORD size = sizeof(text);
    return RegGetValueW(key, path.toWideCharPointer(), name, RRF_RT_REG_SZ, nullptr, text, &size) == ERROR_SUCCESS ? juce::String(text) : juce::String();
}

PcFacts readPc()
{
    PcFacts p;
    // The cards, and the one the main screen is plugged in. Windows gives both the same names
    std::vector<std::pair<juce::String, juce::uint64>> cards;
    IDXGIFactory1* factory = nullptr;
    if (SUCCEEDED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), (void**) &factory)))
    {
        IDXGIAdapter1* one = nullptr;
        for (UINT i = 0; factory->EnumAdapters1(i, &one) == S_OK; ++i)
        {
            DXGI_ADAPTER_DESC1 d {};
            if (SUCCEEDED(one->GetDesc1(&d)) && (d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) == 0) cards.push_back({ juce::String(d.Description).trim(), (juce::uint64) d.DedicatedVideoMemory });
            one->Release();
        }
        factory->Release();
    }
    juce::String plugged, big;
    juce::uint64 most = 0, its = 0;
    DISPLAY_DEVICEW screen {};
    screen.cb = sizeof(screen);
    for (DWORD i = 0; EnumDisplayDevicesW(nullptr, i, &screen, 0); ++i)
        if ((screen.StateFlags & DISPLAY_DEVICE_PRIMARY_DEVICE) != 0) plugged = juce::String(screen.DeviceString).trim();
    for (auto& [name, memory] : cards)
    {
        if (memory >= most) { most = memory; big = name; }
        if (name == plugged) its = juce::jmax(its, memory);
    }
    const bool known = std::any_of(cards.begin(), cards.end(), [&](auto& c) { return c.first == plugged; });
    p.card = big.toStdString();
    p.otherCard = known && std::any_of(cards.begin(), cards.end(), [&](auto& c) { return c.first != big; }) && most >= ((juce::uint64) 2 << 30);
    p.wrongPort = p.otherCard && plugged != big && its * 2 < most;

    SYSTEM_POWER_STATUS power {};
    if (GetSystemPowerStatus(&power))
    {
        p.laptop = power.BatteryFlag != 255 && (power.BatteryFlag & 128) == 0;
        p.onBattery = p.laptop && power.ACLineStatus == 0;
    }

    if (const UINT size = GetSystemFirmwareTable('RSMB', 0, nullptr, 0); size > 8)
    {
        std::vector<uint8_t> all(size);
        if (GetSystemFirmwareTable('RSMB', 0, all.data(), size) == size) p.sticks = sticksOf({ all.begin() + 8, all.end() });  // 8: the version and the length
    }
    MEMORYSTATUSEX m {};
    m.dwLength = sizeof(m);
    if (GlobalMemoryStatusEx(&m)) { p.ramGb = juce::roundToInt((double) m.ullTotalPhys / 1073741824.0); p.ramUsed = (int) m.dwMemoryLoad; }

    wchar_t windows[MAX_PATH] {};
    GetWindowsDirectoryW(windows, MAX_PATH);
    const juce::String drive = juce::String(windows).substring(0, 2);
    ULARGE_INTEGER left {}, total {};
    if (GetDiskFreeSpaceExW((drive + "\\").toWideCharPointer(), &left, &total, nullptr)) { p.freeGb = (double) left.QuadPart / 1073741824.0; p.diskGb = (double) total.QuadPart / 1073741824.0; }
    const HANDLE disk = CreateFileW(("\\\\.\\" + drive).toWideCharPointer(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);  // 0: only asked about, never read
    if (disk != INVALID_HANDLE_VALUE)
    {
        STORAGE_PROPERTY_QUERY ask {};
        ask.PropertyId = StorageDeviceSeekPenaltyProperty;
        ask.QueryType = PropertyStandardQuery;
        DEVICE_SEEK_PENALTY_DESCRIPTOR seeks {};
        DWORD got = 0;
        if (DeviceIoControl(disk, IOCTL_STORAGE_QUERY_PROPERTY, &ask, sizeof(ask), &seeks, sizeof(seeks), &got, nullptr) && got >= sizeof(seeks)) p.hdd = seeks.IncursSeekPenalty ? 1 : 0;
        CloseHandle(disk);
    }

    for (int i = 0; i < 16 && p.driverDays < 0; ++i)
    {
        const juce::String path = "SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}\\" + juce::String(i).paddedLeft('0', 4);
        if (big.isEmpty() || registryText(HKEY_LOCAL_MACHINE, path, L"DriverDesc").trim() != big) continue;
        const auto date = juce::StringArray::fromTokens(registryText(HKEY_LOCAL_MACHINE, path, L"DriverDate"), "-", "");  // month-day-year
        if (date.size() == 3 && date[2].getIntValue() > 2006)
            p.driverDays = juce::jmax(0, (int) (juce::Time::getCurrentTime() - juce::Time(date[2].getIntValue(), date[0].getIntValue() - 1, date[1].getIntValue(), 12, 0)).inDays());
    }
    p.upDays = (int) (GetTickCount64() / 86400000);
    return p;
}
}
#else
namespace vv
{
// For testing only: VXOPTIC_FAKE_PC=bad, good, or a laptop
PcFacts readPc()
{
    const auto kind = juce::SystemStats::getEnvironmentVariable("VXOPTIC_FAKE_PC", "bad");
    PcFacts p;
    p.card = "NVIDIA GeForce RTX 4070";
    p.ramGb = 16;
    p.ramUsed = 61;
    p.freeGb = 240.0;
    p.diskGb = 931.0;
    p.hdd = 0;
    p.driverDays = 40;
    p.sticks = { { 8192, 3200, 3200, 4, true, false }, { 8192, 3200, 3200, 4, true, false } };
    if (kind == "laptop") { p.laptop = p.onBattery = true; p.sticks.pop_back(); p.sticks[0].desktop = false; p.ramGb = 8; }
    if (kind == "bad") { p.otherCard = p.wrongPort = true; p.sticks[0].runs = 2133; p.freeGb = 9.0; p.upDays = 12; p.driverDays = 420; p.ramUsed = 88; }
    if (kind == "good") p.otherCard = true;
    return p;
}
}
#endif
