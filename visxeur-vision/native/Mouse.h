#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>

// Razer mice: their DPI, polling rate and battery, asked of the mouse itself. The 90 bytes it understands, without JUCE (tested in tests/filter_test.cpp)
namespace vv
{
using MouseBytes = std::array<uint8_t, 90>;
struct MouseAsk { uint8_t group, id, size; std::array<uint8_t, 7> args {}; };  // id: 0x80 and up reads

inline uint8_t mouseSum(const MouseBytes& b) { uint8_t x = 0; for (int i = 2; i < 88; ++i) x ^= b[(size_t) i]; return x; }

inline MouseBytes mouseBytes(const MouseAsk& a)
{
    MouseBytes b {};
    b[1] = 0x1f;  // this family of mice answers to that number
    b[5] = a.size; b[6] = a.group; b[7] = a.id;
    std::copy(a.args.begin(), a.args.end(), b.begin() + 8);
    b[88] = mouseSum(b);
    return b;
}

enum class MouseSaid { done, busy, refused, asleep, notOurs };
inline MouseSaid mouseSaid(const MouseAsk& a, const MouseBytes& b)
{
    if (b[6] != a.group || b[7] != a.id || b[88] != mouseSum(b)) return MouseSaid::notOurs;  // the answer to another program's question
    return b[0] == 2 ? MouseSaid::done : b[0] <= 1 ? MouseSaid::busy : b[0] == 4 ? MouseSaid::asleep : MouseSaid::refused;
}

static constexpr int kDpiLow = 100, kDpiHigh = 30000;
inline int dpiFrom(int wanted) { return std::clamp((wanted + 25) / 50 * 50, kDpiLow, kDpiHigh); }
inline MouseAsk askDpi() { return { 0x04, 0x85, 7 }; }  // the one in use, not the one it wakes up with
inline MouseAsk giveDpi(int dpi)
{
    const auto hi = (uint8_t) (dpi >> 8), lo = (uint8_t) (dpi & 255);
    return { 0x04, 0x05, 7, { 1, hi, lo, hi, lo } };
}
inline int dpiIn(const MouseBytes& b) { return b[9] << 8 | b[10]; }
inline MouseAsk askHz() { return { 0x00, 0x85, 1 }; }
inline MouseAsk giveHz(int hz) { return { 0x00, 0x05, 1, { (uint8_t) (hz == 1000 ? 1 : hz == 500 ? 2 : 8) } }; }
inline int hzIn(const MouseBytes& b) { return b[8] == 1 ? 1000 : b[8] == 2 ? 500 : b[8] == 8 ? 125 : 0; }
inline MouseAsk askBattery() { return { 0x07, 0x80, 2 }; }
inline MouseAsk askCharging() { return { 0x07, 0x84, 2 }; }
inline int batteryIn(const MouseBytes& b) { return (b[9] * 100 + 127) / 255; }

// DeathAdder V3 Pro, by cable then by its receiver, both versions. shortcut: the only mouse a player could try it on, add the others once one of them is at hand
inline bool mouseKnown(int product) { return product == 0xb6 || product == 0xb7 || product == 0xc2 || product == 0xc3; }

struct MouseNow
{
    enum State { none, other, asleep, here };  // other: a Razer device whose language is not known here
    State state = none;
    int dpi = 0, hz = 0, battery = -1;  // 0 or -1: it did not say
    bool charging = false;
};

// They wait for the mouse, up to half a second: never from the window's own thread
MouseNow readMouse();
bool setMouseDpi(int dpi);  // true: the mouse says it is at that DPI now
bool setMouseHz(int hz);
}
