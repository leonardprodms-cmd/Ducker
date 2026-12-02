#include "PluginEditor.h"

namespace
{
    const juce::Colour kBackground (0xff0d1016);
    const juce::Colour kPanel      (0xff14181f);
    const juce::Colour kAccent     (0xff2fd1c5);
}

//==============================================================================
void CurveDisplay::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (2.0f);

    g.setColour (kPanel);
    g.fillRoundedRectangle (b, 8.0f);

    const auto cs = proc.getCurveSettings();

    const float padding = 12.0f;
    const float left = b.getX() + padding;
    const float width = b.getWidth() - 2.0f * padding;
    const float top = b.getY() + padding;
    const float height = b.getHeight() - 2.0f * padding;

    // linea de referencia (100% de volumen)
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawHorizontalLine ((int) top, left, left + width);

    juce::Path curve;
    const int steps = 240;

    for (int i = 0; i <= steps; ++i)
    {
        const float phase = (float) i / (float) steps;
        const float env = DuckerAudioProcessor::duckEnvelope (phase, cs.attackFrac, cs.releaseFrac, cs.curveExp);
        const float gain = 1.0f - cs.depth * env;

        const float x = left + phase * width;
        const float y = top + (1.0f - gain) * height;

        if (i == 0)
            curve.startNewSubPath (x, y);
        else
            curve.lineTo (x, y);
    }

    juce::Path fill (curve);
    fill.lineTo (left + width, top + height);
    fill.lineTo (left, top + height);
    fill.closeSubPath();

    g.setColour (kAccent.withAlpha (0.15f));
    g.fillPath (fill);

    g.setColour (kAccent);
    g.strokePath (curve, juce::PathStrokeType (2.0f));

    // cabezal de reproduccion
    const float phase = proc.displayPhase.load();
    const float env = DuckerAudioProcessor::duckEnvelope (phase, cs.attackFrac, cs.releaseFrac, cs.curveExp);
    const float gain = 1.0f - cs.depth * env;
    const float px = left + phase * width;
    const float py = top + (1.0f - gain) * height;

    g.setColour (juce::Colours::white.withAlpha (0.25f));
    g.drawVerticalLine ((int) px, top, top + height);

    g.setColour (juce::Colours::white);
    g.fillEllipse (px - 4.0f, py - 4.0f, 8.0f, 8.0f);
}

//==============================================================================
DuckerAudioProcessorEditor::DuckerAudioProcessorEditor (DuckerAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), curveDisplay (p)
{
    setSize (560, 380);

    addAndMakeVisible (curveDisplay);

    rateLabel.setText ("Rate", juce::dontSendNotification);
    rateLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (rateLabel);

    rateBox.addItemList (DuckerAudioProcessor::getRateNames(), 1);
    addAndMakeVisible (rateBox);

    setupKnob (depthSlider,   depthLabel,   "Depth",   " %");
    setupKnob (attackSlider,  attackLabel,  "Attack",  " ms");
    setupKnob (releaseSlider, releaseLabel, "Release", " %");
    setupKnob (curveSlider,   curveLabel,   "Curve",   "");

    rateAttachment    = std::make_unique<ComboAttachment>  (proc.apvts, "rate",    rateBox);
    depthAttachment   = std::make_unique<SliderAttachment> (proc.apvts, "depth",   depthSlider);
    attackAttachment  = std::make_unique<SliderAttachment> (proc.apvts, "attack",  attackSlider);
    releaseAttachment = std::make_unique<SliderAttachment> (proc.apvts, "release", releaseSlider);
    curveAttachment   = std::make_unique<SliderAttachment> (proc.apvts, "curve",   curveSlider);

    startTimerHz (30);
}

DuckerAudioProcessorEditor::~DuckerAudioProcessorEditor()
{
    stopTimer();
}

void DuckerAudioProcessorEditor::setupKnob (juce::Slider& s, juce::Label& l,
                                            const juce::String& name, const juce::String& suffix)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
    s.setTextValueSuffix (suffix);
    s.setColour (juce::Slider::rotarySliderFillColourId, kAccent);
    addAndMakeVisible (s);

    l.setText (name, juce::dontSendNotification);
    l.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (l);
}

void DuckerAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBackground);
}

void DuckerAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (16);

    curveDisplay.setBounds (area.removeFromTop (170));
    area.removeFromTop (12);

    auto rateRow = area.removeFromTop (28);
    rateLabel.setBounds (rateRow.removeFromLeft (60));
    rateRow.removeFromLeft (8);
    rateBox.setBounds (rateRow.removeFromLeft (170));

    area.removeFromTop (12);

    const int colWidth = area.getWidth() / 4;

    auto place = [&] (juce::Label& label, juce::Slider& slider)
    {
        auto col = area.removeFromLeft (colWidth).reduced (6, 0);
        label.setBounds (col.removeFromTop (20));
        slider.setBounds (col);
    };

    place (depthLabel, depthSlider);
    place (attackLabel, attackSlider);
    place (releaseLabel, releaseSlider);
    place (curveLabel, curveSlider);
}

void DuckerAudioProcessorEditor::timerCallback()
{
    curveDisplay.repaint();
}
