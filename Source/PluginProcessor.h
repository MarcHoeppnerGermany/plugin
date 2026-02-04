#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
 * Simple Compressor Audio Processor with Pre/Post EQ
 *
 * Signal chain: Pre-EQ -> Compressor 1 -> Compressor 2 -> Post-EQ
 * Each EQ has Low, Mid, and High bands.
 * Both compressors are vintage-style with threshold, ratio, attack, release,
 * makeup gain, and soft knee controls.
 */
class SimpleCompressorAudioProcessor : public juce::AudioProcessor,
                                        public juce::AudioProcessorValueTreeState::Listener
{
public:
    //==============================================================================
    SimpleCompressorAudioProcessor();
    ~SimpleCompressorAudioProcessor() override;

    //==============================================================================
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

#ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
#endif

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    //==============================================================================
    void parameterChanged(const juce::String& parameterID, float newValue) override;

    // Parameter tree state for UI binding
    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }

    // Get current gain reduction for metering (in dB, negative value)
    float getCurrentGainReduction1() const { return currentGainReductionDb1.load(); }
    float getCurrentGainReduction2() const { return currentGainReductionDb2.load(); }

private:
    //==============================================================================
    // Parameter layout creation
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Compressor processing
    float computeGain1(float inputLevel);
    float computeGain2(float inputLevel);
    void updateCompressorSettings();
    void updateEQFilters();

    //==============================================================================
    juce::AudioProcessorValueTreeState apvts;

    // Compressor 1 parameters (cached for real-time use)
    std::atomic<float> threshold1 { -20.0f };    // dB
    std::atomic<float> ratio1 { 4.0f };          // :1
    std::atomic<float> attackTime1 { 10.0f };    // ms
    std::atomic<float> releaseTime1 { 100.0f };  // ms
    std::atomic<float> makeupGain1 { 0.0f };     // dB
    std::atomic<float> kneeWidth1 { 6.0f };      // dB

    // Compressor 2 parameters (cached for real-time use)
    std::atomic<float> threshold2 { -20.0f };    // dB
    std::atomic<float> ratio2 { 4.0f };          // :1
    std::atomic<float> attackTime2 { 10.0f };    // ms
    std::atomic<float> releaseTime2 { 100.0f };  // ms
    std::atomic<float> makeupGain2 { 0.0f };     // dB
    std::atomic<float> kneeWidth2 { 6.0f };      // dB

    // Pre-EQ parameters
    std::atomic<float> preEqLowGain { 0.0f };    // dB
    std::atomic<float> preEqLowFreq { 100.0f };  // Hz
    std::atomic<float> preEqMidGain { 0.0f };    // dB
    std::atomic<float> preEqMidFreq { 1000.0f }; // Hz
    std::atomic<float> preEqMidQ { 1.0f };       // Q factor
    std::atomic<float> preEqHighGain { 0.0f };   // dB
    std::atomic<float> preEqHighFreq { 8000.0f };// Hz

    // Post-EQ parameters
    std::atomic<float> postEqLowGain { 0.0f };   // dB
    std::atomic<float> postEqLowFreq { 100.0f }; // Hz
    std::atomic<float> postEqMidGain { 0.0f };   // dB
    std::atomic<float> postEqMidFreq { 1000.0f };// Hz
    std::atomic<float> postEqMidQ { 1.0f };      // Q factor
    std::atomic<float> postEqHighGain { 0.0f };  // dB
    std::atomic<float> postEqHighFreq { 8000.0f };// Hz

    // Envelope follower state for compressors
    std::vector<float> envelopeState1;
    std::vector<float> envelopeState2;

    // Compressor coefficients
    float attackCoeff1 { 0.0f };
    float releaseCoeff1 { 0.0f };
    float attackCoeff2 { 0.0f };
    float releaseCoeff2 { 0.0f };
    double currentSampleRate { 44100.0 };
    int currentBlockSize { 512 };

    // Pre-EQ filters (per channel)
    using IIRFilter = juce::dsp::IIR::Filter<float>;
    using IIRCoefs = juce::dsp::IIR::Coefficients<float>;

    std::vector<IIRFilter> preEqLowFilters;
    std::vector<IIRFilter> preEqMidFilters;
    std::vector<IIRFilter> preEqHighFilters;

    // Post-EQ filters (per channel)
    std::vector<IIRFilter> postEqLowFilters;
    std::vector<IIRFilter> postEqMidFilters;
    std::vector<IIRFilter> postEqHighFilters;

    // Metering
    std::atomic<float> currentGainReductionDb1 { 0.0f };
    std::atomic<float> currentGainReductionDb2 { 0.0f };

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SimpleCompressorAudioProcessor)
};
