#include "Layered.h"
#include <cstring>
#include <functional>

#if JUCE_WINDOWS
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>

struct Layered::Impl
{
    Impl(bool top, bool click) : topmost(top)
    {
        static const wchar_t* cls = []
        {
            WNDCLASSW wc {};
            wc.lpfnWndProc = proc;
            wc.hInstance = GetModuleHandleW(nullptr);
            wc.lpszClassName = L"VXCoreLayer";
            RegisterClassW(&wc);
            return L"VXCoreLayer";
        }();
        // transparent to the mouse unless it is meant to be clicked (then only its transparent pixels let clicks through)
        hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | (click ? 0 : WS_EX_TRANSPARENT) | (top ? WS_EX_TOPMOST : 0), cls, L"VX Core",
                               WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
        if (hwnd != nullptr) SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR) this);
        mem = CreateCompatibleDC(nullptr);
    }
    ~Impl()
    {
        release();
        if (hwnd != nullptr) DestroyWindow(hwnd);
        if (bmp != nullptr) DeleteObject(bmp);
        if (mem != nullptr) DeleteDC(mem);
    }

    static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l)
    {
        auto* self = (Impl*) GetWindowLongPtrW(h, GWLP_USERDATA);
        if (m == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
        if (m == WM_LBUTTONDOWN && self != nullptr && self->click) { self->click((int) (short) LOWORD(l), (int) (short) HIWORD(l)); return 0; }
        return DefWindowProcW(h, m, w, l);
    }

    void show(const juce::Image& img, int x, int y)
    {
        const int w = img.getWidth(), h = img.getHeight();
        if (hwnd == nullptr || mem == nullptr || w <= 0 || h <= 0) return;
        if (bmp == nullptr || w != bw || h != bh)  // the bitmap is kept between frames: only a new size makes a new one
        {
            if (bmp != nullptr) { SelectObject(mem, oldBmp); DeleteObject(bmp); }
            BITMAPINFO bi {};
            bi.bmiHeader = { sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB };  // top-down rows
            bmp = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
            if (bmp == nullptr || bits == nullptr) { bmp = nullptr; return; }
            oldBmp = SelectObject(mem, bmp);
            bw = w; bh = h;
        }
        const juce::Image::BitmapData d(img, juce::Image::BitmapData::readOnly);  // premultiplied BGRA, as Windows wants
        for (int row = 0; row < h; ++row) std::memcpy(static_cast<juce::uint8*>(bits) + (size_t) row * (size_t) w * 4, d.getLinePointer(row), (size_t) w * 4);
        POINT src { 0, 0 }, dst { x, y };
        SIZE size { w, h };
        BLENDFUNCTION blend { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
        UpdateLayeredWindow(hwnd, nullptr, &dst, &size, mem, &src, 0, &blend, ULW_ALPHA);
        if (!visible) { visible = true; ShowWindow(hwnd, SW_SHOWNOACTIVATE); raise(); }
    }
    void hide() { visible = false; if (hwnd != nullptr) ShowWindow(hwnd, SW_HIDE); }
    // the taskbar is topmost too: clicking it puts it above us, so we are lifted back now and then
    void raise() { if (hwnd != nullptr && visible) SetWindowPos(hwnd, topmost ? HWND_TOPMOST : HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); }
    void toBottom() { SetWindowPos(hwnd, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); }

    juce::Rectangle<int> reserveTop(int height)
    {
        APPBARDATA ab { sizeof ab };
        ab.hWnd = hwnd;
        if (!bar) { ab.uCallbackMessage = WM_APP + 1; SHAppBarMessage(ABM_NEW, &ab); bar = true; }
        ab.uEdge = ABE_TOP;
        ab.rc = { 0, 0, GetSystemMetrics(SM_CXSCREEN), height };
        SHAppBarMessage(ABM_QUERYPOS, &ab);
        ab.rc.bottom = ab.rc.top + height;
        SHAppBarMessage(ABM_SETPOS, &ab);
        return { (int) ab.rc.left, (int) ab.rc.top, (int) (ab.rc.right - ab.rc.left), (int) (ab.rc.bottom - ab.rc.top) };
    }
    void release()
    {
        if (!bar) return;
        APPBARDATA ab { sizeof ab };
        ab.hWnd = hwnd;
        SHAppBarMessage(ABM_REMOVE, &ab);
        bar = false;
    }

    HWND hwnd = nullptr;
    HDC mem = nullptr;
    HBITMAP bmp = nullptr;
    HGDIOBJ oldBmp = nullptr;
    void* bits = nullptr;
    int bw = 0, bh = 0;
    bool topmost, visible = false, bar = false;
    std::function<void(int, int)> click;
};
#else
// shortcut: on Linux builds a JUCE desktop component stands in for the layered window, for the UI check only
struct Layered::Impl : juce::Component
{
    Impl(bool, bool click)
    {
        static int count = 0;
        index = count++;
        setOpaque(false);
        addToDesktop((click ? 0 : juce::ComponentPeer::windowIgnoresMouseClicks) | juce::ComponentPeer::windowIsTemporary);
    }
    void show(const juce::Image& img, int x, int y)
    {
        image = img;
        const auto dump = juce::SystemStats::getEnvironmentVariable(dumpName, {});  // UI check: the last picture as a file
        if (dump.isNotEmpty()) if (auto out = juce::File(dump + "-" + juce::String(index) + ".png").createOutputStream()) { out->setPosition(0); out->truncate(); juce::PNGImageFormat().writeImageToStream(img, *out); }
        setBounds(x, y, img.getWidth(), img.getHeight());
        setVisible(true);
        repaint();
    }
    void hide() { setVisible(false); }
    void toBottom() { toBack(); }
    void paint(juce::Graphics& g) override { g.drawImageAt(image, 0, 0); }
    void mouseDown(const juce::MouseEvent& e) override { if (click) click(e.x, e.y); }
    juce::Image image;
    std::function<void(int, int)> click;
    const char* dumpName = "VXCORE_LAYER_PNG";
    int index = 0;  // one file per window: <name>-<creation order>.png
};
#endif

#if JUCE_WINDOWS
juce::Image Layered::grab(int x, int y, int w, int h)
{
    juce::Image img(juce::Image::ARGB, juce::jmax(1, w), juce::jmax(1, h), true, juce::SoftwareImageType());
    BITMAPINFO bi {};
    bi.bmiHeader = { sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB };
    void* bits = nullptr;
    HDC screen = GetDC(nullptr), mem = CreateCompatibleDC(screen);
    HBITMAP bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (bmp != nullptr && bits != nullptr && w > 0 && h > 0)
    {
        auto old = SelectObject(mem, bmp);
        BitBlt(mem, 0, 0, w, h, screen, x, y, SRCCOPY);  // no CAPTUREBLT: layered windows (our glass) are left out
        SelectObject(mem, old);
        const juce::Image::BitmapData d(img, juce::Image::BitmapData::writeOnly);
        for (int row = 0; row < h; ++row)
        {
            auto* src = static_cast<const juce::uint8*>(bits) + (size_t) row * (size_t) w * 4;
            auto* dst = d.getLinePointer(row);
            std::memcpy(dst, src, (size_t) w * 4);
            for (int i = 0; i < w; ++i) dst[i * 4 + 3] = 255;  // screen pixels carry no alpha
        }
    }
    if (bmp != nullptr) DeleteObject(bmp);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
    return img;
}
#else
juce::Image Layered::grab(int x, int, int w, int h)
{
    // shortcut: Linux has no taskbar to copy; coloured squares stand in for the app icons in the UI check
    juce::Image img(juce::Image::ARGB, juce::jmax(1, w), juce::jmax(1, h), true, juce::SoftwareImageType());
    juce::Graphics g(img);
    g.fillAll(juce::Colour(0xff1d1b22));
    const juce::Colour c[] { juce::Colour(0xff5865f2), juce::Colour(0xffe8453c), juce::Colour(0xff1db954), juce::Colour(0xfff5b301), juce::Colour(0xff2aa7ff) };
    for (int i = 0; i < 5; ++i)
    {
        const float cx = (float) (660 + 48 * i + 24 - x), s = (float) h * 0.62f;
        g.setColour(c[i]);
        g.fillRoundedRectangle(cx - s / 2, (float) h / 2 - s / 2, s, s, s * 0.22f);
    }
    return img;
}
#endif

Layered::Layered(bool topmost, bool clickable) : impl(std::make_unique<Impl>(topmost, clickable)) {}
Layered::~Layered() = default;
void Layered::show(const juce::Image& image, int x, int y) { impl->show(image, x, y); }
void Layered::hide() { impl->hide(); }
void Layered::toBottom() { impl->toBottom(); }
void Layered::onClick(std::function<void(int, int)> f) { impl->click = std::move(f); }
#if JUCE_WINDOWS
void Layered::raise() { impl->raise(); }
juce::Rectangle<int> Layered::reserveTop(int height) { return impl->reserveTop(height); }
void Layered::release() { impl->release(); }
#else
void Layered::raise() {}
juce::Rectangle<int> Layered::reserveTop(int height) { return { 0, 0, 1600, height }; }  // the Linux stand-in has no work area to shrink
void Layered::release() {}
#endif
