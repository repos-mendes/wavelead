#include "core/PluginProcessor.h"
#include "core/Parameters.h"
#include "gui/PluginEditor.h"
#include "voice/SynthVoice.h"

namespace wavelead
{
    WaveLeadProcessor::WaveLeadProcessor()
        : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          apvts (*this, nullptr, "WaveLeadState", params::createLayout())
    {
        for (int i = 0; i < maxVoices; ++i)
            synth.addVoice (new SynthVoice());

        synth.addSound (new SynthSound());
    }

    void WaveLeadProcessor::prepareToPlay (double sampleRate, int)
    {
        synth.setCurrentPlaybackSampleRate (sampleRate);
        keyboardState.reset();
        masterGain.reset (sampleRate, 0.02);
        masterGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (apvts.getRawParameterValue (params::masterGain)->load()));
    }

    bool WaveLeadProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
    {
        const auto& out = layouts.getMainOutputChannelSet();
        return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
    }

    void WaveLeadProcessor::updateVoiceParameters()
    {
        const juce::ADSR::Parameters adsr {
            apvts.getRawParameterValue (params::ampAttack)->load(),
            apvts.getRawParameterValue (params::ampDecay)->load(),
            apvts.getRawParameterValue (params::ampSustain)->load(),
            apvts.getRawParameterValue (params::ampRelease)->load()
        };

        const auto wave = static_cast<SynthVoice::Wave> (static_cast<int> (apvts.getRawParameterValue (params::oscWave)->load()));

        for (int i = 0; i < synth.getNumVoices(); ++i)
        {
            if (auto* v = dynamic_cast<SynthVoice*> (synth.getVoice (i)))
            {
                v->setAdsr (adsr);
                v->setWave (wave);
            }
        }
    }

    void WaveLeadProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
    {
        juce::ScopedNoDenormals noDenormals;
        buffer.clear();

        // Notas do teclado na tela entram no mesmo fluxo MIDI do host.
        keyboardState.processNextMidiBuffer (midi, 0, buffer.getNumSamples(), true);

        updateVoiceParameters();
        synth.renderNextBlock (buffer, midi, 0, buffer.getNumSamples());

        masterGain.setTargetValue (juce::Decibels::decibelsToGain (apvts.getRawParameterValue (params::masterGain)->load()));
        masterGain.applyGain (buffer, buffer.getNumSamples());
    }

    juce::AudioProcessorEditor* WaveLeadProcessor::createEditor()
    {
        return new WaveLeadEditor (*this);
    }

    void WaveLeadProcessor::getStateInformation (juce::MemoryBlock& dest)
    {
        if (auto xml = apvts.copyState().createXml())
            copyXmlToBinary (*xml, dest);
    }

    void WaveLeadProcessor::setStateInformation (const void* data, int size)
    {
        if (auto xml = getXmlFromBinary (data, size))
            if (xml->hasTagName (apvts.state.getType()))
                apvts.replaceState (juce::ValueTree::fromXml (*xml));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new wavelead::WaveLeadProcessor();
}
