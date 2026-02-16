#include "adaptive_engine/MicroModulation.h"
#include <cmath>

namespace ave {

MicroModulation::MicroModulation() = default;

void MicroModulation::prepare(double sampleRate, int /*blockSize*/)
{
    sampleRate_ = sampleRate;

    // Initialize early reflection taps (ms → samples)
    float tapTimesMs[] = { 3.7f, 7.1f, 11.3f, 17.9f };
    float tapGainsLin[] = { 0.15f, 0.10f, 0.07f, 0.04f };
    for (int i = 0; i < kNumTaps; ++i)
    {
        tapDelays_[static_cast<size_t>(i)] = static_cast<int>(tapTimesMs[i] * sampleRate_ / 1000.0);
        tapGains_[static_cast<size_t>(i)]  = tapGainsLin[i];
    }

    reset();
}

void MicroModulation::reset()
{
    for (auto& ch : delayBuffer_)
        ch.fill(0.0f);
    writePos_ = 0;
    lfoPhase_ = 0.0f;
}

void MicroModulation::setDepth(float depth) { depth_ = depth; }

void MicroModulation::process(juce::AudioBuffer<float>& buffer)
{
    if (depth_ < 1e-6f) return;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = std::min(buffer.getNumChannels(), 2);
    const float lfoInc = lfoRate_ / static_cast<float>(sampleRate_);

    for (int i = 0; i < numSamples; ++i)
    {
        float lfo = std::sin(2.0f * juce::MathConstants<float>::pi * lfoPhase_);
        lfoPhase_ += lfoInc;
        if (lfoPhase_ >= 1.0f) lfoPhase_ -= 1.0f;

        // Modulated delay time: 0.5–2.0 ms
        float delayMs = 1.25f + lfo * 0.75f;
        float delaySamples = delayMs * static_cast<float>(sampleRate_) / 1000.0f;
        int delayInt = static_cast<int>(delaySamples);
        float frac = delaySamples - static_cast<float>(delayInt);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto chIdx = static_cast<size_t>(ch);
            float dry = buffer.getSample(ch, i);

            delayBuffer_[chIdx][static_cast<size_t>(writePos_)] = dry;

            // Micro chorus (linear interpolation)
            int idx0 = (writePos_ - delayInt + kMaxDelaySamples) % kMaxDelaySamples;
            int idx1 = (idx0 - 1 + kMaxDelaySamples) % kMaxDelaySamples;
            float chorus = delayBuffer_[chIdx][static_cast<size_t>(idx0)] * (1.0f - frac)
                         + delayBuffer_[chIdx][static_cast<size_t>(idx1)] * frac;

            // Early reflections
            float er = 0.0f;
            for (int t = 0; t < kNumTaps; ++t)
            {
                int tapIdx = (writePos_ - tapDelays_[static_cast<size_t>(t)] + kMaxDelaySamples) % kMaxDelaySamples;
                er += delayBuffer_[chIdx][static_cast<size_t>(tapIdx)] * tapGains_[static_cast<size_t>(t)];
            }

            float wet = chorus * 0.7f + er * 0.3f;
            buffer.getWritePointer(ch)[i] = dry + (wet - dry) * depth_;
        }

        writePos_ = (writePos_ + 1) % kMaxDelaySamples;
    }
}

} // namespace ave
