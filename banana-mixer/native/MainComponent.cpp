#include "MainComponent.h"

MainComponent::MainComponent()
{
    gain.setRange(0.0, 2.0, 0.01);
    gain.setValue(1.0);
    gain.setTextValueSuffix(" x");
    gain.onValueChange = [this] { gainValue = (float) gain.getValue(); };
    mute.onClick = [this] { muted = mute.getToggleState(); };
    for (auto* c : { (juce::Component*) &gain, (juce::Component*) &gainLabel, (juce::Component*) &mute, (juce::Component*) &status })
        addAndMakeVisible(c);

    setAudioChannels(2, 2);  // default input and output devices, stereo
    startTimerHz(15);
}

MainComponent::~MainComponent()
{
    shutdownAudio();
}

void MainComponent::prepareToPlay(int, double) {}
void MainComponent::releaseResources() {}

void MainComponent::getNextAudioBlock(const juce::AudioSourceChannelInfo& info)
{
    auto* buf = info.buffer;
    // Output = input * gain, or silence when muted. Peak is read by the UI timer.
    const float g = muted ? 0.0f : gainValue.load();
    float p = 0.0f;
    for (int ch = 0; ch < buf->getNumChannels(); ++ch)
    {
        buf->applyGain(ch, info.startSample, info.numSamples, g);
        p = juce::jmax(p, buf->getMagnitude(ch, info.startSample, info.numSamples));
    }
    peak = p;
}

void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black);
    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(20.0f));
    g.drawText("VISXEUR AUDIO", getLocalBounds().removeFromTop(48), juce::Justification::centred);
}

void MainComponent::resized()
{
    auto area = getLocalBounds().reduced(24);
    area.removeFromTop(56);
    status.setBounds(area.removeFromBottom(28));
    auto row = area.removeFromTop(120);
    gainLabel.setBounds(row.removeFromLeft(90));
    mute.setBounds(row.removeFromRight(120).reduced(0, 30));
    gain.setBounds(row);
}

void MainComponent::timerCallback()
{
    const float db = juce::Decibels::gainToDecibels(peak.load(), -90.0f);
    status.setText("Niveau " + juce::String(db, 1) + " dB", juce::dontSendNotification);
}
