> **100% AI-generated MPC port and design — tested by the maintainer on a real MPC Live III.**
>
> The MPC integration, interface, artwork tooling, optimizations and documentation were developed with Codex. JC303, Open303, Aciduino, GuitarML models and bundled libraries are existing upstream work by their respective authors; this statement does not claim authorship of them.

# JC303 MPC

An Acid / 303-style instrument for **Gen2 MPCs (aarch64), MPC OS 3.10.1+**, based on [midilab/jc303 v0.14.0](https://github.com/midilab/jc303). Hardware testing has been performed on **MPC Live III only**.

**[Download JC303 MPC 1.1.2](https://github.com/303inmyheart/OpenMPC-JC303/releases/tag/jc303-mpc-v1.1.2)** — import the intact `JC303-MPC-1.1.2-mpc-aarch64.zip` into OpenMPC Installer.

The project and installed instrument are **JC303 MPC**; the OpenMPC catalog name is **JC303**. The repository URL and plugin UID stay fixed. Version 1.0.0 changes the manufacturer and installed folder; read the tutorial below before updating.

## New in 1.1.2

Fix slow Q-Link direction changes in the Drive model selector: small reverse
turns select the previous model immediately instead of sticking and then jumping.
Touch selection, absolute sweeps and exact automation remain supported.

## New in 1.1.1

- Matching **STORE → slot / RECALL → slot** touch controls; only the active mode lights up.
- **LEARN SLOT → slot → MIDI button** recalls a specific pattern by note or CC.
  The selected learning target is marked in amber until learning or cancellation.
- One Recall Slot Q-Link, retained Knob/Next/Previous Learn and an automatable
  Recall Slot parameter. Sound settings stay unchanged when recalling patterns.

[Pattern-bank tutorial, MIDI/song use and backup instructions](PATTERN-BANK.md).
Existing banks load unchanged. **Individual slot assignments use bank format 3,
which older releases cannot read.** Back up `pattern-bank.txt` before downgrading;
the tutorial explains how CLEAR MIDI returns it to format 2 without erasing patterns.

![JC303 MPC 1.1.1 PATTERNS on MPC Live III](docs/screenshots/patterns-1.1.1.png)

Actual Live III capture; cropped to the plugin area to omit the host's track/preset header.

## New in 1.1.0

- A separate [16-slot pattern bank](PATTERN-BANK.md), with touch and Q-Link recall,
  an independent save target, and MIDI Learn for a slot knob plus Next/Previous
  buttons. Patterns survive sound/project changes without changing the sound.
- Illuminated Learn buttons and reliably resetting one-shot actions.
- A dismissible SYNTH-only info banner; the choice is remembered across presets,
  projects and restarts. The tutorial remains available in SETUP.
- Exact DSP caches and neural Drive optimizations, retaining quality and models.

**Updating from 1.0.0 keeps the same plugin identity and preset format.** If you
are updating from an older release, the manufacturer changed from **midilab** to
**303inmyheart** in 1.0.0. Older personal presets may need a compatible copy;
the installer does not convert them automatically. Keep originals and read the
tutorial below. [Changelog](CHANGELOG.md).

## Preset tutorial — read before updating

**[Step-by-step tutorial: load your older presets](PRESET-MIGRATION.md)**

Start with the easy MPC-only route if your sound still plays in an old project:
save it as a new preset under a new name. The tutorial also explains how to
convert a copy of an old `.xpl` on a computer, while keeping the original and
sound data unchanged. **PRESET INFO** in the plugin opens the English guide.
The tutorial and [changelog](CHANGELOG.md) are included in the installer ZIP.

The banner appears only on SYNTH and can be dismissed. SETUP keeps
**PRESET HELP / TUTORIAL** and **INFO BANNER**. Its default is On; changes are
remembered on the device across presets, projects and restarts.

## Convert older presets

**[Python converter and step-by-step instructions](docs/PRESET-CONVERTER.md)** —
works for both JC303 MPC and Geonkick MPC. It previews changes and creates new
copies; originals and encoded sound data stay unchanged. Run it on your computer,
then copy the results to the MPC. The plugin installer does not run it for you.

## Features

- **v0.14 synthesis:** eight filter models; TB-303, Alpha Juno and Phaseshaper oscillators; Circuit square, sub oscillator and filter shaping. The legacy engine remains available for older projects.
- **64-step sequencer:** four 16-step piano-roll pages with touch note/octave entry, selected-step frame and moving playhead. Gate, slide, accent, vibrato, tie, mute, hammer and reverse lanes.
- **Pattern editing:** shuffle, fractional gates, Full/Dotted/Triplet step scaling, reverse playback, pitch polymeter, rotation, clipboard and undo/redo. Generate honors an adjustable length of 1–64 steps.
- **Key/scale guide:** all 12 roots and 19 scales plus Off. Highlights note rows without changing the pattern or restricting note input.
- **Three start modes:** Host Transport, Note Gate/Hold and latched Note Trigger. Note modes follow MPC tempo without transposing the stored pattern; the hardware Stop path clears latched playback. A separate touch/automatable STOP is available.
- **Four-slot modulation matrix:** fixed LFO and bipolar-envelope slots plus two selectable-source slots; eight source choices and fourteen destinations. LFO start phase, key sync and contour; Accent Sweep and global Reverse Gate.
- **Independent MODS bypasses:** global master plus Circuit, Oscillator, Filter and four matrix/LFO-slot switches. New instances and **Init start with all eight switches Off**; saved settings and existing factory sounds retain their routing. Enable **MODS MASTER in SETUP**, then enable the desired page or slot.
- **37 embedded neural drive models:** level, dry/wet, Pre/Post-VCA routing and eight-stage Disperse. Pre-VCA uses the modern engine; the legacy engine explicitly falls back to Post.
- **Native MPC interface:** six main menu keys, Acid artwork, custom knobs, native preset browser with thirty programs and dry Init, and a Sounds-browser tile. Q-Links follow visible knobs; Drive Model is the sole selector exception. Switches and other selectors use touch. Existing MIDI CC mappings are preserved.
- **CPU optimizations:** coalesced requests and sequencer feedback, exact oscillator/filter caches, avoided inactive-filter work and bounded neural Drive spans. No reduction in synthesis quality, oversampling or neural-model size.

## Real MPC screenshots

Captured by the maintainer on MPC Live III. These show edited test sounds, not necessarily Init defaults. SETUP is from 0.7.4; the other captures show the same 0.7 interface before the final MODS-Off defaults and printed SETUP reminder were added. No interface has been painted into the hardware captures.

![JC303 MPC SYNTH on Live III](docs/screenshots/synth.png)

![64-step piano roll, page 1 of four](docs/screenshots/sequence.png)

| Oscillator models | Eight filter models |
|---|---|
| ![OSC on Live III](docs/screenshots/engine.png) | ![FILTER on Live III](docs/screenshots/filter.png) |

| Drive and routing | Modulation matrix |
|---|---|
| ![DRIVE on Live III](docs/screenshots/drive.png) | ![MATRIX3 on Live III](docs/screenshots/matrix3.png) |

[Full hardware screenshot gallery, including SETUP and all sequencer pages](docs/GALLERY.md).

## Install or update

1. Save your project and keep a backup of projects/presets before upgrading.
2. Download the intact [1.1.2 release ZIP](https://github.com/303inmyheart/OpenMPC-JC303/releases/tag/jc303-mpc-v1.1.2) and import it into [OpenMPC Installer](https://github.com/open-mpc/mpc-vst-plugins). Install it as an update of JC303. A separate plugin entry or uninstall is unnecessary.
3. Restart the MPC application so it loads the new library. With **Preferences → Enhancements → External Plugin Support** enabled, select **JC303 MPC**.

The installer replaces the plugin's files at the existing identity. Older project states are migrated, including their enabled MODS settings. **Older plugin versions cannot read the new JC10 project state**: keep an original project copy if you need to return to 0.2.3. The ZIP includes scripts, manifests, checksums, native skin, Sounds artwork, Init and license notices. No ROMs, model downloads or runtime network connection are required.

## Validation and performance

Final **1.1.2** ARM64 library, measured on Live III / MPC OS 3.10.1,
44.1 kHz / 128-frame blocks, one Cortex-A76 core:

| Benchmark | p99 block budget | Maximum | Verdict |
|---|---:|---:|---|
| Standard OpenMPC | 27.9% | 38.8% | **WARN** |
| Full-parameter stress | 26.5% | 38.0% | **WARN** |

These are one audio thread's block-budget percentages, not the MPC project CPU
meter. Leave headroom in your project; multi-instance capacity is unverified.
The installer records the standard run.
[Exact-binary reports, comparison and limits](benchmarks/1.1.2/README.md).

Native ASan/UBSan, actual ARM64/QEMU, state/migration/MIDI, skin and safe updater/
converter checks pass; see [validation](docs/TESTING.md). The selector regression
covers slow reversals, changing speeds, absolute sweeps and host feedback echoes.
Synthesis quality, model weights, processing rate and parameter IDs are retained.
A complete MPC Arranger recording workflow is not separately validated.
[Hardware evidence and its limits](tested.json).

## Build, roadmap and license

[Build instructions](BUILDING.md), [roadmap and deferred work](ROADMAP.md), [drive models and credits](docs/DRIVE-MODELS.md).

This v0.14-based release combines **GPL-3.0-only AND AGPL-3.0-or-later**, with file-specific MIT/BSD and other notices retained. See [LICENSE](LICENSE), [licences](docs/LICENSES.md), [AGPL text](src/dsp/v014/open303/LICENSE-AGPL-3.0) and [source provenance](src/VENDORED.md). Matching adapted source and build scripts are published at the release tag. Original authors retain their respective copyrights. The older 0.2.3 release remains GPL-3.0-only.
