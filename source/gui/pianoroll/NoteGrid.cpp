#include "gui/pianoroll/NoteGrid.h"
#include "gui/lookandfeel/WaveLeadLookAndFeel.h"

namespace wavelead
{
    NoteGrid::NoteGrid (RollContext& c) : ctx (c)
    {
        setWantsKeyboardFocus (false);
    }

    juce::Rectangle<float> NoteGrid::noteBounds (const Note& n) const
    {
        const auto& geo = ctx.geo;
        const float x = geo.beatToX (n.start);
        const float w = juce::jmax (3.0f, static_cast<float> (n.length * geo.pixelsPerBeat));
        return { x, geo.pitchToY (n.pitch) + 1.0f, w, geo.rowHeight - 1.0f };
    }

    NoteGrid::Hit NoteGrid::hitTest (juce::Point<float> pos) const
    {
        const auto& notes = ctx.controller.pattern().notes;

        // De trás para frente: a nota desenhada por cima tem prioridade.
        for (int i = static_cast<int> (notes.size()) - 1; i >= 0; --i)
        {
            const auto r = noteBounds (notes[static_cast<size_t> (i)]);
            if (r.contains (pos))
            {
                const float edgeWidth = juce::jmin (7.0f, r.getWidth() / 3.0f);
                return { i, pos.x >= r.getRight() - edgeWidth };
            }
        }
        return {};
    }

    const Note* NoteGrid::findOriginal (std::uint32_t id) const
    {
        for (const auto& n : originals)
            if (n.id == id)
                return &n;
        return nullptr;
    }

    // ------------------------------------------------------------------ desenho

    void NoteGrid::paintBackground (juce::Graphics& g) const
    {
        const auto& geo = ctx.geo;
        const float w = static_cast<float> (getWidth());
        const float h = static_cast<float> (getHeight());

        g.fillAll (juce::Colour (0xff10101d));

        // Linhas de notas: teclas pretas mais escuras, linha mais forte em cada Dó.
        const int top = geo.yToPitch (0.0f);
        const int bottom = geo.yToPitch (h);
        for (int p = top; p >= bottom; --p)
        {
            const float y = geo.pitchToY (p);
            if (isBlackKey (p))
            {
                g.setColour (juce::Colour (0xff0a0a14));
                g.fillRect (0.0f, y, w, geo.rowHeight);
            }
            g.setColour (p % 12 == 0 ? colours::purple.withAlpha (0.45f) : juce::Colour (0xff1c1c30));
            g.drawHorizontalLine (juce::roundToInt (y + geo.rowHeight), 0.0f, w);
        }

        // Linhas verticais: snap (fraca), batida (média), compasso (forte).
        auto drawLines = [&] (double step, juce::Colour colour)
        {
            if (step <= 0.0 || step * geo.pixelsPerBeat < 6.0)
                return;
            g.setColour (colour);
            for (double b = std::floor (geo.xToBeat (0.0f) / step) * step; b <= geo.xToBeat (w); b += step)
                g.drawVerticalLine (juce::roundToInt (geo.beatToX (b)), 0.0f, h);
        };

        drawLines (ctx.snap, juce::Colour (0xff1a1a2c));
        drawLines (1.0, juce::Colour (0xff272742));
        drawLines (4.0, colours::purple.withAlpha (0.55f));

        // Fora do pattern: escurecido; fim do loop em magenta.
        const float endX = geo.beatToX (ctx.controller.pattern().lengthBeats);
        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.fillRect (juce::Rectangle<float> (endX, 0.0f, w - endX, h));
        g.setColour (colours::magenta.withAlpha (0.8f));
        g.drawLine (endX, 0.0f, endX, h, 2.0f);
    }

    void NoteGrid::paint (juce::Graphics& g)
    {
        paintBackground (g);

        const auto& c = ctx.controller;
        const auto visible = getLocalBounds().toFloat();
        const bool showNames = ctx.geo.rowHeight >= 10.0f;

        for (const auto& n : c.pattern().notes)
        {
            const auto r = noteBounds (n);
            if (! r.intersects (visible))
                continue;

            const bool selected = c.isSelected (n.id);
            const auto base = selected ? colours::cyan : colours::magenta;
            const auto fill = base.withMultipliedBrightness (0.45f + 0.55f * n.velocity);

            g.setColour (fill);
            g.fillRoundedRectangle (r, 2.5f);
            g.setColour (selected ? juce::Colours::white : base.brighter (0.5f));
            g.drawRoundedRectangle (r, 2.5f, selected ? 1.5f : 1.0f);

            // Alça de redimensionar.
            g.setColour (juce::Colours::white.withAlpha (0.35f));
            g.fillRect (r.withLeft (r.getRight() - 2.0f).reduced (0.0f, 2.0f));

            if (showNames && r.getWidth() > 26.0f)
            {
                g.setColour (colours::background);
                g.setFont (juce::FontOptions (juce::jmin (10.0f, ctx.geo.rowHeight - 3.0f), juce::Font::bold));
                g.drawText (juce::MidiMessage::getMidiNoteName (n.pitch, true, true, 4),
                            r.reduced (3.0f, 0.0f), juce::Justification::centredLeft, false);
            }
        }

        if (const double ph = ctx.playheadBeat ? ctx.playheadBeat() : -1.0; ph >= 0.0)
        {
            const float x = ctx.geo.beatToX (ph);
            g.setColour (colours::cyan.withAlpha (0.25f));
            g.fillRect (x - 2.0f, 0.0f, 5.0f, static_cast<float> (getHeight()));
            g.setColour (colours::cyan);
            g.drawVerticalLine (juce::roundToInt (x), 0.0f, static_cast<float> (getHeight()));
        }

        if (drag == Drag::Marquee)
        {
            const auto r = juce::Rectangle<float> (marqueeStart, marqueeEnd);
            g.setColour (colours::cyan.withAlpha (0.12f));
            g.fillRect (r);
            g.setColour (colours::cyan);
            g.drawRect (r, 1.0f);
        }
    }

    // ------------------------------------------------------------------ mouse

    void NoteGrid::mouseMove (const juce::MouseEvent& e)
    {
        if (ctx.tool == RollTool::Erase)
        {
            setMouseCursor (juce::MouseCursor::CrosshairCursor);
            return;
        }

        const auto hit = hitTest (e.position);
        setMouseCursor (hit.index < 0 ? juce::MouseCursor::NormalCursor
                        : hit.edge    ? juce::MouseCursor::LeftRightResizeCursor
                                      : juce::MouseCursor::DraggingHandCursor);
    }

    void NoteGrid::beginNoteDrag (Drag mode, std::uint32_t anchor, juce::Point<float> pos)
    {
        auto& c = ctx.controller;
        drag = mode;
        anchorId = anchor;

        originals.clear();
        for (const auto& n : c.pattern().notes)
            if (c.isSelected (n.id))
                originals.push_back (n);

        if (const auto* a = findOriginal (anchor))
        {
            grabOffset = ctx.geo.xToBeat (pos.x) - a->start;
            ctx.preview (a->pitch, a->velocity);
        }
    }

    void NoteGrid::mouseDown (const juce::MouseEvent& e)
    {
        if (auto* parent = getParentComponent())
            parent->grabKeyboardFocus();

        auto& c = ctx.controller;
        const auto pos = e.position;
        ctx.pasteBeat = juce::jmax (0.0, ctx.snapFloor (ctx.geo.xToBeat (pos.x)));
        c.beginEdit();

        if (e.mods.isRightButtonDown() || ctx.tool == RollTool::Erase)
        {
            drag = Drag::Erase;
            eraseAt (pos);
            return;
        }

        const auto hit = hitTest (pos);

        if (hit.index < 0)
        {
            if (ctx.tool == RollTool::Select || e.mods.isCtrlDown() || e.mods.isCommandDown())
            {
                drag = Drag::Marquee;
                marqueeStart = marqueeEnd = pos;
                marqueeBase = e.mods.isShiftDown() ? c.getSelection() : PatternController::Selection {};
                c.setSelection (marqueeBase);
                return;
            }

            // Desenhar nova nota.
            Note n;
            n.id       = c.newId();
            n.pitch    = ctx.geo.yToPitch (pos.y);
            n.start    = juce::jmax (0.0, ctx.snapFloor (ctx.geo.xToBeat (pos.x)));
            n.length   = ctx.lastLength;
            n.velocity = ctx.lastVelocity;
            c.mutate().notes.push_back (n);
            c.setSelection ({ n.id });
            c.update();

            beginNoteDrag (Drag::Create, n.id, pos);
            return;
        }

        const auto& note = c.pattern().notes[static_cast<size_t> (hit.index)];
        const auto id = note.id;

        if (! c.isSelected (id))
        {
            auto sel = e.mods.isShiftDown() ? c.getSelection() : PatternController::Selection {};
            sel.insert (id);
            c.setSelection (std::move (sel));
        }

        // No modo Draw, clicar numa nota "pega" seu comprimento e velocity (como no FL).
        if (ctx.tool == RollTool::Draw)
        {
            ctx.lastLength = note.length;
            ctx.lastVelocity = note.velocity;
        }

        beginNoteDrag (hit.edge ? Drag::Resize : Drag::Move, id, pos);
    }

    void NoteGrid::dragNotes (const juce::MouseEvent& e)
    {
        const auto* anchor = findOriginal (anchorId);
        if (anchor == nullptr || originals.empty())
            return;

        const bool snapping = ! e.mods.isAltDown();

        if (drag == Drag::Resize)
        {
            double newEnd = ctx.geo.xToBeat (e.position.x);
            if (snapping)
                newEnd = ctx.snapRound (newEnd);

            const double delta = newEnd - anchor->end();
            const double minLen = snapping ? ctx.minLength() : Pattern::minNoteLength;

            for (const auto& o : originals)
                if (auto* n = ctx.controller.mutate().find (o.id))
                    n->length = juce::jmax (minLen, o.length + delta);
        }
        else
        {
            double newStart = ctx.geo.xToBeat (e.position.x) - grabOffset;
            if (snapping)
                newStart = ctx.snapRound (newStart);

            double deltaBeats = newStart - anchor->start;
            int deltaPitch = ctx.geo.yToPitch (e.position.y) - anchor->pitch;

            // Mantém o grupo inteiro dentro dos limites.
            double minStart = 1.0e9;
            int minPitch = 127, maxPitch = 0;
            for (const auto& o : originals)
            {
                minStart = std::min (minStart, o.start);
                minPitch = std::min (minPitch, o.pitch);
                maxPitch = std::max (maxPitch, o.pitch);
            }
            deltaBeats = std::max (deltaBeats, -minStart);
            deltaPitch = juce::jlimit (-minPitch, 127 - maxPitch, deltaPitch);

            for (const auto& o : originals)
            {
                if (auto* n = ctx.controller.mutate().find (o.id))
                {
                    n->start = o.start + deltaBeats;
                    n->pitch = o.pitch + deltaPitch;
                }
            }

            ctx.preview (anchor->pitch + deltaPitch, anchor->velocity);
        }

        ctx.controller.update();
    }

    void NoteGrid::eraseAt (juce::Point<float> pos)
    {
        const auto hit = hitTest (pos);
        if (hit.index < 0)
            return;

        auto& c = ctx.controller;
        auto& notes = c.mutate().notes;
        const auto id = notes[static_cast<size_t> (hit.index)].id;
        notes.erase (notes.begin() + hit.index);

        auto sel = c.getSelection();
        sel.erase (id);
        c.setSelection (std::move (sel));
        c.update();
    }

    void NoteGrid::mouseDrag (const juce::MouseEvent& e)
    {
        switch (drag)
        {
            case Drag::Create:
            case Drag::Move:
            case Drag::Resize:
                dragNotes (e);
                break;

            case Drag::Erase:
                eraseAt (e.position);
                break;

            case Drag::Marquee:
            {
                marqueeEnd = e.position;
                const auto area = juce::Rectangle<float> (marqueeStart, marqueeEnd);
                auto sel = marqueeBase;
                for (const auto& n : ctx.controller.pattern().notes)
                    if (noteBounds (n).intersects (area))
                        sel.insert (n.id);
                ctx.controller.setSelection (std::move (sel));
                break;
            }

            case Drag::None:
                break;
        }
    }

    void NoteGrid::mouseUp (const juce::MouseEvent&)
    {
        auto& c = ctx.controller;

        if (drag == Drag::Resize)
            if (const auto* n = c.pattern().find (anchorId))
                ctx.lastLength = n->length;

        const char* name = "Edit notes";
        switch (drag)
        {
            case Drag::Create:  name = "Draw note"; break;
            case Drag::Move:    name = "Move notes"; break;
            case Drag::Resize:  name = "Resize notes"; break;
            case Drag::Erase:   name = "Erase notes"; break;
            case Drag::Marquee:
            case Drag::None:    break;
        }

        if (drag == Drag::Create || drag == Drag::Move || drag == Drag::Resize)
            c.mutate().growToFit();

        c.endEdit (name);
        ctx.stopPreview();
        drag = Drag::None;
        originals.clear();
        repaint();
    }
}
