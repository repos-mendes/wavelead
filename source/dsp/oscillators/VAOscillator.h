#pragma once

#include "dsp/Common.h"

namespace wavelead::dsp
{
    enum class Waveform : int { Saw, Square, Triangle, Sine };

    // Oscilador "analógico virtual" com correção PolyBLEP contra aliasing.
    class VAOscillator
    {
    public:
        void reset (double startPhase = 0.0) noexcept
        {
            phase = startPhase;
            // Inicializa o integrador do triângulo no valor correto para a fase.
            tri = phase < 0.5 ? -1.0 + 4.0 * phase : 3.0 - 4.0 * phase;
        }

        // dt = frequência / sampleRate (deve ser < 0.5). pulseWidth em (0, 1).
        float process (double dt, Waveform wave, double pulseWidth) noexcept
        {
            double out = 0.0;

            switch (wave)
            {
                case Waveform::Saw:
                    out = 2.0 * phase - 1.0 - polyBlep (phase, dt);
                    break;

                case Waveform::Square:
                    out = pulse (dt, pulseWidth);
                    break;

                case Waveform::Triangle:
                    // Quadrada band-limited integrada por um integrador com leve vazamento.
                    tri = 4.0 * dt * pulse (dt, 0.5) + (1.0 - dt) * tri;
                    out = tri;
                    break;

                case Waveform::Sine:
                    out = std::sin (2.0 * pi * phase);
                    break;
            }

            phase += dt;
            if (phase >= 1.0)
                phase -= 1.0;

            return static_cast<float> (out);
        }

    private:
        static double polyBlep (double t, double dt) noexcept
        {
            if (t < dt)
            {
                t /= dt;
                return t + t - t * t - 1.0;
            }
            if (t > 1.0 - dt)
            {
                t = (t - 1.0) / dt;
                return t * t + t + t + 1.0;
            }
            return 0.0;
        }

        double pulse (double dt, double pw) const noexcept
        {
            double fallPhase = phase - pw;
            if (fallPhase < 0.0)
                fallPhase += 1.0;

            return (phase < pw ? 1.0 : -1.0) + polyBlep (phase, dt) - polyBlep (fallPhase, dt);
        }

        double phase = 0.0;
        double tri = -1.0;
    };
}
