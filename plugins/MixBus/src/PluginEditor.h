#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

class ASEMixBusEditor : public juce::AudioProcessorEditor,
                         private juce::Timer
{
public:
    explicit ASEMixBusEditor(ASEMixBusProcessor& processor);
    ~ASEMixBusEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;

    ASEMixBusProcessor& processor_;

    // SVG background
    std::unique_ptr<juce::Drawable> background_;

    // Controls
    juce::Slider    intensitySlider_;
    juce::ComboBox  styleSelector_;
    juce::ToggleButton adaptiveToggle_{ "Adaptive" };
    juce::Slider    morphTimeSlider_;

    // Parameter attachments
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>  intensityAttach_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> styleAttach_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>  adaptiveAttach_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>  morphTimeAttach_;

    // Metering
    float outputLevelDb_    = -100.0f;
    float gainReductionDb_  = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ASEMixBusEditor)
};
