#pragma once

#include "PluginProcessor.h"
#include <memory>

//==============================================================================
// Dibuja la curva de volumen y un punto que se mueve con el tempo.
class CurveDisplay : public juce::Component
{
public:
    explicit CurveDisplay (DuckerAudioProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override;

private:
    DuckerAudioProcessor& proc;
};

//==============================================================================
class DuckerAudioProcessorEditor : public juce::AudioProcessorEditor,
                                   private juce::Timer
{
public:
    explicit DuckerAudioProcessorEditor (DuckerAudioProcessor&);
    ~DuckerAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob (juce::Slider& s, juce::Label& l, const juce::String& name, const juce::String& suffix);

    DuckerAudioProcessor& proc;

    CurveDisplay curveDisplay;

    juce::ComboBox rateBox;
    juce::Label rateLabel;

    juce::Slider depthSlider, attackSlider, releaseSlider, curveSlider;
    juce::Label depthLabel, attackLabel, releaseLabel, curveLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    // Los attachments van al final para destruirse primero.
    std::unique_ptr<ComboAttachment> rateAttachment;
    std::unique_ptr<SliderAttachment> depthAttachment, attackAttachment, releaseAttachment, curveAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DuckerAudioProcessorEditor)
};
