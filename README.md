# WaveLead

Sintetizador com piano roll integrado e timbres cyberpunk. Plano completo em [PLANO.md](PLANO.md).

**Status:** Fase 0, a base do projeto. É um synth simples (saw/square/triangle/sine + ADSR) com teclado na tela, gerado como VST3, CLAP, LV2 (Linux), AU (macOS) e Standalone.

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

## Estrutura

```
source/
├── core/        processor, parâmetros, estado
├── voice/       vozes do synth
├── gui/         editor + tema neon (lookandfeel/)
├── sequencer/   piano roll / sequenciador (Fase 2)
├── dsp/         osciladores, filtros, envelopes, modulação, FX (Fases 1, 3 e 4)
└── presets/     presets de fábrica (Fase 7)
```
