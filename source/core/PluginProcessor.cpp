#include "core/PluginProcessor.h"
#include "core/Parameters.h"
#include "gui/PluginEditor.h"
#include "sequencer/PatternIO.h"

namespace wavelead
{
    WaveLeadProcessor::WaveLeadProcessor()
        : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          apvts (*this, nullptr, "WaveLeadState", params::createLayout())
    {
        cacheParameterPointers();
    }

    void WaveLeadProcessor::cacheParameterPointers()
    {
        auto get = [this] (const juce::String& id)
        {
            auto* p = apvts.getRawParameterValue (id);
            jassert (p != nullptr);
            return p;
        };

        for (int i = 0; i < 2; ++i)
        {
            auto& o = raw.osc[static_cast<size_t> (i)];
            o.wave   = get (params::osc (i, "wave"));
            o.oct    = get (params::osc (i, "oct"));
            o.semi   = get (params::osc (i, "semi"));
            o.fine   = get (params::osc (i, "fine"));
            o.pw     = get (params::osc (i, "pw"));
            o.level  = get (params::osc (i, "level"));
            o.voices = get (params::osc (i, "voices"));
            o.detune = get (params::osc (i, "detune"));
            o.spread = get (params::osc (i, "spread"));
        }

        raw.filterType  = get (params::filterType);
        raw.cutoff      = get (params::filterCutoff);
        raw.res         = get (params::filterRes);
        raw.drive       = get (params::filterDrive);
        raw.filterEnv   = get (params::filterEnvAmt);
        raw.keytrack    = get (params::filterKeytrack);
        raw.fA          = get (params::fenvAttack);
        raw.fD          = get (params::fenvDecay);
        raw.fS          = get (params::fenvSustain);
        raw.fR          = get (params::fenvRelease);
        raw.aA          = get (params::ampAttack);
        raw.aD          = get (params::ampDecay);
        raw.aS          = get (params::ampSustain);
        raw.aR          = get (params::ampRelease);
        raw.ampVelocity = get (params::ampVelocity);
        raw.mode        = get (params::voiceMode);
        raw.polyphony   = get (params::polyphony);
        raw.glide       = get (params::glideTime);
        raw.bendRange   = get (params::bendRange);
        raw.master      = get (params::masterGain);
        raw.tempo       = get (params::tempo);
    }

    EngineParams WaveLeadProcessor::readEngineParams() const noexcept
    {
        auto f = [] (std::atomic<float>* p) { return p->load (std::memory_order_relaxed); };
        auto i = [&f] (std::atomic<float>* p) { return juce::roundToInt (f (p)); };

        EngineParams e;

        for (size_t k = 0; k < 2; ++k)
        {
            const auto& o = raw.osc[k];
            auto& s = e.osc[k];
            s.wave        = static_cast<dsp::Waveform> (i (o.wave));
            s.pitchOffset = static_cast<float> (i (o.oct) * 12 + i (o.semi)) + f (o.fine) / 100.0f;
            s.pulseWidth  = f (o.pw);
            s.level       = f (o.level);
            s.voices      = i (o.voices);
            s.detune      = f (o.detune);
            s.spread      = f (o.spread);
        }

        e.filterType      = static_cast<dsp::FilterType> (i (raw.filterType));
        e.cutoffHz        = f (raw.cutoff);
        e.resonance       = f (raw.res);
        e.drive           = f (raw.drive);
        e.filterEnvAmount = f (raw.filterEnv);
        e.keytrack        = f (raw.keytrack);
        e.filterEnv       = { f (raw.fA), f (raw.fD), f (raw.fS), f (raw.fR) };
        e.ampEnv          = { f (raw.aA), f (raw.aD), f (raw.aS), f (raw.aR) };
        e.ampVelocity     = f (raw.ampVelocity);
        e.mode            = static_cast<VoiceMode> (i (raw.mode));
        e.polyphony       = i (raw.polyphony);
        e.glideTime       = f (raw.glide);
        e.bendRange       = static_cast<float> (i (raw.bendRange));
        return e;
    }

    void WaveLeadProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
    {
        engine.setParams (readEngineParams());
        engine.prepare (sampleRate);
        sequencer.prepare (sampleRate);
        keyboardState.reset();
        scratch.assign (static_cast<size_t> (juce::jmax (samplesPerBlock, 512)), 0.0f);

        masterGain.reset (sampleRate, 0.02);
        masterGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (raw.master->load()));
    }

    bool WaveLeadProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
    {
        const auto& out = layouts.getMainOutputChannelSet();
        return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
    }

    void WaveLeadProcessor::handleMidi (const juce::MidiMessage& m) noexcept
    {
        if (m.isNoteOn())
            engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff())
            engine.noteOff (m.getNoteNumber());
        else if (m.isPitchWheel())
            engine.setPitchWheel (static_cast<float> (m.getPitchWheelValue() - 8192) / 8192.0f);
        else if (m.isSustainPedalOn())
            engine.setSustainPedal (true);
        else if (m.isSustainPedalOff())
            engine.setSustainPedal (false);
        else if (m.isAllNotesOff() || m.isAllSoundOff())
            engine.allNotesOff();
    }

    void WaveLeadProcessor::renderRange (juce::AudioBuffer<float>& buffer, int start, int numSamples) noexcept
    {
        if (buffer.getNumChannels() >= 2)
        {
            engine.render (buffer.getWritePointer (0, start), buffer.getWritePointer (1, start), numSamples);
            return;
        }

        // Saída mono: renderiza em pedaços do tamanho do buffer temporário e soma L+R.
        auto* out = buffer.getWritePointer (0, start);
        const int chunk = static_cast<int> (scratch.size());

        for (int done = 0; done < numSamples; done += chunk)
        {
            const int len = juce::jmin (chunk, numSamples - done);
            engine.render (out + done, scratch.data(), len);
            for (int i = 0; i < len; ++i)
                out[done + i] = 0.5f * (out[done + i] + scratch[static_cast<size_t> (i)]);
        }
    }

    void WaveLeadProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
    {
        juce::ScopedNoDenormals noDenormals;
        const int numSamples = buffer.getNumSamples();

        // Piano roll interno: eventos com precisão de amostra, mesclados ao MIDI do host.
        const auto transport = updateTransport (numSamples);
        const Pattern* pattern = patternStore.acquire();
        const int numEvents = sequencer.process (pattern, transport, numSamples, seqEvents.data(), static_cast<int> (seqEvents.size()));

        for (int i = 0; i < numEvents; ++i)
        {
            const auto& ev = seqEvents[static_cast<size_t> (i)];
            midi.addEvent (ev.noteOn ? juce::MidiMessage::noteOn (1, ev.pitch, ev.velocity)
                                     : juce::MidiMessage::noteOff (1, ev.pitch),
                           ev.sampleOffset);
        }

        if (transport.playing && pattern->lengthBeats > 0.0)
        {
            const double endPpq = transport.ppq + numSamples * transport.bpm / 60.0 / getSampleRate();
            playheadBeat.store (std::fmod (std::max (endPpq, 0.0), pattern->lengthBeats));
        }
        else
        {
            playheadBeat.store (-1.0);
        }

        // Notas do teclado na tela entram no mesmo fluxo MIDI do host.
        keyboardState.processNextMidiBuffer (midi, 0, numSamples, true);
        engine.setParams (readEngineParams());

        // Renderiza entre eventos MIDI para timing sample-accurate.
        int pos = 0;
        for (const auto meta : midi)
        {
            const int eventPos = juce::jlimit (0, numSamples, meta.samplePosition);
            if (eventPos > pos)
            {
                renderRange (buffer, pos, eventPos - pos);
                pos = eventPos;
            }
            handleMidi (meta.getMessage());
        }

        if (pos < numSamples)
            renderRange (buffer, pos, numSamples - pos);

        masterGain.setTargetValue (juce::Decibels::decibelsToGain (raw.master->load()));
        masterGain.applyGain (buffer, numSamples);

        scope.push (buffer.getReadPointer (0), numSamples);
    }

    Transport WaveLeadProcessor::updateTransport (int numSamples) noexcept
    {
        Transport t;
        t.bpm = raw.tempo->load();
        bool host = false;

        if (auto* ph = getPlayHead())
        {
            if (const auto pos = ph->getPosition())
            {
                if (const auto bpm = pos->getBpm())
                    t.bpm = *bpm;

                if (pos->getIsPlaying())
                {
                    if (const auto ppq = pos->getPpqPosition())
                    {
                        t.playing = true;
                        t.ppq = *ppq;
                        host = true;
                    }
                }
            }
        }

        if (host)
        {
            internalPlaying.store (false); // o host assumiu: ao parar, não retoma o transporte interno
        }
        else
        {
            if (internalRestart.exchange (false))
                internalPpq = 0.0;

            t.playing = internalPlaying.load();
            t.ppq = internalPpq;

            if (t.playing)
                internalPpq += numSamples * t.bpm / 60.0 / getSampleRate();
        }

        hostSynced.store (host);
        transportPlaying.store (t.playing);
        currentBpm.store (t.bpm);
        return t;
    }

    void WaveLeadProcessor::setInternalPlaying (bool shouldPlay) noexcept
    {
        if (shouldPlay && ! internalPlaying.load())
            internalRestart.store (true);

        internalPlaying.store (shouldPlay);
    }

    juce::AudioProcessorEditor* WaveLeadProcessor::createEditor()
    {
        return new WaveLeadEditor (*this);
    }

    void WaveLeadProcessor::getStateInformation (juce::MemoryBlock& dest)
    {
        auto state = apvts.copyState();
        state.appendChild (patternio::toValueTree (*patternStore.get()), nullptr);

        if (auto xml = state.createXml())
            copyXmlToBinary (*xml, dest);
    }

    void WaveLeadProcessor::setStateInformation (const void* data, int size)
    {
        if (auto xml = getXmlFromBinary (data, size))
        {
            if (! xml->hasTagName (apvts.state.getType()))
                return;

            auto state = juce::ValueTree::fromXml (*xml);
            const auto pattern = state.getChildWithName (patternio::patternTag);

            // O PatternController detecta a nova versão e recarrega a GUI.
            patternStore.publish (pattern.isValid() ? patternio::fromValueTree (pattern) : Pattern {});
            state.removeChild (pattern, nullptr);
            apvts.replaceState (state);
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new wavelead::WaveLeadProcessor();
}
