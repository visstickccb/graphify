#pragma once
#include "Filter.h"

// What the app and the "VX Live" window share, without JUCE (also used by tests/live_test.cpp and tests/filter_test.cpp)
namespace vv
{
inline const wchar_t* const kLiveMemory = L"Local\\VXOpticLive";
inline const wchar_t* const kLiveClass = L"VXOpticLive";
inline const wchar_t* const kLiveTitle = L"VX Live";

// A piece of memory both programs see: the app writes, the window reads it at each picture
struct LiveOrder
{
    volatile long change, quit, shown;  // change: one more each time the look is new
    volatile long drawn, trouble;       // written by the window: pictures so far, and Windows' answer while it refuses the screen
    unsigned long parent;               // the app's process: the window goes with it
    int width, height, fps;
    wchar_t device[32];
    float look[count];
};

// Windows' three kinds of mouse pointers as BGRA pixels, not premultiplied. type: DXGI_OUTDUPL_POINTER_SHAPE_TYPE; h is halved for the first kind
// shortcut: a pointer that inverts what is under it is drawn in white; a true inversion needs its own blending
inline std::vector<uint32_t> pointerPixels(int type, int w, int& h, int pitch, const uint8_t* data)
{
    if (type == 1) h /= 2;  // two pictures of 1 bit: what is left through, then what is white
    std::vector<uint32_t> out((size_t) (w * h));
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
        {
            auto& p = out[(size_t) (y * w + x)];
            if (type == 1)
            {
                auto bit = [&](int row) { return (data[row * pitch + x / 8] >> (7 - x % 8)) & 1; };
                const bool through = bit(y), white = bit(y + h);
                p = white ? 0xffffffffu : through ? 0u : 0xff000000u;
                continue;
            }
            const auto* s = data + y * pitch + x * 4;
            p = (uint32_t) s[0] | (uint32_t) s[1] << 8 | (uint32_t) s[2] << 16 | (uint32_t) s[3] << 24;
            if (type == 4) p = (p >> 24) != 0 && (p & 0xffffff) == 0 ? 0u : p | 0xff000000u;  // its last byte says "invert", and inverting with black changes nothing
        }
    return out;
}
}
