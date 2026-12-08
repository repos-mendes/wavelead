#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "core/PluginProcessor.h"
#include "gui/synth/Oscilloscope.h"
#include "gui/synth/ParamPanel.h"

namespace wavelead
{
    // Aba "SYNTH": painéis de parâmetros, osciloscópio e teclado.
    class SynthPage final : public juce::Component
    {
    public:
        explicit SynthPage (WaveLeadProcessor&);
        void resized() override;

    private:
        std::unique_ptr<ParamPanel> osc1, osc2, filter, filterEnv, ampEnv, voice;
        Oscilloscope scope;
        juce::MidiKeyboardComponent keyboard;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthPage)
    };
}
