# JC303 MPC 1.1.1 — final release binary, Live III

Both runs measure the exact stripped ARM64 library shipped in the installer,
SHA-256 `2c907df1cfdd5731fa2b3284bf08e218e66dce6ac4eaafa9d2a6c144347f9903`. The maintainer confirmed a new empty project; zero external
VST mappings were checked before measuring. MPC stayed running. Only uniquely
named temporary `/tmp` files were used and removed. No installed plugin,
project, setting or service was changed by these measurements.

Official OpenMPC tools: `1333b508dd6ee9201740ba492219c0aff7ac7ad8`. The benchmark source hash is
`6a839caaf0482f401c32838123adf1405b248f096d4d210179d7b47df693bca5`, unchanged from 1.1.0. The host wrapper selects
Cortex-A76 core 4 and nice 19; benchmark stages, clocks and thresholds are unchanged.
Live III / MPC OS 3.10.1 (maintainer reported), performance governor at 2.4 GHz,
44.1 kHz / 128-frame blocks, ten audio seconds per stage. Audio seconds are not
wall-clock seconds; these are offline renders on the actual device.

| Run | Worst p99 block budget | Highest block | Verdict |
|---|---:|---:|---|
| Standard OpenMPC | 28.6% | 42.2% | **WARN** |
| Additional full-parameter stress | 25.0% | 39.0% | **WARN** |

681 total parameter indices; 305 one-shot controls are exercised separately.
The remaining 376 indices form the non-momentary sweep list, including controls
whose writes the plugin may ignore. Trigger maxima are 1.5%
and 1.7%. Background CPU reaches 3.1% and
14.0% of one core respectively; this is reported separately from
the audio thread's block budget.

WARN is not PASS. These percentages are not the MPC project CPU display and
do not establish multi-instance capacity. Check headroom in your own project.
The benchmark does not exercise every factory preset or neural Drive model.

## Comparison

[1.1.0](../1.1.0/README.md) measured standard 27.0% / 32.9% and full stress
25.3% / 46.3%. This release measures standard 28.6% / 42.2%
and stress 25.0% / 39.0%; both remain WARN. Parameter count
changed 663→681, so random sweeps are different workloads. There are no new
synthesis optimizations in 1.1.1; these runs do not prove a fixed performance
change for an identical sound. Historical reports remain unchanged.
