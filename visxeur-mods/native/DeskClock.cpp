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

// Where the clock goes: top right of the main screen's work area, a little in from the edge
static juce::Point<int> spot(const juce::Image& img, float scale)
{
#if JUCE_WINDOWS
    RECT work {};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);  // physical pixels (the app is DPI aware)
    return { (int) work.right - img.getWidth() - juce::roundToInt(70 * scale), (int) work.top + img.getHeight() / 6 };
#else
    const auto area = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()->userArea;
    return { area.getRight() - img.getWidth() - juce::roundToInt(70 * scale), area.getY() + img.getHeight() / 6 };
#endif
}

static float screenScale()
{
#if JUCE_WINDOWS
    HDC dc = GetDC(nullptr);
    const float s = (float) GetDeviceCaps(dc, LOGPIXELSX) / 96.0f;
    ReleaseDC(nullptr, dc);
    return s;
#else
    return 1.0f;
#endif
}

DeskClock::DeskClock() = default;
DeskClock::~DeskClock() = default;

void DeskClock::show(bool on)
{
    if (!on) { window = nullptr; lastMinute = -1; return; }
    if (window == nullptr) window = std::make_unique<Layered>(false);
    tick();
}

void DeskClock::tick()
{
    if (window == nullptr) return;
    const auto now = juce::Time::getCurrentTime();
    const int minute = now.getHours() * 60 + now.getMinutes();
    if (minute == lastMinute) return;
    lastMinute = minute;
    const float scale = screenScale();
    const auto img = render(now, scale);
    const auto at = spot(img, scale);
    window->show(img, at.x, at.y);
}
