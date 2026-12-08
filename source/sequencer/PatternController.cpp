#include "sequencer/PatternController.h"

namespace wavelead
{
    class PatternController::Change final : public juce::UndoableAction
    {
    public:
        Change (PatternController& c, Pattern b, Pattern a)
            : owner (c), before (std::move (b)), after (std::move (a)) {}

        bool perform() override { owner.restore (after); return true; }
        bool undo() override    { owner.restore (before); return true; }
        int getSizeInUnits() override { return static_cast<int> ((before.notes.size() + after.notes.size()) * sizeof (Note)) + 1; }

    private:
        PatternController& owner;
        Pattern before, after;
    };

    PatternController::PatternController (PatternStore& s) : store (s)
    {
        working = *store.get();
        lastId = working.maxId();
        publishedVersion = store.getVersion();
    }

    void PatternController::publish()
    {
        store.publish (working);
        publishedVersion = store.getVersion();
    }

    void PatternController::beginEdit()
    {
        editStart = working;
        editing = true;
    }

    void PatternController::update()
    {
        publish();
        sendSynchronousChangeMessage();
    }

    void PatternController::endEdit (const juce::String& actionName)
    {
        if (! editing)
            return;

        editing = false;
        if (working == editStart)
            return;

        undoManager.beginNewTransaction (actionName);
        undoManager.perform (new Change (*this, editStart, working), actionName);
    }

    void PatternController::apply (const Pattern& newPattern, const juce::String& actionName)
    {
        if (newPattern == working)
            return;

        undoManager.beginNewTransaction (actionName);
        undoManager.perform (new Change (*this, working, newPattern), actionName);
    }

    bool PatternController::undo()
    {
        editing = false;
        return undoManager.undo();
    }

    bool PatternController::redo()
    {
        editing = false;
        return undoManager.redo();
    }

    void PatternController::restore (const Pattern& p)
    {
        working = p;
        lastId = std::max (lastId, working.maxId());
        pruneSelection();
        update();
    }

    void PatternController::setSelection (Selection s)
    {
        selection = std::move (s);
        sendSynchronousChangeMessage();
    }

    void PatternController::selectAll()
    {
        Selection s;
        for (const auto& n : working.notes)
            s.insert (n.id);
        setSelection (std::move (s));
    }

    void PatternController::pruneSelection()
    {
        std::erase_if (selection, [this] (std::uint32_t id) { return working.find (id) == nullptr; });
    }

    void PatternController::pollStore()
    {
        if (store.getVersion() == publishedVersion)
            return;

        working = *store.get();
        publishedVersion = store.getVersion();
        lastId = working.maxId();
        selection.clear();
        editing = false;
        undoManager.clearUndoHistory();
        sendSynchronousChangeMessage();
    }
}
