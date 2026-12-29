# Plasma

A particle-life playground for **Apple Silicon**, written in **Blood**. Stir 100,000 particles with a brush, paint food into a reef, or follow a family as its neural network changes across generations.

| [100k tide](results/tide.png) | [Living reef](results/life.png) |
|:---:|:---:|
| ![A moving vortex gathers 100,000 particles into a ring before a push disperses them](results/tide.gif) | ![Mint grazers and red hunters move through patches of green food](results/reef.gif) |
| Vortex → Pull → Push · real time | 20 seconds of ecosystem activity · 4× speed |

**100,000 particles at 59.99 frame submissions/s** on an Apple M5. The [paced run](#100k-interactive-performance) used Blood's CPU solver with a moving vortex. All 600 measured frames finished their work within 16.67 ms.

[Quick start](#quick-start) · [Evolution](#evolution) · [Neural benchmarks](#neural-benchmarks) · [Controls](#controls) · [Particle benchmarks](#cpu-benchmarks) · [Implementation](#implementation)

<details>
<summary>Watch Orbitals · 6,144 particles and four species</summary>

![Orbitals simulation with red, blue, gold and green particles gathering into moving clusters](results/orbitals.gif)

Seed 7219 · captured at 20 frames per second.

</details>

## Quick start

Use Blood 0.0.25 (store `e480e909`) and a recent macOS SDK with Metal math mode support. Run these commands from the repository root.

```sh
blood build ship.main --release -o ship
./ship app
open build/Plasma.app
```

The build includes the Metal shader. The app runs independently of the compiler and benchmark toolchains. The local bundle has no Developer ID signature or notarization. Run `./ship test` to check the build.

## Evolution

### Evolve the wiring

Every founder starts with zero hidden neurons. Offspring can add or lose neurons, redirect a connection, silence it or restore it. Eight action outputs stay fixed so every brain controls the same body.

![Family 315 over 6,000 ticks. The inspector follows successive descendants as their neural wiring grows from zero to six hidden neurons.](results/topology/wiring.gif)

*Seed 1201 · 50 ticks per frame.* The ring follows one family. Each change of ID marks a new descendant. We traced a generation-15 survivor with six hidden neurons back to founder 315, then replayed its lineage. This example shows one of the largest networks in the run. [Full inspector](results/topology/preview.png)

Choose **Evolve wiring**, pause with Space, press R and click **+6k ticks**.

Click an organism to inspect it. Click the wiring diagram to find a living individual with the most hidden neurons. The left column shows 16 sensor, energy and bias inputs followed by eight recurrent inputs. Lime squares are hidden neurons. Mint and coral connections have positive and negative weights. The diagram omits the 192 direct weights. Switch to **Fixed brain** to run the original weight-only experiment.

After 6,000 ticks across five seeds, 1,460 of 1,590 survivors carried hidden neurons. The extra wiring did not consistently improve performance in fresh habitats. [Selection results and timings against C, C++ and Rust](results/topology/REPORT.md).

### Fixed brain

In **Fixed brain**, the network keeps the same shape while its weights evolve. Watch the population concentrate along the green food bands. The bars show the selected organism's eight neural outputs.

![A field of 512 random founders develops into a population concentrated along food bands. The inspector shows changing action outputs.](results/evolution/fixed.gif)

*Seed 709 · 6,000 ticks · 50 ticks per frame.* The inspector switches individuals as organisms die. [Full inspector](results/evolution/preview.png)

### Reverse the food readings

What happens if you reverse an organism's sense of direction? Both worlds below start at the same tick. On the **left**, the organisms keep their usual senses. On the **right**, only the left and right food readings are exchanged.

![Two runs of seed 709. The population on the left tracks the food bands. The population on the right disperses.](results/evolution/mirror.gif)

After eight simulated seconds, 318 organisms remained on the left and none on the right. In four more seeds the reversed population shrank relative to the control but survived. [See the experiments, controls and CPU benchmarks](results/evolution/REPORT.md).

### Try the experiment

1. Open **Fixed brain**, press Space to pause, then press R to start at tick zero. Leave seed 709 and **Food · Bands** selected.
2. Click **+6k ticks**. Select **Inspect** and click a dot. The ring follows that individual. Watch its family, generation, energy and eight neural outputs. Colors repeat across families.
3. Resume with Space. Repeat from R and switch on **Mirror food** before resuming. Try **Memory**, **Senses on/off** and the uniform food setting separately.
4. Paint **Food**, **Drain** or **Signal**, or use the force brushes. The steps button cycles through 1, 4, 16 and 64 ticks per frame. Step always advances one tick. R resets interventions, mutation and regrowth for the current seed and habitat.

Each of the 512 founders has 192 random weights. An eight-unit recurrent controller takes local food, neighbor counts, signal readings, energy, a bias and its eight prior outputs. It controls motion, feeding, energy transfers, signaling, division and defense. Offspring inherit weights with mutations. The model has energy costs, a lifespan and a 2,048-organism limit in the app. It assigns no roles or rewards for particular strategies. [Engine](evolution.blood) · [Inspector](evo_ui.blood) · [Screenshot](results/evolution/preview.png)

## Neural benchmarks

At **8,192 controllers**, SIMD made Blood **4.42× faster** on fixed networks and **2.25× faster** on a mixture of zero to eight hidden neurons. C, C++ and Rust remained faster on both optimized workloads. Each language received the same inputs. C and C++ compiled the same source.

![Median time in microseconds for 8,192 controllers. Mixed-network SIMD took 244.71 in Blood, 175.21 in C, 171.70 in C++ and 204.47 in Rust.](results/topology/controllers.svg)

The **full simulation** also handles sensing, movement, energy, births and deaths. Across five seeds the median speedup was **1.96×** with fixed networks and **1.60×** with evolving wiring. Scalar and SIMD runs matched at every 250-tick checkpoint.

![Blood SIMD speedup by seed. Fixed networks ran 1.93–1.98 times as fast and evolving networks ran 1.53–1.74 times as fast.](results/topology/simulation.svg)

[All sizes and p95](results/topology/kernels.csv) · [Full simulation timings](results/topology/timing.csv) · [Optimization history](results/topology/REPORT.md) · [Protocol](BENCHMARK.md)

### Run the studies

After building the launcher and app, run these commands from the project root. They replace the corresponding CSVs, charts and profile screenshots. The written reports record the original measurements.

```sh
./ship evolve
./ship brains
./ship topology
./build/Plasma evo-profile
./build/Plasma wiring-profile
```

Use `./build/Plasma evolution` or `./build/Plasma wiring` to start an interactive run. Quit with Q before timing. The two controller comparisons require Clang, Clang++ and rustc. Set `RUSTC` if necessary. After building the study, `./build/ev neural-charts` regenerates both charts from saved CSVs. The simulation, benchmark harness and [chart generator](bench/neural_charts.blood) run in Blood. See [implementation decisions](DECISIONS.md) for the isolated comparison kernels.

## Controls

Select **100k tide** and drag a vortex across the field. Gather a cloud with **Pull**, fling it with **Flick**, then click **Burst**. Use **Grab** to move particles directly, **Push** to clear a path, and **Brake** to slow the flow. **Ink** selects a species for **Paint**, which moves existing particles to your brush and keeps the population constant.

Adjust **Size** and **Force** below the tools. Scroll over a point to zoom up to 12×, or use the + and − keys. Drag with **Pan** to explore. Press **0** or click the zoom value to return to the full field. Large scenes use the spatial grid above 8,192 particles. Crowded spawn is intended for smaller populations.

### Living reef

Select **Life / Living reef** to switch to a separate ecosystem with room for 3,000 organisms. Paint food, release grazers, introduce hunters or clear an area. Try setting regrowth to zero, then paint a single food patch to concentrate the survivors. The graph tracks both populations over the last 20 simulated seconds.

Grazers eat renewable food. Hunters digest each catch before hunting again. Both species spend energy, age, reproduce and pass on speed with adjustable mutation. Faster organisms use more energy. Press **R** to restart the seeded reef. Particle recipe import and export apply only to the physics scenes.

**What evolves?** Offspring inherit a speed limit that can mutate. The [Blood model](life.blood) fixes each organism's feeding strategy. Grazers follow food gradients and hunters pursue nearby grazers. Only the speed trait varies within each lineage.

Each [five-minute run](results/ecology.csv) started with 520 grazers and 20 hunters using seed 709. Only food regrowth changed. These counts are snapshots at tick 18,000. Other seeds and interventions can produce different outcomes.

| Food regrowth | Grazers remaining | Hunters remaining | Births | Deaths |
|---|---:|---:|---:|---:|
| Off · 0 | 0 | 0 | 6 | 546 |
| Default · 3 | 518 | 6 | 4,115 | 4,131 |
| High · 6 | 1,178 | 17 | 9,359 | 8,704 |

### Particle rules and playback

Try **Coral chase**. Select a cell in the interaction matrix and drag the strength bar. The row species reacts to the column species. Reverse the two species to change the other direction independently. Positive values attract, negative values repel, and the short-range core always repels.

| Action | Control |
|---|---|
| Pause or resume | Space |
| Advance 1/60 second | Step |
| Replay from the same seed | R |
| Change species count or radius | Adjust live while running |
| Reset positions | Change particle count, seed or spawn pattern |
| Compare solvers | Click the solver name to cycle through CPU and Metal modes |
| Switch neighbor search | Click Grid or All pairs. Start small with all pairs. |
| Save or load a recipe | Export or Import |
| Quit | Q |

Export replaces `~/Plasma-preset.json` in the app or `preset.json` in the CLI working directory. A recipe saves initial conditions and rules. To try the crowded stress scene, copy [crowd.json](crowd.json) to the preset path and select Import.

The graph shows frame work against a 16.7 ms budget. The three timings cover grid construction, physics and drawing. Metal timing includes transfers and a completion wait. Playback slows when a step exceeds the budget.

## 100k interactive performance

On an Apple M5, **100k tide** sustained **59.99 frame submissions per second** with a moving vortex. The Blood parallel SIMD solver uses a radius of 6 and the renderer draws one pixel per particle at normal zoom. Larger radii, denser clusters and other solvers can cost more.

| Run | Mean work | p95 | p99 | Slowest frame | Submissions/s over elapsed time |
|---|---:|---:|---:|---:|---:|
| [60 Hz pacing](results/paced-frames.csv) | 6.15 ms | 7.17 ms | 7.48 ms | 10.71 ms | [59.99](results/paced-clock.csv) |
| [Uncapped](results/tide-frames.csv) | 5.65 ms | 6.15 ms | 6.50 ms | 8.61 ms | [176.42](results/tide-clock.csv) |

Each run includes 60 warmup frames and 600 measured frames. Work includes brush simulation, physics, drawing and AppKit submission. Physical scanout and pointer latency are unmeasured. See [the protocol](BENCHMARK.md) to repeat these runs.

## CPU benchmarks

**Blood was slowest on the scalar grid and fastest by median time on both SIMD paths** in this 10,000-particle snapshot. Each panel compares identical work on an Apple M5. Grid construction, packing and thread coordination count toward the time. Rendering is excluded.

![Median milliseconds per step for Blood, C, C++ and Rust. The scalar grid took 9.739, 8.463, 8.503 and 9.001 ms respectively. Eight-worker SIMD took 0.668, 0.701, 0.695 and 0.675 ms.](results/matched/stages.svg)

### What changes as the scene evolves?

Clusters form as the simulation runs, changing how many neighbors each particle visits. Over 384 steps with 10,000 particles, median time per step rose to **1.355 ms for Blood**, 1.415 ms for C, 1.435 ms for C++ and 1.392 ms for Rust.

![Paired speedups for Blood in the evolving scene. Blood achieved 1.052× versus C, 1.044× versus C++ and 1.015× versus Rust. Only the Rust interval crosses 1.](results/matched/evolving.svg)

The paired results favor Blood over C and C++ in this run. **The Rust interval includes a tie.** Each dot compares times within the same 16-step block, so it can differ from the ratio of the overall medians. The intervals describe variation on this machine.

The [full study](results/matched/REPORT.md) covers 46 cases and 4,416 measurements. All four implementations use the same seeded input, float32 rules, worker pool and chunk size. C and C++ compile the same source. Each case runs all 24 language orderings after warmup.

[Method](BENCHMARK.md) · [Environment](results/environment.txt) · [Validation](results/matched/checks.csv) · [Raw measurements](results/matched/raw.csv) · [All paired comparisons](results/matched/summary.csv)

### Reproduce the comparison

Install Clang, Clang++ and rustc on PATH or set `RUSTC` to the Rust compiler path. The Blood harness builds the comparison libraries. A fresh run replaces the matched results.

```sh
BLOOD_THREADS=8 ./ship matched
```

Run `./build/fair matched-report` to validate the saved measurements and regenerate the tables and both [SVG charts](bench/figures.blood) without timing again.

## Implementation

- [plasma.blood](plasma.blood) implements deterministic initialization, stable counting-sort bins and the original serial CPU reference. [world.blood](world.blood) owns configuration, validated presets, replay, double buffering, backend selection, fallback and phase timing. Create a world with plasma.create(plasma.preset(0)), then call plasma.advance with mutable world and an optional GPU engine. Provide the Clock, Tasks and gpu.Driver services as in desktop.main. The current frame is world.a.
- [fast.blood](fast.blood) combines adjacent bins into horizontal bands except across the periodic seam. It moves wrap offsets outside the inner loop. [packed.blood](packed.blood) gathers coordinates and per-species weights in bin order. Four-lane SIMD computes distances and forces. Lane order and scalar tails preserve summation order. Workers write separate 64-particle slices.
- [desktop.blood](desktop.blood), [display.blood](display.blood) and [mac.blood](mac.blood) handle events, software rasterization and presentation through AppKit and CoreGraphics. [gpu.blood](gpu.blood) owns Metal buffers, pipeline and synchronized dispatch. See [implementation decisions](DECISIONS.md) for the shader, system API and comparison boundaries.

For a standalone executable, run `blood build desktop.main --release -o Plasma` and launch `./Plasma` beside `force.metal`. The desktop entry omits the benchmark dispatcher. The package entry `study.main` enables indirect calls to comparison libraries. [ship.blood](ship.blood) uses BLOOD or PATH to find the compiler. Run `./ship archive` after building to package the app and source.

## More measurements

<details>
<summary>Scaling, Metal, rendering, memory and cold starts</summary>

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

### Original results with scalar CPU baselines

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

</details>
