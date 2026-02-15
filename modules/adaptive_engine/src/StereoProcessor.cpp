#include "adaptive_engine/StereoProcessor.h"
#include <cmath>

namespace ase {

StereoProcessor::StereoProcessor() = default;

void StereoProcessor::prepare(double sampleRate, int /*blockSize*/)
{
    sampleRate_ = sampleRate;

    auto coefs = juce::dsp::IIR::Coefficients<float>::makeLowPass(sampleRate_, monoFreq_);
    for (auto& f : monoLPF_)
    {
        f.reset();
        *f.coefficients = *coefs;
    }
}

void StereoProcessor::reset()
{
    for (auto& f : monoLPF_) f.reset();
    correlation_ = 1.0f;
}

void StereoProcessor::setWidth(float width)          { width_ = width; }
void StereoProcessor::setMonoFrequency(float freq)
{
    monoFreq_ = freq;
    auto coefs = juce::dsp::IIR::Coefficients<float>::makeLowPass(sampleRate_, freq);
    for (auto& f : monoLPF_)
        *f.coefficients = *coefs;
}
void StereoProcessor::setCorrelationGuard(bool e)    { corrGuard_ = e; }

void StereoProcessor::process(juce::AudioBuffer<float>& buffer)
{
    if (buffer.getNumChannels() < 2) return;

    float* L = buffer.getWritePointer(0);
    float* R = buffer.getWritePointer(1);
    int n = buffer.getNumSamples();

    // Measure correlation
    float sumLR = 0.0f, sumLL = 0.0f, sumRR = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        sumLR += L[i] * R[i];
        sumLL += L[i] * L[i];
        sumRR += R[i] * R[i];
    }
    float denom = std::sqrt(sumLL * sumRR);
    correlation_ = (denom > 1e-10f) ? sumLR / denom : 1.0f;

    // Correlation guard: clamp width if correlation is too low
    float effectiveWidth = width_;
    if (corrGuard_ && correlation_ < 0.2f)
        effectiveWidth = std::min(effectiveWidth, 1.0f);

    for (int i = 0; i < n; ++i)
    {
        float mid  = (L[i] + R[i]) * 0.5f;
        float side = (L[i] - R[i]) * 0.5f;

        // Apply width
        side *= effectiveWidth;

        // Low-band mono: filter the side signal and subtract low content
        float sideLow = monoLPF_[0].processSample(side);
        side -= sideLow;

        L[i] = mid + side;
        R[i] = mid - side;
    }
}

} // namespace ase
