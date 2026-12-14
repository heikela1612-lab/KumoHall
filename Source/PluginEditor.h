#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

// No controls – just the picture. Clicking the cloud toggles bypass;
// the cloud then turns dark and stormy.
class KumoHallEditor : public juce::AudioProcessorEditor,
                       private juce::Timer
{
public:
    explicit KumoHallEditor (KumoHallProcessor&);
    ~KumoHallEditor() override = default;

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    bool isOverCloud (juce::Point<int> p) const;

    KumoHallProcessor& processor;
    juce::Image light, dark, mask;
    float darkness = 0.0f; // 0 = bright, 1 = gloomy (animated)

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KumoHallEditor)
};
