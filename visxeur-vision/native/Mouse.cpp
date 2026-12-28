#include "Mouse.h"
#include <chrono>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <setupapi.h>
extern "C" {
#include <hidsdi.h>
}
#else
#include <cstdlib>
#endif

namespace vv
{
namespace
{
struct Device
{
    std::function<bool(const MouseBytes&)> send;
    std::function<bool(MouseBytes&)> receive;
};
struct Found { std::vector<Device> mice; bool other = false; };

#ifdef _WIN32
Found findMice()
{
    Found out;
    GUID hid;
    HidD_GetHidGuid(&hid);
    const HDEVINFO all = SetupDiGetClassDevsW(&hid, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    if (all == INVALID_HANDLE_VALUE) return out;
    SP_DEVICE_INTERFACE_DATA one { sizeof(one), {}, 0, 0 };
    for (DWORD i = 0; SetupDiEnumDeviceInterfaces(all, nullptr, &hid, i, &one); ++i)
    {
        DWORD size = 0;
        SetupDiGetDeviceInterfaceDetailW(all, &one, nullptr, 0, &size, nullptr);
        if (size < sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W)) continue;
        std::vector<BYTE> room(size);
        auto* detail = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(room.data());
        detail->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
        if (!SetupDiGetDeviceInterfaceDetailW(all, &one, detail, size, nullptr, nullptr)) continue;
        // No read or write access: Windows keeps the mouse for itself, and lets its settings through
        const std::shared_ptr<void> open(CreateFileW(detail->DevicePath, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr),
                                         [](HANDLE h) { if (h != INVALID_HANDLE_VALUE) CloseHandle(h); });
        HIDD_ATTRIBUTES who { sizeof(who), 0, 0, 0 };
        if (open.get() == INVALID_HANDLE_VALUE || !HidD_GetAttributes(open.get(), &who) || who.VendorID != 0x1532) continue;
        if (!mouseKnown(who.ProductID)) { out.other = true; continue; }
        PHIDP_PREPARSED_DATA parsed = nullptr;
        HIDP_CAPS caps {};
        if (!HidD_GetPreparsedData(open.get(), &parsed)) continue;
        const bool ok = HidP_GetCaps(parsed, &caps) == HIDP_STATUS_SUCCESS && caps.FeatureReportByteLength == 91;
        HidD_FreePreparsedData(parsed);
        if (!ok) continue;
        out.mice.push_back({ [open](const MouseBytes& b) { BYTE r[91] {}; std::copy(b.begin(), b.end(), r + 1); return HidD_SetFeature(open.get(), r, 91) != 0; },
                             [open](MouseBytes& b) { BYTE r[91] {}; if (!HidD_GetFeature(open.get(), r, 91)) return false; std::copy(r + 1, r + 91, b.begin()); return true; } });
    }
    SetupDiDestroyDeviceInfoList(all);
    return out;
}
#else
// shortcut: on Linux builds, a make-believe mouse that speaks the same bytes (VXOPTIC_FAKE_MOUSE=1, asleep, low or other), for testing only
Found findMice()
{
    static MouseBytes answer {};
    static int dpi = 1600;
    static uint8_t rate = 1;
    const char* env = std::getenv("VXOPTIC_FAKE_MOUSE");
    const std::string kind = env != nullptr ? env : "";
    if (kind.empty()) return {};
    if (kind == "other") return { {}, true };
    return { { { [kind](const MouseBytes& b)
    {
        answer = b;
        answer[0] = kind == "asleep" ? 4 : b[88] == mouseSum(b) ? 2 : 3;
        if (b[6] == 4 && b[7] == 0x05) dpi = dpiIn(b);
        if (b[6] == 4) { answer[9] = answer[11] = (uint8_t) (dpi >> 8); answer[10] = answer[12] = (uint8_t) dpi; }
        if (b[6] == 0 && b[7] == 0x05) rate = b[8];
        if (b[6] == 0) answer[8] = rate;
        if (b[6] == 7) answer[9] = b[7] == 0x80 ? (kind == "low" ? 25 : 186) : 0;
        answer[88] = mouseSum(answer);
        return true;
    }, [](MouseBytes& b) { b = answer; return true; } } }, false };
}
#endif

std::mutex oneAtATime;

MouseSaid ask(const Device& d, const MouseAsk& a, MouseBytes& back)
{
    auto last = MouseSaid::notOurs;
    for (int round = 0; round < 3; ++round)
    {
        if (!d.send(mouseBytes(a))) return MouseSaid::refused;
        for (int look = 0; look < 4; ++look)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(look == 0 ? 32 : 12));  // the radio takes that long
            if (!d.receive(back)) return MouseSaid::refused;
            last = mouseSaid(a, back);
            if (last == MouseSaid::done || last == MouseSaid::refused || last == MouseSaid::asleep) return last;
        }
    }
    return last;
}

// The mouse that answers, among its cable, its receiver and the parts Windows cuts them into
bool awake(const Found& found, Device& out, MouseBytes& dpi)
{
    for (auto& d : found.mice)
        if (ask(d, askDpi(), dpi) == MouseSaid::done && dpiIn(dpi) >= kDpiLow) { out = d; return true; }
    return false;
}
}

MouseNow readMouse()
{
    const std::lock_guard<std::mutex> alone(oneAtATime);
    const auto found = findMice();
    MouseNow now;
    if (found.mice.empty()) { now.state = found.other ? MouseNow::other : MouseNow::none; return now; }
    Device d;
    MouseBytes b;
    now.state = MouseNow::asleep;
    if (!awake(found, d, b)) return now;
    now.state = MouseNow::here;
    now.dpi = dpiIn(b);
    if (ask(d, askHz(), b) == MouseSaid::done) now.hz = hzIn(b);
    if (ask(d, askBattery(), b) == MouseSaid::done) now.battery = batteryIn(b);
    if (ask(d, askCharging(), b) == MouseSaid::done) now.charging = b[9] == 1;
    return now;
}

bool setMouseDpi(int dpi)
{
    const std::lock_guard<std::mutex> alone(oneAtATime);
    Device d;
    MouseBytes b;
    const int wanted = dpiFrom(dpi);
    if (!awake(findMice(), d, b)) return false;
    if (dpiIn(b) == wanted) return true;
    return ask(d, giveDpi(wanted), b) == MouseSaid::done && ask(d, askDpi(), b) == MouseSaid::done && dpiIn(b) == wanted;
}

bool setMouseHz(int hz)
{
    const std::lock_guard<std::mutex> alone(oneAtATime);
    Device d;
    MouseBytes b;
    if (!awake(findMice(), d, b)) return false;
    return ask(d, giveHz(hz), b) == MouseSaid::done && ask(d, askHz(), b) == MouseSaid::done && hzIn(b) == hz;
}
}
