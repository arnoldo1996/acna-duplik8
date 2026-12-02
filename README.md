# ACNA AUDIO — DUPLIK8

**Dual-engine resynthesis · Harmonic manipulation · Infinite texture**

DUPLIK8 is a harmonic reconstruction and textural mutation workstation. It listens to audio, tracks its fundamental, rebuilds the spectrum as an additive harmonic instrument, and freezes up to eight captured fragments into granular and additive sustains. Those engines can feed, mutate and modulate one another through a real audio matrix — even when an engine is muted.

![DUPLIK8 — Engine A](docs/images/acna_duplik8_engine_a.png)

---

## What is inside

### ENGINE A — RECONSTRUCT

- Real-time YIN pitch tracking with **BASS** and **MELODY** ranges
- 64-partial additive resynthesis from live spectral analysis
- Dry → reconstructed **MORPH**
- Five **EMPHASIS** characters: Smooth, Warm, Neutral, Bright, Aggressive
- Continuous **ODD / EVEN** harmonic balance
- **SHIFT** formant / tonal relocation without changing the fundamental
- **DENSITY**, **COMP** (spectral compression), **F-BOOST** (+12 dB) and **ROOT** isolation
- **COLOR** pitch correction with scale snapping and root selection
- **SHAPE** waveshaping that adds harmonics to the rebuilt spectrum
- **HARMONIC ORBIT**: 16 draggable harmonic bands, randomise, tilt, animate, freeze, spectral spread and inharmonic detune

### ENGINE B — SUSTAIN

- **Eight independent capture slots** with threshold, manual and MIDI triggering
- Replace and overdub capture management, mute, solo, clear
- Infinite sustain or timed decay, with per-slot decay scaling
- Granular Glade: grain size, density, position, scan, motion (static / drift / random / sequenced), stereo spread
- Additive Tide: fundamental + 24-partial harmonic reconstruction of the captured loop
- Transient-aware grain scheduling derived from a captured attack map
- Per-slot pitch, pan, level, position, grain size, blend, decay and motion
- Live input granular layer for matrix routes into `B IN`

### MUTATION MATRIX

Six source → destination routes with independent depth:

| Source | Destination |
| --- | --- |
| Input, Reconstruct, Sustain, A+B, Injected sample, Feedback | A In, B In, Filter, Space, Feedback |

- Audio-rate cross-engine routing
- Feedback delay with tone damping and safety limiting
- Sample injection (WAV / AIFF / FLAC / OGG) into either engine
- Modulation remains independent of audible output: muting an engine does not disable it as a matrix source

### MODULATION

- 4 × LFO (shape, sync, division, rate, phase)
- 2 × Jitter (smooth / stepped)
- 2 × Sequencer (pattern, steps, probability, glide)
- Envelope follower
- 8 × per-slot envelopes
- 4 macros + XY pad
- 8 drag-and-drop modulation routes
- Every continuous control is a drop target; modulation is shown as a magenta activity ring

### CHARACTER & SPACE

Filter (LP / HP / BP / notch, resonance, drive) · Drive (saturate / fold / clip) · Feedback delay · Algorithmic reverb with freeze and modulation · Stereo width and mid/side · Dynamics and transient shaping · Limiter · Parallel FX mix.

### LIBRARY / PERFORMANCE

Eight factory programs, user presets, A/B comparison, undo/redo, musical **MUT** randomisation, and **preset morphing** between two captured states.

---

## Gallery

| Engine B | Mutation Matrix |
| --- | --- |
| ![Engine B](docs/images/acna_duplik8_engine_b.png) | ![Matrix](docs/images/acna_duplik8_matrix.png) |

| Modulation | Effects |
| --- | --- |
| ![Modulation](docs/images/acna_duplik8_modulation.png) | ![Effects](docs/images/acna_duplik8_effects.png) |

![Preset Library](docs/images/acna_duplik8_presets.png)

---

## Signal flow

```
INPUT · SIDECHAIN
      │
      ▼
CAPTURE MATRIX ── eight slots ── threshold / manual / MIDI
      │
      ├──────────────► ENGINE A: RECONSTRUCT
      │                 pitch tracker → additive harmonic bank
      │                 emphasis · odd/even · shift · density · comp
      │                 f-boost · root · color · shape · orbit
      │
      └──────────────► ENGINE B: SUSTAIN
                        additive tide + granular glade
                        eight loops · motion · transient protection
      │
      ▼
MUTATION MATRIX ── cross-feed · feedback · sample injection
      │
      ▼
FILTER → DRIVE → FEEDBACK → SPACE → WIDTH → DYNAMICS → LIMITER
      │
      ▼
DRY / WET · PARALLEL · OUTPUT
```

---

## Build

Requirements:

- Windows 10/11 x64 or macOS 10.13+
- Visual Studio 2022 with the **Desktop development with C++** workload (Windows) / Xcode command line tools (macOS)
- CMake 3.22+
- JUCE 8.0.6 (vendored in `JUCE/`)

Windows:

```powershell
.\build.ps1
```

macOS:

```bash
./build-macos.sh
```

The macOS helper builds VST3, AU and Standalone. Windows builds VST3 and Standalone.

The script configures with the Visual Studio 17 2022 generator, builds the VST3 and Standalone targets, runs the core/DSP/processor tests, renders the interface previews, and validates the VST3 by loading it in a host process.

Other commands:

```powershell
.\build.ps1 -SkipTests     # plugin only
.\build.ps1 -Clean         # wipe the build directory first
.\clean.ps1                # remove build and dist
.\package.ps1              # create dist/ACNA_DUPLIK8_1.0.0_Windows_x64.zip
```

Build outputs:

- `build/DUPLIK8_artefacts/Release/VST3/ACNA DUPLIK8.vst3`
- `build/DUPLIK8_artefacts/Release/Standalone/ACNA DUPLIK8.exe`
- Installed VST3: `C:\Program Files\Common Files\VST3\ACNA DUPLIK8.vst3`
- Installer: `dist\ACNA_DUPLIK8_1.0.0_Setup.exe`
- Release zip: `dist\ACNA_DUPLIK8_1.0.0_Windows_x64.zip`
- Checksums: `dist\SHA256SUMS.txt`

The installer is built with Inno Setup from `installer/ACNA_DUPLIK8.iss`. It is unsigned, so Windows SmartScreen may warn on first run.

---

## MIDI capture map

| Note | Action |
| --- | --- |
| 36–43 | Capture / replace slot 1–8 |
| 48–55 | Clear slot 1–8 |

Capture length and mode are set in the Capture Matrix strip. In `MIDI` mode the threshold detector is disabled; notes remain the trigger. The plugin also accepts MIDI in `THRESHOLD` and `MANUAL` modes.

---

## Factory programs

1. **INIT SPECTRUM** — neutral full reconstruct
2. **BASS RECONSTRUCTION** — bass tracking, retuned fundamentals, compressed harmonic stack
3. **INFINITE CATHEDRAL** — long captures, additive tide, wide frozen space
4. **GLASS MUTATION** — bright shifted partials, animated orbit, A→B feed
5. **GRANULAR TIDE** — random wide grain cloud
6. **ODD HARMONICS** — odd-only partials and driven edge
7. **FROZEN ORBIT** — held harmonic structure with self-feeding sustain
8. **DEAD SIGNAL** — grain shards, foldback drive, unstable feedback

User presets are saved as `.duplik8` files in:

```
Documents\ACNA Audio\DUPLIK8\Presets
```

---

## Tests

The repository includes four test stages plus a host validation:

- `DUPLIK8_CORE_TESTS` — tuning, scaling, formatting, parameter mapping
- `DUPLIK8_DSP_TESTS` — pitch tracking, spectrum analysis, capture, reconstruct, sustain, modulation, effects, matrix
- `DUPLIK8_PROCESSOR_TEST` — end-to-end processing, threshold/MIDI captures, all factory programs, A/B, user preset round-trip, state restore
- `DUPLIK8_UI_PREVIEW` — headless screenshots of every panel
- `DUPLIK8_VST3_HOST_TEST` — loads the built VST3, discovers buses/programs/parameters, processes audio, restores state and creates the editor

See [docs/VALIDATION.md](docs/VALIDATION.md) for the recorded results.

---

## Design notes

- **Monophonic harmonic tracking.** Engine A follows one fundamental at a time. This is intentional: it is a reconstruction instrument, not a polyphonic pitch shifter. Engine B handles the polyphonic/textural side through captures.
- **No hidden dry path.** At `MORPH = 100` Engine A produces only the rebuilt signal; `MIX` controls the parallel dry blend at the output.
- **Muted engines remain sources.** Matrix sources are tapped before mute/level, so an inaudible engine can still modulate or feed another.
- **Safety by construction.** Matrix feedback, FX feedback and the limiter are bounded; the VST3 host test verifies finite, bounded output.

---

## Layout

```
Source/
├── Core/        pitch, spectrum, capture, capture manager, modulation
├── Engines/     reconstruct, sustain, mutation matrix
├── Effects/     filter, drive, feedback, space, width, dynamics
├── Plugin/      processor, parameters, editor
└── UI/          theme, look & feel, spectrum, orbit, capture grid,
                  performance, engines, matrix, modulation, effects, presets
Tests/           core, DSP, processor, UI preview, VST3 host
docs/            manual, validation, screenshots
JUCE/            JUCE 8.0.6 (vendored)
```

---

**ACNA AUDIO** · DUPLIK8 1.0.0 · Windows x64 · VST3 + Standalone

*Reconstruct the signal. Sustain the fragments. Mutate the spectrum.*
