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

target_sources(WaveLead PRIVATE
    source/core/PluginProcessor.cpp
    source/core/Parameters.cpp
    source/voice/SynthVoice.cpp
    source/gui/PluginEditor.cpp
    source/gui/lookandfeel/WaveLeadLookAndFeel.cpp)

target_include_directories(WaveLead PRIVATE source)

target_compile_definitions(WaveLead PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(WaveLead
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
