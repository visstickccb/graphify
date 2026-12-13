#include "Mods.h"
#include <chrono>
#include <cstdio>
#include <cwchar>
#include <cstdlib>
#include <functional>

namespace vm
{
const char* const categories[5] = { u8"Barre des tâches", u8"Bureau", u8"Explorateur", u8"Jeu", u8"Confidentialité" };

namespace
{
const char* ADV = "Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced";
const char* CDM = "Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager";
}

const std::vector<Mod>& catalog()
{
    static const std::vector<Mod> list = {
        { "center", 0, u8"Icônes centrées", u8"Les icônes des applis se placent au milieu de la barre des tâches. VX Core doit rester ouvert près de l'horloge.", {}, Special::center },
        { "nosearch", 0, u8"Cacher la recherche", u8"Retire la zone de recherche de la barre des tâches.", { { "Software\\Microsoft\\Windows\\CurrentVersion\\Search", "SearchboxTaskbarMode", 0 } } },
        { "nocortana", 0, u8"Cacher Cortana", u8"Retire le bouton Cortana.", { { ADV, "ShowCortanaButton", 0 } }, Special::none, true },
        { "notaskview", 0, u8"Cacher Vue des tâches", u8"Retire le bouton Vue des tâches.", { { ADV, "ShowTaskViewButton", 0 } } },
        { "nonews", 0, u8"Cacher Actualités", u8"Retire Actualités et centres d'intérêt (météo) de la barre des tâches.", { { "Software\\Microsoft\\Windows\\CurrentVersion\\Feeds", "ShellFeedsTaskbarViewMode", 2 } }, Special::none, true },
        { "smallicons", 0, u8"Petites icônes", u8"Une barre des tâches plus fine, avec des icônes plus petites.", { { ADV, "TaskbarSmallIcons", 1 } }, Special::none, true },
        { "seconds", 0, u8"Secondes sur l'horloge", u8"L'horloge affiche aussi les secondes.", { { ADV, "ShowSecondsInSystemClock", 1 } }, Special::none, true },
        { "noclock", 0, u8"Cacher l'heure et la date", u8"Retire l'horloge de la barre des tâches.", { { "Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer", "HideClock", 1 } }, Special::none, true },
        { "novolume", 0, u8"Cacher le son", u8"Retire l'icône du volume.", { { "Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer", "HideSCAVolume", 1 } }, Special::none, true },
        { "nonetwork", 0, u8"Cacher le réseau", u8"Retire l'icône Wi-Fi / Ethernet.", { { "Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer", "HideSCANetwork", 1 } }, Special::none, true },
        { "nopower", 0, u8"Cacher la batterie", u8"Retire l'icône de batterie (PC portable).", { { "Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer", "HideSCAPower", 1 } }, Special::none, true },
        { "noaction", 0, u8"Cacher les notifications", u8"Retire le bouton du centre de notifications (la bulle avec le chiffre).", { { "Software\\Policies\\Microsoft\\Windows\\Explorer", "DisableNotificationCenter", 1 } }, Special::none, true },
        { "nochevron", 0, u8"Cacher la flèche ^", u8"Plus de flèche : les icônes cachées s'affichent toutes dans la barre.", { { "Software\\Microsoft\\Windows\\CurrentVersion\\Explorer", "EnableAutoTray", 0 } }, Special::none, true },
        { "nodesktop", 1, u8"Bureau vide", u8"Cache toutes les icônes du bureau. Tes fichiers restent dans le dossier Bureau.", { { "Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", "HideIcons", 1 } } },
        { "extensions", 2, u8"Extensions visibles", u8"Affiche .exe, .png, .txt… à la fin des noms de fichiers.", { { ADV, "HideFileExt", 0 } } },
        { "hidden", 2, u8"Fichiers cachés visibles", u8"Montre les fichiers et dossiers cachés.", { { ADV, "Hidden", 1 } } },
        { "thispc", 2, u8"Ouvrir sur Ce PC", u8"L'Explorateur s'ouvre sur Ce PC au lieu de l'Accès rapide.", { { ADV, "LaunchTo", 1 } } },
        { "norecent", 2, u8"Accès rapide sans historique", u8"N'affiche plus les fichiers récents ni les dossiers fréquents.", { { "Software\\Microsoft\\Windows\\CurrentVersion\\Explorer", "ShowRecent", 0 }, { "Software\\Microsoft\\Windows\\CurrentVersion\\Explorer", "ShowFrequent", 0 } }, Special::none, true },
        { "gamemode", 3, u8"Mode Jeu", u8"Windows donne la priorité au jeu en cours. Déjà actif par défaut sur Windows 10 : ce mod le rallume s'il a été coupé.", { { "Software\\Microsoft\\GameBar", "AutoGameModeEnabled", 1 }, { "Software\\Microsoft\\GameBar", "AllowAutoGameMode", 1 } } },
        { "nodvr", 3, u8"Couper l'enregistrement en fond", u8"Coupe Game DVR et la capture de la Xbox Game Bar. Le gain le plus net de l'onglet, mais seulement si l'enregistrement tournait.", { { "System\\GameConfigStore", "GameDVR_Enabled", 0 }, { "Software\\Microsoft\\Windows\\CurrentVersion\\GameDVR", "AppCaptureEnabled", 0 } } },
        { "power", 3, u8"Hautes performances", u8"Le processeur reste à pleine vitesse. Surtout utile sur portable (plus de chaleur, batterie plus courte). Le mode d'avant revient quand tu coupes le mod.", {}, Special::power },
        { "mouse", 3, u8"Souris sans accélération", u8"Coupe « Améliorer la précision du pointeur ». 0 FPS : la visée suit juste exactement ta main (sans effet dans les jeux qui lisent la souris en direct).", {}, Special::mouse },
        { "anim", 3, u8"Moins d'animations", u8"Coupe les animations des fenêtres. 0 FPS en jeu : Windows paraît juste plus rapide.", {}, Special::anim },
        { "noback", 3, u8"Applis en arrière-plan coupées", u8"Les applis du Store ne tournent plus en fond : un peu de processeur, de RAM et de réseau en plus pour le jeu.", { { "Software\\Microsoft\\Windows\\CurrentVersion\\BackgroundAccessApplications", "GlobalUserDisabled", 1 }, { "Software\\Microsoft\\Windows\\CurrentVersion\\Search", "BackgroundAppGlobalToggle", 0 } } },
        { "nofso", 3, u8"Optimisations plein écran coupées", u8"Les jeux en plein écran le sont vraiment : moins de latence dans certains jeux, sans effet dans d'autres.", { { "System\\GameConfigStore", "GameDVR_FSEBehaviorMode", 2 }, { "System\\GameConfigStore", "GameDVR_HonorUserFSEBehaviorMode", 1 }, { "System\\GameConfigStore", "GameDVR_FSEBehavior", 2 }, { "System\\GameConfigStore", "GameDVR_DXGIHonorFSEWindowsCompatible", 1 } } },
        { "clear", 1, u8"Barre transparente", u8"Plus de fond : seules les icônes restent sur ton fond d'écran. Avec la barre en dock, les icônes flottent seules au milieu.", {}, Special::clear },
        { "floating", 1, u8"Barre en dock", u8"Démarrer, les icônes et l'horloge réunis dans un îlot en verre liquide, au milieu et décollé du bas de l'écran, l'heure et les infos dans un 2e îlot à droite. L'appli survolée se soulève.", {}, Special::floating },
        { "clock", 1, u8"Horloge du bureau", u8"Le jour en grandes lettres espacées, la date et l'heure, en haut à droite du bureau, derrière tes fenêtres.", {}, Special::clock },
        { "autohide", 1, u8"Dock qui se cache", u8"La barre descend hors de l'écran et remonte quand la souris touche le bas. Masquage automatique de Windows : la barre se cache tout le temps.", {}, Special::autohide },
        { "topbar", 1, u8"Barre du haut", u8"Date, heure et lecteur de musique en haut de l'écran, façon macOS : précédent, pause, suivant, et une carte de lecture au clic. Les fenêtres s'arrêtent sous la barre.", {}, Special::topbar },
        { "noadid", 4, u8"ID publicitaire coupé", u8"Les applis ne peuvent plus utiliser ton identifiant de publicité.", { { "Software\\Microsoft\\Windows\\CurrentVersion\\AdvertisingInfo", "Enabled", 0 } } },
        { "nostartads", 4, u8"Pas de pubs dans Démarrer", u8"Retire les applis suggérées du menu Démarrer et leur installation automatique.", { { CDM, "SystemPaneSuggestionsEnabled", 0 }, { CDM, "SubscribedContent-338388Enabled", 0 }, { CDM, "SilentInstalledAppsEnabled", 0 } } },
        { "notips", 4, u8"Pas d'astuces Windows", u8"Coupe les astuces et suggestions affichées par Windows.", { { CDM, "SubscribedContent-338389Enabled", 0 }, { CDM, "SoftLandingEnabled", 0 } } },
        { "notailored", 4, u8"Pas d'expériences personnalisées", u8"Windows n'utilise plus tes données de diagnostic pour cibler des conseils et des pubs.", { { "Software\\Microsoft\\Windows\\CurrentVersion\\Privacy", "TailoredExperiencesWithDiagnosticDataEnabled", 0 } } },
        { "nofeedback", 4, u8"Pas de demandes d'avis", u8"Windows ne te demande plus ton avis.", { { "Software\\Microsoft\\Siuf\\Rules", "NumberOfSIUFInPeriod", 0 } } },
    };
    return list;
}

const Mod* find(const std::string& id)
{
    for (auto& m : catalog())
        if (id == m.id) return &m;
    return nullptr;
}

static std::string slot(const Reg& r) { return std::string(r.key) + "|" + r.value; }

// Specials: read the current state, apply, and undo from what was saved
static bool specialOn(Special s, const Store& store);
static bool specialApply(Special s, bool on, Store& store);

bool isOn(const Mod& m, const Store& store)
{
    if (m.special != Special::none) return specialOn(m.special, store);
    for (auto& r : m.regs)
    {
        uint32_t v = 0;
        if (!readDword(r.key, r.value, v) || v != r.on) return false;
    }
    return !m.regs.empty();
}

bool apply(const Mod& m, bool on, Store& store)
{
    if (m.special != Special::none) return specialApply(m.special, on, store);
    bool ok = true;
    for (auto& r : m.regs)
    {
        const auto k = slot(r);
        if (on)
        {
            uint32_t v = 0;
            if (!store.count(k)) store[k] = readDword(r.key, r.value, v) ? std::to_string(v) : std::string();
            ok = writeDword(r.key, r.value, r.on) && ok;
        }
        else
        {
            const auto it = store.find(k);
            if (it == store.end()) continue;  // never applied by VX Core: leave the user's own value
            ok = (it->second.empty() ? eraseValue(r.key, r.value) : writeDword(r.key, r.value, (uint32_t) std::strtoul(it->second.c_str(), nullptr, 10))) && ok;
            store.erase(it);
        }
    }
    return ok;
}
}

#if defined(_WIN32) && !defined(VM_FAKE)  // VM_FAKE: the tests use the in-memory backend even on Windows
#include <objbase.h>  // COM types UI Automation needs (WIN32_LEAN_AND_MEAN would leave them out)
#define NOMINMAX
#include <windows.h>
#include <powrprof.h>
#include <tlhelp32.h>
#include <uiautomation.h>
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "powrprof.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "oleaut32.lib")
#pragma comment(lib, "shell32.lib")
#include <shellapi.h>
#include <shlobj.h>

namespace vm
{
static std::wstring wide(const std::string& s)
{
    std::wstring w(MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], (int) w.size());
    w.resize(w.size() - 1);
    return w;
}

bool readDword(const std::string& key, const std::string& value, uint32_t& out)
{
    DWORD v = 0, size = sizeof v;
    if (RegGetValueW(HKEY_CURRENT_USER, wide(key).c_str(), wide(value).c_str(), RRF_RT_REG_DWORD, nullptr, &v, &size) != ERROR_SUCCESS) return false;
    out = v;
    return true;
}

bool writeDword(const std::string& key, const std::string& value, uint32_t v)
{
    HKEY h;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, wide(key).c_str(), 0, nullptr, 0, KEY_SET_VALUE, nullptr, &h, nullptr) != ERROR_SUCCESS) return false;
    const DWORD d = v;
    const bool ok = RegSetValueExW(h, wide(value).c_str(), 0, REG_DWORD, (const BYTE*) &d, sizeof d) == ERROR_SUCCESS;
    RegCloseKey(h);
    return ok;
}

bool eraseValue(const std::string& key, const std::string& value)
{
    const auto r = RegDeleteKeyValueW(HKEY_CURRENT_USER, wide(key).c_str(), wide(value).c_str());
    return r == ERROR_SUCCESS || r == ERROR_FILE_NOT_FOUND;
}

// "High performance" plan, built into Windows
static const GUID kHigh = { 0x8c5e7fda, 0xe8bf, 0x4a96, { 0x9a, 0x85, 0xa6, 0xe2, 0x3a, 0x8c, 0x63, 0x5c } };

static std::string guidText(const GUID& g)
{
    char b[64];
    std::snprintf(b, sizeof b, "%08lx-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x", g.Data1, g.Data2, g.Data3,
                  g.Data4[0], g.Data4[1], g.Data4[2], g.Data4[3], g.Data4[4], g.Data4[5], g.Data4[6], g.Data4[7]);
    return b;
}

static bool activePlan(GUID& g)
{
    GUID* p = nullptr;
    if (PowerGetActiveScheme(nullptr, &p) != ERROR_SUCCESS || p == nullptr) return false;
    g = *p;
    LocalFree(p);
    return true;
}

static bool specialOn(Special s, const Store& store)
{
    switch (s)
    {
        case Special::center: return store.count("center") > 0;
        case Special::clear: return store.count("clear") > 0;
        case Special::floating: return store.count("floating") > 0;
        case Special::clock: return store.count("clock") > 0;
        case Special::topbar: return store.count("topbar") > 0;
        case Special::autohide: { APPBARDATA a { sizeof a }; return (SHAppBarMessage(ABM_GETSTATE, &a) & ABS_AUTOHIDE) != 0; }
        case Special::power: { GUID g; return activePlan(g) && IsEqualGUID(g, kHigh); }
        case Special::mouse: { int m[3] = {}; return SystemParametersInfoW(SPI_GETMOUSE, 0, m, 0) && m[2] == 0; }
        case Special::anim:
        {
            ANIMATIONINFO ai { sizeof ai, 0 };
            BOOL client = TRUE;
            return SystemParametersInfoW(SPI_GETANIMATION, sizeof ai, &ai, 0) && SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &client, 0)
                && ai.iMinAnimate == 0 && !client;
        }
        default: return false;
    }
}

static bool specialApply(Special s, bool on, Store& store)
{
    const UINT save = SPIF_UPDATEINIFILE | SPIF_SENDCHANGE;
    switch (s)
    {
        case Special::center:
            if (on) store["center"] = "1"; else store.erase("center");
            return true;
        case Special::clear:
        case Special::floating:
        {
            const char* k = s == Special::clear ? "clear" : "floating";
            if (on) store[k] = "1"; else store.erase(k);  // the app redoes the bar right after
            return true;
        }
        case Special::autohide:
        {
            APPBARDATA a { sizeof a };
            a.hWnd = FindWindowW(L"Shell_TrayWnd", nullptr);
            const UINT state = (UINT) SHAppBarMessage(ABM_GETSTATE, &a);
            if (on && !store.count("autohide")) store["autohide"] = std::to_string(state);
            UINT want = on ? (state | ABS_AUTOHIDE) : (state & ~ABS_AUTOHIDE);
            if (!on) { const auto it = store.find("autohide"); if (it != store.end()) { want = (UINT) std::stoul(it->second); store.erase(it); } }
            a.lParam = want;
            SHAppBarMessage(ABM_SETSTATE, &a);
            return true;
        }
        case Special::clock:
            if (on) store["clock"] = "1"; else store.erase("clock");
            return true;
        case Special::topbar:
            if (on) store["topbar"] = "1"; else store.erase("topbar");
            return true;
        case Special::power:
            if (on)
            {
                GUID g;
                if (!store.count("power") && activePlan(g)) store["power"] = guidText(g);
                return PowerSetActiveScheme(nullptr, &kHigh) == ERROR_SUCCESS;
            }
            else
            {
                const auto it = store.find("power");
                if (it == store.end()) return true;
                GUID g {};
                unsigned long d1; unsigned d2, d3, d4[8];
                if (std::sscanf(it->second.c_str(), "%8lx-%4x-%4x-%2x%2x-%2x%2x%2x%2x%2x%2x", &d1, &d2, &d3, &d4[0], &d4[1], &d4[2], &d4[3], &d4[4], &d4[5], &d4[6], &d4[7]) != 11) return false;
                g.Data1 = d1; g.Data2 = (unsigned short) d2; g.Data3 = (unsigned short) d3;
                for (int i = 0; i < 8; ++i) g.Data4[i] = (unsigned char) d4[i];
                store.erase(it);
                return PowerSetActiveScheme(nullptr, &g) == ERROR_SUCCESS;
            }
        case Special::mouse:
        {
            int m[3] = {};
            if (!SystemParametersInfoW(SPI_GETMOUSE, 0, m, 0)) return false;
            if (on)
            {
                if (!store.count("mouse")) store["mouse"] = std::to_string(m[0]) + "," + std::to_string(m[1]) + "," + std::to_string(m[2]);
                m[0] = m[1] = m[2] = 0;
            }
            else
            {
                const auto it = store.find("mouse");
                if (it == store.end()) return true;
                if (std::sscanf(it->second.c_str(), "%d,%d,%d", &m[0], &m[1], &m[2]) != 3) { m[0] = 6; m[1] = 10; m[2] = 1; }  // Windows defaults
                store.erase(it);
            }
            return SystemParametersInfoW(SPI_SETMOUSE, 0, m, save) != 0;
        }
        case Special::anim:
        {
            ANIMATIONINFO ai { sizeof ai, 0 };
            BOOL client = TRUE;
            SystemParametersInfoW(SPI_GETANIMATION, sizeof ai, &ai, 0);
            SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &client, 0);
            if (on)
            {
                if (!store.count("anim")) store["anim"] = std::to_string(ai.iMinAnimate) + "," + std::to_string(client ? 1 : 0);
                ai.iMinAnimate = 0; client = FALSE;
            }
            else
            {
                const auto it = store.find("anim");
                if (it == store.end()) return true;
                int a = 1, c = 1;
                std::sscanf(it->second.c_str(), "%d,%d", &a, &c);
                ai.iMinAnimate = a; client = c != 0;
                store.erase(it);
            }
            const bool ok1 = SystemParametersInfoW(SPI_SETANIMATION, sizeof ai, &ai, save) != 0;
            const bool ok2 = SystemParametersInfoW(SPI_SETCLIENTAREAANIMATION, 0, (PVOID) (INT_PTR) client, save) != 0;
            return ok1 && ok2;
        }
        default: return false;
    }
}

// Width of the app buttons in the task list, read through UI Automation (the buttons are not windows)
static int buttonsWidth(HWND list, bool vertical, std::vector<std::pair<int, int>>* spans = nullptr)
{
    if (spans) spans->clear();
    RECT lr {};
    GetWindowRect(list, &lr);
    static IUIAutomation* uia = nullptr;
    if (uia == nullptr)
    {
        CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        if (FAILED(CoCreateInstance(__uuidof(CUIAutomation), nullptr, CLSCTX_INPROC_SERVER, __uuidof(IUIAutomation), (void**) &uia))) { uia = nullptr; return -1; }
    }
    IUIAutomationElement* root = nullptr;
    if (FAILED(uia->ElementFromHandle(list, &root)) || root == nullptr) return -1;
    IUIAutomationCondition* all = nullptr;
    uia->CreateTrueCondition(&all);
    IUIAutomationElementArray* kids = nullptr;
    int total = 0;
    if (all != nullptr && SUCCEEDED(root->FindAll(TreeScope_Children, all, &kids)) && kids != nullptr)
    {
        int n = 0;
        kids->get_Length(&n);
        for (int i = 0; i < n; ++i)
        {
            IUIAutomationElement* e = nullptr;
            RECT r {};
            if (SUCCEEDED(kids->GetElement(i, &e)) && e != nullptr && SUCCEEDED(e->get_CurrentBoundingRectangle(&r)))
            {
                total += vertical ? r.bottom - r.top : r.right - r.left;
                if (spans) spans->push_back(vertical ? std::make_pair((int) (r.top - lr.top), (int) (r.bottom - lr.top))
                                                     : std::make_pair((int) (r.left - lr.left), (int) (r.right - lr.left)));
            }
            if (e != nullptr) e->Release();
        }
        kids->Release();
    }
    if (all != nullptr) all->Release();
    root->Release();
    return total;
}

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? (hi < lo ? lo : hi) : v; }

static HWND child(HWND parent, const wchar_t* cls) { return parent ? FindWindowExW(parent, nullptr, cls, nullptr) : nullptr; }

// Taskbar look from outside Explorer: the accent policy (the call Windows uses for its own blur), child window
// positions and a window region. Nothing runs inside Explorer.
struct AccentPolicy { int state, flags; unsigned color; int anim; };
struct CompositionData { int attribute; void* data; size_t size; };

static void accent(HWND tray, int state, unsigned color)
{
    using SetWCA = BOOL (WINAPI*)(HWND, CompositionData*);
    static auto set = (SetWCA) (void*) GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetWindowCompositionAttribute");
    AccentPolicy a { state, 2, color, 0 };
    CompositionData d { 19 /* WCA_ACCENT_POLICY */, &a, sizeof a };
    if (set) set(tray, &d);
}

// Moves a child window only when it is not already there, so a re-apply that changes nothing costs nothing
static void moveTo(HWND w, HWND parent, int x, int y)
{
    RECT r {};
    GetWindowRect(w, &r);
    POINT p { r.left, r.top };
    ScreenToClient(parent, &p);
    if (p.x != x || p.y != y) SetWindowPos(w, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS);
}

static ULONGLONG quietUntil = 0;  // our own moves make Explorer events too: they are ignored for a moment after each layout

Dock taskbarLayout(bool center, bool clear, bool dock, int size)
{
    struct Quiet { ~Quiet() { quietUntil = GetTickCount64() + 250; } } quiet;
    static bool styled = false;
    Dock out;
    HWND tray = FindWindowW(L"Shell_TrayWnd", nullptr);
    if (tray == nullptr) return out;
    HWND start = child(tray, L"Start"), notify = child(tray, L"TrayNotifyWnd");
    HWND sw = child(child(tray, L"ReBarWindow32"), L"MSTaskSwWClass");
    HWND list = child(sw, L"MSTaskListWClass");
    RECT bar {};
    GetWindowRect(tray, &bar);
    const int bw = bar.right - bar.left, bh = bar.bottom - bar.top;
    const bool vertical = bh > bw;

    if (!center && !clear && !dock)
    {
        if (styled)  // hand the bar back to Explorer: no region, own accent, its own layout
        {
            accent(tray, 0, 0);
            SetWindowRgn(tray, nullptr, TRUE);
            if (list) moveTo(list, sw, 0, 0);
            DWORD_PTR r;
            SendMessageTimeoutW(tray, WM_SETTINGCHANGE, 0, (LPARAM) L"TraySettings", SMTO_ABORTIFHUNG, 500, &r);
            SendMessageW(tray, WM_THEMECHANGED, 0, 0);
        }
        styled = false;
        return out;
    }
    styled = true;
    // Background: fully clear, or liquid glass (acrylic blur with a light tint; the app draws the glass rim on top)
    if (clear) accent(tray, 2, 0x00000000u);
    else if (dock) accent(tray, 4 /* ACCENT_ENABLE_ACRYLICBLURBEHIND */, 0x3a2a2224u);
    std::vector<std::pair<int, int>> spans;
    const int icons = list ? buttonsWidth(list, vertical, &spans) : -1;

    // shortcut: the dock needs a horizontal bar; a side bar only gets the look and centred icons
    if (dock && !vertical && start && notify && list && icons > 0)
    {
        // Dock: Start and the app icons in one island in the middle, the tray in its own island on the right,
        // both lifted off the screen edge. The tray keeps its place: moved into the middle, the bar draws over it.
        static bool trayReset = false;
        if (!trayReset)  // 0.3.0 moved the tray into the middle: let Explorer put it back once
        {
            trayReset = true;
            DWORD_PTR r;
            SendMessageTimeoutW(tray, WM_SETTINGCHANGE, 0, (LPARAM) L"TraySettings", SMTO_ABORTIFHUNG, 500, &r);
        }
        RECT rs {}, rn {}, rw {};
        GetWindowRect(start, &rs);
        GetWindowRect(notify, &rn);
        GetWindowRect(sw, &rw);
        const int sW = rs.right - rs.left;
        const int left = (bw - (sW + icons)) / 2;
        const int lift = bh / 9, top = bh / 14, bottom = bh - bh / 5;  // the bar is only ~40 px tall: a few pixels of air below
        moveTo(start, tray, left, -lift);
        const int listX = clampi(left + sW - (rw.left - bar.left), 0, (int) (rw.right - rw.left) - icons);
        moveTo(list, sw, listX, -lift);
        const int pad = bh * (size <= 0 ? 12 : size == 1 ? 25 : 42) / 100, r = bottom - top;
        RECT mid { left - pad, top, left + sW + icons + pad, bottom };
        RECT side { rn.left - bar.left - pad / 2, top, rn.right - bar.left - pad / 3, bottom };
        HRGN want = CreateRoundRectRgn(mid.left, mid.top, mid.right + 1, mid.bottom + 1, r, r);
        HRGN two = CreateRoundRectRgn(side.left, side.top, side.right + 1, side.bottom + 1, r, r);
        CombineRgn(want, want, two, RGN_OR);
        DeleteObject(two);
        HRGN cur = CreateRectRgn(0, 0, 0, 0);
        const bool same = GetWindowRgn(tray, cur) != ERROR && EqualRgn(cur, want);
        DeleteObject(cur);
        if (same || SetWindowRgn(tray, want, TRUE) == 0) DeleteObject(want);  // on success the window owns the region
        out.on = true;
        out.x = bar.left + mid.left; out.y = bar.top + mid.top; out.w = mid.right - mid.left; out.h = mid.bottom - mid.top;
        out.tx = bar.left + side.left; out.ty = bar.top + side.top; out.tw = side.right - side.left; out.th = side.bottom - side.top;
        out.iconY = bar.top + bh / 2 - lift;
        const int listLeft = rw.left + listX;
        for (auto& [a, b] : spans) out.buttons.push_back({ listLeft + a, listLeft + b });
        return out;
    }
    SetWindowRgn(tray, nullptr, TRUE);
    if ((center || dock) && list && icons > 0)
    {
        RECT area {};
        GetWindowRect(sw, &area);
        const int barLen = vertical ? bh : bw, areaStart = vertical ? area.top - bar.top : area.left - bar.left;
        const int areaLen = vertical ? area.bottom - area.top : area.right - area.left;
        const int offset = clampi((barLen - icons) / 2 - areaStart, 0, (areaLen - icons > 0 ? areaLen - icons : 0));
        moveTo(list, sw, vertical ? 0 : offset, vertical ? offset : 0);
    }
    else if (list) moveTo(list, sw, 0, 0);
    return out;
}

bool cursor(int& x, int& y)
{
    POINT p;
    if (!GetCursorPos(&p)) return false;
    x = p.x; y = p.y;
    return true;
}

bool taskbarShown()
{
    HWND tray = FindWindowW(L"Shell_TrayWnd", nullptr);
    RECT r {};
    if (tray == nullptr || !GetWindowRect(tray, &r)) return true;
    MONITORINFO mi { sizeof mi };
    if (!GetMonitorInfoW(MonitorFromWindow(tray, MONITOR_DEFAULTTOPRIMARY), &mi)) return true;
    return r.bottom <= mi.rcMonitor.bottom;  // auto-hidden or sliding, the bar hangs below the screen
}
bool leftButton() { return (GetAsyncKeyState(GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON) & 0x8000) != 0; }

// A game or video in full screen: the glass is hidden so it never sits over it. Borderless games do not count as
// "full screen" for Windows, so a foreground window covering its whole monitor counts too.
bool fullscreenApp()
{
    QUERY_USER_NOTIFICATION_STATE st {};
    if (SUCCEEDED(SHQueryUserNotificationState(&st)) && (st == QUNS_BUSY || st == QUNS_RUNNING_D3D_FULL_SCREEN || st == QUNS_PRESENTATION_MODE)) return true;
    HWND fg = GetForegroundWindow();
    if (fg == nullptr || fg == GetDesktopWindow() || fg == GetShellWindow()) return false;
    wchar_t cls[32] {};
    GetClassNameW(fg, cls, 32);
    if (!wcscmp(cls, L"Progman") || !wcscmp(cls, L"WorkerW") || !wcscmp(cls, L"Shell_TrayWnd")) return false;
    RECT r {};
    MONITORINFO mi { sizeof mi };
    if (!GetWindowRect(fg, &r) || !GetMonitorInfoW(MonitorFromWindow(fg, MONITOR_DEFAULTTONEAREST), &mi)) return false;
    return r.left <= mi.rcMonitor.left && r.top <= mi.rcMonitor.top && r.right >= mi.rcMonitor.right && r.bottom >= mi.rcMonitor.bottom;
}

// Explorer tells us when its taskbar changes (out-of-context WinEvents: no code goes into Explorer), so the
// layout is redone only then, instead of on a timer
static std::function<void()> onTaskbarChange;
static HWINEVENTHOOK hooks[2] {};
static DWORD hookedPid = 0;

static void CALLBACK taskbarEvent(HWINEVENTHOOK, DWORD, HWND hwnd, LONG, LONG, DWORD, DWORD)
{
    if (GetTickCount64() < quietUntil) return;
    HWND tray = FindWindowW(L"Shell_TrayWnd", nullptr);
    if (hwnd != nullptr && (hwnd == tray || IsChild(tray, hwnd)) && onTaskbarChange) onTaskbarChange();
}

void watchTaskbar(std::function<void()> changed)
{
    onTaskbarChange = std::move(changed);
    DWORD pid = 0;
    if (HWND tray = FindWindowW(L"Shell_TrayWnd", nullptr)) GetWindowThreadProcessId(tray, &pid);
    if (pid == hookedPid && (pid == 0 || hooks[0] != nullptr)) return;  // same Explorer, hooks in place
    for (auto& h : hooks) if (h) { UnhookWinEvent(h); h = nullptr; }
    hookedPid = pid;
    if (pid == 0 || !onTaskbarChange) return;
    // created, destroyed, shown, hidden, reordered (an app opens or closes), and moved (Explorer redoing its layout)
    hooks[0] = SetWinEventHook(EVENT_OBJECT_CREATE, EVENT_OBJECT_REORDER, nullptr, taskbarEvent, pid, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    hooks[1] = SetWinEventHook(EVENT_OBJECT_LOCATIONCHANGE, EVENT_OBJECT_LOCATIONCHANGE, nullptr, taskbarEvent, pid, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    if (onTaskbarChange) onTaskbarChange();  // a new Explorer starts with its own layout
}

void refreshShell()
{
    // Desktop icons: show or hide the desktop's list view right away, as the HideIcons value says
    uint32_t hide = 0;
    readDword("Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", "HideIcons", hide);
    HWND view = child(child(FindWindowW(L"Progman", nullptr), L"SHELLDLL_DefView"), L"SysListView32");
    for (HWND w = nullptr; view == nullptr && (w = FindWindowExW(nullptr, w, L"WorkerW", nullptr)) != nullptr;)
        view = child(child(w, L"SHELLDLL_DefView"), L"SysListView32");  // after a wallpaper slideshow the icons live in a WorkerW
    if (view) ShowWindow(view, hide ? SW_HIDE : SW_SHOW);
    DWORD_PTR r;
    SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM) L"TraySettings", SMTO_ABORTIFHUNG, 500, &r);
    SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM) L"Policy", SMTO_ABORTIFHUNG, 500, &r);
    SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, 0, SMTO_ABORTIFHUNG, 500, &r);
}

void restartExplorer()
{
    // The shell is the explorer.exe that owns the taskbar; File Explorer windows in other processes are left alone
    DWORD pid = 0;
    if (HWND tray = FindWindowW(L"Shell_TrayWnd", nullptr)) GetWindowThreadProcessId(tray, &pid);
    if (pid != 0)
        if (HANDLE h = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE, FALSE, pid))
        {
            TerminateProcess(h, 1);
            WaitForSingleObject(h, 5000);
            CloseHandle(h);
        }
    // Windows usually restarts the shell itself; start it only when it did not, or a File Explorer window would open
    for (int i = 0; i < 30 && FindWindowW(L"Shell_TrayWnd", nullptr) == nullptr; ++i) Sleep(100);
    if (FindWindowW(L"Shell_TrayWnd", nullptr) == nullptr) ShellExecuteW(nullptr, L"open", L"explorer.exe", nullptr, nullptr, SW_SHOWNORMAL);
}

void lowFootprint()
{
    SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS);
    struct { ULONG version, controlMask, stateMask; } eco { 1, 1, 1 };  // PROCESS_POWER_THROTTLING_EXECUTION_SPEED
    using SetInfo = BOOL (WINAPI*)(HANDLE, int, LPVOID, DWORD);
    if (auto f = (SetInfo) (void*) GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "SetProcessInformation"))
        f(GetCurrentProcess(), 4 /* ProcessPowerThrottling */, &eco, sizeof(eco));
}

void trimMemory() { SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T) -1, (SIZE_T) -1); }
}
#else
// shortcut: in-memory registry and specials on Linux builds, for the tests and the UI check only
namespace vm
{
static std::map<std::string, uint32_t>& fake() { static std::map<std::string, uint32_t> m; return m; }
bool readDword(const std::string& k, const std::string& v, uint32_t& out)
{
    const auto it = fake().find(k + "|" + v);
    if (it == fake().end()) return false;
    out = it->second;
    return true;
}
bool writeDword(const std::string& k, const std::string& v, uint32_t x) { fake()[k + "|" + v] = x; return true; }
bool eraseValue(const std::string& k, const std::string& v) { fake().erase(k + "|" + v); return true; }
static std::map<int, bool>& sp() { static std::map<int, bool> m; return m; }
static bool specialOn(Special s, const Store&) { return sp()[(int) s]; }
static bool specialApply(Special s, bool on, Store& store)
{
    const auto k = "sp" + std::to_string((int) s);
    if (on) { if (!store.count(k)) store[k] = sp()[(int) s] ? "1" : "0"; sp()[(int) s] = true; }
    else if (store.count(k)) { sp()[(int) s] = store[k] == "1"; store.erase(k); }
    return true;
}
bool taskbarShown() { return true; }
Dock taskbarLayout(bool, bool, bool dock, int size)
{
    Dock d;  // VXCORE_FAKE_DOCK=1: a dock with five apps at the bottom of the screen, to look at the glass on Linux
    if (!dock || std::getenv("VXCORE_FAKE_DOCK") == nullptr) return d;
    const int pad = (size <= 0 ? -8 : size == 1 ? 0 : 24);
    d.on = true; d.x = 560 - pad; d.y = 950; d.w = 340 + 2 * pad; d.h = 34; d.tx = 1380; d.ty = 950; d.tw = 200; d.th = 34; d.iconY = 967;
    for (int i = 0; i < 5; ++i) d.buttons.push_back({ 660 + 48 * i, 708 + 48 * i });
    return d;
}
bool cursor(int& x, int& y)
{
    if (std::getenv("VXCORE_FAKE_DOCK") == nullptr) return false;
    static const auto t0 = std::chrono::steady_clock::now();  // away for 2 s (the icons get copied), then over the second app
    x = std::chrono::steady_clock::now() - t0 < std::chrono::seconds(2) ? 100 : 734; y = 965;
    return true;
}
bool fullscreenApp() { return false; }
bool leftButton() { return false; }
void watchTaskbar(std::function<void()>) {}
void refreshShell() {}
void restartExplorer() {}
void lowFootprint() {}
void trimMemory() {}
}
#endif
