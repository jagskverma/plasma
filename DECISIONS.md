# Implementation decisions and audit

## Product

The application uses Blood for simulation, control state, numerical kernels on CPU, rendering, events, filesystem access, JSON, profiling and direct native API bindings. Software drawing uses a reusable bitmap at logical window resolution. The early Retina-sized NSImage draw path spent much of each frame in drawing. The profile in results/pilot retains those earlier samples. The new path trades some Retina text sharpness for lower submission cost.

- **force.metal** is the one production source exception. Blood 0.0.25 targets native CPU code and WebAssembly. Its gpu package provides host primitives and a simulator rather than a Metal compute code generator. A CPU-only design would remove the requested acceleration. The separate Metal Shading Language file follows Blood's own UI shader convention. It computes periodic forces and integration with one output per thread. The app copies it to Contents/Resources, compiles it through Metal at startup and falls back to Blood parallel SIMD if device initialization or dispatch fails. No build-time shader compiler or network is needed. The shader must stay synchronized with plasma.blood.
- **mac.blood, gpu.blood, package.blood** call Apple's AppKit, CoreGraphics, Foundation, Objective-C runtime and Metal APIs directly. Blood's bundled UI package uses a platform shell and shaders of its own. Direct calls avoid a separate native bridge and let the app control its pixel buffers. This choice ties the build to modern macOS. No Objective-C or C helper is shipped. macOS supplies the system libraries.
- The previous server, browser UI, Objective-C bridge, Python wrapper, shell launcher and Makefile were retired. The native app replaces the server on 7815. The explorer on port 7814 is independent. Presets keep the same versioned JSON format. The native app uses a single file instead of a browser file picker.

## Comparison exceptions

Only the study target needs these sources. A translation to Blood would eliminate the requested comparisons. The smallest practical entry point for each runtime accepts the fixture or typed slices, implements one step and returns the output. There is no non-Blood fixture generation, run scheduling, timing, validation, aggregation or chart code.

| Files under bench/kernels | Limitation, decision and implications |
|---|---|
| reference.c, reference.cpp | C and C++ comparison requires their compilers. Share the scalar source and compile it once as C and once as C++20 with separate exported names. This removes algorithm drift. It does not represent an independently tuned C++ solver. Requires Clang and Clang++ for the native study. |
| reference.rs | Compare Rust's optimized scalar kernel. Only ABI slice construction is unsafe. Indexing uses checked slices. Requires rustc, no crates or Cargo. |
| metal.cpp | A matched C++ Metal comparison requires a C++ caller. It uses Apple's runtime from C++ and the same force.metal text, math mode, threadgroup width, copies, completion wait and grid algorithm. Avoids a separate metal-cpp dependency. Built only when the study sees a Metal device. |
| pairs.py | Standard-library Python uses struct rounding after arithmetic to implement binary32. Native Python floats are double precision. This incurs overhead. No third-party modules. |
| numpy_pairs.py | NumPy's vectorized pair matrices test array operations that the scalar Python version lacks. Uses float32 and ordered accumulation. Requires NumPy and O(n²) temporaries, so the process comparison is limited to 1k. |
| pairs.js | Node runs the JavaScript comparison using Float32Array and Math.fround. WebAssembly would test a different execution model. Requires Node for the process comparison. |
| mps.py | PyTorch provides its MPS tensor operators through the Python API. The isolated step uses those operators and synchronizes by reading its result back. Requires an MPS-enabled PyTorch environment and an accessible GPU. Enabled by MPS_PYTHON. |
| pairs.wgsl, webgpu.js | WebGPU consumes WGSL. Deno's JavaScript API supplies a minimal compute entry point and a mapped readback. Using the Metal shader directly would bypass WebGPU. Requires Deno with WebGPU and read access restricted to the fixture and shader. No web server or downloads. |

## Toolchain and execution paths

- ship.blood invokes Blood for app, study and test targets. It writes the macOS bundle and uses the system ditto and zip utilities for archives. These package files only. The generated Info.plist is app metadata. The compiled bundle contains Plasma, Info.plist and force.metal.
- bench/native.blood invokes the comparison compilers and uses dlopen and dlsym for libraries in build. This is the sole reason the manifest entry is study.main. The desktop build selects desktop.main explicitly. The two paths use one Blood package. The app has no runtime dependency on any benchmark artifact.
- bench/cold.blood controls child processes and validates the full state. bench/report.blood produces CSV and SVG in Blood. File formats are data, with no embedded scripts. The native study reads Darwin getrusage and proc_pid_rusage v6. The release tests are in desktop.blood and world.blood.
- The source archive excludes build outputs, caches, interpreters and compiler installations. The local Rust toolchain was installed under build/rust from the official distribution with its manifest hashes checked. Rebuild elsewhere with rustc on PATH or RUSTC set. No global Rust installation was made.
- The dependency audit of the packaged executable found only AppKit, Foundation, CoreGraphics, Metal, CoreFoundation, libSystem and libobjc. The product has no server, package manager or background benchmark worker.

## Matched CPU study

The Blood harness in bench/matched.blood, bench/paired.blood and bench/match_report.blood controls compilation, fixtures, worker dispatch, checks, sampling and reporting. It calls the product kernels through Blood C ABI exports with the same call boundaries as the comparison libraries. The desktop build needs none of those libraries.

- bench/kernels/matched.c includes reference.c and builds separately as C17 and C++20. bench/kernels/matched.rs includes reference.rs and builds as a Rust dynamic library. Blood wrappers around one Blood solver would only compare call overhead. These separate ports execute the actual numerical work in each target language. Shared C and C++ source limits implementation drift and does not test independent C++ tuning.
- Explicit Arm NEON intrinsics match Blood's four-lane operations and scalar tails. Automatic vectorization alone would leave lane width and reduction order uncontrolled. This limits the matched study to Apple Silicon with Clang, Clang++ and rustc. Release builds use optimization level 3 and disable Clang FP contraction. Separate native thread pools would vary scheduling and startup costs. A shared Blood pool isolates kernel differences and cannot compare language threading runtimes.

## README media

The Orbitals animation uses the default Blood simulation and display.blood rasterizer. A temporary Blood capture build saved every third tick as a PNG via AppKit. results/orbitals.gif covers ticks 76 through 325 at 20 fps. FFmpeg scaled the frames to 690 × 460 and encoded the 48-color GIF. Blood has no GIF encoder in this project. Implementing palette quantization and compression for a documentation asset would add unnecessary code. FFmpeg is only needed to re-encode the animation. The app, tests and benchmark reports do not use it. bench/figures.blood generates both SVG figures directly from the matched summary.

A temporary Blood capture build also used play.blood and life.blood to record results/tide.gif and results/reef.gif. Tide uses the 100k preset with a scripted size-96, force-5 brush switching from vortex to pull to push. It samples every fourth tick from 85 through 353 at 15 fps. Reef samples every twelfth tick from 1 through 1189 at 20 fps for 4× playback. FFmpeg scaled and encoded these GIFs using the same offline workflow. The performance runs use a separate size-64 vortex and do not include recording.

## Direct interaction and Living Reef

play.blood handles brushes, the camera and density-dependent drawing. life.blood owns the separate ecological model, rendering, controls and census. desktop.blood dispatches native input and the profile modes. mac.blood and package.blood add direct AppKit cursor and scroll bindings. The existing parallel SIMD solver runs the 100k preset. The shorter radius limits neighbor work. Fixed-size particle slots preserve species assignment during painting. The reef instead tracks up to 3,000 individual organisms and reuses dead slots. Its sequential updates allow one hunter to consume a particular grazer once. Each food cell indexes one grazer per tick to keep lookup cost bounded. No new language, bridge or runtime dependency was added.

## Evolution

evolution.blood owns the simulation, genome inheritance and recurrent controller. evo_ui.blood handles the inspector, rendering, input and film capture through the existing native bindings. The product has no new language or runtime dependency. The previous shader remains optional for the particle scenes. Evolution runs on CPU. The demo uses a fixed-size arena to bound storage. Sensing reads one snapshot. Feeding, contact and division resolve in rotating slot order, so competition is order dependent. The grid assigns one possible contact per organism in its cell. Energy loss, finite lifespan, local food, available actions and the placement of offspring are designed constraints.

bench/evolution.blood and bench/brain.blood run the experiments in Blood. bench/kernels/brain.c compiles as C17 and C++20, and bench/kernels/brain.rs compiles as Rust. These isolated dynamic libraries measure the same decision workload with other compilers. Calling a shared Blood numerical function from wrappers would defeat that comparison. Only the brains command requires Clang, Clang++ and rustc. The test harness loads them through the existing study executable. The desktop bundle excludes them.

The optional evo-film command writes PNGs via AppKit. As with the other README animations, FFmpeg supplies the GIF encoder for results/evolution/mirror.gif. Blood provides the two simulation runs and the renderer. No GIF encoder ships with Plasma.

## Evolving neural wiring

topology.blood uses a feedforward hidden graph on top of the recurrent direct network. Ordered node indices rule out cycles within the same tick. Prior outputs still feed back on the next tick. Each added unit gets four input slots and one action destination. Removing the last unit preserves valid references. The cap of eight hidden units bounds time and storage. A separate seeded random stream controls graph mutation. No survival bonus or metabolic cost is assigned for carrying more units.

The controller retains the original row-major genome for reproducible mutation and a transposed cache for SIMD. Birth and slot compaction must maintain both. Repack after replacing weights directly. Each reserved slot uses 768 extra bytes for cached weights and 324 bytes for graph storage, including unused capacity. At 2,048 slots this adds 2,236,416 bytes before allocator overhead.

bench/top_compare.blood and bench/selection.blood perform the timing, validation, environment trials and reporting in Blood. bench/kernels/topology.c builds in both C17 and C++20 modes. bench/kernels/topology.rs uses Rust. These isolated comparison kernels call their respective original brain kernels for the fixed scalar case and use Arm NEON intrinsics for optimized evaluation. Blood wrappers around one shared implementation would measure wrapper cost. Independent compiler output is the point of the comparison. The study needs Apple Silicon, Clang, Clang++ and Rust. The desktop app loads none of these libraries. The existing Metal shader remains the only product source outside Blood.

## Neural README illustrations

A temporary Blood build recorded the app's field and inspector for results/evolution/fixed.gif and results/topology/wiring.gif. Both show samples every 50 ticks from tick 0 through 6,000. The fixed run used seed 709. For seed 1201 the capture build recorded parent IDs, picked an individual with the maximum hidden count at tick 6,000, then replayed the same seed and selected the latest born ancestor at each sample. The capture checked each selected ID. The film shows this chosen family and does not estimate typical network size. FFmpeg cropped and placed the two native views together and encoded the GIFs at 12 fps, using the same documentation-only dependency described above.

bench/neural_charts.blood generates the controller and simulation SVGs directly from results/topology/kernels.csv and trials.csv. Use the study's neural-charts command for a chart-only rebuild. The topology command also refreshes the figures after timing.
