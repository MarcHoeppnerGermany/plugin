#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "adaptive_engine/Common.h"
#include "adaptive_engine/InputStage.h"
#include "adaptive_engine/FeatureExtractor.h"
#include "adaptive_engine/DramaturgyAnalyzer.h"
#include "adaptive_engine/EmotionalStateEngine.h"
#include "adaptive_engine/ParameterMorpher.h"
#include "adaptive_engine/TiltEQ.h"
#include "adaptive_engine/GlueCompressor.h"
#include "adaptive_engine/SaturationProcessor.h"
#include "adaptive_engine/StereoProcessor.h"
#include "adaptive_engine/AutoGain.h"
#include "adaptive_engine/MLInference.h"

class AVEVibeBusProcessor : public juce::AudioProcessor
{
public:
    AVEVibeBusProcessor();
    ~AVEVibeBusProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Vibe Bus"; }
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
    float getGainReductionDb() const { return glueComp_.getGainReductionDb(); }

private:
    juce::AudioProcessorValueTreeState apvts_;
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    ave::InputStage            inputStage_;
    ave::FeatureExtractor      featureExtractor_;
    ave::DramaturgyAnalyzer    dramaturgy_;
    ave::EmotionalStateEngine  emotionalEngine_;
    ave::ParameterMorpher      morpher_;
    ave::TiltEQ                tiltEQ_;
    ave::GlueCompressor        glueComp_;
    ave::SaturationProcessor   saturation_;
    ave::StereoProcessor       stereoProc_;
    ave::AutoGain              autoGain_;
    ave::MLInference           mlInference_;

    float outputLevelDb_ = -100.0f;
    int   analysisCounter_ = 0;

    static ave::EmotionalProfile getProfileForStyle(int styleIndex);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AVEVibeBusProcessor)
};
