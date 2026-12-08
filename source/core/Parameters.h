#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace wavelead::params
{
    // IDs estáveis: nunca renomear depois de lançado (quebra presets e automação do host).

    // Osciladores: "osc1_wave", "osc2_detune", ...
    inline juce::String osc (int index, const char* suffix) { return "osc" + juce::String (index + 1) + "_" + suffix; }

    inline constexpr auto filterType     = "filter_type";
    inline constexpr auto filterCutoff   = "filter_cutoff";
    inline constexpr auto filterRes      = "filter_res";
    inline constexpr auto filterDrive    = "filter_drive";
    inline constexpr auto filterEnvAmt   = "filter_env";
    inline constexpr auto filterKeytrack = "filter_keytrack";

    inline constexpr auto fenvAttack  = "fenv_attack";
    inline constexpr auto fenvDecay   = "fenv_decay";
    inline constexpr auto fenvSustain = "fenv_sustain";
    inline constexpr auto fenvRelease = "fenv_release";

    inline constexpr auto ampAttack   = "amp_attack";
    inline constexpr auto ampDecay    = "amp_decay";
    inline constexpr auto ampSustain  = "amp_sustain";
    inline constexpr auto ampRelease  = "amp_release";
    inline constexpr auto ampVelocity = "amp_velocity";

    inline constexpr auto voiceMode  = "voice_mode";
    inline constexpr auto polyphony  = "voice_poly";
    inline constexpr auto glideTime  = "glide_time";
    inline constexpr auto bendRange  = "bend_range";
    inline constexpr auto masterGain = "master_gain";

    // Andamento do transporte interno (usado quando o host não fornece tempo).
    inline constexpr auto tempo = "seq_tempo";

    juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
}
