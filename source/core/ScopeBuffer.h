#pragma once

#include <array>
#include <juce_core/juce_core.h>

namespace wavelead
{
    // FIFO lock-free (um escritor: audio thread; um leitor: GUI) para o osciloscópio.
    // Se a GUI não estiver lendo, as amostras novas são descartadas.
    class ScopeBuffer
    {
    public:
        static constexpr int capacity = 8192;

        void push (const float* data, int numSamples) noexcept
        {
            int s1, n1, s2, n2;
            fifo.prepareToWrite (numSamples, s1, n1, s2, n2);
            std::copy (data, data + n1, buffer.begin() + s1);
            std::copy (data + n1, data + n1 + n2, buffer.begin() + s2);
            fifo.finishedWrite (n1 + n2);
        }

        int pull (float* dest, int maxSamples) noexcept
        {
            int s1, n1, s2, n2;
            fifo.prepareToRead (maxSamples, s1, n1, s2, n2);
            std::copy (buffer.begin() + s1, buffer.begin() + s1 + n1, dest);
            std::copy (buffer.begin() + s2, buffer.begin() + s2 + n2, dest + n1);
            fifo.finishedRead (n1 + n2);
            return n1 + n2;
        }

    private:
        juce::AbstractFifo fifo { capacity };
        std::array<float, capacity> buffer {};
    };
}
