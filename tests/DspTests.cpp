#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <vector>

#include "dsp/envelopes/Envelope.h"
#include "dsp/filters/VoiceFilter.h"
#include "dsp/oscillators/UnisonOscillator.h"

using namespace wavelead::dsp;

namespace
{
    constexpr double sampleRate = 48000.0;

    int countRisingZeroCrossings (const std::vector<float>& x)
    {
        int count = 0;
        for (size_t i = 1; i < x.size(); ++i)
            if (x[i - 1] < 0.0f && x[i] >= 0.0f)
                ++count;
        return count;
    }
}

TEST_CASE ("Oscillators run at the requested frequency and stay bounded")
{
    const auto wave = GENERATE (Waveform::Saw, Waveform::Square, Waveform::Triangle, Waveform::Sine);
    const double freq = 440.0;

    VAOscillator osc;
    osc.reset (0.1);

    std::vector<float> out (static_cast<size_t> (sampleRate)); // 1 segundo
    for (auto& s : out)
        s = osc.process (freq / sampleRate, wave, 0.5);

    CAPTURE (static_cast<int> (wave));
    CHECK (countRisingZeroCrossings (out) == Catch::Approx (440).margin (1));

    for (auto s : out)
        REQUIRE (std::abs (s) < 1.2f);
}

TEST_CASE ("Unison spreads voices across the stereo field")
{
    Random rng;
    UnisonOscillator osc;
    osc.reset (rng, true);

    OscSettings s;
    s.voices = 7;
    s.detune = 0.5f;
    s.spread = 1.0f;
    osc.prepareBlock (s, 60.0f, sampleRate);

    std::vector<float> l (4800, 0.0f), r (4800, 0.0f);
    osc.processAdd (l.data(), r.data(), 4800);

    // Com spread máximo os canais não podem ser idênticos.
    double diff = 0.0;
    for (size_t i = 0; i < l.size(); ++i)
        diff += std::abs (l[i] - r[i]);
    CHECK (diff > 10.0);
}

TEST_CASE ("Filters stay stable at maximum resonance and drive")
{
    const auto type   = GENERATE (FilterType::Ladder24, FilterType::LP12, FilterType::LP24,
                                  FilterType::HP12, FilterType::BP12, FilterType::Notch);
    const auto cutoff = GENERATE (40.0f, 1000.0f, 19000.0f);

    VoiceFilter f;
    f.reset();
    f.setParameters (type, cutoff, 1.0f, sampleRate);

    Random rng;
    std::vector<float> l (48000), r (48000);
    for (size_t i = 0; i < l.size(); ++i)
        l[i] = r[i] = rng.nextFloat() * 2.0f - 1.0f;

    f.process (l.data(), r.data(), static_cast<int> (l.size()), 1.0f);

    CAPTURE (static_cast<int> (type), cutoff);
    for (auto s : l)
    {
        REQUIRE (std::isfinite (s));
        REQUIRE (std::abs (s) < 20.0f);
    }
}

TEST_CASE ("Ladder low-pass attenuates content far above cutoff")
{
    VoiceFilter f;
    f.setParameters (FilterType::Ladder24, 200.0f, 0.0f, sampleRate);

    VAOscillator osc;
    std::vector<float> l (48000), r (48000);
    for (size_t i = 0; i < l.size(); ++i)
        l[i] = r[i] = osc.process (5000.0 / sampleRate, Waveform::Sine, 0.5) * 0.5f;

    f.process (l.data(), r.data(), static_cast<int> (l.size()), 0.0f);

    float peak = 0.0f;
    for (size_t i = 24000; i < l.size(); ++i)
        peak = std::max (peak, std::abs (l[i]));

    CHECK (peak < 0.001f); // 4+ oitavas acima do corte com 24 dB/oct: > -60 dB
}

TEST_CASE ("ADSR envelope goes through all stages")
{
    EnvelopeCoeffs c;
    c.set (0.01f, 0.1f, 0.5f, 0.1f, sampleRate);

    Envelope env;
    env.noteOn();
    CHECK (env.getStage() == Envelope::Stage::Attack);

    for (int i = 0; i < 48000 / 2; ++i)
        env.process (c);

    CHECK (env.getStage() == Envelope::Stage::Sustain);
    CHECK (env.getValue() == Catch::Approx (0.5f));

    env.noteOff();
    for (int i = 0; i < 48000; ++i)
        env.process (c);

    CHECK (env.isIdle());
    CHECK (env.getValue() == 0.0f);
}
