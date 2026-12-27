#include "Platform.h"
#include "Balance.h"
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
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <aclapi.h>
#include <audioclient.h>
#include <audiopolicy.h>
#include <bcrypt.h>
#include <endpointvolume.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mmdeviceapi.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <sapi.h>
#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "ws2_32.lib")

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

// HKEY_LOCAL_MACHINE: a text, "" when there is none
std::wstring kept(const std::wstring& key, const std::wstring& name)
{
    wchar_t s[600] {};
    DWORD size = sizeof s;
    return RegGetValueW(HKEY_LOCAL_MACHINE, key.c_str(), name.c_str(), RRF_RT_REG_SZ, nullptr, s, &size) == ERROR_SUCCESS ? s : L"";
}

const std::wstring kApo = L"SOFTWARE\\EqualizerAPO", kOutputs = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\MMDevices\\Audio\\Render\\";
const wchar_t* const kBefore = L"{EACD2258-FCAC-4FF4-B36D-419E924A6D79}";  // the two halves of the engine, before and after the mix
const wchar_t* const kAfter = L"{EC1CC9CE-FAED-4822-828A-82A81A6F018F}";
const wchar_t* const kNoEffects = L"{1da5d803-d492-4edd-8c23-e0c0ffee7f0e},5";  // Windows' setting that switches off every effect of an output

// The Windows default output, as the registry names it: "{...}"
std::wstring defaultOutput()
{
    Com com;
    Ptr<IMMDeviceEnumerator> en { enumerator() };
    Ptr<IMMDevice> dev;
    LPWSTR id = nullptr;
    if (!en.p || FAILED(en->GetDefaultAudioEndpoint(eRender, eMultimedia, &dev.p)) || FAILED(dev->GetId(&id))) return {};
    const std::wstring whole(id);
    CoTaskMemFree(id);
    return whole.substr(whole.rfind(L'{'));
}
} // namespace

vx::ApoPlace vx::apoPlace()
{
    ApoPlace place;
    place.config = utf8(kept(kApo, L"ConfigPath").c_str());
    if (place.config.empty()) return place;
    int major = 0, minor = 0;
    swscanf_s(kept(L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\EqualizerAPO", L"DisplayVersion").c_str(), L"%d.%d", &major, &minor);
    place.recent = major * 100 + minor >= 104;  // the first that says whether it runs
    HKEY key = nullptr;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, (kOutputs + defaultOutput() + L"\\FxProperties").c_str(), 0, KEY_READ, &key) != ERROR_SUCCESS) return place;
    wchar_t name[300], data[1000];
    for (DWORD i = 0;; ++i)
    {
        DWORD chars = 300, bytes = sizeof data - 2 * sizeof(wchar_t);
        std::fill(std::begin(data), std::end(data), L'\0');
        const auto r = RegEnumValueW(key, i, name, &chars, nullptr, nullptr, (BYTE*) data, &bytes);
        if (r == ERROR_MORE_DATA) continue;
        if (r != ERROR_SUCCESS) break;
        _wcsupr_s(data);
        place.here = place.here || wcsstr(data, kBefore) != nullptr || wcsstr(data, kAfter) != nullptr;
    }
    DWORD off = 0, size = sizeof off;
    if (RegGetValueW(key, nullptr, kNoEffects, RRF_RT_REG_DWORD, nullptr, &off, &size) == ERROR_SUCCESS && off != 0) place.here = false;
    RegCloseKey(key);
    return place;
}

bool vx::fullScreen()
{
    QUERY_USER_NOTIFICATION_STATE st {};
    return SUCCEEDED(SHQueryUserNotificationState(&st)) && (st == QUNS_BUSY || st == QUNS_RUNNING_D3D_FULL_SCREEN);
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

// ---------------------------------------------------------------- The sound of a video (Media Foundation)

bool vx::soundOf(const std::string& path, double seconds, std::vector<int16_t>& pcm, int& channels, double& rate)
{
    Com com;
    // Missing on the "N" editions of Windows. These DLLs are loaded on first use (CMakeLists.txt), so the app itself still starts there
    if (LoadLibraryExW(L"mfplat.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32) == nullptr || LoadLibraryExW(L"mfreadwrite.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32) == nullptr
        || FAILED(MFStartup(MF_VERSION, MFSTARTUP_LITE))) return false;
    struct Down { ~Down() { MFShutdown(); } } down;
    constexpr auto sound = (DWORD) MF_SOURCE_READER_FIRST_AUDIO_STREAM;
    Ptr<IMFSourceReader> r;
    Ptr<IMFMediaType> want;
    if (FAILED(MFCreateSourceReaderFromURL(wide(path).c_str(), nullptr, &r.p)) || FAILED(r->SetStreamSelection((DWORD) MF_SOURCE_READER_ALL_STREAMS, FALSE))
        || FAILED(r->SetStreamSelection(sound, TRUE)) || FAILED(MFCreateMediaType(&want.p)) || FAILED(want->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio))
        || FAILED(want->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM)) || FAILED(want->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16)) || FAILED(r->SetCurrentMediaType(sound, nullptr, want.p))) return false;

    pcm.clear();
    UINT32 lanes = 0, hz = 0;
    for (bool known = false; hz == 0 || (double) pcm.size() < seconds * hz * channels;)
    {
        DWORD about = 0;
        Ptr<IMFSample> piece;
        if (FAILED(r->ReadSample(sound, 0, nullptr, &about, nullptr, &piece.p)) || (about & (MF_SOURCE_READERF_ERROR | MF_SOURCE_READERF_ENDOFSTREAM)) != 0) break;
        if (!known || (about & MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED) != 0)  // some phones' files only say their real rate once they are read
        {
            Ptr<IMFMediaType> is;
            UINT32 l = 0, h = 0, bits = 0;
            if (FAILED(r->GetCurrentMediaType(sound, &is.p)) || FAILED(is->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS, &l)) || FAILED(is->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, &h))
                || FAILED(is->GetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, &bits)) || bits != 16 || l == 0 || h == 0 || (!pcm.empty() && (l != lanes || h != hz))) break;
            lanes = l;
            hz = h;
            channels = l == 1 ? 1 : 2;
            known = true;
        }
        if (piece.p == nullptr) continue;
        Ptr<IMFMediaBuffer> all;
        BYTE* data = nullptr;
        DWORD bytes = 0;
        if (FAILED(piece->ConvertToContiguousBuffer(&all.p)) || FAILED(all->Lock(&data, nullptr, &bytes))) break;
        const auto* x = (const int16_t*) data;
        for (DWORD f = 0; f < bytes / 2 / lanes; ++f, x += lanes)
        {
            if (lanes <= 2) pcm.insert(pcm.end(), x, x + lanes);
            else for (int side : { 0, 1 }) pcm.push_back((int16_t) ((x[side] * 10 + x[2] * 7) / 17));  // 5.1: what is said comes from the middle
        }
        all->Unlock();
    }
    rate = hz;
    return !pcm.empty();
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

// Each sound the programs have open, this app's own aside. To play: eRender, or to listen: eCapture
template <class Found> static void eachSound(EDataFlow way, Found found)
{
    Com com;
    const auto all = processes();
    Ptr<IMMDeviceEnumerator> devices { enumerator() };
    Ptr<IMMDeviceCollection> ends;
    UINT n = 0;
    if (devices.p == nullptr || FAILED(devices->EnumAudioEndpoints(way, DEVICE_STATE_ACTIVE, &ends.p)) || FAILED(ends->GetCount(&n))) return;
    for (UINT d = 0; d < n; ++d)
    {
        Ptr<IMMDevice> device;
        Ptr<IAudioSessionManager2> manager;
        Ptr<IAudioSessionEnumerator> sessions;
        int count = 0;
        if (FAILED(ends->Item(d, &device.p)) || FAILED(device->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, (void**) &manager.p))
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
            if (const auto it = all.find(pid); it != all.end()) found(it->second.exe, device.p, state);
        }
    }
}

std::vector<std::string> vx::soundPrograms()
{
    std::set<std::string> found;
    eachSound(eRender, [&](const std::string& exe, IMMDevice*, AudioSessionState) { found.insert(exe); });
    return { found.begin(), found.end() };
}

std::vector<vx::Ear> vx::listeners()
{
    std::set<std::pair<std::string, std::string>> found;
    eachSound(eCapture, [&](const std::string& exe, IMMDevice* mic, AudioSessionState state) { if (state == AudioSessionStateActive) found.insert({ exe, nameOf(mic) }); });
    std::vector<Ear> ears;
    for (auto& [exe, mic] : found) ears.push_back({ exe, mic });
    return ears;
}

bool vx::micRefused()
{
    Com com;
    Ptr<IMMDeviceEnumerator> en { enumerator() };
    Ptr<IMMDevice> dev;
    Ptr<IAudioClient> sound;
    WAVEFORMATEX* format = nullptr;
    HRESULT said = E_FAIL;
    if (en.p != nullptr && SUCCEEDED(en->GetDefaultAudioEndpoint(eCapture, eConsole, &dev.p))
        && SUCCEEDED(said = dev->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**) &sound.p)) && SUCCEEDED(said = sound->GetMixFormat(&format)))
        said = sound->Initialize(AUDCLNT_SHAREMODE_SHARED, 0, 1000000, 0, format, nullptr);
    CoTaskMemFree(format);
    return said == E_ACCESSDENIED;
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

// ---------------------------------------------------------------- The game against the friends

struct vx::Levels::Impl
{
    struct One
    {
        Ptr<ISimpleAudioVolume> volume;
        Ptr<IAudioMeterInformation> meter;
        std::string who;  // the same each time this program runs: what Windows itself remembers its volume by
        bool friends = false, here = false;
        Share share;
        float now = 0.0f, next = 0.0f;
    };

    const std::wstring file;
    std::atomic<float> side { 0.0f };
    std::atomic<bool> duck { false }, quit { false }, speaks { false };
    const HANDLE wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    std::map<std::string, One> all;  // by the session's own name
    Owned away;                      // the programs that are closed, and would come back with our volume
    std::string written;
    std::thread thread;

    explicit Impl(const std::string& f) : file(wide(f)) { away = ownedFrom(written = read()); thread = std::thread([this] { run(); }); }
    ~Impl() { quit = true; SetEvent(wake); thread.join(); CloseHandle(wake); }

    std::string read() const
    {
        std::string text;
        if (FILE* f = _wfopen(file.c_str(), L"rb")) { char part[4096]; for (size_t n; (n = fread(part, 1, sizeof part, f)) > 0;) text.append(part, n); fclose(f); }
        return text;
    }
    void write(const std::string& text)
    {
        if (text == written) return;
        if (text.empty()) DeleteFileW(file.c_str());
        else if (FILE* f = _wfopen(file.c_str(), L"wb")) { fwrite(text.data(), 1, text.size(), f); fclose(f); }
        written = text;
    }

    // The programs that have a sound open now
    void look()
    {
        for (auto& one : all) one.second.here = false;
        std::map<DWORD, Process> running;
        std::set<std::string> back;
        Ptr<IMMDeviceEnumerator> devices { enumerator() };
        Ptr<IMMDeviceCollection> outputs;
        UINT n = 0;
        if (devices.p != nullptr && SUCCEEDED(devices->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &outputs.p))) outputs->GetCount(&n);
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
                Ptr<IAudioSessionControl> control;
                Ptr<IAudioSessionControl2> more;
                AudioSessionState state = AudioSessionStateExpired;
                DWORD pid = 0;
                LPWSTR its = nullptr, who = nullptr;
                if (FAILED(sessions->GetSession(s, &control.p)) || FAILED(control->GetState(&state)) || state == AudioSessionStateExpired
                    || FAILED(control->QueryInterface(__uuidof(IAudioSessionControl2), (void**) &more.p)) || more->IsSystemSoundsSession() == S_OK
                    || FAILED(more->GetProcessId(&pid)) || pid == 0 || pid == GetCurrentProcessId() || FAILED(more->GetSessionInstanceIdentifier(&its))) continue;
                const auto id = taken(its);
                if (const auto it = all.find(id); it != all.end()) { it->second.here = true; continue; }
                Ptr<ISimpleAudioVolume> volume;
                float now = 0.0f;
                if (FAILED(control->QueryInterface(__uuidof(ISimpleAudioVolume), (void**) &volume.p)) || FAILED(volume->GetMasterVolume(&now)) || FAILED(more->GetSessionIdentifier(&who))) continue;
                if (running.empty()) running = processes();
                Share share;
                share.own = now;
                const auto name = taken(who);
                for (auto& [other, o] : all) if (o.who == name) share.own = std::max(share.own, o.share.own);  // Windows gave it the volume we put on its other sound
                if (const auto it = away.find(name); it != away.end()) { share.own = std::max(share.own, it->second); back.insert(name); }
                auto& one = all[id];
                std::swap(one.volume.p, volume.p);
                control->QueryInterface(__uuidof(IAudioMeterInformation), (void**) &one.meter.p);
                one.who = name;
                one.friends = isVoiceChat(running[pid].exe);
                one.here = true;
                one.share = share;
            }
        }
        for (auto& name : back) away.erase(name);
        for (auto it = all.begin(); it != all.end();)
        {
            if (it->second.here) { ++it; continue; }
            if (it->second.share.put >= 0.0f && it->second.share.put < it->second.share.own - 0.002f) away[it->second.who] = it->second.share.own;
            it = all.erase(it);
        }
    }

    void run()
    {
        Com com;
        Duck down;
        for (ULONGLONG looked = 0;;)
        {
            const bool last = quit, ducks = duck && !last;
            const float s = side;
            const bool on = !last && (s != 0.0f || ducks);
            if (!on && all.empty() && away.empty()) { if (last) return; WaitForSingleObject(wake, INFINITE); looked = 0; continue; }
            if (const auto t = GetTickCount64(); looked == 0 || t - looked >= 2000) { looked = t; look(); }

            float heard = 0.0f, peak = 0.0f;
            bool friends = false;
            for (auto& [id, one] : all)
                if (one.friends) { friends = true; if (one.meter.p != nullptr && SUCCEEDED(one.meter->GetPeakValue(&peak))) heard = std::max(heard, peak); }
            if (ducks) speaks = down.step(heard); else { down = {}; speaks = false; }

            Owned kept = away;
            for (auto& [id, one] : all)
            {
                if (FAILED(one.volume->GetMasterVolume(&one.now))) one.now = one.share.put >= 0.0f ? one.share.put : one.share.own;
                one.next = one.share.next(one.now, !on ? 1.0f : shareOf(s, one.friends) * (one.friends ? 1.0f : down.gain));
                if (on) kept[one.who] = std::max(kept[one.who], one.share.own);
            }
            if (on) write(textOf(kept));  // before anything is changed
            for (auto& [id, one] : all) if (std::abs(one.next - one.now) > 0.002f) one.volume->SetMasterVolume(one.next, nullptr);
            if (!on) { all.clear(); write(textOf(away)); }
            if (last) return;
            // Until the volume is back too: the friend may hang up in the middle of a word
            WaitForSingleObject(wake, on ? (ducks && (friends || down.gain < 1.0f) ? Duck::kStep : 2000) : away.empty() ? 0 : 10000);
        }
    }
};
void vx::Levels::set(float side, bool duck) { impl->side = side; impl->duck = duck; SetEvent(impl->wake); }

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
            HRESULT alive;
            while (SUCCEEDED(alive = capture->GetNextPacketSize(&frames)) && frames > 0)
            {
                BYTE* data = nullptr;
                DWORD about = 0;
                if (FAILED(capture->GetBuffer(&data, &frames, &about, nullptr, nullptr))) break;
                heard((about & AUDCLNT_BUFFERFLAGS_SILENT) != 0 ? silence.data() : (const float*) data, (int) std::min<UINT32>(frames, 48000));
                capture->ReleaseBuffer(frames);
            }
            if (FAILED(alive)) { state = State::off; return true; }  // Windows' sound was restarted: the one who listens starts again
        }
        client->Stop();
        return true;
    }
};

// ---------------------------------------------------------------- Equalizer APO, put in place: what its own window does when an output is ticked in it

namespace
{
// Its installer 1.4.2 for 64-bit Windows, as its site gives it (whose MD5 for it is 410aab9749ae4673b950bc29a4eb226f). No other file is ever run
// shortcut: Windows on ARM needs another one, the player is sent to the site there
const char* const kInstaller = "7403be7427bbe1936a40dded082829b6e217fc4f5990fee5cba501f0ae055afa";

// That file, held so that nobody can change it while it is used. INVALID_HANDLE_VALUE: it is another one
HANDLE official(const std::wstring& path)
{
    const HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) return file;
    std::vector<UCHAR> all(13000000);
    UCHAR sum[32] {};
    DWORD size = 0;
    std::string hex;
    if (ReadFile(file, all.data(), (DWORD) all.size(), &size, nullptr) && BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, all.data(), size, sum, sizeof sum) == 0)
        for (auto x : sum) { char two[3]; std::snprintf(two, sizeof two, "%02x", x); hex += two; }
    if (hex == kInstaller) return file;
    CloseHandle(file);
    return INVALID_HANDLE_VALUE;
}

bool install(const std::wstring& path)
{
    const HANDLE file = official(path);
    if (file == INVALID_HANDLE_VALUE) return false;
    STARTUPINFOW how {};
    how.cb = sizeof how;
    PROCESS_INFORMATION it {};
    std::wstring line = L"\"" + path + L"\" /S";
    DWORD code = 1;
    if (CreateProcessW(path.c_str(), line.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &how, &it))
    {
        // Even silent, it starts the window where the outputs are ticked and waits for it. Output does that part: the window is ended before it shows
        for (int i = 0; i < 2400 && WaitForSingleObject(it.hProcess, 50) == WAIT_TIMEOUT; ++i)
            for (auto& [pid, p] : processes())
                if (p.parent == it.dwProcessId && p.exe == "DeviceSelector.exe")
                    if (const HANDLE h = OpenProcess(PROCESS_TERMINATE, FALSE, pid)) { TerminateProcess(h, 0); CloseHandle(h); }
        GetExitCodeProcess(it.hProcess, &code);  // 259: still there after two minutes
        CloseHandle(it.hThread);
        CloseHandle(it.hProcess);
    }
    CloseHandle(file);
    return code == 0;
}

bool write(const std::wstring& key, const std::wstring& name, const std::wstring& text, DWORD type = REG_SZ)
{
    const std::wstring ended = text + L'\0';  // a list ends with two zeros
    return RegSetKeyValueW(HKEY_LOCAL_MACHINE, key.c_str(), name.c_str(), type, ended.c_str(), (DWORD) ((text.size() + (type == REG_MULTI_SZ ? 2 : 1)) * sizeof(wchar_t))) == ERROR_SUCCESS;
}
void drop(const std::wstring& key, const std::wstring& name) { RegDeleteKeyValueW(HKEY_LOCAL_MACHINE, key.c_str(), name.c_str()); }
bool there(const std::wstring& key, const std::wstring& name) { return RegGetValueW(HKEY_LOCAL_MACHINE, key.c_str(), name.c_str(), RRF_RT_ANY, nullptr, nullptr, nullptr) == ERROR_SUCCESS; }
bool there(const std::wstring& key)
{
    HKEY h = nullptr;
    const bool yes = RegOpenKeyExW(HKEY_LOCAL_MACHINE, key.c_str(), 0, KEY_READ, &h) == ERROR_SUCCESS;
    if (yes) RegCloseKey(h);
    return yes;
}

// Some outputs are closed even to administrators: they become the owners and get the right to write, which its uninstaller needs as well
bool allow(const std::wstring& key)
{
    auto name = L"MACHINE\\" + key;
    BYTE admins[SECURITY_MAX_SID_SIZE];
    DWORD size = sizeof admins;
    HANDLE token = nullptr;
    TOKEN_PRIVILEGES owner {};
    owner.PrivilegeCount = 1;
    owner.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
    if (!CreateWellKnownSid(WinBuiltinAdministratorsSid, nullptr, admins, &size) || !LookupPrivilegeValueW(nullptr, L"SeTakeOwnershipPrivilege", &owner.Privileges[0].Luid)
        || !OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES, &token)) return false;
    AdjustTokenPrivileges(token, FALSE, &owner, 0, nullptr, nullptr);
    CloseHandle(token);
    PACL before = nullptr, after = nullptr;
    PSECURITY_DESCRIPTOR whole = nullptr;
    EXPLICIT_ACCESSW all {};
    all.grfAccessPermissions = KEY_ALL_ACCESS;
    all.grfAccessMode = SET_ACCESS;
    all.grfInheritance = SUB_CONTAINERS_AND_OBJECTS_INHERIT;
    BuildTrusteeWithSidW(&all.Trustee, admins);
    const bool ok = SetNamedSecurityInfoW(name.data(), SE_REGISTRY_KEY, OWNER_SECURITY_INFORMATION, admins, nullptr, nullptr, nullptr) == ERROR_SUCCESS
                 && GetNamedSecurityInfoW(name.c_str(), SE_REGISTRY_KEY, DACL_SECURITY_INFORMATION, nullptr, nullptr, &before, nullptr, &whole) == ERROR_SUCCESS
                 && SetEntriesInAclW(1, &all, before, &after) == ERROR_SUCCESS
                 && SetNamedSecurityInfoW(name.data(), SE_REGISTRY_KEY, DACL_SECURITY_INFORMATION, nullptr, nullptr, after, nullptr) == ERROR_SUCCESS;
    LocalFree(after);
    LocalFree(whole);
    return ok;
}

// The service every sound of Windows goes through, stopped and started again with the ones that lean on it: a second or two of silence
bool restartSound()
{
    struct Service { SC_HANDLE h; ~Service() { if (h != nullptr) CloseServiceHandle(h); } };
    const Service all { OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT) };
    const auto open = [&](const std::wstring& name) { return OpenServiceW(all.h, name.c_str(), SERVICE_START | SERVICE_STOP | SERVICE_QUERY_STATUS | SERVICE_ENUMERATE_DEPENDENTS); };
    const auto reach = [](SC_HANDLE s, DWORD wanted)
    {
        SERVICE_STATUS now {};
        for (int i = 0; i < 400 && QueryServiceStatus(s, &now); ++i, Sleep(50))
        {
            if (now.dwCurrentState == wanted) return true;
            if (wanted == SERVICE_STOPPED && now.dwCurrentState == SERVICE_RUNNING) ControlService(s, SERVICE_CONTROL_STOP, &now);
            if (wanted == SERVICE_RUNNING && now.dwCurrentState == SERVICE_STOPPED) StartServiceW(s, 0, nullptr);  // the first time is not always the right one
        }
        return false;
    };
    const Service sound { open(L"AudioSrv") };
    std::vector<ENUM_SERVICE_STATUSW> leaning(1000);
    DWORD more = 0, count = 0;
    if (!EnumDependentServicesW(sound.h, SERVICE_ACTIVE, leaning.data(), (DWORD) (leaning.size() * sizeof leaning[0]), &more, &count)) count = 0;
    bool ok = true;
    for (DWORD i = 0; ok && i < count; ++i) ok = reach(Service { open(leaning[i].lpServiceName) }.h, SERVICE_STOPPED);
    ok = ok && reach(sound.h, SERVICE_STOPPED);
    ok = reach(sound.h, SERVICE_RUNNING) && ok;  // whatever happened above, the sound comes back
    while (count-- > 0) StartServiceW(Service { open(leaning[count].lpServiceName) }.h, 0, nullptr);
    return ok;
}

// One playback device and the effects Windows runs on it
struct Output
{
    const std::wstring id, fx, notes;
    std::map<int, std::wstring> was;  // the driver's own effect in each slot, or the marks its uninstaller knows: "!VALUE" nothing, "!KEY" no list at all
    // The slots before and after the mix that the engine can take. Which ones Windows really uses depends on the driver: the likeliest first
    std::vector<std::pair<int, int>> places { { 5, 7 }, { 5, 6 }, { 1, 2 } };

    static std::wstring effect(int slot) { return L"{d04e05a6-594b-4fb6-a80d-01af5eed7d1d}," + std::to_wstring(slot); }
    static std::wstring modes(int slot) { return L"{d3993a3f-99c2-4402-b5ec-a92a0367664b}," + std::to_wstring(slot); }
    static bool nothing(const std::wstring& v) { return v.empty() || v[0] == L'!'; }

    explicit Output(const std::wstring& guid) : id(guid), fx(kOutputs + guid + L"\\FxProperties"), notes(kApo + L"\\Child APOs\\" + guid)
    {
        const bool none = !there(fx);
        const auto has = [&](int slot) { return there(fx, effect(slot)); };
        std::set<int> ours;
        for (int slot : { 1, 2, 5, 6, 7 })
        {
            auto& v = was[slot] = none ? L"!KEY" : has(slot) ? kept(fx, effect(slot)) : L"!VALUE";
            if (_wcsicmp(v.c_str(), kBefore) != 0 && _wcsicmp(v.c_str(), kAfter) != 0) continue;
            ours.insert(slot);
            v = L"!VALUE";
        }
        int first = 0;
        if (!ours.empty())  // already there: the driver's own effects are in the notes
        {
            for (auto& [slot, v] : was) if (there(notes, effect(slot))) v = kept(notes, effect(slot));
            first = ours.count(7) != 0 ? 0 : ours.count(5) + ours.count(6) != 0 ? 1 : 2;
        }
        else if (none || ((has(1) || has(2)) && !has(5) && !has(6) && !has(7) && !has(13) && !has(14) && !has(15))) first = 2;  // an old driver
        else if (there(kOutputs + guid + L"\\Properties", L"{b3f8fa53-0004-438e-9003-51a46e139bfc},41")) first = 1;  // Bluetooth, two outputs in one
        std::rotate(places.begin(), places.begin() + first, places.begin() + first + 1);
    }

    // The engine plays the driver's effects inside its own, and the notes let its uninstaller put everything back
    bool take(int before, int after) const
    {
        HKEY list = nullptr;
        const auto open = [&] { return RegCreateKeyExW(HKEY_LOCAL_MACHINE, fx.c_str(), 0, nullptr, 0, KEY_QUERY_VALUE | KEY_SET_VALUE, nullptr, &list, nullptr) == ERROR_SUCCESS; };
        if (!open() && (!allow(kOutputs + id) || !open())) return false;
        RegCloseKey(list);

        auto first = was.at(before), last = was.at(after);
        if (nothing(first) && nothing(last)) { first = was.at(before == 1 ? 5 : 1); last = was.at(before == 1 ? 6 : 2); }
        bool ok = write(notes, L"PreMixChild", nothing(first) ? L"" : first) && write(notes, L"PostMixChild", nothing(last) ? L"" : last)
               && write(notes, L"AllowSilentBufferModification", L"false") && write(notes, L"Version", L"2");
        for (auto& [slot, v] : was) ok = ok && write(notes, effect(slot), v);
        if (was.at(1) == L"!KEY") ok = ok && write(fx, L"{b725f130-47ef-101a-a5f1-02608c9eebac},10", L"Equalizer APO");
        if (!ok) return false;

        for (auto& [slot, v] : was)
        {
            if (slot == before || slot == after)
                ok = ok && write(fx, effect(slot), slot == before ? kBefore : kAfter)
                  && (before == 1 || there(fx, modes(slot)) || write(fx, modes(slot), L"{C18E2F7E-933D-4965-B7D1-1EEF228D2AF3}", REG_MULTI_SZ));
            else if (before == 1 || slot < 5 || nothing(v)) drop(fx, effect(slot));
            else ok = ok && write(fx, effect(slot), v);  // back, if an earlier try had taken it
        }
        drop(fx, kNoEffects);
        return ok;
    }

    // Restarts Windows' sound and plays a silence there. While the engine's settings name a pipe, each half that Windows loads says so in it, and
    // says it again once the driver's effect runs inside. 30: all is well; 20: only the half after the mix, the one Apo.h needs; -1: no restart
    static constexpr int kAll = 30, kEnough = 17;
    int hear() const
    {
        const auto alone = [&](const wchar_t* child) { const auto c = kept(notes, child); return c.empty() || c == L"{00000000-0000-0000-0000-000000000000}"; };
        bool runs[2][2] { { false, alone(L"PreMixChild") }, { false, alone(L"PostMixChild") } };
        const auto score = [&] { return (runs[0][0] ? 10 : 0) + (runs[1][0] ? 20 : 0) - (runs[0][1] ? 0 : 1) - (runs[1][1] ? 0 : 2); };

        SECURITY_DESCRIPTOR anyone {};  // Windows' sound engine has an account of its own
        InitializeSecurityDescriptor(&anyone, SECURITY_DESCRIPTOR_REVISION);
        SetSecurityDescriptorDacl(&anyone, TRUE, nullptr, FALSE);
        SECURITY_ATTRIBUTES who { sizeof(SECURITY_ATTRIBUTES), &anyone, FALSE };
        const HANDLE pipe = CreateNamedPipeW(L"\\\\.\\pipe\\VisxeurAudioApo", PIPE_ACCESS_INBOUND | FILE_FLAG_OVERLAPPED, PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_REJECT_REMOTE_CLIENTS, 1, 0, 1024, 0, &who);
        if (pipe == INVALID_HANDLE_VALUE) return 0;
        write(kApo, L"DeviceTestPipeName", L"VisxeurAudioApo");  // before the restart: another program may be the first to play there
        const bool restarted = restartSound();
        const auto end = GetTickCount64() + (restarted ? 4000 : 0);
        std::thread player([&]
        {
            CoInitializeEx(nullptr, COINIT_MULTITHREADED);
            for (bool started = false; !started && GetTickCount64() < end; Sleep(started ? 0 : 200))  // the output may need a moment to come back
            {
                Ptr<IMMDeviceEnumerator> en { enumerator() };
                Ptr<IMMDevice> dev;
                Ptr<IAudioClient> sound;
                WAVEFORMATEX* format = nullptr;
                started = en.p && SUCCEEDED(en->GetDevice((L"{0.0.0.00000000}." + id).c_str(), &dev.p))
                       && SUCCEEDED(dev->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**) &sound.p)) && SUCCEEDED(sound->GetMixFormat(&format))
                       && SUCCEEDED(sound->Initialize(AUDCLNT_SHAREMODE_SHARED, 0, 1000000, 0, format, nullptr));
                CoTaskMemFree(format);
            }
            CoUninitialize();
        });

        OVERLAPPED step {};
        step.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        DWORD got = 0;
        const auto finished = [&](BOOL now)
        {
            const DWORD e = now ? ERROR_SUCCESS : GetLastError();
            if (e == ERROR_PIPE_CONNECTED) return true;
            if (e != ERROR_SUCCESS && e != ERROR_IO_PENDING) return false;
            const auto t = GetTickCount64();
            if (GetOverlappedResultEx(pipe, &step, &got, t < end ? (DWORD) (end - t) : 0, FALSE)) return true;
            CancelIoEx(pipe, &step);
            GetOverlappedResult(pipe, &step, &got, TRUE);
            return false;
        };
        while (score() < kAll && GetTickCount64() < end)
        {
            char line[1024];  // {"deviceGuid":"{...}", "stage":"PostMix", "phase":"Initialize"}
            if (finished(ConnectNamedPipe(pipe, &step)) && finished(ReadFile(pipe, line, sizeof line, nullptr, &step)))
            {
                auto said = wide(std::string(line, got)), mine = id;
                for (auto* s : { &said, &mine }) CharLowerBuffW(s->data(), (DWORD) s->size());
                if (said.find(mine) != std::wstring::npos) runs[said.find(L"postmix") != std::wstring::npos][said.find(L"childapo") != std::wstring::npos] = true;
            }
            DisconnectNamedPipe(pipe);
        }
        CloseHandle(pipe);
        CloseHandle(step.hEvent);
        drop(kApo, L"DeviceTestPipeName");
        player.join();
        return restarted ? score() : -1;
    }
};
}

vx::ApoDone vx::apoWork(const std::string& output, const std::string& installer)
{
    const auto id = wide(output);
    GUID known;
    if (FAILED(IIDFromString(id.c_str(), &known)) || !there(kOutputs + id) || (!installer.empty() && !install(wide(installer)))) return ApoDone::failed;
    const DWORD yes = 1;  // else Windows only takes signed effects; its installer sets it too
    RegSetKeyValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Audio", L"DisableProtectedAudioDG", REG_DWORD, &yes, sizeof yes);

    const Output out(id);
    auto best = out.places.front();
    int top = 0;
    for (auto place : out.places)
    {
        if (!out.take(place.first, place.second)) return ApoDone::failed;
        const int score = out.hear();
        if (score < 0) return ApoDone::restart;
        if (score == Output::kAll) return ApoDone::works;
        if (score > top) { top = score; best = place; }
    }
    return out.take(best.first, best.second) && restartSound() && top >= Output::kEnough ? ApoDone::works : ApoDone::restart;
}

static vx::ApoDone asAdmin(const std::wstring& file, const std::wstring& what, void* window, const std::function<bool()>& going, DWORD& code)
{
    SHELLEXECUTEINFOW ask {};
    ask.cbSize = sizeof ask;
    ask.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI;
    ask.hwnd = (HWND) window;
    ask.lpVerb = L"runas";
    ask.lpFile = file.c_str();
    ask.lpParameters = what.c_str();
    ask.nShow = SW_SHOWNORMAL;
    if (!ShellExecuteExW(&ask) || ask.hProcess == nullptr) return GetLastError() == ERROR_CANCELLED ? vx::ApoDone::refused : vx::ApoDone::failed;
    while (going() && WaitForSingleObject(ask.hProcess, 100) == WAIT_TIMEOUT) {}
    GetExitCodeProcess(ask.hProcess, &code);
    CloseHandle(ask.hProcess);
    return vx::ApoDone::works;
}

vx::ApoDone vx::runAsAdmin(const std::string& file, const std::string& arguments, void* window, const std::function<bool()>& going)
{
    Com com;
    DWORD code = 0;
    return asAdmin(wide(file), wide(arguments), window, going, code);
}

vx::ApoDone vx::setUpApo(const std::string& installer, void* window, const std::function<bool()>& going)
{
    Com com;
    USHORT mine = 0, pc = 0;
    const auto id = defaultOutput();
    const HANDLE file = installer.empty() ? nullptr : official(wide(installer));
    if (file != nullptr && file != INVALID_HANDLE_VALUE) CloseHandle(file);
    if (id.empty() || file == INVALID_HANDLE_VALUE || (IsWow64Process2(GetCurrentProcess(), &mine, &pc) && pc == IMAGE_FILE_MACHINE_ARM64)) return ApoDone::failed;
    wchar_t me[2000] {};
    GetModuleFileNameW(nullptr, me, 2000);
    DWORD code = 0;
    const auto ran = asAdmin(me, L"--apo " + id + L" \"" + wide(installer) + L"\"", window, going, code);
    if (ran != ApoDone::works) return ran;
    return code == (DWORD) ApoDone::works ? ApoDone::works : code == (DWORD) ApoDone::restart ? ApoDone::restart : ApoDone::failed;
}

#else
// On Linux, for testing the interface only: the program is whatever plays into the test sound server's "appli" output
std::vector<std::string> vx::soundPrograms() { return { "chrome.exe", "Discord.exe", "Spotify.exe" }; }
// VISXEUR_EARS: a file with one "Discord.exe=microphone" by line
std::vector<vx::Ear> vx::listeners()
{
    std::vector<Ear> ears;
    char line[400];
    const char* file = std::getenv("VISXEUR_EARS");
    FILE* f = file != nullptr ? fopen(file, "r") : nullptr;
    while (f != nullptr && fgets(line, sizeof line, f) != nullptr)
        if (const std::string l(line); l.find('=') != std::string::npos) ears.push_back({ l.substr(0, l.find('=')), l.substr(l.find('=') + 1, l.find('\n') - l.find('=') - 1) });
    if (f != nullptr) fclose(f);
    return ears;
}
bool vx::micRefused()
{
    static bool refused = false;  // like Windows: until the program starts again
    const char* file = std::getenv("VISXEUR_NO_MIC");
    FILE* f = file != nullptr ? fopen(file, "r") : nullptr;
    if (f != nullptr) fclose(f);
    return refused = refused || f != nullptr;
}
uint32_t vx::findProgram(const std::string& exe) { return exe == "chrome.exe" ? 0 : 1; }
struct vx::Levels::Impl { bool speaks = false; explicit Impl(const std::string&) {} };
void vx::Levels::set(float, bool duck) { impl->speaks = duck && std::getenv("VISXEUR_TALK") != nullptr; }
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

bool vx::soundOf(const std::string&, double, std::vector<int16_t>&, int&, double&) { return false; }  // ffmpeg does it here

// One voice, that hums
std::vector<vx::Speaker> vx::speakers() { return { { "hortense", "Microsoft Hortense Desktop - French" }, { "zira", "Microsoft Zira Desktop - English (United States)" } }; }
bool vx::speak(const std::string& text, const std::string&, std::vector<int16_t>& pcm)
{
    pcm.resize(text.size() * 3000);
    for (size_t i = 0; i < pcm.size(); ++i) pcm[i] = (int16_t) ((i / 200) % 2 != 0 ? 5000 : -5000);
    return true;
}
// VISXEUR_APO: a folder that stands for the engine's. VISXEUR_APO_SETUP: the one it gets once it is installed, or "restart", "refused", "failed"
vx::ApoPlace vx::apoPlace()
{
    const char* dir = std::getenv("VISXEUR_APO");
    return { dir != nullptr ? dir : "", dir != nullptr && std::getenv("VISXEUR_APO_AWAY") == nullptr, std::getenv("VISXEUR_APO_SETUP") != nullptr };
}
vx::ApoDone vx::setUpApo(const std::string&, void*, const std::function<bool()>& going)
{
    const char* set = std::getenv("VISXEUR_APO_SETUP");
    const std::string end = set != nullptr ? set : "failed";
    for (int i = 0; i < 25 && end != "refused" && going(); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(100));
    if (end[0] != '/') return end == "restart" ? ApoDone::restart : end == "refused" ? ApoDone::refused : ApoDone::failed;
    setenv("VISXEUR_APO", set, 1);
    unsetenv("VISXEUR_APO_AWAY");
    return ApoDone::works;
}
vx::ApoDone vx::apoWork(const std::string&, const std::string&) { return ApoDone::failed; }
vx::ApoDone vx::runAsAdmin(const std::string&, const std::string&, void*, const std::function<bool()>&) { return ApoDone::failed; }
bool vx::fullScreen() { return std::getenv("VISXEUR_FULL") != nullptr; }
std::string vx::defaultDeviceName(bool input) { return input ? "" : "Casque de test"; }
bool vx::setDefaultDevice(const std::string&, bool) { return false; }
bool vx::animationsOff() { return false; }
bool vx::keyDown(int) { return false; }
#endif

#if !defined(_WIN32)
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#define closesocket close
#endif

// Which address a message to the internet would leave from. Nothing is sent: "connecting" this kind of socket only picks the way
std::string vx::wayOut()
{
#if defined(_WIN32)
    WSADATA start;
    if (WSAStartup(MAKEWORD(2, 2), &start) != 0) return {};
#else
    if (const char* said = std::getenv("VISXEUR_ADDRESS")) return said;
#endif
    std::string found;
    const auto s = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in to {}, me {};
    to.sin_family = AF_INET;
    to.sin_port = htons(53);
    inet_pton(AF_INET, "1.1.1.1", &to.sin_addr);
    socklen_t size = sizeof me;
    char text[INET_ADDRSTRLEN] {};
    if (connect(s, (sockaddr*) &to, sizeof to) == 0 && getsockname(s, (sockaddr*) &me, &size) == 0 && inet_ntop(AF_INET, &me.sin_addr, text, sizeof text) != nullptr) found = text;
    closesocket(s);
#if defined(_WIN32)
    WSACleanup();
#endif
    return found;
}
vx::Levels::Levels(const std::string& file) : impl(std::make_unique<Impl>(file)) {}
vx::Levels::~Levels() = default;
bool vx::Levels::speaking() const { return impl->speaks; }

vx::Loopback::Loopback() = default;
vx::Loopback::~Loopback() = default;
void vx::Loopback::start(uint32_t pid, Heard heard) { stop(); impl = std::make_unique<Impl>(pid, std::move(heard)); }
void vx::Loopback::stop() { impl = nullptr; }
vx::Loopback::State vx::Loopback::state() const { return impl == nullptr ? State::off : impl->state.load(); }
