#include "adaptive_engine/EmotionalStateEngine.h"
#include <algorithm>
#include <cmath>

namespace ave {

EmotionalStateEngine::EmotionalStateEngine() = default;

void EmotionalStateEngine::setIntensity(float intensity)
{
    intensity_ = std::clamp(intensity, 0.0f, 1.0f);
}

void EmotionalStateEngine::setEmotionalProfile(const EmotionalProfile& profile)
{
    profile_ = profile;
}

void EmotionalStateEngine::setDramaturgyState(DramaturgyState state, float blend)
{
    dramaturgyState_ = state;
    dramaturgyBlend_ = blend;
}

void EmotionalStateEngine::setAdaptiveEnabled(bool enabled)
{
    adaptiveEnabled_ = enabled;
}

ParameterVector EmotionalStateEngine::computeTarget(const FeatureVector& features) const
{
    ParameterVector params;

    // Base parameters from emotional profile, scaled by intensity
    params.tiltDb         = profile_.targetTilt * intensity_;
    params.lowShelfGainDb = profile_.lowBumpAmount * intensity_;
    params.highShelfGainDb = -profile_.airRollOff * intensity_;

    // Clamp to safe bus limits
    params.tiltDb         = std::clamp(params.tiltDb, -kMaxVibeBusEqDb, kMaxVibeBusEqDb);
    params.lowShelfGainDb = std::clamp(params.lowShelfGainDb, -kMaxVibeBusEqDb, kMaxVibeBusEqDb);
    params.highShelfGainDb = std::clamp(params.highShelfGainDb, -kMaxVibeBusEqDb, kMaxVibeBusEqDb);

    params.compRatio     = 1.0f + (profile_.compRatio - 1.0f) * intensity_;
    params.compAttackMs  = profile_.compAttackMs;
    params.compReleaseMs = profile_.compReleaseMs;
    params.compThresholdDb = -12.0f - 6.0f * intensity_;

    params.satDrive          = intensity_ * 0.5f;
    params.satModel          = profile_.satModel;
    params.satEvenOddBalance = profile_.satEvenOddBalance;

    params.stereoWidth = 1.0f + profile_.stereoPolicy * intensity_ * kMaxVibeBusWidth;

    // Apply emotional adaptation if enabled
    if (adaptiveEnabled_)
    {
        applyEmotionalAdaptation(params, features);
        applyDramaturgyModulation(params);
    }

    return params;
}

void EmotionalStateEngine::applyEmotionalAdaptation(ParameterVector& params,
                                                      const FeatureVector& features) const
{
    // If already bright → reduce radiance (high boost)
    if (features.spectralCentroid > 4000.0f)
    {
        params.highShelfGainDb *= 0.5f;
        params.tiltDb = std::min(params.tiltDb, 0.0f);
    }

    // If crest factor low (already compressed) → reduce compression
    if (features.crestFactor < 3.0f)
    {
        params.compRatio = std::max(1.0f, params.compRatio * 0.7f);
        params.compThresholdDb += 3.0f;
    }

    // If stereo correlation low → protect mono compatibility
    if (features.stereoCorrelation < 0.3f)
    {
        params.stereoWidth = std::min(params.stereoWidth, 1.0f);
    }

    // If presence band is harsh → reduce harmonic density there
    if (features.energyPresence > 0.3f)
    {
        params.satDrive *= 0.6f;
    }

    // If low end is heavy → reduce low shelf boost
    if (features.energySub + features.energyLow > 0.4f)
    {
        params.lowShelfGainDb *= 0.5f;
    }
}

void EmotionalStateEngine::applyDramaturgyModulation(ParameterVector& params) const
{
    // Dramaturgy-driven emotional evolution
    switch (dramaturgyState_)
    {
        case DramaturgyState::Intimate:
            // Close, quiet: reduce width, soften top, less harmonics
            params.stereoWidth = std::min(params.stereoWidth, 1.0f);
            params.highShelfGainDb -= 0.5f * intensity_;
            params.satDrive *= 0.5f;
            params.compRatio = std::max(1.0f, params.compRatio * 0.7f);
            break;

        case DramaturgyState::Expanding:
            // Building energy: subtle enrichment
            params.satDrive *= (1.0f + 0.2f * intensity_);
            params.lowShelfGainDb += 0.3f * intensity_;
            break;

        case DramaturgyState::Dense:
            // Full, loud: harmonic glue, slight stereo opening
            params.compRatio += 0.3f * intensity_;
            params.satDrive *= (1.0f + 0.3f * intensity_);
            params.stereoWidth += 0.02f * intensity_;
            break;

        case DramaturgyState::Sparse:
            // Stripped back: gentle, restrained
            params.satDrive *= 0.7f;
            params.compThresholdDb += 2.0f;
            break;
    }

    // Smooth blend via dramaturgy factor
    float densityScale = dramaturgyBlend_;
    params.compRatio = params.compRatio + (0.3f * densityScale * intensity_);
    params.satDrive  = params.satDrive * (0.6f + 0.4f * densityScale);

    // Safety: re-clamp
    params.tiltDb = std::clamp(params.tiltDb, -kMaxVibeBusEqDb, kMaxVibeBusEqDb);
    params.lowShelfGainDb = std::clamp(params.lowShelfGainDb, -kMaxVibeBusEqDb, kMaxVibeBusEqDb);
    params.highShelfGainDb = std::clamp(params.highShelfGainDb, -kMaxVibeBusEqDb, kMaxVibeBusEqDb);
}

} // namespace ave
