#include "core/Parameters.h"

namespace wavelead::params
{
    namespace
    {
        using namespace juce;
        using Formatter = String (*) (float, int);

        String hzText (float v, int)      { return v < 1000.0f ? String (roundToInt (v)) + " Hz" : String (v / 1000.0f, 2) + " kHz"; }
        String timeText (float v, int)    { return v < 1.0f ? String (roundToInt (v * 1000.0f)) + " ms" : String (v, 2) + " s"; }
        String percentText (float v, int) { return String (roundToInt (v * 100.0f)) + "%"; }
        String centsText (float v, int)   { return String (roundToInt (v)) + " ct"; }
        String dbText (float v, int)      { return String (v, 1) + " dB"; }
        String bpmText (float v, int)     { return String (v, 1) + " BPM"; }
        String bipolarText (float v, int)
        {
            const auto p = roundToInt (v * 100.0f);
            return (p > 0 ? "+" : "") + String (p) + "%";
        }

        NormalisableRange<float> skewed (float min, float max, float centre)
        {
            NormalisableRange<float> r (min, max);
            r.setSkewForCentre (centre);
            return r;
        }

        struct Builder
        {
            AudioProcessorValueTreeState::ParameterLayout layout;

            void real (const String& id, const String& name, NormalisableRange<float> range, float def, Formatter fmt)
            {
                layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, range, def,
                                                                   AudioParameterFloatAttributes().withStringFromValueFunction (fmt)));
            }

            void integer (const String& id, const String& name, int min, int max, int def)
            {
                layout.add (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, name, min, max, def));
            }

            void choice (const String& id, const String& name, const StringArray& options, int def)
            {
                layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, options, def));
            }

            void adsr (const String& a, const String& d, const String& s, const String& r, const String& prefix,
                       float defA, float defD, float defS, float defR)
            {
                real (a, prefix + " Attack",  skewed (0.001f, 10.0f, 0.3f), defA, timeText);
                real (d, prefix + " Decay",   skewed (0.001f, 10.0f, 0.4f), defD, timeText);
                real (s, prefix + " Sustain", { 0.0f, 1.0f }, defS, percentText);
                real (r, prefix + " Release", skewed (0.001f, 15.0f, 0.5f), defR, timeText);
            }
        };
    }

    juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        Builder b;

        // Patch inicial "neon": supersaw + square uma oitava abaixo, ladder com envelope.
        for (int i = 0; i < 2; ++i)
        {
            const bool first = i == 0;
            const auto n = "Osc " + String (i + 1) + " ";

            b.choice  (osc (i, "wave"),   n + "Wave", { "Saw", "Square", "Triangle", "Sine" }, first ? 0 : 1);
            b.integer (osc (i, "oct"),    n + "Octave", -3, 3, first ? 0 : -1);
            b.integer (osc (i, "semi"),   n + "Semi", -12, 12, 0);
            b.real    (osc (i, "fine"),   n + "Fine", { -100.0f, 100.0f }, 0.0f, centsText);
            b.real    (osc (i, "pw"),     n + "Pulse Width", { 0.05f, 0.95f }, 0.5f, percentText);
            b.real    (osc (i, "level"),  n + "Level", { 0.0f, 1.0f }, first ? 0.8f : 0.35f, percentText);
            b.integer (osc (i, "voices"), n + "Unison", 1, 16, first ? 7 : 1);
            b.real    (osc (i, "detune"), n + "Detune", { 0.0f, 1.0f }, first ? 0.25f : 0.0f, percentText);
            b.real    (osc (i, "spread"), n + "Spread", { 0.0f, 1.0f }, first ? 0.6f : 0.0f, percentText);
        }

        b.choice (filterType,     "Filter Type", { "Ladder", "LP 12", "LP 24", "HP 12", "BP 12", "Notch" }, 0);
        b.real   (filterCutoff,   "Cutoff",      skewed (20.0f, 20000.0f, 1000.0f), 1800.0f, hzText);
        b.real   (filterRes,      "Resonance",   { 0.0f, 1.0f }, 0.25f, percentText);
        b.real   (filterDrive,    "Drive",       { 0.0f, 1.0f }, 0.2f, percentText);
        b.real   (filterEnvAmt,   "Filter Env",  { -1.0f, 1.0f }, 0.35f, bipolarText);
        b.real   (filterKeytrack, "Key Track",   { 0.0f, 1.0f }, 0.5f, percentText);

        b.adsr (fenvAttack, fenvDecay, fenvSustain, fenvRelease, "Filter Env", 0.005f, 0.45f, 0.2f, 0.4f);
        b.adsr (ampAttack,  ampDecay,  ampSustain,  ampRelease,  "Amp",        0.005f, 0.3f, 0.85f, 0.35f);
        b.real (ampVelocity, "Velocity", { 0.0f, 1.0f }, 0.7f, percentText);

        b.choice  (voiceMode,  "Voice Mode", { "Poly", "Mono", "Legato" }, 0);
        b.integer (polyphony,  "Polyphony", 1, 16, 8);
        b.real    (glideTime,  "Glide",      skewed (0.0f, 2.0f, 0.2f), 0.0f, timeText);
        b.integer (bendRange,  "Bend Range", 0, 24, 2);
        b.real    (masterGain, "Master",     { -48.0f, 6.0f }, -10.0f, dbText);
        b.real    (tempo,      "Tempo",      { 40.0f, 240.0f, 0.1f }, 90.0f, bpmText); // groove R&B

        return std::move (b.layout);
    }
}
