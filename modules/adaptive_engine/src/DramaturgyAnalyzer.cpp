#include "adaptive_engine/DramaturgyAnalyzer.h"
#include <cmath>

namespace ave {

DramaturgyAnalyzer::DramaturgyAnalyzer() = default;

void DramaturgyAnalyzer::prepare(double sampleRate)
{
    sampleRate_ = sampleRate;
    reset();
}

void DramaturgyAnalyzer::reset()
{
    currentState_           = DramaturgyState::Sparse;
    confidence_             = 0.0f;
    blendFactor_            = 0.33f;
    prevLoudness_           = 0.0f;
    prevCentroid_           = 0.0f;
    prevTransientDensity_   = 0.0f;
    prevStereoWidth_        = 0.0f;
    hysteresisTimer_        = 0.0f;
    emotionalEnergy_        = 0.0f;
}

void DramaturgyAnalyzer::update(const FeatureVector& features)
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

    // Composite emotional energy (absolute level + density indicators)
    float rawEnergy = features.rmsLong * 2.0f
                    + features.transientDensity * 0.1f
                    + (1.0f / std::max(0.01f, features.midSideRatio)) * 0.3f;
    emotionalEnergy_ += emaAlpha_ * (rawEnergy - emotionalEnergy_);

    // Count rising/falling indicators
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

    // Determine candidate state
    DramaturgyState candidate = DramaturgyState::Sparse;
    float newConfidence = 0.0f;

    if (increasing >= 3)
    {
        // Energy rising strongly → either Expanding or Dense
        if (emotionalEnergy_ > 0.5f)
        {
            candidate = DramaturgyState::Dense;
            newConfidence = static_cast<float>(increasing) / 4.0f;
        }
        else
        {
            candidate = DramaturgyState::Expanding;
            newConfidence = static_cast<float>(increasing) / 4.0f * 0.8f;
        }
    }
    else if (decreasing >= 3)
    {
        // Energy falling → either Sparse or Intimate
        if (emotionalEnergy_ < 0.2f && features.rmsLong < 0.1f)
        {
            candidate = DramaturgyState::Intimate;
            newConfidence = static_cast<float>(decreasing) / 4.0f;
        }
        else
        {
            candidate = DramaturgyState::Sparse;
            newConfidence = static_cast<float>(decreasing) / 4.0f;
        }
    }
    else if (emotionalEnergy_ > 0.4f)
    {
        candidate = DramaturgyState::Dense;
        newConfidence = 0.5f;
    }
    else if (emotionalEnergy_ < 0.15f)
    {
        candidate = DramaturgyState::Intimate;
        newConfidence = 0.5f;
    }
    else
    {
        // Stable middle ground
        candidate = (increasing > decreasing)
            ? DramaturgyState::Expanding
            : DramaturgyState::Sparse;
        newConfidence = 0.4f;
    }

    // Hysteresis: only change state after minimum hold time
    if (candidate != currentState_)
    {
        hysteresisTimer_ += 1.5f;
        if (hysteresisTimer_ >= kMinHysteresisSeconds && newConfidence > 0.4f)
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

    // Smooth blend factor (0=Intimate, 0.33=Sparse, 0.66=Expanding, 1=Dense)
    float targetBlend = 0.33f;
    switch (currentState_)
    {
        case DramaturgyState::Intimate:  targetBlend = 0.0f;  break;
        case DramaturgyState::Sparse:    targetBlend = 0.33f; break;
        case DramaturgyState::Expanding: targetBlend = 0.66f; break;
        case DramaturgyState::Dense:     targetBlend = 1.0f;  break;
    }
    float morphRate = 1.0f / (kMorphTimeSeconds * 10.0f);
    blendFactor_ += morphRate * (targetBlend - blendFactor_);
}

} // namespace ave
