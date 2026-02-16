#include "PluginProcessor.h"
#include "PluginEditor.h"

AVEVibeBusProcessor::AVEVibeBusProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts_(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

AVEVibeBusProcessor::~AVEVibeBusProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout
AVEVibeBusProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("intensity", 1), "Intensity",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("style", 1), "Vibe",
        juce::StringArray{ "Intimate", "Warm Glow", "Epic Drive", "Analog Soul", "Radiant Air" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("adaptive", 1), "Adaptive", true));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("morphSpeed", 1), "Morph Speed",
        juce::StringArray{ "Slow", "Normal", "Fast" }, 1));

    return { params.begin(), params.end() };
}

ave::EmotionalProfile AVEVibeBusProcessor::getProfileForStyle(int styleIndex)
{
    ave::EmotionalProfile profile;
    switch (styleIndex)
    {
        case 0: // Intimate
            profile.intimateEpic = -0.8f; profile.rawPolished = -0.2f;
            profile.darkRadiant = -0.4f; profile.analogModern = -0.6f;
            profile.fragileMassive = -0.7f; break;
        case 1: // Warm Glow
            profile.intimateEpic = 0.1f; profile.rawPolished = 0.3f;
            profile.darkRadiant = -0.3f; profile.analogModern = -0.5f;
            profile.fragileMassive = 0.2f; break;
        case 2: // Epic Drive
            profile.intimateEpic = 0.8f; profile.rawPolished = -0.4f;
            profile.darkRadiant = 0.3f; profile.analogModern = -0.2f;
            profile.fragileMassive = 0.7f; break;
        case 3: // Analog Soul
            profile.intimateEpic = 0.0f; profile.rawPolished = -0.6f;
            profile.darkRadiant = -0.2f; profile.analogModern = -0.8f;
            profile.fragileMassive = 0.3f; break;
        case 4: // Radiant Air
            profile.intimateEpic = 0.4f; profile.rawPolished = 0.6f;
            profile.darkRadiant = 0.7f; profile.analogModern = 0.5f;
            profile.fragileMassive = -0.1f; break;
    }
    profile.updateMappings();
    return profile;
}

void AVEVibeBusProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    inputStage_.prepare(sampleRate, samplesPerBlock);
    featureExtractor_.prepare(sampleRate, samplesPerBlock);
    dramaturgy_.prepare(sampleRate);
    morpher_.prepare(sampleRate);
    tiltEQ_.prepare(sampleRate, samplesPerBlock);
    glueComp_.prepare(sampleRate, samplesPerBlock);
    saturation_.prepare(sampleRate, samplesPerBlock);
    saturation_.setMaxTHD(ave::kMaxVibeBusTHD);
    stereoProc_.prepare(sampleRate, samplesPerBlock);
    autoGain_.prepare(sampleRate, samplesPerBlock);
    analysisCounter_ = 0;
}

void AVEVibeBusProcessor::releaseResources()
{
    inputStage_.reset(); featureExtractor_.reset(); dramaturgy_.reset();
    morpher_.reset(); tiltEQ_.reset(); glueComp_.reset();
    saturation_.reset(); stereoProc_.reset(); autoGain_.reset();
}

void AVEVibeBusProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    float intensity = *apvts_.getRawParameterValue("intensity");
    int   styleIdx  = static_cast<int>(*apvts_.getRawParameterValue("style"));
    bool  adaptive  = *apvts_.getRawParameterValue("adaptive") > 0.5f;
    int   morphIdx  = static_cast<int>(*apvts_.getRawParameterValue("morphSpeed"));

    emotionalEngine_.setIntensity(intensity);
    emotionalEngine_.setEmotionalProfile(getProfileForStyle(styleIdx));
    emotionalEngine_.setAdaptiveEnabled(adaptive);
    morpher_.setMorphTime(ave::morphPresetToSeconds(static_cast<ave::MorphPreset>(morphIdx)));

    autoGain_.captureInputLevel(buffer);
    inputStage_.process(buffer);

    featureExtractor_.process(buffer);
    const auto& features = featureExtractor_.getFeatures();

    analysisCounter_ += buffer.getNumSamples();
    if (analysisCounter_ >= static_cast<int>(getSampleRate() * 1.5))
    {
        dramaturgy_.update(features);
        analysisCounter_ = 0;
    }
    emotionalEngine_.setDramaturgyState(dramaturgy_.getState(), dramaturgy_.getBlendFactor());

    auto target = emotionalEngine_.computeTarget(features);
    if (mlInference_.isReady())
    {
        auto off = mlInference_.predict(features);
        target.tiltDb += off.tiltDb; target.lowShelfGainDb += off.lowShelfGainDb;
        target.compThresholdDb += off.compThresholdDb; target.satDrive += off.satDrive;
    }

    morpher_.setTarget(target);
    morpher_.advance(buffer.getNumSamples());
    const auto& p = morpher_.getCurrentParams();

    tiltEQ_.setTilt(p.tiltDb); tiltEQ_.setLowShelf(p.lowShelfGainDb);
    tiltEQ_.setHighShelf(p.highShelfGainDb); tiltEQ_.process(buffer);

    glueComp_.setThreshold(p.compThresholdDb); glueComp_.setRatio(p.compRatio);
    glueComp_.setAttack(p.compAttackMs); glueComp_.setRelease(p.compReleaseMs);
    glueComp_.process(buffer);

    saturation_.setDrive(p.satDrive); saturation_.setModel(p.satModel);
    saturation_.setEvenOddBalance(p.satEvenOddBalance); saturation_.process(buffer);

    stereoProc_.setWidth(p.stereoWidth); stereoProc_.setMonoFrequency(p.monoFreq);
    stereoProc_.process(buffer);

    autoGain_.process(buffer);

    float peak = 0.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        peak = std::max(peak, buffer.getMagnitude(ch, 0, buffer.getNumSamples()));
    outputLevelDb_ = juce::Decibels::gainToDecibels(peak, -100.0f);
}

juce::AudioProcessorEditor* AVEVibeBusProcessor::createEditor()
{
    return new AVEVibeBusEditor(*this);
}

void AVEVibeBusProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts_.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void AVEVibeBusProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts_.state.getType()))
        apvts_.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AVEVibeBusProcessor();
}
