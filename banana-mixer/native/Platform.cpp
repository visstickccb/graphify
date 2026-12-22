#include "Platform.h"
#include <cctype>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <mmdeviceapi.h>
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
} // namespace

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

#else
// On Linux, for testing the interface only: one voice, that hums
std::vector<vx::Speaker> vx::speakers() { return { { "hortense", "Microsoft Hortense Desktop - French" }, { "zira", "Microsoft Zira Desktop - English (United States)" } }; }
bool vx::speak(const std::string& text, const std::string&, std::vector<int16_t>& pcm)
{
    pcm.resize(text.size() * 3000);
    for (size_t i = 0; i < pcm.size(); ++i) pcm[i] = (int16_t) ((i / 200) % 2 != 0 ? 5000 : -5000);
    return true;
}
std::string vx::defaultDeviceName(bool) { return {}; }
bool vx::setDefaultDevice(const std::string&, bool) { return false; }
bool vx::animationsOff() { return false; }
bool vx::keyDown(int) { return false; }
#endif
