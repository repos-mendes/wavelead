#pragma once

#include <array>
#include "dsp/envelopes/Envelope.h"
#include "dsp/filters/VoiceFilter.h"
#include "dsp/oscillators/UnisonOscillator.h"

namespace wavelead
{
    // Parâmetros já convertidos para o domínio da voz (calculados uma vez por bloco).
    struct VoiceParams
    {
        std::array<dsp::OscSettings, 2> osc {};

        dsp::FilterType filterType = dsp::FilterType::Ladder24;
        float cutoffHz         = 2000.0f;
        float resonance        = 0.0f;
        float drive            = 0.0f;
        float filterEnvOctaves = 0.0f; // bipolar
        float keytrack         = 0.0f; // 0..1

        dsp::EnvelopeCoeffs ampEnv, filterEnv;
        float ampVelocity = 1.0f;

        float glideCoef = 0.0f; // 0 = sem glide; perto de 1 = glide lento
        float pitchBend = 0.0f; // semitons
    };

    class Voice
    {
    public:
        static constexpr int controlBlock = 16;   // amostras entre atualizações de controle
        static constexpr float outputScale = 0.3f;

        void prepare (double newSampleRate) noexcept { sampleRate = newSampleRate; }

        void start (int note, float velocity, float startPitch, const VoiceParams&, dsp::Random&) noexcept;
        void legatoTo (int note) noexcept;
        void release() noexcept;
        void kill() noexcept;

        void render (const VoiceParams&, float* left, float* right, int numSamples) noexcept;

        void setSustained (bool s) noexcept { sustained = s; }
        bool isSustained() const noexcept   { return sustained; }
        bool isActive() const noexcept      { return active; }
        bool isGateOn() const noexcept      { return gate; }
        int getNote() const noexcept        { return note; }
        float getCurrentPitch() const noexcept { return currentPitch; }
        void setAge (std::uint64_t a) noexcept { age = a; }
        std::uint64_t getAge() const noexcept  { return age; }
        dsp::Envelope::Stage getAmpStage() const noexcept { return ampEnv.getStage(); }

    private:
        double sampleRate = 44100.0;

        std::array<dsp::UnisonOscillator, 2> osc {};
        dsp::VoiceFilter filter;
        dsp::Envelope ampEnv, filterEnv;

        bool active = false, gate = false, sustained = false;
        int note = 60;
        float targetPitch = 60.0f, currentPitch = 60.0f;
        float velocityGain = 1.0f;
        std::uint64_t age = 0;

        std::array<float, controlBlock> bufL {}, bufR {};
    };
}
