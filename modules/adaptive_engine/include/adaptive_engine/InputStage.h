#pragma once

#include <juce_dsp/juce_dsp.h>
#include "Common.h"

namespace ave {

/// Handles input trim, true-peak detection, and optional soft-clip safety.
class InputStage
{
public:
    InputStage();

    void prepare(double sampleRate, int blockSize);
    void reset();

    /// Process a stereo buffer in-place.
    void process(juce::AudioBuffer<float>& buffer);

    float getTruePeakDb() const;

private:
    double sampleRate_ = 44100.0;
    float truePeakDb_  = -100.0f;

    // Internal trim to maintain headroom target
    float trimGain_    = 1.0f;

    // Soft-clip waveshaper
    static float softClip(float x);
};

} // namespace ave
