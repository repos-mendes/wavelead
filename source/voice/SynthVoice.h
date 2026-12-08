#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

namespace wavelead
{
    // Voz provisória da Fase 0: oscilador band-limited (PolyBLEP) + ADSR.
    // Será substituída pelo motor completo (osciladores, filtros, modulação) na Fase 1.
    struct SynthSound final : juce::SynthesiserSound
    {
        bool appliesToNote (int) override    { return true; }
        bool appliesToChannel (int) override { return true; }
    };

    class SynthVoice final : public juce::SynthesiserVoice
    {
    public:
        enum class Wave { Saw, Square, Triangle, Sine };

        void setWave (Wave w) noexcept                          { wave = w; }
        void setAdsr (const juce::ADSR::Parameters& p) noexcept { adsr.setParameters (p); }

        bool canPlaySound (juce::SynthesiserSound* s) override { return dynamic_cast<SynthSound*> (s) != nullptr; }

        void startNote (int midiNote, float velocity, juce::SynthesiserSound*, int pitchWheel) override;
        void stopNote (float velocity, bool allowTailOff) override;
        void pitchWheelMoved (int newValue) override;
        void controllerMoved (int, int) override {}
        void renderNextBlock (juce::AudioBuffer<float>&, int startSample, int numSamples) override;
        void setCurrentPlaybackSampleRate (double newRate) override;

    private:
        float nextSample() noexcept;
        void updateIncrement() noexcept;

        Wave wave = Wave::Saw;
        juce::ADSR adsr;
        double phase = 0.0, increment = 0.0;
        double triState = 0.0;
        int currentNote = 60;
        float pitchBendSemitones = 0.0f;
        float level = 0.0f;
    };
}
