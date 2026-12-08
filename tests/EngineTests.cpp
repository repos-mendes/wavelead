#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <chrono>
#include <vector>

#include "voice/SynthEngine.h"

using namespace wavelead;

namespace
{
    constexpr double sampleRate = 48000.0;

    EngineParams makeParams (VoiceMode mode = VoiceMode::Poly)
    {
        EngineParams p;
        p.osc[0].voices = 7;
        p.osc[0].detune = 0.3f;
        p.osc[0].spread = 0.6f;
        p.osc[0].level  = 0.8f;
        p.osc[1].wave   = dsp::Waveform::Square;
        p.osc[1].pitchOffset = -12.0f;
        p.osc[1].level  = 0.4f;
        p.cutoffHz      = 1800.0f;
        p.resonance     = 0.3f;
        p.filterEnvAmount = 0.4f;
        p.ampEnv        = { 0.005f, 0.05f, 0.8f, 0.1f };
        p.mode          = mode;
        return p;
    }

    struct Rendered
    {
        std::vector<float> left, right;
    };

    Rendered render (SynthEngine& e, double seconds)
    {
        const auto n = static_cast<size_t> (seconds * sampleRate);
        Rendered r { std::vector<float> (n), std::vector<float> (n) };

        // Em blocos de 256 amostras, como num host real.
        for (size_t pos = 0; pos < n; pos += 256)
        {
            const auto len = static_cast<int> (std::min<size_t> (256, n - pos));
            e.render (r.left.data() + pos, r.right.data() + pos, len);
        }
        return r;
    }

    SynthEngine makeEngine (const EngineParams& p)
    {
        SynthEngine e;
        e.setParams (p);
        e.prepare (sampleRate);
        return e;
    }
}

TEST_CASE ("Poly engine renders a bounded, non-silent chord")
{
    auto e = makeEngine (makeParams());
    for (int n : { 48, 55, 60, 63, 67 })
        e.noteOn (n, 0.9f);

    const auto out = render (e, 0.5);

    double energy = 0.0;
    float peak = 0.0f;
    for (size_t i = 0; i < out.left.size(); ++i)
    {
        REQUIRE (std::isfinite (out.left[i]));
        REQUIRE (std::isfinite (out.right[i]));
        energy += out.left[i] * out.left[i];
        peak = std::max (peak, std::abs (out.left[i]));
    }

    const double rms = std::sqrt (energy / static_cast<double> (out.left.size()));
    CHECK (rms > 0.01);
    CHECK (peak < 4.0f);
    CHECK (e.getActiveVoiceCount() == 5);
}

TEST_CASE ("Voices are freed after release")
{
    auto e = makeEngine (makeParams());
    e.noteOn (60, 1.0f);
    render (e, 0.1);
    e.noteOff (60);
    render (e, 1.0);

    CHECK (e.getActiveVoiceCount() == 0);
}

TEST_CASE ("Polyphony limit steals the oldest voice")
{
    auto p = makeParams();
    p.polyphony = 4;
    auto e = makeEngine (p);

    for (int n = 60; n < 66; ++n)
    {
        e.noteOn (n, 1.0f);
        render (e, 0.01);
    }

    CHECK (e.getActiveVoiceCount() == 4);

    // As notas mais recentes (62..65) devem estar soando.
    std::vector<int> notes;
    for (int i = 0; i < SynthEngine::maxVoices; ++i)
        if (e.getVoice (i).isActive())
            notes.push_back (e.getVoice (i).getNote());
    std::sort (notes.begin(), notes.end());
    CHECK (notes == std::vector<int> { 62, 63, 64, 65 });
}

TEST_CASE ("Mono mode returns to the previously held note")
{
    auto e = makeEngine (makeParams (VoiceMode::Mono));
    const auto& v = e.getVoice (0);

    e.noteOn (60, 1.0f);
    e.noteOn (64, 1.0f);
    render (e, 0.05);
    CHECK (v.getNote() == 64);
    CHECK (e.getActiveVoiceCount() == 1);

    e.noteOff (64);
    render (e, 0.05);
    CHECK (v.getNote() == 60);
    CHECK (v.isGateOn());

    e.noteOff (60);
    CHECK_FALSE (v.isGateOn());
}

TEST_CASE ("Legato does not retrigger envelopes; Mono does")
{
    const auto mode = GENERATE (VoiceMode::Mono, VoiceMode::Legato);
    auto e = makeEngine (makeParams (mode));
    const auto& v = e.getVoice (0);

    e.noteOn (60, 1.0f);
    render (e, 0.3);
    REQUIRE (v.getAmpStage() == dsp::Envelope::Stage::Sustain);

    e.noteOn (62, 1.0f);
    const auto expected = mode == VoiceMode::Legato ? dsp::Envelope::Stage::Sustain : dsp::Envelope::Stage::Attack;
    CHECK (v.getAmpStage() == expected);
}

TEST_CASE ("Glide moves pitch gradually towards the new note")
{
    auto p = makeParams (VoiceMode::Legato);
    p.glideTime = 0.2f;
    auto e = makeEngine (p);
    const auto& v = e.getVoice (0);

    e.noteOn (60, 1.0f);
    render (e, 0.05);
    e.noteOn (72, 1.0f);
    render (e, 0.03);

    CHECK (v.getCurrentPitch() > 60.5f);
    CHECK (v.getCurrentPitch() < 71.5f);

    render (e, 0.5);
    CHECK (v.getCurrentPitch() == Catch::Approx (72.0f).margin (0.01));
}

TEST_CASE ("Sustain pedal holds released notes until lifted")
{
    auto e = makeEngine (makeParams());
    const auto& v = e.getVoice (0);

    e.noteOn (60, 1.0f);
    e.setSustainPedal (true);
    e.noteOff (60);
    render (e, 0.3);
    CHECK (v.isGateOn());
    CHECK (v.getAmpStage() == dsp::Envelope::Stage::Sustain);

    e.setSustainPedal (false);
    CHECK_FALSE (v.isGateOn());
}

TEST_CASE ("Switching voice mode releases sounding notes")
{
    auto e = makeEngine (makeParams());
    e.noteOn (60, 1.0f);
    e.noteOn (64, 1.0f);

    e.setParams (makeParams (VoiceMode::Mono));
    for (int i = 0; i < SynthEngine::maxVoices; ++i)
        CHECK_FALSE (e.getVoice (i).isGateOn());
}

// Benchmark (oculto; rodar com: WaveLeadTests "[.bench]")
TEST_CASE ("Benchmark: 8-voice supersaw chord", "[.bench]")
{
    auto p = makeParams();
    p.osc[0].voices = 7;
    p.osc[1].voices = 3;
    auto e = makeEngine (p);
    for (int n : { 48, 52, 55, 60, 64, 67, 71, 74 })
        e.noteOn (n, 0.9f);

    const double seconds = 10.0;
    const auto t0 = std::chrono::steady_clock::now();
    render (e, seconds);
    const double elapsed = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();

    WARN ("8 vozes x (7 + 3 unison): " << (elapsed / seconds * 100.0) << "% de um núcleo de CPU");
    CHECK (elapsed < seconds);
}
