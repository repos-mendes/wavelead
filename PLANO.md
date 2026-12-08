# WAVELEAD — Plano de Desenvolvimento

> Instrumento virtual (plugin + standalone) com **piano roll integrado** no estilo FL Studio,
> motor de síntese focado em **timbres cyberpunk / synthwave / darksynth** e um sistema
> de **modulação** completo (matriz, LFOs, envelopes, MSEG, macros).

---

## 1. Visão do produto

| Item | Decisão |
|---|---|
| Formatos | VST3, CLAP, AU (macOS), LV2 (Linux) + **app standalone** |
| Plataformas | Linux, Windows, macOS |
| Tipo | Instrumento (gera áudio a partir de notas do piano roll interno **ou** MIDI do host) |
| Público | Produtores de synthwave, darksynth, cyberpunk, industrial, trilhas de games |
| Diferencial | Piano roll completo *dentro* do plugin, com automação por nota ligada diretamente aos destinos de modulação do synth |

### Modos de operação
1. **Plugin no DAW** — o piano roll interno toca sincronizado ao transporte do host (BPM, posição, play/stop). O usuário pode ignorar o piano roll e tocar via MIDI do DAW.
2. **Standalone** — transporte próprio, entrada MIDI, gravação, export de WAV/MIDI.

---

## 2. Stack tecnológica

| Camada | Escolha | Motivo |
|---|---|---|
| Linguagem | **C++20** | Padrão para DSP em tempo real |
| Framework | **JUCE 8** | Plugin wrappers, GUI, MIDI, standalone, multiplataforma |
| CLAP | `clap-juce-extensions` | Suporte CLAP (modulação polifônica por nota) |
| Build | **CMake** + Ninja | Integração com JUCE e CI |
| DSP extra | `juce::dsp` + código próprio (osciladores band-limited, filtros ZDF) | Controle total do som |
| GUI | JUCE Components + OpenGL (opcional p/ visualizadores) | Piano roll com muitas notas precisa de render rápido |
| Testes | Catch2 + `pluginval` | Unit tests de DSP/modelo e validação de plugin |
| CI | GitHub Actions (Linux/Win/macOS) | Builds e artefatos automáticos |

> Alternativa considerada: Rust + `nih-plug`. Mais seguro em memória, mas o ecossistema
> de GUI para um piano roll complexo ainda é menos maduro. **Recomendação: JUCE.**

---

## 3. Arquitetura

```
┌───────────────────────────── GUI (Message Thread) ─────────────────────────────┐
│  PianoRollView │ SynthPanel │ ModMatrixView │ FXRack │ PresetBrowser │ Scopes  │
└──────────┬──────────────────────────┬──────────────────────────────────────────┘
           │ comandos (fila lock-free) │ parâmetros (APVTS / atômicos)
┌──────────▼──────────┐      ┌────────▼─────────────────────────────────────────┐
│ PatternModel        │      │ AudioProcessor (Audio Thread)                    │
│ (notas, clips,      │─────▶│  Sequencer ──▶ VoiceManager ──▶ Voice[n]          │
│  automação por nota)│snapshot│   (sync host)   (poly/mono/legato/glide)        │
│  Undo/Redo          │      │                     │                            │
└─────────────────────┘      │         ModulationEngine (por voz + global)      │
                             │                     │                            │
                             │                  FX Chain ──▶ Saída              │
                             └──────────────────────────────────────────────────┘
```

### Regras de tempo real
- Zero alocação, lock ou I/O na audio thread.
- GUI edita o `PatternModel`; a audio thread recebe um **snapshot imutável** trocado via ponteiro atômico (double buffer / RCU).
- Parâmetros via `AudioProcessorValueTreeState`; valores modulados calculados por bloco (control rate, ex. a cada 32 samples) com suavização, e por sample onde necessário (FM, filtro).

### Estrutura de pastas proposta
```
wavelead/
├── CMakeLists.txt
├── libs/                 # JUCE, clap-juce-extensions (submódulos)
├── source/
│   ├── core/             # PluginProcessor, estado, serialização
│   ├── sequencer/        # PatternModel, Sequencer, quantize, arp, chords
│   ├── dsp/
│   │   ├── oscillators/  # VA, wavetable, FM, noise, sub
│   │   ├── filters/      # ladder, SVF, comb, formant
│   │   ├── envelopes/    # ADSR, MSEG
│   │   ├── modulation/   # LFO, ModMatrix, macros
│   │   └── fx/           # distorção, chorus, delay, reverb...
│   ├── voice/            # Voice, VoiceManager, unison
│   ├── gui/
│   │   ├── pianoroll/
│   │   ├── synth/
│   │   ├── modulation/
│   │   └── lookandfeel/  # tema neon/cyberpunk
│   └── presets/
├── resources/            # wavetables, fontes, presets de fábrica
└── tests/
```

---

## 4. Piano Roll (estilo FL Studio)

### 4.1 Essencial (MVP)
- Grade com **snap** (1/1 até 1/64, tercinas, "none"), zoom horizontal/vertical, scroll.
- Teclado lateral clicável (pré-escuta), destaque de **escala** (maior, menor, frígio, harmônica menor, etc.).
- Ferramentas: **Draw (lápis)**, **Paint** (pinta notas arrastando), **Delete**, **Select**, **Slice**, **Mute**.
- Mover, redimensionar, duplicar (Ctrl+B estilo FL), copiar/colar, transpor (setas / Shift+setas oitava).
- **Painel de eventos** inferior: velocity (padrão) + pan, release velocity, fine pitch.
- Loop region, play/stop, metrônomo, sincronia com o host.
- **Undo/Redo** ilimitado.
- Import/Export **.mid** e **drag-and-drop** do clip para o DAW.

### 4.2 Avançado
- **Ghost notes** de outros patterns.
- **Slide notes / Portamento por nota** (como o slide do FL): a nota desliza o pitch até a próxima.
- **Automação por nota**: cada nota pode carregar curvas próprias (cutoff, wavetable position, macro 1–4) → enviadas como fontes de modulação "Note Expression" (compatível com MPE/CLAP).
- Ferramentas de **Chord** (stamp de acordes), **Strum**, **Arpeggiate**, **Quantize** (com força %), **Humanize**, **Randomize**, **Flip/Reverse**, **Legato**, **Scale Lock**.
- Múltiplos **patterns** (A, B, C...) trocáveis via nota-chave ou automação do host.
- Arpejador em tempo real (up, down, up-down, random, chord, com gate/swing).
- Gerador de **sequência acid/bassline** ("riff machine" simplificado) para ideias rápidas.

---

## 5. Motor de síntese

### 5.1 Arquitetura da voz
```
OSC A ─┐
OSC B ─┼─▶ Mixer ─▶ FILTRO 1 ─┬─▶ (serial / paralelo) ─▶ VCA ─▶ Drive por voz ─▶ Pan
OSC C ─┤             FILTRO 2 ─┘
SUB   ─┤
NOISE ─┘
```

### 5.2 Osciladores
| Oscilador | Detalhes |
|---|---|
| **VA (analógico virtual)** | Saw, square/PWM, triangle, sine — band-limited (PolyBLEP/minBLEP) |
| **Supersaw / Unison** | Até 16 vozes, detune, spread estéreo, blend, fase aleatória |
| **Wavetable** | Tabelas de fábrica (metálicas, vocais, digitais, "glitch") + import de WAV; posição modulável |
| **FM / PM** | OSC B modula A (e vice-versa), ratio, feedback — essencial para baixos agressivos e sinos digitais |
| **Sync / Ring Mod** | Hard sync e ring mod entre osciladores |
| **Sub** | Sine/square –1/–2 oitavas |
| **Noise** | White, pink, "digital/crackle", sample-and-hold |

### 5.3 Filtros
- **Ladder 24 dB** (estilo Moog, ZDF) com drive — leads e baixos gordos
- **SVF 12/24 dB** LP/HP/BP/Notch — multiuso
- **Diode / acid** — 303-like
- **Comb** — timbres metálicos, ressonâncias "cyber"
- **Formant (vogais)** — vozes robóticas
- Roteamento serial/paralelo, key tracking, envelope dedicado.

### 5.4 Modos de voz
Poly (até 32 vozes), Mono, Legato, **Glide** (tempo constante ou taxa), Voice stealing configurável, Unison.

### 5.5 FX Rack (reordenável)
Distortion (tube, hard clip, wavefolder, fuzz), **Bitcrusher/Downsample**, Chorus/Ensemble (Juno-like), Phaser, Flanger, **Stereo Delay** (ping-pong, tape, sincronizado), **Reverb** (hall gigante / plate), **Tape/VHS** (wow & flutter, saturação, ruído — essencial para a estética retrô), EQ 3 bandas, Compressor, **Sidechain pump** (LFO de volume sincronizado), Limiter.

---

## 6. Sistema de Modulação

### 6.1 Fontes
| Fonte | Qtd | Detalhes |
|---|---|---|
| **LFO** | 4 | Sine, tri, saw, square, S&H, smooth random, **shape desenhável**; sync ao BPM, retrigger, fade-in, fase, modo envelope (one-shot), poly/global |
| **Envelopes** | 3 + Amp | ADSR com curvas ajustáveis; ENV extra para pitch/filtro |
| **MSEG** | 2 | Editor de segmentos multi-ponto com curvas, loop, sync — "LFOs desenhados" |
| **Macros** | 8 | Knobs nomeáveis que controlam vários destinos; expostos ao host |
| **Performance** | — | Velocity, release velocity, **aftertouch**, **mod wheel**, pitch bend, key track, MPE (slide, pressure) |
| **Por nota (piano roll)** | 4 | Curvas de automação desenhadas na nota (seção 4.2) |
| **Random** | 2 | Valor aleatório por nota / por ciclo |
| **Step Sequencer / Trance Gate** | 1 | 16–32 passos, sincronizado |

### 6.2 Destinos
Praticamente qualquer parâmetro contínuo: pitch, fine, wavetable position, PWM, FM amount, unison detune/spread, níveis do mixer, cutoff, ressonância, drive, pan, volume, taxas/profundidades de outros LFOs (modulação de modulação), parâmetros de FX (delay mix, chorus rate, bitcrush...).

### 6.3 Interface de modulação
- **Drag-and-drop**: arraste a fonte e solte no knob (estilo Serum/Vital).
- Anel colorido no knob mostrando a faixa de modulação; animação em tempo real do valor atual.
- **Matriz de modulação** (tabela): fonte → destino, quantidade (bipolar/unipolar), **curva**, **via** (fonte auxiliar que escala a quantidade, ex. mod wheel controla o quanto o LFO afeta o cutoff).
- 32–64 slots.

### 6.4 Implementação
- Cada voz tem seu `ModulationState`; fontes globais calculadas uma vez por bloco.
- Somatório de modulação aplicado ao valor base normalizado (0–1) e então mapeado ao range do parâmetro.
- Control rate (32 samples) + interpolação linear; pitch/FM a audio rate.

---

## 7. Identidade sonora cyberpunk — presets de fábrica

Banco inicial de ~100 presets organizados por categoria:

| Categoria | Exemplos de presets | Receita principal |
|---|---|---|
| **Leads** | *Neon Blade*, *Night City Lead*, *Chrome Scream* | Supersaw 7 vozes + ladder + chorus + delay ping-pong |
| **Basses** | *Reese Grid*, *Black ICE*, *Midnight Pulse* | Saws desafinadas / FM + diode filter + distortion; baixo sidechain "darksynth" com ENV curto |
| **Arps / Plucks** | *Data Stream*, *Synapse Pluck* | Square/PWM, envelope rápido no filtro, delay 1/8 pontuado |
| **Pads** | *Acid Rain Skyline*, *Megacorp Atrium* | Wavetable lenta + LFO na posição + reverb enorme + tape |
| **Brass / Stabs** | *Overdrive Stab*, *Blade Brass* | Saw + envelope de filtro estilo CS-80/Jupiter |
| **FX / Glitch** | *System Failure*, *Netrunner Noise* | Noise + comb + bitcrush + S&H rápido |
| **Vozes robóticas** | *Android Choir*, *Vox Implant* | Formant filter modulado por LFO/MSEG |
| **Drums sintetizados** (opcional) | *Gated Snare 84*, *Cyber Kick* | Seno com pitch-env + noise + gated reverb |

Cada preset com **4 macros** já mapeadas (ex.: "Neon", "Grit", "Space", "Motion").

### Visual
Tema escuro com neons (magenta `#FF2A6D`, ciano `#05D9E8`, roxo `#7700FF`), fontes monoespaçadas, scanlines sutis, osciloscópio e espectro animados. Skin alternativa "light/clean" para acessibilidade.

---

## 8. Roadmap por fases

| Fase | Duração estimada* | Entregáveis |
|---|---|---|
| **0. Fundação** | 1–2 semanas | Repo, CMake + JUCE, build VST3/CLAP/Standalone vazio, CI, `pluginval` passando |
| **1. Synth mínimo** | 3–4 semanas | 2 osc VA + unison, 1 filtro ladder/SVF, ADSR amp/filtro, polifonia, glide, tocando via MIDI do host |
| **2. Piano roll MVP** | 4–6 semanas | Grade, draw/select/delete/move/resize, velocity, snap, zoom, sync com host, undo/redo, salvar no estado do plugin, export MIDI |
| **3. Modulação** | 3–4 semanas | 4 LFOs, 2 ENVs extras, macros, matriz, drag-and-drop, visualização nos knobs |
| **4. Expansão sonora** | 4–5 semanas | Wavetable, FM, sync/ring, sub/noise, filtros comb/formant/diode, FX rack completo |
| **5. Piano roll avançado** | 3–4 semanas | Slides, automação por nota, chord/strum/arp/quantize/humanize, scale lock, ghost notes, múltiplos patterns |
| **6. MSEG + MPE** | 2–3 semanas | Editor MSEG, step/trance gate, suporte MPE e note expressions CLAP |
| **7. Presets & UI final** | 3–4 semanas | Banco de ~100 presets, browser com tags/favoritos, tema neon, resize da janela, HiDPI |
| **8. Beta & lançamento** | 3–4 semanas | Otimização de CPU (SIMD), testes em DAWs (Reaper, Bitwig, FL, Ableton, Ardour), instaladores, licenciamento, documentação |

\*Estimativas para 1 desenvolvedor em tempo integral → **~7–9 meses** até a v1.0.
O **MVP utilizável** (fases 0–3) sai em ~3 meses.

---

## 9. Testes e qualidade
- **Unit tests** (Catch2): osciladores (aliasing, frequência), filtros (resposta), quantize, serialização do pattern, matriz de modulação.
- **Render tests**: renderizar presets offline e comparar com referência (detecta regressões sonoras).
- **pluginval** nível 10 no CI.
- **Testes em DAWs** reais, especialmente sync de transporte (loop, mudança de BPM, salto de posição).
- Perfil de CPU: meta de < 3% de CPU por instância com 8 vozes de unison em lead típico.

## 10. Riscos e mitigações
| Risco | Mitigação |
|---|---|
| Sync com transporte do host varia entre DAWs | Camada `HostTransport` isolada + matriz de testes por DAW |
| Piano roll lento com muitas notas | Render com culling, cache de camadas, OpenGL se necessário |
| Aliasing em supersaw/FM | PolyBLEP + oversampling 2x/4x selecionável |
| Escopo grande demais | Seguir fases; lançar MVP cedo para feedback |
| Licença do JUCE | JUCE é AGPLv3 ou licença comercial — decidir modelo (open source vs. pago) antes do lançamento |

---

## 11. Próximos passos imediatos
1. Decidir licença/modelo de negócio (open source AGPL vs. comercial com licença JUCE).
2. Instalar toolchain no Linux: `cmake`, `ninja`, `g++`/`clang`, dependências do JUCE (`libasound2-dev libjack-jackd2-dev libfreetype-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libgl-dev libcurl4-openssl-dev libwebkit2gtk-4.1-dev`).
3. Executar a **Fase 0**: esqueleto do projeto com JUCE + CMake gerando VST3/CLAP/Standalone.
4. Prototipar o som do primeiro preset ("Neon Blade") para validar a identidade sonora cedo.
