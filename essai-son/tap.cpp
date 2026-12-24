// Temporary: what the app's own capture of another program gives when Windows' sound is restarted. tap <pid> <seconds> <again at, s, or 0>
#include "../banana-mixer/native/Platform.h"
#include <windows.h>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
int main(int argc, char** argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    std::atomic<long long> frames { 0 }; std::atomic<int> calls { 0 }, biggest { 0 }; std::atomic<float> top { 0 };
    const auto heard = [&](const float* x, int n) { frames += n; ++calls; if (n > biggest) biggest = n; float t = top; for (int i = 0; i < 2 * n; ++i) t = (std::max)(t, std::fabs(x[i])); top = t; };
    vx::Loopback loop; const auto pid = (uint32_t) atoi(argv[1]); loop.start(pid, heard);
    const double again = argc > 3 ? atof(argv[3]) : 0; bool done = false; const auto t0 = GetTickCount64(); FILETIME a, b, k0, u0, k1, u1; GetProcessTimes(GetCurrentProcess(), &a, &b, &k0, &u0);
    for (double t = 0; t < atof(argv[2]);)
    {
        Sleep(500); t = (GetTickCount64() - t0) / 1000.0;
        GetProcessTimes(GetCurrentProcess(), &a, &b, &k1, &u1); const double cpu = ((ULARGE_INTEGER&) k1).QuadPart + ((ULARGE_INTEGER&) u1).QuadPart - ((ULARGE_INTEGER&) k0).QuadPart - ((ULARGE_INTEGER&) u0).QuadPart; k0 = k1; u0 = u1;
        const char* names[] { "off", "starting", "on", "refused" }; const auto s = loop.state();
        printf("%5.1f s  %-8s %3d packets %8lld frames, biggest %6d, peak %.4f, cpu %.0f %%\n", t, names[s == vx::Loopback::State::off ? 0 : s == vx::Loopback::State::starting ? 1 : s == vx::Loopback::State::on ? 2 : 3], calls.exchange(0), frames.exchange(0), biggest.exchange(0), top.exchange(0), cpu / 50000.0);
        if (again > 0 && !done && t > again) { done = true; const auto q = GetTickCount64(); loop.start(pid, heard); printf("started again in %llu ms\n", GetTickCount64() - q); }
    }
    const auto q = GetTickCount64(); loop.stop(); printf("stopped in %llu ms\n", GetTickCount64() - q);
}
