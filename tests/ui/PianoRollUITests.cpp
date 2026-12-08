// Testes de interação do piano roll: instanciam os componentes reais e enviam
// eventos de mouse/teclado diretamente a eles (sem mover o cursor do sistema).

#include <catch2/catch_session.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include <juce_gui_basics/juce_gui_basics.h>
#include "gui/lookandfeel/WaveLeadLookAndFeel.h"
#include "gui/pianoroll/PianoRollView.h"
#include "sequencer/PatternIO.h"

using namespace wavelead;

namespace
{
    struct Fixture
    {
        Fixture()
        {
            view.setLookAndFeel (&laf);
            view.setSize (1100, 600);
        }

        ~Fixture() { view.setLookAndFeel (nullptr); }

        RollContext& ctx() { return view.getContext(); }
        const Pattern& pattern() { return controller.pattern(); }

        // Ponto (em coordenadas da grade) no início de `beat`, no meio da linha de `pitch`.
        juce::Point<float> at (double beat, int pitch, float xNudge = 2.0f)
        {
            const auto& g = ctx().geo;
            return { g.beatToX (beat) + xNudge, g.pitchToY (pitch) + g.rowHeight * 0.5f };
        }

        juce::MouseEvent event (juce::Component& c, juce::Point<float> pos, juce::Point<float> down,
                                juce::ModifierKeys mods, bool dragged = false)
        {
            const auto now = juce::Time::getCurrentTime();
            return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), pos, mods,
                                     juce::MouseInputSource::defaultPressure, 0.0f, 0.0f, 0.0f, 0.0f,
                                     &c, &c, now, down, now, 1, dragged);
        }

        void click (juce::Point<float> p, juce::ModifierKeys mods = juce::ModifierKeys::leftButtonModifier)
        {
            drag (p, p, mods);
        }

        void drag (juce::Point<float> from, juce::Point<float> to,
                   juce::ModifierKeys mods = juce::ModifierKeys::leftButtonModifier)
        {
            drag (view.getGrid(), from, to, mods);
        }

        void drag (juce::Component& c, juce::Point<float> from, juce::Point<float> to, juce::ModifierKeys mods)
        {
            c.mouseDown (event (c, from, from, mods));
            if (from != to)
            {
                c.mouseDrag (event (c, (from + to) * 0.5f, from, mods, true));
                c.mouseDrag (event (c, to, from, mods, true));
            }
            c.mouseUp (event (c, to, from, mods.withoutMouseButtons(), from != to));
        }

        bool key (int code, juce::ModifierKeys mods = {})
        {
            return view.keyPressed (juce::KeyPress (code, mods, 0));
        }

        PatternStore store;
        PatternController controller { store };
        juce::MidiKeyboardState keyboard;
        WaveLeadLookAndFeel laf;
        PianoRollView view { controller, keyboard, {} };
    };

    const auto ctrl = juce::ModifierKeys (juce::ModifierKeys::ctrlModifier | juce::ModifierKeys::leftButtonModifier);
    const auto ctrlKey = juce::ModifierKeys (juce::ModifierKeys::ctrlModifier);
}

TEST_CASE ("Clicking an empty cell draws a snapped note; undo/redo work")
{
    Fixture f;
    f.click (f.at (1.1, 60));

    REQUIRE (f.pattern().notes.size() == 1);
    const auto n = f.pattern().notes[0];
    CHECK (n.pitch == 60);
    CHECK (n.start == Catch::Approx (1.0));   // snap 1/16 => 1.0
    CHECK (n.length == Catch::Approx (0.25)); // comprimento padrão = snap
    CHECK (f.controller.isSelected (n.id));
    CHECK (f.store.get()->notes.size() == 1); // publicado para o áudio

    CHECK (f.key ('z', ctrlKey));
    CHECK (f.pattern().notes.empty());
    CHECK (f.key ('z', juce::ModifierKeys (juce::ModifierKeys::ctrlModifier | juce::ModifierKeys::shiftModifier)));
    CHECK (f.pattern().notes.size() == 1);
}

TEST_CASE ("Dragging a note moves it on the grid (time and pitch)")
{
    Fixture f;
    f.click (f.at (1.0, 60));
    f.drag (f.at (1.0, 60), f.at (3.0, 63));

    REQUIRE (f.pattern().notes.size() == 1);
    CHECK (f.pattern().notes[0].start == Catch::Approx (3.0));
    CHECK (f.pattern().notes[0].pitch == 63);

    // Um único undo desfaz o movimento inteiro.
    f.controller.undo();
    CHECK (f.pattern().notes[0].start == Catch::Approx (1.0));
    CHECK (f.pattern().notes[0].pitch == 60);
}

TEST_CASE ("Dragging the right edge resizes with snap")
{
    Fixture f;
    f.click (f.at (0.0, 64));
    const auto& g = f.ctx().geo;
    const auto edge = juce::Point<float> (g.beatToX (0.25) - 1.0f, f.at (0.0, 64).y);

    f.drag (edge, { g.beatToX (1.55), edge.y });

    CHECK (f.pattern().notes[0].length == Catch::Approx (1.5));
    CHECK (f.ctx().lastLength == Catch::Approx (1.5)); // próxima nota desenhada herda o tamanho
}

TEST_CASE ("Right click and the erase tool delete notes")
{
    Fixture f;
    f.click (f.at (0.0, 60));
    f.click (f.at (2.0, 62));
    REQUIRE (f.pattern().notes.size() == 2);

    f.click (f.at (0.0, 60), juce::ModifierKeys::rightButtonModifier);
    REQUIRE (f.pattern().notes.size() == 1);
    CHECK (f.pattern().notes[0].pitch == 62);

    CHECK (f.key ('d')); // ferramenta borracha
    f.click (f.at (2.0, 62));
    CHECK (f.pattern().notes.empty());
}

TEST_CASE ("Ctrl+drag draws a selection rectangle")
{
    Fixture f;
    f.click (f.at (0.0, 60));
    f.click (f.at (1.0, 62));
    f.click (f.at (6.0, 72));
    f.controller.setSelection ({});

    f.drag (f.at (0.0, 63, -4.0f), f.at (2.0, 59), ctrl);

    CHECK (f.controller.getSelection().size() == 2);
    CHECK (f.pattern().notes.size() == 3); // seleção não cria notas
}

TEST_CASE ("Keyboard: select all, duplicate, transpose, delete")
{
    Fixture f;
    f.click (f.at (0.0, 60));
    f.click (f.at (1.0, 64));

    CHECK (f.key ('a', ctrlKey));
    CHECK (f.controller.getSelection().size() == 2);

    CHECK (f.key ('b', ctrlKey)); // duplicar à direita
    REQUIRE (f.pattern().notes.size() == 4);
    double maxStart = 0.0;
    for (const auto& n : f.pattern().notes)
        maxStart = std::max (maxStart, n.start);
    CHECK (maxStart == Catch::Approx (2.25)); // seleção de 1.25 batida => desloca 1.25
    CHECK (f.controller.getSelection().size() == 2); // as cópias ficam selecionadas

    CHECK (f.key (juce::KeyPress::upKey, juce::ModifierKeys::shiftModifier)); // +1 oitava
    int above = 0;
    for (const auto& n : f.pattern().notes)
        if (n.pitch >= 72)
            ++above;
    CHECK (above == 2);

    CHECK (f.key (juce::KeyPress::deleteKey));
    CHECK (f.pattern().notes.size() == 2);
}

TEST_CASE ("Copy and paste at the last clicked position")
{
    Fixture f;
    f.click (f.at (0.0, 60));
    f.click (f.at (0.5, 62));
    f.key ('a', ctrlKey);
    f.key ('c', ctrlKey);

    f.click (f.at (8.0, 40), juce::ModifierKeys::rightButtonModifier); // define o ponto de colar sem criar nota
    CHECK (f.key ('v', ctrlKey));

    REQUIRE (f.pattern().notes.size() == 4);
    std::vector<double> starts;
    for (const auto& n : f.pattern().notes)
        starts.push_back (n.start);
    std::sort (starts.begin(), starts.end());
    CHECK (starts[2] == Catch::Approx (8.0));
    CHECK (starts[3] == Catch::Approx (8.5));
}

TEST_CASE ("Notes drawn past the end grow the pattern by whole bars")
{
    Fixture f;
    REQUIRE (f.pattern().lengthBeats == Catch::Approx (16.0));
    f.ctx().geo.pixelsPerBeat = 30.0; // garante que a batida 17 está visível

    f.click (f.at (17.0, 60));
    CHECK (f.pattern().lengthBeats == Catch::Approx (20.0));
}

TEST_CASE ("Velocity lane paints note velocity")
{
    Fixture f;
    f.click (f.at (1.0, 60));
    auto& lane = f.view.getVelocityLane();
    const float x = f.ctx().geo.beatToX (1.0) + 1.0f;
    const float h = static_cast<float> (lane.getHeight());

    f.drag (lane, { x, h * 0.9f }, { x, h - 4.0f - (h - 8.0f) * 0.25f }, // altura de 25%
            juce::ModifierKeys::leftButtonModifier);

    CHECK (f.pattern().notes[0].velocity == Catch::Approx (0.25f).margin (0.02));
}

TEST_CASE ("Quantize snaps note starts to the grid")
{
    Fixture f;
    f.ctx().snap = 0.0; // desenha fora da grade
    f.click (f.at (1.13, 60, 0.0f));
    f.ctx().snap = 0.25;

    CHECK (f.key ('q', ctrlKey));
    CHECK (f.pattern().notes[0].start == Catch::Approx (1.25));
}

TEST_CASE ("Pattern survives MIDI file and plugin-state round trips")
{
    Pattern p;
    p.lengthBeats = 8.0;
    p.notes = { { 1, 60, 0.0, 0.5, 0.8f }, { 2, 67, 1.5, 2.0, 0.4f }, { 3, 48, 7.0, 1.0, 1.0f } };

    const auto file = juce::File::createTempFile (".mid");
    REQUIRE (patternio::writeMidiFile (p, 128.0, file));
    const auto loaded = patternio::readMidiFile (file);
    file.deleteFile();

    REQUIRE (loaded.has_value());
    REQUIRE (loaded->notes.size() == 3);
    CHECK (loaded->lengthBeats == Catch::Approx (8.0));
    for (size_t i = 0; i < 3; ++i)
    {
        CHECK (loaded->notes[i].pitch == p.notes[i].pitch);
        CHECK (loaded->notes[i].start == Catch::Approx (p.notes[i].start));
        CHECK (loaded->notes[i].length == Catch::Approx (p.notes[i].length));
        CHECK (loaded->notes[i].velocity == Catch::Approx (p.notes[i].velocity).margin (1.0 / 127.0));
    }

    const auto restored = patternio::fromValueTree (patternio::toValueTree (p));
    CHECK (restored == p);
}

TEST_CASE ("Restoring host state reloads the editor and clears history")
{
    Fixture f;
    f.click (f.at (0.0, 60));
    REQUIRE (f.controller.canUndo());

    Pattern fromHost;
    fromHost.notes = { { 7, 50, 2.0, 1.0, 0.5f } };
    f.store.publish (fromHost);
    f.controller.pollStore();

    CHECK (f.pattern() == fromHost);
    CHECK_FALSE (f.controller.canUndo());
    CHECK (f.controller.newId() > 7); // novos IDs não colidem
}

TEST_CASE ("Snapshot: render the piano roll", "[snapshot]")
{
    Fixture f;
    const int riff[][3] = { { 0, 45, 2 }, { 2, 45, 1 }, { 3, 48, 1 }, { 4, 43, 2 }, { 6, 43, 1 }, { 7, 47, 1 },
                            { 8, 41, 4 }, { 12, 40, 4 } };
    for (const auto& r : riff)
    {
        Note n;
        n.id = f.controller.newId();
        n.pitch = r[1] + 24;
        n.start = r[0] * 0.5;
        n.length = r[2] * 0.5;
        n.velocity = 0.5f + 0.06f * static_cast<float> (r[0] % 8);
        auto p = f.pattern();
        p.notes.push_back (n);
        f.controller.apply (p, "add");
    }
    f.controller.setSelection ({ f.pattern().notes[2].id, f.pattern().notes[3].id });
    f.ctx().playheadBeat = [] { return 3.25; };

    const auto image = f.view.createComponentSnapshot (f.view.getLocalBounds());
    const auto out = juce::File (juce::SystemStats::getEnvironmentVariable ("WAVELEAD_SNAPSHOT",
                                     juce::File::getSpecialLocation (juce::File::tempDirectory)
                                         .getChildFile ("wavelead_pianoroll.png").getFullPathName()));
    out.deleteFile();
    juce::FileOutputStream stream (out);
    juce::PNGImageFormat png;
    REQUIRE (png.writeImageToStream (image, stream));
    WARN ("snapshot: " << out.getFullPathName());
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juce;
    return Catch::Session().run (argc, argv);
}
