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

#else
std::string vx::defaultDeviceName(bool) { return {}; }
bool vx::setDefaultDevice(const std::string&, bool) { return false; }
bool vx::animationsOff() { return false; }
bool vx::keyDown(int) { return false; }
#endif
