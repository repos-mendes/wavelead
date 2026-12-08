#include "sequencer/Sequencer.h"

#include <cmath>

namespace wavelead
{
    int Sequencer::process (const Pattern* pattern, const Transport& t, int numSamples, SeqEvent* out, int maxOut) noexcept
    {
        int count = 0;
        auto emit = [&] (int offset, int pitch, float velocity, bool on)
        {
            if (count < maxOut)
                out[count++] = { offset, pitch, velocity, on };
        };

        auto releaseAll = [&]
        {
            for (int i = 0; i < activeCount; ++i)
                emit (0, active[static_cast<size_t> (i)].pitch, 0.0f, false);
            activeCount = 0;
        };

        if (! t.playing || pattern == nullptr || numSamples <= 0 || t.bpm <= 0.0)
        {
            releaseAll();
            wasPlaying = false;
            return count;
        }

        const double beatsPerSample = t.bpm / 60.0 / sampleRate;
        const double b0 = t.ppq;
        const double b1 = b0 + numSamples * beatsPerSample;

        // Salto de posição (loop do DAW, reposicionamento): corta as notas em andamento.
        if (wasPlaying && std::abs (b0 - expectedPpq) > 1.0e-3)
            releaseAll();

        wasPlaying  = true;
        expectedPpq = b1;

        auto toOffset = [&] (double beat)
        {
            const auto off = static_cast<int> (std::floor ((beat - b0) / beatsPerSample + 1.0e-6));
            return std::clamp (off, 0, numSamples - 1);
        };

        auto removeActive = [&] (int index)
        {
            active[static_cast<size_t> (index)] = active[static_cast<size_t> (activeCount - 1)];
            --activeCount;
        };

        // 1) Fim das notas que já estavam soando.
        for (int i = 0; i < activeCount;)
        {
            const auto& a = active[static_cast<size_t> (i)];
            if (a.endBeat < b1)
            {
                emit (toOffset (a.endBeat), a.pitch, 0.0f, false);
                removeActive (i);
            }
            else
            {
                ++i;
            }
        }

        // 2) Notas que começam neste bloco, percorrendo cada volta do loop que o bloco cobre.
        const double loopLength = pattern->lengthBeats;
        if (loopLength <= 0.0)
            return count;

        double pos = std::max (b0, 0.0);

        while (pos < b1)
        {
            const double loopStart = std::floor (pos / loopLength) * loopLength;
            const double segEnd    = std::min (b1, loopStart + loopLength);
            const double local0    = pos - loopStart;
            const double local1    = segEnd - loopStart;

            for (const auto& note : pattern->notes)
            {
                if (note.start < local0 || note.start >= local1 || note.start >= loopLength)
                    continue;

                const double absStart = loopStart + note.start;
                const double absEnd   = absStart + std::max (note.length, Pattern::minNoteLength);
                const int onOffset    = toOffset (absStart);

                // Mesma altura ainda soando: encerra antes de redisparar.
                for (int i = 0; i < activeCount; ++i)
                {
                    if (active[static_cast<size_t> (i)].pitch == note.pitch)
                    {
                        emit (onOffset, note.pitch, 0.0f, false);
                        removeActive (i);
                        break;
                    }
                }

                emit (onOffset, note.pitch, std::clamp (note.velocity, 0.01f, 1.0f), true);

                if (absEnd < b1 && toOffset (absEnd) > onOffset)
                    emit (toOffset (absEnd), note.pitch, 0.0f, false);
                else if (activeCount < maxActive)
                    active[static_cast<size_t> (activeCount++)] = { note.pitch, std::max (absEnd, b1) };
            }

            pos = segEnd;
        }

        // Ordena por tempo; no mesmo instante, note-off antes de note-on.
        std::sort (out, out + count, [] (const SeqEvent& a, const SeqEvent& b)
        {
            if (a.sampleOffset != b.sampleOffset)
                return a.sampleOffset < b.sampleOffset;
            return ! a.noteOn && b.noteOn;
        });

        return count;
    }
}
