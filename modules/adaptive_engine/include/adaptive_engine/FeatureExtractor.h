#pragma once

#include <juce_dsp/juce_dsp.h>
#include "Common.h"

namespace ase {

/// Realtime feature extraction: spectral, dynamics, stereo, harmonic.
class FeatureExtractor
{
public:
    FeatureExtractor();

    void prepare(double sampleRate, int blockSize);
    void reset();

    /// Analyse a stereo block and update internal feature vector.
    void process(const juce::AudioBuffer<float>& buffer);

    const FeatureVector& getFeatures() const { return features_; }

private:
    double sampleRate_ = 44100.0;
    int    blockSize_  = 512;

    FeatureVector features_;

    // FFT for spectral analysis
    static constexpr int kFFTOrder = 11;  // 2048 points
    juce::dsp::FFT fft_ { kFFTOrder };
    std::array<float, 1 << (kFFTOrder + 1)> fftData_ {};
    std::array<float, 1 << kFFTOrder>       window_ {};

    // RMS accumulators
    float rmsShortAcc_  = 0.0f;
    float rmsLongAcc_   = 0.0f;
    int   shortCount_   = 0;
    int   longCount_    = 0;
    int   shortWindow_  = 0;
    int   longWindow_   = 0;

    // Onset detection
    float prevEnergy_        = 0.0f;
    int   transientCount_    = 0;
    float transientTimer_    = 0.0f;

    void computeSpectralFeatures(const float* monoData, int numSamples);
    void computeDynamicsFeatures(const juce::AudioBuffer<float>& buffer);
    void computeStereoFeatures(const juce::AudioBuffer<float>& buffer);
    void computeHarmonicFeatures(const float* monoData, int numSamples);
};

} // namespace ase
