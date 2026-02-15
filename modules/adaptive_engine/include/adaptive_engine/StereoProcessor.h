#pragma once

#include <juce_dsp/juce_dsp.h>
#include "Common.h"

namespace ase {

/// Stereo processing: low-band mono, width control, correlation guard.
class StereoProcessor
{
public:
    StereoProcessor();

    void prepare(double sampleRate, int blockSize);
    void reset();

    void setWidth(float width);           // 0.95 – 1.05 for mix bus
    void setMonoFrequency(float freq);
    void setCorrelationGuard(bool enabled);

    void process(juce::AudioBuffer<float>& buffer);

    float getCorrelation() const { return correlation_; }

private:
    double sampleRate_ = 44100.0;
    float  width_      = 1.0f;
    float  monoFreq_   = kMonoFreqCutoff;
    bool   corrGuard_  = true;

    float  correlation_ = 1.0f;

    using Filter = juce::dsp::IIR::Filter<float>;
    std::array<Filter, 2> monoLPF_;  // Crossover for mono-bass
};

} // namespace ase
