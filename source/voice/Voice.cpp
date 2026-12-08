#include "voice/Voice.h"

namespace wavelead
{
    void Voice::start (int newNote, float velocity, float startPitch, const VoiceParams& p, dsp::Random& rng) noexcept
    {
        if (! active)
        {
            // Fases aleatórias só com unison: com 1 voz, fase 0 dá ataque mais "punchy".
            for (size_t k = 0; k < osc.size(); ++k)
                osc[k].reset (rng, p.osc[k].voices > 1);

            filter.reset();
            ampEnv.reset();
            filterEnv.reset();
        }

        note         = newNote;
        targetPitch  = static_cast<float> (newNote);
        currentPitch = startPitch;
        velocityGain = 1.0f - p.ampVelocity + p.ampVelocity * velocity;
        active       = true;
        gate         = true;
        sustained    = false;

        ampEnv.noteOn();
        filterEnv.noteOn();
    }

    void Voice::legatoTo (int newNote) noexcept
    {
        note        = newNote;
        targetPitch = static_cast<float> (newNote);
    }

    void Voice::release() noexcept
    {
        gate      = false;
        sustained = false;
        ampEnv.noteOff();
        filterEnv.noteOff();
    }

    void Voice::kill() noexcept
    {
        active = gate = sustained = false;
        ampEnv.reset();
        filterEnv.reset();
    }

    void Voice::render (const VoiceParams& p, float* left, float* right, int numSamples) noexcept
    {
        int pos = 0;

        while (active && pos < numSamples)
        {
            const int len = std::min (controlBlock, numSamples - pos);

            // --- taxa de controle: glide, envelope do filtro, coeficientes ---
            currentPitch = targetPitch + (currentPitch - targetPitch) * p.glideCoef;
            if (std::abs (currentPitch - targetPitch) < 1.0e-4f)
                currentPitch = targetPitch;

            const float pitch = currentPitch + p.pitchBend;

            float fenv = 0.0f;
            for (int i = 0; i < len; ++i)
                fenv = filterEnv.process (p.filterEnv);

            const float cutoffOctaves = fenv * p.filterEnvOctaves + p.keytrack * (pitch - 60.0f) / 12.0f;
            filter.setParameters (p.filterType, p.cutoffHz * std::exp2 (cutoffOctaves), p.resonance, sampleRate);

            // --- taxa de áudio ---
            std::fill (bufL.begin(), bufL.begin() + len, 0.0f);
            std::fill (bufR.begin(), bufR.begin() + len, 0.0f);

            for (size_t k = 0; k < osc.size(); ++k)
            {
                if (p.osc[k].level <= 0.0f)
                    continue;

                osc[k].prepareBlock (p.osc[k], pitch, sampleRate);
                osc[k].processAdd (bufL.data(), bufR.data(), len);
            }

            filter.process (bufL.data(), bufR.data(), len, p.drive);

            for (int i = 0; i < len; ++i)
            {
                const float g = ampEnv.process (p.ampEnv) * velocityGain * outputScale;
                left[pos + i]  += bufL[static_cast<size_t> (i)] * g;
                right[pos + i] += bufR[static_cast<size_t> (i)] * g;
            }

            pos += len;

            if (ampEnv.isIdle())
                kill();
        }
    }
}
