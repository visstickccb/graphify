#include "Macros.h"
#include "Display.h"
#include "Theme.h"
#include <cctype>
#include <map>

#if JUCE_WINDOWS
 #define NOMINMAX
 #include <windows.h>
 #include <tlhelp32.h>
#endif

namespace vv
{
using ui::tx;

juce::String keyName(int vk)
{
    static const std::map<int, juce::String> named {
        { 0x04, "Molette" }, { 0x05, "Souris 4" }, { 0x06, "Souris 5" }, { 0x08, tx("Retour") }, { 0x09, "Tab" }, { 0x0d, tx("Entrée") },
        { 0x10, "Maj" }, { 0x11, "Ctrl" }, { 0x12, "Alt" }, { 0x13, "Pause" }, { 0x14, "Verr. Maj" }, { 0x20, "Espace" }, { 0x21, "Page haut" },
        { 0x22, "Page bas" }, { 0x23, "Fin" }, { 0x24, tx("Début") }, { 0x25, tx("←") }, { 0x26, tx("↑") }, { 0x27, tx("→") }, { 0x28, tx("↓") },
        { 0x2d, "Inser" }, { 0x2e, "Suppr" }, { 0x5b, "Windows" }, { 0x6a, "Num *" }, { 0x6b, "Num +" }, { 0x6d, "Num -" }, { 0x6e, "Num ." }, { 0x6f, "Num /" } };
    if (const auto it = named.find(vk); it != named.end()) return it->second;
    if ((vk >= '0' && vk <= '9') || (vk >= 'A' && vk <= 'Z')) return juce::String::charToString((juce::juce_wchar) vk);
    if (vk >= 0x60 && vk <= 0x69) return "Num " + juce::String(vk - 0x60);
    if (vk >= 0x70 && vk <= 0x87) return "F" + juce::String(vk - 0x6f);
   #if JUCE_WINDOWS
    if (const auto c = MapVirtualKeyW((UINT) vk, MAPVK_VK_TO_CHAR) & 0x7fff; c > 32) return juce::String::charToString((juce::juce_wchar) c).toUpperCase();
    wchar_t name[40] {};
    if (GetKeyNameTextW((LONG) (MapVirtualKeyW((UINT) vk, MAPVK_VK_TO_VSC) << 16), name, 40) > 0) return juce::String(name);
   #endif
    return "Touche " + juce::String(vk);
}

// Games whose rules treat macros as cheating, or punish them: a macro is refused there until the player says otherwise
static bool competitive(const juce::String& exe)
{
    static const juce::StringArray list { "rustclient.exe", "valorant-win64-shipping.exe", "cs2.exe", "fortniteclient-win64-shipping.exe", "r5apex.exe",
                                          "r5apex_dx12.exe", "cod.exe", "rainbowsix.exe", "rainbowsix_dx11.exe", "league of legends.exe", "tslgame.exe",
                                          "escapefromtarkov.exe", "overwatch.exe", "marvel-win64-shipping.exe", "rocketleague.exe" };
    return list.contains(exe, true);
}

MacroRunner::MacroRunner() : juce::Thread("Macros")
{
   #if JUCE_WINDOWS
    wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
   #endif
    engine.send = [this](int vk, bool down) { sent(vk, down); };
    engine.allowed = [this] { return allowed(); };
}

MacroRunner::~MacroRunner()
{
    signalThreadShouldExit();
    wakeUp();
    stopThread(3000);
   #if JUCE_WINDOWS
    CloseHandle((HANDLE) wake);
   #endif
}

void MacroRunner::set(const std::vector<Macro>& list, bool full, bool all)
{
    {
        const juce::ScopedLock sl(lock);
        order = Order { list, full, all };
        refused = {};
    }
    if (std::any_of(list.begin(), list.end(), [](auto& m) { return m.ready(); })) startThread(juce::Thread::Priority::high);
    wakeUp();
}

void MacroRunner::capture(std::function<void(int)> done, bool mouse)
{
    {
        const juce::ScopedLock sl(lock);
        wanted = std::move(done);
        wantedMouse = mouse;
    }
    startThread(juce::Thread::Priority::high);
    wakeUp();
}

void MacroRunner::tap(int vk, bool down)
{
    { const juce::ScopedLock sl(lock); taps.push_back({ vk, down }); }
    wakeUp();
}

int MacroRunner::progress(int macro) const
{
    const juce::ScopedLock sl(lock);
    return macro < (int) progresses.size() ? progresses[(size_t) macro] : -1;
}

juce::String MacroRunner::refusedBy() const { const juce::ScopedLock sl(lock); return refused; }

// The thread takes its orders and says where it is
void MacroRunner::sync(bool stop)
{
    const juce::ScopedLock sl(lock);
    if (order)
    {
        engine.stopAll();
        engine.macros = std::move(order->list);
        onlyFull = order->onlyFull;
        everywhere = order->everywhere;
        order.reset();
    }
    if (stop) engine.stopAll();
    progresses.resize(engine.macros.size());
    for (int i = 0; i < (int) progresses.size(); ++i) progresses[(size_t) i] = engine.progress(i);
}

void MacroRunner::captured(int vk)
{
    std::function<void(int)> done;
    {
        const juce::ScopedLock sl(lock);
        done = std::exchange(wanted, nullptr);
    }
    if (done) juce::MessageManager::callAsync([w = juce::WeakReference<MacroRunner>(this), done, vk] { if (w != nullptr) done(vk == 0x1b ? 0 : vk); });
}

#if JUCE_WINDOWS

static constexpr ULONG_PTR kMine = 0x5658;  // marks the keys we send, so they never start a macro

int vkOf(int code)
{
    if (code > 0xffff || code <= 0x20 || (code < 0x80 && std::isalnum(code))) return code & 0xffff;
    const auto s = VkKeyScanW((WCHAR) code);
    return s == -1 ? code : s & 0xff;
}

static void pressKey(int vk, bool down, ULONG_PTR mark)
{
    // By scan code: that is what games read
    const auto scan = MapVirtualKeyExW((UINT) vk, MAPVK_VK_TO_VSC_EX, GetKeyboardLayout(GetWindowThreadProcessId(GetForegroundWindow(), nullptr)));
    static const int far_[] { VK_LEFT, VK_UP, VK_RIGHT, VK_DOWN, VK_INSERT, VK_DELETE, VK_HOME, VK_END, VK_PRIOR, VK_NEXT, VK_DIVIDE, VK_LWIN, VK_RWIN, VK_APPS };
    const bool extended = (scan & 0xff00) != 0 || std::find(std::begin(far_), std::end(far_), vk) != std::end(far_);
    INPUT in {};
    in.type = INPUT_KEYBOARD;
    in.ki.wVk = scan == 0 ? (WORD) vk : (WORD) 0;
    in.ki.wScan = (WORD) (scan & 0xff);
    in.ki.dwFlags = (scan == 0 ? 0u : KEYEVENTF_SCANCODE) | (extended ? KEYEVENTF_EXTENDEDKEY : 0u) | (down ? 0u : KEYEVENTF_KEYUP);
    in.ki.dwExtraInfo = mark;
    SendInput(1, &in, sizeof(in));
}

// Name of the program in front, without opening it (an anti-cheat watches who opens its game)
static juce::String frontProgram()
{
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return {};
    PROCESSENTRY32W e {};
    e.dwSize = sizeof(e);
    juce::String name;
    for (BOOL ok = Process32FirstW(snap, &e); ok && name.isEmpty(); ok = Process32NextW(snap, &e))
        if (e.th32ProcessID == pid) name = e.szExeFile;
    CloseHandle(snap);
    return name;
}

bool MacroRunner::allowed()
{
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    if (pid == GetCurrentProcessId()) return testing;
    if (onlyFull && fullScreenGame().isEmpty()) return false;
    const auto exe = frontProgram();
    const bool no = !everywhere && competitive(exe);
    const juce::ScopedLock sl(lock);
    refused = no ? exe : juce::String();
    return !no;
}

void MacroRunner::wakeUp() { SetEvent((HANDLE) wake); }

void MacroRunner::sent(int vk, bool down)
{
    pressKey(vk, down, kMine);
    if (down && testing) juce::MessageManager::callAsync([w = juce::WeakReference<MacroRunner>(this), vk] { if (w != nullptr && w->onSent) w->onSent(vk); });
}

static juce::int64 msNow()
{
    static const auto f = [] { LARGE_INTEGER q; QueryPerformanceFrequency(&q); return q.QuadPart; }();
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return c.QuadPart * 1000 / f;
}

void MacroRunner::run()
{
    HWND window = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
    RAWINPUTDEVICE keyboard { 1, 6, RIDEV_INPUTSINK, window };
    RegisterRawInputDevices(&keyboard, 1, sizeof(keyboard));
    // Exact to the millisecond without speeding up Windows' clock (Windows 10 1803 and later; the normal one before)
    HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, 0x00000002, TIMER_ALL_ACCESS);
    if (timer == nullptr) timer = CreateWaitableTimerW(nullptr, FALSE, nullptr);
    const HANDLE handles[] { (HANDLE) wake, timer };
    bool side[3] {};
    HWND front = nullptr;

    while (!threadShouldExit())
    {
        sync(engine.running() && GetForegroundWindow() != front);  // another window came in front: the keys are not for it
        bool wants, wantsMouse;
        { const juce::ScopedLock sl(lock); wants = wanted != nullptr; wantsMouse = wants && wantedMouse; }
        const bool ready = std::any_of(engine.macros.begin(), engine.macros.end(), [](auto& m) { return m.ready(); });
        if (!wants && !ready)
        {
            const juce::ScopedLock sl(lock);
            if (!order && wanted == nullptr) break;  // nothing left to watch
        }
        const auto now = msNow();
        auto next = engine.play(now);
        sync(false);  // the page sees the end of a macro too
        const bool buttons = wantsMouse || std::any_of(engine.macros.begin(), engine.macros.end(), [](auto& m) { return m.ready() && m.trigger < 7; });
        if (buttons) next = next < 0 ? now + 8 : std::min(next, now + 8);  // the side buttons are looked at (raw mouse input would wake us at every move)
        if (next < 0) CancelWaitableTimer(timer);
        else
        {
            LARGE_INTEGER due;
            due.QuadPart = -10000 * std::max((juce::int64) 1, next - now);
            SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE);
        }
        MsgWaitForMultipleObjectsEx(2, handles, INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE);

        auto moved = [&](int vk, bool down)
        {
            if (down && wants && (vk > 6 || wantsMouse)) { wants = false; captured(vk); return; }
            if (!engine.running()) front = GetForegroundWindow();
            engine.key(vk, down, msNow());
        };
        MSG m;
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE))
        {
            RAWINPUT in;
            UINT size = sizeof(in);
            if (m.message == WM_INPUT && GetRawInputData((HRAWINPUT) m.lParam, RID_INPUT, &in, &size, sizeof(RAWINPUTHEADER)) != (UINT) -1
                && in.header.dwType == RIM_TYPEKEYBOARD && in.data.keyboard.ExtraInformation != kMine && (in.header.hDevice != nullptr || takeInjected)
                && in.data.keyboard.VKey < 0xff)
                moved(in.data.keyboard.VKey, (in.data.keyboard.Flags & RI_KEY_BREAK) == 0);
            DispatchMessageW(&m);
        }
        for (int i = 0; buttons && i < 3; ++i)
            if (const bool down = (GetAsyncKeyState(4 + i) & 0x8000) != 0; down != std::exchange(side[i], down)) moved(4 + i, down);
    }
    engine.stopAll();
    sync(false);
    keyboard = { 1, 6, RIDEV_REMOVE, nullptr };
    RegisterRawInputDevices(&keyboard, 1, sizeof(keyboard));
    DestroyWindow(window);
    CloseHandle(timer);
}

// ---------------------------------------------------------------- Test on the build machine

static std::vector<std::pair<juce::int64, bool>> testKeys;
static LRESULT CALLBACK testProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if ((m == WM_KEYDOWN || m == WM_KEYUP) && w == 'E') testKeys.push_back({ msNow(), m == WM_KEYDOWN });
    return DefWindowProcW(h, m, w, l);
}

juce::String MacroRunner::selfTest()
{
    WNDCLASSW c {};
    c.lpfnWndProc = testProc;
    c.hInstance = GetModuleHandleW(nullptr);
    c.lpszClassName = L"VXMacroTest";
    RegisterClassW(&c);
    HWND h = CreateWindowExW(WS_EX_TOPMOST, c.lpszClassName, L"", WS_POPUP | WS_VISIBLE, 0, 0, 200, 200, nullptr, nullptr, c.hInstance, nullptr);
    pressKey(VK_MENU, true, kMine); SetForegroundWindow(h); pressKey(VK_MENU, false, kMine);  // Windows only gives the front to who has just had a key
    auto pump = [](int ms)
    {
        MSG m;
        for (const auto end = msNow() + ms; msNow() < end; Sleep(1))
            while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
    };
    pump(300);
    if (GetForegroundWindow() != h) return "no window in front on this machine";
    juce::String error;
    auto check = [&](const juce::String& name, Macro m, int heldMs, int wantedPresses, int slack)
    {
        testKeys.clear();
        MacroRunner r;
        r.testing = r.takeInjected = true;
        r.set({ m }, false, false);
        pump(200);
        pressKey(m.trigger, true, 0);
        pump(heldMs);
        pressKey(m.trigger, false, 0);
        pump(700);
        int downs = 0;
        bool last = false, paired = true;
        for (auto& [t, d] : testKeys) { downs += d; paired = paired && d != last; last = d; }
        const auto span = testKeys.empty() ? 0 : testKeys.back().first - testKeys.front().first;
        error << name << ": " << downs << " presses in " << span << " ms" << (paired && !last ? "" : ", a key left down or doubled") << "\n";
        if (std::abs(downs - wantedPresses) > slack || !paired || last) error << "FAILED, wanted " << wantedPresses << "\n";
    };
    check("5 times", { VK_F6, { 'E' }, Macro::times, 5, 40 }, 60, 5, 0);
    check("while held", { VK_F7, { 'E' }, Macro::held, 1, 50 }, 500, 10, 2);
    DestroyWindow(h);
    return error;
}

#else  // Linux builds (screenshots): the same engine, fed by our window, sending nothing

int vkOf(int code)
{
    for (int i = 0; i < 12; ++i) if (code == juce::KeyPress::F1Key + i) return 0x70 + i;
    return code >= 'a' && code <= 'z' ? code - 32 : code == juce::KeyPress::escapeKey ? 0x1b : code & 0xff;
}
bool MacroRunner::allowed() { return testing; }
void MacroRunner::wakeUp() { wakeLinux.signal(); }
void MacroRunner::sent(int vk, bool down)
{
    if (down) juce::MessageManager::callAsync([w = juce::WeakReference<MacroRunner>(this), vk] { if (w != nullptr && w->onSent) w->onSent(vk); });
}
juce::String MacroRunner::selfTest() { return {}; }

void MacroRunner::run()
{
    while (!threadShouldExit())
    {
        sync(false);
        decltype(taps) keys;
        bool wants;
        { const juce::ScopedLock sl(lock); keys.swap(taps); wants = wanted != nullptr; }
        for (auto& [vk, down] : keys)
            if (down && wants) { wants = false; captured(vk); }
            else engine.key(vk, down, juce::Time::currentTimeMillis());
        const juce::int64 now = juce::Time::currentTimeMillis(), next = engine.play(now);
        sync(false);
        wakeLinux.wait(next < 0 ? 1000 : (int) std::max((juce::int64) 1, next - now));
    }
}
#endif
}
