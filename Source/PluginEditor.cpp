#include "PluginProcessor.h"
#include "PluginEditor.h"

// Layout (window 680x380, padding 16 -> inner 648x348, y 16..364):
//   title            y 16..46   (30)
//   gap 6
//   selector row     y 52..80   (28): Program label 64 + combo 150,
//                        gap 10, Preset label 50 + combo 170 (= 456),
//                        FREEZE toggle 100, ON toggle 76, slack 16
//                        (456 + 100 + 76 + 16 = 648)
//   gap 10
//   row A            y 90..240  (150): Decay 156 + gap 12 + Room Size 156
//                        + gap 12 + Mix / Output / Width 3 x 104
//                        (156+12+156+12+312 = 648 exactly; each column:
//                        label 20 + slider 130, text boxes 90 or 84 wide
//                        fit the 156 / 104 wide columns)
//   gap 6
//   row B            y 246..344 (98): Pre-Delay / Bass Decay / Damping /
//                        Density / Low Cut / High Cut, 6 x 108 wide
//                        (6*108 = 648 exactly; each: label 18 + slider 80,
//                        text boxes 78 wide fit the 108 wide columns)
//   version label    y 364..378, right-aligned, in the bottom strip below
//                        the content area (ends 344), so it can never
//                        overlap a knob.
RetroVerbQrAudioProcessorEditor::RetroVerbQrAudioProcessorEditor (RetroVerbQrAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    auto& apvts = audioProcessor.getValueTreeState();

    titleLabel.setText ("Retro Verb QR", juce::dontSendNotification);
    titleLabel.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    titleLabel.setColour (juce::Label::textColourId, juce::Colours::whitesmoke);
    titleLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (titleLabel);

    programLabel.setText ("Program", juce::dontSendNotification);
    programLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    programLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (programLabel);
    for (const auto& name : { "Room", "Small Room", "Hall", "Space" })
        programBox.addItem (name, programBox.getNumItems() + 1);
    addAndMakeVisible (programBox);
    programAttachment = std::make_unique<ComboBoxAttachment> (apvts, RetroVerbQrAudioProcessor::programParameterID, programBox);

    presetLabel.setText ("Preset", juce::dontSendNotification);
    presetLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    presetLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (presetLabel);
    presetBox.addItem ("Init", 1);
    presetBox.addItem ("Natural Vocal", 2);
    presetBox.addItem ("Piano Room", 3);
    presetBox.addItem ("Large Hall", 4);
    presetBox.addItem ("Frozen Space", 5);
    addAndMakeVisible (presetBox);
    presetAttachment = std::make_unique<ComboBoxAttachment> (apvts, RetroVerbQrAudioProcessor::presetParameterID, presetBox);

    // Freeze: the QRS signature control. Amber lamp-style toggle.
    freezeToggle.setColour (juce::ToggleButton::textColourId, juce::Colours::whitesmoke);
    freezeToggle.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xffffb84d));
    freezeToggle.setToggleState (apvts.getRawParameterValue (RetroVerbQrAudioProcessor::freezeParameterID)->load() > 0.5f,
                                 juce::dontSendNotification);
    freezeToggle.onClick = [this]
    {
        const bool on = freezeToggle.getToggleState();
        if (auto* param = audioProcessor.getValueTreeState().getParameter (RetroVerbQrAudioProcessor::freezeParameterID))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (on ? 1.0f : 0.0f));
            param->endChangeGesture();
        }
    };
    addAndMakeVisible (freezeToggle);

    powerToggle.setColour (juce::ToggleButton::textColourId, juce::Colours::whitesmoke);
    powerToggle.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xff4da3ff));
    const bool effectOn = apvts.getRawParameterValue (RetroVerbQrAudioProcessor::bypassParameterID)->load() < 0.5f;
    powerToggle.setToggleState (effectOn, juce::dontSendNotification);
    powerToggle.onClick = [this]
    {
        const bool on = powerToggle.getToggleState();
        if (auto* param = audioProcessor.getValueTreeState().getParameter (RetroVerbQrAudioProcessor::bypassParameterID))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (on ? 0.0f : 1.0f));
            param->endChangeGesture();
        }
    };
    addAndMakeVisible (powerToggle);

    setupRotarySlider (decaySlider.slider, decaySlider.label, "Decay", 90, 20);
    setupRotarySlider (roomSizeSlider.slider, roomSizeSlider.label, "Room Size", 90, 20);
    setupRotarySlider (mixSlider.slider, mixSlider.label, "Mix", 84, 20);
    setupRotarySlider (outputSlider.slider, outputSlider.label, "Output", 84, 20);
    setupRotarySlider (widthSlider.slider, widthSlider.label, "Width", 84, 20);
    setupRotarySlider (preDelaySlider.slider, preDelaySlider.label, "Pre-Delay", 78, 16);
    setupRotarySlider (bassDecaySlider.slider, bassDecaySlider.label, "Bass Decay", 78, 16);
    setupRotarySlider (dampingSlider.slider, dampingSlider.label, "Damping", 78, 16);
    setupRotarySlider (densitySlider.slider, densitySlider.label, "Density", 78, 16);
    setupRotarySlider (lowCutSlider.slider, lowCutSlider.label, "Low Cut", 78, 16);
    setupRotarySlider (highCutSlider.slider, highCutSlider.label, "High Cut", 78, 16);

    decayAttachment     = std::make_unique<SliderAttachment> (apvts, RetroVerbQrAudioProcessor::decayParameterID, decaySlider.slider);
    roomSizeAttachment  = std::make_unique<SliderAttachment> (apvts, RetroVerbQrAudioProcessor::roomSizeParameterID, roomSizeSlider.slider);
    mixAttachment       = std::make_unique<SliderAttachment> (apvts, RetroVerbQrAudioProcessor::mixParameterID, mixSlider.slider);
    outputAttachment    = std::make_unique<SliderAttachment> (apvts, RetroVerbQrAudioProcessor::outputParameterID, outputSlider.slider);
    widthAttachment     = std::make_unique<SliderAttachment> (apvts, RetroVerbQrAudioProcessor::widthParameterID, widthSlider.slider);
    preDelayAttachment  = std::make_unique<SliderAttachment> (apvts, RetroVerbQrAudioProcessor::preDelayParameterID, preDelaySlider.slider);
    bassDecayAttachment = std::make_unique<SliderAttachment> (apvts, RetroVerbQrAudioProcessor::bassDecayParameterID, bassDecaySlider.slider);
    dampingAttachment   = std::make_unique<SliderAttachment> (apvts, RetroVerbQrAudioProcessor::dampingParameterID, dampingSlider.slider);
    densityAttachment   = std::make_unique<SliderAttachment> (apvts, RetroVerbQrAudioProcessor::densityParameterID, densitySlider.slider);
    lowCutAttachment    = std::make_unique<SliderAttachment> (apvts, RetroVerbQrAudioProcessor::lowCutParameterID, lowCutSlider.slider);
    highCutAttachment   = std::make_unique<SliderAttachment> (apvts, RetroVerbQrAudioProcessor::highCutParameterID, highCutSlider.slider);

    // Version from the project definition (CMake project VERSION via
    // ProjectInfo), never hard-coded separately.
    versionLabel.setText ("v" + juce::String (ProjectInfo::versionString), juce::dontSendNotification);
    versionLabel.setFont (juce::FontOptions (11.0f));
    versionLabel.setJustificationType (juce::Justification::bottomRight);
    versionLabel.setColour (juce::Label::textColourId, juce::Colours::grey);
    addAndMakeVisible (versionLabel);

    setSize (680, 380);
    startTimerHz (10);
}
RetroVerbQrAudioProcessorEditor::~RetroVerbQrAudioProcessorEditor() { stopTimer(); }

void RetroVerbQrAudioProcessorEditor::setupRotarySlider (juce::Slider& slider, juce::Label& label,
                                                         const juce::String& name, int textBoxWidth, int textBoxHeight)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, textBoxWidth, textBoxHeight);
    slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xff4da3ff));
    slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff3a3a3a));
    slider.setColour (juce::Slider::thumbColourId, juce::Colours::whitesmoke);
    slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::lightgrey);
    addAndMakeVisible (slider);
    label.setText (name, juce::dontSendNotification);
    label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (label);
}

void RetroVerbQrAudioProcessorEditor::timerCallback()
{
    const bool effectOn = audioProcessor.getValueTreeState()
        .getRawParameterValue (RetroVerbQrAudioProcessor::bypassParameterID)->load() < 0.5f;
    if (powerToggle.getToggleState() != effectOn)
        powerToggle.setToggleState (effectOn, juce::dontSendNotification);
    const bool frozen = audioProcessor.getValueTreeState()
        .getRawParameterValue (RetroVerbQrAudioProcessor::freezeParameterID)->load() > 0.5f;
    if (freezeToggle.getToggleState() != frozen)
        freezeToggle.setToggleState (frozen, juce::dontSendNotification);
}

void RetroVerbQrAudioProcessorEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xff202024)); }

void RetroVerbQrAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (16); // 648 x 348, y 16..364

    titleLabel.setBounds (area.removeFromTop (30));
    area.removeFromTop (6);

    auto selectorRow = area.removeFromTop (28);
    powerToggle.setBounds (selectorRow.removeFromRight (76));
    freezeToggle.setBounds (selectorRow.removeFromRight (100));
    programLabel.setBounds (selectorRow.removeFromLeft (64));
    selectorRow.removeFromLeft (6);
    programBox.setBounds (selectorRow.removeFromLeft (150));
    selectorRow.removeFromLeft (10);
    presetLabel.setBounds (selectorRow.removeFromLeft (50));
    selectorRow.removeFromLeft (6);
    presetBox.setBounds (selectorRow.removeFromLeft (170));
    area.removeFromTop (10);

    // Row A (150 high): Decay 156 + gap 12 + Room Size 156 + gap 12 +
    // Mix / Output / Width 3 x 104 (= 648 exactly).
    auto rowA = area.removeFromTop (150);
    {
        auto column = rowA.removeFromLeft (156);
        decaySlider.label.setBounds (column.removeFromTop (20));
        decaySlider.slider.setBounds (column.removeFromTop (130));
    }
    rowA.removeFromLeft (12);
    {
        auto column = rowA.removeFromLeft (156);
        roomSizeSlider.label.setBounds (column.removeFromTop (20));
        roomSizeSlider.slider.setBounds (column.removeFromTop (130));
    }
    rowA.removeFromLeft (12);
    const int knobWidthA = rowA.getWidth() / 3; // 312 / 3 = 104
    for (auto* item : { &mixSlider, &outputSlider, &widthSlider })
    {
        auto column = rowA.removeFromLeft (knobWidthA);
        item->label.setBounds (column.removeFromTop (20));
        item->slider.setBounds (column.removeFromTop (130));
    }
    area.removeFromTop (6);

    // Row B (98 high): 6 knobs across the full width (6 x 108 = 648).
    auto rowB = area.removeFromTop (98);
    const int knobWidthB = rowB.getWidth() / 6; // 648 / 6 = 108
    for (auto* item : { &preDelaySlider, &bassDecaySlider, &dampingSlider, &densitySlider, &lowCutSlider, &highCutSlider })
    {
        auto column = rowB.removeFromLeft (knobWidthB);
        item->label.setBounds (column.removeFromTop (18));
        item->slider.setBounds (column.removeFromTop (80));
    }

    // Bottom-right strip below the content area (content ends at y 344).
    versionLabel.setBounds (getWidth() - 8 - 70, getHeight() - 16, 70, 14);
}
