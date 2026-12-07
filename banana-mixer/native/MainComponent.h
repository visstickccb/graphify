#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Dsp.h"

namespace ui
{
struct TabBar;
struct MixPage;
struct FxPage;
struct Placeholder;
}

// Root component: header with tabs, the pages, and the audio callback that runs vx::Mixer
class MainComponent : public juce::AudioAppComponent, private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;

    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& info) override;
    void releaseResources() override {}
    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;

private:
    void timerCallback() override;
    void selectTab(int index);

    vx::Mixer mixer;  // declared first so the pages that reference it are destroyed before it
    juce::Label brand, status;
    std::unique_ptr<ui::TabBar> tabs;
    std::unique_ptr<ui::MixPage> mixPage;
    std::unique_ptr<ui::FxPage> fxPage;
    std::unique_ptr<ui::Placeholder> boardPage, voicePage;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
