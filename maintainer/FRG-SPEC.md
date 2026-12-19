# FRG: the specification every part of the rebuild follows

Agreed with the learner on 12 November 2026; later decisions (25 and 26 November) are folded in where they apply.
Where this file and an older brief disagree, this file wins. RULES.md's rules still hold over everything: nothing is
done until it has run; every output shown is pasted from a real run; every name exists in the headers; every lesson
gets an independent review; what cannot be verified here is said plainly.

## 1. Names

| Old | New |
|---|---|
| VDK, "the engine" | FRG, Framework for Rendering on GPUs ("the framework" in prose; "FRG" in code) |
| folder `vdk/` | folder `frg/` (`frg/include/<Module>/X.hpp`, `frg/src/<Module>/X.cpp`, `frg/tests/`) |
| `namespace vdk` | `namespace FRG::<Module>` (one per module, named as its folder) |
| `Vdk.hpp` (umbrella) | `Frg.hpp`; each module keeps its umbrella `<Module>.hpp` beside its folder |
| macros `VDK_*` | `FRG_*` (same meaning). Apps use no macro at all |
| `VDK_NO_RECORD` | `FRG_NO_RECORD` |
| `apps/lessonNN/` | `Apps/NNa/` and `Apps/NNb/` (section 6) |
| `vdk/build`, `apps/.engine` | `frg/build`, `Apps/.frg` |

Scripts keep their names (TestEngine, RunApps, FixIt, JudgeTests, shadertool, clean, Verify*). RunApps takes `56a`,
`56b`, or `56` for both.

`using namespace FRG::Resources;` and the like are fine in `.cpp` files, never in headers. Pages and samples show the
`using` lines an app needs.

## 2. Modules (21: the 19 below the old engine's headers fill, plus Framework and Common)

The module answers one question. The table is the map; a header not listed keeps its module from the old table.

| Module | Answers | Headers |
|---|---|---|
| Core | basics every module uses | UniqueHandle, Result, Flags, Log, Arguments, VkNames |
| Framework | running an app | App, Run, Frame, Steps (RunSteps), Output (log file, run summary, captures) |
| Common | ready-made helpers (shipped, no lesson) | Maths (glm), Colour, Vertices, Shapes, CpuRandom |
| Devices | which GPU, and talking to it | Instance, Extensions, PhysicalDevice, Device, FeatureChain, DeviceFeatureSet (new), DeviceFunctions (new), Queues, ApiVersion |
| Debug | when something goes wrong | Diagnostics, LayerTools |
| GpuMemory | where bytes live | MemoryAllocator, ExternalMemory, Sparse, Streaming |
| Resources | what shaders read and write | Buffer, Image, ImageView, Sampler |
| Formats | what a texel's bytes mean | Formats, FormatTable, FormatSupport, Compressed |
| Commands | recording and submitting | Command, CommandPoolSet, Secondary, IndirectCommands, ConditionalRendering |
| Sync | making work wait for work | Sync, Events, Barriers (new) |
| Profiling | measuring the GPU | Timestamps, Queries, CommandTally |
| Shaders | compiled shaders and what is in them | ShaderModule, SpirvReflection, PipelineVariants, ShaderObjects |
| Descriptors | giving shaders their resources | DescriptorSetLayout, DescriptorCommands, BindlessIndex, BindlessTable, Robustness |
| Pipelines | building pipelines | Pipeline, GraphicsPipelineBuilder, Compute, DynamicState |
| Rasterizer | how primitives become pixels | PrimitiveAssembly, Clipping, LinesAndPoints, Rasterization, Multisample, ConservativeRasterization, TransformFeedback |
| MeshShading | pipelines without a vertex stage | MeshPipeline, Meshlets, MeshletStats |
| Presentation | showing frames in a window | Swapchain, FrameRing |
| FrameGraph | organising a frame's passes | RenderGraph, RenderPass, FramePlan, RenderTargets |
| GpuDriven | the GPU deciding what to draw | GpuScene, SceneUpdate, DrawGeneration |
| RayTracing | tracing rays | AccelerationInputs, AsMemory, AsBuild (new), RtPipelineBuilder, ShaderBindingTable, HitRecordPlan, HybridFrame, ShadowRays, TraceBudget |
| PathTracing | light by Monte Carlo | PathTracer, Random, LowDiscrepancy, Accumulation, Reservoir, ReservoirValidation, Denoiser |

"Devices", not "Device": `FRG::Device::Device` would make a plain `Device` ambiguous under `using namespace FRG;
using namespace FRG::Device;` (the namespace or the class). "GpuMemory", not "Allocation": MemoryAllocator.hpp declares
a type `Allocation`, the same clash; and not "Memory": a folder `Memory/` on the include path collides with
`#include <memory>` on Windows, whose file names ignore case. VkNames stays in Core: Core's Log and Result name
VkResult values with it, and Core may not depend on a later module. Checked against all 716 engine names on
12 November: no other module name is an engine name. Told to the learner (12 November).

Each header keeps the lesson that teaches it. A header that moves module keeps its lesson; only its path and namespace
change.

## 3. Core additions (Lesson 10, where Result is written)

- `Result<void>` gains a constructor from `bool`: `true` is Ok; `false` is an `Error(ErrorCode::StepFailed,
  "an earlier step failed: its error was logged where it happened")`. So `return A() && B();` works: `Result` already
  has `explicit operator bool`, so the built-in `&&` short-circuits. Engine functions log their own failures once,
  where they are found (the engine's rule since Lesson 10), so nothing is lost from the log.
- `template<class U> Result<void> Result<T>::MoveInto(U& destination) &&`: moves the value into `destination` and
  returns Ok, or returns the error untouched (not logged again).
- `Ok()`, `Failed(Error)`, `Failed(ErrorCode, std::string)` free functions returning `Result<void>`.
- `ErrorCode::StepFailed` added.

## 4. Framework (FRG::Framework), written by the learner in Lesson 37 (after the swapchain, Lesson 36)

### 4.1 The app class

```cpp
namespace FRG::Framework {
class App {
public:
    App(std::string name, std::string brief);
    virtual ~App();
    virtual Core::Result<void> Setup() = 0;
    virtual Core::Result<void> ExecuteIteration(Frame& frame) = 0;
    virtual Core::Result<void> Cleanup() { return Core::Ok(); }

protected:
    // Options: declared in the constructor, parsed by Run before Setup, written into the variable given.
    template <class T> void AddOption(std::string name, std::string help, T& variable);       // default: its value
    template <class T> void AddChoiceOption(std::string name, std::string help, const ChoiceTable<T>& choices,
                                            T& variable, std::string defaultChoice);
    // Made by CreateDevice: instance, GPU (--gpu), device, allocator, frame resources, the window's swapchain
    // (--window) or the offscreen target.
    Core::Result<void> CreateDevice(Devices::DeviceFeatureSet features);   // move-only: CreateDevice(std::move(features))
    const Devices::Device&            Device() const;
    GpuMemory::MemoryAllocator&      Allocator();
    const Devices::DeviceFunctions&   Functions() const;        // extension functions, loaded once
    uint32_t                         GraphicsQueueFamily() const;
    std::span<const TargetImage>     TargetImages() const;     // every image a frame may draw into
    VkFormat   TargetFormat() const;   VkExtent2D TargetExtent() const;
    uint32_t   TargetWidth() const;    uint32_t   TargetHeight() const;
    VkViewport TargetViewport() const; VkRect2D   TargetScissor() const;
    std::filesystem::path ShaderPath(std::string_view relative) const;   // Apps/NNx/Source/<relative>
    std::filesystem::path OutputFolder() const;
    const StandardOptions& Standard() const;                   // the parsed standard options
};
template <class T> using ChoiceTable = std::vector<std::pair<std::string, T>>;   // keeps the order written
}
```

Rules:
- An app's own `ChooseDevice()`-like step calls `CreateDevice(std::move(features))` (a DeviceFeatureSet owns its structures: it moves, it does not copy); until then `Device()` and the targets do not
  exist (a bug to call them: FRG_ASSERT).
- `AddOption` supports `bool`, `int`, `uint32_t`, `float`, `double`, `std::string`, `std::filesystem::path` (what
  Arguments parses). `AddChoiceOption`: an unknown name stops the run before Setup with
  `Unknown --<name> <value>. The choices: a, b, c` and exit code 2; `--help` lists the choices in table order.

### 4.2 Standard options (part of App: every app has them)

| Option | Meaning | Default |
|---|---|---|
| `--frames N` | ExecuteIteration runs N times | 1 |
| `--output_folder DIR` | where the log, run summary and captures go | `Apps/<app>/Output` |
| `--output_image FILE` | the capture, written exactly here | (none: `<OutputFolder>/<App>_frameNNNN.png`) |
| `--capture_frame N` | which frame is captured | the last |
| `--width W`, `--height H` | the target's size | 512 x 512 |
| `--window` | a window, a surface and a swapchain, presented each frame | off (headless) |
| `--gpu NAME_OR_INDEX` | a GPU whose name contains NAME (case ignored), or index N of `--list_gpus` | the first suitable |
| `--list_gpus` | print each GPU, its index, type, Vulkan version and driver, then stop | |
| `--validation on/off` | the validation layer | on |
| `--sync_validation on/off` | synchronization validation | on |
| `--help` | every option, standard and the app's, with choices | |

### 4.3 The frame

```cpp
class TargetImage { public: VkImage Image() const; VkImageView View() const; VkExtent2D Extent() const;
                    VkRect2D Area() const; uint32_t Index() const; VkImageLayout FinalLayout() const; };
class Frame {
public:
    uint64_t        Index() const;                 // 0, 1, 2 ...
    VkCommandBuffer CommandBuffer() const;         // allocated and reset: not begun
    const TargetImage& Target() const;             // this frame's image (acquired with --window)
    VkSemaphore AcquiredSemaphore() const;         // --window: signalled when the image may be written; else null
    VkSemaphore ReadyToPresentSemaphore() const;   // --window: the app's submit signals it; else null
    VkFence     Fence() const;                     // the app's last submit signals it
    void SetViewportAndScissor(VkCommandBuffer cb) const;   // the whole target
    void RecordCapture(VkCommandBuffer cb) const;  // target in TRANSFER_SRC_OPTIMAL: copy to the capture buffer
                                                   // on the frame being captured, nothing on the others
    Core::Result<void> Submit(VkCommandBuffer cb) const;    // waits Acquired, signals ReadyToPresent and Fence
};
```

- Target layout at the start of every frame: UNDEFINED (contents not kept). The app leaves it in
  `Target().FinalLayout()` (PRESENT_SRC_KHR with --window, TRANSFER_SRC_OPTIMAL headless).
- After ExecuteIteration returns Ok: the framework waits on the fence, presents (--window), writes the capture PNG if
  this frame was captured, and goes on.
- Frames in flight: 1 (the fence is waited before the next frame). Simple and deterministic; Lesson 37 says why and
  what 2 would change.
- `--window` uses GLFW (frg/third_party/glfw). Window runs for the pages go through `maintainer/tools/heavy.py`,
  which opens the window on a hidden desktop (RULES.md section 8).

### 4.4 Run, steps, logging, output

- `template <class AppT> int Run(int argc, char** argv)`: makes the app (its constructor declares options), parses
  standard + app options, opens the output (log file + run summary), runs Setup, then ExecuteIteration `--frames`
  times, then Cleanup (also after a failure), waits for the device, writes the run summary, returns 0 or 1 (2 for a
  rejected command line).
- `Core::Result<void> RunSteps(std::initializer_list<Step> steps)`, `struct Step { std::string name;
  std::function<Core::Result<void>()> run; };` runs in order, stops at the first failure, logs
  `"<outer> failed at step k of n, <name>: <error>"` once (nested RunSteps add their names), logs each step's time at
  Info: `"<name>: 12.3 ms"`.
- Logging: Run adds a `FileSink` to `<OutputFolder>/<App>.log` (overwritten each run) next to the console. Lines logged
  before the folder is known are held in a `MemorySink` and written first. The app's log category is its name.
- `<OutputFolder>/<App>.run.txt` (overwritten): command line, GPU, driver version, Vulkan version (instance and
  device), each Setup step's time, frames run, result, exit code.
- Captures: `<OutputFolder>/<App>_frameNNNN.png`, or `--output_image`.
- Each run overwrites the previous run's files (the learner's choice).

## 5. Engine additions (each written by the learner, in the lesson named, with tests and a build step)

As built and run (13 November); where it differs from the first plan, the reason is given.

| Addition | Module | Lesson |
|---|---|---|
| `Result<void>(bool)` (a plain constructor in Result.cpp, with a deleted template catching every other type, so a pointer or number does not compile), `MoveInto`, `Ok`, `Failed(code, detail)` (logs once, category Failed), `StepFailed` | Core | 10 (step 35) |
| Arguments' choices: already there (`AddChoice`, Lesson 10 Step 17); the framework's choice options use it, and its message ("--colour must be one of red, green or blue, got \"purple\"") | Core | 10 |
| `DeviceFeatureSet`: asking (`GraphicsOperations`, `ComputeOperations`, `RequireExtension`, `OptionalExtension`, `Require`/`Optional(&Struct::member)`, `AddFeature`), naming (`NameOf`) and the structures (`MakeStructures`) | Devices | 06 (steps 16, 17): no GPU needed |
| `DeviceFeatureSet::Missing(gpu)`, `ApplyTo(builder, gpu)`, `IsEnabled`, `IsExtensionEnabled` | Devices | 10 (steps 36, 37): they need a GPU to ask, which Lesson 06 has not |
| `FeatureStructs.hpp` (generated: 267 feature structures, their members by name), `DeviceFunctions.hpp` (generated: 373 device extension commands) | Devices | given (generated); both compile on Vulkan headers 1.3.275 and 1.4.357 |
| `DeviceFunctions::Load`, `Require`, `LoadedCount` | Devices | 10 (step 38): it needs a device |
| `HostBuffer(device, allocator, bytes, usage, name)` and a typed overload | Resources | 15 (step 19) |
| `Buffer::BindAsVertexBuffer(cb, binding, offset)`, `BindAsIndexBuffer(cb, type, offset)` (missing usage: an assertion) | Resources | 21 (step 26) |
| `Sync::RecordMemoryBarrier(cb, srcStage, srcAccess, dstStage, dstAccess)`: not "MemoryBarrier", which is a macro of <windows.h>; in 26, where barriers are taught, not 15 | Sync | 26 (step 25) |
| `ReadBack(device, allocator, pool, image, layout, extent, bytesPerTexel = 4)` | Resources | 26 (step 26) |
| `Swapchain::Handle()`, `Swapchain::Images()` (the framework acquires and presents itself) | Presentation | 36 (step 19) |
| the Framework module (section 4): Steps, Frame, App and its State, Run | Framework | 37 (steps 11 to 21) |
| `BeginRenderPass`, `NextSubpass`, `EndRenderPass`; `GraphicsPipelineBuilder::SetRenderPass` (and the three lines it needs in Lesson 21's AssembleGraphicsPipeline); `InheritedRenderPass` with `MakeInheritanceInfo` and `BeginSecondary` overloads; `App::MakeTargetFramebuffers(pass, others)` | FrameGraph, Pipelines, Commands, Framework | 67 (steps 12 to 15) |
| `AccelerationStructure`, `Build`, `BuildBottomLevel`, `BuildTopLevel` (RayTracing/AsBuild.hpp) | RayTracing | 118 (step 10) |
| Common: Maths (glm 1.0.1 in frg/third_party/glm, MIT), Colour, CpuRandom (PCG32), Vertices, Shapes, Png (stb_image, public domain) | Common | shipped, no lesson; checked by reference/tools/check_common.cpp |

Framework, as built, differs from section 4 in these ways: the capture is the framework's (after the frame's fence,
from the target's final layout), so there is no Frame::RecordCapture; RunApp takes a function that makes the app, so
the app is destroyed before the summary is written and its destruction's validation errors are counted; a run with a
validation error exits 1; App::CommandPool() is SetupPool(); --headless_surface runs the window path on
VK_EXT_headless_surface (where a driver offers it: Mesa's do, most Windows drivers do not); the window cannot be
resized, so the targets and MakeTargetFramebuffers' framebuffers live as long as the app; --frames 0 with --window runs
until the window is closed; without GLFW at build time (FRG_HAS_GLFW), --window says so and fails.

The rule: the framework takes ceremony, never the topic. Queries, clears, barriers' stage and access choices,
dispatches, draws, traces, inheritance settings stay in the app.

## 6. Apps

- Two apps per app lesson: `Apps/NNa/` and `Apps/NNb/`, 51 lessons, 102 apps. Both use the lesson's new topic.
- Each app also uses 2 or 3 older topics it genuinely needs (4 to 6 per lesson, repeats allowed), chosen on a spacing
  schedule (about 3, 8, 15, 30 lessons back; topics from engine, shader and app lessons alike). Every topic taught at
  least twice later in the course where a later lesson can use it. Each older topic has its own check, which fails
  when that topic is done wrong (measured, as rule T).
- Each app makes something worth looking at (the learner asked that writing them be fun).
- Every app is new, from scratch, on the framework. Nothing says "start from Lesson N's app". Each README states its
  whole task: scene, camera, numbers, rules, the options it must add, the checks.
- Files: `Apps/NNx/Source/main.cpp` (only `return FRG::Framework::Run<Apps::Name>(argc, argv);`),
  `Source/<Name>.hpp`, `Source/<Name>.cpp`, `Source/Shaders/*`. Beside Source: `README.md`, `expected.spec`;
  `Build/` and `Output/` are made by the build and runs.
- RunApps NNx: stage 1 the framework builds, 2 the app builds, 3 shader method checks, 4 the run
  (`--output_folder Apps/NNx/Output/RunApps`, headless, exit 0, a capture, no "Validation Error" or "SYNC-HAZARD"
  line), 5 image checks. `RunApps NN` runs both.

## 7. Lesson pages (12 November; replaced for build steps by the fourth shape, RULES.md section 3)

Engine and testing build steps keep: The job, The idea, a figure, The rules, What the tests check, then held hint /
pseudocode / my code, then What you see now. Changes:

- The idea: numbered stations, each saying why it exists and naming the earlier tool it uses (what it returns),
  where it is used. No "What you already have" box.
- NEW "What to write" (`@plan`), after the figure: the job in order, in words: which function to call with which
  data, what to do with its result, which error to return. Clearer than before, but NO code lines outside the held
  parts (no statement, no expression longer than a name or a call's name with what it is given in words).
- The rules: only what a test, the header, or the specification pins down (each with its reason and the test).
- Every build step with three or more rules gets mutations aimed at its rules (renders/mutations.py); a rule no
  mutation is caught for is said plainly ("checked only by reading it").

App lessons: Part 3 holds App A's steps, then App B's. Each app step has the same parts (job, idea, figure where
there is logic, What to write, rules, checks, held hint / pseudocode / my code, what you see). The revisited topics
are named up front: "This app uses Lessons 31 (bindless), 45 (MSAA) and 63 (ballot)", each with a link.

## 8. Verification (unchanged in spirit)

- Vulkan SDK 1.4.357 (headers, loader, layers; `maintainer/env.sh` finds it); lavapipe reports 1.4.318. Look VUIDs
  up in the SDK's registry (`share/vulkan/registry/validusage.json` under the SDK folder).
- Every page's code comes from compiled, tested files; every output from a real run; every name in the headers; every
  cross-lesson claim looked up; every lesson independently reviewed; the window path and real-GPU behaviour said to
  be unverified here.
