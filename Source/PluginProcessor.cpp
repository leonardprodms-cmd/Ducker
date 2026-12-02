#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>

//==============================================================================
juce::StringArray DuckerAudioProcessor::getRateNames()
{
    return { "1/1 (1 compas)", "1/2", "1/4", "1/8", "1/16" };
}

double DuckerAudioProcessor::rateToBeats (int index) noexcept
{
    // Duracion del ciclo en negras (beats)
    switch (index)
    {
        case 0:  return 4.0;
        case 1:  return 2.0;
        case 2:  return 1.0;
        case 3:  return 0.5;
        case 4:  return 0.25;
        default: return 1.0;
    }
}

float DuckerAudioProcessor::curveToExponent (float curve) noexcept
{
    // curve -1..1  ->  exponente 1/3 .. 3  (0 = lineal)
    return std::pow (3.0f, curve);
}

float DuckerAudioProcessor::duckEnvelope (float phase, float attackFrac, float releaseFrac, float curveExp) noexcept
{
    // Devuelve cuanto "ducking" hay (0 = nada, 1 = maximo) para una fase 0..1 del ciclo.
    if (phase < attackFrac)
        return attackFrac > 0.0f ? phase / attackFrac : 1.0f;

    const float r = (phase - attackFrac) / releaseFrac;
    if (r >= 1.0f)
        return 0.0f;

    return 1.0f - std::pow (r, curveExp);
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout DuckerAudioProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> params;

    params.push_back (std::make_unique<AudioParameterChoice> (
        ParameterID { "rate", 1 }, "Rate", getRateNames(), 2));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "depth", 1 }, "Depth",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 80.0f));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "attack", 1 }, "Attack",
        NormalisableRange<float> (0.5f, 50.0f, 0.01f, 0.5f), 3.0f));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "release", 1 }, "Release",
        NormalisableRange<float> (5.0f, 100.0f, 0.1f), 60.0f));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "curve", 1 }, "Curve",
        NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.0f));

    return { params.begin(), params.end() };
}

//==============================================================================
DuckerAudioProcessor::DuckerAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
}

DuckerAudioProcessor::CurveSettings DuckerAudioProcessor::getCurveSettings() const
{
    CurveSettings s;

    const float depthPct   = apvts.getRawParameterValue ("depth")->load();
    const float attackMs   = apvts.getRawParameterValue ("attack")->load();
    const float releasePct = apvts.getRawParameterValue ("release")->load();
    const float curve      = apvts.getRawParameterValue ("curve")->load();

    const float cycleSec = juce::jmax (0.001f, displayCycleSeconds.load());

    s.depth      = juce::jlimit (0.0f, 1.0f, depthPct * 0.01f);
    s.attackFrac = juce::jlimit (0.0f, 0.5f, (attackMs * 0.001f) / cycleSec);
    s.releaseFrac = juce::jlimit (0.01f, 1.0f - s.attackFrac, releasePct * 0.01f);
    s.curveExp   = curveToExponent (curve);
    return s;
}

//==============================================================================
void DuckerAudioProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate;
    freeRunPpq = 0.0;
}

bool DuckerAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();

    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    return out == layouts.getMainInputChannelSet();
}

void DuckerAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    // ---- Info del DAW ----
    double bpm = 120.0;
    double ppq = 0.0;
    bool havePpq = false;
    bool playing = false;

    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm())
                bpm = *b;

            playing = pos->getIsPlaying();

            if (auto p = pos->getPpqPosition())
            {
                ppq = *p;
                havePpq = true;
            }
        }
    }

    if (bpm < 20.0)
        bpm = 120.0;

    const bool synced = playing && havePpq;
    if (! synced)
        ppq = freeRunPpq; // modo libre para poder probarlo con el DAW detenido

    const int rateIndex = (int) apvts.getRawParameterValue ("rate")->load();
    const double cycleBeats = rateToBeats (rateIndex);
    const double ppqPerSample = bpm / 60.0 / currentSampleRate;
    const double cycleSeconds = cycleBeats * 60.0 / bpm;

    displayCycleSeconds.store ((float) cycleSeconds);

    const auto cs = getCurveSettings();

    // ---- Aplicar la curva de volumen ----
    float lastPhase = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        const double beat = ppq + (double) i * ppqPerSample;
        double phase = beat / cycleBeats;
        phase -= std::floor (phase);
        lastPhase = (float) phase;

        const float env = duckEnvelope (lastPhase, cs.attackFrac, cs.releaseFrac, cs.curveExp);
        const float gain = 1.0f - cs.depth * env;

        for (int ch = 0; ch < numChannels; ++ch)
            buffer.getWritePointer (ch)[i] *= gain;
    }

    displayPhase.store (lastPhase);

    if (! synced)
        freeRunPpq += (double) numSamples * ppqPerSample;
}

//==============================================================================
juce::AudioProcessorEditor* DuckerAudioProcessor::createEditor()
{
    return new DuckerAudioProcessorEditor (*this);
}

void DuckerAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void DuckerAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DuckerAudioProcessor();
}
