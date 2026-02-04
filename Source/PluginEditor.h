#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
/**
 * Custom rotary slider with label for the compressor UI
 */
class LabeledSlider : public juce::Component
{
public:
    LabeledSlider(const juce::String& labelText)
    {
        slider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
        addAndMakeVisible(slider);

        label.setText(labelText, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setFont(juce::Font(14.0f, juce::Font::bold));
        addAndMakeVisible(label);
    }

    void resized() override
    {
        auto bounds = getLocalBounds();
        label.setBounds(bounds.removeFromTop(20));
        slider.setBounds(bounds);
    }

    juce::Slider& getSlider() { return slider; }

private:
    juce::Slider slider;
    juce::Label label;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LabeledSlider)
};

//==============================================================================
/**
 * Gain reduction meter component
 */
class GainReductionMeter : public juce::Component, private juce::Timer
{
public:
    GainReductionMeter(SimpleCompressorAudioProcessor& p) : processor(p)
    {
        startTimerHz(30);
    }

    ~GainReductionMeter() override
    {
        stopTimer();
    }

    void paint(juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();

        // Background
        g.setColour(juce::Colours::black);
        g.fillRoundedRectangle(bounds, 4.0f);

        // Border
        g.setColour(juce::Colours::grey);
        g.drawRoundedRectangle(bounds, 4.0f, 1.0f);

        // Meter fill (gain reduction shown from top)
        float gr = std::abs(currentGainReduction);
        float normalizedGr = juce::jmin(gr / 30.0f, 1.0f); // Normalize to 30dB range

        if (normalizedGr > 0.0f)
        {
            auto meterBounds = bounds.reduced(2.0f);
            float meterHeight = meterBounds.getHeight() * normalizedGr;

            juce::ColourGradient gradient(
                juce::Colours::green, meterBounds.getX(), meterBounds.getY(),
                juce::Colours::red, meterBounds.getX(), meterBounds.getBottom(),
                false);
            gradient.addColour(0.5, juce::Colours::yellow);

            g.setGradientFill(gradient);
            g.fillRoundedRectangle(
                meterBounds.getX(),
                meterBounds.getY(),
                meterBounds.getWidth(),
                meterHeight,
                2.0f);
        }

        // Label
        g.setColour(juce::Colours::white);
        g.setFont(10.0f);
        g.drawText("GR", bounds.removeFromBottom(15.0f), juce::Justification::centred);
    }

private:
    void timerCallback() override
    {
        float newGr = processor.getCurrentGainReduction();
        if (std::abs(newGr - currentGainReduction) > 0.1f)
        {
            currentGainReduction = newGr;
            repaint();
        }
    }

    SimpleCompressorAudioProcessor& processor;
    float currentGainReduction = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GainReductionMeter)
};

//==============================================================================
/**
 * Main editor component for the Simple Compressor plugin
 */
class SimpleCompressorAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit SimpleCompressorAudioProcessorEditor(SimpleCompressorAudioProcessor&);
    ~SimpleCompressorAudioProcessorEditor() override;

    //==============================================================================
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    SimpleCompressorAudioProcessor& audioProcessor;

    // UI Components
    LabeledSlider thresholdSlider { "THRESHOLD" };
    LabeledSlider ratioSlider { "RATIO" };
    LabeledSlider attackSlider { "ATTACK" };
    LabeledSlider releaseSlider { "RELEASE" };
    LabeledSlider makeupSlider { "MAKEUP" };
    LabeledSlider kneeSlider { "KNEE" };

    GainReductionMeter gainReductionMeter;

    // Parameter attachments
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> thresholdAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ratioAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attackAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> releaseAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> makeupAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> kneeAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SimpleCompressorAudioProcessorEditor)
};
