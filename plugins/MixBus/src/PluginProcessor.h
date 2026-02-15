#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "adaptive_engine/Common.h"
#include "adaptive_engine/InputStage.h"
#include "adaptive_engine/FeatureExtractor.h"
#include "adaptive_engine/SectionDetector.h"
#include "adaptive_engine/StyleController.h"
#include "adaptive_engine/ParameterMorpher.h"
#include "adaptive_engine/TiltEQ.h"
#include "adaptive_engine/GlueCompressor.h"
#include "adaptive_engine/SaturationProcessor.h"
#include "adaptive_engine/StereoProcessor.h"
#include "adaptive_engine/AutoGain.h"
#include "adaptive_engine/MLInference.h"

class ASEMixBusProcessor : public juce::AudioProcessor
{
public:
    ASEMixBusProcessor();
    ~ASEMixBusProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "ASE MixBus"; }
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

    // Exposed for editor
    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts_; }
    float getOutputLevelDb() const { return outputLevelDb_; }
    float getGainReductionDb() const { return glueComp_.getGainReductionDb(); }

private:
    juce::AudioProcessorValueTreeState apvts_;
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Engine modules
    ase::InputStage          inputStage_;
    ase::FeatureExtractor    featureExtractor_;
    ase::SectionDetector     sectionDetector_;
    ase::StyleController     styleController_;
    ase::ParameterMorpher    morpher_;
    ase::TiltEQ              tiltEQ_;
    ase::GlueCompressor      glueComp_;
    ase::SaturationProcessor saturation_;
    ase::StereoProcessor     stereoProc_;
    ase::AutoGain            autoGain_;
    ase::MLInference         mlInference_;

    float outputLevelDb_ = -100.0f;
    int   analysisCounter_ = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ASEMixBusProcessor)
};
