#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

class AVEVibeTrackEditor : public juce::AudioProcessorEditor,
                            private juce::Timer
{
public:
    explicit AVEVibeTrackEditor(AVEVibeTrackProcessor& processor);
    ~AVEVibeTrackEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;

    AVEVibeTrackProcessor& processor_;
    std::unique_ptr<juce::Drawable> background_;

    juce::Slider       intensitySlider_;
    juce::Slider       mixSlider_;
    juce::ComboBox     styleSelector_;
    juce::ToggleButton autoGainToggle_{ "Auto Gain" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>   intensityAttach_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>   mixAttach_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> styleAttach_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   autoGainAttach_;

    float outputLevelDb_ = -100.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AVEVibeTrackEditor)
};
