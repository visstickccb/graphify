// Neutral check: with Windows' colour effect on, do the two ways of copying the screen still work, and is the effect in the copy?
#define NOMINMAX
#include <windows.h>
#include <unknwn.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.Capture.h>
#include <winrt/Windows.Graphics.DirectX.h>
#include <winrt/Windows.Graphics.DirectX.Direct3D11.h>
#include <d3d11_4.h>
#include <dxgi1_5.h>
#include <windows.graphics.capture.interop.h>
#include <windows.graphics.directx.direct3d11.interop.h>
#include <magnification.h>
#include <cstdio>
#include <functional>
namespace wg = winrt::Windows::Graphics;
static COLORREF colour = RGB(60, 110, 40);
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m != WM_ERASEBKGND) return DefWindowProcW(h, m, w, l);
    RECT r {}; GetClientRect(h, &r); HBRUSH b = CreateSolidBrush(colour); FillRect((HDC) w, &r, b); DeleteObject(b); return 1;
}
static HWND g;
static void pump(int ms, bool move = false)
{
    int n = 0;
    for (const auto end = GetTickCount64() + ms; GetTickCount64() < end; Sleep(10))
    {
        if (move) { RECT r { 0, 0, 40, 40 }; HDC d = GetDC(g); HBRUSH b = CreateSolidBrush(RGB(++n % 250, 0, 0)); FillRect(d, &r, b); DeleteObject(b); ReleaseDC(g, d); }
        MSG m; while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
    }
}
static winrt::com_ptr<ID3D11Device> device; static winrt::com_ptr<ID3D11DeviceContext> context;
static unsigned middle(ID3D11Texture2D* t)
{
    D3D11_TEXTURE2D_DESC d {}; t->GetDesc(&d); d.Usage = D3D11_USAGE_STAGING; d.BindFlags = d.MiscFlags = 0; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    winrt::com_ptr<ID3D11Texture2D> c; if (FAILED(device->CreateTexture2D(&d, nullptr, c.put()))) return 0xbad;
    context->CopyResource(c.get(), t); D3D11_MAPPED_SUBRESOURCE m {}; if (FAILED(context->Map(c.get(), 0, D3D11_MAP_READ, 0, &m))) return 0xbad;
    const unsigned p = ((const uint32_t*) ((const uint8_t*) m.pData + (size_t) (d.Height / 2) * m.RowPitch))[d.Width / 2] & 0xffffff; context->Unmap(c.get(), 0); return p;
}
int main()
{
    winrt::init_apartment();
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASSW c {}; c.lpfnWndProc = proc; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = L"Probe"; RegisterClassW(&c);
    g = CreateWindowExW(WS_EX_TOPMOST, L"Probe", L"", WS_POPUP | WS_VISIBLE, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), nullptr, nullptr, c.hInstance, nullptr);
    pump(500);
    winrt::com_ptr<IDXGIFactory1> f; CreateDXGIFactory1(IID_PPV_ARGS(f.put()));
    winrt::com_ptr<IDXGIAdapter1> a; winrt::com_ptr<IDXGIOutput> o;
    for (UINT i = 0; f->EnumAdapters1(i, a.put()) == S_OK; ++i) { if (a->EnumOutputs(0, o.put()) == S_OK) break; a = nullptr; }
    if (!o) return std::puts("no output"), 1;
    DXGI_ADAPTER_DESC1 ad {}; a->GetDesc1(&ad); std::printf("card %ls\n", ad.Description);
    winrt::check_hresult(D3D11CreateDevice(a.get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, device.put(), nullptr, context.put()));
    auto out = o.as<IDXGIOutput1>();
    winrt::com_ptr<IDXGIOutputDuplication> dup;
    auto duplicate = [&](const char* when) { dup = nullptr; const auto hr = out->DuplicateOutput(device.get(), dup.put()); std::printf("%-22s DuplicateOutput %08lx\n", when, (unsigned long) hr); };
    auto read = [&](const char* when)
    {
        if (!dup) return;
        unsigned last = 0; int frames = 0, black = 0; HRESULT end = S_OK;
        for (int i = 0; i < 60; ++i)
        {
            pump(20, true);
            DXGI_OUTDUPL_FRAME_INFO info {}; winrt::com_ptr<IDXGIResource> r;
            const auto hr = dup->AcquireNextFrame(0, &info, r.put());
            if (hr == DXGI_ERROR_WAIT_TIMEOUT) continue;
            if (FAILED(hr)) { end = hr; break; }
            const auto p = middle(r.as<ID3D11Texture2D>().get());
            if (frames == 0) std::printf("   first: LastPresentTime %s, %06x\n", info.LastPresentTime.QuadPart ? "set" : "0", p);
            if (p == 0) ++black;
            last = p; ++frames; dup->ReleaseFrame();
        }
        std::printf("%-22s copy: %d frames, %d black, last %06x, ended %08lx\n", when, frames, black, last, (unsigned long) end);
    };
    auto session = [&](const char* when)
    {
        try
        {
            winrt::com_ptr<::IInspectable> made; winrt::check_hresult(CreateDirect3D11DeviceFromDXGIDevice(device.as<IDXGIDevice>().get(), made.put()));
            wg::Capture::GraphicsCaptureItem item { nullptr };
            winrt::check_hresult(winrt::get_activation_factory<wg::Capture::GraphicsCaptureItem, IGraphicsCaptureItemInterop>()->CreateForMonitor(MonitorFromWindow(g, MONITOR_DEFAULTTOPRIMARY), winrt::guid_of<wg::Capture::GraphicsCaptureItem>(), winrt::put_abi(item)));
            const auto pool = wg::Capture::Direct3D11CaptureFramePool::CreateFreeThreaded(made.as<wg::DirectX::Direct3D11::IDirect3DDevice>(), wg::DirectX::DirectXPixelFormat::B8G8R8A8UIntNormalized, 2, item.Size());
            const auto s = pool.CreateCaptureSession(item); s.StartCapture();
            unsigned last = 0; int frames = 0;
            for (int i = 0; i < 50; ++i)
            {
                pump(20, true);
                while (auto fr = pool.TryGetNextFrame()) { winrt::com_ptr<ID3D11Texture2D> t; winrt::check_hresult(fr.Surface().as<Windows::Graphics::DirectX::Direct3D11::IDirect3DDxgiInterfaceAccess>()->GetInterface(IID_PPV_ARGS(t.put()))); last = middle(t.get()); ++frames; }
            }
            std::printf("%-22s graphics capture of the screen: %d frames, last %06x\n", when, frames, last);
            s.Close(); pool.Close();
        }
        catch (const winrt::hresult_error& e) { std::printf("%-22s graphics capture: error %08x\n", when, (unsigned) e.code()); }
    };
    duplicate("no effect"); read("no effect"); session("no effect");
    MagInitialize();
    MAGCOLOREFFECT grey { { { 0.3f, 0.3f, 0.3f, 0, 0 }, { 0.6f, 0.6f, 0.6f, 0, 0 }, { 0.1f, 0.1f, 0.1f, 0, 0 }, { 0, 0, 0, 1, 0 }, { 0, 0, 0, 0, 1 } } };
    std::printf("effect: %s\n", MagSetFullscreenColorEffect(&grey) ? "on" : "refused");
    read("effect just on"); for (int i = 0; i < 6; ++i) { duplicate("effect on"); if (dup) break; pump(500, true); }
    read("effect on, new copy"); session("effect on");
    MagUninitialize();
    read("effect off"); if (!dup) duplicate("effect off"); read("effect off");
    std::puts("done");
}
