#include "FpsMeter.h"
#include "Display.h"
#if JUCE_WINDOWS
#include "ScreenCopy.h"
#include <thread>

namespace vv
{
static std::vector<Shown> watch(const juce::String& device, double seconds, const std::atomic<bool>& stop)
{
    ScreenCopy s;
    if (s.find(device).isNotEmpty()) return {};
    s.hurry();
    LARGE_INTEGER perSecond;
    QueryPerformanceFrequency(&perSecond);
    std::vector<Shown> all;
    std::vector<RECT> parts;
    const auto end = juce::Time::getMillisecondCounterHiRes() + seconds * 1000.0;
    while (!stop && juce::Time::getMillisecondCounterHiRes() < end)
    {
        if (s.copy == nullptr)  // at the start (Vision auto's own copy is being given back), or the game changed the screen mode
        {
            all.push_back({ 0, 0, 0 });
            if (!s.duplicate()) { Sleep(100); continue; }
        }
        DXGI_OUTDUPL_FRAME_INFO info {};
        ComPtr<IDXGIResource> r;
        const auto hr = s.copy->AcquireNextFrame(100, &info, &r);
        if (hr == DXGI_ERROR_WAIT_TIMEOUT) continue;
        if (FAILED(hr)) { s.copy.Reset(); continue; }
        if (const auto t = info.LastPresentTime.QuadPart; t != 0)  // 0: the pointer alone moved
        {
            double area = 1e9;  // not said: taken for the whole screen
            parts.resize(info.TotalMetadataBufferSize / sizeof(RECT) + 1);
            UINT bytes = 0;
            if (info.TotalMetadataBufferSize > 0 && SUCCEEDED(s.copy->GetFrameDirtyRects((UINT) (parts.size() * sizeof(RECT)), parts.data(), &bytes)))
            {
                area = 0;
                for (size_t i = 0; i < bytes / sizeof(RECT); ++i) area += (double) (parts[i].right - parts[i].left) * (parts[i].bottom - parts[i].top);
            }
            all.push_back({ (double) t * 1000.0 / (double) perSecond.QuadPart, area, juce::jmax(1u, (unsigned) info.AccumulatedFrames) });
        }
        s.copy->ReleaseFrame();
    }
    return all;
}

std::vector<double> pictureWaits(const juce::String& device, double seconds, const std::atomic<bool>& stop) { return waitsOf(watch(device, seconds, stop)); }

juce::String fpsSelfTest()
{
    WNDCLASSW c {};
    c.lpfnWndProc = DefWindowProcW;
    c.hInstance = GetModuleHandleW(nullptr);
    c.lpszClassName = L"VXFpsTest";
    RegisterClassW(&c);
    HWND h = CreateWindowExW(WS_EX_TOPMOST | WS_EX_NOACTIVATE, c.lpszClassName, L"", WS_POPUP | WS_VISIBLE, 40, 40, 400, 300, nullptr, nullptr, c.hInstance, nullptr);
    MONITORINFOEXW mi {};
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(MonitorFromWindow(h, MONITOR_DEFAULTTOPRIMARY), &mi);
    std::vector<Shown> seen;
    std::atomic<bool> stop { false };
    std::thread meter([&] { seen = watch(juce::String(mi.szDevice), 8.0, stop); });
    timeBeginPeriod(1);
    const auto start = juce::Time::getMillisecondCounterHiRes();
    double next = start, last = 0;
    std::vector<double> drawn;  // what really happened: a build machine is late too
    for (int i = 0; next < start + 9000.0; ++i)
    {
        MSG m;
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
        HDC dc = GetDC(h);
        const RECT all { 0, 0, 400, 300 };
        HBRUSH brush = CreateSolidBrush(RGB(i * 37 % 256, i * 91 % 256, 120));
        FillRect(dc, &all, brush);
        DeleteObject(brush);
        ReleaseDC(h, dc);
        GdiFlush();
        const auto t = juce::Time::getMillisecondCounterHiRes();
        if (last > 0) drawn.push_back(t - last);
        last = t;
        next += i == 100 ? 400.0 : 1000.0 / 30.0;
        while (juce::Time::getMillisecondCounterHiRes() < next) Sleep(1);
    }
    timeEndPeriod(1);
    meter.join();
    DestroyWindow(h);
    const int hz = juce::jmax(30, currentMode(juce::String(mi.szDevice)).hz);
    auto waits = waitsOf(seen);
    const auto f = fpsOf(waits, hz), real = fpsOf(drawn, hz);
    juce::String report;
    for (auto& [name, v, all] : { std::tuple { "drawn", real, &drawn }, std::tuple { "counted", f, &waits } })
    {
        report << name << ": " << v.mean << " a second, slowest 1 % " << v.low << ", longest wait " << v.freeze << " ms, around it";
        const auto worst = std::max_element(all->begin(), all->end()) - all->begin();
        for (auto i = juce::jmax<std::ptrdiff_t>(0, worst - 3); i < juce::jmin<std::ptrdiff_t>((std::ptrdiff_t) all->size(), worst + 4); ++i) report << " " << juce::roundToInt((*all)[(size_t) i]);
        report << "\n";
    }
    int little = 0;  // "small" is a macro of Windows
    for (auto& s : seen) little += s.pictures > 0 && s.area < 400 * 300 / 4;
    report << "changes seen: " << (int) seen.size() << ", of which " << little << " far smaller than the window\n";
    if (std::abs(f.mean - real.mean) > 2 || std::abs(f.freeze - real.freeze) > 3000 / hz || std::abs(f.low - real.low) > 2) report << "FAILED, on a screen of " << hz << " Hz\n";
    return report;
}
}
#else
namespace vv
{
// For testing only: a game that runs badly, then better at each call
std::vector<double> pictureWaits(const juce::String&, double, const std::atomic<bool>& stop)
{
    static std::atomic<int> call { 0 };
    const int n = call++;
    juce::Random r(n + 5);
    std::vector<double> out;
    double t = 0;
    while (t < 20000.0)
    {
        const double usual = (n == 0 ? 15.6 : 11.4) + 2.0 * std::sin(t / 2300.0) + (n == 0 ? 1.8 : 0.6) * std::sin(t / 700.0);
        out.push_back(usual * (0.85 + 0.3 * r.nextDouble()) + (r.nextInt(n == 0 ? 70 : 240) == 0 ? 22.0 + 40.0 * r.nextDouble() : 0.0));
        t += out.back();
    }
    for (int i = 0; i < 20 && !stop; ++i) juce::Thread::sleep(100);
    return out;
}
juce::String fpsSelfTest() { return "Windows only"; }
}
#endif
