#pragma once

#include <juce_dsp/juce_dsp.h>
#include "Common.h"

namespace ave {

/// RMS-based glue compressor for subtle bus compression.
class GlueCompressor
{
public:
    GlueCompressor();

    void prepare(double sampleRate, int blockSize);
    void reset();

    void setThreshold(float thresholdDb);
    void setRatio(float ratio);
    void setAttack(float attackMs);
    void setRelease(float releaseMs);

    void process(juce::AudioBuffer<float>& buffer);

    float getGainReductionDb() const { return gainReductionDb_; }

private:
    double sampleRate_      = 44100.0;
    float  thresholdDb_     = -18.0f;
    float  ratio_           = 2.0f;
    float  attackMs_        = 30.0f;
    float  releaseMs_       = 200.0f;

    float  envelope_        = 0.0f;
    float  gainReductionDb_ = 0.0f;
    float  attackCoeff_     = 0.0f;
    float  releaseCoeff_    = 0.0f;
};

} // namespace ave
