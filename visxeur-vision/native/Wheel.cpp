#include "Wheel.h"

#if JUCE_WINDOWS
 #define NOMINMAX
 #include <windows.h>
#endif

namespace vv
{
#if JUCE_WINDOWS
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

#else
// Linux builds (tests only): a transparent JUCE window, and the pointer
struct MousePush::Sink { juce::Point<float> pointer = juce::Desktop::getMousePosition().toFloat(); };
juce::Point<float> MousePush::take()
{
    const auto now = juce::Desktop::getMousePosition().toFloat();
    return now - std::exchange(sink->pointer, now);
}
#endif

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
}
