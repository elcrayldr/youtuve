cmake_minimum_required(VERSION 3.22)

project(CRAY_LDR_SAMPLE_GRABBER VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(CRAY_LDR_SAMPLE_GRABBER
    COMPANY_NAME "CRAY LDR"
    BUNDLE_ID "com.crayldr.samplegrabber"
    PLUGIN_MANUFACTURER_CODE CrLd
    PLUGIN_CODE SmG1
    PRODUCT_NAME "CRAY LDR Sample Grabber"
    DESCRIPTION "Audio preview, region selection and export"
    FORMATS VST3
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    VST3_CATEGORIES "Instrument" "Tools"
)

 # The approved Blender rack render is embedded in the plugin, not loaded from disk.
juce_add_binary_data(CRAY_LDR_GUI_ASSETS
    SOURCES
        CRAY_LDR_SAMPLE_GRABBER_RENDERS/CRAY_LDR_SAMPLE_GRABBER_FRONT.png
)

juce_generate_juce_header(CRAY_LDR_SAMPLE_GRABBER)

target_sources(CRAY_LDR_SAMPLE_GRABBER
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
)

target_compile_definitions(CRAY_LDR_SAMPLE_GRABBER
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_USE_MP3AUDIOFORMAT=1
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(CRAY_LDR_SAMPLE_GRABBER
    PRIVATE
        juce::juce_audio_utils
        CRAY_LDR_GUI_ASSETS
        juce::juce_audio_processors
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

if (WIN32)
    target_link_libraries(CRAY_LDR_SAMPLE_GRABBER PRIVATE windowscodecs ole32)
endif()

if (MSVC)
    target_compile_options(CRAY_LDR_SAMPLE_GRABBER PRIVATE /W4 /permissive-)
endif()
