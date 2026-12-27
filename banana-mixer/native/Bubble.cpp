#include "Bubble.h"

#if JUCE_WINDOWS
 #define NOMINMAX
 #include <windows.h>
 #include <shellapi.h>
#endif

namespace vv
{
#if JUCE_WINDOWS
struct Overlay::Window
{
    Window()
    {
        static const wchar_t* cls = []
        {
            WNDCLASSW wc {};
            wc.lpfnWndProc = DefWindowProcW;
            wc.hInstance = GetModuleHandleW(nullptr);
            wc.lpszClassName = L"VisxeurOverlay";
            RegisterClassW(&wc);
            return L"VisxeurOverlay";
        }();
        hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, cls, L"",
                               WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    }
    ~Window() { if (hwnd != nullptr) DestroyWindow(hwnd); }

    // Copies the picture (premultiplied BGRA, like Windows wants) into a DIB and hands it to the window
    void draw(const juce::Image& image, juce::Point<int> corner, float opacity)
    {
        const int w = image.getWidth(), h = image.getHeight();
        if (hwnd == nullptr || w <= 0) return;
        BITMAPINFO bi {};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = w;
        bi.bmiHeader.biHeight = -h;  // top-down rows
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        HDC desk = GetDC(nullptr), mem = CreateCompatibleDC(desk);
        HBITMAP bmp = CreateDIBSection(desk, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (bmp != nullptr && bits != nullptr)
        {
            const juce::Image::BitmapData d(image, juce::Image::BitmapData::readOnly);
            for (int y = 0; y < h; ++y) std::memcpy(static_cast<juce::uint8*>(bits) + (size_t) y * (size_t) w * 4, d.getLinePointer(y), (size_t) w * 4);
            auto old = SelectObject(mem, bmp);
            POINT src { 0, 0 }, dst { corner.x, corner.y };
            SIZE size { w, h };
            BLENDFUNCTION blend { AC_SRC_OVER, 0, (BYTE) juce::jlimit(0, 255, juce::roundToInt(opacity * 255.0f)), AC_SRC_ALPHA };
            UpdateLayeredWindow(hwnd, desk, &dst, &size, mem, &src, 0, &blend, ULW_ALPHA);
            SelectObject(mem, old);
        }
        if (bmp != nullptr) DeleteObject(bmp);
        DeleteDC(mem);
        ReleaseDC(nullptr, desk);
        if (std::exchange(shown, true)) return;
        ShowWindow(hwnd, SW_SHOWNOACTIVATE);
        SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }

    HWND hwnd = nullptr;
    bool shown = false;
};

juce::Rectangle<int> frontArea()
{
    MONITORINFO mi {};
    mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(MonitorFromWindow(GetForegroundWindow(), MONITOR_DEFAULTTOPRIMARY), &mi)) return {};
    return { (int) mi.rcMonitor.left, (int) mi.rcMonitor.top, (int) (mi.rcMonitor.right - mi.rcMonitor.left), (int) (mi.rcMonitor.bottom - mi.rcMonitor.top) };
}

bool nobodyHere(int minutes)
{
    LASTINPUTINFO last { sizeof(LASTINPUTINFO), 0 };
    QUERY_USER_NOTIFICATION_STATE st {};
    return GetLastInputInfo(&last) && GetTickCount() - last.dwTime >= (DWORD) minutes * 60000
        && SUCCEEDED(SHQueryUserNotificationState(&st)) && (st == QUNS_ACCEPTS_NOTIFICATIONS || st == QUNS_QUIET_TIME || st == QUNS_NOT_PRESENT);
}
#else
bool nobodyHere(int) { return std::getenv("VISXEUR_NOBODY") != nullptr; }

// Linux builds (tests only): a transparent JUCE window
struct Overlay::Window : juce::Component
{
    Window()
    {
        setInterceptsMouseClicks(false, false);
        setAlwaysOnTop(true);
        addToDesktop(juce::ComponentPeer::windowIsTemporary | juce::ComponentPeer::windowIgnoresMouseClicks | juce::ComponentPeer::windowIgnoresKeyPresses);
    }
    void draw(const juce::Image& i, juce::Point<int> corner, float opacity)
    {
        image = i;
        alpha = opacity;
        setBounds(corner.x, corner.y, i.getWidth(), i.getHeight());
        setVisible(true);
        repaint();
    }
    void paint(juce::Graphics& g) override { g.setOpacity(alpha); g.drawImageAt(image, 0, 0); }
    juce::Image image;
    float alpha = 1.0f;
};
juce::Rectangle<int> frontArea() { return juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()->totalArea; }
#endif

Overlay::Overlay() = default;
Overlay::~Overlay() = default;
void Overlay::hide() { window.reset(); }
void Overlay::show(const juce::Image& image, juce::Point<int> corner, float opacity)
{
    if (window == nullptr) window = std::make_unique<Window>();
    window->draw(image, corner, opacity);
}
}

namespace ui
{
static double ms() { return juce::Time::getMillisecondCounterHiRes(); }

void Bubble::say(juce::Colour colour, const Draw& draw, const juce::String& line, double forMs)
{
    stay = forMs;
    const auto screen = vv::frontArea();
    const float k = juce::jlimit(1.0f, 2.2f, (float) screen.getHeight() / 1080.0f), h = 46.0f * k;
    const auto f = font(15.0f * k, true);
    const int shade = juce::roundToInt(10.0f * k), w = juce::roundToInt(juce::GlyphArrangement::getStringWidth(f, line) + 74.0f * k);
    image = juce::Image(juce::Image::ARGB, w + 2 * shade, juce::roundToInt(h) + 2 * shade, true, juce::SoftwareImageType());
    juce::Graphics g(image);
    auto r = image.getBounds().toFloat().reduced((float) shade);
    juce::Path pill;
    pill.addRoundedRectangle(r, h * 0.5f);
    juce::DropShadow(juce::Colours::black.withAlpha(0.45f), shade, { 0, juce::roundToInt(2.0f * k) }).drawForPath(g, pill);
    g.setColour(juce::Colour(0xf2121419));
    g.fillPath(pill);
    const auto dot = r.removeFromLeft(h).reduced(7.0f * k);
    g.setColour(colour);
    g.fillEllipse(dot);
    draw(g, dot.reduced(6.5f * k));
    g.setColour(text);
    g.setFont(f);
    g.drawText(line, r.withTrimmedLeft(4.0f * k), juce::Justification::centredLeft, false);
    corner = { screen.getCentreX() - image.getWidth() / 2, screen.getY() + juce::roundToInt((float) screen.getHeight() * 0.045f) };
    // Already there: the new line takes the place of the old one, without coming in again
    since = isTimerRunning() ? ms() - 160.0 : ms();
    startTimer(15);
}

void Bubble::timerCallback()
{
    constexpr double in = 160, out = 220;
    const double t = ms() - since;
    if (t >= in + stay + out) { stopTimer(); overlay.hide(); image = {}; return; }
    const float a = t < in ? (float) (t / in) : t < in + stay ? 1.0f : (float) (1.0 - (t - in - stay) / out), ease = a * (2.0f - a);
    overlay.show(image, corner.translated(0, juce::roundToInt((ease - 1.0f) * 14.0f)), ease);
    startTimer(t >= in && t < in + stay ? juce::jmax(15, (int) (in + stay - t)) : 15);  // still in between: nothing runs
}
}
