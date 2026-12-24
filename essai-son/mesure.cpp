// Plays a few quiet notes on the default output, records the other end of the virtual cable, and says how much louder each one came out
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <functiondiscoverykeys_devpkey.h>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "avrt.lib")
static const double kPi = 3.14159265358979;
static const DWORD kConvert = 0x80000000 | 0x08000000;
static void check(HRESULT r, const char* what) { if (FAILED(r)) { printf("%s: 0x%08lx\n", what, (unsigned long) r); exit(2); } }
static std::wstring nameOf(IMMDevice* d) { IPropertyStore* p; d->OpenPropertyStore(STGM_READ, &p); PROPVARIANT v; PropVariantInit(&v); p->GetValue(PKEY_Device_FriendlyName, &v); std::wstring s = v.pwszVal ? v.pwszVal : L""; p->Release(); return s; }
int main(int argc, char** argv)
{
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    IMMDeviceEnumerator* e; check(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void**) &e), "enumerator");
    IMMDevice *out, *in = nullptr; check(e->GetDefaultAudioEndpoint(eRender, eConsole, &out), "default output");
    IMMDeviceCollection* c; e->EnumAudioEndpoints(eCapture, DEVICE_STATE_ACTIVE, &c); UINT n; c->GetCount(&n);
    if (n == 0) { printf("no recording device\n"); return 2; }
    c->Item(0, &in);
    if (argc > 1 && std::string(argv[1]) == "names")
    {
        LPWSTR id; out->GetId(&id); wprintf(L"output: %ls  %ls\n", nameOf(out).c_str(), id);
        for (UINT i = 0; i < n; ++i) { IMMDevice* d; c->Item(i, &d); d->GetId(&id); wprintf(L"input: %ls  %ls\n", nameOf(d).c_str(), id); }
        return 0;
    }
    if (argc > 2 && std::string(argv[1]) == "rename")
    {
        IPropertyStore* p; check(out->OpenPropertyStore(STGM_READWRITE, &p), "properties"); PROPVARIANT v; PropVariantInit(&v); v.vt = VT_LPWSTR; std::wstring w(argv[2], argv[2] + strlen(argv[2])); v.pwszVal = w.data();
        check(p->SetValue(PKEY_Device_DeviceDesc, v), "name"); check(p->Commit(), "commit"); wprintf(L"now: %ls\n", nameOf(out).c_str()); return 0;
    }
    const double hz[] { 30, 60, 100, 300, 1000, 3000, 8000, 14000 };
    const double amp = argc > 2 ? atof(argv[2]) : 0.001;
    // "reload <amp> <from> <to>": copies a file on another after 1.5 s and says when the sound changed
    const bool delay = argc > 4 && std::string(argv[1]) == "delay";  // the same, with a click every 100 ms: does it arrive later once the file has changed?
    const bool reload = delay || (argc > 4 && std::string(argv[1]) == "reload");
    WAVEFORMATEX f { WAVE_FORMAT_IEEE_FLOAT, 2, 48000, 48000 * 8, 8, 32, 0 };
    IAudioClient *play, *rec; IAudioRenderClient* w; IAudioCaptureClient* r;
    check(out->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**) &play), "play"); check(in->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**) &rec), "record");
    check(play->Initialize(AUDCLNT_SHAREMODE_SHARED, kConvert, 1000000, 0, &f, nullptr), "play init"); check(rec->Initialize(AUDCLNT_SHAREMODE_SHARED, kConvert, 5000000, 0, &f, nullptr), "record init");
    play->GetService(__uuidof(IAudioRenderClient), (void**) &w); rec->GetService(__uuidof(IAudioCaptureClient), (void**) &r);
    UINT32 size; play->GetBufferSize(&size);
    std::vector<float> got; long long at = 0; const long long total = 48000 * 4;
    auto fill = [&] { UINT32 pad; play->GetCurrentPadding(&pad); UINT32 k = size - pad; BYTE* b; if (k == 0 || FAILED(w->GetBuffer(k, &b))) return; auto* x = (float*) b;
        for (UINT32 i = 0; i < k; ++i, ++at) { double v = 0; if (delay) v = at % 4800 == 0 ? amp : 0; else if (reload) v = amp * sin(2 * kPi * 100 * at / 48000.0); else for (double h : hz) v += amp * sin(2 * kPi * h * at / 48000.0); x[2 * i] = x[2 * i + 1] = (float) v; } w->ReleaseBuffer(k, 0); };
    fill(); check(rec->Start(), "record start"); check(play->Start(), "play start");
    LARGE_INTEGER q0, q, qf; QueryPerformanceFrequency(&qf); QueryPerformanceCounter(&q0); double copied = -1; long long copiedAt = 0;
    while ((long long) got.size() / 2 < total)
    {
        Sleep(3); fill(); UINT32 k;
        while (SUCCEEDED(r->GetNextPacketSize(&k)) && k > 0) { BYTE* b; DWORD fl; r->GetBuffer(&b, &k, &fl, nullptr, nullptr); auto* x = (float*) b; for (UINT32 i = 0; i < 2 * k; ++i) got.push_back((fl & AUDCLNT_BUFFERFLAGS_SILENT) ? 0.0f : x[i]); r->ReleaseBuffer(k); }
        QueryPerformanceCounter(&q);
        const double t = (double) (q.QuadPart - q0.QuadPart) / qf.QuadPart;
        if (reload && copied < 0 && t > 1.5) { copied = t; copiedAt = (long long) got.size() / 2; if (!CopyFileA(argv[3], argv[4], FALSE)) printf("copy refused %lu\n", GetLastError()); }
        if (t > 12) { printf("only %zu frames came\n", got.size() / 2); return 3; }
    }
    float peak = 0; for (float v : got) peak = (std::max)(peak, fabsf(v));
    if (delay)
    {
        // the place of the first loud sample in each 100 ms, before and after the copy
        const long long whole = (long long) got.size() / 2 / 4800;
        long long first = -1;
        for (long long i = 24000; i < copiedAt && first < 0; ++i) if (fabsf(got[(size_t) (2 * i)]) > amp / 4) first = i % 4800;
        printf("clicks arrive at");
        for (long long k = 5; k < whole; k += 4)
        {
            float top = 0; long long where = -1;
            for (long long i = 0; i < 4800; ++i) top = (std::max)(top, fabsf(got[(size_t) (2 * (k * 4800 + i))]));
            for (long long i = 0; i < 4800 && where < 0; ++i) if (fabsf(got[(size_t) (2 * (k * 4800 + i))]) > top / 4) where = i;
            printf(" %lld%s(%.3f)", where - first, k * 4800 > copiedAt ? "*" : "", top);
        }
        printf("  samples of 1/48000 s, * after the copy\n");
        return 0;
    }
    if (reload)
    {
        // the level of each 10 ms
        auto level = [&](long long b) { double s = 0; for (int i = 0; i < 480; ++i) s += (double) got[(size_t) (2 * (b * 480 + i))] * got[(size_t) (2 * (b * 480 + i))]; return sqrt(s / 480); };
        const long long k0 = copiedAt / 480; const double before = level(k0 - 5); long long k = k0; const long long last = (long long) got.size() / 2 / 480 - 2;
        while (k < last && fabs(level(k) / before - 1) < 0.2) ++k;
        long long s = k; const double after = level(last - 2); while (s < last && fabs(level(s) / after - 1) > 0.05) ++s;
        printf("reload: before %.5f after %.5f, begins %lld ms after the copy, settled %lld ms after\n", before, after, (k - k0) * 10, (s - k0) * 10);
        return 0;
    }
    const long long from = 48000, len = 48000 * 2;
    printf("gains");
    for (double h : hz) { double s = 0, co = 0; for (long long i = 0; i < len; ++i) { const double x = got[(size_t) (2 * (from + i))], a = 2 * kPi * h * i / 48000.0; s += x * sin(a); co += x * cos(a); } printf("  %g:%+.2f", h, 20 * log10(2 * sqrt(s * s + co * co) / len / amp + 1e-9)); }
    printf("  peak %.4f\n", peak);
    return 0;
}
