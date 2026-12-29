# Evolution on Apple M5

**What emerged?** Populations in banded habitats became dependent on directional food information. No rule tells a creature to follow a gradient. The controller starts with random connections and receives local readings. Organisms that leave descendants pass on their weights, subject to mutation.

**Left** shows normal sensory input. **Right** swaps only the left and right food readings after 6,000 ticks. Both sides replay seed 709. The first frames are identical.

![After a common start, the left population stays close to food bands and the right one disperses and dies out](mirror.gif)

## Intervention with reproduction enabled

| Seed | Alive at switch | Normal after 480 ticks | Mirrored after 480 ticks |
|---:|---:|---:|---:|
| 709 | 319 | 318 | 0 |
| 911 | 300 | 322 | 82 |
| 1201 | 355 | 376 | 149 |
| 1597 | 333 | 350 | 22 |
| 2027 | 314 | 343 | 87 |

Only seed 709 went extinct in this window. The population fell relative to its paired control in every case. At the switch the five runs had 2–9 surviving founder families out of 512. Food bands cover a quarter of the world. They held 1,132 of 1,621 living organisms. [Branch logs](branches.csv)

## Fresh-world tests

Sample 256 genomes from each pool and place them in the same fresh world for 200 ticks with births disabled. Each starts with seven units of energy. The table gives the mean final energy per starting organism, counting deaths as zero and weighting each seed equally.

| Controller or intervention | Uniform growth | Banded growth |
|---|---:|---:|
| Random founders | 7.68 | 3.38 |
| Descendants after 6,000 ticks | 14.64 | 9.75 |
| Descendants with external senses off | 14.63 | 4.78 |
| Descendants with horizontal food readings reversed | 13.18 | 2.31 |
| Descendants with recurrent inputs off | 12.38 | 7.88 |
| Separate population evolved with mutation off | 14.20 | 9.29 |

In uniform food, the mean speed rose from 2.23 to 2.89 world units per tick. Turning off external readings made little difference to average energy. In bands, evolved organisms moved slightly slower than founders and collected much more food. In the uniform randomized-offspring control, the final pool retained about 10.11 units on average. Inherited controllers did better in all five seeds.

**Limits.** Selection among the initial random brains explains much of the result. Mutation-free populations also did well. This experiment does not demonstrate intentional communication, cooperation, learning within a lifetime or new species. The environment, energy costs and available actions were designed. Five seeds and one orientation of food bands limit generalization.

[Paired assays](assays.csv) · [Movement and interventions](movement.csv) · [Uniform lineage histories](lineages.csv) · [Protocol](../../BENCHMARK.md)

## Performance

Full single-thread Blood simulation, including sensing, neural decisions, resource use, interactions and population turnover. Populations change during timing, especially in the largest run.

| Initial agents | Mean live agents | Final agents | Median tick | p95 tick | Million agent updates/s |
|---:|---:|---:|---:|---:|---:|
| 512 | 565 | 505 | 0.055 ms | 0.060 ms | 9.62 |
| 2,048 | 1,269 | 523 | 0.114 ms | 0.200 ms | 9.50 |
| 8,192 | 2,776 | 596 | 0.277 ms | 1.261 ms | 5.97 |

The packaged native interface averaged 4.02 ms per submission with a p95 of 4.24 ms and p99 of 4.55 ms in a separate 300-frame run. This measured an already evolved population of roughly 300 organisms with the inspector visible.

**Controller only.** Median milliseconds per fixed-size batch. Lower is faster.

| Controllers | Blood | C | C++ | Rust |
|---:|---:|---:|---:|---:|
| 512 | 0.0312 | 0.0126 | 0.0126 | 0.0214 |
| 2,048 | 0.1246 | 0.0508 | 0.0508 | 0.0858 |
| 8,192 | 0.5000 | 0.2031 | 0.2036 | 0.3449 |

C and C++ share kernel source. The four implementations agreed on the tested inputs. These are separate workloads from the 100k particle benchmark.

[Tick data](ticks.csv) · [Tick summary](performance.csv) · [Controller samples](brains-raw.csv) · [Controller summary](brains.csv) · [Frame data](frames.csv) · [App screenshot](preview.png)
