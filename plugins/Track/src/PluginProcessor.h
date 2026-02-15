#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "adaptive_engine/Common.h"
#include "adaptive_engine/InputStage.h"
#include "adaptive_engine/FeatureExtractor.h"
#include "adaptive_engine/StyleController.h"
#include "adaptive_engine/ParameterMorpher.h"
#include "adaptive_engine/TiltEQ.h"
#include "adaptive_engine/SaturationProcessor.h"
#include "adaptive_engine/StereoProcessor.h"
#include "adaptive_engine/AutoGain.h"
#include "adaptive_engine/MLInference.h"

class ASETrackProcessor : public juce::AudioProcessor
{
public:
    ASETrackProcessor();
    ~ASETrackProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "ASE Track"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts_; }
    float getOutputLevelDb() const { return outputLevelDb_; }

private:
    juce::AudioProcessorValueTreeState apvts_;
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Engine modules (no SectionDetector — track version)
    ase::InputStage          inputStage_;
    ase::FeatureExtractor    featureExtractor_;
    ase::StyleController     styleController_;
    ase::ParameterMorpher    morpher_;
    ase::TiltEQ              tiltEQ_;
    ase::SaturationProcessor saturation_;
    ase::StereoProcessor     stereoProc_;
    ase::AutoGain            autoGain_;
    ase::MLInference         mlInference_;

    // Dry buffer for wet/dry mix
    juce::AudioBuffer<float> dryBuffer_;

    float outputLevelDb_ = -100.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ASETrackProcessor)
};
