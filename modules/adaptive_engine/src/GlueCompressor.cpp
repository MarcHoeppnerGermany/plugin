#include "adaptive_engine/GlueCompressor.h"
#include <cmath>

namespace ave {

GlueCompressor::GlueCompressor() = default;

void GlueCompressor::prepare(double sampleRate, int /*blockSize*/)
{
    sampleRate_ = sampleRate;
    attackCoeff_  = std::exp(-1.0f / (static_cast<float>(sampleRate_) * attackMs_ / 1000.0f));
    releaseCoeff_ = std::exp(-1.0f / (static_cast<float>(sampleRate_) * releaseMs_ / 1000.0f));
    reset();
}

void GlueCompressor::reset()
{
    envelope_        = 0.0f;
    gainReductionDb_ = 0.0f;
}

void GlueCompressor::setThreshold(float db) { thresholdDb_ = db; }
void GlueCompressor::setRatio(float r)      { ratio_ = std::max(1.0f, r); }

void GlueCompressor::setAttack(float ms)
{
    attackMs_ = ms;
    attackCoeff_ = std::exp(-1.0f / (static_cast<float>(sampleRate_) * ms / 1000.0f));
}

void GlueCompressor::setRelease(float ms)
{
    releaseMs_ = ms;
    releaseCoeff_ = std::exp(-1.0f / (static_cast<float>(sampleRate_) * ms / 1000.0f));
}

void GlueCompressor::process(juce::AudioBuffer<float>& buffer)
{
    const int numSamples  = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    float maxGR = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        // RMS detection across channels
        float sumSq = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float s = buffer.getSample(ch, i);
            sumSq += s * s;
        }
        float inputLevel = std::sqrt(sumSq / std::max(1, numChannels));

        // Envelope follower
        float coeff = (inputLevel > envelope_) ? attackCoeff_ : releaseCoeff_;
        envelope_ = envelope_ * coeff + inputLevel * (1.0f - coeff);

        // Gain computation in dB
        float envDb = juce::Decibels::gainToDecibels(envelope_, -100.0f);
        float overDb = envDb - thresholdDb_;

        float grDb = 0.0f;
        if (overDb > 0.0f)
            grDb = overDb * (1.0f - 1.0f / ratio_);

        // Limit gain reduction for vibe bus safety
        grDb = std::min(grDb, kMaxVibeBusGR);

        float gain = juce::Decibels::decibelsToGain(-grDb);

        for (int ch = 0; ch < numChannels; ++ch)
            buffer.getWritePointer(ch)[i] *= gain;

        maxGR = std::max(maxGR, grDb);
    }

    gainReductionDb_ = maxGR;
}

} // namespace ave
