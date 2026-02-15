#include "adaptive_engine/SectionDetector.h"
#include <cmath>

namespace ase {

SectionDetector::SectionDetector() = default;

void SectionDetector::prepare(double sampleRate)
{
    sampleRate_ = sampleRate;
    reset();
}

void SectionDetector::reset()
{
    currentState_           = SectionState::Neutral;
    confidence_             = 0.0f;
    blendFactor_            = 0.5f;
    prevLoudness_           = 0.0f;
    prevCentroid_           = 0.0f;
    prevTransientDensity_   = 0.0f;
    prevStereoWidth_        = 0.0f;
    hysteresisTimer_        = 0.0f;
}

void SectionDetector::update(const FeatureVector& features)
{
    // Compute deltas
    float dLoud     = features.rmsLong - prevLoudness_;
    float dCentroid = features.spectralCentroid - prevCentroid_;
    float dTransient = features.transientDensity - prevTransientDensity_;
    float dWidth    = (1.0f / std::max(0.01f, features.midSideRatio)) - prevStereoWidth_;

    prevLoudness_         = features.rmsLong;
    prevCentroid_         = features.spectralCentroid;
    prevTransientDensity_ = features.transientDensity;
    prevStereoWidth_      = 1.0f / std::max(0.01f, features.midSideRatio);

    // Score: positive = getting denser, negative = getting sparser
    int increasing = 0;
    int decreasing = 0;
    auto check = [&](float delta) {
        if (delta > 0.01f) ++increasing;
        if (delta < -0.01f) ++decreasing;
    };
    check(dLoud);
    check(dCentroid);
    check(dTransient);
    check(dWidth);

    SectionState candidate = SectionState::Neutral;
    float newConfidence = 0.0f;

    if (increasing >= 3)
    {
        candidate = SectionState::Dense;
        newConfidence = static_cast<float>(increasing) / 4.0f;
    }
    else if (decreasing >= 3)
    {
        candidate = SectionState::Sparse;
        newConfidence = static_cast<float>(decreasing) / 4.0f;
    }
    else
    {
        candidate = SectionState::Neutral;
        newConfidence = 0.5f;
    }

    // Hysteresis: only change state after minimum hold time
    if (candidate != currentState_)
    {
        hysteresisTimer_ += 1.5f; // ~1.5 sec per update cycle
        if (hysteresisTimer_ >= kMinHysteresisSeconds && newConfidence > 0.5f)
        {
            currentState_    = candidate;
            confidence_      = newConfidence;
            hysteresisTimer_ = 0.0f;
        }
    }
    else
    {
        hysteresisTimer_ = 0.0f;
        confidence_ = confidence_ + emaAlpha_ * (newConfidence - confidence_);
    }

    // Smooth blend factor
    float targetBlend = 0.5f;
    switch (currentState_)
    {
        case SectionState::Sparse:  targetBlend = 0.0f; break;
        case SectionState::Neutral: targetBlend = 0.5f; break;
        case SectionState::Dense:   targetBlend = 1.0f; break;
    }
    float morphAlpha = 1.0f / (kMorphTimeSeconds * 10.0f); // approx 10 updates/sec
    blendFactor_ += morphAlpha * (targetBlend - blendFactor_);
}

} // namespace ase
