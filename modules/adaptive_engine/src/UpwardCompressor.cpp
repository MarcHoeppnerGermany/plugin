#include "adaptive_engine/UpwardCompressor.h"
#include <cmath>

namespace ave {

UpwardCompressor::UpwardCompressor() = default;

void UpwardCompressor::prepare(double sampleRate, int /*blockSize*/)
{
    sampleRate_ = sampleRate;
    attackCoeff_  = std::exp(-1.0f / (static_cast<float>(sampleRate_) * 0.010f));
    releaseCoeff_ = std::exp(-1.0f / (static_cast<float>(sampleRate_) * 0.100f));
    reset();
}

void UpwardCompressor::reset()
{
    envelope_    = 0.0f;
    gainBoostDb_ = 0.0f;
}

void UpwardCompressor::setAmount(float amount) { amount_ = amount; }

void UpwardCompressor::process(juce::AudioBuffer<float>& buffer)
{
    if (amount_ < 1e-6f) return;

    const int numSamples  = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    for (int i = 0; i < numSamples; ++i)
    {
        float inputLevel = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch)
            inputLevel = std::max(inputLevel, std::fabs(buffer.getSample(ch, i)));

        float coeff = (inputLevel > envelope_) ? attackCoeff_ : releaseCoeff_;
        envelope_ = envelope_ * coeff + inputLevel * (1.0f - coeff);

        float envDb = juce::Decibels::gainToDecibels(envelope_, -100.0f);

        float boostDb = 0.0f;
        if (envDb < kThresholdDb)
        {
            float belowDb = kThresholdDb - envDb;
            boostDb = belowDb * (1.0f - kRatio) * amount_;
            boostDb = std::min(boostDb, 12.0f);
        }

        float gain = juce::Decibels::decibelsToGain(boostDb);

        for (int ch = 0; ch < numChannels; ++ch)
            buffer.getWritePointer(ch)[i] *= gain;

        gainBoostDb_ = boostDb;
    }
}

} // namespace ave
