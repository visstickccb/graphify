#include "Layered.h"
#include <cstring>

#if JUCE_WINDOWS
#define NOMINMAX
#include <windows.h>

struct Layered::Impl
{
    explicit Impl(bool top) : topmost(top)
    {
        static const wchar_t* cls = []
        {
            WNDCLASSW wc {};
            wc.lpfnWndProc = DefWindowProcW;
            wc.hInstance = GetModuleHandleW(nullptr);
            wc.lpszClassName = L"VXCoreLayer";
            RegisterClassW(&wc);
            return L"VXCoreLayer";
        }();
        hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | (top ? WS_EX_TOPMOST : 0), cls, L"VX Core",
                               WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    }
    ~Impl() { if (hwnd != nullptr) DestroyWindow(hwnd); }

    void show(const juce::Image& img, int x, int y)
    {
        const int w = img.getWidth(), h = img.getHeight();
        if (hwnd == nullptr || w <= 0 || h <= 0) return;
        BITMAPINFO bi {};
        bi.bmiHeader = { sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB };  // top-down rows
        void* bits = nullptr;
        HDC screen = GetDC(nullptr), mem = CreateCompatibleDC(screen);
        HBITMAP bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (bmp != nullptr && bits != nullptr)
        {
            const juce::Image::BitmapData d(img, juce::Image::BitmapData::readOnly);  // premultiplied BGRA, as Windows wants
            for (int row = 0; row < h; ++row) std::memcpy(static_cast<juce::uint8*>(bits) + (size_t) row * (size_t) w * 4, d.getLinePointer(row), (size_t) w * 4);
            auto old = SelectObject(mem, bmp);
            POINT src { 0, 0 }, dst { x, y };
            SIZE size { w, h };
            BLENDFUNCTION blend { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
            UpdateLayeredWindow(hwnd, screen, &dst, &size, mem, &src, 0, &blend, ULW_ALPHA);
            SelectObject(mem, old);
        }
        if (bmp != nullptr) DeleteObject(bmp);
        DeleteDC(mem);
        ReleaseDC(nullptr, screen);
        ShowWindow(hwnd, SW_SHOWNOACTIVATE);
        // the taskbar is topmost too: clicking it puts it above us, so the glass is lifted back each time it is drawn
        SetWindowPos(hwnd, topmost ? HWND_TOPMOST : HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
    void hide() { ShowWindow(hwnd, SW_HIDE); }
    void toBottom() { SetWindowPos(hwnd, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); }

    HWND hwnd = nullptr;
    bool topmost;
};
#else
// shortcut: on Linux builds a JUCE desktop component stands in for the layered window, for the UI check only
struct Layered::Impl : juce::Component
{
    explicit Impl(bool) { setOpaque(false); addToDesktop(juce::ComponentPeer::windowIgnoresMouseClicks | juce::ComponentPeer::windowIsTemporary); }
    void show(const juce::Image& img, int x, int y)
    {
        image = img;
        const auto dump = juce::SystemStats::getEnvironmentVariable("VXCORE_LAYER_PNG", {});  // UI check: the last picture as a file
        if (dump.isNotEmpty()) if (auto out = juce::File(dump).createOutputStream()) { out->setPosition(0); out->truncate(); juce::PNGImageFormat().writeImageToStream(img, *out); }
        setBounds(x, y, img.getWidth(), img.getHeight());
        setVisible(true);
        repaint();
    }
    void hide() { setVisible(false); }
    void toBottom() { toBack(); }
    void paint(juce::Graphics& g) override { g.drawImageAt(image, 0, 0); }
    juce::Image image;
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

Layered::Layered(bool topmost) : impl(std::make_unique<Impl>(topmost)) {}
Layered::~Layered() = default;
void Layered::show(const juce::Image& image, int x, int y) { impl->show(image, x, y); }
void Layered::hide() { impl->hide(); }
void Layered::toBottom() { impl->toBottom(); }
