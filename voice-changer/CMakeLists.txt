cmake_minimum_required(VERSION 3.22)
project(VoiceChanger VERSION 0.1.0)

add_subdirectory(JUCE)

juce_add_plugin(VoiceChanger
    COMPANY_NAME "TuNombre"
    PLUGIN_MANUFACTURER_CODE Tnme
    PLUGIN_CODE Vc01
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Assets/VoiceChangerIcon.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Assets/VoiceChangerIcon.png"
    FORMATS Standalone VST3
    PRODUCT_NAME "Alexounds Voice Changer")

target_sources(VoiceChanger PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h)

target_link_libraries(VoiceChanger PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_formats
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)
