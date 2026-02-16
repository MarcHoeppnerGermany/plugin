#pragma once

#include "Common.h"

namespace ave {

/// Macro dramaturgy detection: Intimate / Expanding / Dense / Sparse.
/// Follows the emotional arc of a song via continuous feature monitoring.
class DramaturgyAnalyzer
{
public:
    DramaturgyAnalyzer();

    void prepare(double sampleRate);
    void reset();

    /// Update with new feature snapshot. Call every analysis cycle (~1-2 s).
    void update(const FeatureVector& features);

    DramaturgyState getState() const { return currentState_; }
    float           getConfidence() const { return confidence_; }

    /// Interpolated blend factor mapping all 4 states to a continuous space:
    /// 0 = Intimate, 0.33 = Sparse, 0.66 = Expanding, 1.0 = Dense.
    float getBlendFactor() const { return blendFactor_; }

private:
    double sampleRate_ = 44100.0;

    DramaturgyState currentState_ = DramaturgyState::Sparse;
    float confidence_    = 0.0f;
    float blendFactor_   = 0.33f;

    float prevLoudness_         = 0.0f;
    float prevCentroid_         = 0.0f;
    float prevTransientDensity_ = 0.0f;
    float prevStereoWidth_      = 0.0f;

    float hysteresisTimer_      = 0.0f;
    static constexpr float kMinHysteresisSeconds = 3.0f;
    static constexpr float kMorphTimeSeconds     = 2.0f;

    float emaAlpha_ = 0.08f;
    float emotionalEnergy_ = 0.0f;
};

} // namespace ave
