# Six-part roadmap

All six parts are written. This page was the plan for them, and is kept as the
reasoning behind each part.

Each part is four or five chapters of four to eight sessions, one lesson each, and
after each of its first four chapters a maths day; the pace is yours. A part is a body
of material, not a month: Part 1 is 25 numbered lessons, Part 2 29, Part 3 27, Part 4
32, Part 5 20 and Part 6 21, each with four maths days. Part 6 reached twenty-one
because a topic you asked for had fallen out of the plan (the last section). If a
topic is being squeezed to fit, the part gets longer. The syllabus marks 76 lessons
shader and GPU work, 72 engine, 5 testing and 1 integration.

---

## Part 1 · Vertex to pixel

**Ends with:** you can write shaders without looking things up, predict roughly
how the GPU will execute them, and you own a small Vulkan library.

Shader track: what a shader is, GLSL fluency, colour from maths, interpolation
and derivatives, built-ins, lighting from scratch, SIMT execution, occupancy and
registers, optimisation, viewport arrays, subgroups, reading assembly.

Engine track: UniqueHandle, instance and version negotiation, device selection
and feature chaining, error handling, the memory allocator, buffers and staging,
mapped memory, SPIR-V reflection, the pipeline builder, and four lessons on
rasterisation: primitive assembly, lines and points, clipping and the viewport, and
the rasterisation rules.

Maths: vector spaces, dot products and projections, probability and Monte Carlo,
signals and sampling.

---

## Part 2 · Materials and the frame

The last of the foundations. Everything after this assumes it.

- **Textures and sampling.** Descriptors in practice. Mipmaps and LOD selection,
  where Part 1's Nyquist day pays off. Anisotropic filtering.
- **Surfaces.** Tangent space and normal mapping. Why Blinn-Phong is not
  physical. Energy conservation, Fresnel, a microfacet BRDF.
- **Frames.** Swapchain, frame pacing, per-frame resource rings. Depth precision
  and reverse-Z.
- **Bindless.** Descriptor indexing and the shift away from per-draw descriptor
  sets. This is what makes everything in Parts 4 and 5 practical.

**Engine track.** Implement `Image`, `Sampler`, `DescriptorSetLayout`,
`DescriptorWriter`, `Swapchain` and `Sync` — all of which already have headers
you were given in Part 1. Extend `GraphicsPipelineBuilder` for descriptor set
layouts. Add a bindless descriptor table.

*Its headers include:* `Descriptors/BindlessTable.hpp`.

---

## Part 3 · Compute, async, and memory in earnest

- **The dispatch model.** Workgroups, shared memory, reductions and prefix sums.
  Part 1's occupancy lesson becomes something you tune rather than recite.
- **Subgroups properly.** Ballot, shuffle, clustered reductions. Wave-level
  programming as a technique rather than a curiosity.
- **Synchronisation.** Barriers, pipeline stages, access masks. Async compute on
  a second queue, and the hazards it introduces, found deliberately.
- **Memory in anger.** Sparse and virtually-allocated resources. Buffer device
  address. Residency and streaming.

**Engine track.** Multi-queue submission and per-queue command pools, extending
`Command` and `Device`. A streaming budget that decides what to evict to make
room, which mip level is worth loading, and what can never fit. Sparse binding.

*Its headers include:* `FrameGraph/RenderGraph.hpp`, `GpuMemory/Sparse.hpp`, `GpuMemory/Streaming.hpp`.

---

## Part 4 · GPU-driven rendering

Where the CPU stops deciding what to draw.

- **Indirect everything.** Draw indirect, multi-draw indirect count.
  Compute-based frustum and occlusion culling with a hierarchical depth buffer.
- **Mesh and task shaders.** The replacement for the vertex pipeline.
  Meshlet generation, culling in the task stage, and what it costs when it loses
  to the fixed-function path.
- **Visibility buffer.** Deferred materials without a fat G-buffer. Why it wins
  on bandwidth and where it hurts.
- **Rasterisation you can control.** Variable rate shading. Conservative
  rasterisation, and the coverage questions it answers that ordinary
  rasterisation cannot.

**Engine track.** A scene representation that is flat arrays and indices rather
than a pointer graph, which is the data-oriented argument from Lesson 11 applied
at scale. Indirect command generation on the GPU. A meshlet pipeline alongside
the existing `GraphicsPipelineBuilder`.

*Its headers include:* `GpuDriven/GpuScene.hpp`, `Commands/IndirectCommands.hpp`, `MeshShading/MeshPipeline.hpp`.

---

## Part 5 · Ray tracing

- **Acceleration structures.** BLAS and TLAS. Build, update, compaction. Why the
  build cost dominates dynamic scenes and what to do about it.
- **The ray tracing pipeline.** Ray generation, closest hit, any hit, miss,
  intersection. The shader binding table, which is the part everyone gets wrong.
- **Ray queries.** Inline ray tracing from a fragment or compute shader, and when
  that beats a full pipeline.
- **Hybrid.** Rasterised primary visibility with traced shadows, reflections and
  ambient occlusion. Where the seams show.

**Engine track.** Acceleration structure build, update and compaction. Shader
binding table construction, which is fiddly enough to deserve a builder of its
own. A ray tracing pipeline builder that shares the validation approach from
Lesson 21.

*Its headers include:* `RayTracing/AccelerationInputs.hpp`, `RayTracing/ShaderBindingTable.hpp`,
`RayTracing/RtPipelineBuilder.hpp`.

---

## Part 6 · Path tracing and what comes after

- **The rendering equation, properly.** Term by term, then Monte Carlo
  estimation. Importance sampling, multiple importance sampling, next event
  estimation. Part 1's probability day arrives with a job to do.
- **Making it converge.** Russian roulette. Low-discrepancy sequences. ReSTIR
  for direct and then indirect lighting.
- **Denoising.** Spatiotemporal filtering. Temporal reprojection and its failure
  modes. Where learned denoisers fit.
- **Cooperative matrix.** Tensor-core style matrix instructions from a shader,
  which is the same hardware machine learning uses, reached through Vulkan.

**Engine track.** A path tracer living inside FRG rather than beside it. A
denoiser pass. A cooperative-matrix experiment.

*Its headers include:* `PathTracing/PathTracer.hpp`, `PathTracing/Denoiser.hpp`.

---

## Beyond six parts

At that point the useful direction depends on where you have ended up. Real
candidates, all of which are a part each:

- **Validation and conformance engineering.** Golden images with tolerance,
  hunting implementation-defined behaviour on purpose, cross-vendor differences,
  building the kind of suite your employer ships. Closest of anything here to
  your day job, and deliberately left until you have enough surface to test.
- **Tile-based and mobile GPUs.** Different enough to be a separate subject:
  render passes that actually matter, bandwidth as the only currency,
  framebuffer fetch, pixel local storage.
- **Driver-side.** What a shader compiler does between SPIR-V and ISA. Register
  allocation, scheduling, why two vendors disagree about the same shader.
- **Neural rendering.** Inference in the frame. Neural radiance caching,
  upscaling, and what the hardware actually provides.

---

## About the headers, and a promise I broke

The first version of this page promised: *"What I will not do is revise a header you have already implemented against."*
On 28 September I broke that promise, and you should know exactly how.

Until then the reference engine implemented only what the tests called, and the tests never created a Vulkan object — so the
object layer had never been written by anyone. Writing it, for the reference apps, found headers that **could not be
implemented as declared**. Each change below fixes one of those; none was made for taste. If you implemented one of these
classes against the old header, this is what to change:

| Header | What changed | Why | What an existing implementation must do |
|---|---|---|---|
| `MemoryAllocator.hpp` | a real destructor and moves | its blocks are raw `VkDeviceMemory`; defaulted, it could never free them, and validation reports each at device destruction | free every block in `~MemoryAllocator()`; leave a moved-from allocator with no blocks |
| `Buffer.hpp`, `Image.hpp` | real destructors and moves; `Buffer::device_`, `Image::borrowed_` | defaulted, they could never return their memory, and a defaulted move freed it twice; the deleter's copy of the device is private to `UniqueHandle` | return the allocation in the destructor; empty the source in the moves; record the device and the borrowed flag |
| `Buffer.hpp` | `usage_`; `DeviceAddress` refuses a buffer made without `SHADER_DEVICE_ADDRESS` | Vulkan cannot be asked for a buffer's usage, and asking for the address of a buffer made without it is invalid (`VUID-VkBufferDeviceAddressInfo-buffer-02601`) — the reference engine did it until Lesson 15's tests caught it | keep `desc.usage` at creation, carry it through the moves, check it before `vkGetBufferDeviceAddress` |
| `ShaderModule.hpp` | contract: `Create` from words **refuses words that are not SPIR-V** (fewer than five words, or no magic number) | the reference passed them to the driver, which the layer reports as invalid (`VUID-VkShaderModuleCreateInfo-pCode-08737`) and a driver may crash on — found by Lesson 21's tests | two comparisons before `vkCreateShaderModule`, returning `InvalidSpirv` |
| `Image.hpp` | contract: `Create` and `Wrap` make a view **only when the usage allows one**; `View()` is null otherwise | a transfer-only image cannot have a view (`VUID-VkImageViewCreateInfo-image-04441`); the reference made one regardless until Lesson 26's tests caught it | skip `vkCreateImageView` unless the usage includes sampled, storage or an attachment use |
| `DescriptorSetLayout.hpp` | `DescriptorAllocator` counts what each pool has handed out (`setsInPool_`, `usedInPool_`) and gains `PoolCount()` | it opened a new pool only when the driver refused; lavapipe refuses nothing — measured, it gave out four sets from a pool of `maxSets` 2 — so every set came from one pool, invalid, reported by nothing | count sets and descriptors per pool; open a new one when the next set would not fit; reset the counts with the pools |
| nine object-layer headers | comments only: a `///<` on 64 setters and accessors that had none | the object-layer guard: every public function named on a page or commented where declared | nothing - no declaration changed |
| `Instance.hpp` | `callback_`, **declared first** | the messenger's user data needs storage that outlives it — and outlives the messenger and the instance too: declared last, it was freed before them, and a messenger never destroyed made `vkDestroyInstance` call a freed callback (found by a mutation run) | keep a given `debugCallback` there; nothing to change in your code — the order is the header's |
| `Instance.hpp` | contract: when validating, **also chain a `VkDebugUtilsMessengerCreateInfoEXT` into `vkCreateInstance`'s `pNext`** | a device never destroyed is reported only inside `vkDestroyInstance`, after the lasting messenger is gone: measured, that leak counted zero errors; with the chained create info it is reported | chain one after your own structures, from the same settings as the lasting messenger |
| `Device.hpp` | `properties_`; `DeviceFeatures::descriptorIndexing` and `SetDescriptorIndexing`; your Vulkan 1.1/1.2/1.3 feature structures merged, not refused | `Properties()` returned a reference to nothing; a bindless table's features, `vulkanMemoryModel` and `maintenance4` could not be enabled at all | store the properties; merge a caller's 1.1/1.2/1.3 structure into your own |
| `Result.hpp` | `ErrorCode::Timeout` | a wait's timeout is neither success nor an error, and no code existed for it | return it from `Fence::Wait` and the timeline waits, unlogged |
| `Sync.hpp`, `Pipeline.hpp` | `device_` in `Fence`, `Semaphore`, `TimelineSemaphore`, `PipelineCache` | waiting, signalling and saving need the device; the deleter's copy is private | record it at creation |
| `BindlessTable.hpp` | `Layout()`, `layout_`, `device_` | without its layout no pipeline could use the table, and a set may not be updated once its layout is gone | own the layout; expose it |
| `Swapchain.hpp` | `Create` and `SwapchainBuilder::Build` take a `MemoryAllocator&`; a real destructor; the depth image optional; frame slots own a `CommandPool`; `allocator_`, `surface_`, `desc_` and a private `Build` | the depth image needs an allocator; `Swapchain` could not be constructed (`Image` has no public default); the raw pools were never destroyed; `Recreate` needs the surface and the description | pass the allocator; wait for the device in the destructor; share one build path between `Create` and `Recreate` |
| `GraphicsPipelineBuilder.hpp` | `ShaderStageDesc::specialization` and `flags`; `SetSpecialization` on both builders; `AddStageFlags`; the assembly keeps `specializations` | Lesson 99's specialization constants and Lesson 153's workgroup size could not reach a pipeline | point each stage's `pSpecializationInfo` at its specialization |

Contracts corrected in the same week, with no change of signature: `SpirvReflection.hpp` (what `ReflectSpirv` must extract),
`Swapchain.hpp` (reset the frame's fence after a successful acquire, not before), the reflection builders (what they can
make without a device). The engine's headers now cover all six parts.

Changed since, in November: every header moved into its module's folder (`include/<Module>/X.hpp`, included as
`<Module/X.hpp>`), so every include changed; `ExternalMemory.hpp` gained Windows sharing for Lesson 79
(`ExportMemoryWin32`, `ImportMemoryWin32`, `ExportedMemory::win32Handle`, and a handle type for `AllocateExportable`,
OPAQUE_FD by default); `LayerTools.hpp` gained `LayerListener` for Lesson 109, which hands on each layer message's ID.

## All six parts are written

Every part now exists, written against what the parts before it made hard. The request that shaped the later parts still
stands: tell me what ran long and what clicked instantly, and the lessons get revised against that rather than against my
imagination. A hint too vague wastes an hour; one too revealing steals the exercise — I cannot tell which I have written
until you fail a test and read one.

## The high end, and where it sits

You asked about the advanced material specifically, so here is where each piece
lands and why it is not earlier.

**Ray tracing** is Part 5 rather than Part 2 because a path tracer you do not
understand is a black box that produces noise. The rendering equation, Monte
Carlo estimation and importance sampling have to come before the path tracer
(they are Part 6's first chapter), and those rest on the probability day in Part 1. Hardware ray tracing on top of that is mostly
API surface, and it is the understanding underneath that is scarce.

**Conservative rasterisation** is Part 4, Lesson 103, in the chapter on controlling
rasterisation. Its real uses — voxelisation for global illumination, coverage
queries, collision detection — all need you to already have the thing being
voxelised or tested, which by then you do. (An earlier draft of this page put it
in Part 6; the syllabus moved it and this page was not updated until later.)

**Mesh and task shaders** are Part 4, Lessons 89 to 92, after the culling work
of chapter 1. They replace the vertex pipeline, so the exercise is only meaningful
once you have felt what the vertex pipeline costs — and Lesson 92 measures when
they lose to it.

**Total internal reflection**, with refraction and caustics, is **Lesson 143**, in
Part 6 chapter 2, with next event estimation (Lesson 140). An earlier draft of this page put it
in Part 5 chapter 3; that chapter became ray queries, and the topic fell out of the
plan without anyone deciding it should, until the roadmap was checked against
the syllabus. It sits where it does because caustics are exactly where a path
tracer's light sampling struggles: light that reaches a surface only through
glass or water cannot be found by aiming at the light. Snell's law, the critical
angle, Fresnel at a dielectric boundary, and why a path tracer renders the
caustic a rasteriser cannot. Adding it renumbered the lessons after it; nothing
already written referred to them.

