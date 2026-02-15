#include "adaptive_engine/StyleController.h"
#include <algorithm>
#include <cmath>

namespace ase {

StyleController::StyleController() = default;

void StyleController::setIntensity(float intensity)
{
    intensity_ = std::clamp(intensity, 0.0f, 1.0f);
}

void StyleController::setStyleProfile(const StyleProfile& profile)
{
    profile_ = profile;
}

void StyleController::setSectionState(SectionState state, float blend)
{
    sectionState_ = state;
    sectionBlend_ = blend;
}

void StyleController::setAdaptiveEnabled(bool enabled)
{
    adaptiveEnabled_ = enabled;
}

ParameterVector StyleController::computeTarget(const FeatureVector& features) const
{
    ParameterVector params;

    // Base parameters from style profile, scaled by intensity
    params.tiltDb         = profile_.targetTilt * intensity_;
    params.lowShelfGainDb = profile_.lowBumpAmount * intensity_;
    params.highShelfGainDb = -profile_.airRollOff * intensity_;

    params.compRatio     = 1.0f + (profile_.compRatio - 1.0f) * intensity_;
    params.compAttackMs  = profile_.compAttack;
    params.compReleaseMs = profile_.compRelease;
    params.compThresholdDb = -12.0f - 6.0f * intensity_;

    params.satDrive          = intensity_ * 0.5f;
    params.satModel          = profile_.satModel;
    params.satEvenOddBalance = profile_.satEvenOddBalance;

    params.stereoWidth = 1.0f + profile_.stereoPolicy * intensity_ * 0.05f;

    // Apply adaptive rules if enabled
    if (adaptiveEnabled_)
        applyAdaptiveRules(params, features);

    return params;
}

void StyleController::applyAdaptiveRules(ParameterVector& params,
                                          const FeatureVector& features) const
{
    // If already bright → reduce high boost
    if (features.spectralCentroid > 4000.0f)
    {
        params.highShelfGainDb *= 0.5f;
        params.tiltDb = std::min(params.tiltDb, 0.0f);
    }

    // If crest factor low → reduce compression
    if (features.crestFactor < 3.0f)
    {
        params.compRatio = std::max(1.0f, params.compRatio * 0.7f);
        params.compThresholdDb += 3.0f;
    }

    // If stereo correlation low → disable widening
    if (features.stereoCorrelation < 0.3f)
    {
        params.stereoWidth = std::min(params.stereoWidth, 1.0f);
    }

    // If harsh band is prominent → reduce upper-mid saturation drive
    if (features.energyPresence > 0.3f)
    {
        params.satDrive *= 0.6f;
    }

    // Section-aware adjustments (Mix Bus)
    float densityScale = sectionBlend_; // 0=sparse, 1=dense
    params.compRatio = params.compRatio + (0.5f * densityScale * intensity_);
    params.satDrive  = params.satDrive * (0.7f + 0.3f * densityScale);
}

} // namespace ase
