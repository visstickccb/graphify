#pragma once
// VX Core catalogue and engine, JUCE-free so the tests build anywhere.
// Every mod changes only documented per-user Windows 10 settings (HKCU, SystemParametersInfo, power plans,
// the taskbar window position): no code is injected into other programs and every mod can be undone.
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace vm
{
struct Reg { const char* key; const char* value; uint32_t on; };  // REG_DWORD under HKEY_CURRENT_USER
enum class Special { none, center, power, mouse, anim, clear, floating, clock, topbar, autohide };

struct Mod
{
    const char* id;
    int category;              // index in categories
    const char* name;
    const char* desc;
    std::vector<Reg> regs;
    Special special = Special::none;
    bool restart = false;      // Explorer must restart to show it
};

extern const char* const categories[5];
const std::vector<Mod>& catalog();
const Mod* find(const std::string& id);

// Original values saved before a mod is applied, so "off" puts back exactly what was there ("" = absent).
using Store = std::map<std::string, std::string>;

bool isOn(const Mod& m, const Store& store);
bool apply(const Mod& m, bool on, Store& store);  // false: Windows refused a change (nothing kept half-applied is guaranteed only per value)
// Where the dock island and its app buttons are on screen (physical pixels), for the glass drawn on top
struct Dock
{
    bool on = false;
    int x = 0, y = 0, w = 0, h = 0;        // the middle island: Start and the app icons
    int tx = 0, ty = 0, tw = 0, th = 0;    // the tray island on the right (clock, sound, network…)
    int iconY = 0;                         // vertical centre of the app icons
    std::vector<std::pair<int, int>> buttons;  // left and right edge of each app button
};
// Taskbar: centred icons, no background, dock island; any mix. Cheap when nothing changed.
Dock taskbarLayout(bool center, bool clear, bool dock, int size = 1);  // size: 0 small, 1 normal, 2 large island
bool taskbarShown();  // false while an auto-hidden taskbar is tucked away or sliding
bool cursor(int& x, int& y);  // mouse position, physical pixels
bool leftButton();   // the left mouse button is down
bool fullscreenApp();  // a game or video covers the screen
// Calls changed() when Explorer's taskbar changes; call again now and then to follow an Explorer restart
void watchTaskbar(std::function<void()> changed);
void refreshShell();                               // tell Explorer that settings changed
void restartExplorer();
void lowFootprint();  // below-normal priority and EcoQoS, so a game always comes first
void trimMemory();    // hand memory back to Windows while the window is hidden

// Low-level access, faked on non-Windows builds for the tests
bool readDword(const std::string& key, const std::string& value, uint32_t& out);
bool writeDword(const std::string& key, const std::string& value, uint32_t v);
bool eraseValue(const std::string& key, const std::string& value);
}
