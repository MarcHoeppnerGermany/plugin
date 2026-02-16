#include "adaptive_engine/SaturationProcessor.h"
#include <cmath>

namespace ave {

SaturationProcessor::SaturationProcessor() = default;

void SaturationProcessor::prepare(double sampleRate, int blockSize)
{
    sampleRate_ = sampleRate;
    oversampling_.initProcessing(static_cast<size_t>(blockSize));
    reset();
}

void SaturationProcessor::reset()
{
    oversampling_.reset();
}

void SaturationProcessor::setDrive(float drive)    { drive_ = drive; }
void SaturationProcessor::setModel(int model)      { model_ = model; }
void SaturationProcessor::setEvenOddBalance(float b){ evenOdd_ = b; }
void SaturationProcessor::setMaxTHD(float maxTHD)  { maxTHD_ = maxTHD; }

void SaturationProcessor::process(juce::AudioBuffer<float>& buffer)
{
    if (drive_ < 1e-6f) return;

    juce::dsp::AudioBlock<float> block(buffer);
    auto oversampledBlock = oversampling_.processSamplesUp(block);

    int numChannels = static_cast<int>(oversampledBlock.getNumChannels());
    int numSamples  = static_cast<int>(oversampledBlock.getNumSamples());

    for (int ch = 0; ch < numChannels; ++ch)
    {
        float* data = oversampledBlock.getChannelPointer(static_cast<size_t>(ch));
        for (int i = 0; i < numSamples; ++i)
        {
            switch (model_)
            {
                case 0:  data[i] = waveshapeTanh(data[i], drive_);    break;
                case 1:  data[i] = waveshapeTape(data[i], drive_);    break;
                case 2:  data[i] = waveshapeConsole(data[i], drive_); break;
                case 3:  data[i] = waveshapeTube(data[i], drive_);    break;
                default: data[i] = waveshapeTanh(data[i], drive_);    break;
            }
        }
    }

    oversampling_.processSamplesDown(block);
}

float SaturationProcessor::waveshapeTanh(float x, float drive)
{
    return std::tanh(x * (1.0f + drive * 4.0f));
}

float SaturationProcessor::waveshapeTape(float x, float drive)
{
    float d = 1.0f + drive * 3.0f;
    float shaped = x * d;
    return shaped / (1.0f + std::fabs(shaped));  // Soft saturation
}

float SaturationProcessor::waveshapeConsole(float x, float drive)
{
    float d = 1.0f + drive * 3.0f;
    float shaped = x * d;
    // Asymmetric: even harmonics
    return std::tanh(shaped) + 0.1f * drive * shaped * shaped;
}

float SaturationProcessor::waveshapeTube(float x, float drive)
{
    float d = 1.0f + drive * 5.0f;
    float shaped = x * d;
    // Asymmetric tube-like
    if (shaped >= 0.0f)
        return 1.0f - std::exp(-shaped);
    else
        return -1.0f + std::exp(shaped);
}

float SaturationProcessor::measureTHD(double sampleRate)
{
    // Generate 1 kHz test tone, process, measure harmonics
    const int N = static_cast<int>(sampleRate);
    juce::AudioBuffer<float> testBuffer(2, N);

    float freq = 1000.0f;
    for (int i = 0; i < N; ++i)
    {
        float sample = std::sin(2.0f * juce::MathConstants<float>::pi * freq * i / static_cast<float>(sampleRate));
        testBuffer.setSample(0, i, sample);
        testBuffer.setSample(1, i, sample);
    }

    prepare(sampleRate, N);
    process(testBuffer);

    // FFT-based THD measurement
    const int fftOrder = 14; // 16384
    const int fftSize = 1 << fftOrder;
    juce::dsp::FFT fft(fftOrder);
    std::vector<float> fftData(static_cast<size_t>(fftSize * 2), 0.0f);

    int offset = N - fftSize;
    if (offset < 0) return -1.0f;
    for (int i = 0; i < fftSize; ++i)
        fftData[static_cast<size_t>(i)] = testBuffer.getSample(0, offset + i);

    fft.performFrequencyOnlyForwardTransform(fftData.data());

    int fundBin = static_cast<int>(freq / (sampleRate / fftSize));
    float fundamental = fftData[static_cast<size_t>(fundBin)];

    float harmonicSumSq = 0.0f;
    for (int h = 2; h <= 10; ++h)
    {
        int bin = fundBin * h;
        if (bin >= fftSize / 2) break;
        float mag = fftData[static_cast<size_t>(bin)];
        harmonicSumSq += mag * mag;
    }

    return (fundamental > 1e-10f) ? std::sqrt(harmonicSumSq) / fundamental : 0.0f;
}

} // namespace ave
