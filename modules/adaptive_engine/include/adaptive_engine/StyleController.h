#pragma once

#include "Common.h"

namespace ase {

/// Maps features + section state + user intensity → target parameter vector.
class StyleController
{
public:
    StyleController();

    void setIntensity(float intensity);     // 0–1
    void setStyleProfile(const StyleProfile& profile);
    void setSectionState(SectionState state, float blend);
    void setAdaptiveEnabled(bool enabled);

    /// Compute target parameters from current features.
    ParameterVector computeTarget(const FeatureVector& features) const;

private:
    float        intensity_       = 0.5f;
    StyleProfile profile_;
    SectionState sectionState_    = SectionState::Neutral;
    float        sectionBlend_    = 0.5f;
    bool         adaptiveEnabled_ = true;

    void applyAdaptiveRules(ParameterVector& params,
                            const FeatureVector& features) const;
};

} // namespace ase
