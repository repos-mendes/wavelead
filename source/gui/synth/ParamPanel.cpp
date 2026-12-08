#include "gui/synth/ParamPanel.h"
#include "gui/lookandfeel/WaveLeadLookAndFeel.h"

namespace wavelead
{
    ParamPanel::ParamPanel (const juce::String& panelTitle, juce::AudioProcessorValueTreeState& state,
                            const std::vector<Entry>& entries, int numColumns, juce::Colour accentColour)
        : title (panelTitle), columns (juce::jmax (1, numColumns)), accent (accentColour)
    {
        using APVTS = juce::AudioProcessorValueTreeState;

        for (const auto& e : entries)
        {
            auto* param = state.getParameter (e.paramId);
            jassert (param != nullptr);
            if (param == nullptr)
                continue;

            auto c = std::make_unique<Control>();

            c->label.setText (e.label, juce::dontSendNotification);
            c->label.setJustificationType (juce::Justification::centred);
            c->label.setFont (juce::FontOptions (11.0f, juce::Font::bold));
            c->label.setColour (juce::Label::textColourId, accent.brighter (0.3f));
            c->label.setInterceptsMouseClicks (false, false);
            addAndMakeVisible (c->label);

            if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (param))
            {
                c->combo = std::make_unique<juce::ComboBox>();
                c->combo->addItemList (choice->choices, 1);
                addAndMakeVisible (*c->combo);
                c->comboAttachment = std::make_unique<APVTS::ComboBoxAttachment> (state, e.paramId, *c->combo);
            }
            else
            {
                c->slider = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow);
                c->slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 16);
                c->slider->setColour (juce::Slider::rotarySliderFillColourId, accent);
                addAndMakeVisible (*c->slider);
                c->sliderAttachment = std::make_unique<APVTS::SliderAttachment> (state, e.paramId, *c->slider);

                // Duplo clique volta ao valor padrão.
                c->slider->setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
            }

            controls.push_back (std::move (c));
        }
    }

    void ParamPanel::paint (juce::Graphics& g)
    {
        const auto bounds = getLocalBounds().toFloat().reduced (1.0f);

        g.setColour (colours::panel.withAlpha (0.9f));
        g.fillRoundedRectangle (bounds, 6.0f);
        g.setColour (accent.withAlpha (0.45f));
        g.drawRoundedRectangle (bounds, 6.0f, 1.2f);

        auto header = getLocalBounds().reduced (10, 4).removeFromTop (18);
        g.setColour (accent);
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawText (title, header, juce::Justification::centredLeft);

        g.setColour (accent.withAlpha (0.25f));
        g.drawHorizontalLine (24, bounds.getX() + 8.0f, bounds.getRight() - 8.0f);
    }

    void ParamPanel::resized()
    {
        if (controls.empty())
            return;

        auto area = getLocalBounds().reduced (6);
        area.removeFromTop (22);

        const int count = static_cast<int> (controls.size());
        const int rows  = (count + columns - 1) / columns;
        const int cellW = area.getWidth() / columns;
        const int cellH = area.getHeight() / rows;

        for (int idx = 0; idx < count; ++idx)
        {
            auto& c = *controls[static_cast<size_t> (idx)];
            auto cell = juce::Rectangle<int> (area.getX() + (idx % columns) * cellW,
                                              area.getY() + (idx / columns) * cellH,
                                              cellW, cellH).reduced (2);

            c.label.setBounds (cell.removeFromTop (14));

            if (c.combo != nullptr)
                c.combo->setBounds (cell.withSizeKeepingCentre (juce::jmin (cell.getWidth() - 4, 110), 24));
            else
                c.slider->setBounds (cell);
        }
    }
}
