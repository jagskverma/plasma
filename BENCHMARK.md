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

### Evolution protocol 1

Before measuring, fix seeds 709, 911, 1201, 1597, 2027. Each starts with 512 founders, capacity 2048, 6000 steps. Compare inherited, mutating brains against replacing offspring genomes with fresh random draws. Log census, lineages, deepest generation, resource uptake, transfers, movement and births every 300 steps. Keep extinctions. No fitness scores. Energy and reproduction alone determine who leaves descendants.

Test 256 sampled genomes per surviving population in a fresh, paired environment for 200 steps with reproduction disabled. Reset age, energy and memory. Compare founder and descendant pools at identical positions and resources. Measure remaining energy per initial organism, counting deaths as zero. Also silence external sensors in the descendant assay. These descriptive comparisons cannot establish communication or intelligence.

Measure full Blood CPU ticks including sensing, decisions, ecology and turnover across starting populations of 512, 2048 and 8192, with 60 warmups and 300 measured ticks. Report actual populations. Profile the GUI separately. For the decision kernel alone use the same float32 input, weights, activation, reduction order, single thread and optimization level 3 in Blood, C, C++ and Rust. Check outputs before timing. Warm each implementation, balance all 24 permutations and time repeated calls per sample. No rendering or allocation inside the kernel timer.

### Exploratory movement and habitat follow-up

The uniform pilot showed that silencing sensors could increase retained energy. Keep the original study and separately test the same seeds and inherited populations with renewable food restricted to three of every twelve columns at 4× replenishment. This concentrates a similar supply in bands. For each habitat compare the founders, descendants, and the same descendants with external inputs silenced, recurrent inputs removed, or left and right food readings exchanged. Also train a mutation-free control. Measure mean travel per action and path straightness (net unwrapped displacement divided by total distance, pooled across individuals). The common garden resets positions, resources and state. These are exploratory tests after observing pilot results.

### Evolved sensory intervention and timing details

After the initial side-by-side run, repeat each banded seed twice to tick 6,000. Swap the two horizontal food inputs on one run, leave the other alone, and keep reproduction and mutation active. Log another 480 ticks in 30-tick increments. The initial seed was inspected first, so these are exploratory comparisons. The film samples every fourth tick from 6,000 through 6,476. See results/evolution/branches.csv for the terminal counts at 6,480.

The path assay samples with replacement using the same random quantiles for each population. The 256 positions and food values are regenerated with seed + 31,009. Initial energy is 7. The sensory controls change the readings without moving food. Silencing recurrent inputs removes neural memory but leaves velocity and energy intact. Directness sums net distances across agents and divides by all travel. The final move of a dead agent is excluded from the numerator. The no-mutation comparison still allows selection on the initial random weights. The randomized-offspring arm still permits within-generation survival selection.

The controller study calls all kernels through the same indirect C ABI. Feed the arrays from the sixth step of a 709-seeded population. Validate all eight outputs per agent within 1e-5 absolute error against the product kernel after each block. Three warmup blocks precede 24 timed blocks. A block processes 32,768 controllers in batches of 512, 2,048 or 8,192 using the same inputs. Divide block time by repeats. Median is the middle-pair mean and p95 is the 23rd sorted block. The C and C++ drivers compile identical source with FP contraction off. Rust and Blood use release optimization level 3. These numbers cover the generic scalar source implementation, including compiler optimizations. They do not establish each language's performance ceiling.

For the GUI profile use the packaged binary with evo-profile. Start with the 709 banded habitat, skip 6,000 ticks, warm 60 frames and time 300 uncapped submissions. The force column includes the entire evolution step. The grid column is zero because sensing is part of that step. Drawing includes the inspector and native submission. No hardware display timing. Runs used an Apple M5 with other applications running and no CPU affinity or thermal controls.
