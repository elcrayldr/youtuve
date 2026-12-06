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
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(CRAY_LDR_SAMPLE_GRABBER
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

if (MSVC)
    target_compile_options(CRAY_LDR_SAMPLE_GRABBER PRIVATE /W4 /permissive-)
endif()

# Standalone native capture harness. Kept separate from the VST audio callback:
# process-loopback activation and file I/O must never run on the real-time thread.
if (WIN32)
    add_executable(CrayProcessCapture
        NativeCapture/ProcessLoopbackCapture.cpp
    )
    target_compile_definitions(CrayProcessCapture PRIVATE
        WINVER=0x0A00
        _WIN32_WINNT=0x0A00
        NOMINMAX
        WIN32_LEAN_AND_MEAN
    )
    target_link_libraries(CrayProcessCapture PRIVATE
        ole32
        mmdevapi
        uuid
    )
    if (MSVC)
        target_compile_options(CrayProcessCapture PRIVATE /W4 /permissive- /EHsc)
    endif()
endif()
