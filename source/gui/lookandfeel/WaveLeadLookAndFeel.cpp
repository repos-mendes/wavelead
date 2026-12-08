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
        setColour (juce::Slider::rotarySliderFillColourId, colours::magenta);
        setColour (juce::TextButton::buttonColourId, colours::panel.brighter (0.08f));
        setColour (juce::TextButton::buttonOnColourId, colours::purple);
        setColour (juce::TextButton::textColourOffId, colours::text);
        setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        setColour (juce::ScrollBar::backgroundColourId, colours::panel);
        setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, colours::magenta);
        setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, colours::cyan.withAlpha (0.4f));

        setDefaultSansSerifTypefaceName (juce::Font::getDefaultMonospacedFontName());
    }

    void WaveLeadLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                                float sliderPos, float startAngle, float endAngle, juce::Slider& slider)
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

        // Parâmetros bipolares (ex.: -100..+100) desenham o arco a partir do centro.
        const bool bipolar = slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0;
        const auto originPos = bipolar ? static_cast<float> (slider.valueToProportionOfLength (0.0)) : 0.0f;
        const auto origin = startAngle + originPos * (endAngle - startAngle);

        juce::Path value;
        value.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, juce::jmin (origin, angle), juce::jmax (origin, angle), true);

        // Brilho neon: traço largo translúcido + traço fino sólido, na cor do painel.
        const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
        g.setColour (accent.withAlpha (0.25f));
        g.strokePath (value, juce::PathStrokeType (lineW * 2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setGradientFill (juce::ColourGradient (accent, bounds.getBottomLeft(), accent.brighter (0.6f), bounds.getTopRight(), false));
        g.strokePath (value, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const auto pointer = juce::Point<float> (centre.x + (arcR - lineW * 1.5f) * std::sin (angle),
                                                 centre.y - (arcR - lineW * 1.5f) * std::cos (angle));
        g.setColour (colours::text);
        g.drawLine ({ centre, pointer }, 2.0f);
    }

    void WaveLeadLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                            int, int, int, int, juce::ComboBox& box)
    {
        const auto bounds = juce::Rectangle<int> (0, 0, width, height).toFloat().reduced (0.5f);

        g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle (bounds, 3.0f);
        g.setColour (box.findColour (juce::ComboBox::outlineColourId).withAlpha (box.hasKeyboardFocus (true) ? 1.0f : 0.8f));
        g.drawRoundedRectangle (bounds, 3.0f, 1.0f);

        const auto arrow = juce::Rectangle<float> (static_cast<float> (width) - 16.0f, 0.0f, 10.0f, static_cast<float> (height))
                               .withSizeKeepingCentre (8.0f, 5.0f);
        juce::Path p;
        p.startNewSubPath (arrow.getX(), arrow.getY());
        p.lineTo (arrow.getCentreX(), arrow.getBottom());
        p.lineTo (arrow.getRight(), arrow.getY());

        g.setColour (box.findColour (juce::ComboBox::arrowColourId).withAlpha (box.isEnabled() ? 0.9f : 0.3f));
        g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void WaveLeadLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
    {
        label.setBounds (2, 1, box.getWidth() - 18, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }

    juce::Font WaveLeadLookAndFeel::getComboBoxFont (juce::ComboBox& box)
    {
        return juce::FontOptions (juce::jmin (13.0f, static_cast<float> (box.getHeight()) * 0.55f));
    }
}
