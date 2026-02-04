#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
SimpleCompressorAudioProcessor::SimpleCompressorAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(BusesProperties()
#if !JucePlugin_IsMidiEffect
#if !JucePlugin_IsSynth
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
#endif
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)
#endif
                         ),
#endif
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
    // Add parameter listeners
    apvts.addParameterListener("threshold", this);
    apvts.addParameterListener("ratio", this);
    apvts.addParameterListener("attack", this);
    apvts.addParameterListener("release", this);
    apvts.addParameterListener("makeup", this);
    apvts.addParameterListener("knee", this);
}

SimpleCompressorAudioProcessor::~SimpleCompressorAudioProcessor()
{
    apvts.removeParameterListener("threshold", this);
    apvts.removeParameterListener("ratio", this);
    apvts.removeParameterListener("attack", this);
    apvts.removeParameterListener("release", this);
    apvts.removeParameterListener("makeup", this);
    apvts.removeParameterListener("knee", this);
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout SimpleCompressorAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Threshold: -60 to 0 dB
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("threshold", 1),
        "Threshold",
        juce::NormalisableRange<float>(-60.0f, 0.0f, 0.1f),
        -20.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    // Ratio: 1:1 to 20:1
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("ratio", 1),
        "Ratio",
        juce::NormalisableRange<float>(1.0f, 20.0f, 0.1f, 0.5f),
        4.0f,
        juce::AudioParameterFloatAttributes().withLabel(":1")));

    // Attack: 0.1 to 100 ms
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("attack", 1),
        "Attack",
        juce::NormalisableRange<float>(0.1f, 100.0f, 0.1f, 0.4f),
        10.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    // Release: 10 to 1000 ms
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("release", 1),
        "Release",
        juce::NormalisableRange<float>(10.0f, 1000.0f, 1.0f, 0.4f),
        100.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    // Makeup Gain: 0 to 30 dB
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("makeup", 1),
        "Makeup Gain",
        juce::NormalisableRange<float>(0.0f, 30.0f, 0.1f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    // Knee Width: 0 to 12 dB (0 = hard knee)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("knee", 1),
        "Knee",
        juce::NormalisableRange<float>(0.0f, 12.0f, 0.1f),
        6.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    return { params.begin(), params.end() };
}

//==============================================================================
void SimpleCompressorAudioProcessor::parameterChanged(const juce::String& parameterID, float newValue)
{
    if (parameterID == "threshold")
        threshold.store(newValue);
    else if (parameterID == "ratio")
        ratio.store(newValue);
    else if (parameterID == "attack")
    {
        attackTime.store(newValue);
        updateCompressorSettings();
    }
    else if (parameterID == "release")
    {
        releaseTime.store(newValue);
        updateCompressorSettings();
    }
    else if (parameterID == "makeup")
        makeupGain.store(newValue);
    else if (parameterID == "knee")
        kneeWidth.store(newValue);
}

void SimpleCompressorAudioProcessor::updateCompressorSettings()
{
    // Calculate attack and release coefficients
    // Using a simple one-pole filter: coeff = exp(-1 / (time * sampleRate))
    float attackMs = attackTime.load();
    float releaseMs = releaseTime.load();

    attackCoeff = std::exp(-1.0f / (attackMs * 0.001f * static_cast<float>(currentSampleRate)));
    releaseCoeff = std::exp(-1.0f / (releaseMs * 0.001f * static_cast<float>(currentSampleRate)));
}

//==============================================================================
const juce::String SimpleCompressorAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool SimpleCompressorAudioProcessor::acceptsMidi() const
{
#if JucePlugin_WantsMidiInput
    return true;
#else
    return false;
#endif
}

bool SimpleCompressorAudioProcessor::producesMidi() const
{
#if JucePlugin_ProducesMidiOutput
    return true;
#else
    return false;
#endif
}

bool SimpleCompressorAudioProcessor::isMidiEffect() const
{
#if JucePlugin_IsMidiEffect
    return true;
#else
    return false;
#endif
}

double SimpleCompressorAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int SimpleCompressorAudioProcessor::getNumPrograms()
{
    return 1;
}

int SimpleCompressorAudioProcessor::getCurrentProgram()
{
    return 0;
}

void SimpleCompressorAudioProcessor::setCurrentProgram(int index)
{
    juce::ignoreUnused(index);
}

const juce::String SimpleCompressorAudioProcessor::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}

void SimpleCompressorAudioProcessor::changeProgramName(int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

//==============================================================================
void SimpleCompressorAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused(samplesPerBlock);

    currentSampleRate = sampleRate;

    // Initialize envelope state for each channel
    envelopeState.resize(static_cast<size_t>(getTotalNumInputChannels()));
    std::fill(envelopeState.begin(), envelopeState.end(), 0.0f);

    // Initialize cached parameters from APVTS
    threshold.store(*apvts.getRawParameterValue("threshold"));
    ratio.store(*apvts.getRawParameterValue("ratio"));
    attackTime.store(*apvts.getRawParameterValue("attack"));
    releaseTime.store(*apvts.getRawParameterValue("release"));
    makeupGain.store(*apvts.getRawParameterValue("makeup"));
    kneeWidth.store(*apvts.getRawParameterValue("knee"));

    updateCompressorSettings();
}

void SimpleCompressorAudioProcessor::releaseResources()
{
    envelopeState.clear();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool SimpleCompressorAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
#if JucePlugin_IsMidiEffect
    juce::ignoreUnused(layouts);
    return true;
#else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono() &&
        layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

#if !JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
#endif

    return true;
#endif
}
#endif

float SimpleCompressorAudioProcessor::computeGain(float inputLevelDb)
{
    const float thresh = threshold.load();
    const float rat = ratio.load();
    const float knee = kneeWidth.load();

    float outputLevelDb;

    // Soft knee implementation
    if (knee > 0.0f)
    {
        float halfKnee = knee / 2.0f;
        float kneeStart = thresh - halfKnee;
        float kneeEnd = thresh + halfKnee;

        if (inputLevelDb < kneeStart)
        {
            // Below knee - no compression
            outputLevelDb = inputLevelDb;
        }
        else if (inputLevelDb > kneeEnd)
        {
            // Above knee - full compression
            outputLevelDb = thresh + (inputLevelDb - thresh) / rat;
        }
        else
        {
            // In knee region - gradual compression
            float kneePosition = (inputLevelDb - kneeStart) / knee;
            float compressionRatio = 1.0f + (rat - 1.0f) * kneePosition;
            float kneeGain = (inputLevelDb - kneeStart) / compressionRatio;
            outputLevelDb = kneeStart + kneeGain;
        }
    }
    else
    {
        // Hard knee
        if (inputLevelDb > thresh)
            outputLevelDb = thresh + (inputLevelDb - thresh) / rat;
        else
            outputLevelDb = inputLevelDb;
    }

    // Return gain reduction in dB (negative or zero)
    return outputLevelDb - inputLevelDb;
}

void SimpleCompressorAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);

    juce::ScopedNoDenormals noDenormals;

    auto totalNumInputChannels = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    // Clear unused output channels
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    const int numSamples = buffer.getNumSamples();
    const float makeup = juce::Decibels::decibelsToGain(makeupGain.load());

    float maxGainReduction = 0.0f;

    // Process each sample
    for (int sample = 0; sample < numSamples; ++sample)
    {
        // Get maximum input level across all channels (for linked stereo compression)
        float maxInputLevel = 0.0f;
        for (int channel = 0; channel < totalNumInputChannels; ++channel)
        {
            float inputSample = std::abs(buffer.getSample(channel, sample));
            maxInputLevel = std::max(maxInputLevel, inputSample);
        }

        // Convert to dB
        float inputLevelDb = juce::Decibels::gainToDecibels(maxInputLevel, -96.0f);

        // Apply envelope follower (attack/release)
        float& envelope = envelopeState[0]; // Use single envelope for linked stereo
        if (inputLevelDb > envelope)
            envelope = attackCoeff * envelope + (1.0f - attackCoeff) * inputLevelDb;
        else
            envelope = releaseCoeff * envelope + (1.0f - releaseCoeff) * inputLevelDb;

        // Compute gain reduction
        float gainReductionDb = computeGain(envelope);
        maxGainReduction = std::min(maxGainReduction, gainReductionDb);

        // Convert to linear gain
        float gainReduction = juce::Decibels::decibelsToGain(gainReductionDb);

        // Apply gain reduction and makeup gain to all channels
        for (int channel = 0; channel < totalNumInputChannels; ++channel)
        {
            float* channelData = buffer.getWritePointer(channel);
            channelData[sample] *= gainReduction * makeup;
        }
    }

    // Update metering
    currentGainReductionDb.store(maxGainReduction);
}

//==============================================================================
bool SimpleCompressorAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* SimpleCompressorAudioProcessor::createEditor()
{
    return new SimpleCompressorAudioProcessorEditor(*this);
}

//==============================================================================
void SimpleCompressorAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void SimpleCompressorAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));

    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

//==============================================================================
// This creates new instances of the plugin
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SimpleCompressorAudioProcessor();
}
