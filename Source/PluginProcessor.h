#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "KumoReverb.h"

class KumoHallProcessor : public juce::AudioProcessor
{
public:
    // Fixed mix: 90 % untouched original, 10 % hall.
    static constexpr float kDryLevel = 0.90f;
    static constexpr float kWetLevel = 0.10f;
    // brings the wet signal to ~unity loudness (measured with tools/ir_test.cpp)
    static constexpr float kWetTrim  = 1.24f;

    KumoHallProcessor();
    ~KumoHallProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Kumo Hall"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Hall"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioParameterBool* getBypassParameter() const override { return bypass; }

    bool isBypassed() const { return bypass->get(); }
    void toggleBypass();

private:
    juce::AudioParameterBool* bypass = nullptr;
    kumo::HallReverb reverb;

    float active = 1.0f;      // 1 = hall on, 0 = bypassed (smoothed)
    float activeStep = 0.0f;
    bool  tailSilent = false; // true once the tail has died out while bypassed

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KumoHallProcessor)
};
