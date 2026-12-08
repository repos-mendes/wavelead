#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

// Utilitários de DSP em C++ puro (sem JUCE), para poderem ser testados isoladamente.
namespace wavelead::dsp
{
    inline constexpr double pi = 3.14159265358979323846;

    inline float noteToHz (float note) noexcept
    {
        return 440.0f * std::exp2 ((note - 69.0f) / 12.0f);
    }

    // Aproximação de Padé para tanh, exata em ±3 e saturando fora disso.
    inline float fastTanh (float x) noexcept
    {
        x = std::clamp (x, -3.0f, 3.0f);
        const float x2 = x * x;
        return x * (27.0f + x2) / (27.0f + 9.0f * x2);
    }

    // xorshift32: gerador barato e determinístico, seguro para a audio thread.
    struct Random
    {
        std::uint32_t state = 0x9e3779b9u;

        std::uint32_t next() noexcept
        {
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            return state;
        }

        float nextFloat() noexcept { return static_cast<float> (next() >> 8) * (1.0f / 16777216.0f); }
    };
}
