# JC303 MPC and MPC porting roadmap

Status: 2026-12-20. Target: Gen2 MPCs (aarch64), MPC OS 3.10.1+.
Hardware testing has been performed on MPC Live III only.

## Release 1.1.2 — issue #3

- Correct relative Q-Link direction changes in the 37-model Drive list.
- Native ASan/UBSan and actual ARM64/QEMU suites pass: repeated slow reversals,
  speed changes, endpoints, exact touch/automation, absolute sweeps and host echoes.
- Test build installed on Live III; maintainer hardware acceptance is pending.
- Final Live III benchmark: standard WARN 27.9% / 38.8%;
  full stress WARN 26.5% / 38.0%. See benchmarks/1.1.2.
- Installed on Live III; a separate manual selector retest was not reported.
- Resume LSP Spectrum Analyzer after this fix is accepted.

## Release 1.1.1 — issue #2 follow-up

- Implemented matching STORE → slot / RECALL → slot, individual MIDI slot Learn,
  exclusive mode illumination and an amber learning-target marker.
- All 663 previous descriptors, sound format, UID, optimizations and existing
  pattern banks retained. Direct mappings use bank format 3; CLEAR MIDI restores2.
- Native/ARM, skin, installer and converter checks pass. Maintainer accepted
  the installed build on Live III. StandardWARN 28.6% / 42.2%;
  stress WARN 25.0% / 39.0%. See benchmarks/1.1.1.
- A full MPC Arranger recording workflow remains a focused follow-up test.
- Next port: LSP Spectrum Analyzer, then the separate Geonkick analyzer/banner/
  optimization milestone, then Fire. Original Geonkick waveform stays retained.

## Release 1.1.0

- Includes the accepted 1.0.7 development candidate: persistent 16-slot pattern
  bank, Knob/Next/Previous MIDI Learn, resetting action buttons and dismissible
  SYNTH-only banner with device-wide preference.
- Retains all optimization rounds without reducing synthesis quality or models.
- Exact final Live III benchmark: standard WARN 27.0% p99 / 32.9% max;
  full stress WARN 25.3% / 46.3%. Reports: benchmarks/1.1.0/README.md.
- New release-tools pin, safe updater data preservation, preset converter and
  both pattern-bank/preset-migration tutorials are included.
- Future JC303 optimization: controlled same-preset CPU comparison and broader
  multi-instance/long-session tests. Remaining feature items are listed below.
- Next port: LSP Spectrum Analyzer, then the Geonkick follow-up, then Fire.
  The full queue is retained at the end of this roadmap.

## Development history incorporated in 1.1.0

- 1.0.5: SYNTH-only, dismissible PRESET INFO banner; default On, device-wide
  preference independent of sound presets/projects. SETUP retains help and a
  banner switch. Native sanitizers, ARM64/QEMU, skin and installer preservation
  checks passed; installed on Live III with backup and 552 payload hashes
  verified. Maintainer confirmed the banner behavior works.
- 1.0.6 implemented: sixteen shared/persistent user pattern slots, separate
  recall/store targets, touch cells and two Q-Links, explicit Store/Reload.
- Optional MIDI Learn captures controller plus channel; no predefined CC.
  Clear MIDI removes it. Repeated same-slot values preserve edits; learning
  excludes sustain/panic/NRPN and does not also recall on the learning message.
- Local validation passed: full64 payload, sound isolation, persistence,
  Gate/Trigger continuity, learned-CC priority/sample timing and idle rotary
  stability; native sanitizers, actual ARM64/QEMU, skin and zero-warning ZIP.
  Standard installer retains bank/banner preferences byte-for-byte.
  Installed on Live III with backup, 611 file hashes and 30 presets verified.
- Maintainer confirmed 1.0.6 works; reference preset is running again.
- 1.0.7 built: ARM64 recurrent row-loop scheduling, preserving arithmetic
  order and all model/quality settings; old/new 37-model regression added.
- Also in 1.0.7: three illuminated Learn buttons, independent Knob/Next/Prev
  assignments (CC or note buttons), and reliable one-shot action release.
  Read old pattern banks; explicit changes upgrade them to the new format.
- 1.0.7 offline validation passed: native sanitizers, complete ARM64/QEMU,
  3,670,016 bit-identical old/new samples per architecture, zero-warning ZIP
  and V1/V2 bank/banner preservation. Desktop ZIP only; not installed.
- The maintainer subsequently accepted the candidate. The final 1.1.0 benchmark
  and release status above supersede these development-only delivery notes.

## Optimization development history (1.0.1–1.0.4)

The JC303 release milestone is complete; Fire resumes after LSP Spectrum Analyzer and the Geonkick follow-up.

- Implemented locally: exact pitch/cutoff log caches, Supersaw detune cache,
  frequency-keyed pulse-envelope interpolation and fixed table-log denominators.
- Offline validation passed: 46 old/new scenarios and 1,703,936 bit-identical
  samples per architecture (native and ARM64/QEMU), native sanitizers, full
  ARM64 VST suite, 30 native preset exports, skin and zero-warning catalog checks.
- Installed on Live III with backup, 548 verified files and application restart;
  unrelated registry settings preserved. The maintainer reports it works.
- Exhaustive preset/project recall coverage remains open.
- 1.0.2 built and installed: skip inactive legacy filter coefficient work;
  cache modern Diode rate/feedback network constants. Native sanitizers, full
  ARM64/QEMU, 30 native preset exports, skin and installer checks passed.
  49 old/new scenarios / 1,802,240 samples per architecture are bit-identical
  to 1.0.1. Backed up previous version; 548 files verified after install.
  Hardware listening/recall acceptance for 1.0.2 is pending.
- 1.0.3 built and installed: cache Diode interpolation/compensation constants
  by their true inputs. Original HiFi solver retained. Full native sanitizers,
  ARM64/QEMU, 30 presets, skin and zero-warning installer checks passed.
  Per architecture: 49 cases / 1,802,240 samples plus 524,288 private-reference
  samples at synthetic 120 BPM are bit-identical to 1.0.2.
  Hardware hearing/recall acceptance and measured CPU benefit remain pending.
- 1.0.4 built and installed: bounded steady Post-VCA neural spans, scalar
  fallback for transitions/Disperse/Pre-VCA/short renders and no added latency.
  Native sanitizers/full ARM64/QEMU/37-model exact scalar-block tests passed.
  Old/new native and ARM64 each cover 2,588,672 bit-identical samples, including
  private modern/legacy wet-state transition traces. Installer: zero warnings.
  Maintainer confirmed 1.0.4 works; actual CPU benefit remains unmeasured.
- Read-only live-project diagnosis: low-rate instruction-pointer samples point
  mainly to the neural Drive among directly attributed JC303 samples. This is
  no old/new performance comparison.
- Pending: 1.0.2 hardware listening/recall acceptance; actual CPU benefit
  has not yet been measured. A new formal/store benchmark is for the final release only.
- Future optimization reference: the maintainer's saved private performance
  preset, modern Diode HiFi / active four-slot modulation / internal sequence /
  neural Drive. Keep the matching MPC test project for tempo and note input.
  This is separate from the official release/store benchmark.
- Next investigation: whether to extend span processing to Disperse and
  Pre-VCA, with the same exact-state requirements. Guarded idle handling and
  zero-input neural optimization remain later work; Mix-zero history must be
  preserved. Controlled old/new CPU measurement is for the final release.
  Both require state/tail/retrigger continuity; no automatic silence gate or
  reduced-quality processing is included in this candidate.

## Release 1.0.0

- All 18 original v0.14 factory sounds added; 30 native MPC programs and XPLs.
- Manufacturer 303inmyheart; standard installer retires the matching old folder.
  User XPL headers are not converted automatically: see PRESET-MIGRATION.md.
- English PRESET INFO opens the plain-language guide on every page. Tutorial
  and changelog are included in the release ZIP, alongside the plugin.
- One historical preset copy was confirmed to load. The maintainer also
  reported plugin loading in the old-0.7.4-project test. Full saved-setting,
  all-project and all-menu acceptance is not implied by these reports.
- Final exact-binary Live III benchmark: standard WARN 34.4% p99 / 37.5% max;
  extra full stress WARN 33.9% / 38.2%. See benchmarks/1.0.0/README.md.
- Local native/ARM64, skin, preset and installer checks pass; current catalog
  validation has zero warnings. Tutorial and measured installer accompany the release.

## Release 0.7.4

[JC303 MPC 0.7.4](https://github.com/303inmyheart/OpenMPC-JC303/releases/tag/jc303-mpc-v0.7.4)
brings the implemented v0.14 synthesis, sequencer and modulation work into one
public release. Earlier 0.3–0.7 candidates are development history, not separate
required upgrade steps.

- Eight filter models, three oscillator families, Circuit square, sub oscillator
  and extended shaping; legacy synthesis retained for older projects.
- 64 steps on four pages; touch piano roll and articulation; playhead; clipboard,
  undo/redo, rotation, pitch polymeter and generation length 1–64.
- Twelve roots and nineteen scales plus Off as a visual guide.
- Host Transport, Note Gate/Hold and latched Note Trigger; hardware Stop support.
- Four-slot matrix, independent global/page/slot bypasses, extended LFO,
  Accent Sweep and global Reverse Gate.
- Pre/Post-VCA neural Drive and Disperse; six menu groups, knob-focused Q-Links
  with the Drive Model exception, native frames and popup focus.
- New instances and Init: all eight MODS switches Off; Circuit page points to
  MODS MASTER in SETUP. Saved and historical preset/project routing preserved.
- Native/ARM64/UI/installer checks; actual exact-binary Live III benchmarks:
  standard WARN, p99 34.6% / max 38.3% and additional full stress WARN, p99 33.5% / max 43.0%.
  See [measurements](benchmarks/0.7.4/README.md). Multiple-instance and extended
  user sessions remain ongoing validation, not claimed completed here.
- Real Live III captures in the [gallery](docs/GALLERY.md); current SETUP confirms
  Off defaults, older captures document the shared 0.7 interface.

## Preset migration follow-up

- Keep the confirmed header-copy path and manual tutorial documented. Verify
  native Save-as from an old project as the simpler route for nontechnical users.
- A guided opt-in file converter remains future work. Never overwrite original
  user presets or change their encoded sound data automatically.
- Extend testing across older projects/presets and collect exact error reports.

## Deferred JC303 work

1. Original factory bank is implemented for 1.0.0; user JSON bank import/export
   and management remain deferred. Exhaustive listening to all 18 factory sounds
   and extended project tests remain validation work.
2. Optional sequencer extras: pitch-only/rhythm-only randomization, internal/MIDI
   clock and sequencer MIDI output. External host MIDI capability needs review.
3. Further performance work and extended real-project/multiple-instance testing.
   A changed release binary needs a fresh matching benchmark.

## Deferred issue: Sounds → Instruments thumbnail navigation

- Reported on MPC Live III / MPC OS 3.10.1: after loading a sound, tapping
  the already selected plugin thumbnail does not reopen its preset/kit list.
- The maintainer confirms the same behavior in **Geonkick MPC and JC303 MPC**;
  **Hype works** in the comparison test. The shared cause remains unconfirmed.
- Workaround confirmed for Geonkick: use the arrows beside the current preset
  at the bottom of Sounds, or the native MPC preset selector inside the plugin.
- Deferred at the maintainer's request: the same failure was also confirmed
  with other external plugins, while Hype works. No port-specific fix is claimed.
- This concerns Sounds-browser navigation, not opening the plugin editor.
  It is separate from missing artwork in the OpenMPC Plugin Manager.

## Plugin Manager artwork

- JC303 has no image in the OpenMPC Plugin Manager (VST), reported by the
  maintainer. Investigate the manager/catalog image binding and cache. This is
  separate from the Sounds-browser navigation issue above; do not mark it fixed yet.

## Packaging policy

- Implemented in 1.0.0: explicit format:vst2, current reviewed installer and
  uninstaller templates, release helpers pinned132b0db05c3903f1aeb37a5021a0b556811eb55a.
- Recheck the current contribution rules and validator before future releases.
- Published 0.7.4 assets/tag remain immutable; every new binary needs its own
  matching tests and final benchmark. Future notes must lead with breaking
  preset/project changes, so Plugin Manager's shortened What's new retains them.

## Deliberately out of scope

- Microtuning / AnaMark .tun file import.
- Additional external MIDI/macro controls, pitch-wheel/mod-wheel integration and
  the desktop assignable-mod-knob workflow.

Existing MIDI notes, pad playing, sustain/step recording and native MPC Q-Links
remain. The explicit pattern-bank Knob/Next/Prev MIDI Learn is included; the
exclusion above concerns additional synthesis/macros. Key/scale snapping is a
future decision; current scales are a visual guide.

## Other ports

Geonkick MPC1.0.1 is published. Curve points remain touch-only, without Q-Links.

1. **LSP Spectrum Analyzer MPC** — next new port after the current JC303 work;
   licence, dependency, ARM64 performance and MPC UI feasibility review first.
   Upstream: https://github.com/lsp-plugins/lsp-plugins-spectrum-analyzer
2. **Geonkick MPC follow-up** — immediately after LSP: analyzer using the existing Fire/LSP work, an optional dismissible
   banner like JC303 and additional CPU/UI optimization. Retain all peaks,
   layer binding, touch-only point editing and background/audio architecture.
3. **Fire MPC** — resume after Geonkick. Modulation 0.0.23 is installed but awaits
   hardware acceptance; slots and parallel routing were already implemented.
   Upstream: https://github.com/jerryuhoo/Fire
4. **F-Sidechain MPC** — source/licence and MPC feasibility review first.
   Upstream: https://github.com/fazilirak/Music/releases
5. **Wolf Shaper MPC** — feasibility review pending.
   Upstream: https://github.com/wolf-plugins/wolf-shaper
6. **Jellybone MPC** — source/licence and MPC feasibility review first.
   Upstream: https://github.com/fazilirak/Music/releases
7. **F-Saturator MPC** — source/licence and MPC feasibility review first.
   Upstream: https://github.com/fazilirak/Music/releases
8. **BYOD** — navigation/usability review: adding, connecting and editing blocks
   must be practical on MPC touch/Q-Links.
   Upstream: https://github.com/Chowdhury-DSP/BYOD

## Delivery and licensing

- Product/installed name: JC303 MPC; catalog display name: JC303. Repository URL
  and plugin identity stay unchanged.
- Development installers stay under build/releases; no Desktop copies by default.
- Builds must remain OpenMPC Installer compatible, with scripts, manifests and
  checksums. Native and ARM64 tests precede packaging.
- Development installation and hardware acceptance are separate from a public release.
- The v0.14 port combines GPLv3 and file-specific AGPLv3 parts; existing MIT/BSD
  notices remain. See docs/LICENSES.md and src/VENDORED.md in the matching source.

2026-12-13: Geonkick waveform trial rolled back completely at the maintainer’s
request. Original1.0.1 renderer retained; no further waveform rewrite planned.
LSP is next, then the separate Geonkick analyzer/banner/optimization milestone,
followed by Fire.
