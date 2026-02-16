#pragma once

#include <juce_dsp/juce_dsp.h>
#include "Common.h"

namespace ave {

/// Upward compression for VibeTrack — brings up quiet details.
class UpwardCompressor
{
public:
    UpwardCompressor();

    void prepare(double sampleRate, int blockSize);
    void reset();

    void setAmount(float amount);  // 0–1

    void process(juce::AudioBuffer<float>& buffer);

    float getGainBoostDb() const { return gainBoostDb_; }

private:
    double sampleRate_   = 44100.0;
    float  amount_       = 0.0f;
    float  envelope_     = 0.0f;
    float  gainBoostDb_  = 0.0f;
    float  attackCoeff_  = 0.0f;
    float  releaseCoeff_ = 0.0f;

    static constexpr float kThresholdDb = -30.0f;
    static constexpr float kRatio       = 0.5f;
};

} // namespace ave
