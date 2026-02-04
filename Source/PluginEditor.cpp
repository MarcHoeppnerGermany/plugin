#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
SimpleCompressorAudioProcessorEditor::SimpleCompressorAudioProcessorEditor(SimpleCompressorAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      gainReductionMeter1(p, 1),
      gainReductionMeter2(p, 2)
{
    // Set up the look and feel
    setLookAndFeel(&getLookAndFeel());

    // ==================== PRE-EQ ====================
    addAndMakeVisible(preEqLowGainSlider);
    addAndMakeVisible(preEqLowFreqSlider);
    addAndMakeVisible(preEqMidGainSlider);
    addAndMakeVisible(preEqMidFreqSlider);
    addAndMakeVisible(preEqMidQSlider);
    addAndMakeVisible(preEqHighGainSlider);
    addAndMakeVisible(preEqHighFreqSlider);

    // ==================== COMPRESSOR 1 ====================
    addAndMakeVisible(threshold1Slider);
    addAndMakeVisible(ratio1Slider);
    addAndMakeVisible(attack1Slider);
    addAndMakeVisible(release1Slider);
    addAndMakeVisible(makeup1Slider);
    addAndMakeVisible(knee1Slider);
    addAndMakeVisible(gainReductionMeter1);

    // ==================== COMPRESSOR 2 ====================
    addAndMakeVisible(threshold2Slider);
    addAndMakeVisible(ratio2Slider);
    addAndMakeVisible(attack2Slider);
    addAndMakeVisible(release2Slider);
    addAndMakeVisible(makeup2Slider);
    addAndMakeVisible(knee2Slider);
    addAndMakeVisible(gainReductionMeter2);

    // ==================== POST-EQ ====================
    addAndMakeVisible(postEqLowGainSlider);
    addAndMakeVisible(postEqLowFreqSlider);
    addAndMakeVisible(postEqMidGainSlider);
    addAndMakeVisible(postEqMidFreqSlider);
    addAndMakeVisible(postEqMidQSlider);
    addAndMakeVisible(postEqHighGainSlider);
    addAndMakeVisible(postEqHighFreqSlider);

    // Create parameter attachments
    auto& apvts = audioProcessor.getAPVTS();

    // Pre-EQ attachments
    preEqLowGainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "preEqLowGain", preEqLowGainSlider.getSlider());
    preEqLowFreqAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "preEqLowFreq", preEqLowFreqSlider.getSlider());
    preEqMidGainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "preEqMidGain", preEqMidGainSlider.getSlider());
    preEqMidFreqAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "preEqMidFreq", preEqMidFreqSlider.getSlider());
    preEqMidQAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "preEqMidQ", preEqMidQSlider.getSlider());
    preEqHighGainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "preEqHighGain", preEqHighGainSlider.getSlider());
    preEqHighFreqAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "preEqHighFreq", preEqHighFreqSlider.getSlider());

    // Compressor 1 attachments
    threshold1Attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "threshold1", threshold1Slider.getSlider());
    ratio1Attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "ratio1", ratio1Slider.getSlider());
    attack1Attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "attack1", attack1Slider.getSlider());
    release1Attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "release1", release1Slider.getSlider());
    makeup1Attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "makeup1", makeup1Slider.getSlider());
    knee1Attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "knee1", knee1Slider.getSlider());

    // Compressor 2 attachments
    threshold2Attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "threshold2", threshold2Slider.getSlider());
    ratio2Attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "ratio2", ratio2Slider.getSlider());
    attack2Attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "attack2", attack2Slider.getSlider());
    release2Attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "release2", release2Slider.getSlider());
    makeup2Attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "makeup2", makeup2Slider.getSlider());
    knee2Attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "knee2", knee2Slider.getSlider());

    // Post-EQ attachments
    postEqLowGainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "postEqLowGain", postEqLowGainSlider.getSlider());
    postEqLowFreqAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "postEqLowFreq", postEqLowFreqSlider.getSlider());
    postEqMidGainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "postEqMidGain", postEqMidGainSlider.getSlider());
    postEqMidFreqAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "postEqMidFreq", postEqMidFreqSlider.getSlider());
    postEqMidQAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "postEqMidQ", postEqMidQSlider.getSlider());
    postEqHighGainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "postEqHighGain", postEqHighGainSlider.getSlider());
    postEqHighFreqAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "postEqHighFreq", postEqHighFreqSlider.getSlider());

    // Configure slider suffixes for display
    // Pre-EQ
    preEqLowGainSlider.getSlider().setTextValueSuffix(" dB");
    preEqLowFreqSlider.getSlider().setTextValueSuffix(" Hz");
    preEqMidGainSlider.getSlider().setTextValueSuffix(" dB");
    preEqMidFreqSlider.getSlider().setTextValueSuffix(" Hz");
    preEqHighGainSlider.getSlider().setTextValueSuffix(" dB");
    preEqHighFreqSlider.getSlider().setTextValueSuffix(" Hz");

    // Compressor 1
    threshold1Slider.getSlider().setTextValueSuffix(" dB");
    ratio1Slider.getSlider().setTextValueSuffix(":1");
    attack1Slider.getSlider().setTextValueSuffix(" ms");
    release1Slider.getSlider().setTextValueSuffix(" ms");
    makeup1Slider.getSlider().setTextValueSuffix(" dB");
    knee1Slider.getSlider().setTextValueSuffix(" dB");

    // Compressor 2
    threshold2Slider.getSlider().setTextValueSuffix(" dB");
    ratio2Slider.getSlider().setTextValueSuffix(":1");
    attack2Slider.getSlider().setTextValueSuffix(" ms");
    release2Slider.getSlider().setTextValueSuffix(" ms");
    makeup2Slider.getSlider().setTextValueSuffix(" dB");
    knee2Slider.getSlider().setTextValueSuffix(" dB");

    // Post-EQ
    postEqLowGainSlider.getSlider().setTextValueSuffix(" dB");
    postEqLowFreqSlider.getSlider().setTextValueSuffix(" Hz");
    postEqMidGainSlider.getSlider().setTextValueSuffix(" dB");
    postEqMidFreqSlider.getSlider().setTextValueSuffix(" Hz");
    postEqHighGainSlider.getSlider().setTextValueSuffix(" dB");
    postEqHighFreqSlider.getSlider().setTextValueSuffix(" Hz");

    // Set editor size - wider to accommodate all controls
    setSize(1000, 500);
    setResizable(false, false);
}

SimpleCompressorAudioProcessorEditor::~SimpleCompressorAudioProcessorEditor()
{
}

//==============================================================================
void SimpleCompressorAudioProcessorEditor::paint(juce::Graphics& g)
{
    // Background gradient
    juce::ColourGradient gradient(
        juce::Colour(40, 40, 50), 0.0f, 0.0f,
        juce::Colour(25, 25, 35), 0.0f, static_cast<float>(getHeight()),
        false);
    g.setGradientFill(gradient);
    g.fillAll();

    // Title
    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(22.0f, juce::Font::bold));
    g.drawText("VINTAGE CHANNEL STRIP", getLocalBounds().removeFromTop(40),
               juce::Justification::centred, true);

    // Decorative line under title
    g.setColour(juce::Colour(100, 100, 120));
    g.drawLine(20.0f, 38.0f, static_cast<float>(getWidth() - 20), 38.0f, 1.0f);

    // Section backgrounds and labels
    g.setFont(juce::Font(13.0f, juce::Font::bold));

    const int sectionY = 45;
    const int sectionHeight = getHeight() - sectionY - 10;

    // Pre-EQ section background
    g.setColour(juce::Colour(45, 50, 60));
    g.fillRoundedRectangle(10.0f, static_cast<float>(sectionY), 200.0f, static_cast<float>(sectionHeight), 6.0f);
    g.setColour(juce::Colours::cyan.withAlpha(0.8f));
    g.drawText("PRE-EQ", 10, sectionY + 5, 200, 20, juce::Justification::centred);

    // Compressor 1 section background
    g.setColour(juce::Colour(50, 45, 55));
    g.fillRoundedRectangle(220.0f, static_cast<float>(sectionY), 260.0f, static_cast<float>(sectionHeight), 6.0f);
    g.setColour(juce::Colours::orange.withAlpha(0.8f));
    g.drawText("COMPRESSOR 1", 220, sectionY + 5, 260, 20, juce::Justification::centred);

    // Compressor 2 section background
    g.setColour(juce::Colour(55, 45, 50));
    g.fillRoundedRectangle(490.0f, static_cast<float>(sectionY), 260.0f, static_cast<float>(sectionHeight), 6.0f);
    g.setColour(juce::Colours::red.withAlpha(0.8f));
    g.drawText("COMPRESSOR 2", 490, sectionY + 5, 260, 20, juce::Justification::centred);

    // Post-EQ section background
    g.setColour(juce::Colour(45, 55, 50));
    g.fillRoundedRectangle(760.0f, static_cast<float>(sectionY), 230.0f, static_cast<float>(sectionHeight), 6.0f);
    g.setColour(juce::Colours::lime.withAlpha(0.8f));
    g.drawText("POST-EQ", 760, sectionY + 5, 230, 20, juce::Justification::centred);

    // Signal flow arrows
    g.setColour(juce::Colours::white.withAlpha(0.5f));
    g.setFont(juce::Font(16.0f));
    g.drawText(">", 210, sectionY + sectionHeight / 2 - 10, 10, 20, juce::Justification::centred);
    g.drawText(">", 480, sectionY + sectionHeight / 2 - 10, 10, 20, juce::Justification::centred);
    g.drawText(">", 750, sectionY + sectionHeight / 2 - 10, 10, 20, juce::Justification::centred);
}

void SimpleCompressorAudioProcessorEditor::resized()
{
    const int sectionY = 70;
    const int sliderWidth = 55;
    const int sliderHeight = 90;
    const int rowSpacing = 10;
    const int meterWidth = 25;

    // ==================== PRE-EQ LAYOUT ====================
    // Two rows: Low/Mid/High gain on top, Freq controls below
    int preEqX = 20;
    int row1Y = sectionY;
    int row2Y = sectionY + sliderHeight + rowSpacing;

    // Row 1: Gain controls
    preEqLowGainSlider.setBounds(preEqX, row1Y, sliderWidth, sliderHeight);
    preEqMidGainSlider.setBounds(preEqX + sliderWidth + 5, row1Y, sliderWidth, sliderHeight);
    preEqHighGainSlider.setBounds(preEqX + (sliderWidth + 5) * 2, row1Y, sliderWidth, sliderHeight);

    // Row 2: Freq controls
    preEqLowFreqSlider.setBounds(preEqX, row2Y, sliderWidth, sliderHeight);
    preEqMidFreqSlider.setBounds(preEqX + sliderWidth + 5, row2Y, sliderWidth, sliderHeight);
    preEqMidQSlider.setBounds(preEqX + (sliderWidth + 5) * 2, row2Y, sliderWidth, sliderHeight);

    // Row 3: High freq
    int row3Y = row2Y + sliderHeight + rowSpacing;
    preEqHighFreqSlider.setBounds(preEqX + sliderWidth + 5, row3Y, sliderWidth, sliderHeight);

    // ==================== COMPRESSOR 1 LAYOUT ====================
    int comp1X = 230;

    // Row 1: Threshold, Ratio, Knee
    threshold1Slider.setBounds(comp1X, row1Y, sliderWidth, sliderHeight);
    ratio1Slider.setBounds(comp1X + sliderWidth + 5, row1Y, sliderWidth, sliderHeight);
    knee1Slider.setBounds(comp1X + (sliderWidth + 5) * 2, row1Y, sliderWidth, sliderHeight);

    // Row 2: Attack, Release, Makeup
    attack1Slider.setBounds(comp1X, row2Y, sliderWidth, sliderHeight);
    release1Slider.setBounds(comp1X + sliderWidth + 5, row2Y, sliderWidth, sliderHeight);
    makeup1Slider.setBounds(comp1X + (sliderWidth + 5) * 2, row2Y, sliderWidth, sliderHeight);

    // Gain reduction meter
    gainReductionMeter1.setBounds(comp1X + (sliderWidth + 5) * 3 + 10, row1Y, meterWidth, sliderHeight * 2 + rowSpacing);

    // ==================== COMPRESSOR 2 LAYOUT ====================
    int comp2X = 500;

    // Row 1: Threshold, Ratio, Knee
    threshold2Slider.setBounds(comp2X, row1Y, sliderWidth, sliderHeight);
    ratio2Slider.setBounds(comp2X + sliderWidth + 5, row1Y, sliderWidth, sliderHeight);
    knee2Slider.setBounds(comp2X + (sliderWidth + 5) * 2, row1Y, sliderWidth, sliderHeight);

    // Row 2: Attack, Release, Makeup
    attack2Slider.setBounds(comp2X, row2Y, sliderWidth, sliderHeight);
    release2Slider.setBounds(comp2X + sliderWidth + 5, row2Y, sliderWidth, sliderHeight);
    makeup2Slider.setBounds(comp2X + (sliderWidth + 5) * 2, row2Y, sliderWidth, sliderHeight);

    // Gain reduction meter
    gainReductionMeter2.setBounds(comp2X + (sliderWidth + 5) * 3 + 10, row1Y, meterWidth, sliderHeight * 2 + rowSpacing);

    // ==================== POST-EQ LAYOUT ====================
    int postEqX = 770;

    // Row 1: Gain controls
    postEqLowGainSlider.setBounds(postEqX, row1Y, sliderWidth, sliderHeight);
    postEqMidGainSlider.setBounds(postEqX + sliderWidth + 5, row1Y, sliderWidth, sliderHeight);
    postEqHighGainSlider.setBounds(postEqX + (sliderWidth + 5) * 2, row1Y, sliderWidth, sliderHeight);

    // Row 2: Freq controls
    postEqLowFreqSlider.setBounds(postEqX, row2Y, sliderWidth, sliderHeight);
    postEqMidFreqSlider.setBounds(postEqX + sliderWidth + 5, row2Y, sliderWidth, sliderHeight);
    postEqMidQSlider.setBounds(postEqX + (sliderWidth + 5) * 2, row2Y, sliderWidth, sliderHeight);

    // Row 3: High freq
    postEqHighFreqSlider.setBounds(postEqX + sliderWidth + 5, row3Y, sliderWidth, sliderHeight);
}
