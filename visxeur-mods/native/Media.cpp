// No JUCE here: C++/WinRT and JUCE do not share a translation unit well.
#include "Media.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>

#if defined(_WIN32) && !defined(VM_FAKE)
#define NOMINMAX
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Media.Control.h>
#include <winrt/Windows.Storage.Streams.h>
#include <condition_variable>
#include <mutex>
#include <thread>

using namespace winrt::Windows::Media::Control;

namespace vmedia
{
static std::mutex cbMutex, sessionMutex, workerMutex;
static std::function<void(const Track&)> cb;
static std::thread worker;
static std::condition_variable wake;
static bool quit = false;
static GlobalSystemMediaTransportControlsSessionManager manager { nullptr };
static GlobalSystemMediaTransportControlsSession current { nullptr };
static winrt::event_token tkSessions, tkProps, tkPlay;

static void refresh()
{
    GlobalSystemMediaTransportControlsSession s { nullptr };
    { std::lock_guard<std::mutex> g(sessionMutex); s = current; }
    Track t;
    try
    {
        if (s)
        {
            const auto info = s.GetPlaybackInfo();
            t.playing = info && info.PlaybackStatus() == GlobalSystemMediaTransportControlsSessionPlaybackStatus::Playing;
            const auto p = s.TryGetMediaPropertiesAsync().get();
            t.title = winrt::to_string(p.Title());
            t.artist = winrt::to_string(p.Artist());
            t.app = winrt::to_string(s.SourceAppUserModelId());
            t.has = !t.title.empty();
            if (const auto th = p.Thumbnail())  // the cover, read once per change of track or state
            {
                using namespace winrt::Windows::Storage::Streams;
                const auto st = th.OpenReadAsync().get();
                const auto n = (uint32_t) std::min<uint64_t>(st.Size(), 4u << 20);
                DataReader r(st);
                r.LoadAsync(n).get();
                t.art.resize(n);
                r.ReadBytes(winrt::array_view<uint8_t>((uint8_t*) t.art.data(), (uint8_t*) t.art.data() + n));
            }
        }
    }
    catch (...) {}
    std::lock_guard<std::mutex> g(cbMutex);
    if (cb) cb(t);
}

static void bind()
{
    {
        std::lock_guard<std::mutex> g(sessionMutex);
        try
        {
            if (current) { current.MediaPropertiesChanged(tkProps); current.PlaybackInfoChanged(tkPlay); }
            current = manager.GetCurrentSession();
            if (current)
            {
                tkProps = current.MediaPropertiesChanged([](auto&&, auto&&) { refresh(); });
                tkPlay = current.PlaybackInfoChanged([](auto&&, auto&&) { refresh(); });
            }
        }
        catch (...) { current = nullptr; }
    }
    refresh();
}

void start(std::function<void(const Track&)> changed)
{
    stop();
    { std::lock_guard<std::mutex> g(cbMutex); cb = std::move(changed); }
    quit = false;
    worker = std::thread([]
    {
        try
        {
            winrt::init_apartment(winrt::apartment_type::multi_threaded);
            manager = GlobalSystemMediaTransportControlsSessionManager::RequestAsync().get();
            tkSessions = manager.CurrentSessionChanged([](auto&&, auto&&) { bind(); });
            bind();
        }
        catch (...) {}
        std::unique_lock<std::mutex> l(workerMutex);
        wake.wait(l, [] { return quit; });
        try
        {
            if (manager) manager.CurrentSessionChanged(tkSessions);
            std::lock_guard<std::mutex> g(sessionMutex);
            if (current) { current.MediaPropertiesChanged(tkProps); current.PlaybackInfoChanged(tkPlay); }
            current = nullptr;
            manager = nullptr;
        }
        catch (...) {}
    });
}

void stop()
{
    if (!worker.joinable()) return;
    { std::lock_guard<std::mutex> l(workerMutex); quit = true; }
    wake.notify_all();
    worker.join();
    std::lock_guard<std::mutex> g(cbMutex);
    cb = nullptr;
}

void command(int what)
{
    GlobalSystemMediaTransportControlsSession s { nullptr };
    { std::lock_guard<std::mutex> g(sessionMutex); s = current; }
    try
    {
        if (!s) return;
        if (what == 0) s.TrySkipPreviousAsync();
        else if (what == 1) s.TryTogglePlayPauseAsync();
        else s.TrySkipNextAsync();
    }
    catch (...) {}
}
}
#else
// shortcut: Linux builds have no media controls; VXCORE_FAKE_DOCK=1 plays a made-up track for the UI check
namespace vmedia
{
void start(std::function<void(const Track&)> changed)
{
    if (std::getenv("VXCORE_FAKE_DOCK") == nullptr || !changed) return;
    Track t { true, true, "Night Drive", "Visxeur", "Spotify.exe", {} };
    if (const char* f = std::getenv("VXCORE_FAKE_ART"))
        if (FILE* in = std::fopen(f, "rb")) { char buf[65536]; size_t n; while ((n = std::fread(buf, 1, sizeof buf, in)) > 0) t.art.append(buf, n); std::fclose(in); }
    changed(t);
}
void stop() {}
void command(int) {}
}
#endif
