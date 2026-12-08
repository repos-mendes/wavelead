#pragma once

#include <array>
#include "dsp/oscillators/VAOscillator.h"

namespace wavelead::dsp
{
    struct OscSettings
    {
        Waveform wave     = Waveform::Saw;
        float pulseWidth  = 0.5f;
        float pitchOffset = 0.0f;  // semitons (oitava*12 + semitom + cents/100)
        float level       = 1.0f;
        int   voices      = 1;     // 1..16
        float detune      = 0.0f;  // 0..1
        float spread      = 0.0f;  // 0..1 (abertura estéreo)
    };

    // Pilha de até 16 osciladores desafinados e espalhados no estéreo (supersaw).
    class UnisonOscillator
    {
    public:
        static constexpr int maxVoices = 16;
        static constexpr float maxDetuneSemitones = 1.0f;

        void reset (Random& rng, bool randomPhase) noexcept
        {
            for (auto& o : oscs)
                o.reset (randomPhase ? rng.nextFloat() : 0.0);
        }

        // Chamado a cada bloco de controle: recalcula frequências e ganhos.
        void prepareBlock (const OscSettings& s, float baseNote, double sampleRate) noexcept
        {
            numActive  = std::clamp (s.voices, 1, maxVoices);
            wave       = s.wave;
            pulseWidth = std::clamp (s.pulseWidth, 0.02f, 0.98f);

            // Curva quase quadrática: mais resolução nos detunes sutis.
            const float detuneAmount = (s.detune * s.detune * 0.85f + s.detune * 0.15f) * maxDetuneSemitones;
            const float norm = s.level / std::sqrt (static_cast<float> (numActive));

            for (size_t i = 0; i < static_cast<size_t> (numActive); ++i)
            {
                const float pos = numActive == 1 ? 0.0f : -1.0f + 2.0f * static_cast<float> (i) / static_cast<float> (numActive - 1);

                const double hz = noteToHz (baseNote + s.pitchOffset + pos * detuneAmount);
                dt[i] = std::min (hz / sampleRate, 0.45);

                // Pan com potência constante; centro = ganho unitário em cada canal.
                const float angle = (pos * s.spread + 1.0f) * static_cast<float> (pi) * 0.25f;
                gainL[i] = std::cos (angle) * 1.41421356f * norm;
                gainR[i] = std::sin (angle) * 1.41421356f * norm;
            }
        }

        void processAdd (float* left, float* right, int numSamples) noexcept
        {
            for (size_t v = 0; v < static_cast<size_t> (numActive); ++v)
            {
                auto& o = oscs[v];
                const double d = dt[v];
                const float gl = gainL[v], gr = gainR[v];

                for (int i = 0; i < numSamples; ++i)
                {
                    const float s = o.process (d, wave, pulseWidth);
                    left[i]  += s * gl;
                    right[i] += s * gr;
                }
            }
        }

    private:
        std::array<VAOscillator, maxVoices> oscs {};
        std::array<double, maxVoices> dt {};
        std::array<float, maxVoices> gainL {}, gainR {};
        int numActive = 1;
        Waveform wave = Waveform::Saw;
        double pulseWidth = 0.5;
    };
}
