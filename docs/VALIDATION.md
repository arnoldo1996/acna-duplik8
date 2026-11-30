# DUPLIK8 — Build and Validation Record

**Version:** 1.0.0
**Platform:** Windows x64 (validated); macOS helper script provided (VST3/AU/Standalone)
**Toolchain:** Visual Studio 2022 (MSVC 19.44), CMake 3.22+, JUCE 8.0.6
**Formats:** VST3, Standalone (Windows); VST3, AU, Standalone (macOS)
**Build configuration:** Release

---

## Build

```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DDUPLIK8_BUILD_TESTS=ON
cmake --build build --config Release --target DUPLIK8_VST3 DUPLIK8_Standalone ^
    DUPLIK8_CORE_TESTS DUPLIK8_DSP_TESTS DUPLIK8_PROCESSOR_TEST ^
    DUPLIK8_UI_PREVIEW DUPLIK8_VST3_HOST_TEST
```

All targets compile without errors. The VST3 post-build step installs the bundle to:

```
C:\Program Files\Common Files\VST3\ACNA DUPLIK8.vst3
```

Artefacts:

- `build/DUPLIK8_artefacts/Release/VST3/ACNA DUPLIK8.vst3`
- `build/DUPLIK8_artefacts/Release/Standalone/ACNA DUPLIK8.exe`

---

## Core tests

`DUPLIK8_CORE_TESTS` — PASS

Covered:

- decibel conversion and soft limiting
- MIDI note / frequency conversion
- chromatic scale snapping with colour amount
- sync division math
- parameter value formatting
- parameter-to-modulation-destination mapping
- scale membership
- scientific pitch naming
- sine-table interpolation accuracy

## DSP tests

`DUPLIK8_DSP_TESTS` — PASS

Covered:

- YIN pitch tracking on a 220 Hz tone (220.00 Hz, high confidence)
- spectrum RMS, harmonic count and fundamental snapshot
- 200 ms capture length, completion state and peak map
- threshold capture filling a slot
- 64-partial reconstruct output (finite, audible, harmonic display non-zero)
- sustain slot capture, additive/granular output (finite, audible)
- LFO range and modulation route application
- filter + drive + feedback + reverb + width + dynamics chain (finite, bounded)
- matrix routing into the B input and destination control readout

## Processor integration tests

`DUPLIK8_PROCESSOR_TEST` — PASS

Covered:

- stereo processing remains finite, audible and bounded
- threshold capture fills at least one slot
- pitch tracker locks to 220 Hz through the full processor
- all eight factory programs load and process cleanly
- A/B state comparison round-trips
- user preset save/load round-trips parameter state
- preset morph blends continuous parameters and restores endpoints from state
- musical mutate keeps randomised parameters inside their ranges
- MIDI note 36 triggers a capture
- plugin state and orbit values serialise/restore

## VST3 host validation

`DUPLIK8_VST3_HOST_TEST` — PASS

The built VST3 was loaded through JUCE's VST3 host:

- bundle exists and type is discovered
- instance is created at 48 kHz / 512 samples
- full parameter set (>= 120 parameters) is exposed
- eight factory programs are exposed
- MIDI input and sidechain input bus are present
- 120 blocks of 220 Hz audio process to finite output
- state serialises and restores
- editor is created at 1360 × 900

## UI preview

`DUPLIK8_UI_PREVIEW` — PASS

Rendered at 1360 × 900 for every panel, plus a 1200 × 820 compact layout check:

- `docs/images/acna_duplik8_engine_a.png`
- `docs/images/acna_duplik8_engine_b.png`
- `docs/images/acna_duplik8_matrix.png`
- `docs/images/acna_duplik8_modulation.png`
- `docs/images/acna_duplik8_effects.png`
- `docs/images/acna_duplik8_presets.png`
- `docs/images/acna_duplik8_compact.png`

## Installer

`installer/ACNA_DUPLIK8.iss` compiles with Inno Setup 6 to:

```
dist/ACNA_DUPLIK8_1.0.0_Setup.exe
```

The installer writes the VST3 bundle to `{commoncf64}\VST3\ACNA DUPLIK8.vst3`, installs the standalone and documentation under `ACNA AUDIO\DUPLIK8`, and registers an uninstaller. It is unsigned; code signing is required to avoid SmartScreen warnings.

---

## Notes and limits

- Engine A is monophonic by design. It tracks one fundamental and rebuilds its harmonic series.
- Capture audio is held in RAM (up to 8 seconds per slot, eight slots).
- Injected samples are not embedded in presets or plugin state; reload the file after restoring a session.
- The editor minimum is 1200 × 820 so the performance panel and all modulation chips remain usable.
- The VST3 host test uses the release bundle; DAW-specific validation (Ableton Live, Bitwig, Reaper, Cubase) is recommended before public release.

---

## Test commands

```powershell
.\build.ps1
```

or individually:

```powershell
& .\build\DUPLIK8_CORE_TESTS_artefacts\Release\DUPLIK8_CORE_TESTS.exe
& .\build\DUPLIK8_DSP_TESTS_artefacts\Release\DUPLIK8_DSP_TESTS.exe
& .\build\DUPLIK8_PROCESSOR_TEST_artefacts\Release\DUPLIK8_PROCESSOR_TEST.exe
& .\build\DUPLIK8_UI_PREVIEW_artefacts\Release\DUPLIK8_UI_PREVIEW.exe docs\images
& .\build\DUPLIK8_VST3_HOST_TEST_artefacts\Release\DUPLIK8_VST3_HOST_TEST.exe "build\DUPLIK8_artefacts\Release\VST3\ACNA DUPLIK8.vst3"
```
