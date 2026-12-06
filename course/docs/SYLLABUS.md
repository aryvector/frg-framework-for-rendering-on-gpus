# Syllabus

Every lesson in all six parts, named and sequenced. All six parts are written.

Part 1 is 25 numbered lessons, Part 2 29, Part 3 27, Part 4 32, Part 5 20 and Part 6
21, each with four maths days, because a part runs to the length its material needs.
The tables mark 76 lessons S, 72 E, 5 T and 1 I. Every part names an application
milestone you can build using your own library, because a library nothing uses is a
library whose mistakes you never find.

Tracks: **S** shader and GPU · **E** engine · **T** testing, meaning you write the
tests · **I** integration, meaning you build something with what both tracks produced.

---

## Part 1 · Vertex to pixel

**You end able to:** write shaders without looking things up, predict roughly how the GPU executes them, and own a small Vulkan library.

**App milestone:** `frginfo` — a device capability reporter. No window and no
rendering, because Part 1's engine cannot present yet. It enumerates devices,
applies your selection policy, prints why each candidate was accepted or
rejected, reports limits and subgroup support, allocates from your allocator and
prints the fragmentation, and reflects a SPIR-V module to list its interface.
Roughly the tool you reach for first when a bug report says "it does not work on
my machine", and every part of it is something you wrote.

### Chapter 1 — Foundations

| # | Lesson | Track |
|---|---|---|
| 01 | UniqueHandle — owning a Vulkan handle | E |
| 02 | What a shader actually is | S |
| 03 | GLSL fluency | S |
| 04 | Colour from maths | S |
| 05 | The log and the instance | E |

### Chapter 2 — Interpolation and light

| # | Lesson | Track |
|---|---|---|
| 06 | Device selection and feature chaining | E |
| 07 | Interpolation and derivatives | S |
| 08 | Built-ins you use daily | S |
| 09 | Lighting from scratch | S |
| 10 | Errors and the command line | E |

### Chapter 3 — The execution model

| # | Lesson | Track |
|---|---|---|
| 11 | The memory allocator | E |
| 12 | SIMT execution | S |
| 13 | Occupancy and registers | S |
| 14 | Shader optimisation | S |
| 15 | Buffers and staging | E |
| 16 | Mapped memory: coherent or not | E |

### Chapter 4 — Weird corners

| # | Lesson | Track |
|---|---|---|
| 17 | SPIR-V reflection | E |
| 18 | Viewport arrays | S |
| 19 | Subgroup operations | S |
| 20 | Reading shader assembly | S |
| 21 | Shaders and the pipeline builder | E |

### Chapter 5 — Rasterisation in detail

| # | Lesson | Track |
|---|---|---|
| 22 | Primitive assembly and topology | E |
| 23 | Lines, points and polygon mode | E |
| 24 | Clipping, depth clamp and the viewport | E |
| 25 | Rasterisation rules, sample locations and depth bias | E |

**Maths days:** vector spaces · dot products and projections · probability and Monte Carlo · signals and sampling

---

## Part 2 · Materials and the frame

**You end able to:** render a textured, normal-mapped, physically-lit scene through your own swapchain every frame.

**App milestone:** a model viewer: load a mesh, texture it, light it, orbit it.

### Chapter 1 — Sampling

| # | Lesson | Track |
|---|---|---|
| 26 | Images, samplers and layouts | E |
| 27 | Texture coordinates and addressing | S |
| 28 | Samplers and filtering | S |
| 29 | Mipmaps and LOD selection | S |
| 30 | Descriptors in practice | E |

### Chapter 2 — Surfaces

| # | Lesson | Track |
|---|---|---|
| 31 | Descriptor writing and update | E |
| 32 | Push descriptors, dynamic offsets and descriptor copies | E |
| 33 | Tangent space and normal mapping | S |
| 34 | Parallax and height mapping | S |
| 35 | Why Blinn-Phong is not physical | S |
| 36 | The swapchain | E |

### Chapter 3 — Physical shading

| # | Lesson | Track |
|---|---|---|
| 37 | Frame pacing and resource rings | E |
| 38 | Energy conservation and Fresnel | S |
| 39 | A microfacet BRDF | S |
| 40 | Image-based lighting | S |
| 41 | Bindless descriptor indexing | E |

### Chapter 4 — Depth and order

| # | Lesson | Track |
|---|---|---|
| 42 | The bindless table | E |
| 43 | Depth precision and reverse-Z | S |
| 44 | Transparency and sort order | S |
| 45 | Multisampling and resolve | E |
| 46 | Gamma and colour spaces | S |
| 47 | Pipeline caching | E |

### Chapter 5 — Images and formats

| # | Lesson | Track |
|---|---|---|
| 48 | Image types in use | E |
| 49 | Formats and their rules | E |
| 50 | Format support: ask before you use | E |
| 51 | Compressed formats | E |
| 52 | Testing: ask before you test | T |
| 53 | Testing: checking results | T |
| 54 | Testing: sweeps and edge cases | T |

**Maths days:** solid angles and hemisphere integrals · interpolation and continuity · colour science · floating-point precision

---

## Part 3 · Compute, async, and memory in earnest

**You end able to:** write compute shaders you can tune rather than guess at, and reason about synchronisation instead of adding barriers until it works.

**App milestone:** a post-processing chain: tonemap, bloom, and a compute-driven effect.

### Chapter 1 — Dispatch

| # | Lesson | Track |
|---|---|---|
| 55 | Compute pipelines | E |
| 56 | The dispatch model | S |
| 57 | Workgroups and shared memory | S |
| 58 | Reductions and prefix sums | S |
| 59 | Multi-queue submission | E |

### Chapter 2 — Wave-level

| # | Lesson | Track |
|---|---|---|
| 60 | Command pools per thread | E |
| 61 | Secondary command buffers and inherited queries | E |
| 62 | Subgroups as a technique | S |
| 63 | Ballot, shuffle, clustered | S |
| 64 | Wave-level algorithms | S |
| 65 | The render graph, part one | E |

### Chapter 3 — Synchronisation

| # | Lesson | Track |
|---|---|---|
| 66 | The render graph, part two | E |
| 67 | Render passes and subpasses | E |
| 68 | Barriers, stages, access masks | S |
| 69 | Events and split barriers | E |
| 70 | Async compute and its hazards | S |
| 71 | Finding a race on purpose | S |
| 72 | Testing: stress and hazards | T |
| 73 | Sparse resources | E |

### Chapter 4 — Memory

| # | Lesson | Track |
|---|---|---|
| 74 | The streaming allocator | E |
| 75 | Buffer device address | S |
| 76 | Residency and streaming | S |
| 77 | Bandwidth as the limit | S |
| 78 | Robustness and null descriptors | E |
| 79 | External memory and semaphores | E |
| 80 | Timestamp queries | E |
| 81 | Occlusion and pipeline statistics queries | E |

**Maths days:** convolution and filter design · separable filters · numerical stability in accumulation · linear systems

---

## Part 4 · GPU-driven rendering

**You end able to:** move the decision of what to draw onto the GPU, and know when the fixed-function path still wins.

**App milestone:** a scene renderer that culls and submits itself, with no per-object CPU work.

### Chapter 1 — Indirect

| # | Lesson | Track |
|---|---|---|
| 82 | Indirect command buffers | E |
| 83 | Draw indirect and multi-draw | S |
| 84 | Conditional rendering | E |
| 85 | Compute frustum culling | S |
| 86 | Hierarchical depth and occlusion | S |
| 87 | Transform feedback | E |
| 88 | The GPU scene representation | E |

### Chapter 2 — Meshlets

| # | Lesson | Track |
|---|---|---|
| 89 | The meshlet pipeline builder | E |
| 90 | Mesh and task shaders | S |
| 91 | Meshlet generation and culling | S |
| 92 | When mesh shaders lose | S |
| 93 | Indirect command generation | E |

### Chapter 3 — Deferred materials

| # | Lesson | Track |
|---|---|---|
| 94 | Render target management | E |
| 95 | The visibility buffer | S |
| 96 | Deferred texturing | S |
| 97 | Bandwidth compared with a G-buffer | S |
| 98 | Multi-pass orchestration | E |

### Chapter 4 — Controlling rasterisation

| # | Lesson | Track |
|---|---|---|
| 99 | Pipeline variants and permutations | E |
| 100 | Dynamic state | E |
| 101 | Shader objects and pipeline libraries | E |
| 102 | Variable rate shading | S |
| 103 | Conservative rasterisation | S |
| 104 | Conservative rasterisation, enabled | E |
| 105 | Coverage and sample masks | S |
| 106 | Scene update and dirty tracking | E |

### Chapter 5 — Making it verifiable

| # | Lesson | Track |
|---|---|---|
| 107 | Debugging work the CPU never issued | S |
| 108 | Device lost, device fault and debug labels | E |
| 109 | The validation layer's other tools | E |
| 110 | Measuring what the CPU stopped doing | E |
| 111 | GPU sorting and batching after culling | S |
| 112 | Verifying GPU-driven results | S |
| 113 | Testing: from the spec to a test | T |

**Maths days:** frustum and plane geometry · bounding volumes · spatial hierarchies · sampling statistics for coverage

---

## Part 5 · Ray tracing

**You end able to:** build and maintain acceleration structures, write every ray tracing shader stage, and mix tracing with rasterisation.

**App milestone:** a hybrid renderer: rasterised primary visibility, traced shadows and reflections.

### Chapter 1 — Structures

| # | Lesson | Track |
|---|---|---|
| 114 | Acceleration structure basics | E |
| 115 | BLAS and TLAS | S |
| 116 | Build, update, compaction | S |
| 117 | When build cost dominates | S |
| 118 | AS memory management | E |

### Chapter 2 — The pipeline

| # | Lesson | Track |
|---|---|---|
| 119 | The ray tracing pipeline builder | E |
| 120 | Ray generation and miss | S |
| 121 | Closest hit and any hit | S |
| 122 | Intersection shaders | S |
| 123 | The shader binding table | E |

### Chapter 3 — Inline

| # | Lesson | Track |
|---|---|---|
| 124 | Hit records for a scene | E |
| 125 | Ray queries from a fragment shader | S |
| 126 | Ray queries from a compute shader | S |
| 127 | When inline beats a pipeline | S |
| 128 | Hybrid pass orchestration | E |

### Chapter 4 — Hybrid

| # | Lesson | Track |
|---|---|---|
| 129 | Traced shadow integration | E |
| 130 | Traced reflections | S |
| 131 | Traced ambient occlusion | S |
| 132 | Where the seams show | S |
| 133 | Performance of tracing | E |

**Maths days:** ray-geometry intersection derived · BVH construction and SAH · importance sampling revisited · variance

---

## Part 6 · Path tracing and what comes after

**You end able to:** implement a path tracer that converges, understand why it converges, and denoise what remains.

**App milestone:** a path tracer inside FRG, with a denoiser, that you can point at a scene.

### Chapter 1 — The equation

| # | Lesson | Track |
|---|---|---|
| 134 | Path tracer scaffolding | E |
| 135 | The rendering equation term by term | S |
| 136 | Monte Carlo estimation | S |
| 137 | Importance sampling in practice | S |
| 138 | Accumulation buffers | E |

### Chapter 2 — Convergence

| # | Lesson | Track |
|---|---|---|
| 139 | Random numbers per pixel | E |
| 140 | Next event estimation | S |
| 141 | Multiple importance sampling | S |
| 142 | Russian roulette | S |
| 143 | Refraction, total internal reflection and caustics | S |
| 144 | Low-discrepancy sequences | E |

### Chapter 3 — Reuse

| # | Lesson | Track |
|---|---|---|
| 145 | Reservoir storage | E |
| 146 | ReSTIR for direct light | S |
| 147 | Reprojection and its failures | S |
| 148 | Temporal and spatial reuse | S |
| 149 | Reservoir validation | E |

### Chapter 4 — Indirect reuse, denoising, and beyond

| # | Lesson | Track |
|---|---|---|
| 150 | ReSTIR for indirect light | S |
| 151 | The denoiser pass | E |
| 152 | Spatiotemporal filtering | S |
| 153 | Cooperative matrices from a shader | S |
| 154 | Capstone integration | I |

**Maths days:** measure and integration over the sphere · variance reduction proved · reservoir sampling · error analysis

---

## After six parts

Each is a part in its own right.

**Validation and conformance engineering.** Golden images with tolerance,
hunting implementation-defined behaviour on purpose, cross-vendor differences,
building the kind of suite your employer ships. Closest of anything here to your
day job, and deliberately last: it needs a renderer worth testing.

**Tile-based and mobile GPUs.** Different enough to be a separate subject. Render
passes that genuinely matter, bandwidth as the only currency, framebuffer fetch,
pixel local storage.

**The driver side.** What a shader compiler does between SPIR-V and ISA. Register
allocation, instruction scheduling, why two vendors disagree about one shader.

**Neural rendering.** Inference inside the frame. Radiance caching, upscaling,
and what the hardware actually provides underneath.

## How lessons are built

Most lessons open with a warm-up, a fixit: a program with a bug in it. Each chapter ends
with a review page.

**Shader lessons** (24, in Parts 1 and 2) are checked by a `.spec` that renders your
shader headless and checks both the image and the compiled SPIR-V, so the method is
checked as well as the picture. Lessons 02 to 08 build a shader step by step, then end
with "Your turn": a new shader, no lines given, judged by a spec of its own. From Lesson
09, Part 3 is "Work it out": the maths whole, questions answered with a number and
checked on the page, then a shader asked for with its edge cases named and no lines
given. The answers wait behind press-and-hold.

**Engine lessons** give you the header stating the contract and the tests that act as
the specification; a failing test says why it matters and gives a hint. Each build step
says the job (what the code must do: its inputs, its result, its failures), the idea, a
figure where there is logic to picture, the rules the code must obey with the reason
for each, and what the tests check. When you are stuck, a hint, the pseudocode and my
code wait behind press-and-hold, each on its own; then what you see now. No lines are
dictated outside the held parts.

**Testing lessons** have the same shape, and the code you write is tests: `JudgeTests`
runs them against the correct code and against planted bugs.

**App lessons** (from Part 3) are assignments from scratch: each lesson has two apps,
`Apps/NNa/` and `Apps/NNb/`, and for each you write the app and every shader in its
`Source/` folder. `RunApps` judges them in five stages (the engine builds, the app builds,
the shader's method, the run, the image).

**Maths days** are full days, deliberately broader than graphics, with worked
proofs and problems.

## What writing these actually costs

Written when only Part 1 existed: "Part 1 is twenty lessons, 91 engine tests
verified in both directions, and eight shader specs each rendered and checked
against a correct and an incorrect shader. It took a full working session to
produce. Parts 2 to 6 at the same standard is roughly a hundred lessons, four
hundred and fifty tests, forty specs and eight new headers."

What it came to: 154 lessons, 1325 engine tests, 41 shader specs, 51 app
assignments, 101 headers and 24 maths days. The hints and the spiral callbacks are
only right if they name things that actually gave you trouble, so tell me what ran
long and what clicked instantly.
