#pragma once

#include <array>
#include "sequencer/Pattern.h"

namespace wavelead
{
    struct Transport
    {
        bool playing = false;
        double ppq   = 0.0;   // posição no início do bloco, em batidas
        double bpm   = 120.0;
    };

    struct SeqEvent
    {
        int sampleOffset;
        int pitch;
        float velocity;
        bool noteOn;
    };

    // Converte o pattern (em loop) em eventos de nota com precisão de amostra.
    // Sem alocação: seguro para a audio thread.
    class Sequencer
    {
    public:
        static constexpr int maxActive = 256;

        void prepare (double newSampleRate) noexcept
        {
            sampleRate = newSampleRate;
            reset();
        }

        void reset() noexcept
        {
            activeCount = 0;
            wasPlaying = false;
        }

        // Gera os eventos do bloco em `out` (ordenados) e retorna quantos foram escritos.
        int process (const Pattern* pattern, const Transport&, int numSamples, SeqEvent* out, int maxOut) noexcept;

        int getActiveNoteCount() const noexcept { return activeCount; }

    private:
        struct Active
        {
            int pitch;
            double endBeat;
        };

        std::array<Active, maxActive> active {};
        int activeCount = 0;
        bool wasPlaying = false;
        double expectedPpq = 0.0;
        double sampleRate = 44100.0;
    };
}
