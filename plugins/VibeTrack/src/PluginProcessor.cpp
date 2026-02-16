#include "PluginProcessor.h"
#include "PluginEditor.h"

AVEVibeTrackProcessor::AVEVibeTrackProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts_(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

AVEVibeTrackProcessor::~AVEVibeTrackProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout
AVEVibeTrackProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("intensity", 1), "Intensity",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("mix", 1), "Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 1.0f));

    // Emotional vibes for tracks
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("style", 1), "Vibe",
        juce::StringArray{ "Raw Edge", "Tape Warmth", "Console Depth", "Tube Grit", "Fierce" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("autoGain", 1), "Auto Gain", false));

    return { params.begin(), params.end() };
}

ave::EmotionalProfile AVEVibeTrackProcessor::getProfileForStyle(int styleIndex)
{
    ave::EmotionalProfile profile;
    switch (styleIndex)
    {
        case 0: // Raw Edge — raw, dark, fragile-to-massive
            profile.intimateEpic = 0.2f; profile.rawPolished = -0.8f;
            profile.darkRadiant = -0.3f; profile.analogModern = -0.3f;
            profile.fragileMassive = 0.4f; break;
        case 1: // Tape Warmth — intimate, polished, dark, deep analog
            profile.intimateEpic = -0.3f; profile.rawPolished = 0.1f;
            profile.darkRadiant = -0.5f; profile.analogModern = -0.7f;
            profile.fragileMassive = 0.1f; break;
        case 2: // Console Depth — epic, slightly raw, neutral, analog
            profile.intimateEpic = 0.5f; profile.rawPolished = -0.3f;
            profile.darkRadiant = 0.0f; profile.analogModern = -0.5f;
            profile.fragileMassive = 0.5f; break;
        case 3: // Tube Grit — raw, dark, analog, massive
            profile.intimateEpic = 0.3f; profile.rawPolished = -0.7f;
            profile.darkRadiant = -0.4f; profile.analogModern = -0.6f;
            profile.fragileMassive = 0.6f; break;
        case 4: // Fierce — epic, raw, radiant, modern, massive
            profile.intimateEpic = 0.9f; profile.rawPolished = -0.5f;
            profile.darkRadiant = 0.5f; profile.analogModern = 0.3f;
            profile.fragileMassive = 0.9f; break;
    }
    profile.updateMappings();
    return profile;
}

void AVEVibeTrackProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    inputStage_.prepare(sampleRate, samplesPerBlock);
    featureExtractor_.prepare(sampleRate, samplesPerBlock);
    morpher_.prepare(sampleRate);
    dynamicEQ_.prepare(sampleRate, samplesPerBlock);
    transientShaper_.prepare(sampleRate, samplesPerBlock);
    upwardComp_.prepare(sampleRate, samplesPerBlock);
    saturation_.prepare(sampleRate, samplesPerBlock);
    saturation_.setMaxTHD(ave::kMaxVibeTrackTHD);
    microMod_.prepare(sampleRate, samplesPerBlock);
    stereoProc_.prepare(sampleRate, samplesPerBlock);
    autoGain_.prepare(sampleRate, samplesPerBlock);
    dryBuffer_.setSize(2, samplesPerBlock);
}

void AVEVibeTrackProcessor::releaseResources()
{
    inputStage_.reset(); featureExtractor_.reset(); morpher_.reset();
    dynamicEQ_.reset(); transientShaper_.reset(); upwardComp_.reset();
    saturation_.reset(); microMod_.reset(); stereoProc_.reset(); autoGain_.reset();
}

void AVEVibeTrackProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    float intensity  = *apvts_.getRawParameterValue("intensity");
    float mix        = *apvts_.getRawParameterValue("mix");
    int   styleIdx   = static_cast<int>(*apvts_.getRawParameterValue("style"));
    bool  autoGainOn = *apvts_.getRawParameterValue("autoGain") > 0.5f;

    emotionalEngine_.setIntensity(intensity);
    emotionalEngine_.setEmotionalProfile(getProfileForStyle(styleIdx));
    emotionalEngine_.setAdaptiveEnabled(true);
    autoGain_.setEnabled(autoGainOn);

    // Save dry for wet/dry mix
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        dryBuffer_.copyFrom(ch, 0, buffer, ch, 0, buffer.getNumSamples());

    if (autoGainOn)
        autoGain_.captureInputLevel(buffer);

    inputStage_.process(buffer);

    featureExtractor_.process(buffer);
    const auto& features = featureExtractor_.getFeatures();

    auto target = emotionalEngine_.computeTarget(features);
    if (mlInference_.isReady())
    {
        auto off = mlInference_.predict(features);
        target.tiltDb += off.tiltDb; target.satDrive += off.satDrive;
    }

    morpher_.setTarget(target);
    morpher_.advance(buffer.getNumSamples());
    const auto& p = morpher_.getCurrentParams();

    // DSP Chain: DynamicEQ -> Transient -> UpwardComp -> Saturation -> MicroMod -> Stereo
    dynamicEQ_.setLowGain(p.dynEqLowGainDb);
    dynamicEQ_.setMidGain(p.dynEqMidGainDb);
    dynamicEQ_.setHighGain(p.dynEqHighGainDb);
    dynamicEQ_.process(buffer);

    transientShaper_.setAttack(p.transientAttack);
    transientShaper_.setSustain(p.transientSustain);
    transientShaper_.process(buffer);

    upwardComp_.setAmount(p.upwardCompAmount);
    upwardComp_.process(buffer);

    saturation_.setDrive(p.satDrive);
    saturation_.setModel(p.satModel);
    saturation_.setEvenOddBalance(p.satEvenOddBalance);
    saturation_.process(buffer);

    microMod_.setDepth(p.microModDepth);
    microMod_.process(buffer);

    stereoProc_.setWidth(p.stereoWidth);
    stereoProc_.process(buffer);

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

    float peak = 0.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        peak = std::max(peak, buffer.getMagnitude(ch, 0, buffer.getNumSamples()));
    outputLevelDb_ = juce::Decibels::gainToDecibels(peak, -100.0f);
}

juce::AudioProcessorEditor* AVEVibeTrackProcessor::createEditor()
{
    return new AVEVibeTrackEditor(*this);
}

void AVEVibeTrackProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts_.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void AVEVibeTrackProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts_.state.getType()))
        apvts_.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AVEVibeTrackProcessor();
}
