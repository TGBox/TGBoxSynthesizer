cmake_minimum_required(VERSION 3.22)

project(tgboxsynthesizer VERSION 0.1.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(COPY_PLUGIN_AFTER_BUILD "Copy built plugin to system plugin folder" FALSE)
option(BUILD_TESTING "Build Catch2 unit tests" ON)

include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

set(PLUGIN_FORMATS VST3 Standalone)

# Note: Customize PLUGIN_MANUFACTURER_CODE and PLUGIN_CODE before releasing publicly.
juce_add_plugin(${PROJECT_NAME}
    COMPANY_NAME "Daniel Rösch"
    BUNDLE_ID "com.danielrösch.tgboxsynthesizer"
    IS_SYNTH TRUE    NEEDS_MIDI_INPUT TRUE    NEEDS_MIDI_OUTPUT FALSE    IS_MIDI_EFFECT FALSE    EDITOR_WANTS_KEYBOARD_FOCUS TRUE    COPY_PLUGIN_AFTER_BUILD ${COPY_PLUGIN_AFTER_BUILD}
    PLUGIN_MANUFACTURER_CODE "Manu"
    PLUGIN_CODE "Vst1"
    FORMATS ${PLUGIN_FORMATS}
    PRODUCT_NAME "TGBoxSynthesizer"
)

juce_generate_juce_header(${PROJECT_NAME})

target_sources(${PROJECT_NAME}
    PRIVATE
        source/PluginProcessor.cpp
        source/PluginProcessor.h
        source/PluginEditor.cpp
        source/PluginEditor.h
        source/dsp/SynthVoice.h
)

target_include_directories(${PROJECT_NAME}
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/source"
)

target_compile_definitions(${PROJECT_NAME}
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(${PROJECT_NAME}
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
