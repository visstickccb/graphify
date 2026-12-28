#pragma once
// Soundboard (clips mixed into the Discord output and the headphones) and the headphone output itself.
#include <juce_audio_utils/juce_audio_utils.h>
#include "Dsp.h"
#include "Lang.h"
#include "Platform.h"
#include "Tube.h"
#include <atomic>
#include <functional>
#include <memory>
#include <vector>

namespace vx {

struct Clip {
    juce::String name;
    juce::File file;
    std::vector<int16_t> pcm;  // 16-bit, interleaved, mono kept mono: a quarter of the float stereo memory
    int channels = 1, frames = 0;
    double rate = 48000.0;
    double from = 0.0, to = 0.0;  // the part of the file it is, in seconds (to 0: all of it)
    float level = 1.0f;  // what makes it as loud as the others (Loudness)
    double seconds() const { return frames / rate; }
    float at(int frame, int ch) const { return pcm[(size_t) (frame * channels + juce::jmin(ch, channels - 1))] * (1.0f / 32767.0f); }
    void put(int frame, int ch, float v) { pcm[(size_t) (frame * channels + ch)] = (int16_t) juce::roundToInt(juce::jlimit(-1.0f, 1.0f, v) * 32767.0f); }
};

inline bool saveWav(const Clip& c, const juce::File& f)
{
    f.getParentDirectory().createDirectory();
    f.deleteFile();
    std::unique_ptr<juce::OutputStream> out(f.createOutputStream());
    if (out == nullptr) return false;
    std::unique_ptr<juce::AudioFormatWriter> w(juce::WavAudioFormat().createWriterFor(out.get(), c.rate, (unsigned) c.channels, 16, {}, 0));
    if (w == nullptr) return false;
    out.release();  // the writer has it now
    juce::AudioBuffer<float> b(c.channels, c.frames);
    for (int ch = 0; ch < c.channels; ++ch) for (int i = 0; i < c.frames; ++i) b.setSample(ch, i, c.at(i, ch));
    return w->writeFromAudioSampleBuffer(b, 0, c.frames);
}

// What is said between two moments of a sound, sung over our own music (Tube.h). nullptr: no sentence in there
inline std::shared_ptr<Clip> sing(const Clip& c, double from, double to, int style)
{
    const int a = juce::jlimit(0, c.frames, (int) (from * c.rate)), b = juce::jlimit(a, c.frames, (int) (to * c.rate));
    std::vector<float> x((size_t) (b - a));
    for (int i = a; i < b; ++i) x[(size_t) (i - a)] = 0.5f * (c.at(i, 0) + c.at(i, 1));
    x = tube::ready(x, c.rate);
    const auto s = tube::make(x.data(), (int) x.size(), c.rate, style);
    if (s.left.empty()) return nullptr;
    auto song = std::make_shared<Clip>();
    song->channels = 2;
    song->rate = c.rate;
    song->frames = (int) s.left.size();
    song->pcm.resize(s.left.size() * 2);
    Loudness loud(song->rate);
    for (int i = 0; i < song->frames; ++i)
    {
        song->put(i, 0, s.left[(size_t) i]);
        song->put(i, 1, s.right[(size_t) i]);
        loud.add(0.5 * (song->at(i, 0) + song->at(i, 1)));
    }
    song->level = loud.gain();
    return song;
}

// A few seconds of the microphone as it comes in, before any effect: the booth and the magic setting work on them
class Take
{
public:
    void start(double fs, double seconds)  // UI thread
    {
        std::vector<float> fresh[2];
        for (auto& f : fresh) f.assign((size_t) (fs * seconds), 0.0f);
        const juce::SpinLock::ScopedLockType l(lock);
        for (int c = 0; c < 2; ++c) std::swap(x[c], fresh[c]);
        hz = fs;
        at = 0;
        on = true;
    }
    void stop() { const juce::SpinLock::ScopedLockType l(lock); on = false; }

    void push(const float* const* in, int n)  // audio thread
    {
        const juce::SpinLock::ScopedTryLockType l(lock);
        if (!l.isLocked() || !on) return;
        const int k = juce::jmin(n, (int) x[0].size() - at);
        for (int c = 0; c < 2; ++c) std::copy_n(in[c], k, x[c].begin() + at);
        at += k;
        if (at >= (int) x[0].size()) on = false;
    }

    // UI thread. The rest is read once it is done
    bool done() const { const juce::SpinLock::ScopedLockType l(lock); return !on && at > 0 && at >= (int) x[0].size(); }
    float progress() const { const juce::SpinLock::ScopedLockType l(lock); return x[0].empty() ? 0.0f : (float) at / (float) x[0].size(); }
    double rate() const { return hz; }
    int channel() const { return power(1) > power(0) * 1.05 ? 1 : 0; }  // the input that has the microphone
    bool both() const { return juce::jmin(power(0), power(1)) > juce::jmax(power(0), power(1)) * 0.1; }  // a stereo microphone
    const std::vector<float>& voice() const { return x[channel()]; }
    float loudest() const { float m = 0.0f; for (auto& c : x) for (float v : c) m = juce::jmax(m, std::abs(v)); return m; }
    float loudness(float from, float width) const  // the highest point of a slice, for the picture (what is not in yet is 0)
    {
        const juce::SpinLock::ScopedLockType l(lock);
        const int n = (int) x[0].size(), a = (int) (from * (float) n), b = juce::jmin(n, a + (int) (width * (float) n));
        float m = 0.0f;
        for (int i = a; i < b; i += 8) m = juce::jmax(m, std::abs(x[0][(size_t) i]), std::abs(x[1][(size_t) i]));
        return m;
    }

private:
    double power(int c) const { double p = 0.0; for (float v : x[c]) p += v * v; return p; }
    std::vector<float> x[2];
    double hz = 48000.0;
    int at = 0;
    bool on = false;
    mutable juce::SpinLock lock;
};

// A recorded sentence through a channel, with "tail" seconds for the last echo. Takes a moment: not on the UI thread
inline std::shared_ptr<Clip> through(Strip& s, const std::vector<float>& x, double fs, double tail)
{
    s.prepare(fs);
    auto c = std::make_shared<Clip>();
    c->rate = fs;
    c->frames = (int) x.size() + (int) (tail * fs);
    c->pcm.resize((size_t) c->frames);
    for (int i = 0; i < c->frames; ++i)
    {
        if (i % 480 == 0) s.beginBlock();
        c->put(i, 0, (float) s.process(i < (int) x.size() ? x[(size_t) i] : 0.0f));
    }
    return c;
}

class Soundboard
{
public:
    static constexpr double kMaxSeconds = 120.0;  // shortcut: clips are cut at 2 min to bound memory, stream from disk if longer clips matter

    std::atomic<float> gainDb { 0.0f };
    std::atomic<bool> even { true };  // every pad as loud as the others

    static juce::File folder()
    {
        return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("VisxeurAudio").getChildFile("clips");
    }

    // Decodes a file (WAV, MP3, FLAC, OGG, AIFF). From any thread, as bring
    // from, to: only that part, in seconds (to 0: up to the end)
    static std::shared_ptr<Clip> decode(const juce::File& f, juce::String& error, double from = 0.0, double to = 0.0)
    {
        std::unique_ptr<juce::AudioFormatReader> r(formats().createReaderFor(f));
        if (r == nullptr) {
            error = vxlang::tx("Format non lu : ") + f.getFileName();
            return nullptr;
        }
        const bool part = to > from && from >= 0.0;
        const auto start = part ? juce::jmin(r->lengthInSamples, (juce::int64) (from * r->sampleRate)) : 0;
        const auto len = (int) juce::jmin<juce::int64>(r->lengthInSamples - start, (juce::int64) (r->sampleRate * juce::jmin(kMaxSeconds, part ? to - from : kMaxSeconds)));
        if (len <= 0) {
            error = vxlang::tx("Fichier vide : ") + f.getFileName();
            return nullptr;
        }
        auto c = std::make_shared<Clip>();
        c->name = f.getFileNameWithoutExtension();
        c->file = f;
        c->rate = r->sampleRate;
        c->channels = r->numChannels == 1 ? 1 : 2;
        c->frames = len;
        c->pcm.resize((size_t) len * (size_t) c->channels);
        juce::AudioBuffer<float> chunk(c->channels, 32768);  // decoded in pieces so a long file never sits in RAM as float
        for (int pos = 0; pos < len; pos += chunk.getNumSamples()) {
            const int k = juce::jmin(chunk.getNumSamples(), len - pos);
            r->read(&chunk, 0, k, start + pos, true, c->channels > 1);
            for (int ch = 0; ch < c->channels; ++ch)
                for (int i = 0; i < k; ++i) c->put(pos + i, ch, chunk.getSample(ch, i));
        }
        if (part)
        {
            c->from = from;
            c->to = to;
            const int fade = juce::jmin(len / 2, (int) (c->rate * 0.004));  // no click where it was cut
            for (int i = 0; i < fade; ++i)
                for (int ch = 0; ch < c->channels; ++ch)
                    for (int at : { i, len - 1 - i }) c->put(at, ch, c->at(at, ch) * (float) i / (float) fade);
        }
        Loudness loud(c->rate);
        for (int i = 0; i < len; ++i) loud.add(0.5 * (c->at(i, 0) + c->at(i, 1)));
        c->level = loud.gain();
        return c;
    }

    // A sound on its way in: copied into the clips folder (so it survives a restart), then decoded. Of a video, or of a file this app does not
    // read by itself, only the sound is kept: Windows reads it, or else ffmpeg if there is one. Takes a moment: not on the UI thread
    static std::shared_ptr<Clip> bring(const juce::File& src, juce::String& error, double from = 0.0, double to = 0.0, bool any = true)
    {
        folder().createDirectory();
        const bool plain = std::unique_ptr<juce::AudioFormatReader>(formats().createReaderFor(src)) != nullptr;
        const auto dest = folder().getNonexistentChildFile(src.getFileNameWithoutExtension(), plain ? src.getFileExtension().toLowerCase() : ".wav", false);
        if (plain ? !src.copyFileTo(dest) : !any || !soundTo(src, dest))
        {
            dest.deleteFile();
            error = plain ? vxlang::tx("Copie impossible : ") + src.getFileName() : vxlang::tx("Impossible de lire ") + src.getFileName() + vxlang::tx(" : Windows n'y trouve pas de son. Convertis-le en MP3.");
            return nullptr;
        }
        auto c = decode(dest, error, from, to);
        if (c == nullptr) dest.deleteFile();
        return c;
    }
    void add(std::shared_ptr<Clip> c) { const juce::SpinLock::ScopedLockType l(lock); clips.push_back(std::move(c)); }  // UI thread

    // A sound shared by someone else: never a video
    bool import(const juce::File& src, juce::String& error)
    {
        auto c = bring(src, error, 0.0, 0.0, false);
        if (c != nullptr) add(c);
        return c != nullptr;
    }

    // Loads every clip saved by earlier sessions, oldest first. cut: the part kept of each
    void loadSaved(const std::function<std::pair<double, double>(const juce::File&)>& cut)
    {
        auto files = folder().findChildFiles(juce::File::findFiles, false);
        std::sort(files.begin(), files.end(), [](const juce::File& a, const juce::File& b) { return a.getCreationTime() < b.getCreationTime(); });
        for (auto& f : files) {
            juce::String err;
            const auto [from, to] = cut(f);
            if (auto c = decode(f, err, from, to)) {
                const juce::SpinLock::ScopedLockType l(lock);
                clips.push_back(c);
            }
        }
    }

    int size() const { return (int) clips.size(); }  // UI thread only: clips change on the UI thread
    const Clip& clip(int i) const { return *clips[(size_t) i]; }

    // Another part of its file, under another name. The file keeps everything: it can be cut again
    bool recut(int i, double from, double to, const juce::String& name, juce::String& error)
    {
        auto f = clips[(size_t) i]->file;
        if (name.isNotEmpty() && name != f.getFileNameWithoutExtension())
        {
            const auto dest = folder().getNonexistentChildFile(juce::File::createLegalFileName(name), f.getFileExtension(), false);
            if (!f.moveFileTo(dest)) { error = vxlang::tx("Impossible de renommer ce son."); return false; }
            f = dest;
            clips[(size_t) i]->file = f;
        }
        auto c = decode(f, error, from, to);
        if (c == nullptr) return false;
        const juce::SpinLock::ScopedLockType l(lock);
        stopClip(clips[(size_t) i].get());
        std::swap(clips[(size_t) i], c);  // the old one is freed after the lock
        return true;
    }

    // Two short notes in the headphones, going up or down: in a game this app is not on screen
    void blip(bool up)
    {
        auto c = std::make_shared<Clip>();
        c->frames = 48000 * 13 / 100;
        c->pcm.resize((size_t) c->frames);
        for (int i = 0; i < c->frames; ++i)
        {
            const double t = i / 48000.0, part = std::fmod(t, 0.065) / 0.065, hz = (t < 0.065) == up ? 660.0 : 990.0;
            c->put(i, 0, (float) (0.09 * std::sin(2.0 * kPi * hz * t) * std::sin(kPi * part)));
        }
        play(c, true);
    }

    void remove(int i)
    {
        std::shared_ptr<Clip> dead;
        {
            const juce::SpinLock::ScopedLockType l(lock);
            stopClip(clips[(size_t) i].get());
            dead = clips[(size_t) i];
            clips.erase(clips.begin() + i);
        }
        dead->file.deleteFile();  // the buffer is freed here, on the UI thread, never in the audio callback
    }

    // Starts the clip, or stops it if it is already playing
    void toggle(int i)
    {
        const juce::SpinLock::ScopedLockType l(lock);
        auto* c = clips[(size_t) i].get();
        if (stopClip(c)) return;
        startVoice(c, false);
    }

    // A sound that is no pad: one of the library tried in the headphones, or a sentence said to everybody. The new one replaces the old; none: silence
    void play(std::shared_ptr<Clip> c, bool headphonesOnly)
    {
        const juce::SpinLock::ScopedLockType l(lock);
        stopClip(passing.get());
        std::swap(passing, c);  // the old one is freed after the lock, on the UI thread
        if (passing != nullptr) startVoice(passing.get(), headphonesOnly);
    }

    bool isPassing(const Clip* one = nullptr) const  // one: is it this very one
    {
        const juce::SpinLock::ScopedLockType l(lock);
        for (auto& v : voices) if (v.clip != nullptr && v.clip == passing.get() && (one == nullptr || one == v.clip)) return true;
        return false;
    }

    void stopAll()
    {
        const juce::SpinLock::ScopedLockType l(lock);
        for (auto& v : voices) v.clip = nullptr;
        testState = 0;
    }

    bool isPlaying(int i) const
    {
        const juce::SpinLock::ScopedLockType l(lock);
        for (auto& v : voices) if (v.clip == clips[(size_t) i].get()) return true;
        return false;
    }

    // Mic test: record 5 s of the output, then play it back in the headphones only
    void startTest(double fs)
    {
        auto c = std::make_shared<Clip>();
        c->name = vxlang::tx("Test micro");
        c->rate = fs;
        c->channels = 2;
        c->frames = (int) (fs * 5.0);
        c->pcm.assign((size_t) c->frames * 2, 0);
        std::shared_ptr<Clip> old;
        {
            const juce::SpinLock::ScopedLockType l(lock);
            stopClip(testClip.get());
            old = testClip;
            testClip = c;
            testPos = 0;
            testState = 1;
        }
    }

    // 0 idle, 1 recording, 2 playing back
    int testStatus() const
    {
        const juce::SpinLock::ScopedLockType l(lock);
        if (testState == 2) {
            for (auto& v : voices) if (v.clip == testClip.get()) return 2;
            return 0;
        }
        return testState;
    }

    // Audio thread. Adds clips to board (Discord + headphones) and the mic test to extra (headphones only).
    void render(float* boardL, float* boardR, float* extraL, float* extraR, int n, double fs)
    {
        juce::FloatVectorOperations::clear(boardL, n);
        juce::FloatVectorOperations::clear(boardR, n);
        juce::FloatVectorOperations::clear(extraL, n);
        juce::FloatVectorOperations::clear(extraR, n);
        const juce::SpinLock::ScopedTryLockType l(lock);
        if (!l.isLocked()) return;  // the UI holds the lock for a few instructions: skip this block rather than wait
        const float g = juce::Decibels::decibelsToGain(gainDb.load(std::memory_order_relaxed), -100.0f);
        for (auto& v : voices) {
            if (v.clip == nullptr) continue;
            const Clip& a = *v.clip;
            const double step = a.rate / fs;
            const int len = a.frames;
            float* dl = v.monitorOnly ? extraL : boardL;
            float* dr = v.monitorOnly ? extraR : boardR;
            const float vg = v.monitorOnly ? 1.0f : even.load(std::memory_order_relaxed) ? g * a.level : g;
            for (int i = 0; i < n; ++i) {
                const int k = (int) v.pos;
                if (k + 1 >= len) { v.clip = nullptr; break; }
                const float f = (float) (v.pos - k);
                const float l0 = a.at(k, 0), l1 = a.at(k + 1, 0), r0 = a.at(k, 1), r1 = a.at(k + 1, 1);
                dl[i] += vg * (l0 + (l1 - l0) * f);
                dr[i] += vg * (r0 + (r1 - r0) * f);
                v.pos += step;
            }
        }
    }

    // Audio thread: feeds the mic test recorder with the output
    void capture(const float* L, const float* R, int n)
    {
        const juce::SpinLock::ScopedTryLockType l(lock);
        if (!l.isLocked() || testState != 1 || testClip == nullptr) return;
        auto& a = *testClip;
        const int k = juce::jmin(n, a.frames - testPos);
        for (int i = 0; i < k; ++i) { a.put(testPos + i, 0, L[i]); a.put(testPos + i, 1, R[i]); }
        testPos += k;
        if (testPos >= a.frames) {
            testState = 2;
            startVoice(testClip.get(), true);
        }
    }

private:
    struct Voice { Clip* clip = nullptr; double pos = 0.0; bool monitorOnly = false; };

    bool stopClip(const Clip* c)
    {
        bool found = false;
        for (auto& v : voices) if (c != nullptr && v.clip == c) { v.clip = nullptr; found = true; }
        return found;
    }

    void startVoice(Clip* c, bool monitorOnly)
    {
        for (auto& v : voices)
            if (v.clip == nullptr) { v = { c, 0.0, monitorOnly }; return; }
    }

    static juce::AudioFormatManager& formats()
    {
        static struct All : juce::AudioFormatManager { All() { registerBasicFormats(); } } all;
        return all;
    }
    static bool soundTo(const juce::File& src, const juce::File& dest)
    {
        Clip c;
        if (soundOf(src.getFullPathName().toStdString(), kMaxSeconds, c.pcm, c.channels, c.rate))
        {
            c.frames = (int) c.pcm.size() / c.channels;
            return saveWav(c, dest);
        }
        juce::ChildProcess p;
        const juce::StringArray cmd { "ffmpeg", "-y", "-loglevel", "error", "-i", src.getFullPathName(), "-vn", "-t", juce::String(kMaxSeconds), "-ac", "2", "-ar", "48000", dest.getFullPathName() };
        return p.start(cmd) && p.waitForProcessToFinish(120000) && p.getExitCode() == 0 && dest.existsAsFile();
    }
    std::vector<std::shared_ptr<Clip>> clips;
    std::shared_ptr<Clip> testClip, passing;
    int testPos = 0, testState = 0;
    Voice voices[32];
    mutable juce::SpinLock lock;
};

// Second output device for the headphones. The main callback pushes samples into a FIFO, this device pulls them.
class MonitorOut : public juce::AudioIODeviceCallback, private juce::ChangeListener
{
public:
    MonitorOut() { fifo.setTotalSize(kSize); buf.setSize(2, kSize); tmp.setSize(2, kSize); dm.addChangeListener(this); }
    ~MonitorOut() override { dm.removeChangeListener(this); close(); }

    // Opens the device at the main device's rate so the pitch matches. Returns an error message or "".
    juce::String open(const juce::String& typeName, const juce::String& deviceName, double rate)
    {
        close();
        device = deviceName;
        auto err = dm.initialise(0, 2, nullptr, false);
        if (err.isNotEmpty()) return err;
        dm.setCurrentAudioDeviceType(typeName, true);
        auto setup = dm.getAudioDeviceSetup();
        setup.outputDeviceName = deviceName;
        setup.inputDeviceName = {};
        setup.sampleRate = rate;
        setup.useDefaultOutputChannels = true;
        err = dm.setAudioDeviceSetup(setup, true);
        if (err.isNotEmpty()) return err;
        dm.addAudioCallback(this);
        running = true;
        return {};
    }

    void close()
    {
        if (running) dm.removeAudioCallback(this);
        dm.closeAudioDevice();
        running = false;
    }

    bool isOpen() const { auto* dev = dm.getCurrentAudioDevice(); return running && dev != nullptr && dev->isPlaying(); }

    // Headphone volume only (what you hear); Discord's mix is a separate path, untouched. 0..1.
    void setVolume(float v) { vol.store(juce::jlimit(0.0f, 1.0f, v)); }

    // Main audio thread
    void push(const float* L, const float* R, int n)
    {
        if (!running) return;
        int s1, n1, s2, n2;
        if (fifo.getFreeSpace() < n) return;  // headphones stalled: drop rather than block
        fifo.prepareToWrite(n, s1, n1, s2, n2);
        buf.copyFrom(0, s1, L, n1); buf.copyFrom(1, s1, R, n1);
        if (n2 > 0) { buf.copyFrom(0, s2, L + n1, n2); buf.copyFrom(1, s2, R + n1, n2); }
        fifo.finishedWrite(n1 + n2);
    }

    void audioDeviceIOCallbackWithContext(const float* const*, int, float* const* out, int numOut, int n,
                                          const juce::AudioIODeviceCallbackContext&) override
    {
        // Two clocks drift apart. Small drift: read one sample more or less and stretch it over the block
        // (inaudible, no click). Big gap (a stall): drop the surplus at once.
        const int keep = 2 * n + 256, ready = fifo.getNumReady();
        if (ready > keep + 8 * n) fifo.finishedRead(ready - keep - n);
        const int avail = fifo.getNumReady();
        const int m = n < 2 || n + 1 > kSize ? n : avail > keep + n ? n + 1 : avail < keep / 2 && avail >= n ? n - 1 : n;
        const int got = juce::jmin(m, avail);
        int s1, n1, s2, n2;
        fifo.prepareToRead(got, s1, n1, s2, n2);
        for (int ch = 0; ch < 2; ++ch) {
            tmp.copyFrom(ch, 0, buf, ch, s1, n1);
            if (n2 > 0) tmp.copyFrom(ch, n1, buf, ch, s2, n2);
        }
        fifo.finishedRead(n1 + n2);
        for (int ch = 0; ch < numOut; ++ch) {
            if (out[ch] == nullptr) continue;
            const float* src = tmp.getReadPointer(juce::jmin(ch, 1));
            if (got == m && m != n) {
                const double step = (double) (m - 1) / (double) (n - 1);
                for (int i = 0; i < n; ++i) {
                    const double p = i * step;
                    const int k = juce::jmin((int) p, m - 2);
                    out[ch][i] = src[k] + (src[k + 1] - src[k]) * (float) (p - k);
                }
            } else {
                const int c = juce::jmin(got, n);
                juce::FloatVectorOperations::copy(out[ch], src, c);
                juce::FloatVectorOperations::clear(out[ch] + c, n - c);
            }
        }
        const float g = vol.load();
        if (g != 1.0f)
            for (int ch = 0; ch < numOut; ++ch)
                if (out[ch] != nullptr) juce::FloatVectorOperations::multiply(out[ch], g, n);
    }

    void audioDeviceAboutToStart(juce::AudioIODevice*) override {}
    void audioDeviceStopped() override {}

private:
    // Headphones unplugged: the manager goes on with another output by itself, maybe the cable, and your friends would hear you twice
    void changeListenerCallback(juce::ChangeBroadcaster*) override
    {
        if (running && dm.getAudioDeviceSetup().outputDeviceName != device) close();
    }
    static constexpr int kSize = 16384;
    juce::AudioDeviceManager dm;
    juce::String device;
    juce::AbstractFifo fifo { kSize };
    juce::AudioBuffer<float> buf, tmp;
    std::atomic<float> vol { 1.0f };
    bool running = false;
};

} // namespace vx
