#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
 * Simple Compressor Audio Processor
 *
 * A basic dynamics compressor with threshold, ratio, attack, release,
 * and makeup gain controls.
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
    float getCurrentGainReduction() const { return currentGainReductionDb.load(); }

private:
    //==============================================================================
    // Parameter layout creation
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Compressor processing
    float computeGain(float inputLevel);
    void updateCompressorSettings();

    //==============================================================================
    juce::AudioProcessorValueTreeState apvts;

    // Compressor parameters (cached for real-time use)
    std::atomic<float> threshold { -20.0f };    // dB
    std::atomic<float> ratio { 4.0f };          // :1
    std::atomic<float> attackTime { 10.0f };    // ms
    std::atomic<float> releaseTime { 100.0f };  // ms
    std::atomic<float> makeupGain { 0.0f };     // dB
    std::atomic<float> kneeWidth { 6.0f };      // dB

    // Envelope follower state (per channel)
    std::vector<float> envelopeState;

    // Coefficients
    float attackCoeff { 0.0f };
    float releaseCoeff { 0.0f };
    double currentSampleRate { 44100.0 };

    // Metering
    std::atomic<float> currentGainReductionDb { 0.0f };

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SimpleCompressorAudioProcessor)
};
