cmake_minimum_required(VERSION 3.22)

project(Ducker VERSION 0.1.0)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

if(APPLE)
    set(DUCKER_FORMATS VST3 AU)
else()
    set(DUCKER_FORMATS VST3)
endif()

juce_add_plugin(Ducker
    COMPANY_NAME "LeonardProdMS"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    PLUGIN_MANUFACTURER_CODE Lpms
    PLUGIN_CODE Dukr
    FORMATS ${DUCKER_FORMATS}
    PRODUCT_NAME "Ducker"
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(Ducker PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h)

target_compile_definitions(Ducker PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Ducker
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)
