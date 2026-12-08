#pragma once

#include <optional>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_data_structures/juce_data_structures.h>
#include "sequencer/Pattern.h"

namespace wavelead::patternio
{
    inline const juce::Identifier patternTag { "PATTERN" };

    // Estado do plugin (salvo dentro do projeto do DAW).
    juce::ValueTree toValueTree (const Pattern&);
    Pattern fromValueTree (const juce::ValueTree&);

    // Arquivos .mid (import/export e arrastar para o DAW).
    juce::MidiFile toMidiFile (const Pattern&, double bpm);
    bool writeMidiFile (const Pattern&, double bpm, const juce::File&);
    std::optional<Pattern> readMidiFile (const juce::File&);
}
