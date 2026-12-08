#pragma once

#include <functional>
#include <juce_audio_basics/juce_audio_basics.h>
#include "sequencer/PatternController.h"

namespace wavelead
{
    // Mapeamento entre tempo/altura e pixels (compartilhado por grade, teclas, régua e velocity).
    struct RollGeometry
    {
        double pixelsPerBeat = 64.0;
        float rowHeight      = 14.0f;
        double scrollBeats   = 0.0;   // batida no x = 0
        double topPitch      = 84.0;  // altura cuja linha começa em y = 0

        float beatToX (double beat) const noexcept { return static_cast<float> ((beat - scrollBeats) * pixelsPerBeat); }
        double xToBeat (float x) const noexcept    { return scrollBeats + x / pixelsPerBeat; }
        float pitchToY (int pitch) const noexcept  { return static_cast<float> ((topPitch - pitch) * rowHeight); }
        int yToPitch (float y) const noexcept
        {
            return std::clamp (static_cast<int> (std::ceil (topPitch - y / rowHeight)), 0, 127);
        }
    };

    enum class RollTool { Draw, Select, Erase };

    struct SnapOption
    {
        const char* name;
        double beats; // 0 = sem snap
    };

    inline constexpr SnapOption snapOptions[] = {
        { "Bar", 4.0 }, { "1/2", 2.0 }, { "Beat", 1.0 }, { "1/8", 0.5 }, { "1/16", 0.25 }, { "1/32", 0.125 },
        { "1/4 T", 2.0 / 3.0 }, { "1/8 T", 1.0 / 3.0 }, { "1/16 T", 1.0 / 6.0 }, { "Off", 0.0 }
    };
    inline constexpr int defaultSnapIndex = 4; // 1/16, como o FL Studio

    // Estado de edição compartilhado entre os componentes do piano roll.
    struct RollContext
    {
        RollContext (PatternController& c, juce::MidiKeyboardState& k) : controller (c), keyboard (k) {}

        PatternController& controller;
        juce::MidiKeyboardState& keyboard;

        RollGeometry geo;
        RollTool tool       = RollTool::Draw;
        double snap         = snapOptions[defaultSnapIndex].beats;
        double lastLength   = 0.25;  // comprimento usado ao desenhar novas notas
        float lastVelocity  = 0.8f;
        double pasteBeat    = 0.0;   // onde o "colar" insere (último clique)

        std::function<void()> viewChanged;      // pede repaint/scrollbars após zoom/scroll
        std::function<double()> playheadBeat;   // -1 quando parado

        double snapFloor (double beat) const noexcept { return snap > 0.0 ? std::floor (beat / snap + 1.0e-9) * snap : beat; }
        double snapRound (double beat) const noexcept { return snap > 0.0 ? std::round (beat / snap) * snap : beat; }
        double minLength() const noexcept             { return snap > 0.0 ? snap : 1.0 / 32.0; }

        // Pré-escuta pelo mesmo caminho do teclado da tela (thread-safe).
        void preview (int pitch, float velocity = 0.8f)
        {
            if (pitch == previewPitch)
                return;
            stopPreview();
            keyboard.noteOn (1, pitch, velocity);
            previewPitch = pitch;
        }

        void stopPreview()
        {
            if (previewPitch >= 0)
                keyboard.noteOff (1, previewPitch, 0.0f);
            previewPitch = -1;
        }

    private:
        int previewPitch = -1;
    };

    inline bool isBlackKey (int pitch) noexcept
    {
        const int pc = pitch % 12;
        return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
    }
}
