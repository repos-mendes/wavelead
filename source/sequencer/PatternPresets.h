#pragma once

#include <array>
#include "sequencer/Pattern.h"

namespace wavelead::presets
{
    // Neo-soul / R&B em Ré bemol maior: Ebm9 -> Ab13 -> Dbmaj9 -> Bbm9 (ii - V - I - vi).
    // Acordes no ritmo "Charleston" (tempo 1 e contratempo do 2) e baixo com nota de
    // aproximação cromática para o próximo acorde.
    inline Pattern rnbProgression()
    {
        struct Bar
        {
            int bass;                 // fundamental
            int approach;             // aproximação cromática (meio tom abaixo da próxima fundamental)
            std::array<int, 4> chord; // voicing sem fundamental (fica com o baixo)
        };

        static constexpr Bar bars[] = {
            { 39, 31, { 54, 58, 61, 65 } }, // Ebm9:   Gb Bb Db F   (b3 5 b7 9)
            { 32, 36, { 54, 58, 60, 65 } }, // Ab13:   Gb Bb C  F   (b7 9 3 13)
            { 37, 33, { 53, 56, 60, 63 } }, // Dbmaj9: F  Ab C  Eb  (3 5 7 9)
            { 34, 38, { 49, 53, 56, 60 } }, // Bbm9:   Db F  Ab C   (b3 5 b7 9)
        };

        Pattern p;
        p.lengthBeats = 16.0;
        std::uint32_t id = 1;
        auto add = [&] (int pitch, double start, double length, float velocity)
        {
            p.notes.push_back ({ id++, pitch, start, length, velocity });
        };

        for (size_t b = 0; b < std::size (bars); ++b)
        {
            const auto& bar = bars[b];
            const double t = static_cast<double> (b) * 4.0;

            for (int pitch : bar.chord)
            {
                add (pitch, t,       1.25, 0.72f); // tempo 1
                add (pitch, t + 1.5, 2.25, 0.62f); // contratempo do 2, sustentado
            }

            add (bar.bass,      t,       1.0,  0.90f);
            add (bar.bass,      t + 1.5, 0.5,  0.75f);
            add (bar.bass + 12, t + 2.5, 0.25, 0.55f); // "ghost" na oitava
            add (bar.approach,  t + 3.5, 0.5,  0.70f);
        }

        return p;
    }

    struct Preset
    {
        const char* name;
        Pattern (*make)();
    };

    inline const Preset all[] = {
        { "R&B: Ebm9 - Ab13 - Dbmaj9 - Bbm9", rnbProgression },
        { "Empty", [] { return Pattern {}; } },
    };
}
