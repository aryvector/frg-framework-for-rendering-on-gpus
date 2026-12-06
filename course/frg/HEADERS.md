# FRG headers

All 101 of them, shipped once, in 21 module folders. Lessons say which you work on when; nothing new
arrives in `include/` after this. "First tested in" is the first lesson whose tests include the header.

## How they are laid out

Each header sits in its module's folder under `include/`, and is included by that path:

```cpp
#include <RayTracing/ShadowRays.hpp>   // one header
#include <RayTracing.hpp>              // the whole module: every header in include/RayTracing/
#include <Frg.hpp>                     // every module
```

A compute app that writes a storage image, as an example of which header holds what:

```cpp
#include <Framework/App.hpp>                     // App, Frame, TargetImage; it brings Common/Std.hpp
#include <Shaders/ShaderModule.hpp>              // LoadShaderCode: GLSL or SPIR-V from a file
#include <Shaders/SpirvReflection.hpp>           // ReflectSpirv: the workgroup size and the bindings, from the code
#include <Pipelines/GraphicsPipelineBuilder.hpp> // ComputePipelineBuilder lives here too
#include <Pipelines/Compute.hpp>                 // DispatchFor, ValidateDispatch
#include <Descriptors/DescriptorSetLayout.hpp>   // DescriptorSetLayoutBuilder, DescriptorAllocator, the writes
#include <Resources/Image.hpp>                   // ImageBuilder, TransitionImage
#include <Sync/Sync.hpp>                         // RecordMemoryBarrier, RecordBufferBarrier
```

The modules: Commands, Common, Core, Debug, Descriptors, Devices, Formats, FrameGraph, Framework, GpuDriven, GpuMemory, MeshShading, PathTracing, Pipelines, Presentation, Profiling, Rasterizer, RayTracing, Resources, Shaders and Sync. A module's umbrella (`include/RayTracing.hpp`) sits beside its folder, not inside it, so
`Formats/Formats.hpp` stays the one header named Formats. The umbrellas and `Frg.hpp` are generated from the folders.

| Header | What it owns | First tested in | Depends on |
|---|---|---|---|
| `Commands/Command.hpp` | Command pools, command buffers, and one-off submissions | Lesson 15 | Core/Log.hpp, Core/Result.hpp, Core/UniqueHandle.hpp |
| `Commands/CommandPoolSet.hpp` | One command pool per thread, per frame | Lesson 60 | Commands/Command.hpp, Core/Result.hpp |
| `Commands/ConditionalRendering.hpp` | Commands the GPU skips or runs by a 32-bit value in a buffer (VK_EXT_conditional_rendering): what the device supports, the rules of the value's place, the commands themselves, and the value written on the GPU from an occlusion query, so a draw depends on what the GPU saw without the CPU reading anything | Lesson 84 | Core/Result.hpp |
| `Commands/IndirectCommands.hpp` | Draws whose parameters are read from a buffer: what the device allows, the rules of a call, the commands the layer's default checks cannot see, and a set of commands that identify themselves | Lesson 82 | — |
| `Commands/Recording.hpp` | Optional one-command helpers: push constants from a typed value, clears, a blit, a resolve, a buffer fill and a buffer update. Each records exactly one vkCmd... command, named in its comment, after checking the rules that command has and that the helper can see | Lesson 15 | Core/Log.hpp |
| `Commands/Secondary.hpp` | Secondary command buffers: what one inherits from the primary that runs it, beginning one, the checks before vkCmdExecuteCommands, and the call | Lesson 61 | Commands/Command.hpp, Core/Result.hpp |
| `Common/Colour.hpp` | Colours by name, and the conversions every app needs. Shipped ready-made: no lesson writes it | Lesson 37 | glm/glm.hpp |
| `Common/CpuRandom.hpp` | A small, fast, repeatable random number generator for the CPU side of an app (PCG32, by M. E. O'Neill). Shipped ready-made: no lesson writes it. The GPU side has its own (PathTracing/Random.hpp, Lesson 139) | — | — |
| `Common/Maths.hpp` | Vectors, matrices and the camera transforms, on glm (frg/third_party/glm, MIT licence). Shipped ready-made: no lesson writes it | — | glm/glm.hpp |
| `Common/Png.hpp` | Writing and reading 8-bit RGBA PNG files. Shipped ready-made: no lesson writes it. The framework writes every capture with WritePng; an app that is given a picture reads it with ReadPng | Lesson 37 | — |
| `Common/Shapes.hpp` | Ready-made geometry: rectangles in clip space, and indexed meshes of a cube, a sphere and a plane. Shipped ready-made: no lesson writes it | — | Common/Colour.hpp, Common/Maths.hpp, Common/Vertices.hpp |
| `Common/Std.hpp` | The C++ standard library headers an app uses, in one place: an app includes none of its own | — | — |
| `Common/Vertices.hpp` | The vertex structures most apps draw with, and the layout a pipeline needs to read each. Shipped ready-made: no lesson writes it | — | glm/glm.hpp |
| `Core/Arguments.hpp` | The command line: every app's options, declared once, parsed strictly | Lesson 10 | Core/Log.hpp, Core/Result.hpp |
| `Core/Flags.hpp` | Type-safe bitmask over a scoped enum | Lesson 06 | — |
| `Core/Log.hpp` | The log: one way to report anything, from anywhere in the engine or an app | Lesson 05 | — |
| `Core/Result.hpp` | A value or an error, never both. FRG's only failure channel | Lesson 10 | Core/Log.hpp |
| `Core/UniqueHandle.hpp` | Sole-ownership wrapper for an opaque Vulkan handle | Lesson 01 | — |
| `Core/VkNames.hpp` | Every Vulkan enumerant's name, by value, generated from the registry | Lesson 45 | — |
| `Debug/Diagnostics.hpp` | What helps when a GPU goes wrong: names and labels for Vulkan objects and for regions of work (VK_EXT_debug_utils), a queue's labels kept balanced, the device lost recognised, and a device fault (VK_EXT_device_fault) read and described | Lesson 108 | Core/Result.hpp |
| `Debug/LayerTools.hpp` | The validation layer's tools beyond its core checks: synchronization validation, GPU-assisted validation, debug printf and best practices; which may be asked for together, how to ask for them, and how to read what each says | Lesson 109 | Core/Result.hpp, Core/UniqueHandle.hpp, Devices/Instance.hpp |
| `Descriptors/BindlessIndex.hpp` | Handing out and recycling indices into a bindless table | Lesson 41 | — |
| `Descriptors/BindlessTable.hpp` | One descriptor set holding every texture, indexed from the shader | Lesson 42 | Core/Result.hpp, Descriptors/BindlessIndex.hpp, Descriptors/DescriptorSetLayout.hpp |
| `Descriptors/DescriptorCommands.hpp` | Sets bound with dynamic offsets, descriptors pushed into a command buffer, and descriptors copied from set to set | Lesson 32 | Core/Result.hpp, Descriptors/DescriptorSetLayout.hpp |
| `Descriptors/DescriptorSetLayout.hpp` | Describing what resources a shader expects, and binding them | Lesson 30 | Core/Log.hpp, Core/Result.hpp, Core/UniqueHandle.hpp, Shaders/ShaderModule.hpp |
| `Descriptors/Robustness.hpp` | What a shader reads and writes past the end of its descriptor's range, and descriptors with nothing in them: the device's robustness features, a device made with the ones asked for, the bytes a bounds check allows, and the rules of a descriptor written with VK_NULL_HANDLE | Lesson 78 | Core/Result.hpp |
| `Devices/ApiVersion.hpp` | Vulkan API version as a comparable value type | Lesson 05 | — |
| `Devices/Device.hpp` | The logical device and its queues | Lesson 06 | Core/Log.hpp, Core/Result.hpp, Core/UniqueHandle.hpp, Devices/PhysicalDevice.hpp |
| `Devices/DeviceFeatureSet.hpp` | What an app needs of a GPU, said once: the queues, the extensions, and any feature of any feature structure | Lesson 06 | Core/Result.hpp, Devices/FeatureStructs.hpp |
| `Devices/DeviceFunctions.hpp` | A device's extension functions, asked for once, by name | Lesson 10 | Core/Result.hpp |
| `Devices/Extensions.hpp` | Deciding which extensions and layers to enable | Lesson 05 | — |
| `Devices/FeatureChain.hpp` | Building Vulkan pNext chains without getting them wrong | Lesson 06 | Devices/ApiVersion.hpp |
| `Devices/FeatureStructs.hpp` | Every Vulkan feature structure, its type, its name and its VkBool32 members, from the Vulkan registry | — | — |
| `Devices/Instance.hpp` | The Vulkan instance: per-process API initialisation | Lesson 05 | Core/Log.hpp, Core/Result.hpp, Core/UniqueHandle.hpp, Devices/ApiVersion.hpp |
| `Devices/PhysicalDevice.hpp` | Describing and choosing a GPU | Lesson 06 | Core/Flags.hpp, Core/Result.hpp, Devices/ApiVersion.hpp |
| `Devices/Queues.hpp` | Choosing queue families, and deciding when work may overlap | Lesson 59 | — |
| `Formats/Compressed.hpp` | Compressed formats: an image's size in blocks and bytes, the rules a copy of a compressed image must keep, which families of compressed formats a device has, and a BC1 block packed and decoded on the CPU | Lesson 51 | Core/Result.hpp, Formats/FormatTable.hpp, Formats/Formats.hpp, Resources/Image.hpp |
| `Formats/Formats.hpp` | What a texel's bytes mean: normalized and small floating-point numbers converted both ways, a texel's components taken out of its bytes, and a whole texel decoded to numbers and encoded back | Lesson 49 | Core/Result.hpp, Formats/FormatTable.hpp |
| `Formats/FormatSupport.hpp` | What a device can do with a format before an image is made of it: the format's features with each tiling and in buffers, the features each image usage needs, the limits of one kind of image, and every reason an image cannot be made, each naming the rule it breaks | Lesson 50 | Core/Result.hpp, Resources/Image.hpp |
| `Formats/FormatTable.hpp` | What every Vulkan format is: its block of bytes, its packing and its components, from the Vulkan registry | Lesson 50 | — |
| `FrameGraph/FramePlan.hpp` | One plan for a whole frame: which passes run, how long each target lives, and which targets share memory | Lesson 98 | FrameGraph/RenderGraph.hpp, FrameGraph/RenderTargets.hpp |
| `FrameGraph/RenderGraph.hpp` | Passes, the resources they touch, and the order that implies | Lesson 65 | — |
| `FrameGraph/RenderPass.hpp` | Render pass objects: attachments, subpasses, and the dependencies between them | Lesson 67 | Core/Result.hpp, Core/UniqueHandle.hpp, FrameGraph/RenderGraph.hpp |
| `FrameGraph/RenderTargets.hpp` | Sizing, usage, memory sharing and resizing for render targets | Lesson 94 | — |
| `Framework/App.hpp` | The app: what every program built on FRG derives from. It says what it needs and what it does each frame; the framework does the rest: the command line, the log file, the GPU, the device, the window or the offscreen target, the frame loop, the captures, and the run's summary | Lesson 37 | Commands/Command.hpp, Common/Std.hpp, Core/Arguments.hpp, Core/Result.hpp, Devices/Device.hpp, Devices/DeviceFeatureSet.hpp, Devices/DeviceFunctions.hpp, Devices/Instance.hpp, FrameGraph/RenderPass.hpp, GpuMemory/MemoryAllocator.hpp, Presentation/Swapchain.hpp, Resources/Buffer.hpp, Resources/Image.hpp, Sync/Sync.hpp |
| `Framework/Capture.hpp` | Writing any image of a frame to a PNG, beside the target's capture: a shadow map, a multisampled image after its resolve, a compute shader's output. What an app asks for with Frame::Capture, and what the framework does with each request after the captured frame | Lesson 37 | Commands/Command.hpp, Common/Png.hpp, Core/Log.hpp, Core/Result.hpp, Core/VkNames.hpp, Devices/Device.hpp, Framework/App.hpp, GpuMemory/MemoryAllocator.hpp, Resources/Buffer.hpp, Resources/Image.hpp |
| `Framework/Run.hpp` | Running an app: main.cpp's one line | Lesson 37 | Framework/App.hpp, Framework/Run.hpp |
| `Framework/Steps.hpp` | Named steps, run in order, stopped at the first that fails: what an app's Setup is made of | Lesson 37 | Core/Result.hpp |
| `GpuDriven/DrawGeneration.hpp` | Turning a list of visible objects into one instanced draw per mesh, checking such draws, and comparing a GPU's with the reference | Lesson 93 | — |
| `GpuDriven/GpuScene.hpp` | Per-object records the GPU reads, and the layout rules they obey: where a shader puts each member of a struct in a buffer, how many records a buffer holds for it, and every way a C++ struct disagrees | Lesson 88 | — |
| `GpuDriven/SceneUpdate.hpp` | Uploading only what changed in a GPU scene, to every copy that needs it | Lesson 106 | — |
| `GpuMemory/ExternalMemory.hpp` | Memory shared with another device or process through a file descriptor or an NT handle, and what the device says it can share: buffers' memory and semaphores | Lesson 79 | Core/Result.hpp |
| `GpuMemory/MemoryAllocator.hpp` | Sub-allocating device memory from a small number of large blocks | Lesson 11 | Core/Log.hpp, Core/Result.hpp |
| `GpuMemory/Sparse.hpp` | A sparse image: its full size from the start, memory bound to it one tile at a time | Lesson 73 | Core/Result.hpp, Devices/Device.hpp |
| `GpuMemory/Streaming.hpp` | A memory budget for streamed resources: what to evict to make room, what can never fit, which mip level is worth loading, and the budget the device reports | Lesson 74 | Core/Result.hpp |
| `MeshShading/Meshlets.hpp` | Cutting a mesh into meshlets, checking the cut, and deciding which meshlets face away | Lesson 91 | — |
| `MeshShading/MeshletStats.hpp` | What a meshlet build costs: the vertices made more than once, the room left empty, the lanes left idle | Lesson 92 | MeshShading/Meshlets.hpp |
| `MeshShading/MeshPipeline.hpp` | A pipeline with no vertex stage: what the device offers for it, the rules of its stages, the stages its push constants are for, a launch spread within the limits, and the SPIR-V that needs maintenance4 | Lesson 89 | — |
| `PathTracing/Accumulation.hpp` | Accumulation buffers: keep a running average of the frames, know when to throw it away, and what a target noise costs | Lesson 138 | RayTracing/ShadowRays.hpp |
| `PathTracing/Denoiser.hpp` | The denoiser pass: blur the noise, not the picture | Lesson 151 | RayTracing/ShadowRays.hpp |
| `PathTracing/LowDiscrepancy.hpp` | Low-discrepancy sequences: points that cover the square more evenly than chance, scrambled per pixel | Lesson 144 | — |
| `PathTracing/PathTracer.hpp` | Path tracer scaffolding: a camera ray for each pixel, the bounce loop's arithmetic, an answer known in advance, and the plan of a frame | Lesson 134 | Pipelines/Compute.hpp, RayTracing/ShadowRays.hpp |
| `PathTracing/Random.hpp` | Random numbers per pixel: a generator with no fixed point, and a seed per pixel that never repeats | Lesson 139 | — |
| `PathTracing/Reservoir.hpp` | Reservoir storage: one candidate kept of many, fairly, in constant memory; and resampled importance sampling | Lesson 145 | — |
| `PathTracing/ReservoirValidation.hpp` | Reservoir validation: is every reservoir sane, and is the renderer biased? | Lesson 149 | PathTracing/Reservoir.hpp |
| `Pipelines/Compute.hpp` | Dispatch arithmetic and the limits it has to respect | Lesson 55 | Core/Result.hpp, Core/UniqueHandle.hpp |
| `Pipelines/DynamicState.hpp` | State set at draw time instead of fixed in a pipeline: what the device supports, the front face a mirroring transform needs, a record of what a command buffer has set and what a draw still lacks, and six states a draw can set for itself with one call | Lesson 100 | — |
| `Pipelines/GraphicsPipelineBuilder.hpp` | Fluent assembly of a graphics pipeline, and, at the end of this file, of a compute pipeline (ComputePipelineDesc, ComputePipelineBuilder: Lessons 21 and 55) | Lesson 21 | Core/Log.hpp, Core/Result.hpp, Pipelines/Pipeline.hpp, Shaders/ShaderModule.hpp |
| `Pipelines/Pipeline.hpp` | A built pipeline, its layout, and the cache that speeds rebuilding | Lesson 21 | Core/Result.hpp, Core/UniqueHandle.hpp |
| `Presentation/FrameRing.hpp` | Which per-frame resources a frame may use, and when they are free | Lesson 37 | — |
| `Presentation/Swapchain.hpp` | Surface, swapchain and the per-frame acquire-render-present cycle | Lesson 36 | Commands/Command.hpp, Core/Log.hpp, Core/Result.hpp, Core/UniqueHandle.hpp, GpuMemory/MemoryAllocator.hpp, Resources/Image.hpp, Sync/Sync.hpp |
| `Profiling/CommandTally.hpp` | Counting what the CPU records for a frame, driven by the CPU or by the GPU | Lesson 110 | — |
| `Profiling/Queries.hpp` | Occlusion queries, which count the samples of a draw that passed every per-fragment test (scissor, sample mask, stencil and depth among them), and pipeline statistics queries, which count what each stage of the pipeline did; a pool of either kind, its results read without waiting, and occlusion culling's decision from them | Lesson 81 | Core/Result.hpp, Core/UniqueHandle.hpp |
| `Profiling/Timestamps.hpp` | GPU time from timestamp queries: the device's timer, a pool of timed regions written into command buffers and read back, and the arithmetic that makes the numbers mean something | Lesson 80 | Core/Result.hpp, Core/UniqueHandle.hpp |
| `Rasterizer/Clipping.hpp` | What happens to gl_Position before a primitive becomes pixels: which planes of the view volume a position is outside, a polygon clipped to the volume, the viewport transform to framebuffer coordinates and depth, depth clamping, a viewport turned upside down, and the rules a viewport must keep | Lesson 24 | — |
| `Rasterizer/ConservativeRasterization.hpp` | Rasterization that covers every pixel a triangle touches, or only those it covers whole (VK_EXT_conservative_rasterization): what the device supports, the rules of the pipeline state, the state itself, and a CPU model of both modes to check a GPU's pixels against | Lesson 104 | — |
| `Rasterizer/LinesAndPoints.hpp` | How points and lines become pixels: the square a point covers and the sprite coordinate across it, the pixels a Bresenham line produces and how far a GPU may stray from them, the width a Bresenham line is drawn at, and which fragments a line stipple keeps | Lesson 23 | — |
| `Rasterizer/Multisample.hpp` | Several samples a pixel: what a device can draw with them (its limits, and each format's own counts), the count to use for a set of attachments, the rules a resolve must keep, and the attachments that draw into a multisampled image and resolve it into a single-sampled one | Lesson 45 | Core/Result.hpp, GpuMemory/MemoryAllocator.hpp, Resources/Image.hpp |
| `Rasterizer/PrimitiveAssembly.hpp` | How a draw's vertices become primitives: how many a topology makes, which vertices each one has and in what order, which of them is the provoking vertex, and where primitive restart cuts an index stream | Lesson 22 | — |
| `Rasterizer/Rasterization.hpp` | Which samples a triangle covers: framebuffer positions snapped to the subpixel grid, the edge function that tells a sample's side of an edge exactly, a sample inside, outside or on an edge, the top-left rule that settles a sample on an edge, and the standard sample locations. Then depth bias: a triangle's depth slope, the smallest depth difference a depth format keeps, and the bias Vulkan adds | Lesson 25 | Rasterizer/Clipping.hpp |
| `Rasterizer/TransformFeedback.hpp` | Vertices captured into buffers as the GPU makes them (VK_EXT_transform_feedback): what the device supports, how many vertices and bytes a draw writes, the rules of a capture buffer, the extension's commands, and a capture drawn again by its own byte count | Lesson 87 | Core/Result.hpp, Rasterizer/PrimitiveAssembly.hpp |
| `RayTracing/AccelerationInputs.hpp` | The inputs an acceleration structure build needs, filled in correctly | Lesson 114 | — |
| `RayTracing/AsBuild.hpp` | Building an acceleration structure in one call: the bottom level of some triangle meshes, the top level of some instances. What Lesson 118's GPU test does by hand, kept for every app after it | Lesson 118 | Commands/Command.hpp, Core/Result.hpp, Devices/Device.hpp, Devices/DeviceFunctions.hpp, GpuMemory/MemoryAllocator.hpp, RayTracing/AccelerationInputs.hpp, Resources/Buffer.hpp |
| `RayTracing/AsMemory.hpp` | Placing many acceleration structures, and their scratch, in shared buffers | Lesson 118 | — |
| `RayTracing/HitRecordPlan.hpp` | Hit records for a scene: a block for each instance, a record for each of its geometries and ray types | Lesson 124 | RayTracing/ShaderBindingTable.hpp |
| `RayTracing/HybridFrame.hpp` | Hybrid pass orchestration: the barriers between the steps that write and read acceleration structures | Lesson 128 | — |
| `RayTracing/RtPipelineBuilder.hpp` | Shader stages and shader groups for a ray tracing pipeline, by the rules | Lesson 119 | Core/Log.hpp, Pipelines/GraphicsPipelineBuilder.hpp |
| `RayTracing/ShaderBindingTable.hpp` | The shader binding table: the device's limits read, the table laid out, checked and filled | Lesson 123 | — |
| `RayTracing/ShadowRays.hpp` | Traced shadow integration: shadow rays that start off their surface at any distance from the origin | Lesson 129 | — |
| `RayTracing/TraceBudget.hpp` | Performance of tracing: a cost fitted to timings, and the effect settings that fit a frame budget | Lesson 133 | — |
| `Resources/Buffer.hpp` | A VkBuffer and the memory range backing it | Lesson 15 | Core/Log.hpp, Core/Result.hpp, Core/UniqueHandle.hpp, GpuMemory/MemoryAllocator.hpp |
| `Resources/DepthTarget.hpp` | A depth image ready to draw into, in one call: the device's depth format, a view of the depth aspect only, and the image already moved into its depth-attachment layout | Lesson 26 | Commands/Command.hpp, Core/Log.hpp, Core/Result.hpp, Core/VkNames.hpp, Devices/Device.hpp, GpuMemory/MemoryAllocator.hpp, Resources/Image.hpp |
| `Resources/Image.hpp` | A VkImage, its memory and a default view; the barriers that move an image from layout to layout, and the one that makes the GPU's writes readable by the CPU | Lesson 26 | Core/Log.hpp, Core/Result.hpp, Core/UniqueHandle.hpp, GpuMemory/MemoryAllocator.hpp |
| `Resources/ImageView.hpp` | More views of one image: a layer, a slice, a cube, a range of mip levels; the rules a view must keep, each with its VUID; the size of a mip level; the copy of one level of some layers to or from a buffer; and an upload and a mip chain, recorded | Lesson 48 | Core/Result.hpp, Core/UniqueHandle.hpp, Resources/Image.hpp |
| `Resources/Sampler.hpp` | How a shader reads from an image | Lesson 26 | Core/Log.hpp, Core/Result.hpp, Core/UniqueHandle.hpp |
| `Shaders/PipelineVariants.hpp` | How many pipelines a set of shader features really needs, and how to tell one compiled shader which variant it is | Lesson 21 | — |
| `Shaders/ShaderModule.hpp` | A compiled SPIR-V module | Lesson 21 | Core/Log.hpp, Core/Result.hpp, Core/UniqueHandle.hpp |
| `Shaders/ShaderObjects.hpp` | Drawing with no graphics pipeline at all (VK_EXT_shader_object), and pipelines linked from parts (VK_EXT_graphics_pipeline_library): what the device supports, how many parts and links a set of shaders needs, the rules of a link, and shader objects created, bound and given every state a draw needs | Lesson 101 | Core/Result.hpp, Pipelines/DynamicState.hpp |
| `Shaders/SpirvReflection.hpp` | Reading a shader's interface out of its SPIR-V | Lesson 17 | Core/Result.hpp, Shaders/ShaderModule.hpp |
| `Sync/Events.hpp` | Events: a barrier split in two, its first half recorded after the work it waits for, its second before the work that waits, with other work free to run between them | Lesson 69 | Core/Result.hpp, Core/UniqueHandle.hpp, FrameGraph/RenderGraph.hpp |
| `Sync/Sync.hpp` | Fences, semaphores and the per-frame synchronisation they compose into | Lesson 15 | Core/Log.hpp, Core/Result.hpp, Core/UniqueHandle.hpp |
| `<Module>.hpp` | Each module's umbrella: every header in its folder | — | its module's headers |
| `Frg.hpp` | Umbrella include: every module | — | every umbrella above |

## Where implementations go

Each header's bottom section says which of its functions must be defined in the
header. The rule is a language one, not a preference: `constexpr` functions and
templates need their bodies visible at every use, because the compiler evaluates
or instantiates them there and cannot reach into a `.cpp` to find them.

Everything else goes in a `.cpp` you create in the module's folder under `src/`: `ShadowRays.hpp`'s
functions in `src/RayTracing/ShadowRays.cpp`. The build scripts compile every `.cpp` they find in `src/`
and its folders, so no build file needs editing.

Each module folder in `src/` already holds a `Pch.hpp`: the standard library headers that module's
implementations use. An implementation includes it first, then the engine headers it needs:

```cpp
#include "Pch.hpp"                     // the standard library, for this module
#include <RayTracing/ShadowRays.hpp>
```

A header includes only what its own declarations need; `Pch.hpp` keeps the long list of `<algorithm>`,
`<string>` and the rest out of every `.cpp`.

## Coverage

The declared surface was checked by writing three complete programs against
these headers alone and compiling them:

- a headless conformance test that selects a device with no surface, renders a
  triangle to an offscreen image, copies it to a host-cached buffer and reads
  the pixels back;
- a windowed frame loop using `Swapchain::BeginFrame` and `EndFrame`, including
  the out-of-date path that triggers `Recreate`;
- a textured draw that reflects a fragment shader, builds a descriptor layout
  from the reflection, allocates a set, creates a sampler and writes the set.

That exercise found three genuine gaps, which is why `Sampler.hpp`,
`DescriptorWriter` and `Device::FindSupportedFormat` exist. The programs
themselves are not shipped: working out how the pieces compose is the exercise. Allocating a
descriptor set without being able to write it, in particular, would have been a
dead end you only discovered on the day you needed a texture.

Vulkan calls FRG does not wrap, such as `vkCmdDraw` and `vkCmdBeginRendering`,
are used directly on the `VkCommandBuffer` that `FrameContext` exposes. That is
deliberate: wrapping command recording buys nothing and hides the API you are
here to understand.

## Verification

Every header, every module umbrella and `Frg.hpp` compiles on its own with MSVC 19.51 (Visual Studio 2026,
`/std:c++20`, at `/W3` and at `/W4`), not merely as part of an umbrella, so none of them silently depends on
something another header happened to include first. With the bodies you write still missing, none of the 123
files gives a warning or an error (measured 3 December 2026, each file alone).

A usage translation unit exercises the full builder chain and asserts at compile
time that `ApiVersion` is a four-byte trivially copyable literal type, that
`Flags` composes, and that `Instance`, `Device`, `Buffer`, `Swapchain` and
`MemoryAllocator` are all non-copyable. Reference bodies were written for the
`constexpr` parts to confirm the declarations are implementable as specified.
