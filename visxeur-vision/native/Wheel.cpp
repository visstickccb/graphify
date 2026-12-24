#include "Wheel.h"

#if JUCE_WINDOWS
 #define NOMINMAX
 #include <windows.h>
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
            wc.lpszClassName = L"VXOpticOverlay";
            RegisterClassW(&wc);
            return L"VXOpticOverlay";
        }();
        hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, cls, L"VX Optic",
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

struct MousePush::Sink
{
    Sink()
    {
        static const wchar_t* cls = []
        {
            WNDCLASSW wc {};
            wc.lpfnWndProc = proc;
            wc.hInstance = GetModuleHandleW(nullptr);
            wc.lpszClassName = L"VXOpticMouse";
            RegisterClassW(&wc);
            return L"VXOpticMouse";
        }();
        hwnd = CreateWindowExW(0, cls, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, GetModuleHandleW(nullptr), nullptr);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR) this);
        RAWINPUTDEVICE mouse { 1, 2, RIDEV_INPUTSINK, hwnd };
        RegisterRawInputDevices(&mouse, 1, sizeof(mouse));
        GetCursorPos(&pointer);
    }
    ~Sink()
    {
        RAWINPUTDEVICE mouse { 1, 2, RIDEV_REMOVE, nullptr };
        RegisterRawInputDevices(&mouse, 1, sizeof(mouse));
        DestroyWindow(hwnd);
    }

    static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l)
    {
        RAWINPUT in;
        UINT size = sizeof(in);
        auto* self = (Sink*) GetWindowLongPtrW(h, GWLP_USERDATA);
        if (m == WM_INPUT && self != nullptr && GetRawInputData((HRAWINPUT) l, RID_INPUT, &in, &size, sizeof(RAWINPUTHEADER)) != (UINT) -1
            && in.header.dwType == RIM_TYPEMOUSE && (in.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) == 0)
        {
            self->x += in.data.mouse.lLastX;
            self->y += in.data.mouse.lLastY;
        }
        return DefWindowProcW(h, m, w, l);
    }

    HWND hwnd = nullptr;
    LONG x = 0, y = 0;
    POINT pointer {};
};

// Without a mouse of its own (remote desktop, pen tablet), the way the pointer went
juce::Point<float> MousePush::take()
{
    POINT now = sink->pointer;
    GetCursorPos(&now);
    const auto was = std::exchange(sink->pointer, now);
    const juce::Point<float> raw((float) std::exchange(sink->x, 0), (float) std::exchange(sink->y, 0));
    return raw.isOrigin() ? juce::Point<float>((float) (now.x - was.x), (float) (now.y - was.y)) : raw;
}

juce::Rectangle<int> frontArea()
{
    MONITORINFO mi {};
    mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(MonitorFromWindow(GetForegroundWindow(), MONITOR_DEFAULTTOPRIMARY), &mi)) return {};
    return { (int) mi.rcMonitor.left, (int) mi.rcMonitor.top, (int) (mi.rcMonitor.right - mi.rcMonitor.left), (int) (mi.rcMonitor.bottom - mi.rcMonitor.top) };
}
#else
// Linux builds (tests only): a transparent JUCE window, and the pointer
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
struct MousePush::Sink { juce::Point<float> pointer = juce::Desktop::getMousePosition().toFloat(); };
juce::Point<float> MousePush::take()
{
    const auto now = juce::Desktop::getMousePosition().toFloat();
    return now - std::exchange(sink->pointer, now);
}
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

MousePush::MousePush() : sink(std::make_unique<Sink>()) {}
MousePush::~MousePush() = default;
}

namespace ui
{
static juce::Image canvas(int w, int h) { return juce::Image(juce::Image::ARGB, w, h, true, juce::SoftwareImageType()); }
static double ms() { return juce::Time::getMillisecondCounterHiRes(); }

void Wheel::open(std::vector<Deed> list, int vk)
{
    if (isOpen()) return;
    deeds = std::move(list);
    deeds.resize((size_t) kSlices);
    key = vk;
    hot = -1;
    way = {};
    look = {};
    look.grow = opacity = 0.0f;
    screen = vv::frontArea();
    const int side = juce::jlimit(340, 900, juce::roundToInt((float) screen.getHeight() * 0.46f));
    image = canvas(side, side);
    push = std::make_unique<vv::MousePush>();
    since = ms();
    startTimer(15);
}

void Wheel::timerCallback()
{
    constexpr float reach = 130.0f, dead = 45.0f;  // mouse steps: about a centimetre to pick, so the view hardly turns
    const auto corner = screen.getCentre() - juce::Point<int>(image.getWidth() / 2, image.getHeight() / 2);
    if (isOpen())
    {
        way += push->take();
        if (const float length = way.getDistanceFromOrigin(); length > reach) way *= reach / length;
        hot = vv::sliceAt(way.x, way.y, kSlices, dead);
        if (hot >= 0 && deeds[(size_t) hot].id.isEmpty()) hot = -1;
        if (!vv::keyHeld(key))
        {
            push.reset();
            if (hot >= 0 && onPick) onPick(deeds[(size_t) hot].id);  // now: what follows is only the wheel going away
        }
    }
    if (!isOpen())
    {
        opacity -= 0.14f;
        if (opacity > 0.0f) { overlay.show(image, corner, opacity); return; }
        stopTimer();
        overlay.hide();
        image = {};
        return;
    }
    // Shown after a moment: a quick push picks blind, without a flash over the game
    if (ms() - since < 90.0) return;
    const bool growing = look.grow < 1.0f;
    if (growing)
    {
        opacity = juce::jmin(1.0f, opacity + 0.14f);
        look.grow = opacity * (2.0f - opacity);
    }
    if (!look.step(hot, way / reach, 0.016f) && !growing) return;
    image.clear(image.getBounds());
    {
        juce::Graphics g(image);
        drawWheel(g, image.getBounds().toFloat(), deeds, look, hot);
    }
    overlay.show(image, corner, opacity);
}

void Bubble::say(const Deed& about, const juce::String& line, double forMs)
{
    stay = forMs;
    const auto screen = vv::frontArea();
    const float k = juce::jlimit(1.0f, 2.2f, (float) screen.getHeight() / 1080.0f), h = 46.0f * k;
    const auto f = font(15.0f * k, true);
    const int shade = juce::roundToInt(10.0f * k), w = juce::roundToInt(juce::GlyphArrangement::getStringWidth(f, line) + 74.0f * k);
    image = canvas(w + 2 * shade, juce::roundToInt(h) + 2 * shade);
    juce::Graphics g(image);
    auto r = image.getBounds().toFloat().reduced((float) shade);
    juce::Path pill;
    pill.addRoundedRectangle(r, h * 0.5f);
    juce::DropShadow(juce::Colours::black.withAlpha(0.45f), shade, { 0, juce::roundToInt(2.0f * k) }).drawForPath(g, pill);
    g.setColour(juce::Colour(0xf2121419));
    g.fillPath(pill);
    const auto dot = r.removeFromLeft(h).reduced(7.0f * k);
    g.setColour(about.colour);
    g.fillEllipse(dot);
    drawDeed(g, about, dot.reduced(6.5f * k), dark);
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
