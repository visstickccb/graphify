#pragma once
#include "Wheel.h"
#include "Account.h"
#include "Glass.h"
#include "Icons.h"
#include "Sounds.h"

namespace ui
{
// Seconds played, by day ("2026-12-23") then by game. Kept on this PC only
using Played = std::map<juce::String, std::map<juce::String, int>>;

inline juce::String dayKey(juce::Time t) { return t.formatted("%Y-%m-%d"); }
inline juce::String playTime(int seconds)
{
    const int m = seconds / 60;
    return m < 60 ? juce::String(m) + " min" : juce::String(m / 60) + " h " + juce::String(m % 60).paddedLeft('0', 2);
}

// Seven days up to today, and the total of the seven before
struct Week
{
    struct Day { juce::String name; int seconds = 0; };
    std::array<Day, 7> days;
    std::vector<std::pair<juce::String, int>> games;  // the most played first
    int total = 0, before = 0;

    Week(const Played& played, juce::Time today)
    {
        std::map<juce::String, int> all;
        const auto noon = juce::Time(today.getYear(), today.getMonth(), today.getDayOfMonth(), 12, 0);  // a day is not always 24 h
        for (int back = 13; back >= 0; --back)
        {
            const auto day = noon - juce::RelativeTime::days(back);
            int sum = 0;
            if (const auto it = played.find(dayKey(day)); it != played.end())
                for (auto& [game, s] : it->second) { sum += s; if (back < 7) all[game] += s; }
            if (back >= 7) { before += sum; continue; }
            const char* names[] { "Dim", "Lun", "Mar", "Mer", "Jeu.", "Ven", "Sam" };
            days[(size_t) (6 - back)] = { tx(names[day.getDayOfWeek()]).removeCharacters("."), sum };
            total += sum;
        }
        games.assign(all.begin(), all.end());
        std::sort(games.begin(), games.end(), [](auto& a, auto& b) { return a.second > b.second; });
    }
};

// The recap in a w x h area: the page and the picture to post draw the same thing. grow: 0..1, the bars rise
inline void drawWeek(juce::Graphics& g, juce::Rectangle<float> r, const Week& week, float k, float grow, bool tall)
{
    const float side = tall ? r.getWidth() : (r.getWidth() - 40.0f * k) * 0.54f;
    auto a = r.removeFromLeft(side), b = tall ? a.removeFromBottom(a.getHeight() * 0.5f) : r.withTrimmedLeft(40.0f * k);
    g.setColour(muted);
    g.setFont(font(15.0f * k, true));
    g.drawText(tx("7 DERNIERS JOURS"), a.removeFromTop(22.0f * k), juce::Justification::centredLeft, false);
    g.setColour(text);
    g.setFont(font(64.0f * k, true));
    g.drawText(playTime(juce::roundToInt((float) week.total * grow)), a.removeFromTop(78.0f * k), juce::Justification::centredLeft, false);
    g.setColour(muted);
    g.setFont(font(15.0f * k));
    const int more = week.total - week.before;
    if (week.before > 0) g.drawText((more >= 0 ? "+ " : "- ") + playTime(std::abs(more)) + tx(" par rapport aux 7 jours d'avant"), a.removeFromTop(24.0f * k), juce::Justification::centredLeft, true);
    a.removeFromTop(16.0f * k);

    // One bar a day, the longest one in the accent
    int most = 1;
    for (auto& d : week.days) most = juce::jmax(most, d.seconds);
    const float gap = 12.0f * k, w = (a.getWidth() - 6.0f * gap) / 7.0f, base = a.getBottom() - 30.0f * k, high = base - a.getY() - 26.0f * k;
    for (size_t i = 0; i < 7; ++i)
    {
        const auto& d = week.days[i];
        const float x = a.getX() + (float) i * (w + gap), h = juce::jmax(4.0f * k, high * (float) d.seconds / (float) most * grow);
        g.setColour(d.seconds == most ? cyan : cyan.withAlpha(d.seconds > 0 ? 0.38f : 0.12f));
        g.fillRoundedRectangle(x, base - h, w, h, juce::jmin(8.0f * k, h * 0.5f));
        g.setColour(text.withAlpha(grow));
        g.setFont(font(12.5f * k, true));
        if (d.seconds >= 60) g.drawFittedText(playTime(d.seconds), juce::Rectangle<float>(x - gap * 0.5f, base - h - 24.0f * k, w + gap, 20.0f * k).toNearestInt(), juce::Justification::centred, 1, 0.8f);
        g.setColour(muted);
        g.setFont(font(13.5f * k, true));
        g.drawText(d.name, juce::Rectangle<float>(x - gap * 0.5f, base + 8.0f * k, w + gap, 20.0f * k), juce::Justification::centred, false);
    }

    if (tall) b.removeFromTop(46.0f * k);
    g.setColour(muted);
    g.setFont(font(15.0f * k, true));
    g.drawText(tx("TES JEUX"), b.removeFromTop(22.0f * k), juce::Justification::centredLeft, false);
    b.removeFromTop(14.0f * k);
    for (size_t i = 0; i < juce::jmin<size_t>(5, week.games.size()); ++i)
    {
        const auto& [name, seconds] = week.games[i];
        auto line = b.removeFromTop(62.0f * k);
        auto words = line.removeFromTop(26.0f * k);
        g.setColour(text);
        g.setFont(font(17.0f * k, true));
        g.drawText(playTime(seconds), words, juce::Justification::centredRight, false);
        g.drawText(name, words.withTrimmedRight(110.0f * k), juce::Justification::centredLeft, true);
        auto bar = line.removeFromTop(16.0f * k).withSizeKeepingCentre(line.getWidth(), 8.0f * k);
        g.setColour(juce::Colours::white.withAlpha(0.08f));
        g.fillRoundedRectangle(bar, 4.0f * k);
        g.setColour(cyan.withAlpha(i == 0 ? 1.0f : 0.55f));
        g.fillRoundedRectangle(bar.withWidth(juce::jmax(8.0f * k, bar.getWidth() * (float) seconds / (float) week.games[0].second * grow)), 4.0f * k);
    }
}

// The bottom of every vertical picture: the app's name and where to get it
inline void signPicture(juce::Graphics& g)
{
    drawEye(g, { 90.0f, 1700.0f, 84.0f, 84.0f }, 0.7f, cyan);
    g.setColour(text);
    g.setFont(font(40.0f, true));
    g.drawText("VX OPTIC", 196, 1692, 500, 56, juce::Justification::centredLeft, false);
    g.setColour(muted);
    g.setFont(font(28.0f));
    g.drawText(tx("Gratuit") + juce::String::fromUTF8(" · ") + vx::Account::address(), 196, 1744, 794, 44, juce::Justification::centredLeft, false);
}

// The same, as a vertical picture for a story or TikTok
inline juce::Image weekPicture(const Week& week)
{
    juce::Image out(juce::Image::RGB, 1080, 1920, true, juce::SoftwareImageType());
    juce::Graphics g(out);
    g.setGradientFill({ bg.interpolatedWith(cyan, 0.22f), 0.0f, 0.0f, bg, 0.0f, 1100.0f, false });
    g.fillAll();
    g.setColour(text);
    g.setFont(font(84.0f, true));
    g.drawText(tx("Ma semaine de jeu"), 90, 200, 900, 100, juce::Justification::centredLeft, false);
    drawWeek(g, { 90.0f, 360.0f, 900.0f, 1290.0f }, week, 2.1f, 1.0f, true);
    signPicture(g);
    return out;
}

struct WeekPage : juce::Component
{
    WeekPage(const Played& played, std::function<void(const juce::Image&)> save) : week(played, juce::Time::getCurrentTime())
    {
        styleLabel(title, 28.0f, text, true, juce::Justification::centred);
        title.setText(tx("Ta semaine de jeu"), juce::dontSendNotification);
        styleLabel(sub, 14.5f, muted, false, juce::Justification::centred);
        sub.setText(week.total > 0 ? tx("Compté tout seul quand un jeu est en plein écran. Rien ne quitte ton PC.") : tx("Lance un jeu en plein écran : ton temps se compte tout seul, et reste sur ton PC."), juce::dontSendNotification);
        for (auto* l : { &title, &sub }) addAndMakeVisible(l);
        for (auto* b : { &post, &done }) { momentary(*b); addAndMakeVisible(*b); }
        post.setToggleState(true, juce::dontSendNotification);
        post.setVisible(week.total > 0);
        post.onClick = [this, save] { save(weekPicture(week)); };
        done.onClick = [this] { shut(); };
        setWantsKeyboardFocus(true);
        if (still) grow = 1.0f; else move.start();
    }

    std::function<void()> onClose;
    void shut() { move.stop(); if (onClose) onClose(); }
    bool keyPressed(const juce::KeyPress& k) override { if (k != juce::KeyPress::escapeKey) return false; shut(); return true; }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(bg);
        paintCard(g, card.toFloat());
        if (week.total > 0) { drawWeek(g, card.toFloat().reduced(34.0f, 28.0f), week, 1.0f, easeOut(grow), false); return; }
        drawIcon(g, "pad", card.toFloat().withSizeKeepingCentre(84.0f, 84.0f), muted.withAlpha(0.5f), 1.4f);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(32, 0);
        r = r.withSizeKeepingCentre(juce::jmin(r.getWidth(), 1060), juce::jmin(r.getHeight() - 24, 600));
        title.setBounds(r.removeFromTop(42));
        sub.setBounds(r.removeFromTop(26));
        r.removeFromTop(20);
        auto row = r.removeFromBottom(46).withSizeKeepingCentre(post.isVisible() ? 410 : 200, 46);
        if (post.isVisible()) { post.setBounds(row.removeFromLeft(200)); row.removeFromLeft(10); }
        done.setBounds(row);
        r.removeFromBottom(20);
        card = r;
    }

private:
    const Week week;
    juce::Label title, sub;
    Pill post { tx("Image à poster"), Pill::Look::grad }, done { tx("Fermer") };
    juce::Rectangle<int> card;
    float grow = 0.0f;
    Motion move { *this, [this](float seconds) { grow = juce::jmin(1.0f, grow + seconds / 0.7f); repaint(card); return grow < 1.0f; } };
};
} // namespace ui
