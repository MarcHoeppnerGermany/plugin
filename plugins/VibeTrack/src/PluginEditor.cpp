#include "PluginEditor.h"
#include "BinaryData.h"

AVEVibeTrackEditor::AVEVibeTrackEditor(AVEVibeTrackProcessor& p)
    : AudioProcessorEditor(p), processor_(p)
{
    setSize(460, 560);

    background_ = juce::Drawable::createFromImageData(
        BinaryData::ui_background_svg, BinaryData::ui_background_svgSize);

    intensitySlider_.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    intensitySlider_.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
    intensitySlider_.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xFFF97316));
    addAndMakeVisible(intensitySlider_);

    mixSlider_.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    mixSlider_.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 50, 18);
    mixSlider_.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xFF94A3B8));
    addAndMakeVisible(mixSlider_);

    styleSelector_.addItemList({ "Raw Edge", "Tape Warmth", "Console Depth", "Tube Grit", "Fierce" }, 1);
    styleSelector_.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFF1E293B));
    addAndMakeVisible(styleSelector_);

    autoGainToggle_.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xFFF97316));
    addAndMakeVisible(autoGainToggle_);

    auto& apvts = processor_.getAPVTS();
    intensityAttach_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "intensity", intensitySlider_);
    mixAttach_       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "mix", mixSlider_);
    styleAttach_     = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "style", styleSelector_);
    autoGainAttach_  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "autoGain", autoGainToggle_);

    startTimerHz(30);
}

AVEVibeTrackEditor::~AVEVibeTrackEditor() { stopTimer(); }

void AVEVibeTrackEditor::paint(juce::Graphics& g)
{
    if (background_)
        background_->drawWithin(g, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit, 1.0f);

    auto meterArea = juce::Rectangle<float>(410.0f, 80.0f, 20.0f, 400.0f);
    g.setColour(juce::Colour(0xFF0F172A));
    g.fillRoundedRectangle(meterArea, 4.0f);

    float normLevel = juce::jlimit(0.0f, 1.0f, juce::jmap(outputLevelDb_, -60.0f, 0.0f, 0.0f, 1.0f));
    auto filled = meterArea.withTop(meterArea.getBottom() - meterArea.getHeight() * normLevel);
    g.setColour(normLevel > 0.9f ? juce::Colour(0xFFEF4444) : normLevel > 0.7f ? juce::Colour(0xFFFBBF24) : juce::Colour(0xFFF97316));
    g.fillRoundedRectangle(filled, 4.0f);

    g.setColour(juce::Colour(0xFFCBD5E1));
    g.setFont(12.0f);
    g.drawText("OUTPUT", meterArea.withY(60.0f).withHeight(18.0f), juce::Justification::centred);
}

void AVEVibeTrackEditor::resized()
{
    auto area = getLocalBounds().reduced(30);
    intensitySlider_.setBounds(area.removeFromTop(200).withSizeKeepingCentre(160, 180).translated(0, 10));
    area.removeFromTop(10);

    auto midRow = area.removeFromTop(100);
    mixSlider_.setBounds(midRow.removeFromLeft(midRow.getWidth() / 2).withSizeKeepingCentre(90, 100));
    styleSelector_.setBounds(midRow.withSizeKeepingCentre(160, 28));
    area.removeFromTop(15);

    autoGainToggle_.setBounds(area.removeFromTop(30).withSizeKeepingCentre(140, 28));
}

void AVEVibeTrackEditor::timerCallback()
{
    outputLevelDb_ = processor_.getOutputLevelDb();
    repaint();
}
