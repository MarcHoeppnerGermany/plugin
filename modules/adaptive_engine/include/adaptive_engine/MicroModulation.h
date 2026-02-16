#pragma once

#include <juce_dsp/juce_dsp.h>
#include "Common.h"

namespace ave {

/// Subtle micro chorus + early reflections for VibeTrack.
class MicroModulation
{
public:
    MicroModulation();

    void prepare(double sampleRate, int blockSize);
    void reset();

    void setDepth(float depth);   // 0–1

    void process(juce::AudioBuffer<float>& buffer);

private:
    double sampleRate_ = 44100.0;
    float  depth_      = 0.0f;

    static constexpr int kMaxDelaySamples = 2048;
    std::array<std::array<float, kMaxDelaySamples>, 2> delayBuffer_ {};
    int writePos_ = 0;

    float lfoPhase_    = 0.0f;
    float lfoRate_     = 0.7f;

    static constexpr int kNumTaps = 4;
    std::array<int, kNumTaps> tapDelays_ {};
    std::array<float, kNumTaps> tapGains_ {};
};

} // namespace ave
