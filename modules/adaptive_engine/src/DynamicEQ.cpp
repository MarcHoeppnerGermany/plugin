#include "adaptive_engine/DynamicEQ.h"

namespace ave {

DynamicEQ::DynamicEQ() = default;

void DynamicEQ::prepare(double sampleRate, int /*blockSize*/)
{
    sampleRate_ = sampleRate;
    updateCoefficients();
    for (auto& f : lowFilters_) f.reset();
    for (auto& f : midFilters_) f.reset();
    for (auto& f : highFilters_) f.reset();
}

void DynamicEQ::reset()
{
    for (auto& f : lowFilters_) f.reset();
    for (auto& f : midFilters_) f.reset();
    for (auto& f : highFilters_) f.reset();
    lowEnv_ = midEnv_ = highEnv_ = 0.0f;
}

void DynamicEQ::setLowGain(float db)  { lowGainDb_ = db; updateCoefficients(); }
void DynamicEQ::setMidGain(float db)  { midGainDb_ = db; updateCoefficients(); }
void DynamicEQ::setHighGain(float db) { highGainDb_ = db; updateCoefficients(); }

void DynamicEQ::process(juce::AudioBuffer<float>& buffer)
{
    for (int ch = 0; ch < std::min(buffer.getNumChannels(), 2); ++ch)
    {
        float* data = buffer.getWritePointer(ch);
        int n = buffer.getNumSamples();
        auto ci = static_cast<size_t>(ch);

        for (int i = 0; i < n; ++i)
        {
            float s = data[i];
            s = lowFilters_[ci].processSample(s);
            s = midFilters_[ci].processSample(s);
            s = highFilters_[ci].processSample(s);
            data[i] = s;
        }
    }
}

void DynamicEQ::updateCoefficients()
{
    auto lowCoefs = Coefs::makeLowShelf(sampleRate_, 200.0f, 0.7f,
        juce::Decibels::decibelsToGain(lowGainDb_));
    auto midCoefs = Coefs::makePeakFilter(sampleRate_, 1500.0f, 0.7f,
        juce::Decibels::decibelsToGain(midGainDb_));
    auto highCoefs = Coefs::makeHighShelf(sampleRate_, 6000.0f, 0.7f,
        juce::Decibels::decibelsToGain(highGainDb_));

    for (auto& f : lowFilters_)  *f.coefficients = *lowCoefs;
    for (auto& f : midFilters_)  *f.coefficients = *midCoefs;
    for (auto& f : highFilters_) *f.coefficients = *highCoefs;
}

} // namespace ave
