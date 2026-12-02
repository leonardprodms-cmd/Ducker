#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>

// Ducker: volume shaper sincronizado al tempo del DAW (efecto tipo "pumping" / ducking).
class DuckerAudioProcessor : public juce::AudioProcessor
{
public:
    DuckerAudioProcessor();
    ~DuckerAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Ducker"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- Helpers compartidos con el editor ----
    static juce::StringArray getRateNames();
    static double rateToBeats (int index) noexcept;
    static float curveToExponent (float curve) noexcept;
    static float duckEnvelope (float phase, float attackFrac, float releaseFrac, float curveExp) noexcept;

    struct CurveSettings
    {
        float depth = 0.8f;        // 0..1
        float attackFrac = 0.0f;   // fraccion del ciclo
        float releaseFrac = 0.5f;  // fraccion del ciclo
        float curveExp = 1.0f;
    };
    CurveSettings getCurveSettings() const;

    juce::AudioProcessorValueTreeState apvts;

    // Para el editor (solo lectura)
    std::atomic<float> displayPhase { 0.0f };
    std::atomic<float> displayCycleSeconds { 0.5f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    double currentSampleRate = 44100.0;
    double freeRunPpq = 0.0; // se usa cuando el host esta detenido

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DuckerAudioProcessor)
};
