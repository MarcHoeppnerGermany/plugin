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
    // Add parameter listeners - Compressor 1
    apvts.addParameterListener("threshold1", this);
    apvts.addParameterListener("ratio1", this);
    apvts.addParameterListener("attack1", this);
    apvts.addParameterListener("release1", this);
    apvts.addParameterListener("makeup1", this);
    apvts.addParameterListener("knee1", this);

    // Compressor 2
    apvts.addParameterListener("threshold2", this);
    apvts.addParameterListener("ratio2", this);
    apvts.addParameterListener("attack2", this);
    apvts.addParameterListener("release2", this);
    apvts.addParameterListener("makeup2", this);
    apvts.addParameterListener("knee2", this);

    // Pre-EQ
    apvts.addParameterListener("preEqLowGain", this);
    apvts.addParameterListener("preEqLowFreq", this);
    apvts.addParameterListener("preEqMidGain", this);
    apvts.addParameterListener("preEqMidFreq", this);
    apvts.addParameterListener("preEqMidQ", this);
    apvts.addParameterListener("preEqHighGain", this);
    apvts.addParameterListener("preEqHighFreq", this);

    // Post-EQ
    apvts.addParameterListener("postEqLowGain", this);
    apvts.addParameterListener("postEqLowFreq", this);
    apvts.addParameterListener("postEqMidGain", this);
    apvts.addParameterListener("postEqMidFreq", this);
    apvts.addParameterListener("postEqMidQ", this);
    apvts.addParameterListener("postEqHighGain", this);
    apvts.addParameterListener("postEqHighFreq", this);
}

SimpleCompressorAudioProcessor::~SimpleCompressorAudioProcessor()
{
    // Remove parameter listeners - Compressor 1
    apvts.removeParameterListener("threshold1", this);
    apvts.removeParameterListener("ratio1", this);
    apvts.removeParameterListener("attack1", this);
    apvts.removeParameterListener("release1", this);
    apvts.removeParameterListener("makeup1", this);
    apvts.removeParameterListener("knee1", this);

    // Compressor 2
    apvts.removeParameterListener("threshold2", this);
    apvts.removeParameterListener("ratio2", this);
    apvts.removeParameterListener("attack2", this);
    apvts.removeParameterListener("release2", this);
    apvts.removeParameterListener("makeup2", this);
    apvts.removeParameterListener("knee2", this);

    // Pre-EQ
    apvts.removeParameterListener("preEqLowGain", this);
    apvts.removeParameterListener("preEqLowFreq", this);
    apvts.removeParameterListener("preEqMidGain", this);
    apvts.removeParameterListener("preEqMidFreq", this);
    apvts.removeParameterListener("preEqMidQ", this);
    apvts.removeParameterListener("preEqHighGain", this);
    apvts.removeParameterListener("preEqHighFreq", this);

    // Post-EQ
    apvts.removeParameterListener("postEqLowGain", this);
    apvts.removeParameterListener("postEqLowFreq", this);
    apvts.removeParameterListener("postEqMidGain", this);
    apvts.removeParameterListener("postEqMidFreq", this);
    apvts.removeParameterListener("postEqMidQ", this);
    apvts.removeParameterListener("postEqHighGain", this);
    apvts.removeParameterListener("postEqHighFreq", this);
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout SimpleCompressorAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // ==================== COMPRESSOR 1 ====================
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("threshold1", 1),
        "Comp 1 Threshold",
        juce::NormalisableRange<float>(-60.0f, 0.0f, 0.1f),
        -20.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("ratio1", 1),
        "Comp 1 Ratio",
        juce::NormalisableRange<float>(1.0f, 20.0f, 0.1f, 0.5f),
        4.0f,
        juce::AudioParameterFloatAttributes().withLabel(":1")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("attack1", 1),
        "Comp 1 Attack",
        juce::NormalisableRange<float>(0.1f, 100.0f, 0.1f, 0.4f),
        10.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("release1", 1),
        "Comp 1 Release",
        juce::NormalisableRange<float>(10.0f, 1000.0f, 1.0f, 0.4f),
        100.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("makeup1", 1),
        "Comp 1 Makeup",
        juce::NormalisableRange<float>(0.0f, 30.0f, 0.1f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("knee1", 1),
        "Comp 1 Knee",
        juce::NormalisableRange<float>(0.0f, 12.0f, 0.1f),
        6.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    // ==================== COMPRESSOR 2 ====================
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("threshold2", 1),
        "Comp 2 Threshold",
        juce::NormalisableRange<float>(-60.0f, 0.0f, 0.1f),
        -20.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("ratio2", 1),
        "Comp 2 Ratio",
        juce::NormalisableRange<float>(1.0f, 20.0f, 0.1f, 0.5f),
        4.0f,
        juce::AudioParameterFloatAttributes().withLabel(":1")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("attack2", 1),
        "Comp 2 Attack",
        juce::NormalisableRange<float>(0.1f, 100.0f, 0.1f, 0.4f),
        10.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("release2", 1),
        "Comp 2 Release",
        juce::NormalisableRange<float>(10.0f, 1000.0f, 1.0f, 0.4f),
        100.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("makeup2", 1),
        "Comp 2 Makeup",
        juce::NormalisableRange<float>(0.0f, 30.0f, 0.1f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("knee2", 1),
        "Comp 2 Knee",
        juce::NormalisableRange<float>(0.0f, 12.0f, 0.1f),
        6.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    // ==================== PRE-EQ ====================
    // Low shelf
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("preEqLowGain", 1),
        "Pre EQ Low Gain",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("preEqLowFreq", 1),
        "Pre EQ Low Freq",
        juce::NormalisableRange<float>(20.0f, 500.0f, 1.0f, 0.5f),
        100.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));

    // Mid peak
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("preEqMidGain", 1),
        "Pre EQ Mid Gain",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("preEqMidFreq", 1),
        "Pre EQ Mid Freq",
        juce::NormalisableRange<float>(200.0f, 8000.0f, 1.0f, 0.5f),
        1000.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("preEqMidQ", 1),
        "Pre EQ Mid Q",
        juce::NormalisableRange<float>(0.1f, 10.0f, 0.01f, 0.5f),
        1.0f,
        juce::AudioParameterFloatAttributes().withLabel("Q")));

    // High shelf
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("preEqHighGain", 1),
        "Pre EQ High Gain",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("preEqHighFreq", 1),
        "Pre EQ High Freq",
        juce::NormalisableRange<float>(1000.0f, 20000.0f, 1.0f, 0.5f),
        8000.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));

    // ==================== POST-EQ ====================
    // Low shelf
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("postEqLowGain", 1),
        "Post EQ Low Gain",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("postEqLowFreq", 1),
        "Post EQ Low Freq",
        juce::NormalisableRange<float>(20.0f, 500.0f, 1.0f, 0.5f),
        100.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));

    // Mid peak
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("postEqMidGain", 1),
        "Post EQ Mid Gain",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("postEqMidFreq", 1),
        "Post EQ Mid Freq",
        juce::NormalisableRange<float>(200.0f, 8000.0f, 1.0f, 0.5f),
        1000.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("postEqMidQ", 1),
        "Post EQ Mid Q",
        juce::NormalisableRange<float>(0.1f, 10.0f, 0.01f, 0.5f),
        1.0f,
        juce::AudioParameterFloatAttributes().withLabel("Q")));

    // High shelf
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("postEqHighGain", 1),
        "Post EQ High Gain",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("postEqHighFreq", 1),
        "Post EQ High Freq",
        juce::NormalisableRange<float>(1000.0f, 20000.0f, 1.0f, 0.5f),
        8000.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));

    return { params.begin(), params.end() };
}

//==============================================================================
void SimpleCompressorAudioProcessor::parameterChanged(const juce::String& parameterID, float newValue)
{
    // Compressor 1
    if (parameterID == "threshold1")
        threshold1.store(newValue);
    else if (parameterID == "ratio1")
        ratio1.store(newValue);
    else if (parameterID == "attack1")
    {
        attackTime1.store(newValue);
        updateCompressorSettings();
    }
    else if (parameterID == "release1")
    {
        releaseTime1.store(newValue);
        updateCompressorSettings();
    }
    else if (parameterID == "makeup1")
        makeupGain1.store(newValue);
    else if (parameterID == "knee1")
        kneeWidth1.store(newValue);
    // Compressor 2
    else if (parameterID == "threshold2")
        threshold2.store(newValue);
    else if (parameterID == "ratio2")
        ratio2.store(newValue);
    else if (parameterID == "attack2")
    {
        attackTime2.store(newValue);
        updateCompressorSettings();
    }
    else if (parameterID == "release2")
    {
        releaseTime2.store(newValue);
        updateCompressorSettings();
    }
    else if (parameterID == "makeup2")
        makeupGain2.store(newValue);
    else if (parameterID == "knee2")
        kneeWidth2.store(newValue);
    // Pre-EQ
    else if (parameterID == "preEqLowGain")
    {
        preEqLowGain.store(newValue);
        updateEQFilters();
    }
    else if (parameterID == "preEqLowFreq")
    {
        preEqLowFreq.store(newValue);
        updateEQFilters();
    }
    else if (parameterID == "preEqMidGain")
    {
        preEqMidGain.store(newValue);
        updateEQFilters();
    }
    else if (parameterID == "preEqMidFreq")
    {
        preEqMidFreq.store(newValue);
        updateEQFilters();
    }
    else if (parameterID == "preEqMidQ")
    {
        preEqMidQ.store(newValue);
        updateEQFilters();
    }
    else if (parameterID == "preEqHighGain")
    {
        preEqHighGain.store(newValue);
        updateEQFilters();
    }
    else if (parameterID == "preEqHighFreq")
    {
        preEqHighFreq.store(newValue);
        updateEQFilters();
    }
    // Post-EQ
    else if (parameterID == "postEqLowGain")
    {
        postEqLowGain.store(newValue);
        updateEQFilters();
    }
    else if (parameterID == "postEqLowFreq")
    {
        postEqLowFreq.store(newValue);
        updateEQFilters();
    }
    else if (parameterID == "postEqMidGain")
    {
        postEqMidGain.store(newValue);
        updateEQFilters();
    }
    else if (parameterID == "postEqMidFreq")
    {
        postEqMidFreq.store(newValue);
        updateEQFilters();
    }
    else if (parameterID == "postEqMidQ")
    {
        postEqMidQ.store(newValue);
        updateEQFilters();
    }
    else if (parameterID == "postEqHighGain")
    {
        postEqHighGain.store(newValue);
        updateEQFilters();
    }
    else if (parameterID == "postEqHighFreq")
    {
        postEqHighFreq.store(newValue);
        updateEQFilters();
    }
}

void SimpleCompressorAudioProcessor::updateCompressorSettings()
{
    // Calculate attack and release coefficients for Compressor 1
    float attackMs1 = attackTime1.load();
    float releaseMs1 = releaseTime1.load();

    attackCoeff1 = std::exp(-1.0f / (attackMs1 * 0.001f * static_cast<float>(currentSampleRate)));
    releaseCoeff1 = std::exp(-1.0f / (releaseMs1 * 0.001f * static_cast<float>(currentSampleRate)));

    // Calculate attack and release coefficients for Compressor 2
    float attackMs2 = attackTime2.load();
    float releaseMs2 = releaseTime2.load();

    attackCoeff2 = std::exp(-1.0f / (attackMs2 * 0.001f * static_cast<float>(currentSampleRate)));
    releaseCoeff2 = std::exp(-1.0f / (releaseMs2 * 0.001f * static_cast<float>(currentSampleRate)));
}

void SimpleCompressorAudioProcessor::updateEQFilters()
{
    if (currentSampleRate <= 0.0)
        return;

    // Pre-EQ Low Shelf
    auto preEqLowCoefs = IIRCoefs::makeLowShelf(
        currentSampleRate,
        preEqLowFreq.load(),
        0.707f,
        juce::Decibels::decibelsToGain(preEqLowGain.load()));

    for (auto& filter : preEqLowFilters)
        *filter.coefficients = *preEqLowCoefs;

    // Pre-EQ Mid Peak
    auto preEqMidCoefs = IIRCoefs::makePeakFilter(
        currentSampleRate,
        preEqMidFreq.load(),
        preEqMidQ.load(),
        juce::Decibels::decibelsToGain(preEqMidGain.load()));

    for (auto& filter : preEqMidFilters)
        *filter.coefficients = *preEqMidCoefs;

    // Pre-EQ High Shelf
    auto preEqHighCoefs = IIRCoefs::makeHighShelf(
        currentSampleRate,
        preEqHighFreq.load(),
        0.707f,
        juce::Decibels::decibelsToGain(preEqHighGain.load()));

    for (auto& filter : preEqHighFilters)
        *filter.coefficients = *preEqHighCoefs;

    // Post-EQ Low Shelf
    auto postEqLowCoefs = IIRCoefs::makeLowShelf(
        currentSampleRate,
        postEqLowFreq.load(),
        0.707f,
        juce::Decibels::decibelsToGain(postEqLowGain.load()));

    for (auto& filter : postEqLowFilters)
        *filter.coefficients = *postEqLowCoefs;

    // Post-EQ Mid Peak
    auto postEqMidCoefs = IIRCoefs::makePeakFilter(
        currentSampleRate,
        postEqMidFreq.load(),
        postEqMidQ.load(),
        juce::Decibels::decibelsToGain(postEqMidGain.load()));

    for (auto& filter : postEqMidFilters)
        *filter.coefficients = *postEqMidCoefs;

    // Post-EQ High Shelf
    auto postEqHighCoefs = IIRCoefs::makeHighShelf(
        currentSampleRate,
        postEqHighFreq.load(),
        0.707f,
        juce::Decibels::decibelsToGain(postEqHighGain.load()));

    for (auto& filter : postEqHighFilters)
        *filter.coefficients = *postEqHighCoefs;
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
    currentSampleRate = sampleRate;
    currentBlockSize = samplesPerBlock;

    int numChannels = getTotalNumInputChannels();

    // Initialize envelope states for both compressors
    envelopeState1.resize(static_cast<size_t>(numChannels));
    std::fill(envelopeState1.begin(), envelopeState1.end(), 0.0f);

    envelopeState2.resize(static_cast<size_t>(numChannels));
    std::fill(envelopeState2.begin(), envelopeState2.end(), 0.0f);

    // Initialize EQ filters
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
    spec.numChannels = 1;

    // Pre-EQ filters
    preEqLowFilters.resize(static_cast<size_t>(numChannels));
    preEqMidFilters.resize(static_cast<size_t>(numChannels));
    preEqHighFilters.resize(static_cast<size_t>(numChannels));

    for (int ch = 0; ch < numChannels; ++ch)
    {
        preEqLowFilters[static_cast<size_t>(ch)].prepare(spec);
        preEqMidFilters[static_cast<size_t>(ch)].prepare(spec);
        preEqHighFilters[static_cast<size_t>(ch)].prepare(spec);
    }

    // Post-EQ filters
    postEqLowFilters.resize(static_cast<size_t>(numChannels));
    postEqMidFilters.resize(static_cast<size_t>(numChannels));
    postEqHighFilters.resize(static_cast<size_t>(numChannels));

    for (int ch = 0; ch < numChannels; ++ch)
    {
        postEqLowFilters[static_cast<size_t>(ch)].prepare(spec);
        postEqMidFilters[static_cast<size_t>(ch)].prepare(spec);
        postEqHighFilters[static_cast<size_t>(ch)].prepare(spec);
    }

    // Initialize cached parameters from APVTS
    // Compressor 1
    threshold1.store(*apvts.getRawParameterValue("threshold1"));
    ratio1.store(*apvts.getRawParameterValue("ratio1"));
    attackTime1.store(*apvts.getRawParameterValue("attack1"));
    releaseTime1.store(*apvts.getRawParameterValue("release1"));
    makeupGain1.store(*apvts.getRawParameterValue("makeup1"));
    kneeWidth1.store(*apvts.getRawParameterValue("knee1"));

    // Compressor 2
    threshold2.store(*apvts.getRawParameterValue("threshold2"));
    ratio2.store(*apvts.getRawParameterValue("ratio2"));
    attackTime2.store(*apvts.getRawParameterValue("attack2"));
    releaseTime2.store(*apvts.getRawParameterValue("release2"));
    makeupGain2.store(*apvts.getRawParameterValue("makeup2"));
    kneeWidth2.store(*apvts.getRawParameterValue("knee2"));

    // Pre-EQ
    preEqLowGain.store(*apvts.getRawParameterValue("preEqLowGain"));
    preEqLowFreq.store(*apvts.getRawParameterValue("preEqLowFreq"));
    preEqMidGain.store(*apvts.getRawParameterValue("preEqMidGain"));
    preEqMidFreq.store(*apvts.getRawParameterValue("preEqMidFreq"));
    preEqMidQ.store(*apvts.getRawParameterValue("preEqMidQ"));
    preEqHighGain.store(*apvts.getRawParameterValue("preEqHighGain"));
    preEqHighFreq.store(*apvts.getRawParameterValue("preEqHighFreq"));

    // Post-EQ
    postEqLowGain.store(*apvts.getRawParameterValue("postEqLowGain"));
    postEqLowFreq.store(*apvts.getRawParameterValue("postEqLowFreq"));
    postEqMidGain.store(*apvts.getRawParameterValue("postEqMidGain"));
    postEqMidFreq.store(*apvts.getRawParameterValue("postEqMidFreq"));
    postEqMidQ.store(*apvts.getRawParameterValue("postEqMidQ"));
    postEqHighGain.store(*apvts.getRawParameterValue("postEqHighGain"));
    postEqHighFreq.store(*apvts.getRawParameterValue("postEqHighFreq"));

    updateCompressorSettings();
    updateEQFilters();
}

void SimpleCompressorAudioProcessor::releaseResources()
{
    envelopeState1.clear();
    envelopeState2.clear();
    preEqLowFilters.clear();
    preEqMidFilters.clear();
    preEqHighFilters.clear();
    postEqLowFilters.clear();
    postEqMidFilters.clear();
    postEqHighFilters.clear();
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

float SimpleCompressorAudioProcessor::computeGain1(float inputLevelDb)
{
    const float thresh = threshold1.load();
    const float rat = ratio1.load();
    const float knee = kneeWidth1.load();

    float outputLevelDb;

    // Soft knee implementation
    if (knee > 0.0f)
    {
        float halfKnee = knee / 2.0f;
        float kneeStart = thresh - halfKnee;
        float kneeEnd = thresh + halfKnee;

        if (inputLevelDb < kneeStart)
        {
            outputLevelDb = inputLevelDb;
        }
        else if (inputLevelDb > kneeEnd)
        {
            outputLevelDb = thresh + (inputLevelDb - thresh) / rat;
        }
        else
        {
            float kneePosition = (inputLevelDb - kneeStart) / knee;
            float compressionRatio = 1.0f + (rat - 1.0f) * kneePosition;
            float kneeGain = (inputLevelDb - kneeStart) / compressionRatio;
            outputLevelDb = kneeStart + kneeGain;
        }
    }
    else
    {
        if (inputLevelDb > thresh)
            outputLevelDb = thresh + (inputLevelDb - thresh) / rat;
        else
            outputLevelDb = inputLevelDb;
    }

    return outputLevelDb - inputLevelDb;
}

float SimpleCompressorAudioProcessor::computeGain2(float inputLevelDb)
{
    const float thresh = threshold2.load();
    const float rat = ratio2.load();
    const float knee = kneeWidth2.load();

    float outputLevelDb;

    // Soft knee implementation
    if (knee > 0.0f)
    {
        float halfKnee = knee / 2.0f;
        float kneeStart = thresh - halfKnee;
        float kneeEnd = thresh + halfKnee;

        if (inputLevelDb < kneeStart)
        {
            outputLevelDb = inputLevelDb;
        }
        else if (inputLevelDb > kneeEnd)
        {
            outputLevelDb = thresh + (inputLevelDb - thresh) / rat;
        }
        else
        {
            float kneePosition = (inputLevelDb - kneeStart) / knee;
            float compressionRatio = 1.0f + (rat - 1.0f) * kneePosition;
            float kneeGain = (inputLevelDb - kneeStart) / compressionRatio;
            outputLevelDb = kneeStart + kneeGain;
        }
    }
    else
    {
        if (inputLevelDb > thresh)
            outputLevelDb = thresh + (inputLevelDb - thresh) / rat;
        else
            outputLevelDb = inputLevelDb;
    }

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
    const float makeup1 = juce::Decibels::decibelsToGain(makeupGain1.load());
    const float makeup2 = juce::Decibels::decibelsToGain(makeupGain2.load());

    float maxGainReduction1 = 0.0f;
    float maxGainReduction2 = 0.0f;

    // ============ SIGNAL CHAIN ============
    // 1. Pre-EQ
    // 2. Compressor 1
    // 3. Compressor 2
    // 4. Post-EQ

    // Process each sample
    for (int sample = 0; sample < numSamples; ++sample)
    {
        // ========== STAGE 1: Pre-EQ ==========
        for (int channel = 0; channel < totalNumInputChannels; ++channel)
        {
            float* channelData = buffer.getWritePointer(channel);
            float sampleVal = channelData[sample];

            // Apply pre-EQ filters
            sampleVal = preEqLowFilters[static_cast<size_t>(channel)].processSample(sampleVal);
            sampleVal = preEqMidFilters[static_cast<size_t>(channel)].processSample(sampleVal);
            sampleVal = preEqHighFilters[static_cast<size_t>(channel)].processSample(sampleVal);

            channelData[sample] = sampleVal;
        }

        // ========== STAGE 2: Compressor 1 ==========
        // Get maximum input level across all channels (linked stereo compression)
        float maxInputLevel1 = 0.0f;
        for (int channel = 0; channel < totalNumInputChannels; ++channel)
        {
            float inputSample = std::abs(buffer.getSample(channel, sample));
            maxInputLevel1 = std::max(maxInputLevel1, inputSample);
        }

        // Convert to dB
        float inputLevelDb1 = juce::Decibels::gainToDecibels(maxInputLevel1, -96.0f);

        // Apply envelope follower (attack/release)
        float& envelope1 = envelopeState1[0];
        if (inputLevelDb1 > envelope1)
            envelope1 = attackCoeff1 * envelope1 + (1.0f - attackCoeff1) * inputLevelDb1;
        else
            envelope1 = releaseCoeff1 * envelope1 + (1.0f - releaseCoeff1) * inputLevelDb1;

        // Compute gain reduction
        float gainReductionDb1 = computeGain1(envelope1);
        maxGainReduction1 = std::min(maxGainReduction1, gainReductionDb1);

        // Convert to linear gain
        float gainReduction1 = juce::Decibels::decibelsToGain(gainReductionDb1);

        // Apply gain reduction and makeup gain to all channels
        for (int channel = 0; channel < totalNumInputChannels; ++channel)
        {
            float* channelData = buffer.getWritePointer(channel);
            channelData[sample] *= gainReduction1 * makeup1;
        }

        // ========== STAGE 3: Compressor 2 ==========
        // Get maximum input level across all channels (linked stereo compression)
        float maxInputLevel2 = 0.0f;
        for (int channel = 0; channel < totalNumInputChannels; ++channel)
        {
            float inputSample = std::abs(buffer.getSample(channel, sample));
            maxInputLevel2 = std::max(maxInputLevel2, inputSample);
        }

        // Convert to dB
        float inputLevelDb2 = juce::Decibels::gainToDecibels(maxInputLevel2, -96.0f);

        // Apply envelope follower (attack/release)
        float& envelope2 = envelopeState2[0];
        if (inputLevelDb2 > envelope2)
            envelope2 = attackCoeff2 * envelope2 + (1.0f - attackCoeff2) * inputLevelDb2;
        else
            envelope2 = releaseCoeff2 * envelope2 + (1.0f - releaseCoeff2) * inputLevelDb2;

        // Compute gain reduction
        float gainReductionDb2 = computeGain2(envelope2);
        maxGainReduction2 = std::min(maxGainReduction2, gainReductionDb2);

        // Convert to linear gain
        float gainReduction2 = juce::Decibels::decibelsToGain(gainReductionDb2);

        // Apply gain reduction and makeup gain to all channels
        for (int channel = 0; channel < totalNumInputChannels; ++channel)
        {
            float* channelData = buffer.getWritePointer(channel);
            channelData[sample] *= gainReduction2 * makeup2;
        }

        // ========== STAGE 4: Post-EQ ==========
        for (int channel = 0; channel < totalNumInputChannels; ++channel)
        {
            float* channelData = buffer.getWritePointer(channel);
            float sampleVal = channelData[sample];

            // Apply post-EQ filters
            sampleVal = postEqLowFilters[static_cast<size_t>(channel)].processSample(sampleVal);
            sampleVal = postEqMidFilters[static_cast<size_t>(channel)].processSample(sampleVal);
            sampleVal = postEqHighFilters[static_cast<size_t>(channel)].processSample(sampleVal);

            channelData[sample] = sampleVal;
        }
    }

    // Update metering
    currentGainReductionDb1.store(maxGainReduction1);
    currentGainReductionDb2.store(maxGainReduction2);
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
