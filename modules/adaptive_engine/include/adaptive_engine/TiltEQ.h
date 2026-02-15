#pragma once

#include <juce_dsp/juce_dsp.h>
#include "Common.h"

namespace ase {

/// Tilt EQ + two broad shelves for tonal shaping.
class TiltEQ
{
public:
    TiltEQ();

    void prepare(double sampleRate, int blockSize);
    void reset();

    void setTilt(float tiltDb);
    void setLowShelf(float gainDb);
    void setHighShelf(float gainDb);

    void process(juce::AudioBuffer<float>& buffer);

private:
    double sampleRate_ = 44100.0;

    using Filter = juce::dsp::IIR::Filter<float>;
    using Coefs  = juce::dsp::IIR::Coefficients<float>;

    // Stereo filters (one per channel)
    std::array<Filter, 2> tiltLow_;
    std::array<Filter, 2> tiltHigh_;
    std::array<Filter, 2> lowShelf_;
    std::array<Filter, 2> highShelf_;

    float tiltDb_      = 0.0f;
    float lowShelfDb_  = 0.0f;
    float highShelfDb_ = 0.0f;

    void updateCoefficients();
};

} // namespace ase
