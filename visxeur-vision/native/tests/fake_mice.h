#pragma once
#include "../Mouse.h"
#include <memory>

// Make-believe mice that speak the real ones' bytes: filter_test talks to them, and so does the app on Linux (VXOPTIC_FAKE_MOUSE=<kind>)
namespace vv
{
struct FakeRazer
{
    int dpi = 1600, battery = 186;
    uint8_t rate = 1, number = 0x1f;
    bool asleep = false, fast = false;
    MouseSaid operator()(const MouseAsk& a, uint8_t n, MouseBytes& back)
    {
        const auto b = mouseBytes(a, n);
        back = b;
        back[0] = n != number ? 5 : asleep ? 4 : 2;
        if (n == number)
        {
            if (a.group == 4 && a.id == 0x05) dpi = dpiIn(b);
            if (a.group == 4) { back[9] = back[11] = (uint8_t) (dpi >> 8); back[10] = back[12] = (uint8_t) dpi; }
            if (a.group == 0)
            {
                if (((a.id & 0x7f) == 0x40) != fast) back[0] = 5;
                else if (a.id < 0x80) rate = b[fast ? 9 : 8];
                back[fast ? 9 : 8] = rate;
            }
            if (a.group == 7) { if (battery == 0) back[0] = 5; back[9] = (uint8_t) (a.id == 0x80 ? battery : 0); }
        }
        back[88] = mouseSum(back);
        return mouseSaid(a, back);
    }
};

struct FakeLogi
{
    bool recent = false;  // the languages of a Superlight 2, and a profile inside that keeps the PC out
    uint8_t at = 1;       // its place on the receiver
    bool asleep = false;
    int dpi = 800;
    uint8_t rate = 0, mode = 1;
    std::string title = "G305 Lightspeed";
    MouseSaid operator()(const LogiBytes& a, LogiBytes& back)
    {
        back = a;
        auto fail = [&](uint8_t report, uint8_t kind, uint8_t code) { back = {}; back[0] = report; back[1] = a[1]; back[2] = kind; back[3] = a[2]; back[4] = a[3]; back[5] = code; return logiSaid(a, back); };
        if (a[1] != at) return fail(0x10, 0x8f, 8);
        if (asleep) return fail(0x10, 0x8f, 9);
        std::fill(back.begin() + 4, back.end(), (uint8_t) 0);
        const std::vector<int> has = recent ? std::vector<int> { 0, 0x0005, 0x1004, 0x2202, 0x8061, 0x8100 } : std::vector<int> { 0, 0x0005, 0x1001, 0x2201, 0x8060 };
        if (a[2] >= has.size()) return fail(0x11, 0xff, 6);
        const int id = has[a[2]], what = a[3] >> 4;
        auto put = [&](std::initializer_list<int> v) { size_t i = 4; for (const int x : v) back[i++] = (uint8_t) x; };
        const int hi = dpi >> 8, lo = dpi & 255;
        if (id == 0 && what == 1) put({ 4, 2, a[6] });
        if (id == 0 && what == 0) { const int w = a[4] << 8 | a[5]; for (size_t i = 1; i < has.size(); ++i) if (has[i] == w) back[4] = (uint8_t) i; }
        if (id == 0x0005) { if (what == 0) back[4] = (uint8_t) title.size(); else for (size_t i = 0; i < 16 && a[4] + i < title.size(); ++i) back[4 + i] = (uint8_t) title[a[4] + i]; }
        if (id == 0x1001) put({ 3811 >> 8, 3811 & 255, 0 });
        if (id == 0x1004 && what == 1) put({ 12, 2, 0 });
        if (id == 0x2201)
        {
            if (what == 1) put({ 0, 0, 200, 0xe0, 50, 12000 >> 8, 12000 & 255 });
            if (what == 2) put({ 0, hi, lo, 3, 0x20 });
            if (what == 3) dpi = a[5] << 8 | a[6];
        }
        if (id == 0x2202)
        {
            // 100 to 200 by 1, to 1000 by 5, to 44000 by 50: longer than one answer, and cut in the middle of a number
            static constexpr uint8_t list[] { 0, 100, 0xe0, 1, 0, 200, 0xe0, 5, 3, 0xe8, 0xe0, 50, 0xab, 0xe0, 0, 0 };
            if (what == 1) back[6] = 3;
            if (what == 2) for (size_t i = 0; i < 13 && a[6] * 13u + i < sizeof(list); ++i) back[7 + i] = list[a[6] * 13u + i];
            if (what == 5) put({ 0, hi, lo, 3, 0x20, hi, lo, 3, 0x20, 2 });
            if (what == 6) { if (mode != 2 || a[9] != 2) return fail(0x11, 0xff, 5); dpi = a[5] << 8 | a[6]; }
        }
        if (id == 0x8060) { if (what == 0) back[4] = 0x8b; if (what == 1) back[4] = rate == 0 ? 1 : rate; if (what == 2) rate = a[4]; }
        if (id == 0x8061) { if (what == 1) put({ 0, 0x7f }); if (what == 2) back[4] = rate; if (what == 3) { if (mode != 2) return fail(0x11, 0xff, 5); rate = a[4]; } }
        if (id == 0x8100) { if (what == 1) mode = a[4]; if (what == 2) back[4] = mode; }
        return logiSaid(a, back);
    }
};

inline std::unique_ptr<Mouse> fakeMouse(const std::string& kind)
{
    static FakeRazer razer;
    static FakeLogi logi;
    if (kind.rfind("logi", 0) == 0)
    {
        logi.recent = kind == "logi2";
        if (logi.recent) logi.title = "PRO X SUPERLIGHT 2";
        return std::make_unique<Logi>(0xc539, std::ref(logi));
    }
    razer.asleep = kind == "asleep";
    if (kind == "low") razer.battery = 25;
    if (kind == "cable") { razer.battery = 0; razer.number = 0xff; }
    if (kind == "fast") { razer.battery = 0; razer.fast = true; }
    return std::make_unique<Razer>(kind == "cable" ? 0x6e : kind == "fast" ? 0xb2 : 0xb7, std::ref(razer));
}
}
