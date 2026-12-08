#pragma once

#include <set>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>
#include "sequencer/PatternStore.h"

namespace wavelead
{
    // Ponto único de edição do pattern (somente na message thread).
    // Mantém a cópia de trabalho, seleção e histórico de desfazer/refazer,
    // e publica snapshots para a audio thread via PatternStore.
    class PatternController final : public juce::ChangeBroadcaster
    {
    public:
        using Selection = std::set<std::uint32_t>;

        explicit PatternController (PatternStore&);

        const Pattern& pattern() const noexcept { return working; }

        // Edição contínua (ex.: arrastar notas): beginEdit -> mutate()+update()... -> endEdit
        void beginEdit();
        Pattern& mutate() noexcept { return working; }
        void update();
        void endEdit (const juce::String& actionName);

        // Edição pontual com uma única entrada no histórico.
        void apply (const Pattern& newPattern, const juce::String& actionName);

        bool undo();
        bool redo();
        bool canUndo() const { return undoManager.canUndo(); }
        bool canRedo() const { return undoManager.canRedo(); }

        const Selection& getSelection() const noexcept { return selection; }
        bool isSelected (std::uint32_t id) const { return selection.count (id) > 0; }
        void setSelection (Selection);
        void selectAll();

        std::uint32_t newId() noexcept { return ++lastId; }

        // Detecta pattern trocado por fora (estado restaurado pelo host).
        void pollStore();

    private:
        class Change;
        void restore (const Pattern&);
        void publish();
        void pruneSelection();

        PatternStore& store;
        Pattern working, editStart;
        bool editing = false;
        juce::UndoManager undoManager { 0, 200 }; // até 200 ações
        Selection selection;
        std::uint32_t lastId = 0;
        std::uint64_t publishedVersion = 0;
    };
}
