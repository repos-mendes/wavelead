#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_basics/juce_audio_basics.h>

namespace wavelead
{
    class WaveLeadProcessor final : public juce::AudioProcessor
    {
    public:
        static constexpr int maxVoices = 16;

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

        juce::AudioProcessorValueTreeState& getState() noexcept       { return apvts; }
        juce::MidiKeyboardState& getKeyboardState() noexcept          { return keyboardState; }

    private:
        void updateVoiceParameters();

        juce::AudioProcessorValueTreeState apvts;
        juce::MidiKeyboardState keyboardState;
        juce::Synthesiser synth;
        juce::SmoothedValue<float> masterGain;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveLeadProcessor)
    };
}
