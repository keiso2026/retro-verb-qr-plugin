#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
juce::NormalisableRange<float> makeLogRange (float minValue, float maxValue, float interval)
{
    return juce::NormalisableRange<float> (
        minValue, maxValue,
        [] (float start, float end, float norm)
        {
            return start * std::pow (end / start, norm);
        },
        [] (float start, float end, float value)
        {
            return std::log (value / start) / std::log (end / start);
        },
        [minValue, maxValue] (float, float, float value)
        {
            return juce::jlimit (minValue, maxValue, value);
        });
}
} // namespace

RetroVerbQrAudioProcessor::RetroVerbQrAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    bypassParameter   = apvts.getRawParameterValue (bypassParameterID);
    programParameter  = apvts.getRawParameterValue (programParameterID);
    roomSizeParameter = apvts.getRawParameterValue (roomSizeParameterID);
    decayParameter    = apvts.getRawParameterValue (decayParameterID);
    preDelayParameter = apvts.getRawParameterValue (preDelayParameterID);
    bassDecayParameter = apvts.getRawParameterValue (bassDecayParameterID);
    dampingParameter  = apvts.getRawParameterValue (dampingParameterID);
    densityParameter  = apvts.getRawParameterValue (densityParameterID);
    lowCutParameter   = apvts.getRawParameterValue (lowCutParameterID);
    highCutParameter  = apvts.getRawParameterValue (highCutParameterID);
    widthParameter    = apvts.getRawParameterValue (widthParameterID);
    mixParameter      = apvts.getRawParameterValue (mixParameterID);
    outputParameter   = apvts.getRawParameterValue (outputParameterID);
    freezeParameter   = apvts.getRawParameterValue (freezeParameterID);
    presetParameter   = apvts.getRawParameterValue (presetParameterID);
}
RetroVerbQrAudioProcessor::~RetroVerbQrAudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout RetroVerbQrAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { bypassParameterID, 1 }, "Bypass", false));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { programParameterID, 1 }, "Program",
        juce::StringArray { "Room", "Small Room", "Hall", "Space" }, 0));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { roomSizeParameterID, 1 }, "Room Size",
        makeLogRange (30.0f, 30000.0f, 1.0f), 1000.0f,
        juce::AudioParameterFloatAttributes().withLabel ("m3")
            .withStringFromValueFunction ([] (float v, int) { return juce::String ((int) std::lround (v)) + " m3"; })));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { decayParameterID, 1 }, "Decay",
        makeLogRange (0.3f, 20.0f, 0.01f), 2.0f,
        juce::AudioParameterFloatAttributes().withLabel ("s")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + " s"; })));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { preDelayParameterID, 1 }, "Pre-Delay",
        juce::NormalisableRange<float> (0.0f, 250.0f, 0.1f), 10.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " ms"; })));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { bassDecayParameterID, 1 }, "Bass Decay",
        juce::NormalisableRange<float> (0.5f, 2.0f, 0.01f), 1.0f,
        juce::AudioParameterFloatAttributes().withLabel ("x")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + " x"; })));
    auto hzAttributes = juce::AudioParameterFloatAttributes().withLabel ("Hz")
        .withStringFromValueFunction ([] (float v, int)
        {
            return v >= 1000.0f ? juce::String (v / 1000.0f, 1) + " kHz"
                                : juce::String ((int) std::lround (v)) + " Hz";
        });
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { dampingParameterID, 1 }, "Damping",
        makeLogRange (2000.0f, 16000.0f, 10.0f), 9000.0f, hzAttributes));
    auto percentAttributes = juce::AudioParameterFloatAttributes().withLabel ("%")
        .withStringFromValueFunction ([] (float v, int) { return juce::String ((int) std::lround (v)) + " %"; });
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { densityParameterID, 1 }, "Density",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 85.0f, percentAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { lowCutParameterID, 1 }, "Low Cut",
        makeLogRange (20.0f, 500.0f, 1.0f), 60.0f, hzAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { highCutParameterID, 1 }, "High Cut",
        makeLogRange (4000.0f, 20000.0f, 10.0f), 15000.0f, hzAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { widthParameterID, 1 }, "Width",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 100.0f, percentAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { mixParameterID, 1 }, "Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 100.0f, percentAttributes));
    auto outRange = juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f);
    outRange.setSkewForCentre (0.0f);
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { outputParameterID, 1 }, "Output", outRange, 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " dB"; })));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { freezeParameterID, 1 }, "Freeze", false));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { presetParameterID, 1 }, "Preset",
        juce::StringArray { "Init", "Natural Vocal", "Piano Room", "Large Hall", "Frozen Space" }, 0));
    return layout;
}

void RetroVerbQrAudioProcessor::setParameterValue (const char* parameterID, float plainValue)
{
    if (auto* param = apvts.getParameter (parameterID))
        param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
}

void RetroVerbQrAudioProcessor::applyPresetIfChanged()
{
    const int preset = (int) presetParameter->load();
    if (lastPreset < 0) { lastPreset = preset; return; }
    if (preset == lastPreset) return;
    lastPreset = preset;
    switch (preset)
    {
        case 0: // Init: reset everything to the defaults (Freeze OFF included)
            setParameterValue (programParameterID, (float) QrReverb::Room);
            setParameterValue (roomSizeParameterID, 1000.0f);
            setParameterValue (decayParameterID, 2.0f);
            setParameterValue (preDelayParameterID, 10.0f);
            setParameterValue (bassDecayParameterID, 1.0f);
            setParameterValue (dampingParameterID, 9000.0f);
            setParameterValue (densityParameterID, 85.0f);
            setParameterValue (lowCutParameterID, 60.0f);
            setParameterValue (highCutParameterID, 15000.0f);
            setParameterValue (widthParameterID, 100.0f);
            setParameterValue (mixParameterID, 100.0f);
            setParameterValue (outputParameterID, 0.0f);
            setParameterValue (freezeParameterID, 0.0f);
            break;
        case 1: // Natural Vocal
            setParameterValue (programParameterID, (float) QrReverb::Room);
            setParameterValue (roomSizeParameterID, 500.0f);
            setParameterValue (decayParameterID, 1.4f);
            break;
        case 2: // Piano Room
            setParameterValue (programParameterID, (float) QrReverb::Room);
            setParameterValue (roomSizeParameterID, 2000.0f);
            setParameterValue (decayParameterID, 2.8f);
            setParameterValue (densityParameterID, 90.0f);
            break;
        case 3: // Large Hall
            setParameterValue (programParameterID, (float) QrReverb::Hall);
            setParameterValue (decayParameterID, 6.0f);
            setParameterValue (bassDecayParameterID, 1.3f);
            break;
        case 4: // Frozen Space: does NOT latch Freeze (SPEC section 6);
                // the user switches Freeze ON manually.
            setParameterValue (programParameterID, (float) QrReverb::Space);
            setParameterValue (decayParameterID, 12.0f);
            break;
        default:
            break;
    }
}

void RetroVerbQrAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    reverb.prepare (sampleRate);

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) juce::jmax (1, samplesPerBlock), 1 };
    const int maxPreDelaySamples = (int) std::ceil (0.25 * sampleRate);
    preDelayLine.setMaximumDelayInSamples (maxPreDelaySamples);
    preDelayLine.prepare (spec);
    preDelayLine.reset();
    preDelayLine.setDelay ((float) (preDelayParameter->load() / 1000.0 * sampleRate));

    for (auto* f : { &lowCutFilterL, &lowCutFilterR })
    {
        f->prepare (spec);
        f->setType (juce::dsp::StateVariableTPTFilterType::highpass);
        f->setResonance (0.7071f);
        f->setCutoffFrequency (lowCutParameter->load());
        f->reset();
    }
    for (auto* f : { &highCutFilterL, &highCutFilterR })
    {
        f->prepare (spec);
        f->setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        f->setResonance (0.7071f);
        f->setCutoffFrequency (highCutParameter->load());
        f->reset();
    }

    smoothedPreDelayMs.reset (sampleRate, 0.03);
    smoothedRoomSize.reset (sampleRate, 0.05);
    smoothedDecay.reset (sampleRate, 0.05);
    smoothedBassDecay.reset (sampleRate, 0.05);
    smoothedDamping.reset (sampleRate, 0.05);
    smoothedDensity.reset (sampleRate, 0.05);
    smoothedLowCut.reset (sampleRate, 0.03);
    smoothedHighCut.reset (sampleRate, 0.03);
    smoothedWidth.reset (sampleRate, 0.02);
    smoothedMix.reset (sampleRate, 0.02);
    smoothedOutputGain.reset (sampleRate, 0.02);
    smoothedBypassGain.reset (sampleRate, 0.04);
    smoothedPreDelayMs.setCurrentAndTargetValue (preDelayParameter->load());
    smoothedRoomSize.setCurrentAndTargetValue (roomSizeParameter->load());
    smoothedDecay.setCurrentAndTargetValue (decayParameter->load());
    smoothedBassDecay.setCurrentAndTargetValue (bassDecayParameter->load());
    smoothedDamping.setCurrentAndTargetValue (dampingParameter->load());
    smoothedDensity.setCurrentAndTargetValue (densityParameter->load());
    smoothedLowCut.setCurrentAndTargetValue (lowCutParameter->load());
    smoothedHighCut.setCurrentAndTargetValue (highCutParameter->load());
    smoothedWidth.setCurrentAndTargetValue (widthParameter->load() / 100.0f);
    smoothedMix.setCurrentAndTargetValue (mixParameter->load() / 100.0f);
    smoothedOutputGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outputParameter->load()));
    smoothedBypassGain.setCurrentAndTargetValue (bypassParameter->load() > 0.5f ? 0.0f : 1.0f);
    reverb.updateParameters ((int) programParameter->load(), roomSizeParameter->load(),
                             decayParameter->load(), dampingParameter->load(),
                             bassDecayParameter->load(), densityParameter->load());
    reverb.setFreeze (freezeParameter->load() > 0.5f);
    lastPreset = -1;
    setLatencySamples (0);
}

void RetroVerbQrAudioProcessor::releaseResources() {}

bool RetroVerbQrAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in  = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    const bool inOk  = in  == juce::AudioChannelSet::mono() || in  == juce::AudioChannelSet::stereo();
    const bool outOk = out == juce::AudioChannelSet::stereo();
    return inOk && outOk;
}

double RetroVerbQrAudioProcessor::getTailLengthSeconds() const
{
    if (freezeParameter->load() > 0.5f)
        return 100.0; // Freeze holds the tail indefinitely (SPEC section 3)
    const float roomScale = 0.6f + 0.4f * std::pow (juce::jlimit (30.0f, 30000.0f, roomSizeParameter->load()) / 1000.0f, 1.0f / 3.0f);
    return (double) (decayParameter->load() * roomScale) + (double) preDelayParameter->load() / 1000.0 + 0.05;
}

void RetroVerbQrAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    for (auto i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    applyPresetIfChanged();

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();
    if (numIn < 1 || numOut < 2) return;

    smoothedRoomSize.setTargetValue (roomSizeParameter->load());
    smoothedDecay.setTargetValue (decayParameter->load());
    smoothedDamping.setTargetValue (dampingParameter->load());
    smoothedBassDecay.setTargetValue (bassDecayParameter->load());
    smoothedDensity.setTargetValue (densityParameter->load());
    smoothedLowCut.setTargetValue (lowCutParameter->load());
    smoothedHighCut.setTargetValue (highCutParameter->load());
    smoothedRoomSize.skip (numSamples);
    smoothedDecay.skip (numSamples);
    smoothedDamping.skip (numSamples);
    smoothedBassDecay.skip (numSamples);
    smoothedDensity.skip (numSamples);
    smoothedLowCut.skip (numSamples);
    smoothedHighCut.skip (numSamples);
    reverb.updateParameters ((int) programParameter->load(),
                             smoothedRoomSize.getCurrentValue(),
                             smoothedDecay.getCurrentValue(),
                             smoothedDamping.getCurrentValue(),
                             smoothedBassDecay.getCurrentValue(),
                             smoothedDensity.getCurrentValue());
    reverb.setFreeze (freezeParameter->load() > 0.5f);
    const float lowCutHz  = smoothedLowCut.getCurrentValue();
    const float highCutHz = smoothedHighCut.getCurrentValue();
    lowCutFilterL.setCutoffFrequency (lowCutHz);
    lowCutFilterR.setCutoffFrequency (lowCutHz);
    highCutFilterL.setCutoffFrequency (highCutHz);
    highCutFilterR.setCutoffFrequency (highCutHz);

    smoothedPreDelayMs.setTargetValue (preDelayParameter->load());
    smoothedWidth.setTargetValue (widthParameter->load() / 100.0f);
    smoothedMix.setTargetValue (mixParameter->load() / 100.0f);
    smoothedOutputGain.setTargetValue (juce::Decibels::decibelsToGain (outputParameter->load()));
    smoothedBypassGain.setTargetValue (bypassParameter->load() > 0.5f ? 0.0f : 1.0f);

    const float* inL = buffer.getReadPointer (0);
    const float* inR = numIn > 1 ? buffer.getReadPointer (1) : inL;
    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getWritePointer (1);

    for (int n = 0; n < numSamples; ++n)
    {
        const float preDelaySamples = (float) (smoothedPreDelayMs.getNextValue() / 1000.0 * currentSampleRate);
        const float width = smoothedWidth.getNextValue();
        const float mix = smoothedMix.getNextValue();
        const float outGain = smoothedOutputGain.getNextValue();
        const float wetAmt = smoothedBypassGain.getNextValue();

        const float dryL = inL[n], dryR = inR[n];

        // The reverb always runs, even while bypassed, so its state stays
        // live and un-bypassing never produces a click or a cold start.
        const float filteredL = lowCutFilterL.processSample (0, dryL);
        const float filteredR = lowCutFilterR.processSample (0, dryR);
        const float tankIn = (filteredL + filteredR) * 0.5f;
        preDelayLine.pushSample (0, tankIn);
        preDelayLine.setDelay (preDelaySamples);
        const float delayed = preDelayLine.popSample (0);

        float wetL = 0.0f, wetR = 0.0f;
        reverb.process (delayed, wetL, wetR);
        wetL = highCutFilterL.processSample (0, wetL);
        wetR = highCutFilterR.processSample (0, wetR);

        const float mid  = (wetL + wetR) * 0.5f;
        const float side = (wetL - wetR) * 0.5f * width;
        wetL = mid + side;
        wetR = mid - side;

        const float processedL = (dryL * (1.0f - mix) + wetL * mix) * outGain;
        const float processedR = (dryR * (1.0f - mix) + wetR * mix) * outGain;

        outL[n] = dryL * (1.0f - wetAmt) + processedL * wetAmt;
        outR[n] = dryR * (1.0f - wetAmt) + processedR * wetAmt;
    }
}

juce::AudioProcessorEditor* RetroVerbQrAudioProcessor::createEditor()
{ return new RetroVerbQrAudioProcessorEditor (*this); }

void RetroVerbQrAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto state = apvts.copyState(); state.isValid())
    {
        std::unique_ptr<juce::XmlElement> xml (state.createXml());
        copyXmlToBinary (*xml, destData);
    }
}
void RetroVerbQrAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
    {
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
        lastPreset = -1;
    }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RetroVerbQrAudioProcessor(); }
