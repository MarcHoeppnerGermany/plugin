#include "adaptive_engine/TiltEQ.h"

namespace ave {

TiltEQ::TiltEQ() = default;

void TiltEQ::prepare(double sampleRate, int /*blockSize*/)
{
    sampleRate_ = sampleRate;
    updateCoefficients();
    for (auto& f : tiltLow_)  f.reset();
    for (auto& f : tiltHigh_) f.reset();
    for (auto& f : lowShelf_) f.reset();
    for (auto& f : highShelf_)f.reset();
}

void TiltEQ::reset()
{
    for (auto& f : tiltLow_)  f.reset();
    for (auto& f : tiltHigh_) f.reset();
    for (auto& f : lowShelf_) f.reset();
    for (auto& f : highShelf_)f.reset();
}

void TiltEQ::setTilt(float tiltDb)
{
    tiltDb_ = tiltDb;
    updateCoefficients();
}

void TiltEQ::setLowShelf(float gainDb)
{
    lowShelfDb_ = gainDb;
    updateCoefficients();
}

void TiltEQ::setHighShelf(float gainDb)
{
    highShelfDb_ = gainDb;
    updateCoefficients();
}

void TiltEQ::process(juce::AudioBuffer<float>& buffer)
{
    for (int ch = 0; ch < std::min(buffer.getNumChannels(), 2); ++ch)
    {
        float* data = buffer.getWritePointer(ch);
        int n = buffer.getNumSamples();
        auto chIdx = static_cast<size_t>(ch);

        for (int i = 0; i < n; ++i)
        {
            float s = data[i];
            s = tiltLow_[chIdx].processSample(s);
            s = tiltHigh_[chIdx].processSample(s);
            s = lowShelf_[chIdx].processSample(s);
            s = highShelf_[chIdx].processSample(s);
            data[i] = s;
        }
    }
}

void TiltEQ::updateCoefficients()
{
    // Tilt EQ: low shelf at ~700 Hz, high shelf at ~700 Hz (opposing gains)
    float tiltFreq = 700.0f;
    auto tiltLowCoefs  = Coefs::makeLowShelf(sampleRate_, tiltFreq, 0.5f,
        juce::Decibels::decibelsToGain(tiltDb_ * 0.5f));
    auto tiltHighCoefs = Coefs::makeHighShelf(sampleRate_, tiltFreq, 0.5f,
        juce::Decibels::decibelsToGain(-tiltDb_ * 0.5f));

    auto lowCoefs  = Coefs::makeLowShelf(sampleRate_, 200.0f, 0.7f,
        juce::Decibels::decibelsToGain(lowShelfDb_));
    auto highCoefs = Coefs::makeHighShelf(sampleRate_, 8000.0f, 0.7f,
        juce::Decibels::decibelsToGain(highShelfDb_));

    for (auto& f : tiltLow_)  *f.coefficients = *tiltLowCoefs;
    for (auto& f : tiltHigh_) *f.coefficients = *tiltHighCoefs;
    for (auto& f : lowShelf_) *f.coefficients = *lowCoefs;
    for (auto& f : highShelf_)*f.coefficients = *highCoefs;
}

} // namespace ave
