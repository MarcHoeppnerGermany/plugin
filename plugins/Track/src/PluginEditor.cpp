#include "PluginEditor.h"
#include "BinaryData.h"

ASETrackEditor::ASETrackEditor(ASETrackProcessor& p)
    : AudioProcessorEditor(p), processor_(p)
{
    setSize(460, 560);

    background_ = juce::Drawable::createFromImageData(
        BinaryData::ui_background_svg, BinaryData::ui_background_svgSize);

    // Intensity knob
    intensitySlider_.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    intensitySlider_.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
    intensitySlider_.setColour(juce::Slider::rotarySliderFillColourId,
                                juce::Colour(0xFFF97316));
    addAndMakeVisible(intensitySlider_);

    // Mix knob
    mixSlider_.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    mixSlider_.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 50, 18);
    mixSlider_.setColour(juce::Slider::rotarySliderFillColourId,
                          juce::Colour(0xFF94A3B8));
    addAndMakeVisible(mixSlider_);

    // Style selector
    styleSelector_.addItemList({ "Clean", "Tape", "Console", "Tube", "Aggressive" }, 1);
    styleSelector_.setColour(juce::ComboBox::backgroundColourId,
                              juce::Colour(0xFF1E293B));
    addAndMakeVisible(styleSelector_);

    // Auto gain toggle
    autoGainToggle_.setColour(juce::ToggleButton::tickColourId,
                               juce::Colour(0xFFF97316));
    addAndMakeVisible(autoGainToggle_);

    // Attachments
    auto& apvts = processor_.getAPVTS();
    intensityAttach_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "intensity", intensitySlider_);
    mixAttach_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "mix", mixSlider_);
    styleAttach_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        apvts, "style", styleSelector_);
    autoGainAttach_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        apvts, "autoGain", autoGainToggle_);

    startTimerHz(30);
}

ASETrackEditor::~ASETrackEditor()
{
    stopTimer();
}

void ASETrackEditor::paint(juce::Graphics& g)
{
    if (background_)
        background_->drawWithin(g, getLocalBounds().toFloat(),
                                 juce::RectanglePlacement::stretchToFit, 1.0f);

    // Output meter
    auto meterArea = juce::Rectangle<float>(410.0f, 80.0f, 20.0f, 400.0f);
    g.setColour(juce::Colour(0xFF0F172A));
    g.fillRoundedRectangle(meterArea, 4.0f);

    float normLevel = juce::jmap(outputLevelDb_, -60.0f, 0.0f, 0.0f, 1.0f);
    normLevel = juce::jlimit(0.0f, 1.0f, normLevel);
    float meterH = meterArea.getHeight() * normLevel;
    auto filled = meterArea.withTop(meterArea.getBottom() - meterH);

    auto colour = normLevel > 0.9f ? juce::Colour(0xFFEF4444)
                : normLevel > 0.7f ? juce::Colour(0xFFFBBF24)
                : juce::Colour(0xFFF97316);
    g.setColour(colour);
    g.fillRoundedRectangle(filled, 4.0f);

    g.setColour(juce::Colour(0xFFCBD5E1));
    g.setFont(12.0f);
    g.drawText("OUTPUT", meterArea.withY(60.0f).withHeight(18.0f),
               juce::Justification::centred);
}

void ASETrackEditor::resized()
{
    auto area = getLocalBounds().reduced(30);

    // Intensity knob — large
    auto knobRow = area.removeFromTop(200);
    intensitySlider_.setBounds(knobRow.withSizeKeepingCentre(160, 180).translated(0, 10));
    area.removeFromTop(10);

    // Mix knob + Style selector side by side
    auto midRow = area.removeFromTop(100);
    auto leftHalf = midRow.removeFromLeft(midRow.getWidth() / 2);
    mixSlider_.setBounds(leftHalf.withSizeKeepingCentre(90, 100));
    styleSelector_.setBounds(midRow.withSizeKeepingCentre(160, 28));

    area.removeFromTop(15);

    // Auto Gain toggle
    autoGainToggle_.setBounds(area.removeFromTop(30).withSizeKeepingCentre(140, 28));
}

void ASETrackEditor::timerCallback()
{
    outputLevelDb_ = processor_.getOutputLevelDb();
    repaint();
}
