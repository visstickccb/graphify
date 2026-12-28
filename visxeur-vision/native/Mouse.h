#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <initializer_list>
#include <map>
#include <string>
#include <vector>

// The player's mouse: its DPI, polling rate and battery, asked of the mouse itself. What each brand understands, without JUCE or Windows
// (tested in tests/filter_test.cpp against tests/fake_mice.h). Razer: 90 bytes. Logitech: HID++ 2.0, where the mouse says what it can do
namespace vv
{
struct MouseNow
{
    enum State { none, other, asleep, here };  // other: a mouse whose language is not known here
    State state = none;
    std::string name;
    int dpi = 0, dpiLow = 100, dpiHigh = 30000;
    int hz = 0, battery = -1;  // 0 or -1: it did not say
    std::vector<int> rates;
    bool charging = false;
    bool keeps = true;      // what we set stays in it, even unplugged
    bool profile = false;   // Logitech: it follows the profile stored inside it
    bool led = false;       // Logitech: it has such profiles, and listens to the PC instead
};

// They wait for the mouse, up to a few seconds with a receiver that has several: never from the window's own thread
MouseNow readMouse();
int setMouseDpi(int dpi);      // the DPI the mouse says it has now, the nearest it can do; 0 when it refused
bool setMouseHz(int hz);
bool leadMouse(bool ours);     // Logitech: listen to the PC, or go back to its own profile

enum class MouseSaid { done, busy, refused, asleep, nobody, notOurs };

class Mouse
{
public:
    virtual ~Mouse() = default;
    virtual MouseNow::State meet() = 0;  // first of all
    virtual void tell(MouseNow&) = 0;
    virtual int putDpi(int) = 0;  // the same, 0 when refused
    virtual bool putHz(int) = 0;
    virtual bool lead(bool) { return false; }
};

static constexpr int kDpiLow = 100, kDpiHigh = 30000;
inline int dpiFrom(int wanted, int high = kDpiHigh) { return std::clamp((wanted + 25) / 50 * 50, kDpiLow, high); }

// ---- Razer

using MouseBytes = std::array<uint8_t, 90>;
struct MouseAsk { uint8_t group, id, size; std::array<uint8_t, 7> args {}; };  // id: 0x80 and up reads

inline uint8_t mouseSum(const MouseBytes& b) { uint8_t x = 0; for (int i = 2; i < 88; ++i) x ^= b[(size_t) i]; return x; }

// number: each family of mice answers to its own, 0x1f for the recent ones
inline MouseBytes mouseBytes(const MouseAsk& a, uint8_t number = 0x1f)
{
    MouseBytes b {};
    b[1] = number;
    b[5] = a.size; b[6] = a.group; b[7] = a.id;
    std::copy(a.args.begin(), a.args.end(), b.begin() + 8);
    b[88] = mouseSum(b);
    return b;
}

inline MouseSaid mouseSaid(const MouseAsk& a, const MouseBytes& b)
{
    if (b[6] != a.group || b[7] != a.id || b[88] != mouseSum(b)) return MouseSaid::notOurs;  // the answer to another program's question
    return b[0] == 2 ? MouseSaid::done : b[0] <= 1 ? MouseSaid::busy : b[0] == 4 ? MouseSaid::asleep : MouseSaid::refused;
}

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
// The mice above 1000 Hz count otherwise, and want to be told twice
inline MouseAsk askFastHz() { return { 0x00, 0xc0, 1 }; }
inline MouseAsk giveFastHz(int hz, uint8_t turn) { return { 0x00, 0x40, 2, { turn, (uint8_t) (8000 / std::max(125, hz)) } }; }
inline int fastHzIn(const MouseBytes& b) { return b[9] > 0 && b[9] <= 0x40 && (b[9] & (b[9] - 1)) == 0 ? 8000 / b[9] : 0; }
inline MouseAsk askBattery() { return { 0x07, 0x80, 2 }; }
inline MouseAsk askCharging() { return { 0x07, 0x84, 2 }; }
inline int batteryIn(const MouseBytes& b) { return (b[9] * 100 + 127) / 255; }

// The highest DPI of the models known by their USB number, 0 for the others: those are asked all the same
inline int razerTop(int product)
{
    static const std::map<int, std::vector<int>> all {
        { 5000, { 0x5b } }, { 6400, { 0x2f, 0x39, 0x24, 0x25, 0x65, 0x6e, 0x71, 0x98 } }, { 7200, { 0x62, 0x6a, 0x6b } },
        { 8200, { 0x32, 0x34, 0x3e, 0x3f, 0x40, 0x48 } }, { 8500, { 0x8a, 0x8c, 0xa1 } }, { 10000, { 0x43 } }, { 12000, { 0x9a } }, { 14000, { 0x9c } },
        { 16000, { 0x44, 0x45, 0x46, 0x4c, 0x50, 0x53, 0x59, 0x5a, 0x5c, 0x60, 0x64, 0x67, 0x6c, 0x6f, 0x70, 0x72, 0x73, 0x77, 0x78, 0x80, 0x83 } },
        { 18000, { 0x94, 0x95, 0x96 } }, { 20000, { 0x7a, 0x7b, 0x7c, 0x7d, 0x84, 0x85, 0x86, 0x88, 0x8d, 0x8f, 0x90, 0x91 } },
        { 26000, { 0x99, 0xaa, 0xab } }, { 30000, { 0x9e, 0x9f, 0xa5, 0xa6, 0xb0, 0xb2, 0xb3, 0xb4, 0xb6, 0xb7, 0xb8, 0xc2, 0xc3 } } };
    for (auto& [top, products] : all) if (std::find(products.begin(), products.end(), product) != products.end()) return top;
    return 0;
}

class Razer : public Mouse
{
public:
    using Talk = std::function<MouseSaid(const MouseAsk&, uint8_t number, MouseBytes& back)>;
    Razer(int p, Talk t) : product(p), talk(std::move(t)) {}

    MouseNow::State meet() override
    {
        static std::map<int, uint8_t> known;  // under Mouse.cpp's lock
        std::vector<uint8_t> numbers { 0x1f, 0x3f, 0xff };
        bool asleep = razerTop(product) > 0;
        if (const auto it = known.find(product); it != known.end()) { numbers = { it->second }; asleep = true; }
        for (const auto n : numbers)
        {
            const auto said = talk(askDpi(), n, b);
            if (said == MouseSaid::done && dpiIn(b) >= kDpiLow) { known[product] = number = n; return MouseNow::here; }
            asleep |= said == MouseSaid::asleep;
        }
        return asleep ? MouseNow::asleep : MouseNow::other;
    }

    void tell(MouseNow& now) override
    {
        if (ask(askDpi())) now.dpi = dpiIn(b);
        now.dpiHigh = top();
        now.hz = hz();
        if (now.hz > 0) now.rates = fast ? std::vector<int> { 125, 500, 1000, 2000, 4000, 8000 } : std::vector<int> { 125, 500, 1000 };
        if (ask(askBattery()) && b[9] > 0) now.battery = batteryIn(b);  // one with a cable only refuses, or says 0
        if (now.battery > 0 && ask(askCharging())) now.charging = b[9] == 1;
    }

    int putDpi(int wanted) override
    {
        const int dpi = dpiFrom(wanted, top());
        if (ask(askDpi()) && dpiIn(b) == dpi) return dpi;
        return ask(giveDpi(dpi)) && ask(askDpi()) && dpiIn(b) == dpi ? dpi : 0;
    }

    bool putHz(int wanted) override
    {
        if (hz() == wanted) return true;
        if (!fast) return ask(giveHz(wanted)) && hz() == wanted;
        const bool one = ask(giveFastHz(wanted, 0)), two = ask(giveFastHz(wanted, 1));
        return (one || two) && hz() == wanted;
    }

private:
    bool ask(const MouseAsk& a) { return talk(a, number, b) == MouseSaid::done; }
    int top() const { const int t = razerTop(product); return t > 0 ? t : kDpiHigh; }
    int hz()
    {
        fast = product == 0x91 || product == 0x9e || product == 0x9f || product == 0xb2 || product == 0xb3;
        if (!fast && ask(askHz()) && hzIn(b) > 0) return hzIn(b);
        fast = ask(askFastHz()) && fastHzIn(b) > 0;
        return fast ? fastHzIn(b) : 0;
    }
    int product;
    Talk talk;
    uint8_t number = 0x1f;
    bool fast = false;
    MouseBytes b {};
};

// ---- Logitech

using LogiBytes = std::array<uint8_t, 20>;  // report 0x11, which of the receiver's devices, which feature, what of it and who asks, its values
inline LogiBytes logiBytes(uint8_t device, uint8_t feature, uint8_t what, const std::vector<uint8_t>& values = {})
{
    LogiBytes b {};
    b[0] = 0x11; b[1] = device; b[2] = feature; b[3] = (uint8_t) (what << 4 | 0x0b);
    std::copy_n(values.begin(), std::min<size_t>(values.size(), 16), b.begin() + 4);
    return b;
}

inline MouseSaid logiSaid(const LogiBytes& a, const LogiBytes& b)
{
    if (b[1] != a[1] && b[1] != (a[1] ^ 0xff)) return MouseSaid::notOurs;  // over Bluetooth it answers as the opposite
    if (b[0] == 0x11 && b[2] == a[2] && b[3] == a[3]) return MouseSaid::done;
    if (b[3] != a[2] || b[4] != a[3]) return MouseSaid::notOurs;
    if (b[2] == 0xff) return MouseSaid::refused;
    if (b[0] != 0x10 || b[2] != 0x8f) return MouseSaid::notOurs;
    return b[5] == 8 ? MouseSaid::nobody : b[5] == 9 || b[5] == 4 ? MouseSaid::asleep : MouseSaid::refused;  // the receiver, about a device it cannot reach
}

struct DpiRun { int low, high, step; };
// The values a mouse can take, two bytes each: "400, 800, 0" or "100, 0xe000 + a step, 25600, 0"
inline std::vector<DpiRun> dpiRuns(const std::vector<uint8_t>& b)
{
    std::vector<DpiRun> out;
    auto at = [&](size_t i) { return i + 1 < b.size() ? b[i] << 8 | b[i + 1] : 0; };
    for (size_t i = 0; at(i) != 0; i += 2)
    {
        const int v = at(i);
        if (v >> 13 != 7) { out.push_back({ v, v, 1 }); continue; }
        const int step = v & 0x1fff, last = at(i + 2);
        if (out.empty() || step == 0 || last <= out.back().high) return {};
        out.push_back({ out.back().high, last, step });
        i += 2;
    }
    return out;
}
inline int dpiNear(const std::vector<DpiRun>& runs, int wanted)
{
    int best = 0;
    for (auto& r : runs)
    {
        const int in = std::clamp(wanted, r.low, r.high), v = std::min(r.high, r.low + (in - r.low + r.step / 2) / r.step * r.step);
        if (best == 0 || std::abs(v - wanted) < std::abs(best - wanted)) best = v;
    }
    return best;
}

// A cell's voltage, for the mice that say nothing else
inline int chargeAt(int millivolts)
{
    static constexpr int at[][2] { { 3500, 0 }, { 3671, 10 }, { 3751, 30 }, { 3811, 50 }, { 3922, 70 }, { 4186, 100 } };
    for (int i = 1; i < 6; ++i)
        if (millivolts < at[i][0]) return std::max(0, at[i - 1][1] + (millivolts - at[i - 1][0]) * (at[i][1] - at[i - 1][1]) / (at[i][0] - at[i - 1][0]));
    return 100;
}

class Logi : public Mouse
{
public:
    using Talk = std::function<MouseSaid(const LogiBytes&, LogiBytes& back)>;
    Logi(int product, Talk t) : receiver((product & 0xff00) == 0xc500), talk(std::move(t)) {}

    MouseNow::State meet() override
    {
        bool asleep = false;
        for (int d = receiver ? 1 : 0xff; d <= (receiver ? 6 : 0xff); ++d)  // a receiver has up to six devices: the mouse is the one with a DPI
        {
            device = (uint8_t) d;
            has.clear();
            const auto said = ask(0, 1, { 0, 0, 0x5a });
            asleep |= said == MouseSaid::asleep;
            if (said == MouseSaid::done && b[4] >= 2 && b[6] == 0x5a && (feature(wide) || feature(plain))) return MouseNow::here;
        }
        return asleep ? MouseNow::asleep : MouseNow::other;
    }

    void tell(MouseNow& now) override
    {
        now.keeps = false;
        now.name = name();
        now.dpi = dpi();
        if (const auto all = runs(); !all.empty()) { now.dpiLow = all.front().low; now.dpiHigh = all.back().high; }
        now.hz = hz();
        now.rates = rates();
        battery(now);
        if (call(profiles, 2)) { now.profile = b[4] == 1; now.led = b[4] == 2; }
    }

    int putDpi(int wanted) override
    {
        const int n = dpiNear(runs(), wanted);
        if (n == 0 || dpi() == n) return n;
        const auto hi = (uint8_t) (n >> 8), lo = (uint8_t) (n & 255);
        if (!feature(wide)) return call(plain, 3, { 0, hi, lo }) && dpi() == n ? n : 0;
        if (!call(wide, 1, { 0 })) return 0;
        const bool both = b[6] & 1, lifts = b[6] & 2;
        if (!call(wide, 5, { 0 })) return 0;
        const uint8_t lift = lifts ? b[13] : 0;  // how high it still sees the mat: given back as it was
        return call(wide, 6, { 0, hi, lo, both ? hi : (uint8_t) 0, both ? lo : (uint8_t) 0, lift }) && dpi() == n ? n : 0;
    }

    bool putHz(int wanted) override
    {
        if (hz() == wanted) return true;
        if (!feature(fastRate)) return wanted > 0 && call(rate, 2, { (uint8_t) (1000 / wanted) }) && hz() == wanted;
        for (uint8_t i = 0; i < 7; ++i) if (125 << i == wanted) return call(fastRate, 3, { i }) && hz() == wanted;
        return false;
    }

    bool lead(bool ours) override
    {
        const uint8_t mode = ours ? 2 : 1;
        return call(profiles, 1, { mode }) && call(profiles, 2) && b[4] == mode;
    }

private:
    static constexpr int title = 0x0005, level = 0x1000, volts = 0x1001, charge = 0x1004, plain = 0x2201, wide = 0x2202, rate = 0x8060, fastRate = 0x8061, profiles = 0x8100;

    MouseSaid ask(uint8_t index, uint8_t what, const std::vector<uint8_t>& values = {}) { return talk(logiBytes(device, index, what, values), b); }
    uint8_t feature(int id)  // where this mouse keeps it, 0 when it has not
    {
        if (const auto it = has.find(id); it != has.end()) return it->second;
        const uint8_t at = ask(0, 0, { (uint8_t) (id >> 8), (uint8_t) (id & 255) }) == MouseSaid::done ? b[4] : 0;
        return has[id] = at;
    }
    bool call(int id, uint8_t what, const std::vector<uint8_t>& values = {}) { const auto at = feature(id); return at != 0 && ask(at, what, values) == MouseSaid::done; }
    int word(size_t i) const { return b[i] << 8 | b[i + 1]; }

    int dpi()
    {
        if (!(feature(wide) ? call(wide, 5, { 0 }) : call(plain, 2, { 0 }))) return 0;
        return word(5) > 0 ? word(5) : word(7);
    }
    std::vector<DpiRun> runs()
    {
        std::vector<uint8_t> all;
        if (!feature(wide)) { if (call(plain, 1, { 0 })) all.assign(b.begin() + 5, b.end()); return dpiRuns(all); }
        for (uint8_t page = 0; page < 20 && call(wide, 2, { 0, 0, page }); ++page)
        {
            all.insert(all.end(), b.begin() + 7, b.end());
            if (b[18] == 0 && b[19] == 0) break;
        }
        return dpiRuns(all);
    }
    int hz()
    {
        if (feature(fastRate)) return call(fastRate, 2) && b[4] < 7 ? 125 << b[4] : 0;
        return call(rate, 1) && b[4] > 0 ? 1000 / b[4] : 0;
    }
    std::vector<int> rates()
    {
        std::vector<int> out;
        if (feature(fastRate)) { if (call(fastRate, 1)) for (int i = 0; i < 7; ++i) if (word(4) >> i & 1) out.push_back(125 << i); return out; }
        if (call(rate, 0)) for (const int ms : { 8, 4, 2, 1 }) if (b[4] >> (ms - 1) & 1) out.push_back(1000 / ms);
        return out;
    }
    void battery(MouseNow& now)
    {
        auto state = [&](uint8_t s) { now.charging = s >= 1 && s <= 4; };
        if (call(charge, 1)) { now.battery = b[4] > 0 ? b[4] : b[5] & 8 ? 90 : b[5] & 4 ? 50 : b[5] & 2 ? 20 : 5; state(b[6]); }
        else if (call(level, 0)) { if (b[4] > 0) now.battery = b[4]; state(b[6]); }
        else if (call(volts, 0)) { now.battery = chargeAt(word(4)); now.charging = b[6] & 0x80; }
    }
    std::string name()
    {
        std::string out;
        const size_t size = call(title, 0) ? std::min<size_t>(b[4], 48) : 0;
        while (out.size() < size && call(title, 1, { (uint8_t) out.size() }))
            for (size_t i = 4; i < 20 && out.size() < size; ++i) out += b[i] >= 32 && b[i] < 127 ? (char) b[i] : ' ';
        return out;
    }

    bool receiver;
    Talk talk;
    uint8_t device = 0xff;
    std::map<int, uint8_t> has;
    LogiBytes b {};
};
}
