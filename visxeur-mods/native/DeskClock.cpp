#include "DeskClock.h"
#include <cstring>

#if JUCE_WINDOWS
#define NOMINMAX
#include <windows.h>
#endif

static juce::Font light(float h)
{
    // Segoe UI Light ships with Windows 10 (DirectWrite lists it as the Light style of Segoe UI)
    return juce::Font(juce::FontOptions().withName("Segoe UI").withStyle("Light").withHeight(h));
}

// Text with extra space between letters, right-aligned on x
static void spaced(juce::Graphics& g, const juce::String& s, juce::Font f, float tracking, float right, float y)
{
    float w = 0;
    for (auto c : s) w += f.getStringWidthFloat(juce::String::charToString(c)) + tracking;
    w -= tracking;
    float x = right - w;
    g.setFont(f);
    for (auto c : s)
    {
        const auto ch = juce::String::charToString(c);
        g.drawSingleLineText(ch, juce::roundToInt(x), juce::roundToInt(y));
        x += f.getStringWidthFloat(ch) + tracking;
    }
}

juce::Image DeskClock::render(juce::Time now, float scale)
{
    static const char* days[] = { "DIMANCHE", "LUNDI", "MARDI", "MERCREDI", "JEUDI", "VENDREDI", "SAMEDI" };
    static const char* months[] = { "JANVIER", u8"FÉVRIER", "MARS", "AVRIL", "MAI", "JUIN", "JUILLET", u8"AOÛT", "SEPTEMBRE", "OCTOBRE", "NOVEMBRE", u8"DÉCEMBRE" };
    const int w = juce::roundToInt(1000 * scale), h = juce::roundToInt(330 * scale);
    juce::Image img(juce::Image::ARGB, w, h, true, juce::SoftwareImageType());
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(scale));
    const float right = 970;
    const auto day = juce::String::fromUTF8(days[now.getDayOfWeek()]);
    const auto date = juce::String(now.getDayOfMonth()).paddedLeft('0', 2) + " " + juce::String::fromUTF8(months[now.getMonth()]) + ", " + juce::String(now.getYear()) + ".";
    const auto time = "- " + now.formatted("%H:%M") + " -";
    for (int pass = 0; pass < 2; ++pass)  // a soft shadow first, so it reads on light wallpapers too
    {
        g.setColour(pass == 0 ? juce::Colours::black.withAlpha(0.35f) : juce::Colours::white.withAlpha(0.95f));
        const float o = pass == 0 ? 3.0f : 0.0f;
        spaced(g, day, light(150), 34, right + o, 150 + o);
        spaced(g, date, light(34), 5, right - 40 + o, 222 + o);
        spaced(g, time, light(34), 5, right - 135 + o, 290 + o);
    }
    return img;
}

#if JUCE_WINDOWS
// Win32 layered window fed with UpdateLayeredWindow (per-pixel alpha), click-through, never focused, kept at the bottom
struct DeskClock::Window
{
    Window()
    {
        static const wchar_t* cls = []
        {
            WNDCLASSW wc {};
            wc.lpfnWndProc = DefWindowProcW;
            wc.hInstance = GetModuleHandleW(nullptr);
            wc.lpszClassName = L"VXCoreClock";
            RegisterClassW(&wc);
            return L"VXCoreClock";
        }();
        hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, cls, L"VX Core",
                               WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    }
    ~Window() { if (hwnd != nullptr) DestroyWindow(hwnd); }

    void draw()
    {
        RECT work {};
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);  // main screen, physical pixels (the app is DPI aware)
        const auto img = render(juce::Time::getCurrentTime(), (float) GetDpiForWindow(hwnd) / 96.0f);
        const int w = img.getWidth(), h = img.getHeight();
        BITMAPINFO bi {};
        bi.bmiHeader = { sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB };
        void* bits = nullptr;
        HDC screen = GetDC(nullptr), mem = CreateCompatibleDC(screen);
        HBITMAP bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (bmp != nullptr && bits != nullptr)
        {
            const juce::Image::BitmapData d(img, juce::Image::BitmapData::readOnly);  // premultiplied BGRA, as Windows wants
            for (int y = 0; y < h; ++y) std::memcpy(static_cast<juce::uint8*>(bits) + (size_t) y * (size_t) w * 4, d.getLinePointer(y), (size_t) w * 4);
            auto old = SelectObject(mem, bmp);
            POINT src { 0, 0 }, dst { work.right - w, work.top + h / 6 };
            SIZE size { w, h };
            BLENDFUNCTION blend { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
            UpdateLayeredWindow(hwnd, screen, &dst, &size, mem, &src, 0, &blend, ULW_ALPHA);
            SelectObject(mem, old);
        }
        if (bmp != nullptr) DeleteObject(bmp);
        DeleteDC(mem);
        ReleaseDC(nullptr, screen);
    }

    void setVisible(bool on) { ShowWindow(hwnd, on ? SW_SHOWNOACTIVATE : SW_HIDE); }
    void lower() { SetWindowPos(hwnd, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); }
    HWND hwnd = nullptr;
};
#else
// shortcut: on Linux builds a JUCE desktop component stands in for the layered window, for the UI check only
struct DeskClock::Window : juce::Component
{
    Window()
    {
        setOpaque(false);
        addToDesktop(juce::ComponentPeer::windowIgnoresMouseClicks | juce::ComponentPeer::windowIsTemporary);
    }
    void draw()
    {
        image = render(juce::Time::getCurrentTime(), 1.0f);
        const auto dump = juce::SystemStats::getEnvironmentVariable("VXCORE_CLOCK_PNG", {});  // UI check: the clock picture as a file
        if (dump.isNotEmpty()) if (auto out = juce::File(dump).createOutputStream()) { out->setPosition(0); out->truncate(); juce::PNGImageFormat().writeImageToStream(image, *out); }
        const auto area = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()->userArea;
        setBounds(area.getRight() - image.getWidth(), area.getY() + image.getHeight() / 6, image.getWidth(), image.getHeight());
        repaint();
    }
    void paint(juce::Graphics& g) override { g.drawImageAt(image, 0, 0); }
    void lower() { toBack(); }
    juce::Image image;
};
#endif

DeskClock::DeskClock() = default;
DeskClock::~DeskClock() = default;

void DeskClock::show(bool on)
{
    if (!on) { window = nullptr; lastMinute = -1; return; }
    if (window == nullptr) window = std::make_unique<Window>();
    tick();
    window->setVisible(true);
}

void DeskClock::tick()
{
    if (window == nullptr) return;
    const auto now = juce::Time::getCurrentTime();
    const int minute = now.getHours() * 60 + now.getMinutes();
    if (minute != lastMinute) { lastMinute = minute; window->draw(); }
    window->lower();
}
