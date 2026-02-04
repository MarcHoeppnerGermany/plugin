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
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 18);
        addAndMakeVisible(slider);

        label.setText(labelText, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setFont(juce::Font(11.0f, juce::Font::bold));
        addAndMakeVisible(label);
    }

    void resized() override
    {
        auto bounds = getLocalBounds();
        label.setBounds(bounds.removeFromTop(16));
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
    GainReductionMeter(SimpleCompressorAudioProcessor& p, int compNum)
        : processor(p), compressorNumber(compNum)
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
        g.fillRoundedRectangle(bounds, 3.0f);

        // Border
        g.setColour(juce::Colours::grey);
        g.drawRoundedRectangle(bounds, 3.0f, 1.0f);

        // Meter fill (gain reduction shown from top)
        float gr = std::abs(currentGainReduction);
        float normalizedGr = juce::jmin(gr / 30.0f, 1.0f);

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
        g.setFont(9.0f);
        g.drawText("GR", bounds.removeFromBottom(12.0f), juce::Justification::centred);
    }

private:
    void timerCallback() override
    {
        float newGr = (compressorNumber == 1) ? processor.getCurrentGainReduction1()
                                               : processor.getCurrentGainReduction2();
        if (std::abs(newGr - currentGainReduction) > 0.1f)
        {
            currentGainReduction = newGr;
            repaint();
        }
    }

    SimpleCompressorAudioProcessor& processor;
    int compressorNumber;
    float currentGainReduction = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GainReductionMeter)
};

//==============================================================================
/**
 * Main editor component for the Simple Compressor plugin with Pre/Post EQ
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

    // ==================== PRE-EQ UI ====================
    LabeledSlider preEqLowGainSlider { "LOW" };
    LabeledSlider preEqLowFreqSlider { "FREQ" };
    LabeledSlider preEqMidGainSlider { "MID" };
    LabeledSlider preEqMidFreqSlider { "FREQ" };
    LabeledSlider preEqMidQSlider { "Q" };
    LabeledSlider preEqHighGainSlider { "HIGH" };
    LabeledSlider preEqHighFreqSlider { "FREQ" };

    // ==================== COMPRESSOR 1 UI ====================
    LabeledSlider threshold1Slider { "THRESH" };
    LabeledSlider ratio1Slider { "RATIO" };
    LabeledSlider attack1Slider { "ATK" };
    LabeledSlider release1Slider { "REL" };
    LabeledSlider makeup1Slider { "GAIN" };
    LabeledSlider knee1Slider { "KNEE" };
    GainReductionMeter gainReductionMeter1;

    // ==================== COMPRESSOR 2 UI ====================
    LabeledSlider threshold2Slider { "THRESH" };
    LabeledSlider ratio2Slider { "RATIO" };
    LabeledSlider attack2Slider { "ATK" };
    LabeledSlider release2Slider { "REL" };
    LabeledSlider makeup2Slider { "GAIN" };
    LabeledSlider knee2Slider { "KNEE" };
    GainReductionMeter gainReductionMeter2;

    // ==================== POST-EQ UI ====================
    LabeledSlider postEqLowGainSlider { "LOW" };
    LabeledSlider postEqLowFreqSlider { "FREQ" };
    LabeledSlider postEqMidGainSlider { "MID" };
    LabeledSlider postEqMidFreqSlider { "FREQ" };
    LabeledSlider postEqMidQSlider { "Q" };
    LabeledSlider postEqHighGainSlider { "HIGH" };
    LabeledSlider postEqHighFreqSlider { "FREQ" };

    // ==================== PRE-EQ ATTACHMENTS ====================
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> preEqLowGainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> preEqLowFreqAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> preEqMidGainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> preEqMidFreqAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> preEqMidQAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> preEqHighGainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> preEqHighFreqAttachment;

    // ==================== COMPRESSOR 1 ATTACHMENTS ====================
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> threshold1Attachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ratio1Attachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attack1Attachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> release1Attachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> makeup1Attachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> knee1Attachment;

    // ==================== COMPRESSOR 2 ATTACHMENTS ====================
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> threshold2Attachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ratio2Attachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attack2Attachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> release2Attachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> makeup2Attachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> knee2Attachment;

    // ==================== POST-EQ ATTACHMENTS ====================
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> postEqLowGainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> postEqLowFreqAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> postEqMidGainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> postEqMidFreqAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> postEqMidQAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> postEqHighGainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> postEqHighFreqAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SimpleCompressorAudioProcessorEditor)
};
