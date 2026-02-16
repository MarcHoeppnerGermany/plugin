#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

class AVEVibeBusEditor : public juce::AudioProcessorEditor,
                          private juce::Timer
{
public:
    explicit AVEVibeBusEditor(AVEVibeBusProcessor& processor);
    ~AVEVibeBusEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;

    AVEVibeBusProcessor& processor_;
    std::unique_ptr<juce::Drawable> background_;

    juce::Slider       intensitySlider_;
    juce::ComboBox     styleSelector_;
    juce::ToggleButton adaptiveToggle_{ "Adaptive" };
    juce::ComboBox     morphSpeedSelector_;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>   intensityAttach_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> styleAttach_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   adaptiveAttach_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> morphSpeedAttach_;

    float outputLevelDb_   = -100.0f;
    float gainReductionDb_ = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AVEVibeBusEditor)
};
