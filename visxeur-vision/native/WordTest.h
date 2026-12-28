#pragma once
#include "Chime.h"
#include "Clips.h"
#include "WordView.h"
#include "tests/words_test.h"

// The build machine, with a virtual sound card (tests/word.ps1): Windows plays the recordings of words.ul, the microphone VX Optic opens hears them.
// "seven" is taught in three takes, then said three times, then come six other words
struct WordTest : private juce::Timer
{
    WordTest(const juce::File& voices, std::function<void(const juce::String&)> then) : done(std::move(then))
    {
        if (vv::micRefused()) { juce::MessageManager::callAsync([d = done] { d("Windows blocks the microphone: FAILED"); }); return; }
        juce::PropertiesFile::Options o;
        o.millisecondsBeforeSaving = -1;
        props = std::make_unique<juce::PropertiesFile>(juce::File::createTempFile(".settings"), o);
        ear = std::make_unique<vx::WordEar>(*props, nullptr, vv::micReader);
        ear->onSaid = [this](const vx::words::Print& p, int)
        {
            if (k < 0) return;
            ++heard[k];
            if (k < 3) for (size_t i = 0; i < p.size(); ++i) sum[i] += p[i];
        };
        ear->onWord = [this](const juce::String&) { if (k >= 0) ++acted[k]; };
        ear->look(true);
        if (voices.loadFileAsData(data) && data.getSize() == 12 * 16000) startTimer(3000);  // time for the microphone to open
        else juce::MessageManager::callAsync([d = done] { d("no voices: FAILED"); });
    }

private:
    void timerCallback() override
    {
        startTimer(2600);
        if (++k == 3)
        {
            float len = 0.0f;
            for (float v : sum) len += v * v;
            for (auto& v : sum) v /= std::sqrt(juce::jmax(1.0e-6f, len));
            ear->set("clip", sum);
        }
        if (k < 12)
        {
            wav = vv::chimeWav(voiceOf(data.getData(), k, 44100.0));
            vv::playWav(&wav);
            return;
        }
        stopTimer();
        vv::playWav(nullptr);
        juce::String said;
        bool ok = true;
        for (int i = 0; i < 12; ++i)
        {
            said << (i == 3 || i == 6 ? "| " : "") << heard[i] << (acted[i] > 0 ? "! " : " ");
            ok = ok && (i >= 3 || heard[i] == 1) && acted[i] == (i >= 3 && i < 6 ? 1 : 0);
        }
        done("heard: " + said + (ok ? "ok" : "FAILED"));
    }

    std::function<void(const juce::String&)> done;
    std::unique_ptr<juce::PropertiesFile> props;
    std::unique_ptr<vx::WordEar> ear;
    juce::MemoryBlock data;
    std::vector<char> wav;
    vx::words::Print sum {};
    int k = -1, heard[13] {}, acted[13] {};
};
