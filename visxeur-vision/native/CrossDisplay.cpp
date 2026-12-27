#include "CrossDisplay.h"
#include <cstring>

#if JUCE_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace aim
{
// ---------------------------------------------------------------- Drawing

namespace
{
// White silhouette of the crosshair, every line `grow` pixels wider on each side (grow > 0 gives the outline).
// Arms are whole-pixel rectangles so the usual cross stays sharp; the round and diagonal shapes are antialiased.
// inner, outer: the parts to draw, as the outer lines have an opacity of their own
void silhouette(juce::Graphics& g, const Values& v, float zoom, int grow, int R, bool inner, bool outside)
{
    const int s = (int) std::lround(v[shape]);
    g.setColour(juce::Colours::white);
    const int t = std::max(1, (int) std::lround(v[thickness] * zoom));
    const float len = v[size] * zoom, gp = v[gap] * zoom, gw = (float) grow;
    const float c = t % 2 == 0 ? (float) R : (float) R + 0.5f;  // even lines centre on a pixel edge, odd ones on a pixel
    auto arms = [&](float thick, float sideways, float upDown, float open)
    {
        const int w = std::max(1, (int) std::lround(thick * zoom)), a = R - w / 2;  // a: first row (or column) of the line
        const float m = w % 2 == 0 ? (float) R : (float) R + 0.5f, o = open * zoom;
        const int lo = (int) std::floor(m - o), hi = o <= 0.0f ? lo : (int) std::ceil(m + o);  // no gap: the arms meet in the middle
        if (const float l = sideways * zoom; l > 0.0f)
            for (auto [x0, x1] : { std::pair((int) std::floor(m - o - l), lo), std::pair(hi, (int) std::ceil(m + o + l)) }) g.fillRect(x0 - grow, a - grow, x1 - x0 + 2 * grow, w + 2 * grow);
        if (const float l = upDown * zoom; l > 0.0f)
            for (auto [y0, y1] : { std::pair((int) std::floor(m - o - l), lo), std::pair(hi, (int) std::ceil(m + o + l)) })
                if (s != 3 || y0 == hi) g.fillRect(a - grow, y0 - grow, w + 2 * grow, y1 - y0 + 2 * grow);  // T: no top arm
    };
    auto disc = [&](float diameter) { const float r = diameter * 0.5f + gw; g.fillEllipse(c - r, c - r, 2 * r, 2 * r); };
    if (outside) arms(v[outThickness], v[outSize], upright(v, outSize, outTall), v[outGap]);
    if (!inner) return;
    switch (s)
    {
        case 6:  // square, the line centred on its edge like the ring
        {
            juce::Path p;
            p.addRectangle(c - len, c - len, 2 * len, 2 * len);
            g.strokePath(p, juce::PathStrokeType((float) t + 2 * gw, juce::PathStrokeType::mitered));
            break;
        }
        case 7:  // diamond
        {
            juce::Path p;
            p.addQuadrilateral(c, c - len, c + len, c, c, c + len, c - len, c);
            g.strokePath(p, juce::PathStrokeType((float) t + 2 * gw, juce::PathStrokeType::mitered));
            break;
        }
        case 1: disc(std::max(2.0f, len * 0.5f)); break;  // point
        case 2: g.drawEllipse(c - len, c - len, 2 * len, 2 * len, (float) t + 2 * gw); break;  // ring
        case 4:  // X
            for (int sx : { -1, 1 })
                for (int sy : { -1, 1 })
                {
                    const float k = 0.70710678f;
                    g.drawLine(c + sx * gp * k, c + sy * gp * k, c + sx * (gp + len) * k, c + sy * (gp + len) * k, (float) t + 2 * gw);
                }
            break;
        case 5:  // chevron, pointing up
        {
            juce::Path p;
            p.startNewSubPath(c - len * 0.8f, c + len * 0.3f);
            p.lineTo(c, c - len * 0.5f);
            p.lineTo(c + len * 0.8f, c + len * 0.3f);
            g.strokePath(p, juce::PathStrokeType((float) t + 2 * gw, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));
            break;
        }
        default: arms(v[thickness], v[size], upright(v, size, tall), v[gap]); break;  // cross, T
    }
    if (v[dot] > 0.0f && s != 1) disc(std::max(1.0f, v[dot] * zoom));
}
}

juce::Image& customImage()
{
    static juce::Image img;
    return img;
}

juce::Image render(const Values& v0, float zoom, float extra)
{
    auto v = v0;
    if ((int) std::lround(v[shape]) == imageShape && !customImage().isValid()) v[shape] = 0;
    const int R = (int) std::ceil((float) radius(v) * zoom), side = 2 * R + 1;
    if ((int) std::lround(v[shape]) == imageShape)  // own picture: fitted in the square, with the opacity
    {
        juce::Image out(juce::Image::ARGB, side, side, true, juce::SoftwareImageType());
        juce::Graphics g(out);
        g.setOpacity(v[opacity] / 100.0f);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        const float box = 2.0f * v[size] * zoom;
        g.drawImageWithin(customImage(), (int) std::lround(R - box / 2), (int) std::lround(R - box / 2), (int) std::lround(box), (int) std::lround(box),
                          juce::RectanglePlacement::centred);
        return out;
    }
    v[gap] += extra;  // the spread opens the arms; R above was sized for the widest spread
    v[outGap] += extra;
    const bool two = outer(v);
    const int grow = (int) std::lround(v[outline] * zoom);
    auto layer = [&](int wider, bool inner, bool outside)
    {
        juce::Image i(juce::Image::SingleChannel, side, side, true, juce::SoftwareImageType());
        juce::Graphics g(i);
        silhouette(g, v, zoom, wider, R, inner, outside);
        return i;
    };
    const auto body = layer(0, true, false), edge = layer(grow, true, two), beyond = two ? layer(0, false, true) : body;

    // Blend: the colour where the crosshair is, the black outline only around it (never under it, so a
    // see-through crosshair does not show its outline through)
    const auto colour = juce::Colour::fromHSV(v[hue] / 360.0f, v[saturation] / 100.0f, v[brightness] / 100.0f, 1.0f);
    const float mainAlpha = v[opacity] / 100.0f, farAlpha = two ? v[outOpacity] / 100.0f : 0.0f, edgeAlpha = grow > 0 ? v[outlineOpacity] / 100.0f : 0.0f;
    juce::Image out(juce::Image::ARGB, side, side, true, juce::SoftwareImageType());
    juce::Image::BitmapData m(body, juce::Image::BitmapData::readOnly), e(edge, juce::Image::BitmapData::readOnly), f(beyond, juce::Image::BitmapData::readOnly),
        o(out, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < side; ++y)
        for (int x = 0; x < side; ++x)
        {
            const float am = m.getPixelColour(x, y).getFloatAlpha(), ae = e.getPixelColour(x, y).getFloatAlpha(), af = two ? f.getPixelColour(x, y).getFloatAlpha() : 0.0f;
            const float seen = std::max(am * mainAlpha, af * farAlpha), a = seen + std::max(0.0f, ae - std::max(am, af)) * edgeAlpha;
            if (a <= 0.0f) { o.setPixelColour(x, y, juce::Colours::transparentBlack); continue; }
            const float k = seen / a;  // share of the colour, the rest is the black outline
            o.setPixelColour(x, y, juce::Colour::fromFloatRGBA(colour.getFloatRed() * k, colour.getFloatGreen() * k,
                                                               colour.getFloatBlue() * k, std::min(1.0f, a)));
        }
    return out;
}

// ---------------------------------------------------------------- Overlay windows

#if JUCE_WINDOWS
// A plain Win32 layered window fed with UpdateLayeredWindow: per-pixel alpha, always on top, click-through,
// never focused, no taskbar button. Physical pixels (the app is per-monitor DPI aware), so the image is drawn 1:1.
struct Display::Overlay
{
    Overlay()
    {
        static const wchar_t* cls = []
        {
            WNDCLASSW wc {};
            wc.lpfnWndProc = DefWindowProcW;
            wc.hInstance = GetModuleHandleW(nullptr);
            wc.lpszClassName = L"VXCrossOverlay";
            RegisterClassW(&wc);
            return L"VXCrossOverlay";
        }();
        hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, cls, L"VX Cross",
                               WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    }
    ~Overlay() { if (hwnd != nullptr) DestroyWindow(hwnd); }

    void place(const vv::Monitor& m, const Values& v, int extra)
    {
        image = render(v, 1.0f, (float) extra);
        pos = { m.x + m.width / 2 + (int) v[offsetX] - image.getWidth() / 2, m.y + m.height / 2 + (int) v[offsetY] - image.getHeight() / 2 };
        repaint();
        setVisible(true);
        raise();
    }

    // Copies the image (premultiplied BGRA, like Windows wants) into a DIB and hands it to the window
    void repaint()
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
        HDC screen = GetDC(nullptr), mem = CreateCompatibleDC(screen);
        HBITMAP bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (bmp != nullptr && bits != nullptr)
        {
            const juce::Image::BitmapData d(image, juce::Image::BitmapData::readOnly);
            for (int y = 0; y < h; ++y) std::memcpy(static_cast<juce::uint8*>(bits) + (size_t) y * (size_t) w * 4, d.getLinePointer(y), (size_t) w * 4);
            auto old = SelectObject(mem, bmp);
            POINT src { 0, 0 }, dst { pos.x, pos.y };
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
    void raise() { SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); }

    HWND hwnd = nullptr;
    juce::Image image;
    juce::Point<int> pos;
};
#else
// Linux builds (tests only): a transparent JUCE window
struct Display::Overlay : juce::Component
{
    Overlay()
    {
        setOpaque(false);
        setInterceptsMouseClicks(false, false);
        setWantsKeyboardFocus(false);
        setAlwaysOnTop(true);
    }

    void place(const vv::Monitor& m, const Values& v, int extra)
    {
        image = render(v, 1.0f, (float) extra);
        const int side = image.getWidth();
        const juce::Rectangle<int> physical(m.x + m.width / 2 + (int) v[offsetX] - side / 2,
                                            m.y + m.height / 2 + (int) v[offsetY] - side / 2, side, side);
        if (!isOnDesktop())
            addToDesktop(juce::ComponentPeer::windowIsTemporary | juce::ComponentPeer::windowIgnoresMouseClicks
                         | juce::ComponentPeer::windowIgnoresKeyPresses);
        setBounds(juce::Desktop::getInstance().getDisplays().physicalToLogical(physical));
        setVisible(true);
        raise();
        repaint();
    }

    void raise() { toFront(false); }

    void paint(juce::Graphics& g) override
    {
        g.setImageResamplingQuality(juce::Graphics::lowResamplingQuality);  // 1:1 at 100 % scaling; nearest pixel otherwise
        g.drawImage(image, getLocalBounds().toFloat());
    }

    juce::Image image;
};
#endif

Display::Display() = default;
Display::~Display() { off(); }

void Display::apply(const Values& v, const juce::StringArray& devices)
{
    on = true;
    current = v;
    const auto all = vv::monitors();
    for (auto it = windows.begin(); it != windows.end();)
        it = devices.contains(it->first) ? std::next(it) : windows.erase(it);
    for (auto& m : all)
    {
        if (!devices.contains(m.device)) continue;
        auto& w = windows[m.device];
        if (w == nullptr) w = std::make_unique<Overlay>();
        w->place(m, v, extraNow);
        w->setVisible(!hiddenNow);
    }
}

void Display::off()
{
    windows.clear();
    on = false;
    extraNow = 0;
    hiddenNow = false;
}

void Display::keep()
{
    for (auto& [d, w] : windows) w->raise();
}

void Display::dynamic(int extra, bool hidden)
{
    if (extra != extraNow)
    {
        extraNow = extra;
        const auto img = render(current, 1.0f, (float) extra);  // one small image for every screen
        for (auto& [d, w] : windows) { w->image = img; w->repaint(); }
    }
    if (hidden != hiddenNow)
    {
        hiddenNow = hidden;
        for (auto& [d, w] : windows) w->setVisible(!hidden);
    }
}
}
