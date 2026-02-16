#pragma once

#include "Common.h"

namespace ave {

/// Maps features + dramaturgy state + user intensity + emotional profile
/// → target DSP parameter vector.
class EmotionalStateEngine
{
public:
    EmotionalStateEngine();

    void setIntensity(float intensity);
    void setEmotionalProfile(const EmotionalProfile& profile);
    void setDramaturgyState(DramaturgyState state, float blend);
    void setAdaptiveEnabled(bool enabled);

    ParameterVector computeTarget(const FeatureVector& features) const;

private:
    float             intensity_       = 0.5f;
    EmotionalProfile  profile_;
    DramaturgyState   dramaturgyState_ = DramaturgyState::Sparse;
    float             dramaturgyBlend_ = 0.33f;
    bool              adaptiveEnabled_ = true;

    void applyEmotionalAdaptation(ParameterVector& params,
                                   const FeatureVector& features) const;
    void applyDramaturgyModulation(ParameterVector& params) const;
};

} // namespace ave
