#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
class RetroVerbQrAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit RetroVerbQrAudioProcessorEditor (RetroVerbQrAudioProcessor& processor);
    ~RetroVerbQrAudioProcessorEditor() override;
    void paint (juce::Graphics& g) override;
    void resized() override;
private:
    void timerCallback() override;
    void setupRotarySlider (juce::Slider& slider, juce::Label& label,
                            const juce::String& name, int textBoxWidth, int textBoxHeight);
    RetroVerbQrAudioProcessor& audioProcessor;
    juce::Label titleLabel, programLabel, presetLabel, versionLabel;
    juce::ComboBox programBox, presetBox;
    juce::ToggleButton freezeToggle { "FREEZE" };
    juce::ToggleButton powerToggle { "ON" };
    struct SliderWithLabel { juce::Slider slider; juce::Label label; };
    SliderWithLabel decaySlider, roomSizeSlider, mixSlider, outputSlider, widthSlider,
                    preDelaySlider, bassDecaySlider, dampingSlider, densitySlider,
                    lowCutSlider, highCutSlider;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<SliderAttachment> decayAttachment, roomSizeAttachment, mixAttachment,
                                      outputAttachment, widthAttachment, preDelayAttachment,
                                      bassDecayAttachment, dampingAttachment, densityAttachment,
                                      lowCutAttachment, highCutAttachment;
    std::unique_ptr<ComboBoxAttachment> programAttachment, presetAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RetroVerbQrAudioProcessorEditor)
};
