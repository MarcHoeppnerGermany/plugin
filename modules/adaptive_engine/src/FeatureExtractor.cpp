#include "adaptive_engine/FeatureExtractor.h"
#include <cmath>
#include <numeric>

namespace ase {

FeatureExtractor::FeatureExtractor() = default;

void FeatureExtractor::prepare(double sampleRate, int blockSize)
{
    sampleRate_ = sampleRate;
    blockSize_  = blockSize;
    shortWindow_ = static_cast<int>(sampleRate * kShortWindowMs / 1000.0);
    longWindow_  = static_cast<int>(sampleRate * kLongWindowMs / 1000.0);

    // Build Hann window
    const int fftSize = 1 << kFFTOrder;
    for (int i = 0; i < fftSize; ++i)
        window_[static_cast<size_t>(i)] = 0.5f * (1.0f - std::cos(2.0f * juce::MathConstants<float>::pi * i / (fftSize - 1)));

    reset();
}

void FeatureExtractor::reset()
{
    features_ = {};
    fftData_.fill(0.0f);
    rmsShortAcc_ = 0.0f;
    rmsLongAcc_  = 0.0f;
    shortCount_  = 0;
    longCount_   = 0;
    prevEnergy_  = 0.0f;
    transientCount_ = 0;
    transientTimer_ = 0.0f;
}

void FeatureExtractor::process(const juce::AudioBuffer<float>& buffer)
{
    const int numSamples = buffer.getNumSamples();

    // Create mono sum for spectral analysis
    std::vector<float> mono(static_cast<size_t>(numSamples), 0.0f);
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        const float* chData = buffer.getReadPointer(ch);
        for (int i = 0; i < numSamples; ++i)
            mono[static_cast<size_t>(i)] += chData[i];
    }
    float chScale = 1.0f / std::max(1, buffer.getNumChannels());
    for (auto& s : mono)
        s *= chScale;

    computeSpectralFeatures(mono.data(), numSamples);
    computeDynamicsFeatures(buffer);
    computeStereoFeatures(buffer);
    computeHarmonicFeatures(mono.data(), numSamples);
}

void FeatureExtractor::computeSpectralFeatures(const float* monoData, int numSamples)
{
    const int fftSize = 1 << kFFTOrder;
    if (numSamples < fftSize) return;

    // Copy last fftSize samples with window
    fftData_.fill(0.0f);
    int offset = numSamples - fftSize;
    for (int i = 0; i < fftSize; ++i)
        fftData_[static_cast<size_t>(i)] = monoData[offset + i] * window_[static_cast<size_t>(i)];

    fft_.performFrequencyOnlyForwardTransform(fftData_.data());

    // Spectral centroid
    float weightedSum = 0.0f, magnitudeSum = 0.0f;
    float binFreq = static_cast<float>(sampleRate_) / fftSize;
    int halfSize = fftSize / 2;

    for (int i = 1; i < halfSize; ++i)
    {
        float mag  = fftData_[static_cast<size_t>(i)];
        float freq = i * binFreq;
        weightedSum += freq * mag;
        magnitudeSum += mag;
    }
    features_.spectralCentroid = (magnitudeSum > 0.0f) ? weightedSum / magnitudeSum : 0.0f;

    // Band energy ratios
    auto bandEnergy = [&](float lo, float hi) {
        int binLo = static_cast<int>(lo / binFreq);
        int binHi = std::min(static_cast<int>(hi / binFreq), halfSize - 1);
        float sum = 0.0f;
        for (int i = binLo; i <= binHi; ++i)
            sum += fftData_[static_cast<size_t>(i)] * fftData_[static_cast<size_t>(i)];
        return sum;
    };

    float totalEnergy = std::max(1e-12f, bandEnergy(20.0f, 20000.0f));
    features_.energySub      = bandEnergy(20.0f, 60.0f)    / totalEnergy;
    features_.energyLow      = bandEnergy(60.0f, 200.0f)   / totalEnergy;
    features_.energyLowMid   = bandEnergy(200.0f, 600.0f)  / totalEnergy;
    features_.energyPresence = bandEnergy(2000.0f, 5000.0f) / totalEnergy;
    features_.energyAir      = bandEnergy(10000.0f, 16000.0f) / totalEnergy;

    // Spectral tilt (simple: ratio of low vs high energy)
    float lowE  = bandEnergy(20.0f, 1000.0f);
    float highE = bandEnergy(1000.0f, 20000.0f);
    features_.spectralTilt = (highE > 1e-12f) ? lowE / highE : 0.0f;
}

void FeatureExtractor::computeDynamicsFeatures(const juce::AudioBuffer<float>& buffer)
{
    const int numSamples = buffer.getNumSamples();
    float sumSq = 0.0f;

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        const float* data = buffer.getReadPointer(ch);
        for (int i = 0; i < numSamples; ++i)
            sumSq += data[i] * data[i];
    }
    sumSq /= std::max(1, numSamples * buffer.getNumChannels());

    float rmsBlock = std::sqrt(sumSq);
    features_.rmsShort = rmsBlock;

    // Simple EMA for long RMS
    float alpha = 2.0f / (1.0f + static_cast<float>(longWindow_) / static_cast<float>(std::max(1, numSamples)));
    rmsLongAcc_ = rmsLongAcc_ + alpha * (rmsBlock - rmsLongAcc_);
    features_.rmsLong = rmsLongAcc_;

    // Crest factor
    float peak = 0.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        peak = std::max(peak, buffer.getMagnitude(ch, 0, numSamples));

    features_.crestFactor = (rmsBlock > 1e-10f) ? peak / rmsBlock : 0.0f;

    // Transient density (simple energy onset detection)
    float energy = sumSq;
    float delta  = energy - prevEnergy_;
    if (delta > prevEnergy_ * 2.0f && prevEnergy_ > 1e-10f)
        ++transientCount_;

    transientTimer_ += static_cast<float>(numSamples) / static_cast<float>(sampleRate_);
    if (transientTimer_ >= 1.0f)
    {
        features_.transientDensity = static_cast<float>(transientCount_) / transientTimer_;
        transientCount_ = 0;
        transientTimer_ = 0.0f;
    }
    prevEnergy_ = energy;
}

void FeatureExtractor::computeStereoFeatures(const juce::AudioBuffer<float>& buffer)
{
    if (buffer.getNumChannels() < 2) return;

    const float* L = buffer.getReadPointer(0);
    const float* R = buffer.getReadPointer(1);
    int n = buffer.getNumSamples();

    float sumLR = 0.0f, sumLL = 0.0f, sumRR = 0.0f;
    float sumMid = 0.0f, sumSide = 0.0f;

    for (int i = 0; i < n; ++i)
    {
        sumLR += L[i] * R[i];
        sumLL += L[i] * L[i];
        sumRR += R[i] * R[i];
        float mid  = (L[i] + R[i]) * 0.5f;
        float side = (L[i] - R[i]) * 0.5f;
        sumMid  += mid * mid;
        sumSide += side * side;
    }

    float denom = std::sqrt(sumLL * sumRR);
    features_.stereoCorrelation = (denom > 1e-10f) ? sumLR / denom : 1.0f;
    features_.midSideRatio = (sumSide > 1e-10f) ? sumMid / sumSide : 100.0f;
}

void FeatureExtractor::computeHarmonicFeatures(const float* monoData, int numSamples)
{
    if (numSamples < 256) return;

    // Simple autocorrelation-based harmonicity
    int maxLag = std::min(numSamples / 2, 1024);
    float r0 = 0.0f;
    for (int i = 0; i < maxLag; ++i)
        r0 += monoData[i] * monoData[i];

    float maxCorr = 0.0f;
    // Search from ~50 Hz to ~2000 Hz
    int minLag = static_cast<int>(sampleRate_ / 2000.0);
    int maxLagSearch = static_cast<int>(sampleRate_ / 50.0);
    maxLagSearch = std::min(maxLagSearch, maxLag);

    for (int lag = std::max(1, minLag); lag < maxLagSearch; ++lag)
    {
        float sum = 0.0f;
        for (int i = 0; i < maxLag - lag; ++i)
            sum += monoData[i] * monoData[i + lag];
        maxCorr = std::max(maxCorr, sum);
    }

    features_.harmonicityIndex = (r0 > 1e-10f) ? maxCorr / r0 : 0.0f;

    // High partial energy (proxy from spectral data)
    features_.highPartialEnergy = features_.energyPresence + features_.energyAir;
}

} // namespace ase
