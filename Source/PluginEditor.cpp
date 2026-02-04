#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
SimpleCompressorAudioProcessorEditor::SimpleCompressorAudioProcessorEditor(SimpleCompressorAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      gainReductionMeter(p)
{
    // Set up the look and feel
    setLookAndFeel(&getLookAndFeel());

    // Add all slider components
    addAndMakeVisible(thresholdSlider);
    addAndMakeVisible(ratioSlider);
    addAndMakeVisible(attackSlider);
    addAndMakeVisible(releaseSlider);
    addAndMakeVisible(makeupSlider);
    addAndMakeVisible(kneeSlider);
    addAndMakeVisible(gainReductionMeter);

    // Create parameter attachments
    auto& apvts = audioProcessor.getAPVTS();

    thresholdAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "threshold", thresholdSlider.getSlider());

    ratioAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "ratio", ratioSlider.getSlider());

    attackAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "attack", attackSlider.getSlider());

    releaseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "release", releaseSlider.getSlider());

    makeupAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "makeup", makeupSlider.getSlider());

    kneeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "knee", kneeSlider.getSlider());

    // Configure slider suffixes for display
    thresholdSlider.getSlider().setTextValueSuffix(" dB");
    ratioSlider.getSlider().setTextValueSuffix(":1");
    attackSlider.getSlider().setTextValueSuffix(" ms");
    releaseSlider.getSlider().setTextValueSuffix(" ms");
    makeupSlider.getSlider().setTextValueSuffix(" dB");
    kneeSlider.getSlider().setTextValueSuffix(" dB");

    // Set editor size
    setSize(550, 300);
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
    g.setFont(juce::Font(24.0f, juce::Font::bold));
    g.drawText("SIMPLE COMPRESSOR", getLocalBounds().removeFromTop(50),
               juce::Justification::centred, true);

    // Decorative line under title
    g.setColour(juce::Colour(100, 100, 120));
    g.drawLine(20.0f, 45.0f, static_cast<float>(getWidth() - 20), 45.0f, 1.0f);

    // Section labels
    g.setFont(juce::Font(12.0f));
    g.setColour(juce::Colours::lightgrey);

    // Dynamics section label
    g.drawText("DYNAMICS", 20, 55, 200, 20, juce::Justification::left);

    // Time section label
    g.drawText("TIME", 225, 55, 100, 20, juce::Justification::left);

    // Output section label
    g.drawText("OUTPUT", 375, 55, 100, 20, juce::Justification::left);
}

void SimpleCompressorAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds();

    // Reserve space for title
    bounds.removeFromTop(70);
    bounds.reduce(15, 10);

    // Calculate slider dimensions
    const int sliderWidth = 80;
    const int sliderHeight = bounds.getHeight() - 20;
    const int spacing = 5;

    // Position sliders from left to right
    int x = bounds.getX();

    // Dynamics section: Threshold, Ratio, Knee
    thresholdSlider.setBounds(x, bounds.getY(), sliderWidth, sliderHeight);
    x += sliderWidth + spacing;

    ratioSlider.setBounds(x, bounds.getY(), sliderWidth, sliderHeight);
    x += sliderWidth + spacing;

    kneeSlider.setBounds(x, bounds.getY(), sliderWidth, sliderHeight);
    x += sliderWidth + spacing + 10; // Extra spacing between sections

    // Time section: Attack, Release
    attackSlider.setBounds(x, bounds.getY(), sliderWidth, sliderHeight);
    x += sliderWidth + spacing;

    releaseSlider.setBounds(x, bounds.getY(), sliderWidth, sliderHeight);
    x += sliderWidth + spacing + 10; // Extra spacing between sections

    // Output section: Makeup and Gain Reduction Meter
    makeupSlider.setBounds(x, bounds.getY(), sliderWidth, sliderHeight);
    x += sliderWidth + spacing;

    // Gain reduction meter
    gainReductionMeter.setBounds(x, bounds.getY() + 20, 30, sliderHeight - 30);
}
