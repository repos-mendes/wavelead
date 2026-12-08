#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

namespace wavelead
{
    namespace colours
    {
        inline const juce::Colour background { 0xff0b0b16 };
        inline const juce::Colour panel      { 0xff151528 };
        inline const juce::Colour magenta    { 0xffff2a6d };
        inline const juce::Colour cyan       { 0xff05d9e8 };
        inline const juce::Colour purple     { 0xff7700ff };
        inline const juce::Colour text       { 0xffd1f7ff };
        inline const juce::Colour textDim    { 0xff6b6b8f };
    }

    // Tema neon/cyberpunk compartilhado por todos os componentes.
    class WaveLeadLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        WaveLeadLookAndFeel();

        void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                               float sliderPos, float startAngle, float endAngle, juce::Slider&) override;

        // Combo compacto: seta estreita para sobrar espaço ao texto em painéis apertados.
        void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                           int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
        void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
        juce::Font getComboBoxFont (juce::ComboBox&) override;
    };
}
