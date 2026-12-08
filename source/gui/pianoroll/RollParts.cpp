#include "gui/pianoroll/RollParts.h"
#include "gui/lookandfeel/WaveLeadLookAndFeel.h"

namespace wavelead
{
    // ------------------------------------------------------------------ PianoKeys

    void PianoKeys::paint (juce::Graphics& g)
    {
        const auto& geo = ctx.geo;
        const int top = geo.yToPitch (0.0f);
        const int bottom = geo.yToPitch (static_cast<float> (getHeight()));
        const float w = static_cast<float> (getWidth());

        g.fillAll (colours::background);

        for (int p = top; p >= bottom; --p)
        {
            const float y = geo.pitchToY (p);
            const bool black = isBlackKey (p);

            g.setColour (black ? juce::Colour (0xff15151f) : juce::Colour (0xffc9c9dc));
            g.fillRect (0.0f, y, black ? w * 0.62f : w, geo.rowHeight);

            if (black)
            {
                g.setColour (juce::Colour (0xffc9c9dc));
                g.fillRect (w * 0.62f, y, w * 0.38f, geo.rowHeight);
            }

            g.setColour (juce::Colour (0xff6b6b8f));
            g.drawHorizontalLine (juce::roundToInt (y + geo.rowHeight), black ? w * 0.62f : 0.0f, w);

            if (p % 12 == 0 && geo.rowHeight >= 8.0f)
            {
                g.setColour (colours::background);
                g.setFont (juce::FontOptions (juce::jmin (11.0f, geo.rowHeight - 1.0f), juce::Font::bold));
                g.drawText (juce::MidiMessage::getMidiNoteName (p, true, true, 4),
                            juce::Rectangle<float> (0.0f, y, w - 4.0f, geo.rowHeight), juce::Justification::centredRight);
            }
        }

        g.setColour (colours::purple.withAlpha (0.6f));
        g.drawVerticalLine (getWidth() - 1, 0.0f, static_cast<float> (getHeight()));
    }

    void PianoKeys::mouseDown (const juce::MouseEvent& e) { ctx.preview (ctx.geo.yToPitch (e.position.y)); }
    void PianoKeys::mouseDrag (const juce::MouseEvent& e) { ctx.preview (ctx.geo.yToPitch (e.position.y)); }
    void PianoKeys::mouseUp (const juce::MouseEvent&)     { ctx.stopPreview(); }

    // ------------------------------------------------------------------ RollRuler

    void RollRuler::paint (juce::Graphics& g)
    {
        const auto& geo = ctx.geo;
        const float h = static_cast<float> (getHeight());
        const double length = ctx.controller.pattern().lengthBeats;

        g.fillAll (colours::panel);

        // Região fora do pattern.
        const float endX = geo.beatToX (length);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRect (juce::Rectangle<float> (endX, 0.0f, static_cast<float> (getWidth()) - endX, h));

        const double firstBeat = std::floor (geo.xToBeat (0.0f));
        const double lastBeat  = geo.xToBeat (static_cast<float> (getWidth()));
        const bool showBeatNumbers = geo.pixelsPerBeat >= 40.0;

        g.setFont (juce::FontOptions (11.0f, juce::Font::bold));

        for (double b = std::max (0.0, firstBeat); b <= lastBeat; b += 1.0)
        {
            const float x = geo.beatToX (b);
            const auto beatIndex = static_cast<int> (b);
            const bool bar = beatIndex % 4 == 0;

            g.setColour (bar ? colours::text.withAlpha (0.8f) : colours::textDim);
            g.drawVerticalLine (juce::roundToInt (x), bar ? h * 0.35f : h * 0.7f, h);

            if (bar && (geo.pixelsPerBeat * 4.0 >= 28.0 || (beatIndex / 4) % 4 == 0))
            {
                g.setColour (colours::text);
                g.drawText (juce::String (beatIndex / 4 + 1), juce::Rectangle<float> (x + 3.0f, 0.0f, 40.0f, h * 0.7f),
                            juce::Justification::centredLeft);
            }
            else if (showBeatNumbers)
            {
                g.setColour (colours::textDim);
                g.setFont (juce::FontOptions (9.0f));
                g.drawText (juce::String (beatIndex / 4 + 1) + "." + juce::String (beatIndex % 4 + 1),
                            juce::Rectangle<float> (x + 2.0f, h * 0.3f, 40.0f, h * 0.4f), juce::Justification::centredLeft);
                g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
            }
        }

        g.setColour (colours::magenta);
        g.drawLine (endX, 0.0f, endX, h, 2.0f);

        if (const double ph = ctx.playheadBeat ? ctx.playheadBeat() : -1.0; ph >= 0.0)
        {
            const float x = geo.beatToX (ph);
            juce::Path tri;
            tri.addTriangle (x - 6.0f, 0.0f, x + 6.0f, 0.0f, x, 9.0f);
            g.setColour (colours::cyan);
            g.fillPath (tri);
        }

        g.setColour (colours::purple.withAlpha (0.6f));
        g.drawHorizontalLine (getHeight() - 1, 0.0f, static_cast<float> (getWidth()));
    }

    // ------------------------------------------------------------------ VelocityLane

    void VelocityLane::paint (juce::Graphics& g)
    {
        const auto& geo = ctx.geo;
        const float h = static_cast<float> (getHeight());
        const float usable = h - 8.0f;

        g.fillAll (colours::panel);

        g.setColour (colours::purple.withAlpha (0.18f));
        for (float level : { 0.25f, 0.5f, 0.75f })
            g.drawHorizontalLine (juce::roundToInt (h - 4.0f - usable * level), 0.0f, static_cast<float> (getWidth()));

        const auto& c = ctx.controller;
        for (const auto& n : c.pattern().notes)
        {
            const float x = geo.beatToX (n.start);
            if (x < -10.0f || x > static_cast<float> (getWidth()) + 10.0f)
                continue;

            const float top = h - 4.0f - usable * n.velocity;
            const auto colour = c.isSelected (n.id) ? colours::cyan : colours::magenta;

            g.setColour (colour.withAlpha (0.35f));
            g.fillRect (juce::Rectangle<float> (x, top, juce::jmax (2.0f, static_cast<float> (n.length * geo.pixelsPerBeat) - 1.0f), h - 4.0f - top));
            g.setColour (colour);
            g.drawLine (x + 1.0f, h - 4.0f, x + 1.0f, top, 2.0f);
            g.fillEllipse (x - 2.5f, top - 3.5f, 7.0f, 7.0f);
        }

        g.setColour (colours::purple.withAlpha (0.6f));
        g.drawHorizontalLine (0, 0.0f, static_cast<float> (getWidth()));
    }

    void VelocityLane::applyAt (juce::Point<float> pos)
    {
        const float usable = static_cast<float> (getHeight()) - 8.0f;
        const float vel = juce::jlimit (0.01f, 1.0f, (static_cast<float> (getHeight()) - 4.0f - pos.y) / usable);
        auto& c = ctx.controller;

        // Afeta as notas cujo início está sob o cursor; se uma delas estiver
        // selecionada, aplica a toda a seleção (edição em grupo).
        bool hitSelected = false, changed = false;
        std::vector<std::uint32_t> hits;
        for (const auto& n : c.pattern().notes)
        {
            if (std::abs (ctx.geo.beatToX (n.start) - pos.x) <= 5.0f)
            {
                hits.push_back (n.id);
                hitSelected = hitSelected || c.isSelected (n.id);
            }
        }

        for (auto& n : c.mutate().notes)
        {
            const bool target = hitSelected ? c.isSelected (n.id)
                                            : std::find (hits.begin(), hits.end(), n.id) != hits.end();
            if (target && ! juce::exactlyEqual (n.velocity, vel))
            {
                n.velocity = vel;
                changed = true;
            }
        }

        if (changed)
        {
            ctx.lastVelocity = vel;
            c.update();
        }
    }

    void VelocityLane::mouseDown (const juce::MouseEvent& e)
    {
        ctx.controller.beginEdit();
        applyAt (e.position);
    }

    void VelocityLane::mouseDrag (const juce::MouseEvent& e) { applyAt (e.position); }
    void VelocityLane::mouseUp (const juce::MouseEvent&)     { ctx.controller.endEdit ("Change velocity"); }
}
