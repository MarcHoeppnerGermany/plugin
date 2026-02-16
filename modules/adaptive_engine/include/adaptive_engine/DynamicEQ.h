#pragma once

#include <juce_dsp/juce_dsp.h>
#include "Common.h"

namespace ave {

/// 3-band dynamic EQ for VibeTrack.
class DynamicEQ
{
public:
    DynamicEQ();

    void prepare(double sampleRate, int blockSize);
    void reset();

    void setLowGain(float gainDb);
    void setMidGain(float gainDb);
    void setHighGain(float gainDb);

    void process(juce::AudioBuffer<float>& buffer);

private:
    double sampleRate_ = 44100.0;

    using Filter = juce::dsp::IIR::Filter<float>;
    using Coefs  = juce::dsp::IIR::Coefficients<float>;

    std::array<Filter, 2> lowFilters_;
    std::array<Filter, 2> midFilters_;
    std::array<Filter, 2> highFilters_;

    float lowGainDb_  = 0.0f;
    float midGainDb_  = 0.0f;
    float highGainDb_ = 0.0f;

    float lowEnv_  = 0.0f;
    float midEnv_  = 0.0f;
    float highEnv_ = 0.0f;

    void updateCoefficients();
};

} // namespace ave
