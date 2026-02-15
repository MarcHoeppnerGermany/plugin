#include "adaptive_engine/AutoGain.h"
#include <cmath>

namespace ase {

AutoGain::AutoGain() = default;

void AutoGain::prepare(double sampleRate, int /*blockSize*/)
{
    sampleRate_ = sampleRate;
    // ~1.5 second smoothing
    smoothCoeff_ = 1.0f - std::exp(-1.0f / (static_cast<float>(sampleRate_) * 1.5f));
    reset();
}

void AutoGain::reset()
{
    inputRms_   = 0.0f;
    gainSmooth_ = 1.0f;
}

void AutoGain::setEnabled(bool enabled)
{
    enabled_ = enabled;
}

void AutoGain::captureInputLevel(const juce::AudioBuffer<float>& buffer)
{
    if (!enabled_) return;

    float sumSq = 0.0f;
    int total = buffer.getNumSamples() * buffer.getNumChannels();
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        const float* data = buffer.getReadPointer(ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            sumSq += data[i] * data[i];
    }
    inputRms_ = std::sqrt(sumSq / std::max(1, total));
}

void AutoGain::process(juce::AudioBuffer<float>& buffer)
{
    if (!enabled_ || inputRms_ < 1e-10f) return;

    // Measure output RMS
    float sumSq = 0.0f;
    int total = buffer.getNumSamples() * buffer.getNumChannels();
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        const float* data = buffer.getReadPointer(ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            sumSq += data[i] * data[i];
    }
    float outputRms = std::sqrt(sumSq / std::max(1, total));

    // Target gain to match input level
    float targetGain = (outputRms > 1e-10f) ? inputRms_ / outputRms : 1.0f;

    // Smooth gain changes
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        gainSmooth_ += (targetGain - gainSmooth_) * smoothCoeff_;
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            buffer.getWritePointer(ch)[i] *= gainSmooth_;
    }
}

} // namespace ase
