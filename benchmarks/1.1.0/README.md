# JC303 MPC 1.1.0 — final release binary, Live III

Both final runs measure the stripped ARM64 library distributed in the installer,
SHA-256 `dc04f11398d7a4f65b0c5955286d67a9e1fe857a01d6891f3e9ae7557019e2ee`. The maintainer confirmed a new empty project; zero VST2 plugin
mappings were verified before testing. MPC kept running. Only this invocation's
temporary `/tmp` folder was used and removed; no installed plugin, project,
setting or service was changed.

OpenMPC tools pinned to `dc6e50c45fc4fc8e61cc64316e6146d9344da958`. Official bench.c SHA-256
`6a839caaf0482f401c32838123adf1405b248f096d4d210179d7b47df693bca5` is unchanged from the 1.0.0 measurement.
The host wrapper only selects core 4 and nice 19; stages, timing, random sweeps
and thresholds are unchanged. Live III / MPC OS 3.10.1 (maintainer reported),
Cortex-A76 core 4, performance 2.4 GHz, 44.1 kHz, 128 frames, ten audio seconds
per stage. This is offline audio rendering on the real device; audio seconds
are not wall-clock seconds.

| Final run | Worst p99 | Worst block | Verdict |
|---|---:|---:|---|
| Standard four-parameter sweep | 27.0% | 32.9% | WARN |
| Additional full-parameter stress | 25.3% | 46.3% | WARN |

663 parameters in total; 289 one-shot controls are excluded from the sweeps and
fired separately, leaving 374 sweepable parameters. Trigger maxima are
1.5% and 2.4% of one block respectively.
Background threads reach 2.7% and 14.4% of one core;
this is recorded separately from audio-thread block time.

WARN is not PASS. Use a modest instance count and check headroom in your own
project; multi-instance capacity has not been established. These percentages
refer to one audio thread's block budget, not the MPC project CPU display.
The benchmark does not exercise every factory preset or neural model.

## Comparison and retained preliminary run

[1.0.0](../1.0.0/README.md) measured standard 34.4% / 37.5% and full stress
33.9% / 38.2%. The final 1.1.0 p99 values are lower, while the full-stress maximum
is higher. Parameter count changed from 618 to 663, so random parameter sweeps
are not identical workloads. This is no isolated proof of a fixed percentage
saving for a given sound or of any individual optimization.

The first 1.1.0 run used the unstripped development library, before packaging;
those original reports are retained in [preliminary-unstripped/](preliminary-unstripped/).
It measured standard 27.4% / 38.9% and stress 25.8% / 41.3%. The repeat was
required to bind evidence to the exact stripped release hash, not to select a
better result. Both sets remain public; the final stripped-file reports above
are the ones recorded in INSTALL.md and the release manifest.
