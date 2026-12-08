# WaveLead

Sintetizador com piano roll integrado e timbres cyberpunk. Plano completo em [PLANO.md](PLANO.md).

**Status:** Fases 0–2 concluídas: motor de síntese + piano roll.

### Synth
- 2 osciladores (saw, square/PWM, triangle, sine) com antialiasing PolyBLEP
- Unison de até 16 vozes por oscilador, com detune e abertura estéreo (supersaw)
- Filtros: Ladder 24 dB (estilo Moog, auto-oscila), LP 12/24, HP 12, BP 12, Notch, com drive
- Envelopes ADSR de filtro (bipolar, ±8 oitavas) e de amplitude (com velocity), key tracking
- Modos Poly (1–16 vozes, roubo de voz), Mono e Legato, glide, pitch bend e pedal de sustain

### Piano roll
- Ferramentas Draw / Select / Erase, snap (compasso até 1/32, tercinas ou livre), raia de velocity
- Pattern em loop (1–64 compassos), sincronizado ao transporte do DAW ou ao transporte interno
- Desfazer/refazer, copiar/colar, duplicar, transpor, quantizar
- Import/export de .mid e arrastar o pattern direto para o DAW (DRAG MIDI)
- O pattern é salvo junto com o projeto do DAW

| Ação | Atalho |
|---|---|
| Desenhar / mover / redimensionar | clique / arraste a nota / arraste a borda direita |
| Apagar | botão direito (ou ferramenta Erase) |
| Selecionar por retângulo | Ctrl+arraste (ou ferramenta Select) |
| Ferramentas | P (lápis), E (seleção), D (borracha) |
| Desfazer / refazer | Ctrl+Z / Ctrl+Shift+Z ou Ctrl+Y |
| Selecionar tudo, copiar, recortar, colar | Ctrl+A, Ctrl+C, Ctrl+X, Ctrl+V (cola no último clique) |
| Duplicar à direita | Ctrl+B ou Ctrl+D |
| Quantizar | Ctrl+Q |
| Transpor | ↑ / ↓ (Shift = oitava) |
| Mover no tempo | ← / → (um passo do snap) |
| Snap desligado durante o arraste | Alt |
| Play / stop | Espaço |
| Rolar / zoom | roda, Shift+roda, Ctrl+roda (horizontal), Alt+roda (vertical) |

## Compilar no Linux (Ubuntu 24.04)

```bash
sudo apt install build-essential cmake ninja-build git pkg-config \
  libasound2-dev libjack-jackd2-dev libfreetype-dev libfontconfig1-dev \
  libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxext-dev \
  libxcomposite-dev libgl1-mesa-dev

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

A primeira configuração baixa o JUCE 8.0.9 e o clap-juce-extensions automaticamente.

Onde ficam os arquivos gerados (`build/WaveLead_artefacts/Release/`):

| Formato | Caminho | Instalar em |
|---|---|---|
| Standalone | `Standalone/WaveLead` | executar direto |
| VST3 | `VST3/WaveLead.vst3` | `~/.vst3/` |
| CLAP | `CLAP/WaveLead.clap` | `~/.clap/` |
| LV2 | `LV2/WaveLead.lv2` | `~/.lv2/` |

## Testes

```bash
cmake --build build --target WaveLeadTests WaveLeadUITests
./build/WaveLeadTests              # testes unitários (DSP, motor, sequenciador)
./build/WaveLeadUITests_artefacts/Release/WaveLeadUITests   # interação com o piano roll
ctest --test-dir build             # tudo
./build/WaveLeadTests "[.bench]"   # benchmark de CPU
```

## Estrutura

```
source/
├── core/        processor, parâmetros, estado
├── voice/       Voice + SynthEngine (C++ puro, testável sem JUCE)
├── gui/         editor, abas synth/ e pianoroll/, tema neon
├── sequencer/   pattern, sequenciador (C++ puro), undo, MIDI/estado
├── dsp/         osciladores, filtros, envelopes (modulação e FX nas Fases 3 e 4)
└── presets/     presets de fábrica (Fase 7)
tests/           testes Catch2 (motor, sequenciador e UI do piano roll)
```
