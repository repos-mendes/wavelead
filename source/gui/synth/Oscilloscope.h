#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "core/ScopeBuffer.h"

namespace wavelead
{
    // Osciloscópio com trigger em cruzamento por zero (forma de onda estável na tela).
    class Oscilloscope final : public juce::Component, private juce::Timer
    {
    public:
        explicit Oscilloscope (ScopeBuffer&);

        void paint (juce::Graphics&) override;

    private:
        void timerCallback() override;

        static constexpr int historySize = 4096;
        static constexpr int window = 1024;

        ScopeBuffer& source;
        std::vector<float> history = std::vector<float> (historySize, 0.0f);
        int writePos = 0;
    };
}
