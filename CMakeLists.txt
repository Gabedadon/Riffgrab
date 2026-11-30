cmake_minimum_required(VERSION 3.22)

project(RiffGrab VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE is downloaded automatically the first time you configure the project.
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(RiffGrab
    COMPANY_NAME                 "RiffGrab"
    PRODUCT_NAME                 "RiffGrab"
    PLUGIN_MANUFACTURER_CODE     Rgrb
    PLUGIN_CODE                  Rgp1
    FORMATS                      VST3 Standalone
    VST3_CATEGORIES              Fx Tools
    IS_SYNTH                     FALSE
    NEEDS_MIDI_INPUT             FALSE
    NEEDS_MIDI_OUTPUT            FALSE
    COPY_PLUGIN_AFTER_BUILD      FALSE)

target_sources(RiffGrab PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(RiffGrab PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(RiffGrab
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
