#pragma once

#include <juce_dsp/juce_dsp.h>
#include "Common.h"

namespace ave {

/// Transient attack/sustain shaper for VibeTrack.
class TransientShaper
{
public:
    TransientShaper();

    void prepare(double sampleRate, int blockSize);
    void reset();

    void setAttack(float amount);   // -1 to +1
    void setSustain(float amount);  // -1 to +1

    void process(juce::AudioBuffer<float>& buffer);

private:
    double sampleRate_ = 44100.0;
    float  attack_     = 0.0f;
    float  sustain_    = 0.0f;

    float fastEnv_   = 0.0f;
    float slowEnv_   = 0.0f;
    float fastCoeff_ = 0.0f;
    float slowCoeff_ = 0.0f;
};

} // namespace ave
