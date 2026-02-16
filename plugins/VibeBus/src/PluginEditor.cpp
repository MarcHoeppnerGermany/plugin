#include "PluginEditor.h"
#include "BinaryData.h"

AVEVibeBusEditor::AVEVibeBusEditor(AVEVibeBusProcessor& p)
    : AudioProcessorEditor(p), processor_(p)
{
    setSize(460, 540);

    background_ = juce::Drawable::createFromImageData(
        BinaryData::ui_background_svg, BinaryData::ui_background_svgSize);

    intensitySlider_.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    intensitySlider_.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
    intensitySlider_.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xFF5EEAD4));
    addAndMakeVisible(intensitySlider_);

    styleSelector_.addItemList({ "Intimate", "Warm Glow", "Epic Drive", "Analog Soul", "Radiant Air" }, 1);
    styleSelector_.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFF1E293B));
    addAndMakeVisible(styleSelector_);

    adaptiveToggle_.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xFF5EEAD4));
    addAndMakeVisible(adaptiveToggle_);

    morphSpeedSelector_.addItemList({ "Slow", "Normal", "Fast" }, 1);
    morphSpeedSelector_.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFF1E293B));
    addAndMakeVisible(morphSpeedSelector_);

    auto& apvts = processor_.getAPVTS();
    intensityAttach_  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "intensity", intensitySlider_);
    styleAttach_      = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "style", styleSelector_);
    adaptiveAttach_   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "adaptive", adaptiveToggle_);
    morphSpeedAttach_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "morphSpeed", morphSpeedSelector_);

    startTimerHz(30);
}

AVEVibeBusEditor::~AVEVibeBusEditor() { stopTimer(); }

void AVEVibeBusEditor::paint(juce::Graphics& g)
{
    if (background_)
        background_->drawWithin(g, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit, 1.0f);

    auto meterArea = juce::Rectangle<float>(410.0f, 80.0f, 20.0f, 380.0f);
    g.setColour(juce::Colour(0xFF0F172A));
    g.fillRoundedRectangle(meterArea, 4.0f);

    float normLevel = juce::jlimit(0.0f, 1.0f, juce::jmap(outputLevelDb_, -60.0f, 0.0f, 0.0f, 1.0f));
    auto filledMeter = meterArea.withTop(meterArea.getBottom() - meterArea.getHeight() * normLevel);
    g.setColour(normLevel > 0.9f ? juce::Colour(0xFFEF4444) : normLevel > 0.7f ? juce::Colour(0xFFFBBF24) : juce::Colour(0xFF5EEAD4));
    g.fillRoundedRectangle(filledMeter, 4.0f);

    auto grArea = juce::Rectangle<float>(410.0f, 470.0f, 20.0f, 40.0f);
    g.setColour(juce::Colour(0xFF0F172A));
    g.fillRoundedRectangle(grArea, 3.0f);
    float grNorm = juce::jlimit(0.0f, 1.0f, gainReductionDb_ / 6.0f);
    g.setColour(juce::Colour(0xFFF97316));
    g.fillRoundedRectangle(grArea.withTop(grArea.getBottom() - grArea.getHeight() * grNorm), 3.0f);

    g.setColour(juce::Colour(0xFFCBD5E1));
    g.setFont(12.0f);
    g.drawText("OUTPUT", meterArea.withY(60.0f).withHeight(18.0f), juce::Justification::centred);
    g.drawText("GR", grArea.translated(0, -16), juce::Justification::centred);
}

void AVEVibeBusEditor::resized()
{
    auto area = getLocalBounds().reduced(30);
    intensitySlider_.setBounds(area.removeFromTop(220).withSizeKeepingCentre(160, 180).translated(0, 20));
    area.removeFromTop(10);
    styleSelector_.setBounds(area.removeFromTop(30).withSizeKeepingCentre(200, 28));
    area.removeFromTop(15);
    auto row = area.removeFromTop(40);
    adaptiveToggle_.setBounds(row.removeFromLeft(row.getWidth() / 2).withSizeKeepingCentre(120, 30));
    morphSpeedSelector_.setBounds(row.withSizeKeepingCentre(120, 28));
}

void AVEVibeBusEditor::timerCallback()
{
    outputLevelDb_   = processor_.getOutputLevelDb();
    gainReductionDb_ = processor_.getGainReductionDb();
    repaint();
}
