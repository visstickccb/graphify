#include "TopBar.h"
#include "Mods.h"
#include <cmath>
#include <cstdlib>

#if JUCE_WINDOWS
#define NOMINMAX
#include <windows.h>
#endif

namespace
{

float screenScale()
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

juce::String dateText(juce::Time t)
{
    static const char* days[] = { "dim.", "lun.", "mar.", "mer.", "jeu.", "ven.", "sam." };
    static const char* months[] = { "janv.", "févr.", "mars", "avr.", "mai", "juin", "juil.", "août", "sept.", "oct.", "nov.", "déc." };
    return juce::String::fromUTF8(days[t.getDayOfWeek()]) + " " + juce::String(t.getDayOfMonth()) + " " + juce::String::fromUTF8(months[t.getMonth()])
         + "   " + juce::String(t.getHours()).paddedLeft('0', 2) + ":" + juce::String(t.getMinutes()).paddedLeft('0', 2);
}

// previous (0), play or pause (1), next (2): drawn, so there is no icon font to ship
void glyph(juce::Graphics& g, int what, bool playing, juce::Rectangle<float> r)
{
    juce::Path p;
    const auto c = r.getCentre();
    const float u = r.getHeight() * 0.28f;
    if (what == 1 && !playing) p.addTriangle(c.x - u * 0.7f, c.y - u, c.x - u * 0.7f, c.y + u, c.x + u, c.y);
    else if (what == 1) { p.addRoundedRectangle(c.x - u * 0.85f, c.y - u, u * 0.62f, u * 2, u * 0.15f); p.addRoundedRectangle(c.x + u * 0.23f, c.y - u, u * 0.62f, u * 2, u * 0.15f); }
    else
    {
        const float d = what == 0 ? -1.0f : 1.0f;
        p.addTriangle(c.x - d * u * 0.9f, c.y - u * 0.9f, c.x - d * u * 0.9f, c.y + u * 0.9f, c.x + d * u * 0.1f, c.y);
        p.addTriangle(c.x + d * u * 0.1f, c.y - u * 0.9f, c.x + d * u * 0.1f, c.y + u * 0.9f, c.x + d * u * 1.1f, c.y);
        p.addRectangle(c.x + d * u * 1.1f - (d < 0 ? 0 : u * 0.22f), c.y - u * 0.9f, u * 0.22f, u * 1.8f);
    }
    g.fillPath(p);
}

// sound (4), network (5), battery (6): outlines in the bar's colour, the battery filled to its level
void sysGlyph(juce::Graphics& g, int what, int level, juce::Rectangle<float> r)
{
    const auto c = r.getCentre();
    const float u = r.getHeight() * 0.26f, line = juce::jmax(1.2f, u * 0.22f);
    juce::Path p;
    if (what == 4)
    {
        p.addRectangle(c.x - u * 1.1f, c.y - u * 0.4f, u * 0.5f, u * 0.8f);
        p.addTriangle(c.x - u * 0.6f, c.y - u * 0.4f, c.x - u * 0.6f, c.y + u * 0.4f, c.x + u * 0.1f, c.y);
        p.addTriangle(c.x - u * 0.6f, c.y - u * 0.4f, c.x + u * 0.1f, c.y - u, c.x + u * 0.1f, c.y + u);
        g.fillPath(p);
        juce::Path w;
        w.addCentredArc(c.x + u * 0.2f, c.y, u * 0.6f, u * 0.6f, 0, 0.6f, 2.55f, true);
        w.addCentredArc(c.x + u * 0.2f, c.y, u * 1.05f, u * 1.05f, 0, 0.6f, 2.55f, true);
        g.strokePath(w, juce::PathStrokeType(line, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    else if (what == 5)
    {
        const float by = c.y + u * 0.85f;
        for (float k : { 0.55f, 1.05f, 1.55f }) p.addCentredArc(c.x, by, u * k, u * k, 0, -0.75f, 0.75f, true);
        g.strokePath(p, juce::PathStrokeType(line, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.fillEllipse(c.x - line, by - line, line * 2, line * 2);
    }
    else
    {
        const juce::Rectangle<float> body(c.x - u * 1.2f, c.y - u * 0.6f, u * 2.1f, u * 1.2f);
        g.drawRoundedRectangle(body, u * 0.25f, line * 0.8f);
        g.fillRect(body.getRight() + line * 0.4f, c.y - u * 0.25f, line, u * 0.5f);
        g.fillRoundedRectangle(body.reduced(line * 1.3f).withWidth((body.getWidth() - line * 2.6f) * juce::jlimit(0, 100, level) / 100.0f), u * 0.1f);
    }
}

int batteryLevel()  // -1: no battery (a desktop PC)
{
#if JUCE_WINDOWS
    SYSTEM_POWER_STATUS s {};
    if (!GetSystemPowerStatus(&s) || (s.BatteryFlag & 128) || s.BatteryLifePercent > 100) return -1;
    return s.BatteryLifePercent;
#else
    return std::getenv("VXCORE_FAKE_DOCK") ? 76 : -1;
#endif
}
}

TopBar::TopBar() : scale(screenScale()) {}

TopBar::~TopBar()
{
    *alive = false;
    vmedia::stop();
    bar.release();
}

void TopBar::show(bool wanted)
{
    if (wanted == on) return;
    on = wanted;
    if (!on)
    {
        vmedia::stop();
        away.stopTimer();
        cardOpen = false;
        bar.hide();
        card.hide();
        bar.release();
        track = {};
        return;
    }
    spot = bar.reserveTop(juce::roundToInt(30 * scale));
    bar.onClick([this](int x, int y) { clickBar(x, y); });
    card.onClick([this](int x, int y) { clickCard(x, y); });
    lastMinute = -1;
    tick();
    // the callback comes from another thread: it only posts, and does nothing once the bar is gone
    vmedia::start([this, alive = alive](const vmedia::Track& t) { juce::MessageManager::callAsync([this, alive, t] { if (*alive && on) setTrack(t); }); });
}

void TopBar::setAccent(juce::Colour a, juce::Colour b)
{
    accentA = a;
    accentB = b;
    if (!on || hidden) return;
    drawBar();
    if (cardOpen) drawCard();
}

void TopBar::setHidden(bool h)
{
    hidden = h;
    if (!on) return;
    if (hidden) { bar.hide(); card.hide(); }
    else { lastMinute = -1; tick(); if (cardOpen) drawCard(); }
}

void TopBar::tick()
{
    if (!on || hidden) return;
    const auto now = juce::Time::getCurrentTime();
    const int minute = now.getHours() * 60 + now.getMinutes();
    if (minute == lastMinute) return;
    lastMinute = minute;
    drawBar();
}

void TopBar::setTrack(const vmedia::Track& t)
{
    if (t.has == track.has && t.playing == track.playing && t.title == track.title && t.artist == track.artist && t.app == track.app && t.art == track.art) return;
    if (t.art != track.art) cover = t.art.empty() ? juce::Image() : juce::ImageFileFormat::loadFrom(t.art.data(), t.art.size());
    track = t;
    if (!track.has && cardOpen) openCard(false);
    if (hidden) return;
    drawBar();
    if (cardOpen) drawCard();
}

void TopBar::drawBar()
{
    barHits.clear();
    const int w = spot.getWidth(), h = spot.getHeight();
    juce::Image img(juce::Image::ARGB, w, h, true, juce::SoftwareImageType());
    juce::Graphics g(img);
    g.fillAll(juce::Colour(0xe00e0c12));
    g.setColour(juce::Colours::white.withAlpha(0.09f));
    g.fillRect(0, h - 1, w, 1);
    const float fs = 13.0f * scale;
    g.setFont(juce::Font(juce::FontOptions("Segoe UI", fs, juce::Font::bold)));
    g.setColour(juce::Colours::white.withAlpha(0.92f));
    g.drawText(dateText(juce::Time::getCurrentTime()), juce::Rectangle<int>(juce::roundToInt(16 * scale), 0, juce::roundToInt(300 * scale), h), juce::Justification::centredLeft, false);

    // right to left: battery (laptops only, with its level), network, sound; a click opens Windows' own setting
    const int b = juce::roundToInt(28 * scale);
    int x = w - juce::roundToInt(12 * scale) - b;
    g.setFont(juce::Font(juce::FontOptions("Segoe UI", fs, juce::Font::plain)));
    const int level = batteryLevel();
    for (int what : { 6, 5, 4 })
    {
        if (what == 6 && level < 0) continue;
        juce::Rectangle<int> r(x, (h - b) / 2, b, b);
        g.setColour(juce::Colours::white.withAlpha(0.85f));
        sysGlyph(g, what, level, r.toFloat());
        if (what == 6)
        {
            const int tw = juce::roundToInt(34 * scale);
            g.drawText(juce::String(level) + "%", juce::Rectangle<int>(x - tw, 0, tw, h), juce::Justification::centredRight, false);
            r = r.withLeft(x - tw);
            x -= tw;
        }
        barHits.push_back({ r, what });
        x -= b;
    }
    x -= juce::roundToInt(10 * scale);
    if (track.has)
    {
        // then next, play, previous, then the title
        for (int what : { 2, 1, 0 })
        {
            const juce::Rectangle<int> r(x, (h - b) / 2, b, b);
            g.setColour(juce::Colours::white.withAlpha(0.92f));
            glyph(g, what, track.playing, r.toFloat());
            barHits.push_back({ r, what });
            x -= b;
        }
        const int maxW = juce::roundToInt(380 * scale);
        auto label = juce::String::fromUTF8(track.artist.c_str()).isEmpty() ? juce::String::fromUTF8(track.title.c_str())
                   : juce::String::fromUTF8(track.artist.c_str()) + juce::String::fromUTF8(" – ") + juce::String::fromUTF8(track.title.c_str());
        g.setFont(juce::Font(juce::FontOptions("Segoe UI", fs, juce::Font::plain)));
        juce::GlyphArrangement ga;
        ga.addLineOfText(g.getCurrentFont(), label, 0, 0);
        const int tw = juce::jmin(maxW, (int) std::ceil(ga.getBoundingBox(0, -1, true).getWidth()) + juce::roundToInt(30 * scale));
        const juce::Rectangle<int> r(x - tw - juce::roundToInt(6 * scale), 0, tw, h);
        g.setColour(track.playing ? accentB : juce::Colours::white.withAlpha(0.55f));
        g.fillEllipse((float) r.getX() + 4 * scale, h * 0.5f - 3 * scale, 6 * scale, 6 * scale);
        g.setColour(juce::Colours::white.withAlpha(track.playing ? 0.88f : 0.6f));
        g.drawText(label, r.withTrimmedLeft(juce::roundToInt(18 * scale)), juce::Justification::centredLeft, true);
        barHits.push_back({ r, 3 });
    }
    bar.show(img, spot.getX(), spot.getY());
}

void TopBar::drawCard()
{
    cardHits.clear();
    const int w = juce::roundToInt(330 * scale), h = juce::roundToInt(128 * scale), m = juce::roundToInt(10 * scale);
    juce::Image img(juce::Image::ARGB, w + 2 * m, h + 2 * m, true, juce::SoftwareImageType());
    juce::Graphics g(img);
    juce::Rectangle<float> r((float) m, (float) m, (float) w, (float) h);
    g.setColour(juce::Colours::black.withAlpha(0.35f));
    g.fillRoundedRectangle(r.translated(0, 3 * scale), 18 * scale);
    g.setColour(juce::Colour(0xf015131b));
    g.fillRoundedRectangle(r, 18 * scale);
    g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.35f), 0, r.getY(), juce::Colours::white.withAlpha(0.06f), 0, r.getBottom(), false));
    g.drawRoundedRectangle(r.reduced(0.5f), 18 * scale, 1.2f);
    float pad = 18 * scale;
    if (cover.isValid())
    {
        const float side = r.getHeight() - 2 * pad;
        const juce::Rectangle<float> art(r.getX() + pad, r.getY() + pad, side, side);
        juce::Graphics::ScopedSaveState s(g);
        juce::Path clip;
        clip.addRoundedRectangle(art, 10 * scale);
        g.reduceClipRegion(clip);
        g.drawImage(cover, art, juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination);
    }
    if (cover.isValid()) r = r.withTrimmedLeft(r.getHeight() - 2 * pad + 4 * scale);
    auto app = juce::String::fromUTF8(track.app.c_str()).upToLastOccurrenceOf(".exe", false, true);
    g.setFont(juce::Font(juce::FontOptions("Segoe UI", 11.0f * scale, juce::Font::plain)));
    g.setColour(juce::Colours::white.withAlpha(0.5f));
    g.drawText(app.toUpperCase(), juce::Rectangle<float>(r.getX() + pad, r.getY() + 12 * scale, r.getWidth() - 2 * pad, 14 * scale).toNearestInt(), juce::Justification::centredLeft, true);
    g.setFont(juce::Font(juce::FontOptions("Segoe UI", 16.0f * scale, juce::Font::bold)));
    g.setColour(juce::Colours::white);
    g.drawText(juce::String::fromUTF8(track.title.c_str()), juce::Rectangle<float>(r.getX() + pad, r.getY() + 28 * scale, r.getWidth() - 2 * pad, 22 * scale).toNearestInt(), juce::Justification::centredLeft, true);
    g.setFont(juce::Font(juce::FontOptions("Segoe UI", 13.0f * scale, juce::Font::plain)));
    g.setColour(juce::Colours::white.withAlpha(0.6f));
    g.drawText(juce::String::fromUTF8(track.artist.c_str()), juce::Rectangle<float>(r.getX() + pad, r.getY() + 50 * scale, r.getWidth() - 2 * pad, 18 * scale).toNearestInt(), juce::Justification::centredLeft, true);
    // buttons in the middle: the play button is the round one
    const float cy = r.getBottom() - 30 * scale, big = 40 * scale, little = 32 * scale, gap = 18 * scale;
    const float cx = r.getCentreX();
    const juce::Rectangle<float> play(cx - big / 2, cy - big / 2, big, big);
    const juce::Rectangle<float> prev(play.getX() - gap - little, cy - little / 2, little, little), next(play.getRight() + gap, cy - little / 2, little, little);
    g.setGradientFill(juce::ColourGradient(accentA, play.getX(), play.getY(), accentB, play.getRight(), play.getBottom(), false));
    g.fillEllipse(play);
    g.setColour(juce::Colour(0xff0e0c12));
    glyph(g, 1, track.playing, play);
    g.setColour(juce::Colours::white.withAlpha(0.9f));
    glyph(g, 0, true, prev);
    glyph(g, 2, true, next);
    cardHits = { { prev.toNearestInt(), 0 }, { play.toNearestInt(), 1 }, { next.toNearestInt(), 2 } };
    cardSpot = { spot.getRight() - w - 2 * m + juce::roundToInt(6 * scale), spot.getBottom() + juce::roundToInt(2 * scale), w + 2 * m, h + 2 * m };
    card.show(img, cardSpot.getX(), cardSpot.getY());
}

void TopBar::clickBar(int x, int y)
{
    for (auto& hit : barHits)
        if (hit.area.contains(x, y))
        {
            static const char* const pages[] = { "ms-settings:sound", "ms-availablenetworks:", "ms-settings:batterysaver" };
            if (hit.what >= 4) juce::URL(pages[hit.what - 4]).launchInDefaultBrowser();
            else if (hit.what == 3) openCard(!cardOpen);
            else vmedia::command(hit.what);
            return;
        }
    if (cardOpen) openCard(false);
}

void TopBar::clickCard(int x, int y)
{
    for (auto& hit : cardHits)
        if (hit.area.contains(x, y)) { vmedia::command(hit.what); return; }
}

void TopBar::openCard(bool open)
{
    cardOpen = open && track.has;
    awayTicks = 0;
    if (cardOpen) { drawCard(); away.startTimer(400); }
    else { card.hide(); away.stopTimer(); }
}

// The card closes by itself once the mouse has been away from it and the bar for about a second and a half
void TopBar::watchCard()
{
    int x = 0, y = 0;
    const bool got = vm::cursor(x, y);
    const bool inside = got && (spot.contains(x, y) || cardSpot.contains(x, y));
    awayTicks = inside ? 0 : awayTicks + 1;
    if (awayTicks >= 4) openCard(false);
}
