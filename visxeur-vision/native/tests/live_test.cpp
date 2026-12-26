// Build machine: stands in for TikTok LIVE Studio. A full screen "game" in two colours, "VX Live" behind it, filmed in the three ways programs film a window:
// its pictures must be the game's with the filter in them. Run: live_test.exe VXOptic.exe
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <unknwn.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.Capture.h>
#include <winrt/Windows.Graphics.DirectX.h>
#include <winrt/Windows.Graphics.DirectX.Direct3D11.h>
#include <d3d11_4.h>
#include <windows.graphics.capture.interop.h>
#include <windows.graphics.directx.direct3d11.interop.h>
#include <magnification.h>
#include <chrono>
#include <cstdio>
#include <functional>
#include "LiveOrder.h"

namespace wg = winrt::Windows::Graphics;
struct Shot { int w = 0, h = 0; std::vector<uint32_t> p; uint32_t at(float x, float y) const { return p.empty() ? 0 : p[(size_t) ((int) (y * (float) h) * w + (int) (x * (float) w))] & 0xffffff; } };

static COLORREF left_ = RGB(60, 110, 40), right_ = RGB(150, 120, 90);
static LRESULT CALLBACK game(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m != WM_ERASEBKGND) return DefWindowProcW(h, m, w, l);
    RECT r {};
    GetClientRect(h, &r);
    for (int i = 0; i < 2; ++i)
    {
        RECT half { i * r.right / 2, 0, (i + 1) * r.right / 2, r.bottom };
        const HBRUSH b = CreateSolidBrush(i == 0 ? left_ : right_);
        FillRect((HDC) w, &half, b);
        DeleteObject(b);
    }
    return 1;
}
static void redraw(HWND h) { RedrawWindow(h, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW); }
static void pump(int ms)
{
    for (const auto end = GetTickCount64() + (ULONGLONG) ms; GetTickCount64() < end; Sleep(5))
    {
        MSG m;
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
    }
}

// 0: Windows.Graphics.Capture, today's way; 1: PrintWindow; 2: BitBlt, the oldest
static int came = 0;  // pictures the last capture was given
static Shot filmed(HWND h, int way, int ms = 1500, const std::function<void(int)>& play = {})
{
    Shot s;
    if (way > 0)
    {
        RECT r {};
        GetClientRect(h, &r);
        s.w = r.right;
        s.h = r.bottom;
        s.p.resize((size_t) (s.w * s.h));
        BITMAPINFO bi {};
        bi.bmiHeader = { sizeof(BITMAPINFOHEADER), s.w, -s.h, 1, 32, BI_RGB };
        void* bits = nullptr;
        const HDC from = GetDC(h), to = CreateCompatibleDC(from);
        const HBITMAP bmp = CreateDIBSection(from, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        const auto old = SelectObject(to, bmp);
        if (way == 1) PrintWindow(h, to, 2 /* PW_RENDERFULLCONTENT */);
        else BitBlt(to, 0, 0, s.w, s.h, from, 0, 0, SRCCOPY);
        GdiFlush();
        memcpy(s.p.data(), bits, s.p.size() * 4);
        SelectObject(to, old);
        DeleteObject(bmp);
        DeleteDC(to);
        ReleaseDC(h, from);
        return s;
    }
    winrt::com_ptr<ID3D11Device> device;
    winrt::com_ptr<ID3D11DeviceContext> context;
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, device.put(), nullptr, context.put())))
        winrt::check_hresult(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, device.put(), nullptr, context.put()));
    winrt::com_ptr<::IInspectable> made;
    winrt::check_hresult(CreateDirect3D11DeviceFromDXGIDevice(device.as<IDXGIDevice>().get(), made.put()));
    const auto card = made.as<wg::DirectX::Direct3D11::IDirect3DDevice>();
    wg::Capture::GraphicsCaptureItem item { nullptr };
    winrt::check_hresult(winrt::get_activation_factory<wg::Capture::GraphicsCaptureItem, IGraphicsCaptureItemInterop>()->CreateForWindow(h, winrt::guid_of<wg::Capture::GraphicsCaptureItem>(), winrt::put_abi(item)));
    const auto pool = wg::Capture::Direct3D11CaptureFramePool::CreateFreeThreaded(card, wg::DirectX::DirectXPixelFormat::B8G8R8A8UIntNormalized, 2, item.Size());
    const auto session = pool.CreateCaptureSession(item);
    session.StartCapture();
    wg::Capture::Direct3D11CaptureFrame frame { nullptr };
    came = 0;
    for (int i = 0; i < ms / 10; ++i)  // the newest of them
    {
        if (play) play(i);
        pump(10);
        while (auto f = pool.TryGetNextFrame()) { frame = f; ++came; }
    }
    if (frame != nullptr)
    {
        winrt::com_ptr<ID3D11Texture2D> t, copy;
        winrt::check_hresult(frame.Surface().as<Windows::Graphics::DirectX::Direct3D11::IDirect3DDxgiInterfaceAccess>()->GetInterface(IID_PPV_ARGS(t.put())));
        D3D11_TEXTURE2D_DESC d {};
        t->GetDesc(&d);
        d.Usage = D3D11_USAGE_STAGING;
        d.BindFlags = d.MiscFlags = 0;
        d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        winrt::check_hresult(device->CreateTexture2D(&d, nullptr, copy.put()));
        context->CopyResource(copy.get(), t.get());
        D3D11_MAPPED_SUBRESOURCE m {};
        winrt::check_hresult(context->Map(copy.get(), 0, D3D11_MAP_READ, 0, &m));
        s.w = (int) d.Width;
        s.h = (int) d.Height;
        s.p.resize((size_t) (s.w * s.h));
        for (int y = 0; y < s.h; ++y) memcpy(&s.p[(size_t) (y * s.w)], (const uint8_t*) m.pData + (size_t) y * m.RowPitch, (size_t) s.w * 4);
        context->Unmap(copy.get(), 0);
    }
    session.Close();
    pool.Close();
    return s;
}

static uint32_t through(COLORREF c, const vv::Values& v)
{
    unsigned char r = GetRValue(c), g = GetGValue(c), b = GetBValue(c);
    vv::pixel(vv::matrix(v), vv::ramp(v), r, g, b);
    return (uint32_t) b | (uint32_t) g << 8 | (uint32_t) r << 16;
}
static bool near_(uint32_t a, uint32_t b, int most = 3)
{
    for (int i = 0; i < 24; i += 8) if (std::abs((int) (a >> i & 255) - (int) (b >> i & 255)) > most) return false;
    return true;
}

int main(int, char** argv)
{
    winrt::init_apartment();
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    WNDCLASSW c {};
    c.lpfnWndProc = game;
    c.hInstance = GetModuleHandleW(nullptr);
    c.lpszClassName = L"MakeBelieveGame";
    RegisterClassW(&c);
    const HWND g = CreateWindowExW(WS_EX_TOPMOST, c.lpszClassName, L"", WS_POPUP | WS_VISIBLE, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), nullptr, nullptr, c.hInstance, nullptr);
    pump(500);

    // The app's side
    const HANDLE memory = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(vv::LiveOrder), vv::kLiveMemory);
    auto& o = *(vv::LiveOrder*) MapViewOfFile(memory, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(vv::LiveOrder));
    MONITORINFOEXW mi {};
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(MonitorFromWindow(g, MONITOR_DEFAULTTOPRIMARY), &mi);
    wcscpy_s(o.device, mi.szDevice);
    o.height = 720;
    o.width = 1280;
    o.fps = 60;
    o.parent = GetCurrentProcessId();
    auto look = [&](const vv::Values& v) { std::copy(v.begin(), v.end(), o.look); InterlockedIncrement(&o.change); };
    std::string line = std::string("\"") + argv[1] + "\" --live";
    STARTUPINFOA si {};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi {};
    if (!CreateProcessA(argv[1], line.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) return std::puts("not started"), 1;

    HWND live = nullptr;
    for (int i = 0; i < 100 && live == nullptr; ++i) { pump(100); live = FindWindowW(vv::kLiveClass, vv::kLiveTitle); }
    pump(1500);
    std::printf("window %s, pictures %ld, trouble %ld\n", live != nullptr ? "there" : "MISSING", (long) o.drawn, (long) o.trouble);
    if (live == nullptr) return 1;

    int wrong = 0;
    const char* const ways[] { "graphics capture", "print window", "bitblt" };
    auto check = [&](const char* what, const vv::Values& v)
    {
        for (int way = 0; way < 3; ++way)
        {
            Shot s;
            try { s = filmed(live, way); } catch (const winrt::hresult_error& e) { std::printf("%s: error %08x\n", ways[way], (unsigned) e.code()); }
            const auto a = s.at(0.25f, 0.5f), b = s.at(0.75f, 0.5f), wa = through(left_, v), wb = through(right_, v);
            const bool ok = near_(a, wa) && near_(b, wb);
            if (!ok) ++wrong;
            std::printf("%-26s %-17s %4d x %-4d  %06x %06x  wanted %06x %06x  %s\n", what, ways[way], s.w, s.h, a, b, wa, wb, ok ? "ok" : "WRONG");
        }
    };
    const auto none = vv::defaults(), vivid = vv::presetValues(vv::presets[4]), night = vv::presetValues(vv::presets[7]);
    redraw(g);  // a game never stops
    look(none);
    pump(300);
    check("behind the game, no filter", none);
    look(vivid);
    pump(300);
    check("vivid", vivid);
    look(night);
    left_ = RGB(16, 22, 30);
    redraw(g);
    pump(300);
    check("night, another scene", night);
    o.shown = 1;
    pump(300);
    check("window shown", night);
    o.shown = 0;

    // What it costs: a scene that never stops, then one that does not move
    auto cpu = [&] { FILETIME a, b, k, u; GetProcessTimes(pi.hProcess, &a, &b, &k, &u); auto n = [](FILETIME f) { return (double) (((uint64_t) f.dwHighDateTime << 32) | f.dwLowDateTime) / 10000.0; }; return n(k) + n(u); };
    for (const bool moving : { true, false })
    {
        const long before = o.drawn;
        const double was = cpu();
        const auto since = GetTickCount64();
        const auto end = filmed(live, 0, 4000, [&](int i) { if (moving) { left_ = RGB(i % 200, 60, 60); redraw(g); } });  // one long capture, as in a live
        std::printf("%s: %ld pictures drawn, %d filmed, %.0f ms of processor in %.1f s\n", moving ? "moving" : "still", (long) o.drawn - before, came, cpu() - was, (double) (GetTickCount64() - since) / 1000.0);
        if (moving && (came < 40 || !near_(end.at(0.25f, 0.5f), through(left_, night), 40))) { std::puts("the film is stuck"); ++wrong; }  // the last picture, a few late at most
    }
    left_ = RGB(16, 60, 30);
    redraw(g);
    pump(300);
    check("after it moved", night);

    // A game in true ("exclusive") full screen: Windows may stop drawing every other window then. Said, not judged: this machine has no graphics card
    {
        look(none);
        const HWND f = CreateWindowExW(0, c.lpszClassName, L"", WS_POPUP | WS_VISIBLE, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), nullptr, nullptr, c.hInstance, nullptr);
        DXGI_SWAP_CHAIN_DESC d {};
        d.BufferDesc.Width = (UINT) GetSystemMetrics(SM_CXSCREEN);
        d.BufferDesc.Height = (UINT) GetSystemMetrics(SM_CYSCREEN);
        d.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        d.SampleDesc.Count = 1;
        d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        d.BufferCount = 2;
        d.OutputWindow = f;
        d.Windowed = TRUE;
        d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
        d.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
        winrt::com_ptr<IDXGISwapChain> chain;
        winrt::com_ptr<ID3D11Device> card;
        winrt::com_ptr<ID3D11DeviceContext> context;
        HRESULT hr = E_FAIL;
        for (const auto kind : { D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP })
            if (FAILED(hr)) hr = D3D11CreateDeviceAndSwapChain(nullptr, kind, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &d, chain.put(), card.put(), nullptr, context.put());
        ShowWindow(g, SW_HIDE);
        SetForegroundWindow(f);
        const HRESULT full = SUCCEEDED(hr) ? chain->SetFullscreenState(TRUE, nullptr) : hr;
        if (SUCCEEDED(full)) chain->ResizeBuffers(0, 0, 0, DXGI_FORMAT_UNKNOWN, d.Flags);
        const long before = o.drawn;
        int seen = 0;
        const auto end = FAILED(full) ? Shot() : filmed(live, 0, 4000, [&](int i)
        {
            winrt::com_ptr<ID3D11Texture2D> back;
            winrt::com_ptr<ID3D11RenderTargetView> target;
            if (FAILED(chain->GetBuffer(0, IID_PPV_ARGS(back.put()))) || FAILED(card->CreateRenderTargetView(back.get(), nullptr, target.put()))) return;
            const float colour[4] { (float) (i % 100) / 100.0f, 0.2f, 0.8f, 1.0f };
            context->ClearRenderTargetView(target.get(), colour);
            if (SUCCEEDED(chain->Present(1, 0))) ++seen;
        });
        BOOL still = FALSE;
        if (chain != nullptr) { chain->GetFullscreenState(&still, nullptr); chain->SetFullscreenState(FALSE, nullptr); }
        std::printf("true full screen: %08x, kept %d, %d shown by the game, %ld drawn by VX Live, %d filmed, last %06x, trouble %08lx\n", (unsigned) full, still, seen, (long) o.drawn - before, came, end.at(0.5f, 0.5f), (unsigned long) o.trouble);
        DestroyWindow(f);
        ShowWindow(g, SW_SHOWNA);
        redraw(g);
        pump(1500);
        check("after full screen", none);
    }

    // Windows' colour effect (hue, colour blindness, no NVIDIA/AMD): is it in the copied picture already?
    left_ = RGB(60, 110, 40);
    MagInitialize();
    auto strong = vivid;
    strong[vv::saturation] = 60;
    strong[vv::hue] = 30;
    const auto m = vv::matrix(strong);  // as Display::colours() does without a driver
    MAGCOLOREFFECT effect {};
    for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) effect.transform[i][j] = m[(size_t) (j * 3 + i)];
    effect.transform[3][3] = effect.transform[4][4] = 1.0f;
    look(vv::uncopied(strong, strong));
    std::printf("Windows' colour effect %s\n", MagSetFullscreenColorEffect(&effect) ? "on" : "refused");
    for (int i = 0; i < 40; ++i) { redraw(g); pump(20); }  // Windows ends the copy of the screen when the effect starts
    std::printf("pictures %ld, trouble %ld\n", (long) o.drawn, (long) o.trouble);
    check("with Windows' effect", strong);
    MagUninitialize();

    o.quit = 1;
    const bool gone = WaitForSingleObject(pi.hProcess, 5000) == WAIT_OBJECT_0;
    std::printf("closed: %s\n", gone ? "yes" : "NO");
    if (!gone) TerminateProcess(pi.hProcess, 1);
    std::puts(wrong == 0 && gone ? "live ok" : "live FAILED");
    return wrong == 0 && gone ? 0 : 1;
}
