cmake_minimum_required(VERSION 3.22)

project(ACNA_DUPLIK8 VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if (NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
endif()

set(DUPLIK8_FORMATS VST3 Standalone)

if (APPLE)
    list(APPEND DUPLIK8_FORMATS AU)
endif()

# Prefer the vendored JUCE checkout (works offline); otherwise fetch JUCE 8.0.6.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.6
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

# ---------------------------------------------------------------------------
# DSP core: analysis, capture, engines, modulation, effects.
# No plugin wrapper or GUI dependency, so it can be tested headlessly.
# ---------------------------------------------------------------------------
set(DUPLIK8_CORE_SOURCES
    Source/Plugin/Parameters.cpp
    Source/Core/PitchTracker.cpp
    Source/Core/SpectralAnalyzer.cpp
    Source/Core/AudioCaptureEngine.cpp
    Source/Core/CaptureManager8.cpp
    Source/Core/ModulationEngine.cpp
    Source/Engines/ReconstructEngine.cpp
    Source/Engines/SustainEngine.cpp
    Source/Engines/MutationMatrix.cpp
    Source/Effects/EffectsRack.cpp
)

add_library(DUPLIK8_CORE STATIC ${DUPLIK8_CORE_SOURCES})

target_include_directories(DUPLIK8_CORE PUBLIC Source)

target_compile_definitions(DUPLIK8_CORE PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
)

target_link_libraries(DUPLIK8_CORE
    PUBLIC
        juce::juce_audio_basics
        juce::juce_audio_formats
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

# ---------------------------------------------------------------------------
# Interface sources.
# ---------------------------------------------------------------------------
set(DUPLIK8_UI_SOURCES
    Source/UI/Duplik8LookAndFeel.cpp
    Source/UI/LabeledKnob.cpp
    Source/UI/SpectralDisplay.cpp
    Source/UI/HarmonicOrbit.cpp
    Source/UI/CaptureGrid.cpp
    Source/UI/HeaderBar.cpp
    Source/UI/XYPad.cpp
    Source/UI/EnginePanels.cpp
    Source/UI/MatrixPanel.cpp
    Source/UI/ModulationPanel.cpp
    Source/UI/EffectsPanel.cpp
    Source/UI/PresetPanel.cpp
    Source/UI/MainComponent.cpp
)

# ---------------------------------------------------------------------------
# Plugin: VST3 first, plus a standalone host for auditioning.
# ---------------------------------------------------------------------------
juce_add_plugin(DUPLIK8
    COMPANY_NAME "ACNA Audio"
    BUNDLE_ID "audio.acna.duplik8"
    PLUGIN_MANUFACTURER_CODE Acna
    PLUGIN_CODE AcD8
    FORMATS ${DUPLIK8_FORMATS}
    PRODUCT_NAME "ACNA DUPLIK8"
    PLUGIN_CATEGORY "Instrument"
    VST3_CATEGORIES "Fx;Instrument"
    DESCRIPTION "Dual-engine resynthesis, eight-slot sustain capture and spectral mutation workstation"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD TRUE
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Assets/acna-icon.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Assets/acna-icon.png"
)

target_sources(DUPLIK8 PRIVATE
    Source/Plugin/PluginProcessor.cpp
    Source/Plugin/PluginEditor.cpp
    ${DUPLIK8_UI_SOURCES}
)

target_include_directories(DUPLIK8 PRIVATE Source Source/UI)

target_compile_definitions(DUPLIK8 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_VST3_EMULATE_MIDI_CC_WITH_PARAMETERS=0
)

target_link_libraries(DUPLIK8
    PRIVATE
        DUPLIK8_CORE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_audio_formats
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

# ---------------------------------------------------------------------------
# Tests and headless preview.
# ---------------------------------------------------------------------------
option(DUPLIK8_BUILD_TESTS "Build the DUPLIK8 test and preview executables" ON)

if(DUPLIK8_BUILD_TESTS)
    juce_add_console_app(DUPLIK8_CORE_TESTS PRODUCT_NAME "ACNA DUPLIK8 Core Tests")
    target_sources(DUPLIK8_CORE_TESTS PRIVATE Tests/CoreTests.cpp)
    target_include_directories(DUPLIK8_CORE_TESTS PRIVATE Tests)
    target_link_libraries(DUPLIK8_CORE_TESTS PRIVATE DUPLIK8_CORE)
    target_compile_definitions(DUPLIK8_CORE_TESTS PRIVATE
        JUCE_STANDALONE_APPLICATION=1)

    juce_add_console_app(DUPLIK8_DSP_TESTS PRODUCT_NAME "ACNA DUPLIK8 DSP Tests")
    target_sources(DUPLIK8_DSP_TESTS PRIVATE Tests/DspTests.cpp)
    target_include_directories(DUPLIK8_DSP_TESTS PRIVATE Tests)
    target_link_libraries(DUPLIK8_DSP_TESTS PRIVATE DUPLIK8_CORE)
    target_compile_definitions(DUPLIK8_DSP_TESTS PRIVATE
        JUCE_STANDALONE_APPLICATION=1)

    juce_add_console_app(DUPLIK8_PROCESSOR_TEST PRODUCT_NAME "ACNA DUPLIK8 Processor Test")
    target_sources(DUPLIK8_PROCESSOR_TEST PRIVATE
        Source/Plugin/PluginProcessor.cpp
        Source/Plugin/PluginEditor.cpp
        ${DUPLIK8_UI_SOURCES}
        Tests/ProcessorTest.cpp)
    target_include_directories(DUPLIK8_PROCESSOR_TEST PRIVATE Source Source/UI Tests)
    target_compile_definitions(DUPLIK8_PROCESSOR_TEST PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_STANDALONE_APPLICATION=1
        JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(DUPLIK8_PROCESSOR_TEST PRIVATE
        DUPLIK8_CORE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_audio_formats
        juce::juce_dsp
        juce::juce_gui_extra
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

    juce_add_console_app(DUPLIK8_UI_PREVIEW PRODUCT_NAME "ACNA DUPLIK8 UI Preview")
    target_sources(DUPLIK8_UI_PREVIEW PRIVATE
        Source/Plugin/PluginProcessor.cpp
        Source/Plugin/PluginEditor.cpp
        ${DUPLIK8_UI_SOURCES}
        Tests/UIPreview.cpp)
    target_include_directories(DUPLIK8_UI_PREVIEW PRIVATE Source Source/UI Tests)
    target_compile_definitions(DUPLIK8_UI_PREVIEW PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_STANDALONE_APPLICATION=1
        JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(DUPLIK8_UI_PREVIEW PRIVATE
        DUPLIK8_CORE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_audio_formats
        juce::juce_dsp
        juce::juce_gui_extra
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

    juce_add_console_app(DUPLIK8_VST3_HOST_TEST PRODUCT_NAME "ACNA DUPLIK8 VST3 Host Test")
    target_sources(DUPLIK8_VST3_HOST_TEST PRIVATE Tests/VST3HostTest.cpp)
    target_compile_definitions(DUPLIK8_VST3_HOST_TEST PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_PLUGINHOST_VST3=1)
    target_link_libraries(DUPLIK8_VST3_HOST_TEST PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_audio_formats
        juce::juce_gui_extra
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
endif()
