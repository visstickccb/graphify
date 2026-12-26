#include "Live.h"
#include "Display.h"

#if JUCE_WINDOWS
#include "ScreenCopy.h"
#include <d3dcompiler.h>
#include <dwmapi.h>
#include <shellapi.h>

namespace vv
{
// ---------------------------------------------------------------- The app's side

bool LiveWindow::open(const juce::String& device, int height, int fps)
{
    close();
    memory = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(LiveOrder), kLiveMemory);
    order = memory != nullptr ? (LiveOrder*) MapViewOfFile(memory, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(LiveOrder)) : nullptr;
    if (order == nullptr) { close(); return false; }
    // The shape of the screen itself, whatever resolution the game is stretched from: viewers see what the player sees
    const auto m = normalMode(device);
    *order = {};
    order->height = juce::jmin(height, m.h > 0 ? m.h : height) & ~1;
    order->width = (m.h > 0 ? juce::roundToInt((double) order->height * m.w / m.h) : order->height * 16 / 9) & ~1;
    order->fps = fps;
    order->parent = GetCurrentProcessId();
    order->shown = visible;
    device.copyToUTF16(order->device, sizeof(order->device));
    std::copy(last.begin(), last.end(), order->look);

    const auto me = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getFullPathName();
    auto line = "\"" + me + "\" --live";
    STARTUPINFOW start {};
    start.cb = sizeof(start);
    PROCESS_INFORMATION made {};
    std::vector<wchar_t> text((size_t) line.length() + 1);
    line.copyToUTF16(text.data(), text.size() * sizeof(wchar_t));
    if (!CreateProcessW(me.toWideCharPointer(), text.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &start, &made)) { close(); return false; }
    CloseHandle(made.hThread);
    process = made.hProcess;
    return true;
}

void LiveWindow::close()
{
    mirror(nullptr, {});
    if (order != nullptr) { order->quit = 1; UnmapViewOfFile(order); }  // the window sees it at its next picture and keeps its own view until then
    if (process != nullptr) { WaitForSingleObject(process, 1000); CloseHandle(process); }
    if (memory != nullptr) CloseHandle(memory);
    order = nullptr;
    memory = process = nullptr;
}

bool LiveWindow::isOpen() const { return process != nullptr && WaitForSingleObject(process, 0) == WAIT_TIMEOUT; }
void LiveWindow::show(bool v) { visible = v; if (order != nullptr) order->shown = v; }
int LiveWindow::pictures() const { return order != nullptr ? (int) order->drawn : 0; }
long LiveWindow::refused() const { return order != nullptr ? order->trouble : 0; }

void LiveWindow::mirror(void* app, juce::Rectangle<int> place)
{
    const HWND filmed = app != nullptr && isOpen() ? FindWindowW(kLiveClass, kLiveTitle) : nullptr;
    if (filmed == nullptr)
    {
        if (thumbnail != nullptr) DwmUnregisterThumbnail(thumbnail);
        thumbnail = nullptr;
        return;
    }
    if (thumbnail == nullptr)
    {
        if (place.isEmpty() || FAILED(DwmRegisterThumbnail((HWND) app, filmed, &thumbnail))) { thumbnail = nullptr; return; }
        mirrored = {};
    }
    else if (place == mirrored) return;
    mirrored = place;
    DWM_THUMBNAIL_PROPERTIES p {};
    p.dwFlags = DWM_TNP_VISIBLE | DWM_TNP_RECTDESTINATION;
    p.fVisible = !place.isEmpty();
    p.rcDestination = { place.getX(), place.getY(), place.getRight(), place.getBottom() };
    DwmUpdateThumbnailProperties(thumbnail, &p);
}

void LiveWindow::look(const Values& v)
{
    if (v == last) return;
    last = v;
    if (order == nullptr) return;
    std::copy(v.begin(), v.end(), order->look);
    InterlockedIncrement(&order->change);
}

// ---------------------------------------------------------------- The window's side

namespace
{
constexpr const char* kShader = R"(
Texture2D shot : register(t0);
Texture2D tone : register(t1);
SamplerState s : register(s0);
cbuffer Look : register(b0) { float4 r, g, b; };   // .w of r and g: how far around a point to look, when the picture is made smaller
struct At { float4 p : SV_Position; float2 t : TEXCOORD; };
At corner(uint i : SV_VertexID)
{
    At o;
    o.t = float2((i << 1) & 2, i & 2);
    o.p = float4(o.t * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}
float4 filter(At i) : SV_Target
{
    const float2 d = float2(r.w, g.w);
    float3 c = 0.25 * (shot.Sample(s, i.t - d).rgb + shot.Sample(s, i.t + d).rgb + shot.Sample(s, i.t + float2(d.x, -d.y)).rgb + shot.Sample(s, i.t + float2(-d.x, d.y)).rgb);
    c = saturate(float3(dot(r.xyz, c), dot(g.xyz, c), dot(b.xyz, c))) * (255.0 / 256.0) + 0.5 / 256.0;
    return float4(tone.Sample(s, float2(c.r, 0.5)).r, tone.Sample(s, float2(c.g, 0.5)).g, tone.Sample(s, float2(c.b, 0.5)).b, 1);
}
float4 plain(At i) : SV_Target { return shot.Sample(s, i.t); }
)";

struct Stage : ScreenCopy
{
    ComPtr<IDXGISwapChain> chain;
    ComPtr<ID3D11RenderTargetView> target;
    ComPtr<ID3D11VertexShader> corner;
    ComPtr<ID3D11PixelShader> filter, plain;
    ComPtr<ID3D11Buffer> look;
    ComPtr<ID3D11SamplerState> sampler;
    ComPtr<ID3D11BlendState> over;
    ComPtr<ID3D11Texture2D> last, tone;
    ComPtr<ID3D11ShaderResourceView> lastView, toneView, pointerView;
    int width = 0, height = 0, pointerW = 0, pointerH = 0;
    POINT at {};
    bool pointing = false;

    bool build(HWND window, const juce::String& name, int wide, int tall)
    {
        width = wide;
        height = tall;
        if (find(name).isNotEmpty()) return false;
        hurry();
        ComPtr<IDXGIDevice> dxgi;
        ComPtr<IDXGIAdapter> adapter;
        ComPtr<IDXGIFactory> factory;
        if (FAILED(device.As(&dxgi)) || FAILED(dxgi->GetAdapter(&adapter)) || FAILED(adapter->GetParent(IID_PPV_ARGS(&factory)))) return false;
        DXGI_SWAP_CHAIN_DESC c {};
        c.BufferDesc.Width = (UINT) width;
        c.BufferDesc.Height = (UINT) height;
        c.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        c.SampleDesc.Count = 1;
        c.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        c.BufferCount = 1;
        c.OutputWindow = window;
        c.Windowed = TRUE;
        c.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;  // the older way: the only one that the older ways of filming a window can see too
        if (FAILED(factory->CreateSwapChain(device.Get(), &c, &chain))) return false;
        factory->MakeWindowAssociation(window, DXGI_MWA_NO_ALT_ENTER);
        ComPtr<ID3D11Texture2D> back;
        if (FAILED(chain->GetBuffer(0, IID_PPV_ARGS(&back))) || FAILED(device->CreateRenderTargetView(back.Get(), nullptr, &target))) return false;

        auto compile = [](const char* entry, const char* model)
        {
            ComPtr<ID3DBlob> code;
            D3DCompile(kShader, strlen(kShader), nullptr, nullptr, nullptr, entry, model, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, nullptr);
            return code;
        };
        const auto v = compile("corner", "vs_4_0"), f = compile("filter", "ps_4_0"), p = compile("plain", "ps_4_0");
        if (v == nullptr || f == nullptr || p == nullptr || FAILED(device->CreateVertexShader(v->GetBufferPointer(), v->GetBufferSize(), nullptr, &corner))
            || FAILED(device->CreatePixelShader(f->GetBufferPointer(), f->GetBufferSize(), nullptr, &filter))
            || FAILED(device->CreatePixelShader(p->GetBufferPointer(), p->GetBufferSize(), nullptr, &plain))) return false;
        D3D11_BUFFER_DESC b { 48, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0 };
        D3D11_SAMPLER_DESC s {};
        s.Filter = D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT;
        s.AddressU = s.AddressV = s.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        D3D11_BLEND_DESC o {};
        o.RenderTarget[0] = { TRUE, D3D11_BLEND_SRC_ALPHA, D3D11_BLEND_INV_SRC_ALPHA, D3D11_BLEND_OP_ADD, D3D11_BLEND_ZERO, D3D11_BLEND_ONE, D3D11_BLEND_OP_ADD, D3D11_COLOR_WRITE_ENABLE_ALL };
        D3D11_TEXTURE2D_DESC t {};
        t.Width = 256;
        t.Height = t.MipLevels = t.ArraySize = 1;
        t.Format = DXGI_FORMAT_R16G16B16A16_UNORM;
        t.SampleDesc.Count = 1;
        t.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        return SUCCEEDED(device->CreateBuffer(&b, nullptr, &look)) && SUCCEEDED(device->CreateSamplerState(&s, &sampler)) && SUCCEEDED(device->CreateBlendState(&o, &over))
               && SUCCEEDED(device->CreateTexture2D(&t, nullptr, &tone)) && SUCCEEDED(device->CreateShaderResourceView(tone.Get(), nullptr, &toneView)) && duplicate();
    }

    void tint(const Values& v)
    {
        const auto m = matrix(v);
        const auto r = ramp(v);
        // Several points of a larger screen make one of the window's: four looks spread over them
        auto spread = [](int from, int to) { return from > to ? 0.25f * (1.0f / (float) to - 1.0f / (float) from) : 0.0f; };
        const float c[12] { m[0], m[1], m[2], spread(w, width), m[3], m[4], m[5], spread(h, height), m[6], m[7], m[8], 0 };
        context->UpdateSubresource(look.Get(), 0, nullptr, c, 0, 0);
        uint16_t levels[256][4];
        for (size_t i = 0; i < 256; ++i)
            for (size_t k = 0; k < 4; ++k) levels[i][k] = k < 3 ? (uint16_t) std::lround(r[k][i] * 65535.0f) : (uint16_t) 65535;
        context->UpdateSubresource(tone.Get(), 0, nullptr, levels, sizeof(levels), 0);
    }

    bool lost() const { return copy == nullptr; }

    // The newest picture and pointer; true: something changed. The screen's size may too: `resized`
    bool grab(bool& resized)
    {
        DXGI_OUTDUPL_FRAME_INFO info {};
        ComPtr<IDXGIResource> r;
        const auto hr = copy->AcquireNextFrame(0, &info, &r);
        if (hr == DXGI_ERROR_WAIT_TIMEOUT) return false;
        if (FAILED(hr)) { copy.Reset(); return false; }
        bool fresh = false;
        ComPtr<ID3D11Texture2D> t;
        D3D11_TEXTURE2D_DESC d {};
        if (last != nullptr) last->GetDesc(&d);
        const bool other = (int) d.Width != w || (int) d.Height != h;
        if (info.LastPresentTime.QuadPart != 0 && SUCCEEDED(r.As(&t)))  // without it the picture is empty: the pointer alone moved
        {
            if (other)
            {
                last = texture();
                lastView.Reset();
                if (last != nullptr) device->CreateShaderResourceView(last.Get(), nullptr, &lastView);
                resized = true;
            }
            if (last != nullptr) { context->CopyResource(last.Get(), t.Get()); fresh = true; }
        }
        if (info.LastMouseUpdateTime.QuadPart != 0)
        {
            fresh = fresh || pointing || info.PointerPosition.Visible;
            pointing = info.PointerPosition.Visible != FALSE;
            at = info.PointerPosition.Position;
        }
        if (info.PointerShapeBufferSize > 0) shape(info.PointerShapeBufferSize);
        copy->ReleaseFrame();
        return fresh;
    }

    void shape(UINT size)
    {
        std::vector<uint8_t> data(size);
        DXGI_OUTDUPL_POINTER_SHAPE_INFO info {};
        if (FAILED(copy->GetFramePointerShape(size, data.data(), &size, &info)) || info.Width == 0 || info.Pitch * info.Height > data.size()) return;
        int tall = (int) info.Height;
        const auto pixels = pointerPixels((int) info.Type, (int) info.Width, tall, (int) info.Pitch, data.data());
        pointerW = (int) info.Width;
        pointerH = tall;
        D3D11_TEXTURE2D_DESC t {};
        t.Width = info.Width;
        t.Height = (UINT) tall;
        t.MipLevels = t.ArraySize = 1;
        t.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        t.SampleDesc.Count = 1;
        t.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        const D3D11_SUBRESOURCE_DATA from { pixels.data(), info.Width * 4, 0 };
        ComPtr<ID3D11Texture2D> made;
        pointerView.Reset();
        if (SUCCEEDED(device->CreateTexture2D(&t, &from, &made))) device->CreateShaderResourceView(made.Get(), nullptr, &pointerView);
    }

    // false: the card is gone (driver update, long sleep)
    bool draw()
    {
        const D3D11_VIEWPORT whole { 0, 0, (float) width, (float) height, 0, 1 };
        ID3D11ShaderResourceView* views[] { lastView.Get(), toneView.Get() };
        context->OMSetRenderTargets(1, target.GetAddressOf(), nullptr);
        context->OMSetBlendState(nullptr, nullptr, 0xffffffff);
        context->RSSetViewports(1, &whole);
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        context->VSSetShader(corner.Get(), nullptr, 0);
        context->PSSetShader(filter.Get(), nullptr, 0);
        context->PSSetConstantBuffers(0, 1, look.GetAddressOf());
        context->PSSetSamplers(0, 1, sampler.GetAddressOf());
        context->PSSetShaderResources(0, 2, views);
        context->Draw(3, 0);
        if (pointing && pointerView != nullptr)
        {
            const float x = (float) width / (float) w, y = (float) height / (float) h;
            const D3D11_VIEWPORT place { (float) at.x * x, (float) at.y * y, (float) pointerW * x, (float) pointerH * y, 0, 1 };
            context->RSSetViewports(1, &place);
            context->OMSetBlendState(over.Get(), nullptr, 0xffffffff);
            context->PSSetShader(plain.Get(), nullptr, 0);
            context->PSSetShaderResources(0, 1, pointerView.GetAddressOf());
            context->Draw(3, 0);
        }
        return SUCCEEDED(chain->Present(0, 0));
    }
};

// Seen, on another screen than the game's when there is one; or at the right edge of the screens, under everything. Two of its columns stay
// on the screen, so that Windows keeps drawing it: whoever films the window gets all of it
void place(HWND window, const LiveOrder& o)
{
    const juce::String device(o.device);
    juce::Rectangle<int> on, edge;
    for (auto& m : monitors())
    {
        const juce::Rectangle<int> r(m.x, m.y, m.width, m.height);
        if (on.isEmpty() || m.device != device) on = r;
        if (edge.isEmpty() || r.getRight() > edge.getRight()) edge = r;
    }
    const auto at = o.shown ? juce::Rectangle<int>(o.width, o.height).withCentre(on.getCentre()).getPosition() : juce::Point<int>(edge.getRight() - 2, edge.getY());
    SetWindowPos(window, o.shown ? HWND_TOP : HWND_BOTTOM, at.x, at.y, o.width, o.height, SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    const auto* o = (const LiveOrder*) GetWindowLongPtrW(h, GWLP_USERDATA);
    switch (m)
    {
        case WM_NCHITTEST: return HTCAPTION;  // no title bar, viewers would see it: it is moved by its picture
        case WM_SYSCOMMAND: if ((w & 0xfff0) == SC_MINIMIZE || (w & 0xfff0) == SC_MAXIMIZE) return 0; break;  // minimised, nothing could film it
        case WM_NCLBUTTONDBLCLK: return 0;
        case WM_DISPLAYCHANGE: if (o != nullptr) place(h, *o); break;
        case WM_ERASEBKGND: return 1;
        case WM_DESTROY: PostQuitMessage(0); return 0;
        default: break;
    }
    return DefWindowProcW(h, m, w, l);
}
}

int liveWindow()
{
    const HANDLE memory = OpenFileMappingW(FILE_MAP_ALL_ACCESS, FALSE, kLiveMemory);
    auto* o = memory != nullptr ? (LiveOrder*) MapViewOfFile(memory, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(LiveOrder)) : nullptr;
    const HANDLE parent = o != nullptr ? OpenProcess(SYNCHRONIZE, FALSE, o->parent) : nullptr;
    if (parent == nullptr) return 1;
    lowFootprint(false);  // the app may have been on slow cores when it started this
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    WNDCLASSW c {};
    c.lpfnWndProc = proc;
    c.hInstance = GetModuleHandleW(nullptr);
    c.lpszClassName = kLiveClass;
    c.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512) /* the arrow */);
    wchar_t me[MAX_PATH] {};
    WORD icon = 0;
    GetModuleFileNameW(nullptr, me, MAX_PATH);
    c.hIcon = ExtractAssociatedIconW(c.hInstance, me, &icon);
    RegisterClassW(&c);
    // Layered, though opaque: wholly behind a game, Windows stops updating an ordinary window and whoever films it gets a frozen picture
    const HWND window = CreateWindowExW(WS_EX_APPWINDOW | WS_EX_LAYERED, kLiveClass, kLiveTitle, WS_POPUP, 0, 0, o->width, o->height, nullptr, nullptr, c.hInstance, nullptr);
    SetLayeredWindowAttributes(window, 0, 255, LWA_ALPHA);
    SetWindowLongPtrW(window, GWLP_USERDATA, (LONG_PTR) o);
    place(window, *o);

    // Windows 10 1803+: wakes within half a millisecond without raising the whole system's clock
    const HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, 0x2 /* HIGH_RESOLUTION */, TIMER_ALL_ACCESS);
    const HANDLE wake[] { parent, timer };
    const double step = 1000.0 / juce::jlimit(15, 60, o->fps);
    auto ms = [] { return juce::Time::getMillisecondCounterHiRes(); };
    double next = ms(), drawn = 0, retry = 0;
    long change = o->change - 1, shown = o->shown;
    std::unique_ptr<Stage> stage;
    for (bool open = true; open && o->quit == 0;)
    {
        const double wait = juce::jmax(0.0, next - ms());
        LARGE_INTEGER due;
        due.QuadPart = -(LONGLONG) (wait * 10000.0) - 1;
        const bool precise = timer != nullptr && SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE);
        if (MsgWaitForMultipleObjects(precise ? 2 : 1, wake, FALSE, precise ? 200 : (DWORD) wait, QS_ALLINPUT) == WAIT_OBJECT_0) break;
        MSG m;
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { open = open && m.message != WM_QUIT; DispatchMessageW(&m); }
        const double t = ms();
        if (t < next || !open) continue;
        next = juce::jmax(next + step, t - step);  // late by more than a picture: no race to catch up
        if (shown != o->shown) { shown = o->shown; place(window, *o); }
        if (stage == nullptr || stage->lost())
        {
            if (t < retry) continue;
            retry = t + 250.0;  // a game changing the screen mode holds it for a moment
            if (stage == nullptr || !stage->duplicate())
            {
                stage.reset();  // the old one leaves the window first
                stage = std::make_unique<Stage>();
                if (!stage->build(window, juce::String(o->device), o->width, o->height)) 
                {
                    o->trouble = FAILED(stage->why) ? stage->why : E_FAIL;
                    stage.reset();
                    retry = t + 1000.0;
                    continue;
                }
                change = o->change - 1;
            }
            o->trouble = 0;
        }
        bool resized = false;
        const bool fresh = stage->grab(resized);
        const bool tinted = resized || change != o->change;
        if (tinted)
        {
            change = o->change;
            Values v;
            std::copy(o->look, o->look + count, v.begin());
            stage->tint(v);
        }
        if (stage->lastView == nullptr) continue;
        // A still screen costs nothing: the same picture is only shown again twice a second
        if (!fresh && !tinted && t - drawn < 500.0) continue;
        drawn = t;
        if (stage->draw()) InterlockedIncrement(&o->drawn);
        else stage.reset();
    }
    return 0;
}
}
#else
namespace vv
{
// Linux builds (tests only): the window is not there, only its state
bool LiveWindow::open(const juce::String&, int, int) { process = this; return true; }
void LiveWindow::close() { process = nullptr; }
bool LiveWindow::isOpen() const { return process != nullptr; }
void LiveWindow::show(bool v) { visible = v; }
int LiveWindow::pictures() const { return process != nullptr ? (int) (juce::Time::getMillisecondCounter() * 60 / 1000) : 0; }
long LiveWindow::refused() const { return 0; }
void LiveWindow::mirror(void*, juce::Rectangle<int>) {}
void LiveWindow::look(const Values& v) { last = v; }
int liveWindow() { return 1; }
}
#endif
