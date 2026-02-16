#include "adaptive_engine/TransientShaper.h"
#include <cmath>

namespace ave {

TransientShaper::TransientShaper() = default;

void TransientShaper::prepare(double sampleRate, int /*blockSize*/)
{
    sampleRate_ = sampleRate;
    fastCoeff_ = std::exp(-1.0f / (static_cast<float>(sampleRate_) * 0.001f));
    slowCoeff_ = std::exp(-1.0f / (static_cast<float>(sampleRate_) * 0.020f));
    reset();
}

void TransientShaper::reset()
{
    fastEnv_ = 0.0f;
    slowEnv_ = 0.0f;
}

void TransientShaper::setAttack(float amount)  { attack_ = amount; }
void TransientShaper::setSustain(float amount)  { sustain_ = amount; }

void TransientShaper::process(juce::AudioBuffer<float>& buffer)
{
    if (std::fabs(attack_) < 1e-6f && std::fabs(sustain_) < 1e-6f) return;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    for (int i = 0; i < numSamples; ++i)
    {
        float inputLevel = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch)
            inputLevel = std::max(inputLevel, std::fabs(buffer.getSample(ch, i)));

        fastEnv_ = fastEnv_ * fastCoeff_ + inputLevel * (1.0f - fastCoeff_);
        slowEnv_ = slowEnv_ * slowCoeff_ + inputLevel * (1.0f - slowCoeff_);

        float transient = fastEnv_ - slowEnv_;
        float sustainSig = slowEnv_;

        float gain = 1.0f;
        if (transient > 0.0f)
            gain += attack_ * transient * 4.0f;
        gain += sustain_ * sustainSig * 2.0f;
        gain = std::max(0.1f, gain);

        for (int ch = 0; ch < numChannels; ++ch)
            buffer.getWritePointer(ch)[i] *= gain;
    }
}

} // namespace ave
