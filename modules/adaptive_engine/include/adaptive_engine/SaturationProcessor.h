#pragma once

#include <juce_dsp/juce_dsp.h>
#include "Common.h"

namespace ave {

/// Oversampled saturation with multiple models.
class SaturationProcessor
{
public:
    SaturationProcessor();

    void prepare(double sampleRate, int blockSize);
    void reset();

    void setDrive(float drive);
    void setModel(int model);             // 0=tanh, 1=tape, 2=console, 3=tube
    void setEvenOddBalance(float balance);
    void setMaxTHD(float maxTHD);

    void process(juce::AudioBuffer<float>& buffer);

    /// Developer tool: measure THD at 1 kHz.
    float measureTHD(double sampleRate);

private:
    double sampleRate_ = 44100.0;
    float  drive_      = 0.0f;
    int    model_      = 0;
    float  evenOdd_    = 0.5f;
    float  maxTHD_     = kMaxVibeBusTHD;

    // 4x oversampling
    juce::dsp::Oversampling<float> oversampling_ { 2, 2,
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR };

    static float waveshapeTanh(float x, float drive);
    static float waveshapeTape(float x, float drive);
    static float waveshapeConsole(float x, float drive);
    static float waveshapeTube(float x, float drive);
};

} // namespace ave
