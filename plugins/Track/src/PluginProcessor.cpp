#include "PluginProcessor.h"
#include "PluginEditor.h"

ASETrackProcessor::ASETrackProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts_(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

ASETrackProcessor::~ASETrackProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout
ASETrackProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("intensity", 1), "Intensity",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("mix", 1), "Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 1.0f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("style", 1), "Style",
        juce::StringArray{ "Clean", "Tape", "Console", "Tube", "Aggressive" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("autoGain", 1), "Auto Gain", false));

    return { params.begin(), params.end() };
}

void ASETrackProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    inputStage_.prepare(sampleRate, samplesPerBlock);
    featureExtractor_.prepare(sampleRate, samplesPerBlock);
    morpher_.prepare(sampleRate);
    tiltEQ_.prepare(sampleRate, samplesPerBlock);
    saturation_.prepare(sampleRate, samplesPerBlock);
    saturation_.setMaxTHD(ase::kMaxTrackTHD);
    stereoProc_.prepare(sampleRate, samplesPerBlock);
    autoGain_.prepare(sampleRate, samplesPerBlock);

    dryBuffer_.setSize(2, samplesPerBlock);
}

void ASETrackProcessor::releaseResources()
{
    inputStage_.reset();
    featureExtractor_.reset();
    morpher_.reset();
    tiltEQ_.reset();
    saturation_.reset();
    stereoProc_.reset();
    autoGain_.reset();
}

void ASETrackProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                      juce::MidiBuffer& /*midi*/)
{
    juce::ScopedNoDenormals noDenormals;

    float intensity = *apvts_.getRawParameterValue("intensity");
    float mix       = *apvts_.getRawParameterValue("mix");
    int   styleIdx  = static_cast<int>(*apvts_.getRawParameterValue("style"));
    bool  autoGainOn = *apvts_.getRawParameterValue("autoGain") > 0.5f;

    styleController_.setIntensity(intensity);
    styleController_.setAdaptiveEnabled(true);
    autoGain_.setEnabled(autoGainOn);

    // Save dry signal for wet/dry mix
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        dryBuffer_.copyFrom(ch, 0, buffer, ch, 0, buffer.getNumSamples());

    // Capture input level
    if (autoGainOn)
        autoGain_.captureInputLevel(buffer);

    // Input stage
    inputStage_.process(buffer);

    // Feature extraction (no section detection for track version)
    featureExtractor_.process(buffer);
    const auto& features = featureExtractor_.getFeatures();

    // Compute target parameters
    auto target = styleController_.computeTarget(features);

    if (mlInference_.isReady())
    {
        auto offsets = mlInference_.predict(features);
        target.tiltDb         += offsets.tiltDb;
        target.satDrive       += offsets.satDrive;
    }

    morpher_.setTarget(target);
    morpher_.advance(buffer.getNumSamples());
    const auto& params = morpher_.getCurrentParams();

    // DSP Chain
    tiltEQ_.setTilt(params.tiltDb);
    tiltEQ_.setLowShelf(params.lowShelfGainDb);
    tiltEQ_.setHighShelf(params.highShelfGainDb);
    tiltEQ_.process(buffer);

    saturation_.setDrive(params.satDrive);
    saturation_.setModel(params.satModel);
    saturation_.process(buffer);

    stereoProc_.setWidth(params.stereoWidth);
    stereoProc_.process(buffer);

    // Auto gain
    if (autoGainOn)
        autoGain_.process(buffer);

    // Wet/Dry mix
    if (mix < 1.0f)
    {
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            float* wet = buffer.getWritePointer(ch);
            const float* dry = dryBuffer_.getReadPointer(ch);
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                wet[i] = dry[i] * (1.0f - mix) + wet[i] * mix;
        }
    }

    // Output metering
    float peak = 0.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        peak = std::max(peak, buffer.getMagnitude(ch, 0, buffer.getNumSamples()));
    outputLevelDb_ = juce::Decibels::gainToDecibels(peak, -100.0f);
}

juce::AudioProcessorEditor* ASETrackProcessor::createEditor()
{
    return new ASETrackEditor(*this);
}

void ASETrackProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts_.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void ASETrackProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts_.state.getType()))
        apvts_.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ASETrackProcessor();
}
