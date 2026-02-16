#include "adaptive_engine/InputStage.h"
#include <cmath>

namespace ave {

InputStage::InputStage() = default;

void InputStage::prepare(double sampleRate, int /*blockSize*/)
{
    sampleRate_ = sampleRate;
    reset();
}

void InputStage::reset()
{
    truePeakDb_ = -100.0f;
    trimGain_   = 1.0f;
}

void InputStage::process(juce::AudioBuffer<float>& buffer)
{
    const int numChannels = buffer.getNumChannels();
    const int numSamples  = buffer.getNumSamples();

    // Apply internal trim
    buffer.applyGain(trimGain_);

    // True peak detection + optional soft clip
    float peak = 0.0f;
    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* data = buffer.getWritePointer(ch);
        for (int i = 0; i < numSamples; ++i)
        {
            float absSample = std::fabs(data[i]);
            if (absSample > peak)
                peak = absSample;

            // Soft clip safety if above threshold
            float threshLin = juce::Decibels::decibelsToGain(kSoftClipThresholdDb);
            if (absSample > threshLin)
                data[i] = softClip(data[i]);
        }
    }

    truePeakDb_ = (peak > 0.0f)
        ? juce::Decibels::gainToDecibels(peak)
        : -100.0f;
}

float InputStage::getTruePeakDb() const
{
    return truePeakDb_;
}

float InputStage::softClip(float x)
{
    return std::tanh(x);
}

} // namespace ave
