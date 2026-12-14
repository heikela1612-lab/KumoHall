cmake_minimum_required(VERSION 3.22)
project(KumoHall VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
endif()

# JUCE is downloaded automatically. To use a local copy:
#   cmake -B build -DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.10
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(KumoHall
    COMPANY_NAME "Kumo Audio"
    BUNDLE_ID "audio.kumo.hall"
    PLUGIN_MANUFACTURER_CODE Kumo
    PLUGIN_CODE Kmh1
    PRODUCT_NAME "Kumo Hall"
    FORMATS VST3
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Fx Reverb
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(KumoHallArt SOURCES
    Resources/cloud_light.jpg
    Resources/cloud_dark.jpg
    Resources/cloud_mask.png)

target_sources(KumoHall PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(KumoHall PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(KumoHall
    PRIVATE
        KumoHallArt
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Optional end-to-end test (processor + editor): cmake -DKUMO_BUILD_TESTS=ON
option(KUMO_BUILD_TESTS "Build the KumoHall test app" OFF)
if(KUMO_BUILD_TESTS)
    juce_add_console_app(KumoHallTest PRODUCT_NAME "KumoHallTest")
    target_sources(KumoHallTest PRIVATE tools/plugin_test.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(KumoHallTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(KumoHallTest PRIVATE KumoHallArt juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
