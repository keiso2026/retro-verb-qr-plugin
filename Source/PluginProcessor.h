#pragma once
#include <JuceHeader.h>
#include "QrReverb.h"

// Retro Verb QR - digital room-simulator reverb in the style of the
// classic Quantec QRS (sonic model only; the product name / GUI use
// neither "Quantec" nor "QRS").
// Parameters (APVTS):
//  bypass    bool, false=ON. ~40 ms crossfade, DSP always runs.
//  program   choice Room/Small Room/Hall/Space, default Room. Program
//            sets the tank tuning multipliers in QrReverb.
//  roomSize  30..30000 m3 (log), default 1000. Scales the early
//            reflection spacing and the effective tank decay.
//  decay     0.3..20.0 s (log), default 2.0.
//  preDelay  0..250 ms, default 10.
//  bassDecay 0.5..2.0 x, default 1.0. Low-band decay-time multiplier.
//  damping   2000..16000 Hz (log), default 9000. Feedback lowpass.
//  density   0..100 %, default 85. Diffusion allpass gains.
//  lowCut    20..500 Hz (log), default 60. Input highpass.
//  highCut   4000..20000 Hz (log), default 15000. Wet output lowpass.
//  width     0..100 %, default 100.
//  mix       0..100 %, default 100 (send use, user rule 2026-12-02).
//  output    -24..+12 dB, default 0.
//  freeze    bool, default OFF. Holds the tail indefinitely.
//  preset    choice Init/Natural Vocal/Piano Room/Large Hall/
//            Frozen Space. Changing it sets program + listed parameters
//            (lastPreset pattern, never applied on state load).
//            Frozen Space does NOT latch Freeze.
class RetroVerbQrAudioProcessor final : public juce::AudioProcessor
{
public:
    RetroVerbQrAudioProcessor();
    ~RetroVerbQrAudioProcessor() override;
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    juce::AudioProcessorValueTreeState& getValueTreeState() { return apvts; }
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static constexpr const char* bypassParameterID   = "bypass";
    static constexpr const char* programParameterID  = "program";
    static constexpr const char* roomSizeParameterID = "roomSize";
    static constexpr const char* decayParameterID    = "decay";
    static constexpr const char* preDelayParameterID = "preDelay";
    static constexpr const char* bassDecayParameterID = "bassDecay";
    static constexpr const char* dampingParameterID  = "damping";
    static constexpr const char* densityParameterID  = "density";
    static constexpr const char* lowCutParameterID   = "lowCut";
    static constexpr const char* highCutParameterID  = "highCut";
    static constexpr const char* widthParameterID    = "width";
    static constexpr const char* mixParameterID      = "mix";
    static constexpr const char* outputParameterID   = "output";
    static constexpr const char* freezeParameterID   = "freeze";
    static constexpr const char* presetParameterID   = "preset";
private:
    void applyPresetIfChanged();
    void setParameterValue (const char* parameterID, float plainValue);
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float>* bypassParameter = nullptr;
    std::atomic<float>* programParameter = nullptr;
    std::atomic<float>* roomSizeParameter = nullptr;
    std::atomic<float>* decayParameter = nullptr;
    std::atomic<float>* preDelayParameter = nullptr;
    std::atomic<float>* bassDecayParameter = nullptr;
    std::atomic<float>* dampingParameter = nullptr;
    std::atomic<float>* densityParameter = nullptr;
    std::atomic<float>* lowCutParameter = nullptr;
    std::atomic<float>* highCutParameter = nullptr;
    std::atomic<float>* widthParameter = nullptr;
    std::atomic<float>* mixParameter = nullptr;
    std::atomic<float>* outputParameter = nullptr;
    std::atomic<float>* freezeParameter = nullptr;
    std::atomic<float>* presetParameter = nullptr;
    int lastPreset = -1;

    QrReverb reverb;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> preDelayLine;
    juce::dsp::StateVariableTPTFilter<float> lowCutFilterL, lowCutFilterR;
    juce::dsp::StateVariableTPTFilter<float> highCutFilterL, highCutFilterR;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedPreDelayMs;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedRoomSize, smoothedDecay, smoothedDamping, smoothedBassDecay;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedLowCut, smoothedHighCut;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedDensity, smoothedWidth, smoothedMix, smoothedOutputGain, smoothedBypassGain;
    double currentSampleRate = 44100.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RetroVerbQrAudioProcessor)
};
