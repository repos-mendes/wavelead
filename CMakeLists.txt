cmake_minimum_required(VERSION 3.22)

project(WaveLead VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---------------------------------------------------------------------------
# Dependências (baixadas automaticamente na primeira configuração)
# ---------------------------------------------------------------------------
include(FetchContent)
set(FETCHCONTENT_QUIET OFF)

FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.9
    GIT_SHALLOW    ON)
FetchContent_MakeAvailable(JUCE)

FetchContent_Declare(clap_juce_extensions
    GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
    GIT_TAG        1a1f724153f7fe9960804b045d8d708f3eb29ac3)
FetchContent_MakeAvailable(clap_juce_extensions)

# ---------------------------------------------------------------------------
# Plugin
# ---------------------------------------------------------------------------
set(WAVELEAD_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND WAVELEAD_FORMATS AU)
elseif(UNIX)
    list(APPEND WAVELEAD_FORMATS LV2)
endif()

juce_add_plugin(WaveLead
    COMPANY_NAME                "WaveLead"
    PRODUCT_NAME                "WaveLead"
    BUNDLE_ID                   "com.wavelead.wavelead"
    PLUGIN_MANUFACTURER_CODE    Wvld
    PLUGIN_CODE                 Wvl1
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Instrument Synth
    AU_MAIN_TYPE                kAudioUnitType_MusicDevice
    LV2URI                      "https://wavelead.dev/plugins/wavelead"
    FORMATS                     ${WAVELEAD_FORMATS})

clap_juce_extensions_plugin(TARGET WaveLead
    CLAP_ID       "com.wavelead.wavelead"
    CLAP_FEATURES instrument synthesizer stereo)

# Motor de áudio em C++ puro (sem JUCE): compartilhado pelo plugin e pelos testes.
add_library(wavelead_engine STATIC
    source/voice/Voice.cpp
    source/voice/SynthEngine.cpp
    source/sequencer/Sequencer.cpp)
target_include_directories(wavelead_engine PUBLIC source)
target_compile_features(wavelead_engine PUBLIC cxx_std_20)
set_target_properties(wavelead_engine PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(NOT MSVC)
    target_compile_options(wavelead_engine PRIVATE -Wall -Wextra -Wshadow -Wconversion -Wno-sign-conversion)
endif()

target_sources(WaveLead PRIVATE
    source/core/PluginProcessor.cpp
    source/core/Parameters.cpp
    source/gui/PluginEditor.cpp
    source/gui/lookandfeel/WaveLeadLookAndFeel.cpp
    source/gui/synth/ParamPanel.cpp
    source/gui/synth/Oscilloscope.cpp
    source/gui/synth/SynthPage.cpp
    source/gui/pianoroll/PianoRollView.cpp
    source/gui/pianoroll/NoteGrid.cpp
    source/gui/pianoroll/RollParts.cpp
    source/sequencer/PatternController.cpp
    source/sequencer/PatternIO.cpp)

target_include_directories(WaveLead PRIVATE source)

target_compile_definitions(WaveLead PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(WaveLead
    PRIVATE
        wavelead_engine
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Testes (Catch2)
# ---------------------------------------------------------------------------
option(WAVELEAD_BUILD_TESTS "Compilar os testes unitários" ON)

if(WAVELEAD_BUILD_TESTS)
    FetchContent_Declare(Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG        v3.7.1
        GIT_SHALLOW    ON)
    FetchContent_MakeAvailable(Catch2)

    add_executable(WaveLeadTests
        tests/DspTests.cpp
        tests/EngineTests.cpp
        tests/SequencerTests.cpp)
    target_link_libraries(WaveLeadTests PRIVATE wavelead_engine Catch2::Catch2WithMain)

    # Testes de interação do piano roll (componentes JUCE reais, eventos sintéticos).
    juce_add_console_app(WaveLeadUITests PRODUCT_NAME "WaveLeadUITests")
    target_sources(WaveLeadUITests PRIVATE
        tests/ui/PianoRollUITests.cpp
        source/gui/pianoroll/PianoRollView.cpp
        source/gui/pianoroll/NoteGrid.cpp
        source/gui/pianoroll/RollParts.cpp
        source/gui/lookandfeel/WaveLeadLookAndFeel.cpp
        source/sequencer/PatternController.cpp
        source/sequencer/PatternIO.cpp)
    target_include_directories(WaveLeadUITests PRIVATE source)
    target_compile_definitions(WaveLeadUITests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(WaveLeadUITests PRIVATE
        wavelead_engine
        Catch2::Catch2
        juce::juce_gui_basics
        juce::juce_audio_basics
        juce::juce_recommended_config_flags)

    enable_testing()
    add_test(NAME WaveLeadTests COMMAND WaveLeadTests)
    add_test(NAME WaveLeadUITests COMMAND WaveLeadUITests)
endif()
