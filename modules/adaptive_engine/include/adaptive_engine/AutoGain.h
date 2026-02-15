#pragma once

#include <juce_dsp/juce_dsp.h>
#include "Common.h"

namespace ase {

/// Loudness-matched auto gain compensation.
class AutoGain
{
public:
    AutoGain();

    void prepare(double sampleRate, int blockSize);
    void reset();
    void setEnabled(bool enabled);

    /// Feed the dry signal RMS before processing.
    void captureInputLevel(const juce::AudioBuffer<float>& buffer);

    /// Apply gain compensation after processing.
    void process(juce::AudioBuffer<float>& buffer);

private:
    bool   enabled_     = true;
    double sampleRate_  = 44100.0;
    float  inputRms_    = 0.0f;
    float  gainSmooth_  = 1.0f;
    float  smoothCoeff_ = 0.0f;
};

} // namespace ase
