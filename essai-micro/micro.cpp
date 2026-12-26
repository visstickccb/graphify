#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <endpointvolume.h>
#include <functiondiscoverykeys_devpkey.h>
#include <mmsystem.h>
#include <wrl/client.h>
#include <cstdio>
#include <cmath>
#include <vector>
#pragma comment(lib, "ole32")
#pragma comment(lib, "winmm")
using Microsoft::WRL::ComPtr;
static void about(IMMDeviceEnumerator* all, EDataFlow f)
{
    ComPtr<IMMDeviceCollection> list; UINT n = 0;
    all->EnumAudioEndpoints(f, DEVICE_STATE_ACTIVE, &list); if (list) list->GetCount(&n);
    ComPtr<IMMDevice> def; LPWSTR did = nullptr; auto hr = all->GetDefaultAudioEndpoint(f, eConsole, &def); if (def) def->GetId(&did);
    printf("%s: %u active, default hr %08lx\n", f == eRender ? "out" : "in", n, hr);
    for (UINT i = 0; i < n; ++i) { ComPtr<IMMDevice> d; list->Item(i, &d); ComPtr<IPropertyStore> p; d->OpenPropertyStore(STGM_READ, &p); PROPVARIANT v; PropVariantInit(&v); p->GetValue(PKEY_Device_FriendlyName, &v); LPWSTR id = nullptr; d->GetId(&id);
        ComPtr<IAudioEndpointVolume> vol; float level = -1; BOOL mute = -1; if (SUCCEEDED(d->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr, (void**) vol.GetAddressOf()))) { vol->GetMasterVolumeLevelScalar(&level); vol->GetMute(&mute); }
        printf("   %ls%s  volume %.2f mute %d\n", v.pwszVal, did && !wcscmp(id, did) ? "  <- default" : "", level, mute); }
}
int main()
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    printf("com %08lx\n", CoInitializeEx(nullptr, COINIT_MULTITHREADED));
    ComPtr<IMMDeviceEnumerator> all; CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&all));
    about(all.Get(), eRender); about(all.Get(), eCapture);
    std::vector<char> wav(44 + 88200 * 2); auto put = [&](size_t at, auto v) { memcpy(wav.data() + at, &v, sizeof(v)); };
    memcpy(wav.data(), "RIFF", 4); put(4, (UINT32) (36 + 176400)); memcpy(wav.data() + 8, "WAVEfmt ", 8); put(16, (UINT32) 16); put(20, (UINT16) 1); put(22, (UINT16) 1); put(24, (UINT32) 44100); put(28, (UINT32) 88200); put(32, (UINT16) 2); put(34, (UINT16) 16); memcpy(wav.data() + 36, "data", 4); put(40, (UINT32) 176400);
    for (int i = 0; i < 88200; ++i) put(44 + i * 2, (INT16) (12000 * sin(i * 0.0627)));
    for (int turn = 0; turn < 2; ++turn)
    {
        ComPtr<IMMDevice> d; ComPtr<IAudioClient> c; ComPtr<IAudioCaptureClient> cap;
        HRESULT a = all->GetDefaultAudioEndpoint(turn ? eRender : eCapture, eConsole, &d), b = d ? d->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**) c.GetAddressOf()) : E_FAIL;
        WAVEFORMATEX f { WAVE_FORMAT_PCM, 2, 48000, 48000 * 4, 4, 16, 0 };
        HRESULT i = c ? c->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY | (turn ? AUDCLNT_STREAMFLAGS_LOOPBACK : 0), 5000000, 0, &f, nullptr) : E_FAIL;
        HRESULT s = c ? c->GetService(IID_PPV_ARGS(&cap)) : E_FAIL, t = c ? c->Start() : E_FAIL;
        printf("%s: device %08lx activate %08lx initialize %08lx service %08lx start %08lx\n", turn ? "loopback" : "microphone", a, b, i, s, t);
        printf("play %d\n", PlaySoundW((LPCWSTR) (void*) wav.data(), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT));
        for (int k = 0; k < 6; ++k)
        {
            Sleep(400); int packets = 0, silent = 0, most = 0; long frames = 0;
            for (;;) { BYTE* p = nullptr; UINT32 n = 0; DWORD fl = 0; if (!cap || cap->GetBuffer(&p, &n, &fl, nullptr, nullptr) != S_OK || n == 0) break; ++packets; frames += n; if (fl & AUDCLNT_BUFFERFLAGS_SILENT) ++silent; else for (UINT32 q = 0; q < n * 2; ++q) most = max(most, abs(((INT16*) p)[q])); cap->ReleaseBuffer(n); }
            printf("   %d packets, %ld frames, %d silent, loudest %d\n", packets, frames, silent, most);
        }
    }
}
