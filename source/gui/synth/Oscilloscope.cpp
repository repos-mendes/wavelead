#include "gui/synth/Oscilloscope.h"
#include "gui/lookandfeel/WaveLeadLookAndFeel.h"

namespace wavelead
{
    Oscilloscope::Oscilloscope (ScopeBuffer& buffer) : source (buffer)
    {
        setInterceptsMouseClicks (false, false);
        startTimerHz (30);
    }

    void Oscilloscope::timerCallback()
    {
        std::array<float, 1024> tmp {};
        int got = 0;

        while ((got = source.pull (tmp.data(), static_cast<int> (tmp.size()))) > 0)
        {
            for (int i = 0; i < got; ++i)
            {
                history[static_cast<size_t> (writePos)] = tmp[static_cast<size_t> (i)];
                writePos = (writePos + 1) % historySize;
            }
        }

        repaint();
    }

    void Oscilloscope::paint (juce::Graphics& g)
    {
        const auto bounds = getLocalBounds().toFloat().reduced (1.0f);

        g.setColour (colours::panel.withAlpha (0.9f));
        g.fillRoundedRectangle (bounds, 6.0f);
        g.setColour (colours::cyan.withAlpha (0.45f));
        g.drawRoundedRectangle (bounds, 6.0f, 1.2f);

        g.setColour (colours::cyan);
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawText ("SCOPE", getLocalBounds().reduced (10, 4).removeFromTop (18), juce::Justification::centredLeft);

        auto plot = bounds.reduced (10.0f).withTrimmedTop (18.0f);

        g.setColour (colours::purple.withAlpha (0.2f));
        for (int i = 1; i < 8; ++i)
            g.drawVerticalLine (juce::roundToInt (plot.getX() + plot.getWidth() * i / 8.0f), plot.getY(), plot.getBottom());
        g.drawHorizontalLine (juce::roundToInt (plot.getCentreY()), plot.getX(), plot.getRight());

        // Lineariza o histórico circular (mais antigo -> mais recente).
        std::vector<float> view (historySize);
        for (int i = 0; i < historySize; ++i)
            view[static_cast<size_t> (i)] = history[static_cast<size_t> ((writePos + i) % historySize)];

        // Procura o cruzamento ascendente mais recente que ainda caiba na janela.
        int start = historySize - window;
        for (int i = historySize - window - 1; i > historySize - 2 * window; --i)
        {
            if (view[static_cast<size_t> (i - 1)] < 0.0f && view[static_cast<size_t> (i)] >= 0.0f)
            {
                start = i;
                break;
            }
        }

        juce::Path wave;
        for (int i = 0; i < window; ++i)
        {
            const float x = plot.getX() + plot.getWidth() * static_cast<float> (i) / (window - 1);
            const float s = juce::jlimit (-1.0f, 1.0f, view[static_cast<size_t> (start + i)]);
            const float y = plot.getCentreY() - s * plot.getHeight() * 0.48f;

            if (i == 0)
                wave.startNewSubPath (x, y);
            else
                wave.lineTo (x, y);
        }

        g.setColour (colours::cyan.withAlpha (0.2f));
        g.strokePath (wave, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved));
        g.setColour (colours::cyan);
        g.strokePath (wave, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved));
    }
}
