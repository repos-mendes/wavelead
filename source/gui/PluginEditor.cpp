#include "gui/PluginEditor.h"
#include "core/Parameters.h"

namespace wavelead
{
    WaveLeadEditor::WaveLeadEditor (WaveLeadProcessor& p)
        : AudioProcessorEditor (p),
          processor (p),
          keyboard (p.getKeyboardState(), juce::MidiKeyboardComponent::horizontalKeyboard)
    {
        setLookAndFeel (&lookAndFeel);

        addKnob (attack,  params::ampAttack,  "ATTACK");
        addKnob (decay,   params::ampDecay,   "DECAY");
        addKnob (sustain, params::ampSustain, "SUSTAIN");
        addKnob (release, params::ampRelease, "RELEASE");
        addKnob (master,  params::masterGain, "MASTER");

        waveBox.addItemList ({ "Saw", "Square", "Triangle", "Sine" }, 1);
        addAndMakeVisible (waveBox);
        waveAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
            processor.getState(), params::oscWave, waveBox);

        keyboard.setAvailableRange (24, 108);
        keyboard.setLowestVisibleKey (48);
        addAndMakeVisible (keyboard);

        setResizable (true, true);
        setResizeLimits (720, 400, 1920, 1200);
        setSize (900, 480);
    }

    WaveLeadEditor::~WaveLeadEditor()
    {
        setLookAndFeel (nullptr);
    }

    void WaveLeadEditor::addKnob (LabelledKnob& k, const juce::String& paramId, const juce::String& name)
    {
        k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
        addAndMakeVisible (k.slider);

        k.label.setText (name, juce::dontSendNotification);
        k.label.setJustificationType (juce::Justification::centred);
        k.label.setColour (juce::Label::textColourId, colours::cyan);
        addAndMakeVisible (k.label);

        k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.getState(), paramId, k.slider);
    }

    void WaveLeadEditor::paint (juce::Graphics& g)
    {
        g.fillAll (colours::background);

        // Grade de fundo estilo "retrowave".
        g.setColour (colours::purple.withAlpha (0.12f));
        for (int x = 0; x < getWidth(); x += 24)
            g.drawVerticalLine (x, 0.0f, (float) getHeight());
        for (int y = 0; y < getHeight(); y += 24)
            g.drawHorizontalLine (y, 0.0f, (float) getWidth());

        auto header = getLocalBounds().removeFromTop (64).reduced (20, 0);

        g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 34.0f, juce::Font::bold));
        g.setColour (colours::magenta.withAlpha (0.35f));
        g.drawText ("WAVELEAD", header.translated (2, 2), juce::Justification::centredLeft);
        g.setColour (colours::magenta);
        g.drawText ("WAVELEAD", header, juce::Justification::centredLeft);

        g.setFont (juce::FontOptions (12.0f));
        g.setColour (colours::textDim);
        g.drawText ("v" JucePlugin_VersionString "  //  phase 0 prototype", header, juce::Justification::centredRight);

        g.setColour (colours::cyan.withAlpha (0.6f));
        g.drawHorizontalLine (64, 20.0f, (float) getWidth() - 20.0f);
    }

    void WaveLeadEditor::resized()
    {
        auto area = getLocalBounds();
        area.removeFromTop (72);

        keyboard.setBounds (area.removeFromBottom (110).reduced (20, 10));

        auto controls = area.reduced (20, 10);
        auto waveArea = controls.removeFromLeft (160);
        waveBox.setBounds (waveArea.withSizeKeepingCentre (140, 28));

        LabelledKnob* knobs[] = { &attack, &decay, &sustain, &release, &master };
        const auto knobW = controls.getWidth() / (int) std::size (knobs);

        for (auto* k : knobs)
        {
            auto cell = controls.removeFromLeft (knobW).reduced (6);
            k->label.setBounds (cell.removeFromTop (20));
            k->slider.setBounds (cell);
        }
    }
}
