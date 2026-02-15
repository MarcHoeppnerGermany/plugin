#include "PluginProcessor.h"
#include "PluginEditor.h"

ASEMixBusProcessor::ASEMixBusProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts_(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

ASEMixBusProcessor::~ASEMixBusProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout
ASEMixBusProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("intensity", 1), "Intensity",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("style", 1), "Style",
        juce::StringArray{ "Clean", "Warm", "Punch", "Glue", "Air" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("adaptive", 1), "Adaptive", true));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("morphTime", 1), "Morph Time",
        juce::NormalisableRange<float>(0.5f, 5.0f, 0.1f), 1.5f));

    return { params.begin(), params.end() };
}

void ASEMixBusProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    inputStage_.prepare(sampleRate, samplesPerBlock);
    featureExtractor_.prepare(sampleRate, samplesPerBlock);
    sectionDetector_.prepare(sampleRate);
    morpher_.prepare(sampleRate);
    tiltEQ_.prepare(sampleRate, samplesPerBlock);
    glueComp_.prepare(sampleRate, samplesPerBlock);
    saturation_.prepare(sampleRate, samplesPerBlock);
    saturation_.setMaxTHD(ase::kMaxMixBusTHD);
    stereoProc_.prepare(sampleRate, samplesPerBlock);
    autoGain_.prepare(sampleRate, samplesPerBlock);
    analysisCounter_ = 0;
}

void ASEMixBusProcessor::releaseResources()
{
    inputStage_.reset();
    featureExtractor_.reset();
    sectionDetector_.reset();
    morpher_.reset();
    tiltEQ_.reset();
    glueComp_.reset();
    saturation_.reset();
    stereoProc_.reset();
    autoGain_.reset();
}

void ASEMixBusProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                       juce::MidiBuffer& /*midi*/)
{
    juce::ScopedNoDenormals noDenormals;

    // Read parameters
    float intensity = *apvts_.getRawParameterValue("intensity");
    int   styleIdx  = static_cast<int>(*apvts_.getRawParameterValue("style"));
    bool  adaptive  = *apvts_.getRawParameterValue("adaptive") > 0.5f;
    float morphTime = *apvts_.getRawParameterValue("morphTime");

    styleController_.setIntensity(intensity);
    styleController_.setAdaptiveEnabled(adaptive);
    morpher_.setMorphTime(morphTime);

    // Capture input level for auto gain
    autoGain_.captureInputLevel(buffer);

    // Input stage
    inputStage_.process(buffer);

    // Feature extraction
    featureExtractor_.process(buffer);
    const auto& features = featureExtractor_.getFeatures();

    // Section detection (every ~1.5 sec)
    analysisCounter_ += buffer.getNumSamples();
    int samplesPerCycle = static_cast<int>(getSampleRate() * 1.5);
    if (analysisCounter_ >= samplesPerCycle)
    {
        sectionDetector_.update(features);
        analysisCounter_ = 0;
    }
    styleController_.setSectionState(sectionDetector_.getState(),
                                      sectionDetector_.getBlendFactor());

    // Compute and morph target parameters
    auto target = styleController_.computeTarget(features);

    // Apply ML offsets if available
    if (mlInference_.isReady())
    {
        auto offsets = mlInference_.predict(features);
        target.tiltDb         += offsets.tiltDb;
        target.lowShelfGainDb += offsets.lowShelfGainDb;
        target.compThresholdDb += offsets.compThresholdDb;
        target.satDrive       += offsets.satDrive;
    }

    morpher_.setTarget(target);
    morpher_.advance(buffer.getNumSamples());
    const auto& params = morpher_.getCurrentParams();

    // DSP Chain: Tone → Compression → Saturation → Stereo
    tiltEQ_.setTilt(params.tiltDb);
    tiltEQ_.setLowShelf(params.lowShelfGainDb);
    tiltEQ_.setHighShelf(params.highShelfGainDb);
    tiltEQ_.process(buffer);

    glueComp_.setThreshold(params.compThresholdDb);
    glueComp_.setRatio(params.compRatio);
    glueComp_.setAttack(params.compAttackMs);
    glueComp_.setRelease(params.compReleaseMs);
    glueComp_.process(buffer);

    saturation_.setDrive(params.satDrive);
    saturation_.setModel(params.satModel);
    saturation_.setEvenOddBalance(params.satEvenOddBalance);
    saturation_.process(buffer);

    stereoProc_.setWidth(params.stereoWidth);
    stereoProc_.setMonoFrequency(params.monoFreq);
    stereoProc_.process(buffer);

    // Auto gain compensation
    autoGain_.process(buffer);

    // Output level metering
    float peak = 0.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        peak = std::max(peak, buffer.getMagnitude(ch, 0, buffer.getNumSamples()));
    outputLevelDb_ = juce::Decibels::gainToDecibels(peak, -100.0f);
}

juce::AudioProcessorEditor* ASEMixBusProcessor::createEditor()
{
    return new ASEMixBusEditor(*this);
}

void ASEMixBusProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts_.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void ASEMixBusProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts_.state.getType()))
        apvts_.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ASEMixBusProcessor();
}
