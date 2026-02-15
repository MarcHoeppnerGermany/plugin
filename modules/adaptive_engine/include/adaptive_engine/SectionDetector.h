#pragma once

#include "Common.h"

namespace ase {

/// Macro section detection: Sparse / Neutral / Dense (Mix Bus only).
class SectionDetector
{
public:
    SectionDetector();

    void prepare(double sampleRate);
    void reset();

    /// Update with new feature snapshot. Call every analysis cycle (~1-2 s).
    void update(const FeatureVector& features);

    SectionState getState() const { return currentState_; }
    float        getConfidence() const { return confidence_; }

    /// Interpolated blend factor: 0 = Sparse, 0.5 = Neutral, 1 = Dense.
    float getBlendFactor() const { return blendFactor_; }

private:
    double sampleRate_ = 44100.0;

    SectionState currentState_ = SectionState::Neutral;
    float confidence_    = 0.0f;
    float blendFactor_   = 0.5f;

    // Previous feature values for delta computation
    float prevLoudness_         = 0.0f;
    float prevCentroid_         = 0.0f;
    float prevTransientDensity_ = 0.0f;
    float prevStereoWidth_      = 0.0f;

    // Hysteresis
    float hysteresisTimer_      = 0.0f;
    static constexpr float kMinHysteresisSeconds = 2.0f;
    static constexpr float kMorphTimeSeconds     = 2.0f;

    // EMA smoothing coefficient
    float emaAlpha_ = 0.1f;
};

} // namespace ase
