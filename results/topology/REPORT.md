# Does evolving the wiring help?

Across five seeds, **1,460 of 1,590 survivors** had hidden neurons after 6,000 ticks. Growing extra circuitry did not reliably improve energy collection. The fixed network performed better on three seeds and worse on two.

![The wiring inspector shows hidden units and signed connections for one organism](preview.png)

## Selection experiment

Both populations start from the same 512 random direct controllers per seed. The fixed arm mutates only direct weights. The structural arm can also add and remove units, redirect connections and switch edges on or off. No agent gets points for complexity. The structural arm has a mutation bias toward growth and no added energy cost for neurons, so prevalence alone cannot establish an advantage.

After 6,000 ticks, sample survivors with replacement, reset memory, and give each of 256 organisms seven energy units in a fresh paired habitat. Disable births for 200 ticks. Each energy column is the mean remaining per starting organism. Deaths count as zero. The final column repeats the structural group with its hidden contributions silenced and direct weights unchanged.

| Seed | Carry hidden units / alive | Mean units per survivor | Fixed energy | Evolved wiring | Same genomes, hidden off |
|---:|---:|---:|---:|---:|---:|
| 709 | 303 / 313 | 1.67 | 10.14 | 10.11 | 10.22 |
| 911 | 261 / 289 | 1.79 | 10.23 | 9.90 | 9.56 |
| 1201 | 323 / 348 | 1.96 | 9.36 | 9.69 | 9.94 |
| 1597 | 306 / 340 | 1.64 | 9.25 | 9.41 | 9.28 |
| 2027 | 267 / 300 | 1.83 | 9.79 | 8.91 | 8.63 |
| **Mean across seeds** | | **1.78** | **9.75** | **9.61** | **9.52** |

The five evolved populations retained 1, 2, 7, 2 and 7 founder lines respectively. The hidden-off test shows that the new paths influence decisions. Their effect on retained energy varies by lineage and environment. These runs cover one habitat and a small number of seeds.

[Population histories](populations.csv) · [Trials and paired simulation timings](trials.csv) · [Protocol](../../BENCHMARK.md)

## Performance on Apple M5

Compare the same single-thread controller task within each row. The fixed workload uses 192 weights per agent. The mixed workload deliberately cycles through zero to eight hidden units. It is heavier than the population that actually evolved. All implementations use the same float32 inputs and summation order. C and C++ compile the same source. The SIMD paths pack the eight action weights for each input together. Transposition is outside the batch stopwatch. Timings for the full simulation include packing at birth and copying when agents die.


Median microseconds per batch. Lower is faster. Blood gain is the ratio of its scalar to SIMD medians within the same run. The mixed scalar baseline already uses the optimized scratch array for hidden values.

| Workload | Agents | Blood scalar | Blood SIMD | C SIMD | C++ SIMD | Rust SIMD | Blood gain |
|---|---:|---:|---:|---:|---:|---:|---:|
| Fixed | 512 | 34.24 | 6.22 | 4.39 | 4.40 | 4.41 | 5.50× |
| Fixed | 2,048 | 136.98 | 25.08 | 18.92 | 18.74 | 19.05 | 5.46× |
| Fixed | 8,192 | 570.38 | 128.93 | 101.65 | 98.54 | 101.69 | 4.42× |
| Mixed | 512 | 32.06 | 14.24 | 9.76 | 9.78 | 9.72 | 2.25× |
| Mixed | 2,048 | 136.88 | 59.35 | 40.88 | 40.82 | 41.56 | 2.31× |
| Mixed | 8,192 | 551.51 | 244.71 | 175.21 | 171.70 | 204.47 | 2.25× |

All 1,152 measured blocks returned zero maximum absolute error against the scalar reference. The mixed Blood kernel at 8,192 took about 43% longer than C++ and 20% longer than Rust. Its p95 was 371 µs. The fixed Blood kernel at 8,192 had a p95 of 349 µs. System load varied, especially for the largest cases. Do not rank languages by small gaps.

**Full Blood simulation.** Median across five per-seed speedups was 1.60× with evolving wiring (range 1.53–1.74×) and 1.96× with fixed wiring (1.93–1.98×). These times include sensing, motion, energy, reproduction and compaction. Populations change over the run. Positions, energy, controllers, genomes and graph arrays matched at every 250-tick checkpoint. In a separate 300-frame native profile after warmup the app took 6.25 ms on average through submission, p95 7.81 ms, p99 8.26 ms. This profile uses seed 709 with a few hundred living organisms. It does not measure display scanout.

[All kernels and p95](kernels.csv) · [Raw blocks](raw.csv) · [Full simulation segments](timing.csv) · [Native frames](frames.csv)

### Optimization history

1. [Pilot](pilot/kernels.csv) used two four-lane accumulators. Each hidden input branched between the sensor array and an earlier hidden unit.
2. [Tiled run](tiled/kernels.csv) used eight output lanes, four inputs per iteration and a contiguous 32-value scratch array for the hidden graph. The app keeps this implementation.
3. [Unrolled experiment](unrolled/kernels.csv) expanded all six iterations explicitly and narrowed index conversions. It was slower across the measured Blood SIMD sizes, with different background load. This does not isolate the effect of unrolling.
4. [Loaded rerun](loaded/kernels.csv) captured large timing spikes with the selected implementation. The main table is the subsequent repeat after builds and tests finished. Both the tiled and final runs produced identical population histories.

The packed implementation adds 768 bytes per reserved agent for transposed weights. The graph adds 324 bytes. See [decisions](../../DECISIONS.md) for storage, dependencies and the scope of each language.
