#include "PluginProcessor.h"
#include "PluginEditor.h"

KumoHallProcessor::KumoHallProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    bypass = new juce::AudioParameterBool (juce::ParameterID { "bypass", 1 }, "Bypass", false);
    addParameter (bypass);
}

bool KumoHallProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in  = layouts.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono())
        return false;
    // mono -> stereo, mono -> mono and stereo -> stereo
    return in == out || (in == juce::AudioChannelSet::mono() && out == juce::AudioChannelSet::stereo());
}

void KumoHallProcessor::prepareToPlay (double sampleRate, int)
{
    reverb.prepare (sampleRate);
    active = isBypassed() ? 0.0f : 1.0f;
    activeStep = (float) (1.0 / (0.04 * sampleRate)); // 40 ms crossfade
    tailSilent = isBypassed();
}

void KumoHallProcessor::toggleBypass()
{
    bypass->beginChangeGesture();
    *bypass = ! bypass->get();
    bypass->endChangeGesture();
}

void KumoHallProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int n = buffer.getNumSamples();

    for (int ch = numIn; ch < numOut; ++ch)  // mono in -> stereo out
        buffer.copyFrom (ch, 0, buffer, 0, 0, n);

    const bool  wantHall = ! isBypassed();
    const float target = wantHall ? 1.0f : 0.0f;

    // Bypassed and the hall has fully decayed: leave the signal bit-identical.
    if (! wantHall && active <= 0.0f && tailSilent)
        return;

    if (wantHall && tailSilent)
    {
        reverb.reset();
        tailSilent = false;
    }

    float* left  = buffer.getWritePointer (0);
    float* right = buffer.getWritePointer (numOut > 1 ? 1 : 0);
    const bool stereo = numOut > 1;
    const float wetGain = kWetLevel * kWetTrim;
    float wetPeak = 0.0f;

    for (int i = 0; i < n; ++i)
    {
        if (active < target)      active = std::min (target, active + activeStep);
        else if (active > target) active = std::max (target, active - activeStep);

        const float inL = left[i];
        const float inR = stereo ? right[i] : inL;

        // When bypassed, the hall input is shut but its tail rings out naturally.
        float wl, wr;
        reverb.process (inL * active, inR * active, wl, wr);

        const float dry = 1.0f - (1.0f - kDryLevel) * active;
        wetPeak = std::max (wetPeak, std::max (std::abs (wl), std::abs (wr)));

        if (stereo)
        {
            left[i]  = dry * inL + wetGain * wl;
            right[i] = dry * inR + wetGain * wr;
        }
        else
        {
            left[i] = dry * inL + wetGain * 0.5f * (wl + wr);
        }
    }

    if (! wantHall && active <= 0.0f && wetPeak * wetGain < 1.0e-6f) // below -120 dB
        tailSilent = true;
}

juce::AudioProcessorEditor* KumoHallProcessor::createEditor()
{
    return new KumoHallEditor (*this);
}

void KumoHallProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::MemoryOutputStream (destData, true).writeBool (bypass->get());
}

void KumoHallProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (sizeInBytes >= 1)
        *bypass = juce::MemoryInputStream (data, (size_t) sizeInBytes, false).readBool();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KumoHallProcessor();
}
