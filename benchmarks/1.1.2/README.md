# JC303 MPC 1.1.2 — final release binary, Live III

Both runs measure the exact stripped ARM64 library shipped in the installer,
SHA-256 `03add062b26978e843ece20ed4cd6f0dfdbbd539ef71bf1b7b70b9ce0512c4b9`. An empty project with zero external VST mappings was verified.
MPC remained running. Only uniquely named temporary benchmark files were used
and removed; no installed plugin, project, settings or service was changed.

Official OpenMPC tooling: `51c0ded4a65a010f47c43abe3e55650e19ef1fe0`. Benchmark source SHA-256:
`6a839caaf0482f401c32838123adf1405b248f096d4d210179d7b47df693bca5`, unchanged from 1.1.1. The launcher selects
Cortex-A76 core 4 and nice 19; official stages, timing and thresholds are unchanged.
Live III / MPC OS 3.10.1 (maintainer reported), 44.1 kHz / 128-frame blocks,
ten audio seconds per stage. These are offline renders on the actual device.

| Run | Worst p99 block budget | Highest block | Verdict |
|---|---:|---:|---|
| Standard OpenMPC | 27.9% | 38.8% | **WARN** |
| Full-parameter stress | 26.5% | 38.0% | **WARN** |

681 parameter indices, with 305 one-shot controls measured separately and 376
non-momentary sweep indices. Trigger maxima: 1.5% / 1.7%.
Background CPU: 3.1% / 14.5% of one core, reported separately
from the audio thread's block budget. The benchmark does not exercise every
factory sound or Drive model and does not establish multi-instance capacity.
WARN is not PASS. Leave headroom and monitor CPU in your project.

## Comparison with 1.1.1

[1.1.1](../1.1.1/README.md): standard 28.6% / 42.2%; stress 25.0% / 39.0%.
1.1.2 retains the same synthesis, model weights, rates and parameter descriptors.
The change concerns interpretation of relative selector input. These runs do not
prove a fixed performance improvement for an identical sound. Historical reports
are retained unchanged.
