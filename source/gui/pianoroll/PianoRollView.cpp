#include "gui/pianoroll/PianoRollView.h"
#include "gui/lookandfeel/WaveLeadLookAndFeel.h"
#include "sequencer/PatternIO.h"
#include "sequencer/PatternPresets.h"

namespace wavelead
{
    namespace
    {
        constexpr int toolbarHeight = 34;
        constexpr int rulerHeight   = 24;
        constexpr int keysWidth     = 60;
        constexpr int scrollSize    = 12;
        constexpr int velocityHeight = 72;

        constexpr int lengthOptions[] = { 1, 2, 4, 8, 16, 32, 64 }; // compassos

    }

    // ------------------------------------------------------------------ arrastar MIDI para o DAW

    class PianoRollView::DragMidiButton final : public juce::Component
    {
    public:
        DragMidiButton (PatternController& c, std::function<double()> b) : controller (c), bpm (std::move (b))
        {
            setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        }

        void paint (juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat().reduced (1.0f);
            g.setColour (colours::magenta.withAlpha (isMouseOverOrDragging() ? 0.35f : 0.18f));
            g.fillRoundedRectangle (r, 4.0f);
            g.setColour (colours::magenta);
            g.drawRoundedRectangle (r, 4.0f, 1.2f);
            g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
            g.drawText ("DRAG MIDI >>", r, juce::Justification::centred);
        }

        void mouseEnter (const juce::MouseEvent&) override { repaint(); }
        void mouseExit (const juce::MouseEvent&) override  { repaint(); }
        void mouseDown (const juce::MouseEvent&) override  { started = false; }

        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (started || e.getDistanceFromDragStart() < 6)
                return;

            started = true;
            const auto file = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                  .getChildFile ("WaveLead Pattern.mid");

            if (patternio::writeMidiFile (controller.pattern(), bpm ? bpm() : 120.0, file))
                juce::DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this);
        }

    private:
        PatternController& controller;
        std::function<double()> bpm;
        bool started = false;
    };

    // ------------------------------------------------------------------ construção

    PianoRollView::PianoRollView (PatternController& controller, juce::MidiKeyboardState& keyboard, Callbacks cb)
        : ctx (controller, keyboard), callbacks (std::move (cb))
    {
        ctx.viewChanged  = [this] { viewChanged(); };
        ctx.playheadBeat = callbacks.playheadBeat;

        setWantsKeyboardFocus (true);

        for (auto* b : { &drawButton, &selectButton, &eraseButton })
        {
            b->setClickingTogglesState (true);
            b->setRadioGroupId (0x5e1);
            addAndMakeVisible (*b);
        }
        drawButton.onClick   = [this] { setTool (RollTool::Draw); };
        selectButton.onClick = [this] { setTool (RollTool::Select); };
        eraseButton.onClick  = [this] { setTool (RollTool::Erase); };
        drawButton.setToggleState (true, juce::dontSendNotification);

        for (auto* l : { &snapLabel, &lengthLabel })
        {
            l->setFont (juce::FontOptions (11.0f, juce::Font::bold));
            l->setColour (juce::Label::textColourId, colours::cyan);
            l->setJustificationType (juce::Justification::centredRight);
            addAndMakeVisible (*l);
        }

        for (int i = 0; i < static_cast<int> (std::size (snapOptions)); ++i)
            snapBox.addItem (snapOptions[i].name, i + 1);
        snapBox.setSelectedId (defaultSnapIndex + 1, juce::dontSendNotification);
        snapBox.onChange = [this]
        {
            ctx.snap = snapOptions[snapBox.getSelectedId() - 1].beats;
            if (ctx.snap > 0.0)
                ctx.lastLength = ctx.snap;
            grid.repaint();
        };
        addAndMakeVisible (snapBox);

        for (int bars : lengthOptions)
            lengthBox.addItem (juce::String (bars) + (bars == 1 ? " bar" : " bars"), bars);
        lengthBox.onChange = [this]
        {
            if (const int bars = lengthBox.getSelectedId(); bars > 0)
            {
                auto p = ctx.controller.pattern();
                p.lengthBeats = bars * 4.0;
                ctx.controller.apply (p, "Change pattern length");
            }
        };
        addAndMakeVisible (lengthBox);

        undoButton.onClick     = [this] { ctx.controller.undo(); };
        redoButton.onClick     = [this] { ctx.controller.redo(); };
        quantizeButton.onClick = [this] { quantize(); };
        presetsButton.onClick  = [this] { showPresetMenu(); };
        importButton.onClick   = [this] { importMidi(); };
        exportButton.onClick   = [this] { exportMidi(); };

        for (auto* b : { &undoButton, &redoButton, &quantizeButton, &presetsButton, &importButton, &exportButton })
            addAndMakeVisible (*b);

        dragButton = std::make_unique<DragMidiButton> (ctx.controller, callbacks.bpm);
        addAndMakeVisible (*dragButton);

        for (auto* c : std::initializer_list<juce::Component*> { &ruler, &keys, &grid, &velocity })
            addAndMakeVisible (c);

        for (auto* s : { &hScroll, &vScroll })
        {
            s->setAutoHide (false);
            s->addListener (this);
            s->setColour (juce::ScrollBar::thumbColourId, colours::purple.withAlpha (0.8f));
            addAndMakeVisible (*s);
        }

        ctx.controller.addChangeListener (this);
        ctx.controller.pollStore(); // estado pode ter sido restaurado com o editor fechado
        refreshToolbar();
        startTimerHz (30);
    }

    PianoRollView::~PianoRollView()
    {
        ctx.stopPreview();
        ctx.controller.removeChangeListener (this);
    }

    // ------------------------------------------------------------------ layout

    void PianoRollView::paint (juce::Graphics& g)
    {
        g.fillAll (colours::background);

        auto bar = getLocalBounds().removeFromTop (toolbarHeight).toFloat();
        g.setColour (colours::panel);
        g.fillRect (bar);

        // Cantos vazios ao lado da régua / scrollbar / velocity.
        g.setColour (colours::panel);
        g.fillRect (0, toolbarHeight, keysWidth, rulerHeight);
        g.fillRect (0, getHeight() - velocityHeight - scrollSize, keysWidth, velocityHeight + scrollSize);

        g.setColour (colours::cyan);
        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        g.drawText ("VEL", juce::Rectangle<int> (0, getHeight() - velocityHeight, keysWidth - 6, 20), juce::Justification::centredRight);
    }

    void PianoRollView::resized()
    {
        auto area = getLocalBounds();

        auto bar = area.removeFromTop (toolbarHeight).reduced (6, 5);
        auto place = [&bar] (juce::Component& c, int w, int gapAfter = 4)
        {
            c.setBounds (bar.removeFromLeft (w));
            bar.removeFromLeft (gapAfter);
        };

        place (drawButton, 58, 2);
        place (selectButton, 64, 2);
        place (eraseButton, 60, 14);
        place (snapLabel, 40);
        place (snapBox, 82, 12);
        place (lengthLabel, 54);
        place (lengthBox, 86, 14);
        place (undoButton, 54, 2);
        place (redoButton, 54, 14);
        place (quantizeButton, 82, 14);
        dragButton->setBounds (bar.removeFromRight (120));
        bar.removeFromRight (8);
        exportButton.setBounds (bar.removeFromRight (66));
        bar.removeFromRight (2);
        importButton.setBounds (bar.removeFromRight (66));
        bar.removeFromRight (2);
        presetsButton.setBounds (bar.removeFromRight (74));

        auto velocityRow = area.removeFromBottom (velocityHeight);
        velocity.setBounds (velocityRow.withTrimmedLeft (keysWidth).withTrimmedRight (scrollSize));

        auto hRow = area.removeFromBottom (scrollSize);
        hScroll.setBounds (hRow.withTrimmedLeft (keysWidth).withTrimmedRight (scrollSize));

        auto rulerRow = area.removeFromTop (rulerHeight);
        ruler.setBounds (rulerRow.withTrimmedLeft (keysWidth).withTrimmedRight (scrollSize));

        keys.setBounds (area.removeFromLeft (keysWidth));
        vScroll.setBounds (area.removeFromRight (scrollSize));
        grid.setBounds (area);

        if (! initialScrollDone && grid.getHeight() > 0)
        {
            // Começa centralizado em C4–C5.
            ctx.geo.topPitch = 72.0 + grid.getHeight() / ctx.geo.rowHeight / 2.0;
            initialScrollDone = true;
        }

        viewChanged();
    }

    // ------------------------------------------------------------------ navegação

    void PianoRollView::clampGeometry()
    {
        auto& geo = ctx.geo;
        const double visibleRows = grid.getHeight() / geo.rowHeight;
        geo.topPitch    = juce::jlimit (std::min (127.0, visibleRows - 1.0), 127.0, geo.topPitch);
        geo.scrollBeats = std::max (0.0, geo.scrollBeats);
    }

    void PianoRollView::updateScrollbars()
    {
        const auto& geo = ctx.geo;
        const double visibleBeats = grid.getWidth() / geo.pixelsPerBeat;
        const double visibleRows  = grid.getHeight() / geo.rowHeight;
        const double total = std::max (ctx.controller.pattern().lengthBeats, geo.scrollBeats + visibleBeats) + 8.0;

        hScroll.setRangeLimits (0.0, total, juce::dontSendNotification);
        hScroll.setCurrentRange (geo.scrollBeats, visibleBeats, juce::dontSendNotification);
        vScroll.setRangeLimits (0.0, 128.0, juce::dontSendNotification);
        vScroll.setCurrentRange (127.0 - geo.topPitch, visibleRows, juce::dontSendNotification);
    }

    void PianoRollView::viewChanged()
    {
        clampGeometry();
        updateScrollbars();
        repaintAll();
    }

    void PianoRollView::repaintAll()
    {
        ruler.repaint();
        keys.repaint();
        grid.repaint();
        velocity.repaint();
    }

    void PianoRollView::scrollBarMoved (juce::ScrollBar* bar, double newRangeStart)
    {
        if (bar == &hScroll)
            ctx.geo.scrollBeats = newRangeStart;
        else
            ctx.geo.topPitch = 127.0 - newRangeStart;

        clampGeometry();
        repaintAll();
    }

    void PianoRollView::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
    {
        auto& geo = ctx.geo;
        const auto local = e.getEventRelativeTo (&grid).position;
        const float delta = std::abs (wheel.deltaY) > std::abs (wheel.deltaX) ? wheel.deltaY : wheel.deltaX;
        if (juce::exactlyEqual (delta, 0.0f))
            return;

        if (e.mods.isCtrlDown() || e.mods.isCommandDown())
        {
            // Zoom horizontal ancorado no cursor.
            const double anchor = geo.xToBeat (local.x);
            geo.pixelsPerBeat = juce::jlimit (8.0, 800.0, geo.pixelsPerBeat * (delta > 0 ? 1.2 : 1.0 / 1.2));
            geo.scrollBeats = anchor - local.x / geo.pixelsPerBeat;
        }
        else if (e.mods.isAltDown())
        {
            // Zoom vertical ancorado no cursor.
            const double anchor = geo.topPitch - local.y / geo.rowHeight;
            geo.rowHeight = juce::jlimit (6.0f, 40.0f, geo.rowHeight * (delta > 0 ? 1.15f : 1.0f / 1.15f));
            geo.topPitch = anchor + local.y / geo.rowHeight;
        }
        else if (e.mods.isShiftDown() || std::abs (wheel.deltaX) > std::abs (wheel.deltaY))
        {
            geo.scrollBeats -= delta * (grid.getWidth() / geo.pixelsPerBeat) * 0.3;
        }
        else
        {
            geo.topPitch += delta * 24.0;
        }

        viewChanged();
    }

    void PianoRollView::timerCallback()
    {
        ctx.controller.pollStore();

        const double ph = callbacks.playheadBeat ? callbacks.playheadBeat() : -1.0;
        if (! juce::exactlyEqual (ph, lastPlayhead))
        {
            lastPlayhead = ph;
            ruler.repaint();
            grid.repaint();
        }
    }

    void PianoRollView::changeListenerCallback (juce::ChangeBroadcaster*)
    {
        refreshToolbar();
        updateScrollbars();
        repaintAll();
    }

    void PianoRollView::refreshToolbar()
    {
        undoButton.setEnabled (ctx.controller.canUndo());
        redoButton.setEnabled (ctx.controller.canRedo());

        const double length = ctx.controller.pattern().lengthBeats;
        const int bars = static_cast<int> (std::ceil (length / 4.0));
        if (std::find (std::begin (lengthOptions), std::end (lengthOptions), bars) != std::end (lengthOptions)
            && std::abs (bars * 4.0 - length) < 1.0e-9)
            lengthBox.setSelectedId (bars, juce::dontSendNotification);
        else
            lengthBox.setText (juce::String (length / 4.0, 2) + " bars", juce::dontSendNotification);
    }

    void PianoRollView::setTool (RollTool tool)
    {
        ctx.tool = tool;
        drawButton.setToggleState (tool == RollTool::Draw, juce::dontSendNotification);
        selectButton.setToggleState (tool == RollTool::Select, juce::dontSendNotification);
        eraseButton.setToggleState (tool == RollTool::Erase, juce::dontSendNotification);
    }

    // ------------------------------------------------------------------ operações

    void PianoRollView::transformSelection (const juce::String& name, const std::function<void (Note&)>& fn)
    {
        auto& c = ctx.controller;
        if (c.getSelection().empty())
            return;

        auto p = c.pattern();
        for (auto& n : p.notes)
            if (c.isSelected (n.id))
                fn (n);

        p.growToFit();
        c.apply (p, name);
    }

    void PianoRollView::deleteSelection()
    {
        auto& c = ctx.controller;
        auto p = c.pattern();
        std::erase_if (p.notes, [&c] (const Note& n) { return c.isSelected (n.id); });
        c.apply (p, "Delete notes");
    }

    void PianoRollView::copySelection()
    {
        clipboard.clear();
        for (const auto& n : ctx.controller.pattern().notes)
            if (ctx.controller.isSelected (n.id))
                clipboard.push_back (n);
    }

    void PianoRollView::paste()
    {
        if (clipboard.empty())
            return;

        auto& c = ctx.controller;
        double first = 1.0e9;
        for (const auto& n : clipboard)
            first = std::min (first, n.start);

        auto p = c.pattern();
        PatternController::Selection sel;
        for (auto n : clipboard)
        {
            n.id = c.newId();
            n.start = n.start - first + ctx.pasteBeat;
            p.notes.push_back (n);
            sel.insert (n.id);
        }

        p.growToFit();
        c.apply (p, "Paste notes");
        c.setSelection (std::move (sel));
    }

    void PianoRollView::duplicateSelection()
    {
        auto& c = ctx.controller;
        if (c.getSelection().empty())
            return;

        double first = 1.0e9, last = 0.0;
        for (const auto& n : c.pattern().notes)
        {
            if (c.isSelected (n.id))
            {
                first = std::min (first, n.start);
                last = std::max (last, n.end());
            }
        }

        // Desloca pelo tamanho da seleção, arredondado para cima no snap.
        const double unit = ctx.snap > 0.0 ? ctx.snap : (last - first);
        const double shift = std::max (unit, std::ceil ((last - first) / unit - 1.0e-9) * unit);

        auto p = c.pattern();
        PatternController::Selection sel;
        const auto count = p.notes.size();
        for (size_t i = 0; i < count; ++i)
        {
            if (! c.isSelected (p.notes[i].id))
                continue;
            auto copy = p.notes[i];
            copy.id = c.newId();
            copy.start += shift;
            p.notes.push_back (copy);
            sel.insert (copy.id);
        }

        p.growToFit();
        c.apply (p, "Duplicate notes");
        c.setSelection (std::move (sel));
    }

    void PianoRollView::quantize()
    {
        if (ctx.snap <= 0.0)
            return;

        auto& c = ctx.controller;
        const bool all = c.getSelection().empty();
        auto p = c.pattern();
        for (auto& n : p.notes)
            if (all || c.isSelected (n.id))
                n.start = std::max (0.0, ctx.snapRound (n.start));

        p.growToFit();
        c.apply (p, "Quantize");
    }

    void PianoRollView::showPresetMenu()
    {
        juce::PopupMenu menu;
        menu.addSectionHeader ("Carregar pattern");
        for (int i = 0; i < static_cast<int> (std::size (presets::all)); ++i)
            menu.addItem (i + 1, presets::all[i].name);

        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetsButton), [this] (int result)
        {
            if (result <= 0)
                return;
            ctx.controller.apply (presets::all[result - 1].make(), "Load pattern preset");
            ctx.controller.setSelection ({});
        });
    }

    void PianoRollView::importMidi()
    {
        chooser = std::make_unique<juce::FileChooser> ("Importar MIDI", juce::File(), "*.mid;*.midi");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            if (! file.existsAsFile())
                return;

            if (auto p = patternio::readMidiFile (file))
            {
                ctx.controller.apply (*p, "Import MIDI");
                ctx.controller.setSelection ({});
            }
            else
            {
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "WaveLead",
                                                        "Não foi possível ler notas deste arquivo MIDI.");
            }
        });
    }

    void PianoRollView::exportMidi()
    {
        chooser = std::make_unique<juce::FileChooser> ("Exportar MIDI",
                                                       juce::File::getSpecialLocation (juce::File::userHomeDirectory)
                                                           .getChildFile ("WaveLead Pattern.mid"),
                                                       "*.mid");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this] (const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file == juce::File())
                return;
            if (! file.hasFileExtension ("mid;midi"))
                file = file.withFileExtension ("mid");

            patternio::writeMidiFile (ctx.controller.pattern(), callbacks.bpm ? callbacks.bpm() : 120.0, file);
        });
    }

    // ------------------------------------------------------------------ teclado

    bool PianoRollView::keyPressed (const juce::KeyPress& key)
    {
        auto& c = ctx.controller;
        const auto mods = key.getModifiers();
        const bool cmd = mods.isCommandDown() || mods.isCtrlDown();
        const int code = key.getKeyCode();
        const auto upper = static_cast<int> (juce::CharacterFunctions::toUpperCase (static_cast<juce::juce_wchar> (code)));

        if (cmd)
        {
            switch (upper)
            {
                case 'Z': mods.isShiftDown() ? c.redo() : c.undo(); return true;
                case 'Y': c.redo(); return true;
                case 'A': c.selectAll(); return true;
                case 'C': copySelection(); return true;
                case 'X': copySelection(); deleteSelection(); return true;
                case 'V': paste(); return true;
                case 'B':
                case 'D': duplicateSelection(); return true;
                case 'Q': quantize(); return true;
                default: break;
            }
        }

        if (code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey)
        {
            deleteSelection();
            return true;
        }

        if (code == juce::KeyPress::spaceKey)
        {
            if (callbacks.togglePlay)
                callbacks.togglePlay();
            return true;
        }

        const double step = ctx.snap > 0.0 ? ctx.snap : 0.25;

        if (code == juce::KeyPress::upKey || code == juce::KeyPress::downKey)
        {
            const int semis = (code == juce::KeyPress::upKey ? 1 : -1) * (mods.isShiftDown() ? 12 : 1);
            transformSelection ("Transpose", [semis] (Note& n) { n.pitch = juce::jlimit (0, 127, n.pitch + semis); });
            return true;
        }

        if (code == juce::KeyPress::leftKey || code == juce::KeyPress::rightKey)
        {
            const double d = code == juce::KeyPress::rightKey ? step : -step;
            transformSelection ("Move notes", [d] (Note& n) { n.start = std::max (0.0, n.start + d); });
            return true;
        }

        if (! cmd)
        {
            switch (upper)
            {
                case 'P': setTool (RollTool::Draw); return true;
                case 'E': setTool (RollTool::Select); return true;
                case 'D': setTool (RollTool::Erase); return true;
                default: break;
            }
        }

        return false;
    }
}
