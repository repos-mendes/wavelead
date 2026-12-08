#pragma once

#include <array>
#include "dsp/filters/LadderFilter.h"
#include "dsp/filters/SvfFilter.h"

namespace wavelead::dsp
{
    enum class FilterType : int { Ladder24, LP12, LP24, HP12, BP12, Notch };

    // Filtro estéreo de uma voz: escolhe o algoritmo e aplica drive pré-filtro.
    class VoiceFilter
    {
    public:
        void reset() noexcept
        {
            for (size_t ch = 0; ch < 2; ++ch)
            {
                ladder[ch].reset();
                svfA[ch].reset();
                svfB[ch].reset();
            }
        }

        // Chamado a cada bloco de controle (cutoff já inclui envelope e key tracking).
        void setParameters (FilterType newType, float cutoffHz, float resonance, double sampleRate) noexcept
        {
            type = newType;
            const auto fc  = std::clamp (static_cast<double> (cutoffHz), 20.0, std::min (20000.0, sampleRate * 0.45));
            const auto g   = static_cast<float> (std::tan (pi * fc / sampleRate));
            const auto res = std::clamp (resonance, 0.0f, 1.0f);

            for (size_t ch = 0; ch < 2; ++ch)
            {
                switch (type)
                {
                    case FilterType::Ladder24:
                        ladder[ch].setCoefficients (g, res * 4.0f);
                        break;

                    case FilterType::LP24:
                        // Dois estágios com Qs de Butterworth de 4ª ordem; a ressonância vai no segundo.
                        svfA[ch].setCoefficients (g, 1.848f);
                        svfB[ch].setCoefficients (g, 0.765f - 0.745f * res);
                        break;

                    case FilterType::LP12:
                    case FilterType::HP12:
                    case FilterType::BP12:
                    case FilterType::Notch:
                        svfA[ch].setCoefficients (g, 2.0f - 1.98f * res);
                        break;
                }
            }
        }

        void process (float* left, float* right, int numSamples, float drive) noexcept
        {
            const bool useDrive  = drive > 0.001f;
            const float preGain  = 1.0f + drive * 8.0f;
            const float postGain = 1.0f / (1.0f + drive * 2.0f);

            float* channels[] = { left, right };

            for (size_t ch = 0; ch < 2; ++ch)
            {
                float* buf = channels[ch];

                for (int i = 0; i < numSamples; ++i)
                {
                    float x = buf[i];
                    if (useDrive)
                        x = fastTanh (x * preGain) * postGain;

                    buf[i] = processSample (ch, x);
                }
            }
        }

    private:
        float processSample (size_t ch, float x) noexcept
        {
            switch (type)
            {
                case FilterType::Ladder24: return ladder[ch].process (x);
                case FilterType::LP12:     return svfA[ch].process (x).low;
                case FilterType::LP24:     return svfB[ch].process (svfA[ch].process (x).low).low;
                case FilterType::HP12:     return svfA[ch].process (x).high;
                case FilterType::BP12:     return svfA[ch].process (x).band;
                case FilterType::Notch:
                {
                    const auto o = svfA[ch].process (x);
                    return o.low + o.high;
                }
            }
            return x;
        }

        FilterType type = FilterType::Ladder24;
        std::array<LadderFilter, 2> ladder {};
        std::array<SvfFilter, 2> svfA {}, svfB {};
    };
}
