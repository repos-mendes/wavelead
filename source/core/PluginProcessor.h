#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/ScopeBuffer.h"
#include "sequencer/PatternController.h"
#include "sequencer/PatternPresets.h"
#include "sequencer/Sequencer.h"
#include "voice/SynthEngine.h"

namespace wavelead
{
    class WaveLeadProcessor final : public juce::AudioProcessor
    {
    public:
        WaveLeadProcessor();
        ~WaveLeadProcessor() override = default;

        void prepareToPlay (double sampleRate, int samplesPerBlock) override;
        void releaseResources() override {}
        bool isBusesLayoutSupported (const BusesLayout&) const override;
        void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

        juce::AudioProcessorEditor* createEditor() override;
        bool hasEditor() const override { return true; }

        const juce::String getName() const override { return JucePlugin_Name; }
        bool acceptsMidi() const override  { return true; }
        bool producesMidi() const override { return false; }
        bool isMidiEffect() const override { return false; }
        double getTailLengthSeconds() const override { return 0.0; }

        int getNumPrograms() override { return 1; }
        int getCurrentProgram() override { return 0; }
        void setCurrentProgram (int) override {}
        const juce::String getProgramName (int) override { return "Init"; }
        void changeProgramName (int, const juce::String&) override {}

        void getStateInformation (juce::MemoryBlock&) override;
        void setStateInformation (const void*, int) override;

        juce::AudioProcessorValueTreeState& getState() noexcept { return apvts; }
        juce::MidiKeyboardState& getKeyboardState() noexcept    { return keyboardState; }
        ScopeBuffer& getScopeBuffer() noexcept                  { return scope; }
        PatternController& getPatternController() noexcept      { return patternController; }

        // Transporte interno (quando o host está parado ou no app standalone).
        void setInternalPlaying (bool shouldPlay) noexcept;
        bool isTransportPlaying() const noexcept { return transportPlaying.load(); }
        bool isHostSynced() const noexcept       { return hostSynced.load(); }
        double getCurrentBpm() const noexcept    { return currentBpm.load(); }
        // Posição dentro do pattern, em batidas (-1 quando parado).
        double getPlayheadBeat() const noexcept  { return playheadBeat.load(); }

    private:
        struct RawParams
        {
            using P = std::atomic<float>*;
            struct Osc { P wave, oct, semi, fine, pw, level, voices, detune, spread; };

            std::array<Osc, 2> osc {};
            P filterType, cutoff, res, drive, filterEnv, keytrack;
            P fA, fD, fS, fR, aA, aD, aS, aR, ampVelocity;
            P mode, polyphony, glide, bendRange, master, tempo;
        };

        void cacheParameterPointers();
        EngineParams readEngineParams() const noexcept;
        void handleMidi (const juce::MidiMessage&) noexcept;
        void renderRange (juce::AudioBuffer<float>&, int start, int numSamples) noexcept;
        Transport updateTransport (int numSamples) noexcept;

        juce::AudioProcessorValueTreeState apvts;
        RawParams raw {};
        juce::MidiKeyboardState keyboardState;
        SynthEngine engine;
        juce::SmoothedValue<float> masterGain;
        std::vector<float> scratch; // canal direito temporário quando a saída é mono
        ScopeBuffer scope;

        PatternStore patternStore { presets::rnbProgression() }; // pattern inicial de instâncias novas
        PatternController patternController { patternStore };
        Sequencer sequencer;
        std::array<SeqEvent, 1024> seqEvents {};

        std::atomic<bool> internalPlaying { false }, internalRestart { false };
        double internalPpq = 0.0;
        std::atomic<bool> transportPlaying { false }, hostSynced { false };
        std::atomic<double> playheadBeat { -1.0 }, currentBpm { 120.0 };

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveLeadProcessor)
    };
}
