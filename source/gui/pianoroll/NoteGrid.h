#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "gui/pianoroll/RollContext.h"

namespace wavelead
{
    // Área principal de edição de notas.
    //
    // Draw (padrão):  clique no vazio cria nota; arraste move; borda direita redimensiona;
    //                 Ctrl+arraste no vazio seleciona por retângulo; botão direito apaga.
    // Select:         arraste no vazio seleciona; notas movem/redimensionam igual.
    // Erase:          clique/arraste apaga.
    // Shift soma à seleção; Alt desliga o snap durante o arraste.
    class NoteGrid final : public juce::Component
    {
    public:
        explicit NoteGrid (RollContext&);

        void paint (juce::Graphics&) override;
        void mouseMove (const juce::MouseEvent&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;

    private:
        enum class Drag { None, Create, Move, Resize, Marquee, Erase };

        struct Hit
        {
            int index = -1;
            bool edge = false;
        };

        Hit hitTest (juce::Point<float>) const;
        juce::Rectangle<float> noteBounds (const Note&) const;
        void paintBackground (juce::Graphics&) const;
        void beginNoteDrag (Drag, std::uint32_t anchor, juce::Point<float>);
        void dragNotes (const juce::MouseEvent&);
        void eraseAt (juce::Point<float>);
        const Note* findOriginal (std::uint32_t id) const;

        RollContext& ctx;
        Drag drag = Drag::None;
        std::vector<Note> originals;
        std::uint32_t anchorId = 0;
        double grabOffset = 0.0;
        juce::Point<float> marqueeStart, marqueeEnd;
        PatternController::Selection marqueeBase;
    };
}
