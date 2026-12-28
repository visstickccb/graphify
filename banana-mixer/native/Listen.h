#pragma once
#include "Platform.h"
#include "Soundboard.h"
#include "Tune.h"

// Two uses of the sound of another program: the last 30 seconds of Discord, kept to catch what a friend just said, and music sent into the microphone
namespace vx
{
// The moment worth keeping at the end of a recording: the last thing said, back to the first real silence before it, 15 seconds at most.
// Returns its first and last frame
inline std::pair<int, int> lastMoment(const int16_t* x, int n, int rate)
{
    const int step = rate / 50, blocks = n / step;
    std::vector<float> level((size_t) blocks);
    float top = 0.0f;
    for (int b = 0; b < blocks; ++b)
    {
        double e = 0.0;
        for (int i = 0; i < step; ++i) { const double v = x[b * step + i] / 32768.0; e += v * v; }
        top = std::max(top, level[(size_t) b] = (float) std::sqrt(e / step));
    }
    const float floor = std::max(0.004f, top * 0.06f);
    int last = blocks - 1;
    while (last > 0 && level[(size_t) last] < floor) --last;
    int first = last, quiet = 0;
    for (int b = last; b >= 0 && last - b < 15 * 50; --b)
    {
        if (level[(size_t) b] >= floor) { first = b; quiet = 0; }
        else if (++quiet > 45 && last - first > 30) break;  // 0.9 s of silence, and not only a short "oh" after it
    }
    return { std::max(0, first * step - rate / 12), std::min(n, (last + 1) * step + rate / 6) };
}

// Follows a program by its name: finds it when it opens, and again when it was closed. Call tick() every few seconds
class Follower
{
public:
    explicit Follower(Loopback::Heard h) : heard(std::move(h)) {}
    enum class State { off, waiting, on, refused };

    // "": off. "*": all the PC but this app. Several names are cut by "|": the first one that runs
    void follow(const std::string& name)
    {
        if (name == exe) return;
        exe = name;
        pid = 0;
        loop.stop();
        tick();
    }
    void tick()
    {
        const auto s = loop.state();
        worked = worked || s == Loopback::State::on;
        if (exe.empty() || (s == Loopback::State::refused && !worked)) return;
        const bool ended = s == Loopback::State::off || s == Loopback::State::refused;  // Windows' sound was restarted, or was not back yet
        if (exe == "*") { if (ended) loop.start(0, heard); return; }
        uint32_t now = 0;
        for (size_t from = 0; now == 0 && from < exe.size();)
        {
            const auto to = std::min(exe.find('|', from), exe.size());
            now = findProgram(exe.substr(from, to - from));
            from = to + 1;
        }
        if (now == pid && (now == 0 || !ended)) return;
        pid = now;
        if (now == 0) loop.stop();
        else loop.start(now, heard);
    }
    // Windows' sound was restarted: the capture goes on without any error, but hears nothing until it is made again
    void again()
    {
        pid = 0;
        loop.stop();
        tick();
    }
    State state() const
    {
        if (exe.empty()) return State::off;
        const auto s = loop.state();
        return s == Loopback::State::refused ? State::refused : s == Loopback::State::on ? State::on : State::waiting;
    }

private:
    const Loopback::Heard heard;
    std::string exe;
    uint32_t pid = 0;
    bool worked = false;  // else "refused" is this Windows, for good
    Loopback loop;
};

// The last 30 seconds, on this PC only, in 3 MB; nothing at all while it is off
class Memory
{
public:
    static constexpr int kRate = 48000, kFrames = kRate * 30;

    void listenTo(const std::string& exe)
    {
        if (!exe.empty())
        {
            const juce::SpinLock::ScopedLockType l(lock);
            if (ring.empty()) ring.assign((size_t) kFrames, 0);
        }
        who.follow(exe);
        if (exe.empty())
        {
            std::vector<int16_t> gone;
            const juce::SpinLock::ScopedLockType l(lock);
            std::swap(ring, gone);
            at = filled = 0;
        }
    }
    void tick() { who.tick(); }
    void again() { who.again(); }
    Follower::State state() const { return who.state(); }

    // What it holds, oldest first, brought up to a good level. Null: nothing was heard
    std::shared_ptr<Clip> take() const
    {
        auto c = std::make_shared<Clip>();
        c->rate = kRate;
        {
            c->pcm.reserve((size_t) kFrames);
            const juce::SpinLock::ScopedLockType l(lock);
            for (int i = 0; i < filled; ++i) c->pcm.push_back(ring[(size_t) ((at - filled + i + kFrames) % kFrames)]);
        }
        c->frames = (int) c->pcm.size();
        int top = 0;
        for (int16_t v : c->pcm) top = juce::jmax(top, std::abs((int) v));
        if (top < 200) return nullptr;
        const float gain = juce::jmin(8.0f, 24000.0f / (float) top);
        for (auto& v : c->pcm) v = (int16_t) juce::roundToInt((float) v * gain);
        return c;
    }
    float level() { return heard.exchange(0.0f); }  // the loudest since the last call, for the picture

private:
    void put(const float* x, int n)
    {
        float top = 0.0f;
        const juce::SpinLock::ScopedLockType l(lock);  // held by take() for a few milliseconds at most, and this is not the audio callback
        if (ring.empty()) return;
        for (int i = 0; i < n; ++i)
        {
            const float v = juce::jlimit(-1.0f, 1.0f, 0.5f * (x[2 * i] + x[2 * i + 1]));
            top = juce::jmax(top, std::abs(v));
            ring[(size_t) at] = (int16_t) (v * 32767.0f);
            at = (at + 1) % kFrames;
        }
        filled = juce::jmin(kFrames, filled + n);
        holdPeak(heard, top);
    }
    std::vector<int16_t> ring;
    int at = 0, filled = 0;
    std::atomic<float> heard { 0.0f };
    mutable juce::SpinLock lock;
    Follower who { [this](const float* x, int n) { put(x, n); } };
};

// Music for the microphone: written by the program's thread, read by the audio callback at its own pace (the two clocks drift apart)
class Bed
{
public:
    Bed() { for (auto& b : buf) b.assign((size_t) kSize, 0.0f); }
    void listenTo(const std::string& exe) { on = !exe.empty(); who.follow(exe); }
    void tick() { who.tick(); }
    void again() { who.again(); }
    Follower::State state() const { return who.state(); }
    float level() { return heard.exchange(0.0f); }
    KeyEar* song = nullptr;  // hears it too; set before the first listenTo

    // Audio thread
    bool wanted() const { return on.load(std::memory_order_relaxed); }
    void render(float* L, float* R, int n, double rate)
    {
        const double base = 48000.0 / rate;
        const int ready = fifo.getNumReady(), want = 2880 + (int) (n * base);  // 60 ms ahead
        if (!flowing) flowing = ready >= want;
        if (!flowing || ready < (int) (n * base * 1.01) + 3)
        {
            flowing = false;
            juce::FloatVectorOperations::clear(L, n);
            juce::FloatVectorOperations::clear(R, n);
            return;
        }
        if (ready > want * 4) fifo.finishedRead(ready - want);  // the callback had stopped for a while
        const double step = base * (1.0 + 0.004 * juce::jlimit(-1.0, 1.0, (fifo.getNumReady() - want) / (double) want));
        int s1, n1, s2, n2;
        fifo.prepareToRead(fifo.getNumReady(), s1, n1, s2, n2);
        for (int i = 0; i < n; ++i)
        {
            const int k = (int) pos, a = (s1 + k) % kSize, b = (a + 1) % kSize;
            const float f = (float) (pos - k);
            L[i] = buf[0][(size_t) a] + (buf[0][(size_t) b] - buf[0][(size_t) a]) * f;
            R[i] = buf[1][(size_t) a] + (buf[1][(size_t) b] - buf[1][(size_t) a]) * f;
            pos += step;
        }
        fifo.finishedRead((int) pos);
        pos -= (int) pos;
    }

private:
    static constexpr int kSize = 32768;
    void put(const float* x, int n)
    {
        int s1, n1, s2, n2;
        fifo.prepareToWrite(n, s1, n1, s2, n2);  // full: the rest is dropped, nobody is reading
        float top = 0.0f;
        for (int i = 0; i < n1 + n2; ++i)
        {
            const int to = i < n1 ? s1 + i : s2 + i - n1;
            for (int c = 0; c < 2; ++c) { buf[c][(size_t) to] = x[2 * i + c]; top = juce::jmax(top, std::abs(x[2 * i + c])); }
        }
        fifo.finishedWrite(n1 + n2);
        holdPeak(heard, top);
        if (song != nullptr) song->push(x, n);
    }
    juce::AbstractFifo fifo { kSize };
    std::vector<float> buf[2];
    double pos = 0.0;
    bool flowing = false;
    std::atomic<bool> on { false };
    std::atomic<float> heard { 0.0f };
    Follower who { [this](const float* x, int n) { put(x, n); } };
};

// The music the player sings to, for the Autotune: the one sent into the microphone, else all the PC but this app
class SongEar
{
public:
    explicit SongEar(Bed& b) : bed(b) { bed.song = &key; }
    ~SongEar() { who.follow({}); bed.listenTo({}); bed.song = nullptr; }
    void follow(bool on)
    {
        key.open(on);
        who.follow(on && !bed.wanted() ? "*" : "");
    }
    void tick() { who.tick(); }
    void again() { who.again(); }
    bool refused() const { return who.state() == Follower::State::refused; }

    KeyEar key;

private:
    Bed& bed;
    Follower who { [this](const float* x, int n) { key.push(x, n); } };
};
} // namespace vx
