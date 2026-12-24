// Neutral check: a window drawn by Direct3D, wholly behind a full screen one. Which ways of drawing it stay fresh for programs that film it?
#define NOMINMAX
#include <windows.h>
#include <unknwn.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.Capture.h>
#include <winrt/Windows.Graphics.DirectX.h>
#include <winrt/Windows.Graphics.DirectX.Direct3D11.h>
#include <d3d11_4.h>
#include <dxgi1_5.h>
#include <dwmapi.h>
#include <windows.graphics.capture.interop.h>
#include <windows.graphics.directx.direct3d11.interop.h>
#include <cstdio>
#include <set>
#include <functional>
namespace wg = winrt::Windows::Graphics;
using winrt::com_ptr;
static com_ptr<ID3D11Device> device; static com_ptr<ID3D11DeviceContext> context; static HWND g;
static unsigned middle(ID3D11Texture2D* t)
{
    D3D11_TEXTURE2D_DESC d {}; t->GetDesc(&d); d.Usage = D3D11_USAGE_STAGING; d.BindFlags = d.MiscFlags = 0; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    com_ptr<ID3D11Texture2D> c; if (FAILED(device->CreateTexture2D(&d, nullptr, c.put()))) return 0xbad;
    context->CopyResource(c.get(), t); D3D11_MAPPED_SUBRESOURCE m {}; if (FAILED(context->Map(c.get(), 0, D3D11_MAP_READ, 0, &m))) return 0xbad;
    const unsigned p = ((const uint32_t*) ((const uint8_t*) m.pData + (size_t) (d.Height / 2) * m.RowPitch))[d.Width / 2] & 0xffffff; context->Unmap(c.get(), 0); return p;
}
enum Touch { none, once, onePixel, getDC, validate, alpha, corner };
struct Window
{
    HWND h = nullptr; com_ptr<IDXGISwapChain> chain; com_ptr<ID3D11RenderTargetView> target; Touch touch; bool flip; int n = 0; double spent = 0; int W = 1280, H = 720;
    unsigned colour() const { return (unsigned) (n % 250 + 1) * 0x010101u; }
    void gdi(int w) { HDC d = GetDC(h); if (w > 0) { HDC c = CreateCompatibleDC(d); HBITMAP b = CreateCompatibleBitmap(d, 1, 1); auto o = SelectObject(c, b); BitBlt(c, 0, 0, 1, 1, d, 0, 0, SRCCOPY); SelectObject(c, o); DeleteObject(b); DeleteDC(c); } ReleaseDC(h, d); GdiFlush(); }
    void hide() { SetWindowPos(h, HWND_BOTTOM, GetSystemMetrics(SM_CXSCREEN) - 2, 0, W, H, SWP_NOACTIVATE | SWP_SHOWWINDOW); if (touch == once) gdi(1); }
    void show() { SetWindowPos(h, HWND_TOPMOST, 0, 0, W, H, SWP_NOACTIVATE | SWP_SHOWWINDOW); }
    Window(Touch t, bool f) : touch(t), flip(f)
    {
        h = CreateWindowExW(WS_EX_APPWINDOW | (t == alpha ? WS_EX_LAYERED : 0), L"Probe", L"film", WS_POPUP, 0, 0, W, H, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
        if (t == alpha) SetLayeredWindowAttributes(h, 0, 255, LWA_ALPHA);
        com_ptr<IDXGIAdapter> a; device.as<IDXGIDevice>()->GetAdapter(a.put()); com_ptr<IDXGIFactory> fa; a->GetParent(IID_PPV_ARGS(fa.put()));
        DXGI_SWAP_CHAIN_DESC c {}; c.BufferDesc.Width = W; c.BufferDesc.Height = H; c.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM; c.SampleDesc.Count = 1; c.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        c.BufferCount = f ? 2 : 1; c.OutputWindow = h; c.Windowed = TRUE; c.SwapEffect = f ? DXGI_SWAP_EFFECT_FLIP_DISCARD : DXGI_SWAP_EFFECT_DISCARD;
        winrt::check_hresult(fa->CreateSwapChain(device.get(), &c, chain.put()));
        com_ptr<ID3D11Texture2D> b; chain->GetBuffer(0, IID_PPV_ARGS(b.put())); device->CreateRenderTargetView(b.get(), nullptr, target.put());
        hide();
    }
    ~Window() { target = nullptr; chain = nullptr; context->ClearState(); context->Flush(); DestroyWindow(h); }
    void draw()
    {
        ++n; const float v = (float) (n % 250 + 1) / 255.0f, c[4] { v, v, v, 1 };
        LARGE_INTEGER a, b, q; QueryPerformanceFrequency(&q); QueryPerformanceCounter(&a);
        auto* t = target.get(); context->OMSetRenderTargets(1, &t, nullptr); context->ClearRenderTargetView(t, c); chain->Present(0, 0);
        if (touch == onePixel) gdi(1);
        if (touch == getDC) gdi(0);
        if (touch == validate) RedrawWindow(h, nullptr, nullptr, RDW_INVALIDATE | RDW_NOERASE | RDW_UPDATENOW);
        QueryPerformanceCounter(&b); spent += (double) (b.QuadPart - a.QuadPart) * 1000.0 / (double) q.QuadPart;
    }
};
static Window* now = nullptr; static int ticks = 0;
static void tick()  // the game moves, the window is drawn
{
    RECT r { 0, 0, 40, 40 }; HDC d = GetDC(g); HBRUSH b = CreateSolidBrush(RGB(++ticks % 250, 0, 0)); FillRect(d, &r, b); DeleteObject(b); ReleaseDC(g, d);
    if (now != nullptr) now->draw();
    for (const auto end = GetTickCount64() + 30; GetTickCount64() < end; Sleep(3)) { MSG m; while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&m); }
}
static void film(const char* when, int turns)
{
    com_ptr<::IInspectable> made; winrt::check_hresult(CreateDirect3D11DeviceFromDXGIDevice(device.as<IDXGIDevice>().get(), made.put()));
    wg::Capture::GraphicsCaptureItem item { nullptr };
    winrt::check_hresult(winrt::get_activation_factory<wg::Capture::GraphicsCaptureItem, IGraphicsCaptureItemInterop>()->CreateForWindow(now->h, winrt::guid_of<wg::Capture::GraphicsCaptureItem>(), winrt::put_abi(item)));
    const auto pool = wg::Capture::Direct3D11CaptureFramePool::CreateFreeThreaded(made.as<wg::DirectX::Direct3D11::IDirect3DDevice>(), wg::DirectX::DirectXPixelFormat::B8G8R8A8UIntNormalized, 2, item.Size());
    const auto s = pool.CreateCaptureSession(item); s.StartCapture();
    std::set<unsigned> seen; int frames = 0; unsigned last = 0;
    for (int i = 0; i < turns; ++i) { tick(); while (auto fr = pool.TryGetNextFrame()) { com_ptr<ID3D11Texture2D> t; winrt::check_hresult(fr.Surface().as<Windows::Graphics::DirectX::Direct3D11::IDirect3DDxgiInterfaceAccess>()->GetInterface(IID_PPV_ARGS(t.put()))); last = middle(t.get()); seen.insert(last); ++frames; } }
    std::printf("   %-26s %2d drawn, %2d filmed, %2d different, last %06x (drawn %06x)\n", when, turns, frames, (int) seen.size(), last, now->colour());
    s.Close(); pool.Close();
}
static unsigned gdiShot(bool print)
{
    HDC from = GetDC(now->h), to = CreateCompatibleDC(from); BITMAPINFO bi {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), now->W, -now->H, 1, 32, BI_RGB }; void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(from, &bi, DIB_RGB_COLORS, &bits, nullptr, 0); auto old = SelectObject(to, bmp);
    if (print) PrintWindow(now->h, to, 2); else BitBlt(to, 0, 0, now->W, now->H, from, 0, 0, SRCCOPY);
    GdiFlush(); const unsigned p = ((uint32_t*) bits)[now->W * now->H / 2 + now->W / 2] & 0xffffff; SelectObject(to, old); DeleteObject(bmp); DeleteDC(to); ReleaseDC(now->h, from); return p;
}
int main()
{
    winrt::init_apartment(); SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2); std::setvbuf(stdout, nullptr, _IONBF, 0);
    WNDCLASSW c {}; c.lpfnWndProc = DefWindowProcW; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = L"Probe"; RegisterClassW(&c);
    g = CreateWindowExW(WS_EX_TOPMOST, L"Probe", L"game", WS_POPUP | WS_VISIBLE, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), nullptr, nullptr, c.hInstance, nullptr);
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, device.put(), nullptr, context.put())))
        winrt::check_hresult(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, device.put(), nullptr, context.put()));
    struct { const char* name; Touch t; bool flip; } ways[] { { "older way", none, false }, { "older, one GDI read once", once, false }, { "older, GDI pixel each time", onePixel, false }, { "older, GetDC each time", getDC, false },
                                                             { "older, redraw each time", validate, false }, { "older, layered", alpha, false }, { "flip", none, true }, { "flip, layered", alpha, true } };
    for (auto& w : ways)
    {
        try
        {
            Window win(w.t, w.flip); now = &win; std::printf("%s\n", w.name);
            for (int i = 0; i < 10; ++i) tick();
            film("behind", 40);
            { const auto want = win.colour(), p = gdiShot(true), b = gdiShot(false); std::printf("   print %06x, bitblt %06x (drawn %06x)\n", p, b, want); }
            film("behind, after GDI shots", 30);
            win.show(); for (int i = 0; i < 8; ++i) tick(); win.hide();
            film("shown then hidden", 40);
            { const auto want = win.colour(), p = gdiShot(true), b = gdiShot(false); std::printf("   print %06x, bitblt %06x (drawn %06x)   %.2f ms to draw one\n", p, b, want, win.spent / win.n); }
            now = nullptr;
        }
        catch (const winrt::hresult_error& e) { now = nullptr; std::printf("   error %08x\n", (unsigned) e.code()); }
    }
    std::puts("done");
}
