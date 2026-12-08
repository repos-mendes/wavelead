#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "gui/pianoroll/RollContext.h"

namespace wavelead
{
    // Teclado vertical à esquerda (clique = pré-escuta).
    class PianoKeys final : public juce::Component
    {
    public:
        explicit PianoKeys (RollContext& c) : ctx (c) {}

        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;

    private:
        RollContext& ctx;
    };

    // Régua de compassos com o cursor de reprodução.
    class RollRuler final : public juce::Component
    {
    public:
        explicit RollRuler (RollContext& c) : ctx (c) {}

        void paint (juce::Graphics&) override;

    private:
        RollContext& ctx;
    };

    // Raia de velocity: arraste para "pintar" a intensidade das notas.
    class VelocityLane final : public juce::Component
    {
    public:
        explicit VelocityLane (RollContext& c) : ctx (c) {}

        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;

    private:
        void applyAt (juce::Point<float>);
        RollContext& ctx;
    };
}
