#include <catch2/catch_test_macros.hpp>
#include <atomic>
#include <thread>
#include <vector>

#include "sequencer/PatternPresets.h"
#include "sequencer/PatternStore.h"
#include "sequencer/Sequencer.h"

using namespace wavelead;

namespace
{
    constexpr double sampleRate = 48000.0;
    constexpr int blockSize = 512;
    constexpr double samplesPerBeat = sampleRate / 2.0; // 120 BPM

    struct TimedEvent
    {
        long long sample;
        int pitch;
        bool on;
    };

    // Roda o sequenciador como um host faria, devolvendo eventos com tempo absoluto.
    std::vector<TimedEvent> run (Sequencer& seq, const Pattern& p, double seconds, double startPpq = 0.0)
    {
        std::vector<TimedEvent> events;
        std::array<SeqEvent, 256> buf {};
        const auto total = static_cast<long long> (seconds * sampleRate);

        for (long long pos = 0; pos < total; pos += blockSize)
        {
            Transport t { true, startPpq + static_cast<double> (pos) / samplesPerBeat, 120.0 };
            const int n = seq.process (&p, t, blockSize, buf.data(), static_cast<int> (buf.size()));
            for (int i = 0; i < n; ++i)
                events.push_back ({ pos + buf[static_cast<size_t> (i)].sampleOffset, buf[static_cast<size_t> (i)].pitch, buf[static_cast<size_t> (i)].noteOn });
        }
        return events;
    }

    Pattern makePattern (std::initializer_list<Note> notes, double length = 4.0)
    {
        Pattern p;
        p.notes = notes;
        p.lengthBeats = length;
        return p;
    }
}

TEST_CASE ("Notes start and end on the exact sample")
{
    Sequencer seq;
    seq.prepare (sampleRate);
    const auto p = makePattern ({ { 1, 60, 1.0, 0.5, 0.8f } }, 8.0);

    const auto ev = run (seq, p, 2.0);

    REQUIRE (ev.size() == 2);
    CHECK (ev[0].on);
    CHECK (ev[0].pitch == 60);
    CHECK (ev[0].sample == 24000);  // batida 1 a 120 BPM
    CHECK_FALSE (ev[1].on);
    CHECK (ev[1].sample == 36000);  // batida 1.5
}

TEST_CASE ("Pattern loops continuously")
{
    Sequencer seq;
    seq.prepare (sampleRate);
    const auto p = makePattern ({ { 1, 64, 0.0, 0.25, 0.8f } }, 4.0); // loop de 1 compasso = 2 s

    const auto ev = run (seq, p, 6.5);

    std::vector<long long> ons;
    for (const auto& e : ev)
        if (e.on)
            ons.push_back (e.sample);

    CHECK (ons == std::vector<long long> { 0, 96000, 192000, 288000 });
}

TEST_CASE ("Stopping the transport releases sounding notes")
{
    Sequencer seq;
    seq.prepare (sampleRate);
    const auto p = makePattern ({ { 1, 60, 0.0, 4.0, 0.8f } });

    run (seq, p, 0.5);
    CHECK (seq.getActiveNoteCount() == 1);

    std::array<SeqEvent, 16> buf {};
    const int n = seq.process (&p, Transport { false, 1.0, 120.0 }, blockSize, buf.data(), 16);

    REQUIRE (n == 1);
    CHECK_FALSE (buf[0].noteOn);
    CHECK (buf[0].sampleOffset == 0);
    CHECK (seq.getActiveNoteCount() == 0);
}

TEST_CASE ("A position jump (DAW loop) cuts notes and restarts cleanly")
{
    Sequencer seq;
    seq.prepare (sampleRate);
    const auto p = makePattern ({ { 1, 60, 0.0, 4.0, 0.8f } }, 8.0);

    std::array<SeqEvent, 16> buf {};
    seq.process (&p, Transport { true, 0.0, 120.0 }, blockSize, buf.data(), 16);
    CHECK (seq.getActiveNoteCount() == 1);

    // O host volta para a posição 0 sem parar.
    const int n = seq.process (&p, Transport { true, 0.0, 120.0 }, blockSize, buf.data(), 16);
    REQUIRE (n == 2);
    CHECK_FALSE (buf[0].noteOn);
    CHECK (buf[1].noteOn);
    CHECK (seq.getActiveNoteCount() == 1);
}

TEST_CASE ("Back-to-back notes on the same pitch: note-off comes before note-on")
{
    Sequencer seq;
    seq.prepare (sampleRate);
    const auto p = makePattern ({ { 1, 60, 0.0, 1.0, 0.8f }, { 2, 60, 1.0, 1.0, 0.8f } });

    const auto ev = run (seq, p, 1.0);

    REQUIRE (ev.size() >= 3);
    CHECK (ev[1].sample == 24000);
    CHECK_FALSE (ev[1].on);
    CHECK (ev[2].sample == 24000);
    CHECK (ev[2].on);
}

TEST_CASE ("Very short notes still produce a note-off after the note-on")
{
    Sequencer seq;
    seq.prepare (sampleRate);
    const auto p = makePattern ({ { 1, 60, 0.0, 0.00001, 0.8f } });

    const auto ev = run (seq, p, 0.1);

    REQUIRE (ev.size() == 2);
    CHECK (ev[0].on);
    CHECK_FALSE (ev[1].on);
    CHECK (ev[1].sample > ev[0].sample);
}

TEST_CASE ("PatternStore hands consistent snapshots to a concurrent reader")
{
    PatternStore store;
    std::atomic<bool> done { false };
    std::atomic<long long> reads { 0 };
    std::atomic<bool> corrupted { false };

    // Cada snapshot tem N notas, todas com pitch == N: um leitor vê sempre um padrão coerente.
    std::thread reader ([&]
    {
        while (! done.load())
        {
            const Pattern* p = store.acquire();
            const auto n = static_cast<int> (p->notes.size());
            for (const auto& note : p->notes)
                if (note.pitch != n)
                    corrupted.store (true);
            reads.fetch_add (1);
        }
    });

    for (int i = 0; i < 20000; ++i)
    {
        Pattern p;
        const int n = i % 50;
        for (int k = 0; k < n; ++k)
            p.notes.push_back ({ static_cast<std::uint32_t> (k), n, 0.0, 1.0, 0.8f });
        store.publish (std::move (p));
    }

    done.store (true);
    reader.join();

    CHECK_FALSE (corrupted.load());
    CHECK (reads.load() > 0);
    CHECK (store.getVersion() == 20001);
}

TEST_CASE ("R&B preset is a valid 4-bar loop with 4-note chords and bass")
{
    const auto p = presets::rnbProgression();
    CHECK (p.lengthBeats == 16.0);
    CHECK (p.notes.size() == 4 * (8 + 4));

    std::vector<std::uint32_t> ids;
    for (const auto& n : p.notes)
    {
        CHECK (n.start >= 0.0);
        CHECK (n.end() <= p.lengthBeats);
        CHECK (n.pitch >= 24);
        CHECK (n.pitch <= 84);
        ids.push_back (n.id);
    }
    std::sort (ids.begin(), ids.end());
    CHECK (std::adjacent_find (ids.begin(), ids.end()) == ids.end()); // IDs únicos

    // Toca sem estourar a pilha de notas ativas.
    Sequencer seq;
    seq.prepare (sampleRate);
    const auto ev = run (seq, p, 12.0);
    CHECK (ev.size() > 50);
}
