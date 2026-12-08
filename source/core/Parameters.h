#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace wavelead::params
{
    // IDs estáveis: nunca renomear depois de lançado (quebra presets e automação do host).
    inline constexpr auto masterGain  = "master_gain";
    inline constexpr auto oscWave     = "osc_wave";
    inline constexpr auto ampAttack   = "amp_attack";
    inline constexpr auto ampDecay    = "amp_decay";
    inline constexpr auto ampSustain  = "amp_sustain";
    inline constexpr auto ampRelease  = "amp_release";

    juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
}
