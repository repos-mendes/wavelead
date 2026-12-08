#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace wavelead
{
    // Painel genérico: cria knobs (parâmetros contínuos/inteiros) ou combos (parâmetros
    // de escolha) a partir de uma lista de IDs, dispostos em grade.
    class ParamPanel final : public juce::Component
    {
    public:
        struct Entry
        {
            juce::String paramId, label;
        };

        ParamPanel (const juce::String& title, juce::AudioProcessorValueTreeState&,
                    const std::vector<Entry>& entries, int columns, juce::Colour accent);

        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        struct Control
        {
            juce::Label label;
            std::unique_ptr<juce::Slider> slider;
            std::unique_ptr<juce::ComboBox> combo;
            std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAttachment;
            std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> comboAttachment;
        };

        juce::String title;
        int columns;
        juce::Colour accent;
        std::vector<std::unique_ptr<Control>> controls;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ParamPanel)
    };
}
