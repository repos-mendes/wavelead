#include "voice/SynthVoice.h"

namespace wavelead
{
    namespace
    {
        // Correção PolyBLEP: suaviza descontinuidades para reduzir aliasing.
        inline double polyBlep (double t, double dt) noexcept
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

        constexpr float pitchBendRange = 2.0f; // semitons
    }

    void SynthVoice::setCurrentPlaybackSampleRate (double newRate)
    {
        SynthesiserVoice::setCurrentPlaybackSampleRate (newRate);
        if (newRate > 0.0)
            adsr.setSampleRate (newRate);
    }

    void SynthVoice::startNote (int midiNote, float velocity, juce::SynthesiserSound*, int pitchWheel)
    {
        currentNote = midiNote;
        level = velocity;
        pitchWheelMoved (pitchWheel);
        phase = 0.0;
        triState = 0.0;
        adsr.noteOn();
    }

    void SynthVoice::stopNote (float, bool allowTailOff)
    {
        if (allowTailOff)
        {
            adsr.noteOff();
        }
        else
        {
            adsr.reset();
            clearCurrentNote();
        }
    }

    void SynthVoice::pitchWheelMoved (int newValue)
    {
        pitchBendSemitones = (static_cast<float> (newValue) - 8192.0f) / 8192.0f * pitchBendRange;
        updateIncrement();
    }

    void SynthVoice::updateIncrement() noexcept
    {
        const auto sr = getSampleRate();
        if (sr <= 0.0)
            return;

        const auto freq = 440.0 * std::pow (2.0, (currentNote + pitchBendSemitones - 69.0) / 12.0);
        increment = freq / sr;
    }

    float SynthVoice::nextSample() noexcept
    {
        const double t = phase, dt = increment;
        double out = 0.0;

        switch (wave)
        {
            case Wave::Saw:
                out = 2.0 * t - 1.0 - polyBlep (t, dt);
                break;

            case Wave::Square:
            case Wave::Triangle:
            {
                double sq = (t < 0.5 ? 1.0 : -1.0) + polyBlep (t, dt) - polyBlep (std::fmod (t + 0.5, 1.0), dt);
                if (wave == Wave::Square)
                {
                    out = sq;
                }
                else
                {
                    // Triângulo = quadrada band-limited integrada (leaky integrator).
                    triState = dt * 4.0 * sq + (1.0 - dt) * triState;
                    out = triState;
                }
                break;
            }

            case Wave::Sine:
                out = std::sin (juce::MathConstants<double>::twoPi * t);
                break;
        }

        phase += dt;
        if (phase >= 1.0)
            phase -= 1.0;

        return static_cast<float> (out);
    }

    void SynthVoice::renderNextBlock (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
    {
        if (! isVoiceActive())
            return;

        if (increment <= 0.0)
            updateIncrement();

        for (int i = 0; i < numSamples; ++i)
        {
            const auto s = nextSample() * adsr.getNextSample() * level * 0.25f;

            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                buffer.addSample (ch, startSample + i, s);

            if (! adsr.isActive())
            {
                clearCurrentNote();
                break;
            }
        }
    }
}
