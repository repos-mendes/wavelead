#include "gui/lookandfeel/WaveLeadLookAndFeel.h"

namespace wavelead
{
    WaveLeadLookAndFeel::WaveLeadLookAndFeel()
    {
        setColour (juce::ResizableWindow::backgroundColourId, colours::background);
        setColour (juce::Label::textColourId, colours::text);
        setColour (juce::Slider::textBoxTextColourId, colours::text);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::ComboBox::backgroundColourId, colours::panel);
        setColour (juce::ComboBox::outlineColourId, colours::purple);
        setColour (juce::ComboBox::textColourId, colours::text);
        setColour (juce::ComboBox::arrowColourId, colours::cyan);
        setColour (juce::PopupMenu::backgroundColourId, colours::panel);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, colours::purple);
        setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, colours::magenta);
        setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, colours::cyan.withAlpha (0.4f));

        setDefaultSansSerifTypefaceName (juce::Font::getDefaultMonospacedFontName());
    }

    void WaveLeadLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                                float sliderPos, float startAngle, float endAngle, juce::Slider&)
    {
        const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (6.0f);
        const auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const auto lineW  = juce::jmax (2.5f, radius * 0.12f);
        const auto arcR   = radius - lineW * 0.5f;
        const auto angle  = startAngle + sliderPos * (endAngle - startAngle);

        juce::Path track;
        track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
        g.setColour (colours::panel.brighter (0.15f));
        g.strokePath (track, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path value;
        value.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, angle, true);

        // Brilho neon: traço largo translúcido + traço fino sólido.
        g.setColour (colours::magenta.withAlpha (0.25f));
        g.strokePath (value, juce::PathStrokeType (lineW * 2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setGradientFill (juce::ColourGradient (colours::magenta, bounds.getBottomLeft(), colours::cyan, bounds.getTopRight(), false));
        g.strokePath (value, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const auto pointer = juce::Point<float> (centre.x + (arcR - lineW * 1.5f) * std::sin (angle),
                                                 centre.y - (arcR - lineW * 1.5f) * std::cos (angle));
        g.setColour (colours::text);
        g.drawLine ({ centre, pointer }, 2.0f);
    }
}
