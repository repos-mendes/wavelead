#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "core/PluginProcessor.h"
#include "gui/lookandfeel/WaveLeadLookAndFeel.h"
#include "gui/pianoroll/PianoRollView.h"
#include "gui/synth/SynthPage.h"

namespace wavelead
{
    class WaveLeadEditor final : public juce::AudioProcessorEditor, private juce::Timer
    {
    public:
        explicit WaveLeadEditor (WaveLeadProcessor&);
        ~WaveLeadEditor() override;

        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        enum class Page { Synth, PianoRoll };

        void showPage (Page);
        void togglePlay();
        void timerCallback() override;

        WaveLeadLookAndFeel lookAndFeel; // declarado primeiro: destruído por último
        WaveLeadProcessor& processor;

        juce::TextButton synthTab { "SYNTH" }, rollTab { "PIANO ROLL" };
        juce::TextButton playButton { "PLAY" };
        juce::Slider tempoSlider { juce::Slider::LinearBar, juce::Slider::TextBoxLeft };
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> tempoAttachment;
        juce::Label syncLabel;

        SynthPage synthPage;
        PianoRollView pianoRoll;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveLeadEditor)
    };
}
