#pragma once

#include "Common.h"

namespace ave {

/// Smoothly interpolates all DSP parameters. No jumps allowed.
class ParameterMorpher
{
public:
    ParameterMorpher();

    void prepare(double sampleRate);
    void reset();

    void setMorphTime(float seconds);
    void setTarget(const ParameterVector& target);

    /// Advance one sample and return current smoothed parameters.
    const ParameterVector& getCurrentParams() const { return current_; }

    /// Call once per block to advance smoothing.
    void advance(int numSamples);

private:
    double sampleRate_   = 44100.0;
    float  morphTime_    = 1.5f;

    ParameterVector current_;
    ParameterVector target_;

    void smoothParam(float& current, float target, MorphSpeed speed, int numSamples);
};

} // namespace ave
