# WaveLead

Sintetizador com piano roll integrado e timbres cyberpunk. Plano completo em [PLANO.md](PLANO.md).

**Status:** Fase 1 concluída: motor de síntese.

- 2 osciladores (saw, square/PWM, triangle, sine) com antialiasing PolyBLEP
- Unison de até 16 vozes por oscilador, com detune e abertura estéreo (supersaw)
- Filtros: Ladder 24 dB (estilo Moog, auto-oscila), LP 12/24, HP 12, BP 12, Notch, com drive
- Envelopes ADSR de filtro (bipolar, ±8 oitavas) e de amplitude (com velocity), key tracking
- Modos Poly (1–16 vozes, roubo de voz), Mono e Legato, glide, pitch bend e pedal de sustain
- Osciloscópio e interface neon redimensionável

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
cmake --build build --target WaveLeadTests
./build/WaveLeadTests              # testes unitários
./build/WaveLeadTests "[.bench]"   # benchmark de CPU
```

## Estrutura

```
source/
├── core/        processor, parâmetros, estado
├── voice/       Voice + SynthEngine (C++ puro, testável sem JUCE)
├── gui/         editor + tema neon (lookandfeel/)
├── sequencer/   piano roll / sequenciador (Fase 2)
├── dsp/         osciladores, filtros, envelopes (modulação e FX nas Fases 3 e 4)
└── presets/     presets de fábrica (Fase 7)
tests/           testes Catch2 do motor de áudio
```
