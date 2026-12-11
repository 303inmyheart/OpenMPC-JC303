# Performance evidence

Current release: [JC303 MPC 1.1.0 exact-binary results](../benchmarks/1.1.0/README.md).
Standard WARN 27.0% p99 / 32.9% max; full stress WARN
25.3% / 46.3%. These are audio-block budget measurements on
one A76 core, not the project meter. Background workers reach 2.7%
and 14.4% of one core respectively.

The full methodology and both the initial unstripped and final stripped runs
are retained. Parameter count changed since 1.0.0; the random sweeps therefore
do not isolate a fixed CPU saving for the same sound. A controlled same-preset
A/B CPU comparison remains future work. No quality reduction was introduced.

The development snapshots below record the work incorporated in 1.1.0.
References to pending measurements describe their status at that earlier stage;
the exact final-release benchmark above is current.

## Development round 1.0.1

Exact invariant math is cached at note/parameter changes, Supersaw detune
changes, and oscillator-table initialization. Pulse-envelope interpolation is
reused only at an unchanged clamped frequency. Modulation and smoothing still
advance per sample; no quality reduction, new silence gate or neural-model
change is included.

Native and ARM64/QEMU comparisons each passed 46 scenarios / 1,703,936
bit-identical old/new samples. This is audio-regression evidence, **not measured
CPU savings**. The maintainer reports 1.0.1 works on Live III. A controlled exact-binary
old/new timing comparison remain open; the formal benchmark is reserved for
the final release build. Compare matching presets, deterministic notes and
control automation separately for sustained notes, slides, Supersaw, matrix
modulation and Drive, and report repeated audio-block timing/tails/spikes rather
than an isolated MPC project-meter reading.

## Second optimization round (development 1.0.2)

The legacy engine now updates cutoff coefficients only on the sounding filter.
Its previously inactive model receives the current cutoff before its next
sample after a switch. Modern Diode keeps its exact sample-rate/feedback
constants cached; the sample-dependent cutoff/ladder calculations remain at
audio rate. Reset still restores the original coupling network after temporary
Bite warmup coefficients.

Read-only diagnosis of the maintainer's playing 1.0.1 project observed two audio
threads averaging about 13% of one core each over roughly 20 seconds. Those
threads include host work. A separate 15-second, 99 Hz userspace instruction
pointer sample found 224 samples: 93 directly in JC303, of which 66 landed in
neural inference / activation functions. This limited sample has no call chains
and cannot attribute library time to callers, establish per-instance CPU,
compare releases, or substitute for audio-block deadline measurements. Private
raw mappings and project diagnostics are kept outside the public source tree.
The sampler made no persistent kernel/settings changes and was removed.

The observation points to the neural Drive as a useful further profiling target
for that project. NEON and existing activation approximations are already in
use. This round does not change model weights, model size, arithmetic precision,
Drive state, audio quality or processing rate. No CPU-saving percentage is
claimed for either unreleased optimization round.

## Third optimization round (development 1.0.3)

Modern Diode caches exact immutable table logarithms, feedback interpolation,
resonance mapping and drive compensation. Each cache is invalidated by the
values its original formula actually uses. The HiFi solver function, Newton
iteration count, model weights, modulation rate and quality settings remain
unchanged.

Native and ARM64/QEMU each passed 49 old/new scenarios (1,802,240 samples) and
524,288 additional samples using the maintainer's private saved state at
synthetic 120 BPM: 2,326,528 bit-identical samples per architecture against 1.0.2.
The fixture synchronizes initial/model preparation with Drive bypassed before
fixed preroll and transport start. The private sound is not included in source
or installer artifacts. A self-comparison of unchanged ARM64 binaries also
passed. These checks are audio-regression evidence, not CPU measurements.

The recurrent Drive kernel already uses NEON/FMA with local accumulators.
A possible next investigation is stable Post-VCA block processing to reduce
call/setup overhead while keeping every neural sample and its arithmetic;
no block fast path has been implemented in this round.

## Fourth optimization round (development 1.0.4)

Steady Post-VCA Drive uses the existing neural span API in bounded chunks of
128 current-block samples. Every recurrent sample is still evaluated. The
separate DC stage and mix preserve their original state sequence; ARM explicitly
retains the scalar kernel's fused-operation rounding order. There is no queue
of future output and no added block latency.

Pre-VCA, Disperse, short renders, disabled Drive and any active parameter/model/
routing transition retain scalar processing. Mix zero still advances the
network/DC history. All buffers are bounded stack storage; no audio-thread
allocation or new worker/network copy is introduced.

Native/ARM64 old/new VST tests cover 2,588,672 bit-identical samples per
architecture against 1.0.3, including the private reference and edit traces.
Separate scalar/block tests cover all 37 models and variable span/ramp/state
transitions. The private preset remains unpublished. These are regression
checks; actual CPU savings remain unmeasured pending the final-release test.

## Historical comparison

- [0.7.4](../benchmarks/0.7.4/README.md): standard WARN 34.6% / 38.3%;
  full stress WARN 33.5% / 43.0%, each tied to its exact old binary.
- [0.7.3 optimization](../benchmarks/0.7.3/README.md): native and actual-device
  comparisons each covered 917504 bit-identical samples. DSP quality retained.
- [0.7.0 baseline](../benchmarks/0.7.0/README.md): full stress FAIL 188.5% / 201.7%.
  Intermediate failures and raw reports remain unchanged in the benchmark tree.
- [Early model optimization](../benchmarks/live-iii-0.2.1.json): isolated neural
  inference improvements; not a measurement of the current full plugin.

Historical development write-ups remain accessible in Git history. Do not reuse
an older report as evidence for a different binary or infer multi-instance
capacity from a single audio-thread result.

## Fifth optimization round (development 1.0.7)

Read-only diagnosis of the running 1.0.6 reference project: AudioWorker1 mean
22.45% of one core over 20.13 seconds. This is neither the MPC project meter
nor one audio block's budget, and it does not prove a before/after improvement.
A separate 99 Hz userspace IP sample points chiefly to the HiFi Diode solver
and recurrent neural matrix multiplication; no call-stack attribution is implied.

Candidate: ARM64-only four-row unrolling of the recurrent matrix loop. The
source retains k-order for every accumulator, coefficients, model weights,
activations and recurrent updates. Native x86 RNN object remains byte-identical.
For the inspected A76 plain40 kernel, loop iterations change from 40 to 10;
the hot loop executes 720 rather than 760 instructions per call, with the same
400 vector FMLAs and no new stack spills. This is static code-generation
evidence, not a measured CPU saving. Final native sanitizers and full ARM64/QEMU
behavioural checks passed. Old/new audio regression against 1.0.6 covers
3,670,016 bit-identical samples per architecture: generic routes, all 37 neural
models and private reference/edit fixtures. Hardware listening and a controlled
CPU comparison remain pending; this Desktop-only candidate was not installed.
