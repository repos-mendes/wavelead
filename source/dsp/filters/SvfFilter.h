#pragma once

namespace wavelead::dsp
{
    // State Variable Filter 12 dB/oct (topologia TPT de Andy Simper / Cytomic).
    // Fornece low, band e high simultaneamente e é estável sob modulação rápida.
    class SvfFilter
    {
    public:
        struct Output { float low, band, high; };

        void reset() noexcept { ic1 = ic2 = 0.0f; }

        // g = tan(pi * fc / fs); k = 1/Q (2 = sem ressonância, ~0 = ressonância máxima)
        void setCoefficients (float g, float damping) noexcept
        {
            k  = damping;
            a1 = 1.0f / (1.0f + g * (g + k));
            a2 = g * a1;
            a3 = g * a2;
        }

        Output process (float v0) noexcept
        {
            const float v3 = v0 - ic2;
            const float v1 = a1 * ic1 + a2 * v3;
            const float v2 = ic2 + a2 * ic1 + a3 * v3;
            ic1 = 2.0f * v1 - ic1;
            ic2 = 2.0f * v2 - ic2;
            return { v2, v1, v0 - k * v1 - v2 };
        }

    private:
        float ic1 = 0.0f, ic2 = 0.0f;
        float a1 = 0.0f, a2 = 0.0f, a3 = 0.0f, k = 2.0f;
    };
}
