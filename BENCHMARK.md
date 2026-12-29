# Frozen protocol v1

Frozen before measuring the row-merged and parallel candidates. Changes require a new protocol version. Keep failed or slower stages visible.

- Hardware is the local Apple Silicon host, on one OS, with release Blood, Apple Clang -O3 (C and C++), rustc -C opt-level=3. No fast math, disable Clang FP contraction. Native kernels run on the same fixtures and ABI. Serial comparisons use one calling thread. Report parallel separately.
- State is float32 xy vx vy, species i mod 3. Seed 7043, Park–Miller 48271 mod 2147483647. The directed matrix is [0.55,0.9,-0.6,-0.8,0.48,0.8,0.85,-0.7,0.46]. Periodic 1200 × 800 world. Fixed tick 1/60 s. Original plasma.blood defines the force, damping and speed limit. Fixed area uses radius 48. Fixed density scales radius by sqrt(5000/n) to preserve expected neighbor count in normalized coordinates. Cluster uses the original 10 × 10 single-cell spawn and radius 48.
- Counts are 1000, 5000, 10000, 25000, 50000, 100000, 250000, 500000, 1000000, 2000000 and 5000000. Skip above 100 million projected directed candidate visits or 256 MiB of fixture and working arrays per case. Budget grid cases by 9 n² / (nx ny) for uniform, n² for pairs and clusters. Skip interpreter workloads above 1.1 million pairs. Mark unsupported paths. No extrapolation.
- Before timing validate eight steps at 257 particles for all scenes against the serial Blood all-pairs oracle. Maximum periodic component error <0.005 position and <0.002 velocity, finite and in bounds. Feed identical initial states and reuse buffers in timed native runs. Include grid construction, exclude seed, display and I/O. Two warmups then 11 uncapped synchronized samples per case, rotate candidate order. Report median, p95 and p99 nearest rank, raw samples and losses. Compare only identical scenes, counts, algorithms and timing scopes. Record separate cold process results for interpreted all-pairs kernels, including runtime startup and fixture I/O. Never mix with in-process compute.
- Measure frame work separately including software rasterization and native submission where possible. A sustained 60 FPS claim requires at least 300 consecutive presented frames with p95 ≤16.667 ms and mean ≤16.667 ms. Do not infer displayed FPS from compute. Report process memory separately from exact logical buffers, with no summing of shared pages. Report unknown counters as unavailable.
- Speedup = baseline median / candidate median. Memory reduction = 100 × (baseline bytes − candidate bytes) / baseline bytes. Default baseline is serial Blood grid. Report throughput as 1e9 / median ns and particle updates/s as n times throughput. No external publication.

### Protocol 1.1

The first full pilot rotated the start but always placed the two GPU hosts in the same relative order. The second host often received an already active GPU. Retain the pilot data under results/pilot. In 1.1 reverse direction on odd repetitions as well as rotating the start. Add separate warm GPU bursts at 10k with two warmups and eleven synchronized measurements per host in each scene, repeating in reverse order. Collect the process CPU and residency counters outside the stopwatch. Record the OS energy counter only for positive deltas. These are process counters, not a measurement of GPU energy. Keep the input, bounds and correctness gates unchanged.

### Protocol 2 — matched native CPU stages

Frozen before measurements. Separate output under results/matched. Compare Blood, C17, C++20 and Rust on this arm64 Mac, release optimization level 3, strict float32 operations, no fast math or fused reductions. Use one library call per grid and pack and one per output range, the same Blood worker pool with eight slots and the same disjoint 64-particle chunks. Reuse all storage. Include binning, packing, dispatch, joins and integration in the stopwatch. Exclude input creation, validation, statistics, GPU and drawing. No process-start timing. Count user and system CPU time and Darwin process instructions and cycles where exposed.

1. Test all-pairs, grid, merged-row scalar, packed scalar, packed four-lane SIMD, parallel merged scalar and parallel packed SIMD. Accumulate individual lanes in index order. Run the v1 eight-step gate before timing. Also compare each timed output with the corresponding same-order reference outside timing.
2. Test fixed area at 1k, 5k, 10k and 25k, fixed density at 50k and 100k, and clustered stress at 5k. Restrict quadratic all-pairs to 1k and 5k. Add a sustained run on the 10k fixed-area case using 16 successive steps per block on the parallel SIMD path with double buffering. Start every language in a block at the same snapshot. Continue the trajectory across blocks.
3. Warm each implementation three times per case. Randomize case order and shuffle all 24 permutations of language order with a fixed seed. Each language occupies each position six times. Report median ns per step, p95 and the median paired time ratio. Use the seventh and eighteenth sorted paired ratios as the two-sided distribution-free median interval (97.7% nominal coverage for 24 independent continuous observations). It describes within-run variation. Thermal drift and OS scheduling can correlate blocks.
4. Preserve losses and the previous study. A matched kernel study cannot establish a maximum speed for each language. C and C++ intentionally share one implementation. Compare only corresponding stages, worker counts and scopes.

### Interactive 100k and ecology checks

Run from the checkout after building the app. Use a visible window on macOS. Each command replaces the corresponding results.

    ./build/Plasma paced
    ./build/Plasma tide
    ./build/Plasma life
    ./build/Plasma census

The first two use the 100k tide preset, seed 7219, radius 6, four species, CPU parallel SIMD, one fixed step per frame and a moving size-64 vortex. The brush follows a repeating path through the same input and force routines as dragging. This exercises per-particle brush work, physics, rasterization and AppKit submission. The benchmark supplies coordinates programmatically and does not measure human input latency. The optimized rasterizer stamps one pixel per particle at this count and zoom. The physics solver visits all 100,000 particles. This scenario has different density, rules and rendering from the older Orbitals study.

The first 60 frames warm up the app. The next 600 measure frame work from before the event loop through submission. The submission budget passes when both the mean and p95 are at most 16,666,667 ns. The clock file also measures elapsed time between submissions 60 and 660 including cleanup and pacing. The paced run uses 60 Hz deadlines. The tide run disables pacing. The capacity column in the summary is the reciprocal of mean work time. Use the clock file for sustained submission rate. Neither method measures display scanout. The measured window excludes PNG capture.

Life runs the default reef for 1,800 ticks with drawing and writes a census each second. The headless census command runs 18,000 ticks for each regrowth setting (0, 3, 6), samples every 300 ticks and checks population accounting on every step. The default seed is 709. Outcomes illustrate this model and seed. No population is guaranteed to survive.
