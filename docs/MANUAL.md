# ACNA DUPLIK8 — Manual

**Version 1.0.0 · VST3 / Standalone · Windows x64**

---

## 1. First run

1. Insert DUPLIK8 on an audio track (it is an effect, not a generator).
2. Feed it a monophonic or strongly pitched source: bass, vocal, guitar, synth lead, a single drum loop.
3. Play. Engine A starts reconstructing as soon as the pitch tracker locks.
4. Let a phrase play above the capture threshold. The Capture Matrix fills empty slots automatically.
5. Raise **B LEVEL** and open the **B / SUSTAIN** tab. Each captured slot becomes a looping, granulating, harmonically sustained layer.

The plugin is designed to be played from the source. There is no internal sequencer; all timing comes from the DAW or from the incoming audio.

---

## 2. Header

| Control | Function |
| --- | --- |
| Preset browser | Factory programs (F) and user presets (U). Use `<` / `>` for factory stepping. |
| A / B | Two complete plugin states for comparison. Switching saves the current state first. |
| MUT | Musical randomisation across harmonic, sustain, width, space and matrix depth controls. |
| UNDO / REDO | Parameter undo history. |
| SET | Load or clear an injection sample, open the preset folder, reset the orbit, show About. |
| PITCH chip | Detected note and cents offset. |
| SUSTAIN chip | Held slots / active grains. |
| CPU chip | Audio-thread load estimate. |
| INJECTION chip | Name of the loaded matrix sample. |

---

## 3. Spectral field

### Spectrum

The main display is a log-frequency spectrum from 20 Hz to 20 kHz with a waveform ribbon at the bottom. Cyan is the live spectrum; amber vertical lines mark tracked harmonics. The numbered markers show the first twelve partials.

### Harmonic Orbit

The circular display is the signature harmonic editor. Sixteen bands each control four partials of the reconstructed spectrum.

- **Drag a band outward** to boost it; inward to suppress it.
- **Shift-drag** vertically to tilt the whole harmonic field.
- **Double-click** a band to reset it to unity.
- **Right-click** a band to reset it.
- **RND** randomises the field with a centre bias.
- **FLAT** returns every band to unity.
- **FREEZE** holds the current harmonic amplitudes. The fundamental can still track, but the timbre stops updating.
- **ORBIT SPREAD** makes the partial series progressively inharmonic for a metallic, unstable edge.
- **ORBIT DETUNE** shifts partials by up to ±50 cents in an alternating pattern for beating and width.

The Engine A tab adds **ORBIT ANIM**, **ORBIT RATE** and **ORBIT TILT** for continuous movement. Orbit values are saved with the preset and are included in A/B states.

---

## 4. Capture Matrix

Eight independent sustain slots.

### Capture modes

| Mode | Behaviour |
| --- | --- |
| THRESHOLD | Capture begins when the input exceeds **THRESHOLD**; it re-arms when the signal falls below roughly half the threshold. **AUTO ADVANCE** fills empty slots in order. |
| MANUAL | Nothing captures until you press **CAPTURE** or double-click a slot. |
| MIDI | Threshold detection is disabled. MIDI notes 36–43 capture slots 1–8; notes 48–55 clear them. |

### Per-slot controls

- **Level / Pan / Pitch** — mix placement and playback transposition.
- **Position / Size** — grain read position and grain-length scale.
- **Blend** — original grain character ↔ additive resynthesis for this slot.
- **Decay** — scales the global sustain duration for this slot.
- **Motion** — GLOBAL follows Engine B, or force STATIC / DRIFT / RANDOM / SEQUENCED.
- **M / S** — mute and solo. Any solo mutes non-soloed slots.
- **Right-click** a slot for Capture, Overdub and Clear.
- **Double-click** a slot to capture into it immediately.

### Capture strip

`MODE`, `SOURCE`, `THRESHOLD`, `LENGTH`, `CAPTURE`, `FREEZE`, `CLEAR ALL`.

**SOURCE** selects MAIN input or SIDECHAIN for both capture and threshold detection.

**FREEZE** prevents new threshold captures and holds the decay envelopes of all sustained slots. It does not erase anything.

**SOURCE** in the Capture Matrix selects MAIN input or SIDECHAIN for both capture and threshold detection.

---

## 5. Engine A — Reconstruct

| Control | Range | Notes |
| --- | --- | --- |
| A ON | on/off | Bypass reconstruction while leaving the input path alive. |
| MORPH | 0–100% | Dry → reconstructed. Interpolated by pitch confidence. |
| EMPHASIS | 5 modes | Smooth, Warm, Neutral, Bright, Aggressive. |
| ODD / EVEN | 0–100 | 0 = odd only, 50 = balanced, 100 = even only. |
| SHIFT | ±24 st | Relocates the spectral envelope without moving the fundamental. |
| DENSITY | 0–100% | Number of reconstructed partials (2–64). |
| COMP | 0–100% | Flattens partial amplitudes toward their mean. |
| F-BOOST | 0–12 dB | Fundamental-only boost. |
| ROOT | 0–100% | Removes all partials except the fundamental. |
| COLOR | 0–100% | Blends the tracked pitch toward the selected scale. |
| TRACKING | Bass / Melody | 30–420 Hz or 65–1700 Hz YIN search. |
| SHAPE | 0–100% | Time-domain waveshaping of the rebuilt harmonics. |
| COLOR ROOT / SCALE | 12 roots / 8 scales | Chromatic, Major, Minor, Dorian, Phrygian, Mixolydian, Pentatonic, Blues. |

### Pitch confidence

Engine A only fully commits to reconstruction when the tracker is confident. When confidence falls, the morph returns toward dry automatically. This prevents noise and unpitched material from producing unstable harmonic output.

### Tips

- Low **DENSITY** + high **F-BOOST** + **ROOT** gives a clean sub-octave / fundamental extractor.
- High **COMP** + **SHAPE** + Aggressive emphasis creates a dense, synthetic harmonic wall.
- **SHIFT** is the fastest way to move a vocal or bass from dark to airy without changing the note.
- **COLOR** with a non-chromatic scale turns DUPLIK8 into a scale-locked harmonic instrument.

---

## 6. Engine B — Sustain

### Global controls

| Control | Notes |
| --- | --- |
| B ON | Disables the sustain output; captures remain in memory. |
| ADDITIVE | Level of the harmonic reconstruction layer. |
| GRANULAR | Level of the grain layer. |
| GRAIN / RESYNTH | Crossfade from original grain character to additive character. |
| DURATION | 100% = infinite; lower values shorten the decay envelope. |
| DECAY | Base decay time for timed sustains. |
| GRAIN SIZE | 10–500 ms, scaled by each slot's SIZE. |
| DENSITY | 1.5–80 grains per second. |
| POSITION | Base scan position in the captured loop. |
| SCAN | Amount of drift / random / sequenced movement. |
| MOTION | Static, Drift, Random, Sequenced. |
| MOTION RATE | Speed of drift and sequence movement. |
| SPREAD | Grain and harmonic stereo spread. |
| TRANSIENT | Avoids slicing attacks; softens grains that start on a detected transient. |

### Slot editor

The right side of Engine B edits the selected slot. Select a slot by clicking a Capture Matrix cell or the numbered buttons. The editor follows the selection automatically.

### How the additive tide works

When a slot becomes ready, DUPLIK8 analyses a window of the captured loop to estimate its fundamental and 24 harmonic amplitudes. Those partials are resynthesised with slow independent amplitude movement and stereo distribution. The analysis refreshes periodically, so a loop with changing content produces a slowly evolving drone rather than a static organ tone.

### Live input layer

Any matrix route whose destination is **B IN** feeds the sustain engine's live granular layer. This is the path for `Reconstruct → Sustain`: reconstructed harmonics are granulated in real time even if no capture exists.

---

## 7. Mutation Matrix

| Source | Meaning |
| --- | --- |
| INPUT | The live input after input gain. |
| RECONSTRUCT | Engine A output (post-morph). |
| SUSTAIN | Engine B output. |
| A + B | Equal blend of both engines. |
| SAMPLE | The injected audio sample. |
| FEEDBACK | The matrix feedback return. |

| Destination | Meaning |
| --- | --- |
| A IN | Adds the source to Engine A's input. |
| B IN | Adds the source to Engine B's live granular layer. |
| FILTER | Audio-rate control of the FX filter cutoff/resonance. |
| SPACE | Audio-rate control of reverb size/mix. |
| FEEDBACK | Injects the source into the feedback delay. |

**MATRIX DEPTH** scales every route. **FEEDBACK**, **DELAY** and **TONE** control the global feedback loop. **SAMPLE** sets the injection level, **LOOP** sustains it, and **LOAD SAMPLE** opens a file browser.

Sources are tapped independently of engine mute and level. You can use an inaudible engine as a modulation or audio source.

### Stability

The matrix uses soft limiting on engine inputs and feedback writes. With extreme feedback settings it is designed to become unstable musically, not digitally. The output limiter is the final safety stage.

---

## 8. Modulation

### Sources

- **LFO 1–4**: sine, triangle, saw, square, sample & hold, smooth random. Tempo sync with 1/1–1/32 and triplet divisions; phase offset.
- **JITTER 1–2**: smooth or stepped random at a free rate.
- **SEQ 1–2**: ramp, sine, alternating, random or pulse patterns; 2–16 steps; probability; glide.
- **ENVELOPE**: input-reactive follower with attack, release and sensitivity.
- **MACRO 1–4**: four performance macros.
- **XY X / Y**: the performance pad axes.
- **SLOT 1–8 ENV**: each capture's decay envelope.
- **RANDOM**: a slow global random source.

### Routing

Eight routes with source, destination and bipolar depth. Drag any magenta source chip from the Performance panel onto a knob to create a route automatically. A magenta ring around a knob shows an active modulation destination; the ring brightens with modulation activity.

Modulation is computed at block rate and applied to the next block. Audio-rate matrix control is separate and runs on the audio signal itself.

---

## 9. Effects

| Module | Controls |
| --- | --- |
| FILTER | On, type (LP/HP/BP/notch), cutoff, resonance, drive. |
| DRIVE | On, type (saturate/fold/clip), amount. |
| FEEDBACK | Feedback amount, delay, damping. |
| SPACE | On, size, damping, modulation, freeze, mix. |
| WIDTH | Width, mid/side balance. |
| DYNAMICS | Compression, transient shaping, limiter. |
| MIX | FX mix, FX gain, output mix, dry level, output gain. |

`FX MIX` is a parallel blend around the whole character chain. `OUTPUT MIX` is the final dry/wet blend for the instrument; `DRY` adds unprocessed input at the summing stage.

---

## 10. Performance panel

- **XY pad**: drag to move X and Y; double-click to centre. Use the XY sources in the modulation matrix.
- **MACRO 1–4**: four knobs available as modulation sources.
- **A LEVEL / B LEVEL**: engine output levels.
- **A MUTE / B MUTE**: output mutes. Matrix sources are unaffected.
- **Source chips**: L1–L4, J1–J2, S1–S2, EV, M1. Drag onto any modulatable control.

---

## 11. Presets and state

Factory programs are rebuilt from a complete parameter default state, so loading a preset never inherits hidden settings from the previous one.

User presets store:

- every APVTS parameter
- the 16 Harmonic Orbit bands
- the current factory program index

They are written to `Documents\ACNA Audio\DUPLIK8\Presets` as `.duplik8` XML.

The injected sample is **not** embedded in presets or plugin state. Reload it from the SET menu or the Matrix panel.

### Preset morphing

The Presets tab contains a **PRESET MORPH** section:

1. Dial in a state and press **SET A**.
2. Dial in a contrasting state and press **SET B**.
3. Drag the morph slider between them.

Continuous parameters interpolate smoothly. Switches and choice parameters flip at the midpoint. Orbit gains interpolate as well. Both endpoints and the morph amount are stored with plugin state and user presets, so a saved morph can be recalled. Undo groups a morph gesture into one transaction.

---

## 12. MIDI

- Notes 36–43 capture slots 1–8 (replace).
- Notes 48–55 clear slots 1–8.
- MIDI is accepted in every capture mode; in THRESHOLD mode notes are an additional manual trigger.
- MIDI note input is used only for capture management. There is no pitch-to-MIDI output.

---

## 13. Recommended workflows

### Bass rebuild
1. Set **TRACKING = BASS**.
2. **MORPH 100**, **F-BOOST** +6 dB, **COMP** 50–70.
3. **COLOR** 100 with Chromatic or the song scale.
4. Keep **DENSITY** moderate so the fundamental stays defined.
5. Add a short capture and blend Engine B at 20–40% for movement.

### Infinite texture
1. Capture a 2–4 second phrase with **AUTO ADVANCE**.
2. Set **DURATION = INFINITE**, **DECAY** long.
3. Raise **ADDITIVE** and **GRAIN / RESYNTH** toward the additive side.
4. Use **DRIFT** or **SEQUENCED** motion with a slow rate.
5. Freeze the orbit and let the captures evolve.

### Mutating a frozen layer
1. Capture a sustained note.
2. Route `SUSTAIN → A IN` in the matrix.
3. Mute Engine B. Engine A now reconstructs the frozen layer even though B is inaudible.
4. Modulate **A SHIFT** and **ORBIT TILT**.

### Unstable but controlled
1. Route `RECONSTRUCT → FEEDBACK` and `FEEDBACK → A IN`.
2. Raise **MATRIX DEPTH** and **FEEDBACK** slowly.
3. Keep the limiter on.
4. Use **FILTER** cutoff and **WIDTH** as performance controls.

---

## 14. Troubleshooting

**No reconstruction.**
Check that PITCH shows a note. Engine A needs a confident fundamental. Raise input level, lower **DENSITY** distortion, or switch **TRACKING** range. Engine A passes dry when confidence is low, so silence is not expected.

**Captures do not fill.**
THRESHOLD mode needs the input to exceed the threshold. Lower **THRESHOLD**, raise input level, or switch to MANUAL/MIDI. **FREEZE** prevents automatic captures.

**Captures are too short / long.**
**LENGTH** is the capture window. It is also the amount of material a slot loops. Longer captures give more grain variation but use more memory.

**Feedback runs away.**
Turn down **MATRIX FEEDBACK** or **FX FEEDBACK**. The limiter protects the output, but musical stability is set by the feedback amount and damping.

**Sidechain capture is silent.**
Enable the sidechain bus in the host and set capture source to SIDECHAIN. Some hosts require the sidechain to be explicitly routed.

**Editor is too large.**
DUPLIK8 has a minimum size of 1200 × 820 to keep every panel readable. Resize up to 2200 × 1440.

---

## 15. Architecture notes

The DSP core is intentionally split from the plugin wrapper:

- `PitchTracker` — YIN difference function with cumulative mean normalisation and parabolic refinement.
- `SpectralAnalyzer` — 2048-point Hann STFT for the display.
- `ReconstructEngine` — per-channel FFT amplitude extraction feeding a 64-partial additive oscillator bank.
- `CaptureManager8` — eight lock-free-requested capture engines with peak/transient maps.
- `SustainEngine` — granular scheduler + Goertzel harmonic profile + live input grain cloud.
- `MutationMatrix` — source/destination audio routing, sample player, feedback delay.
- `ModulationEngine` — block-rate LFOs, jitter, sequencers, follower, macros and routes.
- `EffectsRack` — filter, drive, feedback, reverb, width, dynamics and limiter.

All time-critical parameter reads use cached atomic APVTS values. UI communication uses atomics and short spin-locked snapshots; capture buffers are never touched by the message thread.

---

*ACNA AUDIO · DUPLIK8 · Reconstruct the signal. Sustain the fragments. Mutate the spectrum.*
