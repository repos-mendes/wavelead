#include "voice/SynthEngine.h"

namespace wavelead
{
    void SynthEngine::prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        for (auto& v : voices)
        {
            v.prepare (sampleRate);
            v.kill();
        }
        stackSize = 0;
        sustainDown = false;
        setParams (params);
    }

    void SynthEngine::setParams (const EngineParams& p) noexcept
    {
        if (p.mode != params.mode)
            allNotesOff();

        params = p;

        auto& vp = voiceParams;
        vp.osc              = p.osc;
        vp.filterType       = p.filterType;
        vp.cutoffHz         = p.cutoffHz;
        vp.resonance        = p.resonance;
        vp.drive            = p.drive;
        vp.filterEnvOctaves = p.filterEnvAmount * filterEnvMaxOctaves;
        vp.keytrack         = p.keytrack;
        vp.ampVelocity      = p.ampVelocity;
        vp.pitchBend        = pitchWheel * p.bendRange;

        vp.ampEnv.set (p.ampEnv.attack, p.ampEnv.decay, p.ampEnv.sustain, p.ampEnv.release, sampleRate);
        vp.filterEnv.set (p.filterEnv.attack, p.filterEnv.decay, p.filterEnv.sustain, p.filterEnv.release, sampleRate);

        // Glide exponencial: ~98% do caminho em glideTime (4 constantes de tempo).
        vp.glideCoef = glideEnabled()
                         ? static_cast<float> (std::exp (-Voice::controlBlock / (p.glideTime * 0.25 * sampleRate)))
                         : 0.0f;
    }

    void SynthEngine::noteOn (int note, float velocity) noexcept
    {
        note = std::clamp (note, 0, 127);

        if (params.mode == VoiceMode::Poly)
            polyNoteOn (note, velocity);
        else
            monoNoteOn (note, velocity);
    }

    void SynthEngine::noteOff (int note) noexcept
    {
        if (params.mode == VoiceMode::Poly)
            polyNoteOff (note);
        else
            monoNoteOff (note);
    }

    void SynthEngine::setSustainPedal (bool down) noexcept
    {
        sustainDown = down;

        if (! down)
            for (auto& v : voices)
                if (v.isActive() && v.isSustained())
                    v.release();
    }

    void SynthEngine::setPitchWheel (float normalised) noexcept
    {
        pitchWheel = std::clamp (normalised, -1.0f, 1.0f);
        voiceParams.pitchBend = pitchWheel * params.bendRange;
    }

    void SynthEngine::allNotesOff() noexcept
    {
        stackSize = 0;
        for (auto& v : voices)
            if (v.isActive())
                v.release();
    }

    void SynthEngine::render (float* left, float* right, int numSamples) noexcept
    {
        std::fill (left, left + numSamples, 0.0f);
        std::fill (right, right + numSamples, 0.0f);

        for (auto& v : voices)
            if (v.isActive())
                v.render (voiceParams, left, right, numSamples);
    }

    int SynthEngine::getActiveVoiceCount() const noexcept
    {
        return static_cast<int> (std::count_if (voices.begin(), voices.end(), [] (const Voice& v) { return v.isActive(); }));
    }

    // ---------------------------------------------------------------- poly

    Voice& SynthEngine::findPolyVoice (int note) noexcept
    {
        // 1) Mesma nota ainda soando (ex.: em release): redispara a mesma voz.
        for (auto& v : voices)
            if (v.isActive() && v.getNote() == note)
                return v;

        const auto limit = static_cast<size_t> (std::clamp (params.polyphony, 1, maxVoices));

        // 2) Voz livre dentro do limite de polifonia.
        for (size_t i = 0; i < limit; ++i)
            if (! voices[i].isActive())
                return voices[i];

        // 3) Roubo: a mais antiga em release; senão, a mais antiga de todas.
        Voice* oldestReleased = nullptr;
        Voice* oldest = &voices[0];

        for (size_t i = 0; i < limit; ++i)
        {
            auto& v = voices[i];
            if (v.getAge() < oldest->getAge())
                oldest = &v;
            if (! v.isGateOn() && (oldestReleased == nullptr || v.getAge() < oldestReleased->getAge()))
                oldestReleased = &v;
        }

        return oldestReleased != nullptr ? *oldestReleased : *oldest;
    }

    void SynthEngine::polyNoteOn (int note, float velocity) noexcept
    {
        auto& v = findPolyVoice (note);
        const float startPitch = glideEnabled() ? lastNotePitch : static_cast<float> (note);

        v.start (note, velocity, startPitch, voiceParams, rng);
        v.setAge (++ageCounter);
        lastNotePitch = static_cast<float> (note);
    }

    void SynthEngine::polyNoteOff (int note) noexcept
    {
        for (auto& v : voices)
        {
            if (! v.isActive() || ! v.isGateOn() || v.getNote() != note || v.isSustained())
                continue;

            if (sustainDown)
                v.setSustained (true);
            else
                v.release();
        }
    }

    // ---------------------------------------------------------------- mono / legato

    void SynthEngine::removeFromStack (int note) noexcept
    {
        auto* end = noteStack.data() + stackSize;
        auto* it  = std::remove (noteStack.data(), end, note);
        stackSize = static_cast<int> (it - noteStack.data());
    }

    void SynthEngine::monoNoteOn (int note, float velocity) noexcept
    {
        removeFromStack (note);
        if (stackSize < static_cast<int> (noteStack.size()))
            noteStack[static_cast<size_t> (stackSize++)] = note;

        auto& v = voices[0];
        const bool overlapping = v.isActive() && v.isGateOn();

        if (overlapping && params.mode == VoiceMode::Legato)
        {
            v.legatoTo (note); // sem redisparar envelopes; glide se ativado
            v.setSustained (false);
            return;
        }

        // Mono: sempre redispara; o glide parte do pitch atual se a voz ainda soa.
        const float startPitch = (glideEnabled() && v.isActive()) ? v.getCurrentPitch() : static_cast<float> (note);
        v.start (note, velocity, startPitch, voiceParams, rng);
        v.setAge (++ageCounter);
    }

    void SynthEngine::monoNoteOff (int note) noexcept
    {
        const bool wasCurrent = stackSize > 0 && noteStack[static_cast<size_t> (stackSize - 1)] == note;
        removeFromStack (note);

        auto& v = voices[0];
        if (! wasCurrent || ! v.isGateOn())
            return;

        if (stackSize > 0)
            v.legatoTo (noteStack[static_cast<size_t> (stackSize - 1)]); // volta à nota anterior ainda pressionada
        else if (sustainDown)
            v.setSustained (true);
        else
            v.release();
    }
}
