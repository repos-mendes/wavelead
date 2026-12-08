#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "core/PluginProcessor.h"
#include "gui/lookandfeel/WaveLeadLookAndFeel.h"
#include "gui/synth/Oscilloscope.h"
#include "gui/synth/ParamPanel.h"

namespace wavelead
{
    class WaveLeadEditor final : public juce::AudioProcessorEditor
    {
    public:
        explicit WaveLeadEditor (WaveLeadProcessor&);
        ~WaveLeadEditor() override;

        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        WaveLeadLookAndFeel lookAndFeel; // declarado primeiro: destruído por último

        std::unique_ptr<ParamPanel> osc1, osc2, filter, filterEnv, ampEnv, voice;
        Oscilloscope scope;
        juce::MidiKeyboardComponent keyboard;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveLeadEditor)
    };
}
