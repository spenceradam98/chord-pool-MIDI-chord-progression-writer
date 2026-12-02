cmake_minimum_required(VERSION 3.22)

# macOS 11 (Big Sur) on Intel is the minimum; build universal (x86_64 + arm64).
# No -march flags anywhere: the engine is scalar C++ and runs on any x86-64 (no AVX2 needed).
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "macOS architectures")
endif()
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")  # static CRT: no VC++ redist needed
endif()
project(ChordPool VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---- Core engine (no JUCE dependency, unit-testable) ----
add_library(chordpool_engine STATIC
    Source/engine/Theory.cpp
    Source/engine/Progression.cpp
    Source/engine/Voicing.cpp
    Source/engine/Engine.cpp
    Source/engine/Presets.cpp)
target_include_directories(chordpool_engine PUBLIC Source/engine)
set_target_properties(chordpool_engine PROPERTIES POSITION_INDEPENDENT_CODE ON)

option(CHORDPOOL_BUILD_TESTS "Build engine tests" ON)
if(CHORDPOOL_BUILD_TESTS)
    add_executable(chordpool_tests tests/EngineTests.cpp)
    target_link_libraries(chordpool_tests PRIVATE chordpool_engine)
    enable_testing()
    add_test(NAME engine COMMAND chordpool_tests)
endif()

option(CHORDPOOL_BUILD_PLUGIN "Build the JUCE plugin" ON)
if(NOT CHORDPOOL_BUILD_PLUGIN)
    return()
endif()

# ---- JUCE ----
set(JUCE_DIR "" CACHE PATH "Path to a local JUCE checkout (optional)")
if(JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(CHORDPOOL_PLUGIN_SOURCES
    Source/plugin/PluginProcessor.cpp
    Source/plugin/PluginEditor.cpp
    Source/plugin/Themes.cpp)

function(chordpool_configure target)
    target_sources(${target} PRIVATE ${CHORDPOOL_PLUGIN_SOURCES})
    target_compile_definitions(${target} PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)
    target_link_libraries(${target}
        PRIVATE
            chordpool_engine
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
endfunction()

set(CHORDPOOL_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND CHORDPOOL_FORMATS AU)
endif()

# Main build: loads as an instrument with MIDI out in every VST3 host (route its MIDI to
# another track), plus AU on macOS and a standalone app with MIDI in/out device selection
# and a preview keys sound so it is audible on its own.
juce_add_plugin(ChordPool
    COMPANY_NAME "Chord Pool Audio"
    PLUGIN_MANUFACTURER_CODE Cpol
    PLUGIN_CODE Cpl1
    FORMATS ${CHORDPOOL_FORMATS}
    PRODUCT_NAME "Chord Pool"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Generator)
chordpool_configure(ChordPool)

# Logic Pro's MIDI FX slot needs a dedicated AU MIDI-effect ("aumi") build.
if(APPLE)
    juce_add_plugin(ChordPoolMidiFX
        COMPANY_NAME "Chord Pool Audio"
        PLUGIN_MANUFACTURER_CODE Cpol
        PLUGIN_CODE Cplm
        FORMATS AU
        PRODUCT_NAME "Chord Pool MIDI FX"
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT TRUE
        IS_MIDI_EFFECT TRUE
        COPY_PLUGIN_AFTER_BUILD FALSE
        AU_MAIN_TYPE kAudioUnitType_MIDIProcessor)
    chordpool_configure(ChordPoolMidiFX)
endif()

# ---- UI snapshot + plugin smoke test (renders the editor to PNG for docs; not shipped) ----
option(CHORDPOOL_BUILD_SNAPSHOT "Build the UI snapshot / smoke-test tool" OFF)
if(CHORDPOOL_BUILD_SNAPSHOT)
    juce_add_console_app(ChordPoolSnapshot PRODUCT_NAME "ChordPoolSnapshot")
    target_sources(ChordPoolSnapshot PRIVATE tools/Snapshot.cpp ${CHORDPOOL_PLUGIN_SOURCES})
    target_compile_definitions(ChordPoolSnapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JucePlugin_Name="Chord Pool" JucePlugin_IsMidiEffect=0 JUCE_PLUGINHOST_VST3=1 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(ChordPoolSnapshot PRIVATE chordpool_engine juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
