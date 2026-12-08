#pragma once

#include "voice/Voice.h"

namespace wavelead
{
    enum class VoiceMode : int { Poly, Mono, Legato };

    struct AdsrTimes
    {
        float attack = 0.005f, decay = 0.3f, sustain = 0.8f, release = 0.3f;
    };

    // Parâmetros "crus" (como o usuário vê), lidos do host a cada bloco.
    struct EngineParams
    {
        std::array<dsp::OscSettings, 2> osc {};

        dsp::FilterType filterType = dsp::FilterType::Ladder24;
        float cutoffHz       = 2000.0f;
        float resonance      = 0.0f;
        float drive          = 0.0f;
        float filterEnvAmount = 0.0f; // -1..1 (= ±8 oitavas)
        float keytrack       = 0.0f;

        AdsrTimes ampEnv, filterEnv;
        float ampVelocity = 0.7f;

        VoiceMode mode   = VoiceMode::Poly;
        int polyphony    = 8;
        float glideTime  = 0.0f; // segundos
        float bendRange  = 2.0f; // semitons
    };

    // Motor de síntese independente do JUCE: recebe eventos de nota e renderiza estéreo.
    class SynthEngine
    {
    public:
        static constexpr int maxVoices = 16;
        static constexpr float filterEnvMaxOctaves = 8.0f;

        void prepare (double sampleRate) noexcept;
        void setParams (const EngineParams&) noexcept;

        void noteOn (int note, float velocity) noexcept;
        void noteOff (int note) noexcept;
        void setSustainPedal (bool down) noexcept;
        void setPitchWheel (float normalised) noexcept; // -1..1
        void allNotesOff() noexcept;

        // Limpa e preenche left/right com numSamples amostras.
        void render (float* left, float* right, int numSamples) noexcept;

        int getActiveVoiceCount() const noexcept;
        const Voice& getVoice (int index) const noexcept { return voices[static_cast<size_t> (index)]; }

    private:
        void polyNoteOn (int note, float velocity) noexcept;
        void polyNoteOff (int note) noexcept;
        void monoNoteOn (int note, float velocity) noexcept;
        void monoNoteOff (int note) noexcept;
        Voice& findPolyVoice (int note) noexcept;
        void removeFromStack (int note) noexcept;
        bool glideEnabled() const noexcept { return params.glideTime > 0.001f; }

        double sampleRate = 44100.0;
        EngineParams params;
        VoiceParams voiceParams;
        std::array<Voice, maxVoices> voices {};
        dsp::Random rng;

        std::array<int, 128> noteStack {};
        int stackSize = 0;

        float pitchWheel = 0.0f;
        float lastNotePitch = 60.0f;
        bool sustainDown = false;
        std::uint64_t ageCounter = 0;
    };
}
