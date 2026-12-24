// Windows' own mouse pointer: the file it uses for a role ("Arrow", "Hand"), as the Mouse settings write it
#include "PointerPage.h"

#if JUCE_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace vv
{
static const wchar_t* const kPointers = L"Control Panel\\Cursors";

juce::String systemPointer(const juce::String& role)
{
    wchar_t text[1024] {};
    DWORD type = 0, size = sizeof(text) - sizeof(wchar_t);
    if (RegGetValueW(HKEY_CURRENT_USER, kPointers, role.toWideCharPointer(), RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ | RRF_NOEXPAND, &type, text, &size) != ERROR_SUCCESS) return {};
    return juce::String((int) type) + ":" + juce::String(text);
}

bool setSystemPointer(const juce::String& role, const juce::String& value)
{
    if (value.isEmpty())
    {
        const auto e = RegDeleteKeyValueW(HKEY_CURRENT_USER, kPointers, role.toWideCharPointer());
        return e == ERROR_SUCCESS || e == ERROR_FILE_NOT_FOUND;
    }
    const auto path = value.fromFirstOccurrenceOf(":", false, false);
    return RegSetKeyValueW(HKEY_CURRENT_USER, kPointers, role.toWideCharPointer(), (DWORD) value.getIntValue(), path.toWideCharPointer(),
                           (DWORD) (wcslen(path.toWideCharPointer()) + 1) * sizeof(wchar_t)) == ERROR_SUCCESS;
}

bool reloadPointers() { return SystemParametersInfoW(SPI_SETCURSORS, 0, nullptr, 0) != 0; }

// What Windows shows right now for a role: its size, its hot spot and its pixels in one line
static juce::String shownPointer(LPCWSTR role)
{
    ICONINFO info {};
    if (!GetIconInfo(LoadCursorW(nullptr, role), &info)) return "none";
    BITMAP b {};
    GetObjectW(info.hbmColor != nullptr ? info.hbmColor : info.hbmMask, sizeof(b), &b);
    BITMAPINFO bi {};
    bi.bmiHeader = { sizeof(BITMAPINFOHEADER), b.bmWidth, -b.bmHeight, 1, 32, BI_RGB, 0, 0, 0, 0, 0 };
    std::vector<uint32_t> px((size_t) (b.bmWidth * b.bmHeight));
    HDC dc = GetDC(nullptr);
    if (info.hbmColor != nullptr) GetDIBits(dc, info.hbmColor, 0, (UINT) b.bmHeight, px.data(), &bi, DIB_RGB_COLORS);
    ReleaseDC(nullptr, dc);
    DeleteObject(info.hbmColor);
    DeleteObject(info.hbmMask);
    int solid = 0, white = 0;
    juce::uint32 sum = 17;
    for (auto p : px) { solid += p >> 24 > 127; white += p == 0xffffffffu; sum = sum * 31 + p; }
    const auto middle = px[(size_t) (b.bmHeight / 2 * b.bmWidth + b.bmWidth / 2)];
    return juce::String((int) b.bmWidth) + " px, clicks at " + juce::String((int) info.xHotspot) + " " + juce::String((int) info.yHotspot) + ", " + juce::String(solid) + " solid of which "
         + juce::String(white) + " white, middle " + juce::String::toHexString((int) middle) + ", " + juce::String::toHexString((int) sum);
}

juce::String pointerSelfTest()
{
    const auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile(juce::CharPointer_UTF8("vxoptic pointer \xc3\xa9"));  // a name with an accent, as many players' own folder
    dir.createDirectory();
    juce::String out;
    {
        juce::PropertiesFile props(dir.getChildFile("test.settings"), juce::PropertiesFile::Options());
        ui::PointerPage page(props);
        const auto value = systemPointer("Arrow"), hand = systemPointer("Hand"), arrowBefore = shownPointer(IDC_ARROW), handBefore = shownPointer(IDC_HAND);
        const bool on = page.place(true);
        const auto arrowOn = shownPointer(IDC_ARROW), handOn = shownPointer(IDC_HAND);
        const bool again = page.place(true), off = page.place(false);
        const auto arrowAfter = shownPointer(IDC_ARROW), handAfter = shownPointer(IDC_HAND);
        out << "before: " << value << " / " << arrowBefore << "\non: " << arrowOn << "\nafter: " << systemPointer("Arrow") << " / " << arrowAfter << "\n";
        const int side = arrowOn.getIntValue();
        const auto spot = "clicks at " + juce::String(side / 2) + " " + juce::String(side / 2);
        if (!on || !again || arrowOn == arrowBefore || !arrowOn.contains(spot) || !arrowOn.contains("middle ffffffff") || handOn != arrowOn) out << "FAILED to put it\n";
        if (!off || systemPointer("Arrow") != value || systemPointer("Hand") != hand || arrowAfter != arrowBefore || handAfter != handBefore) out << "FAILED to give back the one before\n";
        if (page.placed()) out << "FAILED: still said to be there\n";
    }
    dir.deleteRecursively();
    return out;
}
}
#else
namespace vv
{
static std::map<juce::String, juce::String> fakePointers { { "Arrow", "2:%SystemRoot%\\cursors\\aero_arrow.cur" } };
juce::String systemPointer(const juce::String& role) { return fakePointers[role]; }
bool setSystemPointer(const juce::String& role, const juce::String& value) { fakePointers[role] = value; return true; }
bool reloadPointers() { return true; }
juce::String pointerSelfTest() { return "Windows only"; }
}
#endif
