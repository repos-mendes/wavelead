#include "gui/PluginEditor.h"
#include "core/Parameters.h"

namespace wavelead
{
    namespace
    {
        std::vector<ParamPanel::Entry> oscEntries (int i)
        {
            return { { params::osc (i, "wave"),   "WAVE" },
                     { params::osc (i, "oct"),    "OCT" },
                     { params::osc (i, "semi"),   "SEMI" },
                     { params::osc (i, "fine"),   "FINE" },
                     { params::osc (i, "level"),  "LEVEL" },
                     { params::osc (i, "pw"),     "PW" },
                     { params::osc (i, "voices"), "UNISON" },
                     { params::osc (i, "detune"), "DETUNE" },
                     { params::osc (i, "spread"), "SPREAD" } };
        }
    }

    WaveLeadEditor::WaveLeadEditor (WaveLeadProcessor& p)
        : AudioProcessorEditor (p),
          scope (p.getScopeBuffer()),
          keyboard (p.getKeyboardState(), juce::MidiKeyboardComponent::horizontalKeyboard)
    {
        setLookAndFeel (&lookAndFeel);
        auto& s = p.getState();

        osc1 = std::make_unique<ParamPanel> ("OSC 1", s, oscEntries (0), 5, colours::magenta);
        osc2 = std::make_unique<ParamPanel> ("OSC 2", s, oscEntries (1), 5, colours::magenta);

        filter = std::make_unique<ParamPanel> ("FILTER", s, std::vector<ParamPanel::Entry> {
            { params::filterType, "TYPE" }, { params::filterCutoff, "CUTOFF" }, { params::filterRes, "RES" },
            { params::filterDrive, "DRIVE" }, { params::filterEnvAmt, "ENV AMT" }, { params::filterKeytrack, "KEY TRK" } },
            6, colours::cyan);

        filterEnv = std::make_unique<ParamPanel> ("FILTER ENV", s, std::vector<ParamPanel::Entry> {
            { params::fenvAttack, "A" }, { params::fenvDecay, "D" }, { params::fenvSustain, "S" }, { params::fenvRelease, "R" } },
            4, colours::cyan);

        ampEnv = std::make_unique<ParamPanel> ("AMP ENV", s, std::vector<ParamPanel::Entry> {
            { params::ampAttack, "A" }, { params::ampDecay, "D" }, { params::ampSustain, "S" },
            { params::ampRelease, "R" }, { params::ampVelocity, "VEL" } },
            5, colours::purple.brighter (0.4f));

        voice = std::make_unique<ParamPanel> ("VOICE", s, std::vector<ParamPanel::Entry> {
            { params::voiceMode, "MODE" }, { params::polyphony, "POLY" }, { params::glideTime, "GLIDE" },
            { params::bendRange, "BEND" }, { params::masterGain, "MASTER" } },
            5, colours::purple.brighter (0.4f));

        for (auto* c : { osc1.get(), osc2.get(), filter.get(), filterEnv.get(), ampEnv.get(), voice.get() })
            addAndMakeVisible (c);

        addAndMakeVisible (scope);

        keyboard.setAvailableRange (24, 108);
        keyboard.setLowestVisibleKey (48);
        addAndMakeVisible (keyboard);

        setResizable (true, true);
        setResizeLimits (980, 600, 2200, 1400);
        setSize (1180, 700);
    }

    WaveLeadEditor::~WaveLeadEditor()
    {
        setLookAndFeel (nullptr);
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

        g.setFont (juce::FontOptions (12.0f));
        g.setColour (colours::textDim);
        g.drawText ("v" JucePlugin_VersionString "  //  cyber synth engine", header, juce::Justification::centredRight);

        g.setColour (colours::cyan.withAlpha (0.6f));
        g.drawHorizontalLine (60, 20.0f, static_cast<float> (getWidth()) - 20.0f);
    }

    void WaveLeadEditor::resized()
    {
        constexpr int gap = 10;

        auto area = getLocalBounds().reduced (16, 0);
        area.removeFromTop (70);
        area.removeFromBottom (12);

        keyboard.setBounds (area.removeFromBottom (80));
        keyboard.setKeyWidth (static_cast<float> (keyboard.getWidth()) / 50.0f); // 7 oitavas + 1 tecla branca
        area.removeFromBottom (gap);

        const int available = area.getHeight() - 2 * gap;
        auto rowA = area.removeFromTop (available * 46 / 100);
        area.removeFromTop (gap);
        auto rowB = area.removeFromTop (available * 27 / 100);
        area.removeFromTop (gap);
        auto rowC = area;

        // Linha A: osciladores lado a lado.
        const int half = (rowA.getWidth() - gap) / 2;
        osc1->setBounds (rowA.removeFromLeft (half));
        rowA.removeFromLeft (gap);
        osc2->setBounds (rowA);

        // Linha B: filtro (6 colunas, com espaço extra p/ o combo) | env do filtro (4) | env de amplitude (5).
        const int unit = (rowB.getWidth() - 2 * gap) / 16;
        filter->setBounds (rowB.removeFromLeft (unit * 7));
        rowB.removeFromLeft (gap);
        filterEnv->setBounds (rowB.removeFromLeft (unit * 4));
        rowB.removeFromLeft (gap);
        ampEnv->setBounds (rowB);

        // Linha C: voz | osciloscópio.
        voice->setBounds (rowC.removeFromLeft (unit * 7));
        rowC.removeFromLeft (gap);
        scope.setBounds (rowC);
    }
}
