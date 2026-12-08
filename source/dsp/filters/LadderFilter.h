#pragma once

#include <array>
#include "dsp/Common.h"

namespace wavelead::dsp
{
    // Ladder 24 dB/oct (estilo Moog) em topologia ZDF/TPT, com saturação na realimentação.
    // Com resonance = 4 entra em auto-oscilação de forma estável.
    class LadderFilter
    {
    public:
        void reset() noexcept { s.fill (0.0f); }

        // g = tan(pi * fc / fs); k = 0..4
        void setCoefficients (float g, float resonance) noexcept
        {
            G = g / (1.0f + g);
            k = resonance;
        }

        float process (float x) noexcept
        {
            const float G2 = G * G, G3 = G2 * G, G4 = G3 * G;
            const float beta = 1.0f - G;

            // Compensa parcialmente a perda de graves causada pela ressonância.
            const float in = x * (1.0f + 0.5f * k);

            // Resolve o laço de realimentação instantâneo (zero-delay feedback).
            const float S  = beta * (G3 * s[0] + G2 * s[1] + G * s[2] + s[3]);
            const float y4 = (G4 * in + S) / (1.0f + k * G4);

            float y = fastTanh (in - k * y4);

            for (auto& state : s)
            {
                const float v = (y - state) * G;
                y = v + state;
                state = y + v;
            }

            return y;
        }

    private:
        std::array<float, 4> s {};
        float G = 0.0f, k = 0.0f;
    };
}
