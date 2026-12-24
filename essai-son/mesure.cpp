// Plays a few quiet notes on the default output, records the other end of the virtual cable, and says how much louder each one came out
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <functiondiscoverykeys_devpkey.h>
#include <audiopolicy.h>
#include <aclapi.h>
#pragma comment(lib, "advapi32.lib")
#include <tlhelp32.h>
#include <thread>
#include <mutex>
#include <map>
#pragma comment(lib, "user32.lib")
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
static void strongest(const float* x, size_t n)
{
    double best = 0, hz = 0; for (double h = 50; h < 23000; h += 10) { double a = 0, b = 0; for (size_t i = 0; i < 4800; ++i) { const float v = x[n / 2 + i]; a += v * sin(2 * kPi * h * i / 48000); b += v * cos(2 * kPi * h * i / 48000); } if (a * a + b * b > best) { best = a * a + b * b; hz = h; } }
    const double level = 2 * sqrt(best) / 4800; if (level < 0.0005) printf("silence"); else printf("%g Hz (%.3f)", hz, level);
}
// What a program may do: 1 a user or everything in one token, 2 the administrator half, 3 the everyday half
static std::string rights(DWORD pid)
{
    HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid), t = nullptr; if (!p) return "closed";
    if (!OpenProcessToken(p, TOKEN_QUERY, &t)) { CloseHandle(p); return "token closed"; }
    TOKEN_ELEVATION_TYPE k {}; TOKEN_ELEVATION up {}; DWORD d; BYTE il[100] {}, g[8000] {}, admins[68]; DWORD a = 68; CreateWellKnownSid(WinBuiltinAdministratorsSid, nullptr, admins, &a);
    GetTokenInformation(t, TokenElevationType, &k, sizeof k, &d); GetTokenInformation(t, TokenElevation, &up, sizeof up, &d); GetTokenInformation(t, TokenIntegrityLevel, il, sizeof il, &d); GetTokenInformation(t, TokenGroups, g, sizeof g, &d);
    auto* sid = ((TOKEN_MANDATORY_LABEL*) il)->Label.Sid; std::string admin = "not in";
    for (DWORD i = 0; i < ((TOKEN_GROUPS*) g)->GroupCount; ++i) if (EqualSid(((TOKEN_GROUPS*) g)->Groups[i].Sid, admins)) admin = ((TOKEN_GROUPS*) g)->Groups[i].Attributes & SE_GROUP_ENABLED ? "yes" : "only to refuse";
    char out[200]; snprintf(out, sizeof out, "half %d, elevated %lu, level %lu, administrators: %s", (int) k, up.TokenIsElevated, sid ? *GetSidSubAuthority(sid, *GetSidSubAuthorityCount(sid) - 1) : 0, admin.c_str());
    CloseHandle(t); CloseHandle(p); return out;
}
// Every window that shows, and every program that starts, with the time: "watch <seconds>"
static std::map<std::wstring, int> seen;
static double now() { static const ULONGLONG t0 = GetTickCount64(); return (GetTickCount64() - t0) / 1000.0; }
static std::wstring exeOf(DWORD pid) { std::wstring r = L"?"; HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid); if (h) { wchar_t b[500]; DWORD n = 500; if (QueryFullProcessImageNameW(h, 0, b, &n)) { r = b; r = r.substr(r.find_last_of(L'\\') + 1); } CloseHandle(h); } return r; }
static BOOL CALLBACK look(HWND w, LPARAM first)
{
    if (!IsWindowVisible(w)) return TRUE;
    wchar_t t[200] {}, c[100] {}; InternalGetWindowText(w, t, 200); GetClassNameW(w, c, 100); DWORD pid; GetWindowThreadProcessId(w, &pid); RECT r; GetWindowRect(w, &r);
    if (r.right - r.left < 3 || r.bottom - r.top < 3) return TRUE;
    std::wstring what = L"window of " + exeOf(pid) + L": '" + t + L"' " + c;
    if (seen[what]++ == 0 && !first) { wprintf(L"  %6.2f s  %ls\n", now(), what.c_str()); fflush(stdout); }
    return TRUE;
}
static void watch(double seconds)
{
    std::map<DWORD, std::wstring> running; bool first = true; now();
    while (now() < seconds)
    {
        std::map<DWORD, std::wstring> all; HANDLE h = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); PROCESSENTRY32W p { sizeof p };
        for (BOOL ok = Process32FirstW(h, &p); ok; ok = Process32NextW(h, &p)) all[p.th32ProcessID] = p.szExeFile;
        CloseHandle(h);
        if (!first) for (auto& [id, n] : all) if (!running.count(id)) { wprintf(L"  %6.2f s  starts %ls  %hs\n", now(), n.c_str(), n.find(L"Visxeur") != std::wstring::npos || n.find(L"DeviceSel") != std::wstring::npos ? rights(id).c_str() : ""); fflush(stdout); }
        if (!first) for (auto& [id, n] : running) if (!all.count(id)) { wprintf(L"  %6.2f s  ends   %ls\n", now(), n.c_str()); fflush(stdout); }
        running = all; EnumWindows(look, first); first = false; Sleep(15);
    }
}
// For the tests only: an output whose list of effects is gone, and that administrators may only read
static void privilege(LPCWSTR n) { HANDLE t; OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES, &t); TOKEN_PRIVILEGES p {}; p.PrivilegeCount = 1; p.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED; LookupPrivilegeValueW(nullptr, n, &p.Privileges[0].Luid); AdjustTokenPrivileges(t, FALSE, &p, 0, nullptr, nullptr); CloseHandle(t); }
static long removeKey(HKEY parent, const std::wstring& name)
{
    HKEY h; DWORD d; long r = RegCreateKeyExW(parent, name.c_str(), 0, nullptr, REG_OPTION_BACKUP_RESTORE, KEY_ALL_ACCESS, nullptr, &h, &d);
    if (r != 0) return r;
    wchar_t sub[300]; DWORD n = 300;
    while (RegEnumKeyExW(h, 0, sub, &n, nullptr, nullptr, nullptr, nullptr) == 0) { r = removeKey(h, sub); if (r != 0) return r; n = 300; }
    r = ((long (NTAPI*)(HANDLE)) (void*) GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtDeleteKey"))(h); RegCloseKey(h); return r;
}
static int strip(const std::string& guid)
{
    for (auto n : { SE_BACKUP_NAME, SE_RESTORE_NAME, SE_TAKE_OWNERSHIP_NAME }) privilege(std::wstring(n, n + strlen(n)).c_str());
    const std::wstring out = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\MMDevices\\Audio\\Render\\" + std::wstring(guid.begin(), guid.end());
    printf("list removed: %ld\n", removeKey(HKEY_LOCAL_MACHINE, out + L"\\FxProperties"));
    std::wstring name = L"MACHINE\\" + out; BYTE admins[68], sys[68]; DWORD a = 68, b = 68; CreateWellKnownSid(WinBuiltinAdministratorsSid, nullptr, admins, &a); CreateWellKnownSid(WinLocalSystemSid, nullptr, sys, &b);
    PACL acl = nullptr, made = nullptr; PSECURITY_DESCRIPTOR sd; EXPLICIT_ACCESSW e {}; e.grfAccessPermissions = KEY_READ; e.grfAccessMode = SET_ACCESS; e.grfInheritance = SUB_CONTAINERS_AND_OBJECTS_INHERIT; BuildTrusteeWithSidW(&e.Trustee, admins);
    printf("owner %lu", SetNamedSecurityInfoW(name.data(), SE_REGISTRY_KEY, OWNER_SECURITY_INFORMATION, admins, nullptr, nullptr, nullptr));
    printf(", read %lu", GetNamedSecurityInfoW(name.c_str(), SE_REGISTRY_KEY, DACL_SECURITY_INFORMATION, nullptr, nullptr, &acl, nullptr, &sd));
    printf(", set %lu", SetEntriesInAclW(1, &e, acl, &made));
    printf(", write %lu", SetNamedSecurityInfoW(name.data(), SE_REGISTRY_KEY, DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION, nullptr, nullptr, made, nullptr));
    printf(", owner back %lu\n", SetNamedSecurityInfoW(name.data(), SE_REGISTRY_KEY, OWNER_SECURITY_INFORMATION, sys, nullptr, nullptr, nullptr));
    return 0;
}
int main(int argc, char** argv)
{
    if (argc > 2 && std::string(argv[1]) == "rights") { printf("%s\n", rights((DWORD) atoi(argv[2])).c_str()); return 0; }
    if (argc > 2 && std::string(argv[1]) == "strip") return strip(argv[2]);
    if (argc > 2 && std::string(argv[1]) == "pitch")  // a clip of the app (16 bits, mono): what it holds in each of its last seconds
    {
        FILE* f = fopen(argv[2], "rb"); if (!f) { printf("no file\n"); return 1; } std::vector<char> all(4000000); all.resize(fread(all.data(), 1, all.size(), f)); fclose(f);
        size_t from = 12; while (from + 8 < all.size() && memcmp(&all[from], "data", 4) != 0) from += 8 + *(unsigned*) &all[from + 4]; from += 8;
        std::vector<float> x; for (size_t k = from; k + 1 < all.size(); k += 2) x.push_back(*(short*) &all[k] / 32768.0f);
        printf("%.1f s, its last seconds:", x.size() / 48000.0); for (size_t k = 6; k > 0; --k) if (x.size() >= k * 48000) { printf(" "); strongest(&x[x.size() - k * 48000], 48000); } printf("\n"); return 0;
    }
    if (argc > 2 && std::string(argv[1]) == "watch") { watch(atof(argv[2])); return 0; }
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
    if (argc > 1 && std::string(argv[1]) == "outputs")
    {
        IMMDeviceCollection* o; e->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &o); UINT k; o->GetCount(&k); wprintf(L"by default: %ls\n", nameOf(out).c_str());
        for (UINT i = 0; i < k; ++i) { IMMDevice* d; o->Item(i, &d); wprintf(L"output: %ls\n", nameOf(d).c_str()); }
        return 0;
    }
    if (argc > 3 && std::string(argv[1]) == "note")  // one note for some seconds; like a real program, it starts again when Windows' sound comes back
    {
        if (argc > 4) { freopen(argv[4], "w", stdout); setvbuf(stdout, nullptr, _IONBF, 0); } double f1 = atof(argv[2]); const ULONGLONG stop = GetTickCount64() + (ULONGLONG) (atof(argv[3]) * 1000); long long n2 = 0;
        WAVEFORMATEX w { WAVE_FORMAT_IEEE_FLOAT, 2, 48000, 48000 * 8, 8, 32, 0 };
        for (; GetTickCount64() < stop; Sleep(300))
        {
            IMMDevice* d; IAudioClient* k; IAudioRenderClient* r2; UINT32 size2, pad;
            if (FAILED(e->GetDefaultAudioEndpoint(eRender, eConsole, &d)) || FAILED(d->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**) &k)) || FAILED(k->Initialize(AUDCLNT_SHAREMODE_SHARED, kConvert, 1000000, 0, &w, nullptr))
                || FAILED(k->GetService(__uuidof(IAudioRenderClient), (void**) &r2)) || FAILED(k->GetBufferSize(&size2)) || FAILED(k->Start())) continue;
            printf("%.1f s: %g Hz\n", now(), f1);
            for (BYTE* b; GetTickCount64() < stop && SUCCEEDED(k->GetCurrentPadding(&pad)) && SUCCEEDED(r2->GetBuffer(size2 - pad, &b)); Sleep(20))
            { for (UINT32 i = 0; i < size2 - pad; ++i, ++n2) ((float*) b)[2 * i] = ((float*) b)[2 * i + 1] = (float) (0.1 * sin(2 * kPi * f1 * n2 / 48000.0)); r2->ReleaseBuffer(size2 - pad, 0); }
            f1 = f1 * 9 / 8; printf("%.1f s: stopped\n", now());
        }
        return 0;
    }
    if (argc > 1 && std::string(argv[1]) == "hear")
    {
        WAVEFORMATEX w { WAVE_FORMAT_IEEE_FLOAT, 2, 48000, 48000 * 8, 8, 32, 0 }; IAudioClient* k; IAudioCaptureClient* q2; std::vector<float> x;
        check(in->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**) &k), "hear"); check(k->Initialize(AUDCLNT_SHAREMODE_SHARED, kConvert, 5000000, 0, &w, nullptr), "hear init"); k->GetService(__uuidof(IAudioCaptureClient), (void**) &q2); k->Start();
        for (int i = 0; i < 300 && x.size() < 48000; ++i) { Sleep(5); UINT32 c3; while (SUCCEEDED(q2->GetNextPacketSize(&c3)) && c3 > 0) { BYTE* b; DWORD fl; q2->GetBuffer(&b, &c3, &fl, nullptr, nullptr); for (UINT32 z = 0; z < c3; ++z) x.push_back((fl & AUDCLNT_BUFFERFLAGS_SILENT) ? 0.0f : ((float*) b)[2 * z]); q2->ReleaseBuffer(c3); } }
        printf("heard: "); if (x.size() < 30000) printf("nothing came"); else strongest(x.data(), 30000); printf("\n"); return 0;
    }
    if (argc > 2 && std::string(argv[1]) == "sessions")  // what this program plays and records right now
    {
        const DWORD mine = (DWORD) atoi(argv[2]);
        for (auto flow : { eRender, eCapture })
        {
            int on = 0, all = 0; IMMDeviceCollection* l; e->EnumAudioEndpoints(flow, DEVICE_STATE_ACTIVE, &l); UINT k; l->GetCount(&k);
            for (UINT i = 0; i < k; ++i)
            {
                IMMDevice* d; l->Item(i, &d); IAudioSessionManager2* m; if (FAILED(d->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, (void**) &m))) continue;
                IAudioSessionEnumerator* t; if (FAILED(m->GetSessionEnumerator(&t))) continue; int c2 = 0; t->GetCount(&c2);
                for (int j = 0; j < c2; ++j)
                {
                    IAudioSessionControl* sc; t->GetSession(j, &sc); IAudioSessionControl2* s2; sc->QueryInterface(__uuidof(IAudioSessionControl2), (void**) &s2);
                    DWORD pid = 0; s2->GetProcessId(&pid); AudioSessionState st; sc->GetState(&st); if (pid == mine) { ++all; on += st == AudioSessionStateActive; }
                }
            }
            printf("%s %d of %d  ", flow == eRender ? "playing" : "recording", on, all);
        }
        printf("\n"); return 0;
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
