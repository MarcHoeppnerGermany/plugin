#include "PluginEditor.h"
#include "BinaryData.h"

ASEMixBusEditor::ASEMixBusEditor(ASEMixBusProcessor& p)
    : AudioProcessorEditor(p), processor_(p)
{
    setSize(460, 540);

    // Load SVG background
    background_ = juce::Drawable::createFromImageData(
        BinaryData::ui_background_svg, BinaryData::ui_background_svgSize);

    // Intensity knob (main control)
    intensitySlider_.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    intensitySlider_.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
    intensitySlider_.setColour(juce::Slider::rotarySliderFillColourId,
                               juce::Colour(0xFF5EEAD4));
    addAndMakeVisible(intensitySlider_);

    // Style selector
    styleSelector_.addItemList({ "Clean", "Warm", "Punch", "Glue", "Air" }, 1);
    styleSelector_.setColour(juce::ComboBox::backgroundColourId,
                              juce::Colour(0xFF1E293B));
    addAndMakeVisible(styleSelector_);

    // Adaptive toggle
    adaptiveToggle_.setColour(juce::ToggleButton::tickColourId,
                               juce::Colour(0xFF5EEAD4));
    addAndMakeVisible(adaptiveToggle_);

    // Morph time knob
    morphTimeSlider_.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    morphTimeSlider_.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 50, 18);
    morphTimeSlider_.setColour(juce::Slider::rotarySliderFillColourId,
                                juce::Colour(0xFF94A3B8));
    addAndMakeVisible(morphTimeSlider_);

    // Attach parameters
    auto& apvts = processor_.getAPVTS();
    intensityAttach_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "intensity", intensitySlider_);
    styleAttach_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        apvts, "style", styleSelector_);
    adaptiveAttach_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        apvts, "adaptive", adaptiveToggle_);
    morphTimeAttach_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "morphTime", morphTimeSlider_);

    startTimerHz(30);
}

ASEMixBusEditor::~ASEMixBusEditor()
{
    stopTimer();
}

void ASEMixBusEditor::paint(juce::Graphics& g)
{
    // Draw SVG background
    if (background_)
        background_->drawWithin(g, getLocalBounds().toFloat(),
                                 juce::RectanglePlacement::stretchToFit, 1.0f);

    // Output meter (right side)
    auto meterArea = juce::Rectangle<float>(410.0f, 80.0f, 20.0f, 380.0f);
    g.setColour(juce::Colour(0xFF0F172A));
    g.fillRoundedRectangle(meterArea, 4.0f);

    float normLevel = juce::jmap(outputLevelDb_, -60.0f, 0.0f, 0.0f, 1.0f);
    normLevel = juce::jlimit(0.0f, 1.0f, normLevel);
    float meterH = meterArea.getHeight() * normLevel;
    auto filledMeter = meterArea.withTop(meterArea.getBottom() - meterH);

    auto meterColour = normLevel > 0.9f ? juce::Colour(0xFFEF4444)
                     : normLevel > 0.7f ? juce::Colour(0xFFFBBF24)
                     : juce::Colour(0xFF5EEAD4);
    g.setColour(meterColour);
    g.fillRoundedRectangle(filledMeter, 4.0f);

    // GR meter (small bar below output meter)
    auto grArea = juce::Rectangle<float>(410.0f, 470.0f, 20.0f, 40.0f);
    g.setColour(juce::Colour(0xFF0F172A));
    g.fillRoundedRectangle(grArea, 3.0f);
    float grNorm = juce::jlimit(0.0f, 1.0f, gainReductionDb_ / 6.0f);
    auto grFill = grArea.withTop(grArea.getBottom() - grArea.getHeight() * grNorm);
    g.setColour(juce::Colour(0xFFF97316));
    g.fillRoundedRectangle(grFill, 3.0f);

    // Labels
    g.setColour(juce::Colour(0xFFCBD5E1));
    g.setFont(12.0f);
    g.drawText("OUTPUT", meterArea.withY(60.0f).withHeight(18.0f),
               juce::Justification::centred);
    g.drawText("GR", grArea.translated(0, -16), juce::Justification::centred);
}

void ASEMixBusEditor::resized()
{
    auto area = getLocalBounds().reduced(30);

    // Intensity knob — large, centered
    auto knobArea = area.removeFromTop(220);
    intensitySlider_.setBounds(knobArea.withSizeKeepingCentre(160, 180).translated(0, 20));

    area.removeFromTop(10);

    // Style selector
    styleSelector_.setBounds(area.removeFromTop(30).withSizeKeepingCentre(200, 28));
    area.removeFromTop(15);

    // Adaptive toggle + Morph Time side by side
    auto row = area.removeFromTop(80);
    auto leftHalf  = row.removeFromLeft(row.getWidth() / 2);
    adaptiveToggle_.setBounds(leftHalf.withSizeKeepingCentre(120, 30));
    morphTimeSlider_.setBounds(row.withSizeKeepingCentre(80, 80));
}

void ASEMixBusEditor::timerCallback()
{
    outputLevelDb_   = processor_.getOutputLevelDb();
    gainReductionDb_ = processor_.getGainReductionDb();
    repaint();
}
