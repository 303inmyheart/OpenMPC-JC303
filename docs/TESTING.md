# JC303 MPC 1.1.2 release validation

- Issue #3 was reproduced through the existing native VST2 library: after
  forward ticks, slow reverse ticks could keep returning the same Drive model.
  The added regression fails against the old wrapper before this fix.
- The correction recognizes rebased relative hardware ticks, including a change
  in speed before reversing, without changing parameter descriptors, UID,
  synthesis code, sound state, presets or pattern-bank formats.
- Dedicated tests cover both 1/128 and 1/100 normalized hardware quanta, mixed
  tick sizes, accelerated-to-slow reversals, all 37 models and endpoints,
  absolute sweeps, held positions, direct touch/automation and absent,
  immediate or delayed host echoes. Existing LFO sweep tests are retained.
- Full native ASan/UBSan and actual ARM64/QEMU suites pass, including the
  existing audio, state, sequencer and preset regressions. These are functional
  checks, not a hardware performance benchmark.
- Test build 1.1.2 was installed on Live III: 651 payload files and 30 native
  presets hash-verified; preferences/pattern bank preserved, unrelated settings
  unchanged. The MPC application restarted successfully.
- Final exact-binary Live III benchmark: standard WARN 27.9% / 38.8%;
  full stress WARN 26.5% / 38.0%. See benchmarks/1.1.2. The maintainer requested
  release after installation; a separate manual selector retest was not reported.
  Multi-instance capacity and long sessions remain unverified.

# JC303 MPC 1.1.1 release validation

- Native ASan/UBSan and full actual ARM64/QEMU suites pass. Tests run with fresh
  module directories so persisted fixture banks cannot leak between runs.
- All 663 published 1.1.0 parameter descriptors are unchanged. Append 17 UI-only
  inputs and one readonly learning-target indicator. Recall Slot remains
  automatable; Store/Learn touch actions cannot be automated.
- New tests cover symmetric Store/Recall, Store disarming, individual note/CC
  slot assignments, cancellation, release/held-note filtering, CC isolation,
  empty slots, shared assignment movement, V1/V2/V3 persistence and sample-offset
  recall against a second actual VST. The learning marker selects/moves/clears
  on learning, cancellation, project restore and CLEAR MIDI.
- Existing sound/state/sequencer/modulation and all 37 Drive-model regressions pass.
  Native skin checks cover exclusive mode lights, learning overlays below touch
  hits, and the single Recall knob's Q-Link frame.
- Standard installer clean/repeated tests retain V1/V2/V3 banks and OFF banner
  preferences byte-for-byte; converter safety checks pass. Catalog:0 warnings.
- The maintainer accepted the installed 1.1.1 build on Live III and supplied a
  current PATTERNS view through the authorized read-only screen capture. The
  publication crop excludes the host header. No other devices are claimed.
- Exact final stripped binary `2c907df1cfdd5731fa2b3284bf08e218e66dce6ac4eaafa9d2a6c144347f9903`: standard WARN 28.6% p99 /
  42.2% maximum; full stress WARN 25.0% / 39.0%.
  [Reports and limits](../benchmarks/1.1.1/README.md). Historical results stay intact.
- A complete MPC Arranger automation-recording workflow, multi-instance headroom
  and extended-session acceptance are not separately validated. Host automation
  flags and actual MIDI sample offsets are tested through the real VST wrapper.

# JC303 MPC 1.1.0 release validation

- Exact final stripped library SHA-256:
  `dc04f11398d7a4f65b0c5955286d67a9e1fe857a01d6891f3e9ae7557019e2ee`.
- Final Live III / MPC OS 3.10.1 hardware benchmark: standard WARN 27.0% p99 /
  32.9% max; full stress WARN 25.3% / 46.3%. Full reports and the retained
  preliminary unstripped run: [benchmarks/1.1.0](../benchmarks/1.1.0/README.md).
- Final production build, native ASan/UBSan/leak suite and complete ARM64/QEMU
  framework/voice/state/MIDI/sequencer/modulation/37-model behaviour suites pass.
- Version-only comparison against accepted 1.0.7: 49 scenarios and 1,802,240
  samples per architecture are bit-identical. The earlier optimization chain
  and 1.0.7's 37-model/reference regressions remain documented below.
- All 618 published parameter IDs remain unchanged; 45 are appended. UID,
  manufacturer and JC10 sound chunks are unchanged from 1.0.0.
- Native skin geometry/LED/action regressions and 11 converter safety tests pass.
- Standard installer clean install and repeated updates preserve both V1/V2
  pattern banks and the disabled banner preference byte-for-byte; unrelated
  settings remain intact. Catalog check: zero warnings using the reviewed
  current tooling pin in release.json. Package contents match the measured
  stripped binary and bundle the current guides and converter.
- Maintainer reported the 1.0.7 development candidate working. 1.1.0 changes
  version metadata and packaging, retaining its synthesis/UI source. Exact
  1.1.0 hardware evidence is the temporary-copy benchmark; a separate installed
  1.1.0 GUI/project smoke test and multi-instance/long-session coverage are not
  claimed. No device plugin files, settings or services changed for the bench.

The development snapshots below retain their original evidence and limitations.
The 1.1.0 section above supersedes their then-pending release measurements.

# Unreleased JC303 MPC 1.0.4 optimization candidate

2026-12-03: native ASan/UBSan, full actual ARM64 VST tests under QEMU, skin,
30 native XPL exports and 11 converter safety tests passed. Installer checks
passed with zero catalog warnings. No formal/store benchmark was run.

Actual old/new VST comparisons against 1.0.3 passed on native and ARM64/QEMU:

- 49 general scenarios: 1,802,240 bit-identical samples per architecture.
- Private reference state, synthetic 120 BPM: 524,288 bit-identical samples.
- Modern and legacy wet-state edit traces: 131,072 samples each, covering
  level/mix ramps, Pre/Post-VCA switching, Disperse, Overdrive modulation,
  bypass, panic, Stop/Play and MIDI events at sample offsets 7 and 11.
- Total: 2,588,672 old/new samples per architecture.

Direct scalar/block comparisons additionally cover all 37 neural models,
including conditioned models, varied levels and span sizes 1/7/16/31/64/127/
128/129/257, scalar continuation, zero/wet mix, modulation, ramps, Disperse
reactivation and pending-model exclusion. Eligibility assertions confirm the
block path actually runs. ARM uses the prior scalar DC kernel's explicit FMA
rounding order. The final ARM binary is byte-identical to the one used for
passing state traces.

The private preset and derived state are excluded from public artifacts.
These checks establish audio equality for their fixtures, not a measured CPU
benefit or exhaustive project compatibility. Model weights/size/precision and
per-sample recurrent inference are retained, with no cross-block output queue.

Installed on Live III with backup, 548 verified plugin files / 30 presets and
an MPC application restart. Vendor, UID and unrelated registry settings remain
unchanged. Hearing acceptance is pending. The owner keeps the physical volume
wheel down and will be asked explicitly to hear the reference project.
Earlier 1.0.3 was reported working. Published 1.0.0 evidence below remains tied
to that old binary.

# JC303 MPC 1.0.0 validation

Target: Gen2 MPC / aarch64, MPC OS 3.10.1+. Real hardware evidence is from
MPC Live III only. QEMU checks are not hardware benchmarks.

## Automated checks

- Native ASan/UBSan and actual ARM64 shared-object tests under QEMU passed.
- Synthesis/reference audio, legacy state migration, MIDI/transport, 64-step
  editing, scales, modulation matrix, independent bypasses, Drive and Disperse.
- 18 original factory programs: rendering, names, mapping fixtures, unchanged
  historical preset automation, sequence/tuning preservation, edited recall
  and host feedback. All 30 native XPL exports verify complete state roundtrips.
- Skin geometry/bindings and unchanged Q-Link maps after adding PRESET INFO.
- Current catalog check: zero warnings. Isolated installer checks cover old
  vendor retirement, repeated installs, unrelated registry preservation,
  foreign-id protection, native preset paths and uninstall.
- ZIP checksums and privacy audit passed; tutorial/changelog bundled.

See [build instructions](../BUILDING.md) and the [automated tests](../tests/).

## Hardware scope

The maintainer confirmed loading a compatible copy of a historical JC3 preset,
with original file and encoded sound data retained. Loading JC303 in the
prepared 0.7.4-to-1.0.0 project test was also reported. Those checks do not
establish that every old project, setting, factory sound or UI interaction has
been exhaustively tested. Native Save-as from an old project remains a suggested
route to verify, rather than a claimed completed hardware test.

## Exact final binary benchmark

ARM64 SHA256: `ca9761e252390f79e21daff2765f39dcdc95adb520aeff2edc472b32b89e38c8`.
The maintainer confirmed an empty project; zero loaded VST2 mappings verified.

| Run | p99 | Maximum | Verdict |
|---|---:|---:|---|
| Standard OpenMPC | 34.4% | 37.5% | WARN |
| Additional full-parameter stress | 33.9% | 38.2% | WARN |

See [full methodology/raw reports](../benchmarks/1.0.0/README.md). These are
one audio thread's block-budget percentages, not the MPC project CPU meter.
WARN is not PASS and does not establish multi-instance capacity.

Older raw benchmark reports, including intermediate FAIL results, remain
unchanged under [benchmarks](../benchmarks/). Detailed development narratives
and superseded manual plans remain available in Git history rather than the
current documentation tree.

## Unreleased 1.0.5 banner preference

- Default On; persistence after all instances close; shared setting between
  tracks; rapid-toggle last-value flush; corrupt-file fallback; symlink refusal.
- Actual VST preset/program/project-chunk restoration must retain the setting;
  the UI flag is absent from sound chunks and is not automatable.
- Skin: SYNTH-only conditional banner/X, permanent SETUP help and toggle,
  no Q-Link mapping changes; help row avoids existing switch/footer captions.
- Native ASan/UBSan and actual ARM64/QEMU suites passed, including the new
  preference and VST state checks. Standard installer first-install/default
  and repeated-update OFF-file preservation passed; catalog: zero warnings.
- All 618 existing parameter definitions are unchanged; UI inputs append at
  618/619. No formal CPU benchmark was run.
- MPC touch/project/restart acceptance remains pending.

## Unreleased 1.0.6 pattern bank

- Sixteen independent slots, all 64 notes and articulation flags, timing and
  key/scale roundtrip; shared library, last-write flush and learned-map removal.
- Empty recall leaves the pattern intact; corrupt/truncated/symlink files
  cannot partially load or overwrite user data.
- Actual VST: Store leaves the sound chunk intact, recall leaves sound controls
  intact, learned CC20 overrides the generic synth binding only on its channel,
  learning does not also recall, repeated values preserve edits, MIDI sample
  offsets, cancel/clear and sound/project restoration.
- Held Gate and latched Trigger continuity across independent pattern recall.
- Skin: all sixteen touch targets match their images; only the two rotary
  controls use Q-Links, with matching frames and no hardware focus on slot taps.
- Five ordered patches reproduce the exact five used wrapper/generator files
  from the pinned upstream base; no undocumented local runtime source needed.
- Full native ASan/UBSan suite passed. Extra actual-native-VST sweeps force
  idle feedback between length/slot rotary events and verify monotonic results
  plus the legacy/modern length alias.
- Full actual ARM64/QEMU suite passed. Packaging: zero catalog warnings;
  archive excludes user bank/preferences and includes PATTERN-BANK.md.
- Standard installer clean install and repeated-update checks preserve both
  user files byte-for-byte and leave unrelated settings intact.
- Hardware acceptance remains pending. No benchmark.

## Unreleased 1.0.7 additions

- Regression for the actual host button cache with no audio: first action,
  delayed/debounced second high on mouse-up, OFF feedback for both, then a new
  independent tap. Cover every visible one-shot type and representative grid
  cells; assert transpose acts once per physical tap and zero echoes are inert.
- Three persistent illuminated learn buttons, auto-off after learning, inactive
  OFF echoes cannot cancel another role. Independent knob/next/prev mappings,
  CC press/release, note press/hold/release, wrap/skip-empty, and controller notes
  cannot play the synth. Assignments persist and move when a control is reused.
- Version 1 pattern bank migration is read-only until an explicit modification;
  version 2 retains all patterns and three assignments.
- Final production build, native ASan/UBSan and full ARM64/QEMU behavioural
  suites passed on the final source. Skin and zero-warning catalog checks passed.
- Old/new comparisons against 1.0.6: 3,670,016 bit-identical samples on each
  architecture, covering 49 generic scenarios, all 37 neural models and the
  private reference plus parameter/transport/MIDI edits. The private fixture
  uses a synthetic 120 BPM host; this is not a hardware performance benchmark.
- Standard installer preserves both V1/V2 pattern banks and the disabled banner
  byte-for-byte; unrelated settings stay intact. Delivered as a Desktop ZIP
  only at the maintainer's request. Hardware hearing/UX and CPU savings remain
  unverified for this candidate.
