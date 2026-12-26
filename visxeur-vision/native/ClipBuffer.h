#pragma once
#include <algorithm>
#include <cstdlib>
#include <cstdint>
#include <deque>
#include <memory>
#include <vector>

// The last seconds of the game, already compressed, without JUCE or Windows (tested in tests/filter_test.cpp).
// Times are in Windows' 100 ns units.
namespace vv
{
constexpr int64_t kSecond = 10000000;
constexpr int kRate = 48000;  // sound: 16-bit stereo

struct Packet { int64_t t = 0; bool key = false; std::shared_ptr<std::vector<uint8_t>> data; };
struct Sound { int64_t t = 0; std::shared_ptr<std::vector<int16_t>> pcm; };

// Bits per second of the video
inline int clipBitrate(int height, int fps) { return (height > 720 ? 14000000 : 8000000) * (fps > 30 ? 10 : 7) / 10; }
// Memory the buffer takes, in MB (video, the game's sound, and up to 2 s before the first full picture)
inline int clipMemory(int seconds, int height, int fps) { return (int) ((seconds + 2) * ((int64_t) clipBitrate(height, fps) / 8 + kRate * 4) / 1000000); }

// Copy small enough for Discord: height and video bitrate for that length (30 FPS, sound at 96 kb/s)
inline int shareHeight(double seconds) { return seconds <= 32 ? 720 : seconds <= 65 ? 540 : 432; }
inline int shareBitrate(double seconds, int64_t maxBytes)
{
    return (int) std::clamp((double) maxBytes * 8 * 0.93 / std::max(1.0, seconds) - 96000, 150000.0, 6000000.0);
}

struct ClipBuffer
{
    int64_t keep = 30 * kSecond;
    std::deque<Packet> video;
    std::deque<Sound> game, mic;

    void clear() { video.clear(); game.clear(); mic.clear(); }

    // A clip can only start on a full picture (key), so the oldest pictures go one whole group at a time
    void push(Packet p)
    {
        if (video.empty() && !p.key) return;
        const auto oldest = p.t - keep;
        video.push_back(std::move(p));
        drop(oldest);
    }
    void drop(int64_t oldest)  // what is older, as far as the next full picture allows
    {
        for (;;)
        {
            const auto next = std::find_if(video.begin() + 1, video.end(), [](const Packet& q) { return q.key; });
            if (next == video.end() || next->t > oldest) break;
            video.erase(video.begin(), next);
        }
        for (auto* s : { &game, &mic })
            while (!s->empty() && s->front().t + kSecond < video.front().t) s->pop_front();
    }
};

// Sound pieces laid on one continuous track from t0 to t1, silence where nothing was playing, both sources added.
// Pieces less than 30 ms off follow the one before: Windows' times wobble, and a gap of a few samples clicks
inline std::vector<int16_t> mixdown(std::initializer_list<const std::deque<Sound>*> sources, int64_t t0, int64_t t1)
{
    const int64_t frames = std::max<int64_t>(0, (t1 - t0) * kRate / kSecond);
    std::vector<int16_t> out((size_t) frames * 2, 0);
    for (auto* source : sources)
    {
        int64_t expected = INT64_MIN / 2;
        for (auto& s : *source)
        {
            auto at = (s.t - t0) * kRate / kSecond;
            if (std::llabs(at - expected) < kRate * 30 / 1000) at = expected;
            const auto n = (int64_t) s.pcm->size() / 2;
            for (int64_t i = std::max<int64_t>(0, -at); i < n && at + i < frames; ++i)
                for (int c = 0; c < 2; ++c)
                {
                    auto& o = out[(size_t) ((at + i) * 2 + c)];
                    o = (int16_t) std::clamp((int) o + (*s.pcm)[(size_t) (i * 2 + c)], -32768, 32767);
                }
            expected = at + n;
        }
    }
    return out;
}

// H.264 set-up data (SPS and PPS, with their start codes) found in a full picture; an MP4 needs it in its header
inline std::vector<uint8_t> sequenceHeader(const std::vector<uint8_t>& d)
{
    std::vector<uint8_t> out;
    auto start = [&](size_t i) { return i + 3 <= d.size() && d[i] == 0 && d[i + 1] == 0 && d[i + 2] == 1; };
    for (size_t i = 0; i + 3 < d.size(); ++i)
    {
        if (!start(i)) continue;
        const int type = d[i + 3] & 31;
        size_t end = i + 3;
        while (end < d.size() && !start(end)) ++end;
        if (type == 7 || type == 8)
        {
            size_t stop = end;
            while (stop > i + 4 && end < d.size() && d[stop - 1] == 0) --stop;  // zeros that belong to the next start code
            out.insert(out.end(), { 0, 0, 0, 1 });
            out.insert(out.end(), d.begin() + (long) i + 3, d.begin() + (long) stop);
        }
        else if (type == 5 || type == 1) break;  // the picture itself: nothing useful after
        i = end - 1;
    }
    return out;
}
}
