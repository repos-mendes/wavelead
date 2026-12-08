#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "core/PluginProcessor.h"
#include "gui/lookandfeel/WaveLeadLookAndFeel.h"

namespace wavelead
{
    // Editor provisório da Fase 0. O layout final (piano roll + painéis do synth)
    // entra nas Fases 2 e 3.
    class WaveLeadEditor final : public juce::AudioProcessorEditor
    {
    public:
        explicit WaveLeadEditor (WaveLeadProcessor&);
        ~WaveLeadEditor() override;

        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        struct LabelledKnob
        {
            juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
            juce::Label label;
            std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
        };

        void addKnob (LabelledKnob&, const juce::String& paramId, const juce::String& name);

        WaveLeadProcessor& processor;
        WaveLeadLookAndFeel lookAndFeel;

        LabelledKnob attack, decay, sustain, release, master;
        juce::ComboBox waveBox;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> waveAttachment;
        juce::MidiKeyboardComponent keyboard;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveLeadEditor)
    };
}
