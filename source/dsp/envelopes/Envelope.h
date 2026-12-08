#pragma once

#include "dsp/Common.h"

namespace wavelead::dsp
{
    // Coeficientes pré-calculados (uma vez por bloco, compartilhados por todas as vozes).
    struct EnvelopeCoeffs
    {
        float attackCoef = 0.0f, attackBase = 1.0f;
        float decayCoef = 0.0f, decayBase = 0.0f;
        float releaseCoef = 0.0f, releaseBase = 0.0f;
        float sustain = 1.0f;

        void set (float attackSec, float decaySec, float sustainLevel, float releaseSec, double sampleRate) noexcept
        {
            // "Target ratios": o ataque mira acima de 1 (curva analógica convexa),
            // decay/release miram levemente abaixo do alvo (curvas exponenciais).
            constexpr double ratioA = 0.3, ratioDR = 0.0001;

            auto coef = [sampleRate] (float seconds, double ratio)
            {
                const double rate = std::max (1.0, static_cast<double> (seconds) * sampleRate);
                return static_cast<float> (std::exp (-std::log ((1.0 + ratio) / ratio) / rate));
            };

            sustain     = std::clamp (sustainLevel, 0.0f, 1.0f);
            attackCoef  = coef (attackSec, ratioA);
            attackBase  = static_cast<float> ((1.0 + ratioA) * (1.0 - attackCoef));
            decayCoef   = coef (decaySec, ratioDR);
            decayBase   = static_cast<float> ((sustain - ratioDR) * (1.0 - decayCoef));
            releaseCoef = coef (releaseSec, ratioDR);
            releaseBase = static_cast<float> (-ratioDR * (1.0 - releaseCoef));
        }
    };

    // ADSR exponencial. noteOn() parte do nível atual, evitando cliques ao redisparar.
    class Envelope
    {
    public:
        enum class Stage { Idle, Attack, Decay, Sustain, Release };

        void reset() noexcept   { stage = Stage::Idle; value = 0.0f; }
        void noteOn() noexcept  { stage = Stage::Attack; }
        void noteOff() noexcept { if (stage != Stage::Idle) stage = Stage::Release; }

        float process (const EnvelopeCoeffs& c) noexcept
        {
            switch (stage)
            {
                case Stage::Idle:
                    break;

                case Stage::Attack:
                    value = c.attackBase + value * c.attackCoef;
                    if (value >= 1.0f)
                    {
                        value = 1.0f;
                        stage = Stage::Decay;
                    }
                    break;

                case Stage::Decay:
                    value = c.decayBase + value * c.decayCoef;
                    if (value <= c.sustain)
                    {
                        value = c.sustain;
                        stage = Stage::Sustain;
                    }
                    break;

                case Stage::Sustain:
                    value = c.sustain;
                    break;

                case Stage::Release:
                    value = c.releaseBase + value * c.releaseCoef;
                    if (value <= 0.0f)
                    {
                        value = 0.0f;
                        stage = Stage::Idle;
                    }
                    break;
            }

            return value;
        }

        Stage getStage() const noexcept { return stage; }
        bool isIdle() const noexcept    { return stage == Stage::Idle; }
        float getValue() const noexcept { return value; }

    private:
        Stage stage = Stage::Idle;
        float value = 0.0f;
    };
}
