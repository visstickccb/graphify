#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

// Smallest real mixer: input device -> gain and mute -> output device. The rest of the DSP comes next.
class MainComponent : public juce::AudioAppComponent, private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;

    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& info) override;
    void releaseResources() override;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    juce::Slider gain { juce::Slider::LinearHorizontal, juce::Slider::TextBoxBelow };
    juce::Label gainLabel { {}, "Volume" };
    juce::ToggleButton mute { "Muet" };
    juce::Label status;
    std::atomic<float> gainValue { 1.0f };
    std::atomic<bool> muted { false };
    std::atomic<float> peak { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
