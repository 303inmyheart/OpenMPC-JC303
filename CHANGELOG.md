# Changelog

## 1.1.2 — 2026-12-20

- Fix slow Q-Link direction changes sticking in the 37-model Drive selector
  (issue #3). Recognize rebased relative hardware ticks while preserving
  absolute sweeps, direct touch selection and exact automation.
- Add native and ARM64 regression coverage for repeated reversals, endpoints,
  absolute sweeps and host feedback echoes.
- Final Live III benchmark: standard **WARN 27.9% p99 / 38.8% max**;
  full stress **WARN 26.5% / 38.0%**. Exact reports: benchmarks/1.1.2.
- Update OpenMPC installer templates and validator to the reviewed 2026-12-20
  tooling. Retain the preset migration tutorial and Python converter.

## 1.1.1 — 2026-12-14

- Final Live III benchmark: standard **WARN 28.6% p99 / 42.2% max**;
  full stress **WARN 25.0% / 39.0%**. Exact reports: benchmarks/1.1.1.
- Maintainer accepted the installed build on Live III. Include the current
  pattern tutorial, preset migration tutorial and Python converter.

- Highlight the current per-slot MIDI learning target in amber, independently
  of the last loaded pattern; clear it after learning, cancellation or restore.
- Illuminate only the active Recall/Store/Learn Slot mode with explicit native
  indexed visibility; inactive modes use dark artwork.
- Consistent STORE → slot and RECALL → slot touch workflow; Store disarms after
  success. The recall knob remains the only bank Q-Link. Existing parameter
  identities and older direct recall/store controls remain compatible.
- LEARN SLOT assigns an independent MIDI note or CC button to each of 16 slots.
  Release/held-note filtering, CC debounce, duplicate-assignment movement and
  learned-message isolation also apply to these direct recalls.
- Recall Slot remains automatable for song control; touch Store/Learn actions
  cannot be automated. A full MPC Arranger recording workflow is not separately validated.
- Read existing version 1/2 banks unchanged. Direct-slot assignments use bank
  version 3; clearing all MIDI assignments writes version 2 again. Back up your
  bank before downgrading. Sound/project state format and synthesis are unchanged.

## 1.1.0 — 2026-12-11

- Final Live III benchmark: standard WARN 27.0% p99 / 32.9% maximum; full
  stress WARN 25.3% / 46.3%. See benchmarks/1.1.0 for exact hashes and limits.

- Add a persistent, device-wide 16-slot user pattern bank, independent from
  sounds: touch or Q-Link recall, separate storage target and explicit save.
- Learn an absolute MIDI knob plus independent Next/Previous CC or note buttons.
  Listening buttons illuminate and turn off after learning. Empty slots are
  skipped; notes assigned as controllers do not play the synth.
- Fix one-shot buttons staying pressed after mouse-up, even with playback stopped.
- Show PRESET INFO only on SYNTH; allow dismissal and remember the choice across
  projects, sounds and restarts. Keep the tutorial accessible from SETUP.
- Cache unchanged oscillator/filter calculations, avoid inactive legacy filter
  coefficient work and process eligible neural Drive spans with the original
  per-sample state. ARM64 recurrent loop scheduling retains arithmetic order.
  Keep synthesis quality, model weights, parameter IDs, UID and JC10 sound state.
- Preserve banner preferences and V1/V2 pattern banks through standard updates.
  Bundle the pattern-bank guide and safe Python preset converter/tutorial.
- Rebuild installer/uninstaller from the current reviewed OpenMPC tools, including
  external-drive discovery, free-space checks and failed-stage cleanup.
- Updating from 1.0.0 needs no new preset conversion. Older pre-1.0 personal
  presets can still require compatible copies: see PRESET-MIGRATION.md.

The 1.0.1–1.0.7 entries below describe local development candidates incorporated
in 1.1.0; those version numbers were not published as separate releases.

## 1.0.7 — Development optimization candidate

- Replace MIDI Learn switches with illuminated buttons; they remain lit while
  listening and turn off after learning or cancellation. Add independent Knob,
  Next and Previous learning. MIDI buttons can send CC pulses or Note On/Off;
  Next/Previous skip empty slots, wrap, and never play controller notes.
- Reset all one-shot interface actions even when a debounced second high
  arrives on mouse-up, including without audio. Subsequent taps work directly.
- Read existing version 1 pattern banks unchanged; save version 2 with three
  independent MIDI roles on explicit Store/Learn/Clear. Sound chunks stay JC10.

- On ARM64, unroll the neural recurrent matrix row loop in groups of four.
  Keep each accumulator's original row order and all weights, activations,
  interpolation, quality and per-sample recurrent state. No new latency.
- Generated ARM code reduces loop/address bookkeeping; measured CPU benefit
  remains open until the controlled final-release measurement.
- Extend exact old/new audio regression to all 37 neural models, including
  scalar/span rendering, Pre/Post-VCA, ramps, zero/wet mix, Disperse and MIDI.

## 1.0.6 — Development pattern-bank candidate

- Add SEQUENCE → PATTERNS with 16 shared, persistent user slots, independent
  from sound presets. Retain all 64 steps, articulation, timing and key/scale.
- Recall by touch or the RECALL SLOT Q-Link; use a separate STORE TO Q-Link
  and explicit STORE CURRENT action to save/overwrite a slot. Empty slots
  leave the current sequence intact. Recalling does not change the sound.
- Add MIDI LEARN and CLEAR MIDI; no predefined CC assignment. Learn the
  controller and its channel; capture it before legacy CC mappings and honor
  MIDI sample offsets. Repeated values in one slot preserve live edits.
- Retain sequencer enable/record state and held/latched Gate/Trigger operation.
- Keep redundant direct-input acknowledgements out of sequencer gesture
  notifications, so the idle UI worker cannot reverse integer/Q-Link sweeps.
- Save the bank/assignment off the audio thread in pattern-bank.txt; standard
  OpenMPC updates retain it. Existing sound chunks and parameter IDs stay fixed.
- Bundle PATTERN-BANK.md with the tutorial; preserve all prior optimizations.
- Include the accumulated local wrapper/generator fixes in a reproducible
  patch against the pinned toolchain; this records the already used runtime.

## 1.0.5 — Development UI candidate

- Show the prominent PRESET INFO banner only on SYNTH, with an X to hide it.
- Default the banner to On. Remember the choice device-wide across presets,
  projects and application/device restarts, separately from sound chunks.
- Keep PRESET HELP / TUTORIAL and the INFO BANNER switch in SETUP.
  SETUP also reports whether the preference was saved. No new Q-Link bindings.
- Preserve ui-preferences.txt through the standard OpenMPC update mechanism.
  Existing parameter indices, sound-state format and synthesis are unchanged.

## 1.0.4 — Development optimization candidate

- Process steady Post-VCA neural Drive over bounded current-block spans.
  Every network sample, DC-filter history and dry/wet mix is retained; no
  extra block of latency, model reduction or quality mode is introduced.
- Keep the scalar path for Pre-VCA, short renders, ramps, model/routing
  transitions, disabled Drive and enabled Disperse. Preserve Mix-zero history.
- Add exact scalar/block tests for all 37 models and variable span sizes, plus
  old/new state regressions with routing, panic, MIDI and control changes.
- CPU savings require a controlled final-release measurement.

## 1.0.3 — Development optimization candidate

- Modern Diode: initialize exact cutoff-table logarithms once; cache resonance
  mapping, feedback interpolation and drive compensation by their actual inputs.
- Keep filter quality, models, audio-rate modulation and state identities.
- Add optional private-state old/new audio regression with synchronized neural
  model preparation. Personal reference presets are not bundled or published.
- CPU savings require a controlled final-release measurement.

## 1.0.2 — Development optimization candidate

- Legacy engine: calculate cutoff coefficients only for the sounding filter.
  A filter switch refreshes its current coefficients before rendering.
- Modern Diode filter: cache the sample-rate/feedback network constants instead
  of repeating two exponentials and six tangents on each coefficient update.
  Preserve the network restoration used by the filter reset routine.
- Preserve audio-rate cutoff modulation and all model/quality settings.
- CPU savings have not been established by a controlled old/new measurement.

## 1.0.1 — Development optimization candidate

- Cache the exact pitch and cutoff logarithms when their input changes; keep
  sample-rate smoothing and modulation at audio rate.
- Cache the Supersaw detune curve, unchanged-frequency pulse-envelope
  interpolation, and constant interpolation-table logarithms.
- Keep oscillator/filter quality, neural models, parameter identities, state
  format and preset compatibility unchanged. No silence gate was added.
- Bundle the existing computer-side preset converter and its instructions in
  the installer; it creates compatible copies and never converts presets on the MPC.
- This candidate requires fresh hardware listening tests. The published 1.0.0
  CPU results apply only to that release's binary, not this rebuild.

## 1.0.0 — 2026-11-27

> **PRESET COMPATIBILITY NOTICE:** IMPORTANT: Manufacturer changed from midilab to 303inmyheart. Older personal MPC presets may be rejected as "not for this plugin". Keep originals and use migrated copies; updating the plugin does not convert your user presets.

Adds all 18 original JC303 v0.14 factory sounds: 30 native MPC programs in total. Existing parameter identities and the twelve-choice legacy preset automation range remain unchanged.

A visible **PRESET INFO** button in the black header opens English
instructions on every native page. The expanded plain-language guide explains
backups, resaving a sound from an older project without file editing, and the
separate file-conversion route for users who only have an old XPL. It is information, not an automatic converter.
It has no Q-Link assignment. Hardware interaction acceptance is pending.

The manufacturer change affects MPC preset metadata, not just the displayed
folder name. Keeping the plugin UID alone does not guarantee host acceptance.
User presets are not automatically converted by the standard installer.
Read [Preset migration](PRESET-MIGRATION.md) **before updating**.

A compatible copy of a historical JC3 preset was loaded successfully by the
maintainer on Live III. Its original and encoded sound data were unchanged.
This does not establish compatibility of every historical preset or project.

Final exact-binary benchmarks: standard WARN
34.4% p99 / 37.5% max; additional full stress WARN 33.9% / 38.2%.
