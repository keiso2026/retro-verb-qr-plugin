cmake_minimum_required(VERSION 3.22)

# Minimum macOS version: 10.13 (High Sierra) on Intel.
# The arm64 (Apple Silicon) slice automatically gets 11.0 as its minimum.
# This must be set before project().
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")

project(RetroVerbQR VERSION 1.0.0)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.10
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(RetroVerbQR
    COMPANY_NAME            "keiso"
    COMPANY_COPYRIGHT       "Copyright (c) 2026 keiso"
    BUNDLE_ID               "com.keiso.retroverbqr"
    PLUGIN_MANUFACTURER_CODE Keis
    PLUGIN_CODE             RVQR
    FORMATS                 VST3 AU Standalone
    PRODUCT_NAME            "Retro Verb QR"
    DESCRIPTION             "Digital room-simulator reverb in the style of a classic room simulation system (unmodulated, with Freeze)"
    IS_SYNTH                FALSE
    NEEDS_MIDI_INPUT        FALSE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES         Fx Reverb
    AU_MAIN_TYPE            kAudioUnitType_Effect
)

juce_generate_juce_header(RetroVerbQR)

target_sources(RetroVerbQR PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)

target_compile_definitions(RetroVerbQR PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(RetroVerbQR
    PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# Optional headless DSP test harness (not part of the shipped plugin build;
# the GitHub workflow does not enable it).
option(RETRO_VERB_QR_BUILD_TESTS "Build the Retro Verb QR DSP test harness" OFF)
if(RETRO_VERB_QR_BUILD_TESTS)
    juce_add_console_app(RetroVerbQRTest PRODUCT_NAME "RetroVerbQRTest" VERSION 1.0.0)
    juce_generate_juce_header(RetroVerbQRTest)
    target_sources(RetroVerbQRTest PRIVATE
        Test/TestMain.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(RetroVerbQRTest PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JucePlugin_Name="Retro Verb QR"
        JucePlugin_Desc="Digital room-simulator reverb"
        JucePlugin_Manufacturer="keiso"
        JucePlugin_ManufacturerCode=0x4b656973
        JucePlugin_PluginCode=0x52565152
        JucePlugin_VersionString="1.0.0")
    target_link_libraries(RetroVerbQRTest
        PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()
