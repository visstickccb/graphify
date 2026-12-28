#include "Mouse.h"
#include <chrono>
#include <memory>
#include <mutex>
#include <set>
#include <thread>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <setupapi.h>
extern "C" {
#include <hidsdi.h>
}
#else
#include "tests/fake_mice.h"
#endif

namespace vv
{
namespace
{
struct Plugged { std::unique_ptr<Mouse> mouse; std::string name; };
struct Found { std::vector<Plugged> mice; bool any = false; std::string other; };  // any: Windows has a mouse at all; other: the name of one we cannot talk to

#ifdef _WIN32
using Handle = std::shared_ptr<void>;
Handle opened(const std::wstring& path, DWORD access, DWORD flags = 0)
{
    const HANDLE h = CreateFileW(path.c_str(), access, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, flags, nullptr);
    return h == INVALID_HANDLE_VALUE ? nullptr : Handle(h, [](HANDLE x) { CloseHandle(x); });
}

// Each part Windows cuts a device into
struct Part { std::wstring path; int vendor, product; HIDP_CAPS caps; std::string name; };
std::vector<Part> allParts()
{
    std::vector<Part> out;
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
        const auto h = opened(detail->DevicePath, 0);
        HIDD_ATTRIBUTES who { sizeof(who), 0, 0, 0 };
        PHIDP_PREPARSED_DATA parsed = nullptr;
        if (h == nullptr || !HidD_GetAttributes(h.get(), &who) || !HidD_GetPreparsedData(h.get(), &parsed)) continue;
        Part p { detail->DevicePath, who.VendorID, who.ProductID, {}, {} };
        const bool ok = HidP_GetCaps(parsed, &p.caps) == HIDP_STATUS_SUCCESS;
        HidD_FreePreparsedData(parsed);
        if (!ok) continue;
        wchar_t wide[127] {};
        char name[400] {};
        if (HidD_GetProductString(h.get(), wide, sizeof(wide) - sizeof(wchar_t))) WideCharToMultiByte(CP_UTF8, 0, wide, -1, name, sizeof(name) - 1, nullptr, nullptr);
        p.name = name;
        out.push_back(std::move(p));
    }
    SetupDiDestroyDeviceInfoList(all);
    return out;
}

MouseSaid talkRazer(HANDLE h, const MouseAsk& a, uint8_t number, MouseBytes& back)
{
    auto last = MouseSaid::notOurs;
    const auto b = mouseBytes(a, number);
    for (int round = 0; round < 3; ++round)
    {
        BYTE r[91] {};
        std::copy(b.begin(), b.end(), r + 1);
        if (!HidD_SetFeature(h, r, 91)) return MouseSaid::refused;
        for (int look = 0; look < 6; ++look)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(look == 0 ? 32 : 12));  // the radio takes that long
            BYTE in[91] {};
            if (!HidD_GetFeature(h, in, 91)) return MouseSaid::refused;
            std::copy(in + 1, in + 91, back.begin());
            last = mouseSaid(a, back);
            if (last != MouseSaid::busy && last != MouseSaid::notOurs) return last;
        }
    }
    return last;
}

// The two parts a Logitech device talks through: ours go by the long one, answers come by it, and the receiver's own by the short one
struct LogiPort
{
    struct Side
    {
        Handle file, event { CreateEventW(nullptr, TRUE, FALSE, nullptr), [](HANDLE x) { if (x != nullptr) CloseHandle(x); } };
        OVERLAPPED over {};
        BYTE in[64] {};
        DWORD size = 0;
        bool waiting = false;
        bool listen()
        {
            if (waiting || file == nullptr || event == nullptr) return waiting;
            over = {};
            over.hEvent = event.get();
            ResetEvent(event.get());
            return waiting = ReadFile(file.get(), in, size, nullptr, &over) || GetLastError() == ERROR_IO_PENDING;
        }
        ~Side() { DWORD n; if (waiting) { CancelIoEx(file.get(), &over); GetOverlappedResult(file.get(), &over, &n, TRUE); } }
    } sides[2];

    MouseSaid talk(const LogiBytes& a, LogiBytes& back)
    {
        for (auto& s : sides) s.listen();
        auto b = a;
        if (!write(b) && !HidD_SetOutputReport(sides[0].file.get(), b.data(), (ULONG) b.size())) return MouseSaid::refused;
        const auto end = GetTickCount64() + 400;
        for (auto now = GetTickCount64(); now < end; now = GetTickCount64())
        {
            HANDLE events[2];
            Side* whose[2];
            DWORD n = 0;
            for (auto& s : sides) if (s.listen()) { events[n] = s.event.get(); whose[n++] = &s; }
            if (n == 0) return MouseSaid::refused;
            const DWORD who = WaitForMultipleObjects(n, events, FALSE, (DWORD) (end - now));
            if (who >= WAIT_OBJECT_0 + n) break;
            auto& s = *whose[who - WAIT_OBJECT_0];
            DWORD got = 0;
            s.waiting = false;
            if (!GetOverlappedResult(s.file.get(), &s.over, &got, FALSE)) return MouseSaid::refused;  // unplugged
            back = {};
            std::copy_n(s.in, std::min<size_t>(got, back.size()), back.begin());
            if (const auto said = logiSaid(a, back); said != MouseSaid::notOurs) return said;
        }
        return MouseSaid::notOurs;
    }

private:
    bool write(const LogiBytes& b)
    {
        const Handle event(CreateEventW(nullptr, TRUE, FALSE, nullptr), [](HANDLE x) { if (x != nullptr) CloseHandle(x); });
        if (event == nullptr) return false;
        OVERLAPPED o {};
        o.hEvent = event.get();
        DWORD n = 0;
        const HANDLE f = sides[0].file.get();
        if (!WriteFile(f, b.data(), (DWORD) b.size(), nullptr, &o))
        {
            if (GetLastError() != ERROR_IO_PENDING) return false;
            if (WaitForSingleObject(event.get(), 300) != WAIT_OBJECT_0) CancelIoEx(f, &o);
        }
        return GetOverlappedResult(f, &o, &n, TRUE) != 0;
    }
};

Found findMice()
{
    Found out;
    const auto parts = allParts();
    const auto isMouse = [](const Part& p) { return p.caps.UsagePage == 1 && p.caps.Usage == 2; };
    std::set<int> razers;
    for (auto& p : parts) if (isMouse(p))
    {
        out.any = true;
        if (p.vendor == 0x1532) razers.insert(p.product);
        if (out.other.empty()) out.other = p.name;
    }
    for (auto& p : parts)
    {
        if (p.vendor != 0x1532 || p.caps.FeatureReportByteLength != 91 || razers.count(p.product) == 0) continue;  // a mouse, not a keyboard or a headset
        if (const auto h = opened(p.path, 0))
            out.mice.push_back({ std::make_unique<Razer>(p.product, [h](const MouseAsk& a, uint8_t n, MouseBytes& b) { return talkRazer(h.get(), a, n, b); }), p.name });
    }
    // "...&mi_02&col02#8&2f0a&0&0001#{...}": the same device without its "&col" and its last number
    const auto device = [](std::wstring s)
    {
        std::transform(s.begin(), s.end(), s.begin(), [](wchar_t c) { return c >= L'A' && c <= L'Z' ? (wchar_t) (c + 32) : c; });
        const auto col = s.find(L"&col"), hash = s.find(L'#', col == std::wstring::npos ? 0 : col), end = s.find(L'#', hash == std::wstring::npos ? hash : hash + 1);
        if (col == std::wstring::npos || end == std::wstring::npos) return s;
        const auto id = s.substr(hash, end - hash);
        return s.substr(0, col) + id.substr(0, id.rfind(L'&'));
    };
    for (auto& p : parts)
    {
        if (p.vendor != 0x046d || p.caps.UsagePage < 0xff00 || p.caps.OutputReportByteLength != 20 || p.caps.InputReportByteLength != 20) continue;
        const auto port = std::make_shared<LogiPort>();
        port->sides[0].file = opened(p.path, GENERIC_READ | GENERIC_WRITE, FILE_FLAG_OVERLAPPED);
        port->sides[0].size = 20;
        if (port->sides[0].file == nullptr) continue;
        for (auto& q : parts)
            if (q.vendor == p.vendor && q.caps.UsagePage == p.caps.UsagePage && q.caps.InputReportByteLength == 7 && device(q.path) == device(p.path))
            {
                port->sides[1].file = opened(q.path, GENERIC_READ | GENERIC_WRITE, FILE_FLAG_OVERLAPPED);
                port->sides[1].size = 7;
                break;
            }
        out.mice.push_back({ std::make_unique<Logi>(p.product, [port](const LogiBytes& a, LogiBytes& b) { return port->talk(a, b); }), p.name });
    }
    return out;
}
#else
// shortcut: on Linux builds, a make-believe mouse (VXOPTIC_FAKE_MOUSE=1, asleep, low, cable, fast, logi, logi2 or other), for testing only
Found findMice()
{
    const char* env = std::getenv("VXOPTIC_FAKE_MOUSE");
    const std::string kind = env != nullptr ? env : "";
    Found out;
    out.any = !kind.empty();
    if (kind == "other") out.other = "HyperX Pulsefire Haste";
    else if (out.any) out.mice.push_back({ fakeMouse(kind), kind == "cable" ? "Razer DeathAdder Essential" : kind == "fast" ? "Razer DeathAdder V3" : "Razer DeathAdder V3 Pro" });
    return out;
}
#endif

std::mutex oneAtATime;

// The first mouse that answers, among cables, receivers and the parts Windows cuts them into. shortcut: with two mice, only that one is set, add a choice if players ask
Mouse* awake(Found& found, MouseNow& now)
{
    now.state = found.any ? MouseNow::other : MouseNow::none;
    now.name = found.other;
    for (auto& p : found.mice)
    {
        const auto state = p.mouse->meet();
        if (state <= now.state || state == MouseNow::other) continue;  // a headset is no mouse, and "other" is said above
        now.state = state;
        now.name = p.name;
        if (state == MouseNow::here) return p.mouse.get();
    }
    return nullptr;
}

int withMouse(const std::function<int(Mouse&)>& what)
{
    const std::lock_guard<std::mutex> alone(oneAtATime);
    auto found = findMice();
    MouseNow now;
    auto* m = awake(found, now);
    return m != nullptr ? what(*m) : 0;
}
}

MouseNow readMouse()
{
    const std::lock_guard<std::mutex> alone(oneAtATime);
    auto found = findMice();
    MouseNow now;
    if (auto* m = awake(found, now))
    {
        const auto windows = now.name;
        m->tell(now);
        if (now.name.empty()) now.name = windows;
    }
    return now;
}

int setMouseDpi(int dpi) { return withMouse([dpi](Mouse& m) { return m.putDpi(dpi); }); }
bool setMouseHz(int hz) { return withMouse([hz](Mouse& m) { return (int) m.putHz(hz); }) != 0; }
bool leadMouse(bool ours) { return withMouse([ours](Mouse& m) { return (int) m.lead(ours); }) != 0; }
}
