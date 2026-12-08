#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "gui/pianoroll/NoteGrid.h"
#include "gui/pianoroll/RollParts.h"

namespace wavelead
{
    // Piano roll completo: barra de ferramentas, régua, teclas, grade, velocity e scrollbars.
    //
    // Atalhos: Ctrl+Z / Ctrl+Shift+Z / Ctrl+Y, Ctrl+A, Ctrl+C / X / V, Ctrl+B ou Ctrl+D (duplicar),
    // Ctrl+Q (quantizar), Delete, setas (mover / transpor; Shift = oitava), Espaço (play/stop),
    // P / E / D (lápis / seleção / borracha).
    // Roda: rolagem vertical; Shift+roda: horizontal; Ctrl+roda: zoom horizontal; Alt+roda: zoom vertical.
    class PianoRollView final : public juce::Component,
                                private juce::ChangeListener,
                                private juce::ScrollBar::Listener,
                                private juce::Timer
    {
    public:
        struct Callbacks
        {
            std::function<double()> playheadBeat;
            std::function<double()> bpm;
            std::function<void()> togglePlay;
        };

        PianoRollView (PatternController&, juce::MidiKeyboardState&, Callbacks);
        ~PianoRollView() override;

        void paint (juce::Graphics&) override;
        void resized() override;
        bool keyPressed (const juce::KeyPress&) override;
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

        // Acesso ao estado de edição (geometria, ferramenta, snap) — usado pelos testes de UI.
        RollContext& getContext() noexcept { return ctx; }
        NoteGrid& getGrid() noexcept { return grid; }
        VelocityLane& getVelocityLane() noexcept { return velocity; }

    private:
        class DragMidiButton;

        void changeListenerCallback (juce::ChangeBroadcaster*) override;
        void scrollBarMoved (juce::ScrollBar*, double newRangeStart) override;
        void timerCallback() override;

        void setTool (RollTool);
        void viewChanged();
        void clampGeometry();
        void updateScrollbars();
        void refreshToolbar();
        void repaintAll();

        // Operações de edição (cada uma = uma entrada no histórico).
        void transformSelection (const juce::String& name, const std::function<void (Note&)>&);
        void deleteSelection();
        void copySelection();
        void paste();
        void duplicateSelection();
        void quantize();
        void showPresetMenu();
        void importMidi();
        void exportMidi();

        RollContext ctx;
        Callbacks callbacks;

        juce::TextButton drawButton { "DRAW" }, selectButton { "SELECT" }, eraseButton { "ERASE" };
        juce::Label snapLabel { {}, "SNAP" }, lengthLabel { {}, "LENGTH" };
        juce::ComboBox snapBox, lengthBox;
        juce::TextButton undoButton { "UNDO" }, redoButton { "REDO" }, quantizeButton { "QUANTIZE" };
        juce::TextButton presetsButton { "PRESETS" }, importButton { "IMPORT" }, exportButton { "EXPORT" };
        std::unique_ptr<DragMidiButton> dragButton;

        RollRuler ruler { ctx };
        PianoKeys keys { ctx };
        NoteGrid grid { ctx };
        VelocityLane velocity { ctx };
        juce::ScrollBar hScroll { false }, vScroll { true };

        std::unique_ptr<juce::FileChooser> chooser;
        double lastPlayhead = -1.0;
        bool initialScrollDone = false;

        static inline std::vector<Note> clipboard;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PianoRollView)
    };
}
