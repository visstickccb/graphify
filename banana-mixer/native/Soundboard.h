#pragma once
// Soundboard (clips mixed into the Discord output and the headphones) and the headphone output itself.
#include <juce_audio_utils/juce_audio_utils.h>
#include "Lang.h"
#include <atomic>
#include <memory>
#include <vector>

namespace vx {

struct Clip {
    juce::String name;
    juce::File file;
    std::vector<int16_t> pcm;  // 16-bit, interleaved, mono kept mono: a quarter of the float stereo memory
    int channels = 1, frames = 0;
    double rate = 48000.0;
    double seconds() const { return frames / rate; }
    float at(int frame, int ch) const { return pcm[(size_t) (frame * channels + juce::jmin(ch, channels - 1))] * (1.0f / 32767.0f); }
    void put(int frame, int ch, float v) { pcm[(size_t) (frame * channels + ch)] = (int16_t) juce::roundToInt(juce::jlimit(-1.0f, 1.0f, v) * 32767.0f); }
};

class Soundboard
{
public:
    static constexpr double kMaxSeconds = 120.0;  // shortcut: clips are cut at 2 min to bound memory, stream from disk if longer clips matter

    Soundboard() { formats.registerBasicFormats(); }

    std::atomic<float> gainDb { 0.0f };

    static juce::File folder()
    {
        return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("VisxeurAudio").getChildFile("clips");
    }

    // Decodes a file (WAV, MP3, FLAC, OGG, AIFF). Video and AAC go through ffmpeg when it is installed.
    std::shared_ptr<Clip> decode(const juce::File& f, juce::String& error)
    {
        std::unique_ptr<juce::AudioFormatReader> r(formats.createReaderFor(f));
        if (r == nullptr) {
            error = vxlang::tx("Format non lu : ") + f.getFileName()
                  + vxlang::tx(" (pour MP4/M4A, installe ffmpeg ou convertis en MP3)");
            return nullptr;
        }
        const auto len = (int) juce::jmin<juce::int64>(r->lengthInSamples, (juce::int64) (r->sampleRate * kMaxSeconds));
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
            r->read(&chunk, 0, k, pos, true, c->channels > 1);
            for (int ch = 0; ch < c->channels; ++ch)
                for (int i = 0; i < k; ++i) c->put(pos + i, ch, chunk.getSample(ch, i));
        }
        return c;
    }

    // Copies the file into the clips folder (so it survives a restart), converting video with ffmpeg
    bool import(const juce::File& src, juce::String& error)
    {
        folder().createDirectory();
        const auto ext = src.getFileExtension().toLowerCase();
        const bool video = juce::StringArray { ".mp4", ".m4a", ".mov", ".mkv", ".webm", ".aac" }.contains(ext);
        auto dest = folder().getNonexistentChildFile(src.getFileNameWithoutExtension(), video ? ".wav" : ext, false);
        if (video) {
            juce::ChildProcess p;
            const juce::StringArray cmd { "ffmpeg", "-y", "-loglevel", "error", "-i", src.getFullPathName(), "-vn", "-ac", "2", "-ar", "48000", dest.getFullPathName() };
            if (!p.start(cmd) || !p.waitForProcessToFinish(120000) || p.getExitCode() != 0 || !dest.existsAsFile()) {
                dest.deleteFile();
                error = vxlang::tx("Impossible de lire ") + src.getFileName()
                      + vxlang::tx(" : installe ffmpeg (winget install ffmpeg) ou convertis-le en MP3.");
                return false;
            }
        } else if (!src.copyFileTo(dest)) {
            error = vxlang::tx("Copie impossible : ") + src.getFileName();
            return false;
        }
        auto c = decode(dest, error);
        if (c == nullptr) {
            dest.deleteFile();
            return false;
        }
        const juce::SpinLock::ScopedLockType l(lock);
        clips.push_back(c);
        return true;
    }

    // Loads every clip saved by earlier sessions, oldest first
    void loadSaved()
    {
        auto files = folder().findChildFiles(juce::File::findFiles, false);
        std::sort(files.begin(), files.end(), [](const juce::File& a, const juce::File& b) { return a.getCreationTime() < b.getCreationTime(); });
        for (auto& f : files) {
            juce::String err;
            if (auto c = decode(f, err)) {
                const juce::SpinLock::ScopedLockType l(lock);
                clips.push_back(c);
            }
        }
    }

    int size() const { return (int) clips.size(); }  // UI thread only: clips change on the UI thread
    const Clip& clip(int i) const { return *clips[(size_t) i]; }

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

    bool isPassing() const
    {
        const juce::SpinLock::ScopedLockType l(lock);
        for (auto& v : voices) if (v.clip != nullptr && v.clip == passing.get()) return true;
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
            const float vg = v.monitorOnly ? 1.0f : g;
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

    juce::AudioFormatManager formats;
    std::vector<std::shared_ptr<Clip>> clips;
    std::shared_ptr<Clip> testClip, passing;
    int testPos = 0, testState = 0;
    Voice voices[32];
    mutable juce::SpinLock lock;
};

// Second output device for the headphones. The main callback pushes samples into a FIFO, this device pulls them.
class MonitorOut : public juce::AudioIODeviceCallback
{
public:
    MonitorOut() { fifo.setTotalSize(kSize); buf.setSize(2, kSize); tmp.setSize(2, kSize); }
    ~MonitorOut() override { close(); }

    // Opens the device at the main device's rate so the pitch matches. Returns an error message or "".
    juce::String open(const juce::String& typeName, const juce::String& deviceName, double rate)
    {
        close();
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

    bool isOpen() const { return running; }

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
    }

    void audioDeviceAboutToStart(juce::AudioIODevice*) override {}
    void audioDeviceStopped() override {}

private:
    static constexpr int kSize = 16384;
    juce::AudioDeviceManager dm;
    juce::AbstractFifo fifo { kSize };
    juce::AudioBuffer<float> buf, tmp;
    bool running = false;
};

} // namespace vx
