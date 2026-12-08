#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace wavelead
{
    // Tempo em batidas (semínimas). Compasso 4/4 => 1 compasso = 4 batidas.
    struct Note
    {
        std::uint32_t id = 0;
        int pitch        = 60;
        double start     = 0.0;
        double length    = 1.0;
        float velocity   = 0.8f;

        double end() const noexcept { return start + length; }
        bool operator== (const Note&) const = default;
    };

    struct Pattern
    {
        static constexpr double minNoteLength = 1.0 / 64.0;
        static constexpr double maxLengthBeats = 256.0; // 64 compassos

        std::vector<Note> notes;
        double lengthBeats = 16.0; // 4 compassos

        bool operator== (const Pattern&) const = default;

        std::uint32_t maxId() const noexcept
        {
            std::uint32_t m = 0;
            for (const auto& n : notes)
                m = std::max (m, n.id);
            return m;
        }

        // Notas além do fim fazem o pattern crescer (em compassos inteiros).
        void growToFit() noexcept
        {
            double end = 0.0;
            for (const auto& n : notes)
                end = std::max (end, n.end());
            if (end > lengthBeats)
                lengthBeats = std::min (maxLengthBeats, std::ceil (end / 4.0 - 1.0e-9) * 4.0);
        }

        Note* find (std::uint32_t id) noexcept
        {
            auto it = std::find_if (notes.begin(), notes.end(), [id] (const Note& n) { return n.id == id; });
            return it != notes.end() ? &*it : nullptr;
        }

        const Note* find (std::uint32_t id) const noexcept
        {
            return const_cast<Pattern*> (this)->find (id);
        }
    };
}
