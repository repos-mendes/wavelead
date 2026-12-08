#include "gui/PluginEditor.h"
#include "core/Parameters.h"

namespace wavelead
{
    WaveLeadEditor::WaveLeadEditor (WaveLeadProcessor& p)
        : AudioProcessorEditor (p),
          processor (p),
          synthPage (p),
          pianoRoll (p.getPatternController(), p.getKeyboardState(),
                     PianoRollView::Callbacks {
                         [&p] { return p.getPlayheadBeat(); },
                         [&p] { return p.getCurrentBpm(); },
                         [this] { togglePlay(); } })
    {
        setLookAndFeel (&lookAndFeel);

        for (auto* tab : { &synthTab, &rollTab })
        {
            tab->setClickingTogglesState (true);
            tab->setRadioGroupId (0x7ab);
            addAndMakeVisible (*tab);
        }
        synthTab.onClick = [this] { showPage (Page::Synth); };
        rollTab.onClick  = [this] { showPage (Page::PianoRoll); };

        playButton.setClickingTogglesState (false);
        playButton.onClick = [this] { togglePlay(); };
        playButton.setColour (juce::TextButton::buttonOnColourId, colours::magenta.darker (0.3f));
        addAndMakeVisible (playButton);

        tempoSlider.setColour (juce::Slider::trackColourId, colours::purple.withAlpha (0.6f));
        tempoSlider.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 90, 22);
        addAndMakeVisible (tempoSlider);
        tempoAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.getState(), params::tempo, tempoSlider);

        syncLabel.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        syncLabel.setJustificationType (juce::Justification::centredLeft);
        addAndMakeVisible (syncLabel);

        addChildComponent (synthPage);
        addChildComponent (pianoRoll);
        showPage (Page::Synth);

        setResizable (true, true);
        setResizeLimits (980, 620, 2400, 1500);
        setSize (1180, 720);

        startTimerHz (15);
        timerCallback();
    }

    WaveLeadEditor::~WaveLeadEditor()
    {
        setLookAndFeel (nullptr);
    }

    void WaveLeadEditor::showPage (Page page)
    {
        synthTab.setToggleState (page == Page::Synth, juce::dontSendNotification);
        rollTab.setToggleState (page == Page::PianoRoll, juce::dontSendNotification);
        synthPage.setVisible (page == Page::Synth);
        pianoRoll.setVisible (page == Page::PianoRoll);

        if (page == Page::PianoRoll)
            pianoRoll.grabKeyboardFocus();
    }

    void WaveLeadEditor::togglePlay()
    {
        processor.setInternalPlaying (! processor.isTransportPlaying());
        timerCallback();
    }

    void WaveLeadEditor::timerCallback()
    {
        const bool playing = processor.isTransportPlaying();
        const bool host = processor.isHostSynced();

        playButton.setButtonText (playing ? "STOP" : "PLAY");
        playButton.setToggleState (playing, juce::dontSendNotification);
        playButton.setEnabled (! host); // o host controla o transporte quando está tocando

        // Com o host definindo o tempo, o slider vale apenas para o transporte interno.
        syncLabel.setText (host ? "HOST SYNC\n" + juce::String (processor.getCurrentBpm(), 1) + " BPM" : "INTERNAL\nTRANSPORT",
                           juce::dontSendNotification);
        syncLabel.setColour (juce::Label::textColourId, host ? colours::cyan : colours::textDim);
    }

    void WaveLeadEditor::paint (juce::Graphics& g)
    {
        g.fillAll (colours::background);

        // Grade de fundo estilo "retrowave".
        g.setColour (colours::purple.withAlpha (0.10f));
        for (int x = 0; x < getWidth(); x += 24)
            g.drawVerticalLine (x, 0.0f, static_cast<float> (getHeight()));
        for (int y = 0; y < getHeight(); y += 24)
            g.drawHorizontalLine (y, 0.0f, static_cast<float> (getWidth()));

        auto header = getLocalBounds().removeFromTop (60).reduced (20, 0);

        g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 32.0f, juce::Font::bold));
        g.setColour (colours::magenta.withAlpha (0.35f));
        g.drawText ("WAVELEAD", header.translated (2, 2), juce::Justification::centredLeft);
        g.setColour (colours::magenta);
        g.drawText ("WAVELEAD", header, juce::Justification::centredLeft);

        g.setColour (colours::cyan.withAlpha (0.6f));
        g.drawHorizontalLine (60, 20.0f, static_cast<float> (getWidth()) - 20.0f);
    }

    void WaveLeadEditor::resized()
    {
        auto header = getLocalBounds().removeFromTop (60).reduced (20, 14);
        header.removeFromLeft (200); // logo

        synthTab.setBounds (header.removeFromLeft (90));
        header.removeFromLeft (4);
        rollTab.setBounds (header.removeFromLeft (110));

        syncLabel.setBounds (header.removeFromRight (90));
        header.removeFromRight (8);
        tempoSlider.setBounds (header.removeFromRight (150));
        header.removeFromRight (8);
        playButton.setBounds (header.removeFromRight (80));

        auto content = getLocalBounds().withTrimmedTop (70).reduced (16, 0).withTrimmedBottom (12);
        synthPage.setBounds (content);
        pianoRoll.setBounds (content);
    }
}
