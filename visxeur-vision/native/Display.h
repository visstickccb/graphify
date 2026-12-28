#pragma once
#include <juce_graphics/juce_graphics.h>
#include <map>
#include <vector>
#include "Filter.h"
#include "Modes.h"

namespace vv
{
struct Monitor { juce::String device; int width = 0, height = 0; bool primary = false; int x = 0, y = 0; };
std::vector<Monitor> monitors();
std::map<juce::String, juce::String> monitorNames();  // device -> what is written on the screen ("LG ULTRAGEAR")

// Resolution of one screen. Nothing is saved in Windows, so its own resolution is back after a restart at the latest
std::vector<Mode> modes(const juce::String& device);
Mode currentMode(const juce::String& device);
Mode normalMode(const juce::String& device);                // the one saved in Windows' settings
bool setMode(const juce::String& device, const Mode& m);    // stretched over the whole screen
bool restoreMode(const juce::String& device);
bool saveMode(const juce::String& device);                   // makes the current one the normal one, in Windows' settings
// What the graphics card does with a size smaller than the screen (the panel's "scaling"), Windows' own numbers
enum Scaling { scaleCentred = 2, scaleStretched = 3, scaleRatio = 4 };
// false: the card kept its own way. True at the screen's normal size, where there is nothing to scale
bool setScaling(const juce::String& device, int s);

// Low priority and Windows' efficiency mode for this process, so it never takes CPU time from a game. Off while the player uses the window
void lowFootprint(bool on);
void useScreenCard();  // on a PC with two graphics cards

// Lower-case exe names of the programs running now (one snapshot, a few ms)
juce::StringArray runningPrograms();
// What a game is remembered by (vv::programOf), and the programs running now said that way
juce::String gameKey(const juce::String& exe);
juce::StringArray runningGames();
// Every program Windows itself took for a game on this PC (Game Mode keeps that list): their full paths, some may be gone
juce::StringArray windowsGames();
juce::Image programIcon(const juce::String& path);

// Gives Windows back the memory the app is not using (when it goes to the tray)
void trimMemory();
// What fills the screen now ("" when it is only the desktop or a normal window): changes when a game opens, closes or switches mode
juce::String fullScreenGame();
juce::String frontProgram();  // its exe, found without opening it
juce::Image copiedPicture();  // what was last copied, when it is a picture
juce::String frontScreen();  // the screen of the window in front
juce::StringArray hdrOn(const juce::StringArray& devices);  // those in HDR: Windows may ignore the tone curve there
void setHdr(const juce::StringArray& devices, bool on);  // the screen goes black for a second
// The graphics driver's own saturation for one screen (1 = untouched, up to 2): the driver's name, or nullptr when there is no
// NVIDIA/AMD setting there or it did not hold. note: what the driver answered
const char* driverSaturation(const juce::String& device, float& s, bool write, juce::String* note = nullptr);

// The NVIDIA / AMD panel's own settings
juce::StringArray graphicsCards();
struct PanelOption { const char* label; const char* detail; uint32_t id, value; };
inline const std::array<PanelOption, 4> nvidiaOptions {{
    { "Performances maximales", "La carte reste à pleine vitesse (elle consomme et chauffe un peu plus)", 0x1057EB71, 0x00000001 },
    { "Latence faible", "Une seule image préparée d'avance : la souris répond plus vite", 0x007BA09E, 0x00000001 },
    { "Textures rapides", "Filtrage des textures en hautes performances", 0x00CE2691, 0x00000014 },
    { "Synchro verticale coupée", "Pas d'attente de l'écran : moins de latence, un peu de déchirure possible", 0x00A879CF, 0x08416747 },
}};
enum class Panel { missing, notSet, set };  // notSet: the driver's own default
struct DriverValue { Panel panel = Panel::missing; uint32_t value = 0; };
// These four ask the driver, which takes its time (it loads the settings of every game): never from the window's own thread
std::vector<DriverValue> nvidiaRead(const std::vector<uint32_t>& ids);
bool nvidiaWrite(uint32_t id, const uint32_t* value);  // for every game (global settings); nullptr: back to the driver's default
constexpr uint32_t nvidiaMaxFps = 0x10835002;          // frame rate limit, 0 = none
Panel amdScaling(bool& on, bool write);                // "GPU scaling": the card scales instead of the screen

// Windows' own settings that count in game
struct WindowsOption { const char* label; const char* detail; };
inline const std::array<WindowsOption, 5> windowsOptions {{
    { "Mode Jeu", "Windows donne la priorité au jeu en cours" },
    { "Enregistrement Xbox coupé", "La Game Bar ne filme plus en fond (les clips de VX Optic continuent)" },
    { "Alimentation hautes performances", "Le processeur reste à pleine vitesse. Sur un portable, la batterie dure moins" },
    { "Accélération de la souris coupée", "Le même geste donne toujours la même distance : mieux pour viser" },
    { "Effets de Windows coupés", "Plus de transparence ni de fenêtres qui glissent : utile sur un petit PC" },
}};
bool windowsOption(int i);
// before: what it replaced, kept by the caller and given back when switching off ("" = unknown: Windows' own default)
bool setWindowsOption(int i, bool on, juce::String& before);
// The browsers and launchers left open give way to the game while it is on, then go back to normal. Never a game, a voice chat nor a recorder
void calmBackground(bool heavy, const juce::StringArray& more = {});
// A named pipe someone is listening on; and this program's number (Presence.h)
bool pipeThere(const juce::String& name);
int processId();
void pcLoad(int& cpu, int& ram);  // percent; cpu since the last call

bool keyPressed(int vk);  // pressed since the last poll or held, anywhere in Windows (hotkeys in game)
bool keyHeld(int vk);

// Puts the filter on the screen and takes it off (Windows only; does nothing elsewhere).
// The tone curve goes in each chosen monitor's gamma ramp, on top of the ramp the monitor had before (its colour
// calibration), which is put back at the end. Those ramps are also kept in a file, so a crash is undone at the next launch.
// Saturation goes through the graphics driver; hue, colour blindness, and saturation without a driver setting, in the desktop's colour matrix
// (Magnification API, dropped by Windows when the app exits), which may skip a full screen game and can't leave a screen out.
class Display
{
public:
    explicit Display(juce::File savedRamps);
    ~Display() { off(); }

    // The values of each screen to filter; the others are left alone. The colours are the same on all of them, the light may differ.
    // false: Windows refused a ramp (by default it only accepts ramps close to neutral), so a softer one is on
    bool apply(const std::map<juce::String, Values>& wanted);
    bool tone(const juce::String& device, const Values& v);  // the light only, on a screen already filtered: cheap, for a smooth change
    void off();
    // Puts our ramp back after a game, a sleep or a display change reset it. force: without trusting what Windows reads back
    // (a game can change the screen behind it), and the colours are redone too
    void keep(bool force = false);
    bool isOn() const { return on; }
    // true: the graphics driver put our ramp on a screen left out too (one ramp for every screen of the card)
    bool linked() const { return linkedScreens; }

    // true: the card has one light for all its screens (found out once two of them were given a different one)
    bool shared() const { return oneLight; }

    // Who puts the saturation on: "NVIDIA", "AMD", "Windows", or "" (neutral, or impossible with a screen left out)
    juce::String colourBy() const { return by; }
    // Colour asked for beyond what the driver can give (1 = none): Windows adds it, or it is lost when a screen is left out
    float beyond() const { return rest; }
    bool lost() const { return rest > 1.0f && !everyScreen; }
    // The colours that Windows' own effect puts on the screen, so on every copy of it (see uncopied)
    const Values& copied() const { return there; }

    // Colour blindness correction (vv::Blind), from the next apply() on: in Windows' colour effect, so only with every screen filtered
    int blind = seesAll;

    using Words = std::array<uint16_t, 768>;  // the WORD[3][256] of Get/SetDeviceGammaRamp

private:
    int put(const juce::String& device, const Values& v);
    void save();
    void colours();
    juce::File saved;
    Values values = defaults(), there = defaults();
    juce::StringArray screens;
    juce::String by, lastGame, written;  // written: ecrans.txt as it is on disk
    std::map<juce::String, float> driverBase;  // the driver's saturation before ours, per screen
    std::map<juce::String, Words> base, mine;
    float rest = 1.0f;
    bool on = false, mag = false, linkedScreens = false, oneLight = false, everyScreen = true;
};

// Lifts that limit: GdiIcmGammaRange = 256 in HKLM (asks for admin rights). Takes effect after a restart.
bool unlockGammaRange();
}
