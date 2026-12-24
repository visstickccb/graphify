#include "Platform.h"
#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <thread>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <audioclient.h>
#include <audiopolicy.h>
#include <mmdeviceapi.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <sapi.h>

namespace {
const PROPERTYKEY kFriendlyName { { 0xa45c254e, 0xdf1c, 0x4efd, { 0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0 } }, 14 };

// Undocumented but stable since Windows 7: the interface the Sound control panel uses to change the default device
// (same as SoundSwitch, EarTrumpet). Only SetDefaultEndpoint is called; the others keep the vtable layout.
const CLSID kPolicyConfigClient { 0x870af99c, 0x171d, 0x4f9e, { 0xaf, 0x0d, 0xe6, 0x3d, 0xf4, 0x0c, 0x2b, 0xc9 } };
const IID kIPolicyConfig { 0xf8679f50, 0x850a, 0x41cf, { 0x9c, 0x72, 0x43, 0x0f, 0x29, 0x02, 0x90, 0xc8 } };
struct IPolicyConfig : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetMixFormat(PCWSTR, void**) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetDeviceFormat(PCWSTR, INT, void**) = 0;
    virtual HRESULT STDMETHODCALLTYPE ResetDeviceFormat(PCWSTR) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetDeviceFormat(PCWSTR, void*, void*) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetProcessingPeriod(PCWSTR, INT, PINT64, PINT64) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetProcessingPeriod(PCWSTR, PINT64) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetShareMode(PCWSTR, void*) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetShareMode(PCWSTR, void*) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetPropertyValue(PCWSTR, const PROPERTYKEY&, PROPVARIANT*) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetPropertyValue(PCWSTR, const PROPERTYKEY&, PROPVARIANT*) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetDefaultEndpoint(PCWSTR, ERole) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetEndpointVisibility(PCWSTR, INT) = 0;
};

struct Com {
    bool owns;
    Com() : owns(SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) {}
    ~Com() { if (owns) CoUninitialize(); }
};

template <class T> struct Ptr {
    T* p = nullptr;
    ~Ptr() { if (p) p->Release(); }
    T* operator->() const { return p; }
};

std::string utf8(const wchar_t* w)
{
    if (!w) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
    std::string s(n > 0 ? (size_t) n - 1 : 0, '\0');
    if (n > 1) WideCharToMultiByte(CP_UTF8, 0, w, -1, &s[0], n, nullptr, nullptr);
    return s;
}

std::string nameOf(IMMDevice* d)
{
    Ptr<IPropertyStore> store;
    if (FAILED(d->OpenPropertyStore(STGM_READ, &store.p))) return {};
    PROPVARIANT v;
    PropVariantInit(&v);
    std::string s;
    if (SUCCEEDED(store->GetValue(kFriendlyName, &v)) && v.vt == VT_LPWSTR) s = utf8(v.pwszVal);
    PropVariantClear(&v);
    return s;
}

IMMDeviceEnumerator* enumerator()
{
    IMMDeviceEnumerator* e = nullptr;
    CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void**) &e);
    return e;
}

std::wstring apoValue(const wchar_t* name)
{
    wchar_t s[600] {};
    DWORD size = sizeof s;
    return RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\EqualizerAPO", name, RRF_RT_REG_SZ, nullptr, s, &size) == ERROR_SUCCESS ? s : L"";
}
} // namespace

vx::ApoPlace vx::apoPlace()
{
    ApoPlace place;
    place.config = utf8(apoValue(L"ConfigPath").c_str());
    if (place.config.empty()) return place;
    Com com;
    Ptr<IMMDeviceEnumerator> en { enumerator() };
    Ptr<IMMDevice> dev;
    LPWSTR id = nullptr;
    if (!en.p || FAILED(en->GetDefaultAudioEndpoint(eRender, eMultimedia, &dev.p)) || FAILED(dev->GetId(&id))) return place;
    const std::wstring whole(id);
    CoTaskMemFree(id);
    HKEY key = nullptr;
    const auto path = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\MMDevices\\Audio\\Render\\" + whole.substr(whole.rfind(L'{')) + L"\\FxProperties";
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, path.c_str(), 0, KEY_READ, &key) != ERROR_SUCCESS) return place;
    wchar_t name[300], data[1000];
    for (DWORD i = 0;; ++i)
    {
        DWORD chars = 300, bytes = sizeof data - 2 * sizeof(wchar_t);
        std::fill(std::begin(data), std::end(data), L'\0');
        const auto r = RegEnumValueW(key, i, name, &chars, nullptr, nullptr, (BYTE*) data, &bytes);
        if (r == ERROR_MORE_DATA) continue;
        if (r != ERROR_SUCCESS) break;
        _wcsupr_s(data);
        // the two halves of the engine, before and after the mix
        place.here = place.here || wcsstr(data, L"EACD2258-FCAC-4FF4-B36D-419E924A6D79") != nullptr || wcsstr(data, L"EC1CC9CE-FAED-4822-828A-82A81A6F018F") != nullptr;
    }
    RegCloseKey(key);
    return place;
}

void vx::openApoWindow()
{
    const auto dir = apoValue(L"InstallPath");
    for (auto* exe : { L"\\DeviceSelector.exe", L"\\Configurator.exe" })  // its name since 1.4, and before
        if (GetFileAttributesW((dir + exe).c_str()) != INVALID_FILE_ATTRIBUTES)
        {
            ShellExecuteW(nullptr, nullptr, (dir + exe).c_str(), nullptr, dir.c_str(), SW_SHOWNORMAL);  // from its own folder, or it does not start
            return;
        }
}

std::string vx::defaultDeviceName(bool input)
{
    Com com;
    Ptr<IMMDeviceEnumerator> en { enumerator() };
    Ptr<IMMDevice> dev;
    if (!en.p || FAILED(en->GetDefaultAudioEndpoint(input ? eCapture : eRender, eMultimedia, &dev.p))) return {};
    return nameOf(dev.p);
}

bool vx::setDefaultDevice(const std::string& name, bool input)
{
    Com com;
    Ptr<IMMDeviceEnumerator> en { enumerator() };
    Ptr<IMMDeviceCollection> all;
    UINT count = 0;
    if (!en.p || FAILED(en->EnumAudioEndpoints(input ? eCapture : eRender, DEVICE_STATE_ACTIVE, &all.p)) || FAILED(all->GetCount(&count))) return false;
    for (UINT i = 0; i < count; ++i)
    {
        Ptr<IMMDevice> dev;
        if (FAILED(all->Item(i, &dev.p)) || nameOf(dev.p) != name) continue;
        LPWSTR id = nullptr;
        if (FAILED(dev->GetId(&id))) return false;
        Ptr<IPolicyConfig> pc;
        bool ok = SUCCEEDED(CoCreateInstance(kPolicyConfigClient, nullptr, CLSCTX_ALL, kIPolicyConfig, (void**) &pc.p));
        for (ERole role : { eConsole, eMultimedia, eCommunications })
            ok = ok && SUCCEEDED(pc->SetDefaultEndpoint(id, role));
        CoTaskMemFree(id);
        return ok;
    }
    return false;
}

// Asked 30 times a second, so a tap shorter than one poll also counts (low bit = pressed since last call)
// code: JUCE's, which names a key by its symbol: on a French keyboard the top row is & é ", Windows knows it by its digits
bool vx::animationsOff() { BOOL moves = TRUE; return SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &moves, 0) && !moves; }
bool vx::keyDown(int code)
{
    int vk = code & 0xffff;
    if (code > 0x20 && code < 0x10000 && !(code < 0x80 && std::isalnum(code)))
        if (const auto s = VkKeyScanW((WCHAR) code); s != -1) vk = s & 0xff;
    return vk > 0 && vk < 256 && (GetAsyncKeyState(vk) & 0x8001) != 0;
}

// ---------------------------------------------------------------- Windows' voices (SAPI)

namespace
{
std::wstring wide(const std::string& s)
{
    std::wstring w((size_t) MultiByteToWideChar(CP_UTF8, 0, s.data(), (int) s.size(), nullptr, 0), 0);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int) s.size(), w.data(), (int) w.size());
    return w;
}
std::string taken(LPWSTR s) { auto t = s != nullptr ? utf8(s) : std::string(); CoTaskMemFree(s); return t; }

// The older voices, then those of Windows 10 and 11
const wchar_t* const kShelves[] { L"HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Speech\\Voices", L"HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Speech_OneCore\\Voices" };
}

std::vector<vx::Speaker> vx::speakers()
{
    Com com;
    std::vector<Speaker> french, others;
    for (auto* shelf : kShelves)
    {
        Ptr<ISpObjectTokenCategory> all;
        Ptr<IEnumSpObjectTokens> list;
        if (FAILED(CoCreateInstance(__uuidof(SpObjectTokenCategory), nullptr, CLSCTX_ALL, __uuidof(ISpObjectTokenCategory), (void**) &all.p))
            || FAILED(all->SetId(shelf, FALSE)) || FAILED(all->EnumTokens(nullptr, nullptr, &list.p))) continue;
        for (;;)
        {
            Ptr<ISpObjectToken> one;
            Ptr<ISpDataKey> about;
            LPWSTR id = nullptr, name = nullptr, language = nullptr;
            if (list->Next(1, &one.p, nullptr) != S_OK) break;
            one->GetId(&id);
            one->GetStringValue(nullptr, &name);
            if (SUCCEEDED(one->OpenKey(L"Attributes", &about.p))) about->GetStringValue(L"Language", &language);
            Speaker s { taken(id), taken(name) };
            const auto code = taken(language);  // hexadecimal; the last two digits are the language alone: 0C is French, everywhere
            const bool fr = code.size() >= 2 && (code.substr(code.size() - 2) == "0C" || code.substr(code.size() - 2) == "0c");
            if (!s.id.empty() && !s.name.empty()) (fr ? french : others).push_back(s);
        }
    }
    french.insert(french.end(), others.begin(), others.end());
    return french;
}

bool vx::speak(const std::string& text, const std::string& speakerId, std::vector<int16_t>& pcm)
{
    static const GUID waveFormat { 0xc31adbae, 0x527f, 0x4ff5, { 0xa2, 0x30, 0xf6, 0x2b, 0xb6, 0x1f, 0xf7, 0x0c } };  // SPDFID_WaveFormatEx
    const WAVEFORMATEX f { WAVE_FORMAT_PCM, 1, 48000, 96000, 2, 16, 0 };
    Com com;
    Ptr<ISpVoice> voice;
    Ptr<ISpStream> out;
    Ptr<IStream> memory;
    if (FAILED(CoCreateInstance(__uuidof(SpVoice), nullptr, CLSCTX_ALL, __uuidof(ISpVoice), (void**) &voice.p))
        || FAILED(CoCreateInstance(__uuidof(SpStream), nullptr, CLSCTX_ALL, __uuidof(ISpStream), (void**) &out.p))
        || FAILED(CreateStreamOnHGlobal(nullptr, TRUE, &memory.p)) || FAILED(out->SetBaseStream(memory.p, waveFormat, &f)) || FAILED(voice->SetOutput(out.p, TRUE))) return false;
    Ptr<ISpObjectToken> who;
    if (!speakerId.empty() && SUCCEEDED(CoCreateInstance(__uuidof(SpObjectToken), nullptr, CLSCTX_ALL, __uuidof(ISpObjectToken), (void**) &who.p))
        && SUCCEEDED(who->SetId(nullptr, wide(speakerId).c_str(), FALSE))) voice->SetVoice(who.p);  // else Windows' own choice
    if (FAILED(voice->Speak(wide(text).c_str(), SPF_IS_NOT_XML, nullptr))) return false;
    STATSTG s {};
    ULONG got = 0;
    if (FAILED(memory->Stat(&s, STATFLAG_NONAME)) || FAILED(memory->Seek({}, STREAM_SEEK_SET, nullptr))) return false;
    pcm.resize((size_t) s.cbSize.QuadPart / 2);
    return !pcm.empty() && SUCCEEDED(memory->Read(pcm.data(), (ULONG) (pcm.size() * 2), &got)) && got == pcm.size() * 2;
}

// ---------------------------------------------------------------- The sound of one program

namespace
{
struct Process { DWORD parent; std::string exe; };
std::map<DWORD, Process> processes()
{
    std::map<DWORD, Process> all;
    const HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return all;
    PROCESSENTRY32W e {};
    e.dwSize = sizeof e;
    for (BOOL ok = Process32FirstW(snap, &e); ok; ok = Process32NextW(snap, &e)) all[e.th32ProcessID] = { e.th32ParentProcessID, utf8(e.szExeFile) };
    CloseHandle(snap);
    return all;
}

// audioclientactivationparams.h, which not every Windows kit has: AUDIOCLIENT_ACTIVATION_PARAMS
struct LoopbackOf { DWORD type = 1, pid = 0, mode = 0; };  // type 1: process loopback; mode 0: that program and what it started, 1: everything else

struct Activated final : IActivateAudioInterfaceCompletionHandler, IAgileObject
{
    std::atomic<ULONG> refs { 1 };
    const HANDLE done = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    virtual ~Activated() { CloseHandle(done); }
    HRESULT STDMETHODCALLTYPE ActivateCompleted(IActivateAudioInterfaceAsyncOperation*) override { SetEvent(done); return S_OK; }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void** out) override
    {
        if (id == __uuidof(IUnknown) || id == __uuidof(IActivateAudioInterfaceCompletionHandler)) *out = static_cast<IActivateAudioInterfaceCompletionHandler*>(this);
        else if (id == __uuidof(IAgileObject)) *out = static_cast<IAgileObject*>(this);
        else { *out = nullptr; return E_NOINTERFACE; }
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
    ULONG STDMETHODCALLTYPE Release() override { const ULONG left = --refs; if (left == 0) delete this; return left; }
};
}

std::vector<std::string> vx::soundPrograms()
{
    Com com;
    std::set<std::string> found;
    const auto all = processes();
    Ptr<IMMDeviceEnumerator> devices { enumerator() };
    Ptr<IMMDeviceCollection> outputs;
    UINT n = 0;
    if (devices.p == nullptr || FAILED(devices->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &outputs.p)) || FAILED(outputs->GetCount(&n))) return {};
    for (UINT d = 0; d < n; ++d)
    {
        Ptr<IMMDevice> device;
        Ptr<IAudioSessionManager2> manager;
        Ptr<IAudioSessionEnumerator> sessions;
        int count = 0;
        if (FAILED(outputs->Item(d, &device.p)) || FAILED(device->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, (void**) &manager.p))
            || FAILED(manager->GetSessionEnumerator(&sessions.p)) || FAILED(sessions->GetCount(&count))) continue;
        for (int s = 0; s < count; ++s)
        {
            Ptr<IAudioSessionControl> one;
            Ptr<IAudioSessionControl2> more;
            AudioSessionState state = AudioSessionStateExpired;
            DWORD pid = 0;
            if (FAILED(sessions->GetSession(s, &one.p)) || FAILED(one->GetState(&state)) || state == AudioSessionStateExpired
                || FAILED(one->QueryInterface(__uuidof(IAudioSessionControl2), (void**) &more.p)) || more->IsSystemSoundsSession() == S_OK
                || FAILED(more->GetProcessId(&pid)) || pid == 0 || pid == GetCurrentProcessId()) continue;
            if (const auto it = all.find(pid); it != all.end()) found.insert(it->second.exe);
        }
    }
    return { found.begin(), found.end() };
}

uint32_t vx::findProgram(const std::string& exe)
{
    const auto all = processes();
    for (auto& [pid, p] : all)
    {
        if (_stricmp(p.exe.c_str(), exe.c_str()) != 0) continue;
        const auto parent = all.find(p.parent);  // Discord and the browsers are ten processes: the one that started the others
        if (parent == all.end() || _stricmp(parent->second.exe.c_str(), exe.c_str()) != 0) return pid;
    }
    return 0;
}

struct vx::Loopback::Impl
{
    std::atomic<State> state { State::starting };
    const HANDLE quit = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    std::thread thread;

    Impl(uint32_t pid, Heard heard) : thread([this, pid, heard = std::move(heard)] { if (!run(pid, heard)) state = State::refused; }) {}
    ~Impl() { SetEvent(quit); thread.join(); CloseHandle(quit); }

    bool run(uint32_t pid, const Heard& heard)
    {
        struct Mta { Mta() { CoInitializeEx(nullptr, COINIT_MULTITHREADED); } ~Mta() { CoUninitialize(); } } com;
        using Activate = HRESULT(STDAPICALLTYPE*)(LPCWSTR, REFIID, PROPVARIANT*, IActivateAudioInterfaceCompletionHandler*, IActivateAudioInterfaceAsyncOperation**);
        const auto activate = (Activate) (void*) GetProcAddress(LoadLibraryW(L"mmdevapi.dll"), "ActivateAudioInterfaceAsync");
        if (activate == nullptr) return false;

        LoopbackOf of;
        of.pid = pid != 0 ? pid : GetCurrentProcessId();
        of.mode = pid != 0 ? 0 : 1;
        PROPVARIANT v {};
        v.vt = VT_BLOB;
        v.blob.cbSize = sizeof of;
        v.blob.pBlobData = (BYTE*) &of;
        Ptr<Activated> waiter { new Activated };
        Ptr<IActivateAudioInterfaceAsyncOperation> operation;
        Ptr<IUnknown> made;
        Ptr<IAudioClient> client;
        Ptr<IAudioCaptureClient> capture;
        HRESULT result = E_FAIL;
        if (FAILED(activate(L"VAD\\Process_Loopback", __uuidof(IAudioClient), &v, waiter.p, &operation.p))) return false;
        const HANDLE either[] { quit, waiter->done };
        if (WaitForMultipleObjects(2, either, FALSE, 5000) != WAIT_OBJECT_0 + 1) return false;
        if (FAILED(operation->GetActivateResult(&result, &made.p)) || FAILED(result) || made.p == nullptr
            || FAILED(made->QueryInterface(__uuidof(IAudioClient), (void**) &client.p))) return false;

        const WAVEFORMATEX format { WAVE_FORMAT_IEEE_FLOAT, 2, 48000, 48000 * 8, 8, 32, 0 };
        const DWORD flags = 0x00020000 | 0x00040000 | 0x80000000 | 0x08000000;  // loopback, event, converted to our format, with the good resampler
        const HANDLE ready = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        struct Close { HANDLE h; ~Close() { CloseHandle(h); } } close { ready };
        if (FAILED(client->Initialize(AUDCLNT_SHAREMODE_SHARED, flags, 200000, 0, &format, nullptr)) || FAILED(client->SetEventHandle(ready))
            || FAILED(client->GetService(__uuidof(IAudioCaptureClient), (void**) &capture.p)) || FAILED(client->Start())) return false;
        state = State::on;
        const std::vector<float> silence(48000 * 2);
        const HANDLE next[] { quit, ready };
        while (WaitForMultipleObjects(2, next, FALSE, 1000) != WAIT_OBJECT_0)
        {
            UINT32 frames = 0;
            while (SUCCEEDED(capture->GetNextPacketSize(&frames)) && frames > 0)
            {
                BYTE* data = nullptr;
                DWORD about = 0;
                if (FAILED(capture->GetBuffer(&data, &frames, &about, nullptr, nullptr))) break;
                heard((about & AUDCLNT_BUFFERFLAGS_SILENT) != 0 ? silence.data() : (const float*) data, (int) std::min<UINT32>(frames, 48000));
                capture->ReleaseBuffer(frames);
            }
        }
        client->Stop();
        return true;
    }
};

#else
// On Linux, for testing the interface only: the program is whatever plays into the test sound server's "appli" output
std::vector<std::string> vx::soundPrograms() { return { "chrome.exe", "Discord.exe", "Spotify.exe" }; }
uint32_t vx::findProgram(const std::string& exe) { return exe == "chrome.exe" ? 0 : 1; }
struct vx::Loopback::Impl
{
    std::atomic<State> state { State::on };
    std::atomic<bool> quit { false };
    std::thread thread;
    Impl(uint32_t, Heard heard) : thread([this, heard = std::move(heard)]
    {
        FILE* f = popen("exec parec -d appli.monitor --format=float32le --rate=48000 --channels=2 --raw --latency-msec=20", "r");
        std::vector<float> x(960);
        while (f != nullptr && !quit && fread(x.data(), 4, x.size(), f) == x.size()) heard(x.data(), (int) x.size() / 2);
        if (f != nullptr) pclose(f);
    }) {}
    ~Impl() { quit = true; thread.join(); }
};

// One voice, that hums
std::vector<vx::Speaker> vx::speakers() { return { { "hortense", "Microsoft Hortense Desktop - French" }, { "zira", "Microsoft Zira Desktop - English (United States)" } }; }
bool vx::speak(const std::string& text, const std::string&, std::vector<int16_t>& pcm)
{
    pcm.resize(text.size() * 3000);
    for (size_t i = 0; i < pcm.size(); ++i) pcm[i] = (int16_t) ((i / 200) % 2 != 0 ? 5000 : -5000);
    return true;
}
// VISXEUR_APO: a folder that stands for the engine's
vx::ApoPlace vx::apoPlace() { const char* dir = std::getenv("VISXEUR_APO"); return { dir != nullptr ? dir : "", dir != nullptr && std::getenv("VISXEUR_APO_AWAY") == nullptr }; }
void vx::openApoWindow() {}
std::string vx::defaultDeviceName(bool input) { return input ? "" : "Casque de test"; }
bool vx::setDefaultDevice(const std::string&, bool) { return false; }
bool vx::animationsOff() { return false; }
bool vx::keyDown(int) { return false; }
#endif

vx::Loopback::Loopback() = default;
vx::Loopback::~Loopback() = default;
void vx::Loopback::start(uint32_t pid, Heard heard) { stop(); impl = std::make_unique<Impl>(pid, std::move(heard)); }
void vx::Loopback::stop() { impl = nullptr; }
vx::Loopback::State vx::Loopback::state() const { return impl == nullptr ? State::off : impl->state.load(); }
