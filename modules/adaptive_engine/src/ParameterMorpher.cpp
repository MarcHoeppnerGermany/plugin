#include "adaptive_engine/ParameterMorpher.h"
#include <cmath>

namespace ave {

ParameterMorpher::ParameterMorpher() = default;

void ParameterMorpher::prepare(double sampleRate)
{
    sampleRate_ = sampleRate;
    reset();
}

void ParameterMorpher::reset()
{
    current_ = {};
    target_  = {};
}

void ParameterMorpher::setMorphTime(float seconds)
{
    morphTime_ = std::max(0.01f, seconds);
}

void ParameterMorpher::setTarget(const ParameterVector& target)
{
    target_ = target;
}

void ParameterMorpher::advance(int numSamples)
{
    smoothParam(current_.tiltDb,         target_.tiltDb,         MorphSpeed::Medium, numSamples);
    smoothParam(current_.lowShelfGainDb, target_.lowShelfGainDb, MorphSpeed::Medium, numSamples);
    smoothParam(current_.highShelfGainDb,target_.highShelfGainDb,MorphSpeed::Medium, numSamples);

    smoothParam(current_.compThresholdDb, target_.compThresholdDb, MorphSpeed::Fast, numSamples);
    smoothParam(current_.compRatio,       target_.compRatio,       MorphSpeed::Fast, numSamples);
    smoothParam(current_.compAttackMs,    target_.compAttackMs,    MorphSpeed::Fast, numSamples);
    smoothParam(current_.compReleaseMs,   target_.compReleaseMs,   MorphSpeed::Fast, numSamples);

    smoothParam(current_.satDrive,          target_.satDrive,          MorphSpeed::Medium, numSamples);
    smoothParam(current_.satEvenOddBalance, target_.satEvenOddBalance, MorphSpeed::Medium, numSamples);

    smoothParam(current_.stereoWidth, target_.stereoWidth, MorphSpeed::Slow, numSamples);
    smoothParam(current_.monoFreq,    target_.monoFreq,    MorphSpeed::Slow, numSamples);

    smoothParam(current_.transientAttack,  target_.transientAttack,  MorphSpeed::Medium, numSamples);
    smoothParam(current_.transientSustain, target_.transientSustain, MorphSpeed::Medium, numSamples);
    smoothParam(current_.upwardCompAmount, target_.upwardCompAmount, MorphSpeed::Medium, numSamples);
    smoothParam(current_.microModDepth,    target_.microModDepth,    MorphSpeed::Slow,   numSamples);
    smoothParam(current_.mixBlend,         target_.mixBlend,         MorphSpeed::Medium, numSamples);

    smoothParam(current_.dynEqLowGainDb,  target_.dynEqLowGainDb,  MorphSpeed::Medium, numSamples);
    smoothParam(current_.dynEqMidGainDb,  target_.dynEqMidGainDb,  MorphSpeed::Medium, numSamples);
    smoothParam(current_.dynEqHighGainDb, target_.dynEqHighGainDb, MorphSpeed::Medium, numSamples);

    current_.satModel = target_.satModel;
}

void ParameterMorpher::smoothParam(float& current, float target, MorphSpeed speed, int numSamples)
{
    float alpha = morphAlpha(speed, morphTime_, static_cast<float>(sampleRate_));
    for (int i = 0; i < numSamples; ++i)
        current += (target - current) * alpha;
}

} // namespace ave
