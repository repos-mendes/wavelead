#include "sequencer/PatternIO.h"

namespace wavelead::patternio
{
    namespace
    {
        const juce::Identifier noteTag { "NOTE" };
        const juce::Identifier lengthId { "length" }, idId { "id" }, pitchId { "pitch" },
                               startId { "start" }, lenId { "len" }, velId { "vel" };

        constexpr int ticksPerQuarter = 960;
    }

    juce::ValueTree toValueTree (const Pattern& p)
    {
        juce::ValueTree tree (patternTag);
        tree.setProperty (lengthId, p.lengthBeats, nullptr);

        for (const auto& n : p.notes)
        {
            juce::ValueTree note (noteTag);
            note.setProperty (idId, static_cast<int> (n.id), nullptr);
            note.setProperty (pitchId, n.pitch, nullptr);
            note.setProperty (startId, n.start, nullptr);
            note.setProperty (lenId, n.length, nullptr);
            note.setProperty (velId, n.velocity, nullptr);
            tree.appendChild (note, nullptr);
        }
        return tree;
    }

    Pattern fromValueTree (const juce::ValueTree& tree)
    {
        Pattern p;
        p.lengthBeats = juce::jlimit (1.0, Pattern::maxLengthBeats, static_cast<double> (tree.getProperty (lengthId, 16.0)));

        std::uint32_t nextId = 1;
        for (const auto& child : tree)
        {
            if (! child.hasType (noteTag))
                continue;

            Note n;
            n.id       = static_cast<std::uint32_t> (static_cast<int> (child.getProperty (idId, 0)));
            n.pitch    = juce::jlimit (0, 127, static_cast<int> (child.getProperty (pitchId, 60)));
            n.start    = juce::jmax (0.0, static_cast<double> (child.getProperty (startId, 0.0)));
            n.length   = juce::jmax (Pattern::minNoteLength, static_cast<double> (child.getProperty (lenId, 1.0)));
            n.velocity = juce::jlimit (0.0f, 1.0f, static_cast<float> (child.getProperty (velId, 0.8f)));
            p.notes.push_back (n);
            nextId = std::max (nextId, n.id + 1);
        }

        // Garante IDs únicos mesmo com estado corrompido/antigo.
        std::vector<std::uint32_t> seen;
        for (auto& n : p.notes)
        {
            if (n.id == 0 || std::find (seen.begin(), seen.end(), n.id) != seen.end())
                n.id = nextId++;
            seen.push_back (n.id);
        }
        return p;
    }

    juce::MidiFile toMidiFile (const Pattern& p, double bpm)
    {
        juce::MidiMessageSequence seq;
        auto ticks = [] (double beats) { return beats * ticksPerQuarter; };

        seq.addEvent (juce::MidiMessage::textMetaEvent (3, "WaveLead Pattern"), 0.0);
        seq.addEvent (juce::MidiMessage::tempoMetaEvent (juce::roundToInt (60'000'000.0 / juce::jmax (1.0, bpm))), 0.0);
        seq.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4), 0.0);

        for (const auto& n : p.notes)
        {
            seq.addEvent (juce::MidiMessage::noteOn (1, n.pitch, n.velocity), ticks (n.start));
            seq.addEvent (juce::MidiMessage::noteOff (1, n.pitch), ticks (n.end()));
        }

        // O fim da trilha define o tamanho do clip no DAW.
        seq.addEvent (juce::MidiMessage::endOfTrack(), ticks (std::max (p.lengthBeats, 0.0)));
        seq.sort();
        seq.updateMatchedPairs();

        juce::MidiFile file;
        file.setTicksPerQuarterNote (ticksPerQuarter);
        file.addTrack (seq);
        return file;
    }

    bool writeMidiFile (const Pattern& p, double bpm, const juce::File& file)
    {
        file.deleteFile();
        juce::FileOutputStream out (file);
        return out.openedOk() && toMidiFile (p, bpm).writeTo (out);
    }

    std::optional<Pattern> readMidiFile (const juce::File& file)
    {
        juce::FileInputStream in (file);
        juce::MidiFile midi;
        if (! in.openedOk() || ! midi.readFrom (in))
            return std::nullopt;

        const int tpq = midi.getTimeFormat();
        if (tpq <= 0) // formato SMPTE não suportado
            return std::nullopt;

        Pattern p;
        std::uint32_t id = 1;
        double lastEnd = 0.0;

        for (int t = 0; t < midi.getNumTracks(); ++t)
        {
            juce::MidiMessageSequence seq (*midi.getTrack (t));
            seq.updateMatchedPairs();

            for (int i = 0; i < seq.getNumEvents(); ++i)
            {
                const auto& msg = seq.getEventPointer (i)->message;
                if (! msg.isNoteOn())
                    continue;

                const double start = msg.getTimeStamp() / tpq;
                const double off   = seq.getTimeOfMatchingKeyUp (i) / tpq;

                Note n;
                n.id       = id++;
                n.pitch    = msg.getNoteNumber();
                n.start    = start;
                n.length   = off > start ? off - start : 0.25;
                n.velocity = msg.getFloatVelocity();
                p.notes.push_back (n);
                lastEnd = std::max (lastEnd, n.end());
            }
        }

        if (p.notes.empty())
            return std::nullopt;

        // Arredonda para compassos inteiros.
        p.lengthBeats = juce::jlimit (4.0, Pattern::maxLengthBeats, std::ceil (lastEnd / 4.0) * 4.0);
        return p;
    }
}
