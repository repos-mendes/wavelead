#include "core/Parameters.h"

namespace wavelead::params
{
    juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        using namespace juce;
        AudioProcessorValueTreeState::ParameterLayout layout;

        auto timeRange = [] (float max)
        {
            NormalisableRange<float> r (0.001f, max);
            r.setSkewForCentre (0.25f);
            return r;
        };

        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { masterGain, 1 }, "Master",
                                                           NormalisableRange<float> (-48.0f, 6.0f), -12.0f,
                                                           AudioParameterFloatAttributes().withLabel ("dB")));

        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { oscWave, 1 }, "Wave",
                                                            StringArray { "Saw", "Square", "Triangle", "Sine" }, 0));

        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ampAttack, 1 },  "Attack",  timeRange (5.0f),  0.005f,
                                                           AudioParameterFloatAttributes().withLabel ("s")));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ampDecay, 1 },   "Decay",   timeRange (5.0f),  0.3f,
                                                           AudioParameterFloatAttributes().withLabel ("s")));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ampSustain, 1 }, "Sustain", NormalisableRange<float> (0.0f, 1.0f), 0.8f));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ampRelease, 1 }, "Release", timeRange (10.0f), 0.4f,
                                                           AudioParameterFloatAttributes().withLabel ("s")));

        return layout;
    }
}
