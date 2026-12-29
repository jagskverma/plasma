# Plasma

A native macOS particle-life playground built in Blood. Change a directed force, replay exactly the same initial state, and compare CPU and Metal behavior.

![Orbitals in the native app](results/preview.png)

## Launch

Open **build/Plasma.app**. It contains the native application and its Metal shader. It can run independently of the checkout, comparison libraries, compilers, Python and Node. The local bundle is for Apple Silicon and has no Developer ID signature or notarization.

The default is **SIMD + parallel**. Click the solver name to cycle through reference, merged rows, parallel, Metal when available, SIMD and SIMD + parallel. Click the neighbor method to switch between spatial grid and all pairs. Dense all-pairs runs can make the UI unresponsive at high counts.

- Choose a scene. Space toggles pause, R replays, Q exits. Step pauses and advances one fixed tick. Each update represents 1/60 second. Playback slows under load.
- Select a matrix cell and drag the strength bar. The row species responds to the column species. Negative values repel and positive values attract. The short-range core always repels. Coral chase demonstrates asymmetric rules.
- Count, seed and spawn reset positions. Species and radius change live. Species are assigned by index modulo species count.
- Export overwrites one JSON recipe at `~/Plasma-preset.json` for the app bundle, or `preset.json` in the working directory for the CLI. Import reads that file. Copy [crowd.json](crowd.json) there to try a saved stress case. The recipe excludes the current frame and backend. Edit it directly for exact counts, seeds and weights.
- The live graph shows frame work against a 16.7 ms line. The three labels show grid construction, interaction plus integration, and drawing plus submission. The GPU time includes transfers and a completion wait.

## Build and verify

Tested on Apple M5, macOS 27.2.1 and Blood 0.0.25 store e480e909. Use an up-to-date Apple SDK with Metal math mode support and that Blood toolchain on PATH. Run in the plasma directory. Blood is pre-alpha and newer versions may change its ABI.

    blood build ship.main --release -o ship
    ./ship app
    ./build/Plasma
    ./ship test

Alternatively build only the product with `blood build desktop.main --release -o Plasma` and run `./Plasma` beside force.metal. Use the explicit desktop entry for a standalone executable. The manifest entry study.main enables Blood's restricted indirect function calls for comparison libraries. With no arguments it opens the desktop app. The packaged desktop entry omits the benchmark dispatcher.

[ship.blood](ship.blood) builds the executable, assembles the bundle and can package both archives with `./ship archive`. The prebuilt launcher in this workspace is `./build/ship`. The launcher resolves the compiler from BLOOD or PATH. Build and test do not require the comparison toolchains.

## Implementation

- [plasma.blood](plasma.blood) implements deterministic initialization, stable counting-sort bins and the original serial CPU reference. [world.blood](world.blood) owns configuration, validated presets, replay, double buffering, backend selection, fallback and phase timing. Create a world with plasma.create(plasma.preset(0)), then call plasma.advance with mutable world and an optional GPU engine. Provide the Clock, Tasks and gpu.Driver services as in desktop.main. The current frame is world.a.
- [fast.blood](fast.blood) combines adjacent bins into horizontal bands except across the periodic seam. It moves wrap offsets outside the inner loop. [packed.blood](packed.blood) gathers coordinates and per-species weights in bin order. Four-lane SIMD computes distances and forces. Lane order and scalar tails preserve summation order. Workers write separate 64-particle slices.
- [desktop.blood](desktop.blood), [display.blood](display.blood) and [mac.blood](mac.blood) handle events, software rasterization and presentation through AppKit and CoreGraphics. [gpu.blood](gpu.blood) owns Metal buffers, pipeline and synchronized dispatch. See [implementation decisions](DECISIONS.md) for the shader, system API and comparison boundaries.

## Benchmarks

The benchmark is a separate command. Native comparisons require Clang, Clang++, and rustc on PATH or RUSTC set to its path. Use a normal local terminal with GPU access for Metal. The study builds the isolated libraries itself. All results are local and reruns overwrite the corresponding CSV files.

### Matched CPU comparison

Use [the matched report](results/matched/REPORT.md) to compare languages on Apple Silicon. After building the launcher above, run

    BLOOD_THREADS=8 ./ship matched
    ./build/fair matched-report

The first command builds and runs the study and generates the report. The second checks the saved data and regenerates the report without timing again. The workspace launcher is ./build/ship. If using the local Rust install, set RUSTC to "$PWD/build/rust/bin/rustc".

Each row matches the algorithm, data layout, SIMD width and worker count. All four kernels use the same Blood scheduler. C and C++ compile one shared implementation. The stopwatch includes grid construction, packing when applicable and worker joins. It excludes drawing. See [protocol 2](BENCHMARK.md), [correctness checks](results/matched/checks.csv), [raw samples](results/matched/raw.csv) and [summary](results/matched/summary.csv). Filter the summary by baseline and language to select any pair. Ratios use paired samples, so they can differ from ratios of the printed medians.

At 10k fixed-area particles, Blood took 9.739 ms on the single-worker grid versus 8.503 ms for C++ and 9.001 ms for Rust. Single-worker packed SIMD took 2.216, 2.412 and 2.350 ms respectively. Over 384 evolving steps with eight workers and SIMD, Blood took 1.355 ms per step, C took 1.415, C++ took 1.435 and Rust took 1.392. The paired interval for Rust versus Blood includes a tie. Results describe these kernels on one M5. Each evolving sample averages 16 steps.

### Original scaling and GPU study

    ./ship study
    ./build/study bench
    ./build/study report cpp
    ./build/study environment
    ./build/Plasma profile

The study report command can change the baseline without repeating the sweep. Use blood, merged, parallel, packed, simd, wide, fresh, c, cpp, rust, metal or metalcpp. It writes [comparison.csv](results/comparison.csv), [resources.csv](results/resources.csv) and [scaling.svg](results/scaling.svg). It pairs grid with grid and all-pairs with all-pairs. The default [summary.csv](results/summary.csv) keeps the original Blood baseline.

For the separate cold process comparison install Node and Python with NumPy. Set PYTHON for scalar Python and NUMPY_PYTHON for a NumPy interpreter. Set MPS_PYTHON to include PyTorch with MPS. Deno is required only for the WebGPU command. These commands compare startup, JSON transfer, one full all-pairs step and output readback together.

    ./build/study interpret
    ./build/study webgpu
    ./build/study environment

`./ship all cpp` builds the study, runs native and interpreted comparisons, then generates the report. Set WEBGPU=1 to include Deno. Use `./ship profile` to build and profile the app separately. Keep the window visible. See the [protocol](BENCHMARK.md), [versions](results/environment.txt), [raw samples](results/raw.csv), [correctness checks](results/checks.csv) and [skips](results/skipped.csv).

## Original results with scalar CPU baselines

Median milliseconds per step for 10,000 uniform particles in the fixed-area grid on this M5. Eleven samples after two warmups. Rendering is excluded.

| Implementation | ms | Relative to original Blood |
|---|---:|---:|
| Blood reference | 9.560 | 1.00× |
| C | 8.439 | 1.13× |
| C++ | 8.336 | 1.15× |
| Rust | 9.208 | 1.04× |
| Blood merged rows | 7.729 | 1.24× |
| Blood packed scalar | 8.453 | 1.13× |
| Blood SIMD, one thread | 2.240 | 4.27× |
| Blood parallel, scalar | 1.187 | 8.05× |
| Blood parallel SIMD | **0.479** | **19.95×** |
| Blood Metal, mixed order | 1.747 | 5.47× |
| C++ Metal, mixed order | 1.891 | 5.05× |

In this original study the direct serial Blood port took 14.7% longer than C++ and 3.8% longer than Rust. C, C++ and Rust used the same scalar reference algorithm. The optimized Blood paths add layout, SIMD or threading changes. Their speedups measure those changes together. The packed scalar experiment regressed against merged rows. The default packed SIMD path uses 561,684 logical bytes versus 361,604 at 10k, an increase of 55.3%. These are benchmark working buffers. The app reserves extra capacity for six species and rendering.

The grid reduced serial Blood from 128.97 to 9.56 ms at 10k uniform. In the single-cell case every particle still visits every other particle. At 500k with fixed expected neighbor count the original grid took 314.51 ms and parallel SIMD took 15.60 ms. Its p95 was 19.02 ms before drawing. Counts above the budget are recorded as skipped. Some compilation work overlapped the sweep, especially later heavy runs. Treat long tails and small differences cautiously.

GPU scheduling matters. The [back-to-back Metal test](results/burst.csv) at 10k uniform measured pass medians of 0.426–0.445 ms in Blood and 0.447–0.448 ms in C++. Both measured about 7.6 ms for the single-cell stress input. The CPU builds the grid in either host. No GPU-resident grid or renderer is claimed.

![Scaling by particle count](results/scaling.svg)

**Rendering.** The [native profile](results/render.csv) measured 300 submissions per count and mode after 20 warmups. At 10k, parallel SIMD used 4.28 ms mean, 5.04 ms p95 and 5.20 ms p99. The highest tested count within a 16.667 ms mean and p95 submission budget was 25k for parallel SIMD and 10k for Metal. Parallel SIMD missed at 32,768. These are application submissions. Physical display refresh was not measured. [Raw frame times](results/frames.csv) use mode 3 for Metal and 5 for parallel SIMD.

**Cold processes.** At 1k uniform particles, [one-shot results](results/cold.csv) were 4.96 ms Blood, 80.37 ms Node, 636.69 ms scalar Python, 74.76 ms NumPy and 511.49 ms PyTorch MPS. A separate [Deno WebGPU run](results/webgpu.csv) took 43.47 ms versus 4.03 ms for its paired Blood process. Startup is a large part of these numbers. They cannot establish steady-state kernel speed.

The [resource log](results/resources.csv) reports process residency, peak RSS, CPU usage relative to one core, observed nonzero energy deltas and known output buffer allocations. The process shares a workspace across implementations. The OS updates energy counters asynchronously. These values cannot isolate individual GPU energy or total allocations. GPU utilization, display scanout and total allocator traffic remain unmeasured.
