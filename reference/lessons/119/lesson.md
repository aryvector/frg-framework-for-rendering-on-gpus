lesson: 119
title: The ray tracing pipeline builder
emoji: 🚧
kind: Engine
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then six steps, each tested.
shape: 4

# Warm-up

One fixit from Lesson 118, about ten minutes. A colleague's placement puts two structures in the same bytes. Before you
open a hint, say what `320 & ~255` is.

@fixit 118a

# Before you start

@outcome
A builder for ray tracing pipelines: shader stages, the groups that name them, the create-info Vulkan reads, a check
of the rules the groups' stages must keep, and the pipeline built. Measured first, on the course's GPU: Lesson 114's
three arrows traced by a pipeline of three stages and three groups, then with the groups and stages broken one way at a
time. Then `RtPipelineBuilder.cpp`, in six steps.

**Time:** about two hours: ten minutes of warm-up, thirty of reading with measurements, then six steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Stages, groups and a binding table {background}

**What it is for.** Lessons 114 to 118 traced rays with a *ray query*: one compute shader sends a ray and decides
everything about the hit itself. A **ray tracing pipeline** splits that work into small shaders, and the GPU picks
which one to run for each ray. A material system needs exactly that: the GPU finds which object a ray hit, then runs
that object's shader.

**Where it sits.** The pipeline holds a list of **stages**, each one shader of one kind. Three kinds matter here:

- a **ray generation** shader starts the rays, one run per pixel, each calling `traceRayEXT`;
- a **closest-hit** shader runs when a ray hits something, for the nearest hit;
- a **miss** shader runs when a ray hits nothing.

Three more kinds exist: any-hit and intersection (Lessons 121 and 122), and callable, a shader another shader calls
with `executeCallableEXT` (the course writes none).

Vulkan does not name stages one by one when a ray runs. It names **groups**. A group lists stages by their index in
the stage list:

- a **general** group holds one ray generation, miss or callable stage;
- a **triangles hit** group holds a closest hit and an any hit, either one optional;
- a **procedural hit** group holds an intersection stage as well, for shapes that are not triangles.

Vulkan gives each group a **group handle**: a few bytes that stand for the group, in group order. It is only bytes to
copy; it names no Vulkan object, as Lesson 01's handles do.

The **shader binding table** is a buffer that holds copies of group handles. Each copy is a **record**. The records are
laid out in **regions**: one region for ray generation, one for the misses, one for the hits.

`vkCmdTraceRaysKHR`, the command that starts the rays, is given the regions, not the groups. So a group's handle can
be in many records, or in none. Lesson 123 builds the table.

@figure pieces

**One ray, by numbers.** The figure's pipeline has stage 0 ray generation, stage 1 miss and stage 2 closest hit.
Group 0 is general (stage 0), group 1 general (stage 1), group 2 triangles hit (closest hit stage 2).

| What happens | The record read | Its group | The stage that runs |
|---|---|---|---|
| `vkCmdTraceRaysKHR` starts the pixel's ray | the ray generation region's record | group 0 | stage 0, ray generation |
| the ray hits an arrow | the hit region's record | group 2 | stage 2, closest hit |
| the ray hits nothing | the miss region's record | group 1 | stage 1, miss |

A record names a group, and a group names a stage by index. This
lesson's builder makes the stage list and the group list; a wrong index in either runs the wrong shader.

## Step 2 · Measured: the pipeline as the lesson builds it {background}

Lesson 114's three arrows, traced by the figure's pipeline, with a minimal binding table of one record a region. The
ray generation shader writes what the **payload** holds after the trace. The payload is the variable a ray carries out
to the shader it runs, and back. The closest-hit shader sets it to the hit [[instance]]'s custom index plus one; the
miss shader sets it to 9.

The program is `renders/measure119.cpp`, built and run by `renders/make.py`; everything it printed is in
`renders/make.out`. It ran on the course's GPU, lavapipe (Mesa's software GPU), with the validation layer 1.4.357
(the version the first line of `renders/mutations.out` gives). Its messenger asks the layer for errors only, so
"layer: nothing" means no error was reported. It answers `VK_FALSE`, as the specification asks of an application:
the layer reports what is wrong, and the call still goes on to the driver. So each case shows what the driver did:

@terminal renders/make.out 1-9

@image 119-right.png The trace, four times as large: the arrows from the closest-hit shader, the background from the miss shader.

The same 125, 128 and 122 pixels as Lesson 114's ray query, and every other ray ran the miss shader. Each group
handle is 32 bytes. The **stride** is the bytes from the start of one record to the start of the next. It must be a
multiple of the handle alignment, 16; here it is 32, one handle, so no record runs into the next. Each region must
start at a multiple of the base alignment, 32.

## Step 3 · Measured: the fields not used, left at 0 {background}

A group has four stage fields: `generalShader`, `closestHitShader`, `anyHitShader` and `intersectionShader`. Its type
says which ones count. The others must hold `VK_SHADER_UNUSED_KHR`, Vulkan's word for "no stage":

@figure fields

The same pipeline with each group made as `{}`, then given its `sType`, its type and the fields it uses (the output's
"value-initialised"): every field not used is 0, and 0 names stage 0.

@terminal renders/make.out 10-18

The layer (1.4.357) reported four errors of three rules, each rule printed once. The first: "If type is
VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR then closestHitShader, anyHitShader, and intersectionShader must be
VK_SHADER_UNUSED_KHR" (`VUID-VkRayTracingShaderGroupCreateInfoKHR-type-03475`; the other two rules' words are in
`renders/words.out`). The trace still gave the same pixel counts as Step 2: on this GPU the stray indices did
nothing. Another driver may read them.

## Step 4 · Measured: the miss stage given the ray generation flag {background}

A stage also carries a flag that says its kind, `VK_SHADER_STAGE_MISS_BIT_KHR` for a miss stage. Here the miss shader's
module is given the ray generation flag:

@terminal renders/make.out 19-22

The pipeline was not made: `VK_ERROR_UNKNOWN` from the driver, which names no cause. The layer (1.4.357) gave the
reason, "pName must be the name of an OpEntryPoint in module with an execution model that matches stage"
(`VUID-VkPipelineShaderStageCreateInfo-pName-00707`). So the builder takes a stage's kind together with its shader.

## Step 5 · Measured: three mistakes the pipeline was built with {background}

One more word first. The **recursion depth** counts how deep rays are traced from inside shaders. The ray generation
shader is at depth 0; a shader its ray runs is at depth 1; a shader run by a ray traced from there is at depth 2. A
pipeline states the deepest it will go, and 1 means only the ray generation shader traces. The device states the
deepest it allows: `maxRayRecursionDepth`, 31 here (the first two lines of `make.out`, in Step 2).

@terminal renders/make.out 23-38

- The hit group's closest hit naming the miss stage: built. The layer reported
  `VUID-VkRayTracingShaderGroupCreateInfoKHR-closestHitShader-03478`, and no shader set the payload of the 375 rays
  that hit an arrow: it came back 0, as the ray generation shader had set it (the output's "nothing written").
- Recursion one deeper than the device's 31: built and traced. The layer reported
  `VUID-VkRayTracingPipelineCreateInfoKHR-maxPipelineRayRecursionDepth-03589`.
- No ray generation group: built, and the layer reported no error. The specification (Vulkan-Docs 1.4.357) asks for a
  ray generation *stage*, not a group (`VUID-VkRayTracingPipelineCreateInfoKHR-stage-03425`), and that stage was still
  in the list. But with no group for it, there is no group handle to start a ray with.

Vulkan returned success all three times. The course's tests answer the messenger with `VK_TRUE` instead, and then the
layer stops the call it reported: nothing reaches the driver. The same program run that way (`STOP=1`;
`renders/make_stop.out`, the same layer and GPU):

@terminal renders/make_stop.out 21-32

The first two were stopped, `VK_ERROR_VALIDATION_FAILED`, and nothing was made. The third was still built, since the
layer reports no error for it. With the messenger answering `VK_FALSE` (Step 2), nothing stops any of them. So the
builder says all three itself,
before Vulkan is asked.

## Step 6 · What the framework decides {background}

Steps 2 to 5 measured three things the framework settles for you:

- the indices that join a record, a group and a stage (Step 1);
- the fields a group does not use (Step 3);
- the mistakes Vulkan built (Step 5).

Steps 8 to 13 write the builder that settles them. Only `Build`, the last, creates anything.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/RayTracing/RtPipelineBuilder.cpp` (new) | stages; groups; the setters; the create-info; the check; Build | 8 to 13 |

The file starts with the module's `Pch.hpp`, then `RayTracing/RtPipelineBuilder.hpp`, and its functions go in the
namespace `FRG::RayTracing`. It uses four modules, each named with a `using namespace` line:

- `FRG::Core` (`Result`, `Error`, the log, `AssertionFailed`);
- `FRG::Devices` (`Device`, and Lesson 06's functions for structures of yours);
- `FRG::Shaders` (`ShaderStage`, `ShaderModule`, `LoadShaderCode`);
- `FRG::Pipelines` (`Pipeline` and `ShaderStageDesc`, Lesson 21's description of one stage).

`RtPipelineBuilder.hpp` is given, with `RayTracingPipelineDesc` (everything a pipeline is made of), `RtPipelineAssembly`
and the builder. Run `TestEngine.bat 119` before writing anything. All 24 tests wait, for the 20 functions it lists:

@terminal sim/step-0.txt 55-82

# Part 3 · Build it

## Step 8 · Stages {think sim=8} `bool IsRayTracingStage(Shaders::ShaderStage stage) noexcept;   uint32_t AddShader(const std::filesystem::path& file);   the three other AddShader`

`AddShader` writes a stage down; it loads and compiles nothing. Each stage is a `ShaderStageDesc` (Lesson 21's, in its
Step 14): its kind, and a file with its defines, or SPIR-V words, or a module of yours with its entry point. `Build`
makes the modules later (Step 13), when it has a device. Each `AddShader` returns the stage's index, because groups
name stages by it (Step 1). So these calls do not chain.

`FakeModule(2)` is a made-up module handle, the number 2; nothing here gives it to Vulkan. `code` is a `ShaderCode`
([Lesson 21, Step 10](lesson:21#step-10): a kind and SPIR-V words) of a closest-hit stage, 5 words long. A stage that is
not a ray tracing stage is a bug in the caller's code, so it is an *assertion* ([Lesson 05, Step 18](lesson:5#step-18)):
`AssertionFailed` logs it and calls the handler installed. With none, the program stops. Here a handler counts them:

```
int assertions = 0;
SetAssertHandler([&](const AssertionInfo&) { ++assertions; });
RtPipelineBuilder rt;
uint32_t gen = rt.AddShader("shaders/gen.rgen");                       // gen 0: RayGeneration, the file as given
uint32_t sky = rt.AddShader(FakeModule(2), ShaderStage::Miss, "sky");  // sky 1: Miss, module 2, entry point "sky"
uint32_t lit = rt.AddShader(code);                                     // lit 2: ClosestHit, a copy of code's 5 words
uint32_t vs = rt.AddShader(FakeModule(9), ShaderStage::Vertex);        // assertions 1; vs is VK_SHADER_UNUSED_KHR
                                                                       // rt still has 3 stages
SetAssertHandler(nullptr);
```

**The contract.** `IsRayTracingStage` is true for the six ray tracing kinds only. Each `AddShader` appends one stage
and returns its index; a kind that is not a ray tracing kind asserts, adds nothing and returns `VK_SHADER_UNUSED_KHR`.

More calls on the same `rt`, in order, with the handler still installed:

| The call | It returns | The stage it adds |
|---|---|---|
| `AddShader("shaders/lit.rchit", ShaderStage::ClosestHit, {{"SHADOWS", "1"}})` | 3 | ClosestHit, the file as given, the define `SHADOWS` = `1` |
| `AddShader("shaders/sky.rmiss.spv")` | 4 | Miss: `StageFromExtension` looks past `.spv` |
| `AddShader(FakeModule(4), ShaderStage::Callable)` | 5 | Callable, entry point `"main"`, the header's default |
| `AddShader("common.glsl")` | `VK_SHADER_UNUSED_KHR` | none: an assertion, "common.glsl: the extension names no shader stage: give the stage" |

The file form asks `StageFromExtension` ([Lesson 21, Step 8](lesson:21#step-8)) for the kind: `.rgen`, `.rmiss`,
`.rchit`, `.rahit`, `.rint` or `.rcall`, a `.spv` after it looked past, or nothing.

@byhand
Q: A version returns the number of stages after the append, not that number less one. What do the trace's `gen` and `sky` hold, and what does `rt.AddGeneralGroup(gen)` then name?
A: 1 and 2. The group names stage 1, the miss stage, and no group names the ray generation stage.
Q: A version of `IsRayTracingStage` leaves `Callable` out. What does the table's third call return?
A: `VK_SHADER_UNUSED_KHR`, with one more assertion: the callable stage is refused. The tests "Each stage gets its own Vulkan stage flag" and "A callable stage in a general group is fine" fail (`renders/mutations.out`, "8 stage: callable not ray tracing").

**Also required.** The four `AddShader` share the private `AddStage(ShaderStageDesc stage)` the header declares:
the refusal is written once. The test counts the assertions and does not read their messages: the messages are
checked only by reading them. The entry point is copied into the stage, a `std::string` of its own: `Build` hands it to
Vulkan long after a caller's temporary string is gone.

**Write** `IsRayTracingStage`, the private `AddStage` and the four `AddShader`, in the new `RtPipelineBuilder.cpp`.

@details Need a reminder? std::optional
`StageFromExtension` returns a `std::optional<ShaderStage>`: a kind, or nothing. `if (!stage)` asks whether it is
empty, and `*stage` gives the kind inside. Ask before you read it.
@end

@nudge
Four `AddShader` and one refusal. Where does the refusal live, so that it is written once?

@nudge
A `ShaderStageDesc` holds vectors. How does it go onto the end of the list without a copy?

@mine

@seen Two: the six stage flags, and shaders from a path, code or a module, the vertex stage refused.

## Step 9 · Groups {think sim=9} `uint32_t AddGeneralGroup(uint32_t stage);   uint32_t AddTriangleHitGroup(uint32_t closestHit, uint32_t anyHit = VK_SHADER_UNUSED_KHR);   uint32_t AddProceduralHitGroup(uint32_t intersection, uint32_t closestHit = VK_SHADER_UNUSED_KHR, uint32_t anyHit = VK_SHADER_UNUSED_KHR);`

Each function appends one `VkRayTracingShaderGroupCreateInfoKHR` to the description's groups and returns its index:
the number a binding table's record names its group by (Lesson 123). They take stage indices as `AddShader` returned
them. `VK_SHADER_UNUSED_KHR` is the largest `uint32_t`, 4294967295, so it can never be a stage's index:

```
RtPipelineBuilder rt;
uint32_t gen = rt.AddShader(FakeModule(1), ShaderStage::RayGeneration);   // stage 0
uint32_t sky = rt.AddShader(FakeModule(2), ShaderStage::Miss);            // stage 1
uint32_t lit = rt.AddShader(FakeModule(3), ShaderStage::ClosestHit);      // stage 2
uint32_t g0 = rt.AddGeneralGroup(gen);       // g0 0: GENERAL, generalShader 0, the other three unused
uint32_t g1 = rt.AddGeneralGroup(sky);       // g1 1: GENERAL, generalShader 1, the other three unused
uint32_t g2 = rt.AddTriangleHitGroup(lit);   // g2 2: TRIANGLES_HIT_GROUP, closestHitShader 2, the other three unused
```

"Unused" is `VK_SHADER_UNUSED_KHR`. Every group's `sType` is
`VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR`.

**The contract.** Each group has its type, the stages given in the fields its type uses, and `VK_SHADER_UNUSED_KHR` in
every other field. Nothing is checked here: a group is kept as asked, and `Validate` (Step 12) says what is wrong.

More calls on the same `rt`, in order:

| The call | It returns | The group |
|---|---|---|
| `AddTriangleHitGroup(lit, lit)` | 3 | TRIANGLES_HIT_GROUP, closest hit 2, any hit 2: the closest hit first, the any hit second |
| `AddProceduralHitGroup(sky, lit)` | 4 | PROCEDURAL_HIT_GROUP, intersection 1, closest hit 2, any hit and general unused |
| `AddGeneralGroup(7)` | 5 | GENERAL, generalShader 7: kept, though `rt` has three stages |

The second and third rows are wrong pipelines: a miss stage as an intersection, and a stage that does not exist. The
builder keeps them, so that `Validate` can say every fault at once.

@byhand
Q: A version starts each group from `{}` and sets only its `sType`, its type and the fields its type uses. What is `g1`'s `closestHitShader`, and which stage does that name?
A: 0: stage 0, the ray generation stage. Step 3 measured the layer reporting three rules for groups like that.
Q: `rt.AddTriangleHitGroup(lit)` gives no any hit. Where does the group's `anyHitShader` get `VK_SHADER_UNUSED_KHR`?
A: From the header's default argument: the function receives `VK_SHADER_UNUSED_KHR` and stores it as given.

**Also required.** The test reads every group's `sType`; with a zero `sType` the structure is not a group to the
driver (`VUID-VkRayTracingShaderGroupCreateInfoKHR-sType-sType`).

**Write** the three, with one helper above them that makes a group of a given type with all four fields unused.

@details Need a reminder? The unnamed namespace
A function written inside `namespace { ... }` in a .cpp file is seen only in that file. Lesson 21's builder keeps its
small [[helpers]] that way, so two files can each have a [[helper]] of the same name.
@end

@nudge
Three functions and one rule, "every field unused but mine". Where does the rule live, so that it is written once?

@nudge
After `push_back`, what is the new group's index?

@mine

@seen Five: the three tests that read the groups' fields.

## Step 10 · The setters {quick sim=10} `RtPipelineBuilder& SetMaxRecursionDepth(uint32_t depth);   RtPipelineBuilder& AddDynamicState(VkDynamicState state);   RtPipelineBuilder& AddFlags(VkPipelineCreateFlags flags);   the six other setters`

The nine setters store into the description and return the builder, so calls chain, as in Lesson 21's builder:

```
RtPipelineBuilder rt;
rt.SetMaxRecursionDepth(2);                                            // maxRecursionDepth 2
rt.AddFlags(VK_PIPELINE_CREATE_RAY_TRACING_SKIP_AABBS_BIT_KHR);         // flags: SKIP_AABBS
rt.AddFlags(VK_PIPELINE_CREATE_RAY_TRACING_NO_NULL_MISS_SHADERS_BIT_KHR);  // flags: SKIP_AABBS and NO_NULL_MISS_SHADERS
rt.AddDynamicState(VK_DYNAMIC_STATE_RAY_TRACING_PIPELINE_STACK_SIZE_KHR)
  .AddDynamicState(VK_DYNAMIC_STATE_RAY_TRACING_PIPELINE_STACK_SIZE_KHR);  // dynamicStates: the one state, once
```

**The contract.** The depth, a [[layout]] of yours (`SetLayout`), a cache and a debug name are stored, a later call
replacing an earlier one. Flags are ORed in; a dynamic state already listed is not listed again; the other three append.

**Also required.** `AddDescriptorSetLayout` appends a set layout, the first being set 0. `AddPushConstantRange`
appends a `VkPushConstantRange` of the stages, the offset and the size given; the test uses offset 0, so the offset
is checked only by reading it. `AddExtensionStruct` hands your structure to `AppendExtensionStruct`
([Lesson 06, Step 14](lesson:6#step-14)), which keeps your structures in order and refuses a null one or one given
twice; it is declared in `Devices/FeatureChain.hpp`, which the file must include. Vulkan forbids a dynamic state listed
twice (`VUID-VkPipelineDynamicStateCreateInfo-pDynamicStates-01442`).

**Write** the nine setters.

@mine

@seen Seven: the flags and the dynamic state, and the remaining setters.

## Step 11 · The create-info {think sim=11} `void AssembleRayTracingPipeline(const RayTracingPipelineDesc& desc, std::span<const VkShaderModule> modules, VkPipelineLayout layout, RtPipelineAssembly& out);`

`AssembleRayTracingPipeline` fills an `RtPipelineAssembly` with the `VkRayTracingPipelineCreateInfoKHR` that
`vkCreateRayTracingPipelinesKHR` reads, and with the arrays it points at: one `VkPipelineShaderStageCreateInfo` a stage,
and the groups. `Build` passes it the modules it made, one entry a stage, null where it made none, and the pipeline
layout. It is a free function, so the tests read exactly what `Build` will hand Vulkan, with no GPU.

The create-info points at arrays, as Lesson 21's graphics create-info does ([its Step 2](lesson:21#step-2)). A pointer
into a vector is only good once the vector has stopped growing, so the assembly holds the arrays and cannot be copied
or moved. `FakeLayout(0x1A)` is a made-up [[layout]] handle, the number 0x1A:

```
RtPipelineBuilder rt;
uint32_t gen = rt.AddShader("gen.rgen");                              // stage 0: a file, no module yet
uint32_t lit = rt.AddShader(FakeModule(7), ShaderStage::ClosestHit);  // stage 1: module 7, yours
rt.AddGeneralGroup(gen);
rt.AddTriangleHitGroup(lit);
rt.SetMaxRecursionDepth(2);
const VkShaderModule made[] = {FakeModule(5), VK_NULL_HANDLE};       // as from Build: 5 for stage 0, none for stage 1
RtPipelineAssembly assembly;
AssembleRayTracingPipeline(rt.Desc(), made, FakeLayout(0x1A), assembly);
    // assembly.info: stageCount 2, pStages assembly.stages.data(); groupCount 2, pGroups assembly.groups.data()
    // pStages[0]: RAYGEN_BIT, module 5, pName the description's "main"; pStages[1]: CLOSEST_HIT_BIT, module 7, its own
    // maxPipelineRayRecursionDepth 2, layout 0x1A, basePipelineIndex -1
    // pDynamicState null: no dynamic states; pNext null: no structures of yours
```

**The contract.** One stage create-info a stage, in order, with its `sType`, the bit `ToVulkan` gives for its kind
([Lesson 21, Step 8](lesson:21#step-8)), its entry point and its module. The module is the entry of `modules` at the
stage's position when there is one and it is not null, otherwise the stage's own. The groups copied; the rest from the
description and arguments.

`pName` points at the description's own string, so the description must outlive the assembly (the
header's warning). Further cases:

| The call | What changes in `assembly.info` |
|---|---|
| `rt.AddDynamicState(VK_DYNAMIC_STATE_RAY_TRACING_PIPELINE_STACK_SIZE_KHR)` first | `pDynamicState` is `&assembly.dynamic`: 1 state, the stack size |
| `rt.AddExtensionStruct(&iface)` first, `iface` a structure of yours | `pNext` is `&iface`, chained by `LinkExtensionStructs` ([Lesson 06, Step 14](lesson:6#step-14)) |
| `made` empty, `{}` | `pStages[0].module` is the stage's own, null: a file has none until `Build` |

The base pipeline index is -1, "no base pipeline": Vulkan reads it only for a pipeline made as a variation of another.

@byhand
Q: `made` holds `{VK_NULL_HANDLE, FakeModule(5)}`. What are `pStages[0].module` and `pStages[1].module`?
A: Null, then 5. Stage 0 is a file: its entry is null and it has no module of its own until `Build`. Stage 1's entry is not null, so it is taken before your module 7.
Q: A version takes `modules[i]` whenever there is an entry, null or not. What is `pStages[1].module` in the trace?
A: Null: the module of yours is lost, and Vulkan would be handed a stage with no module.

**Also required.** Every stage create-info carries its `sType`; the test checks each. The stages are emptied before
they are filled, so an assembly filled twice holds one pipeline's stages: no test fills one twice, so that is checked
only by reading it.

**Write** `AssembleRayTracingPipeline`.

@nudge
Which two pointers must wait until both vectors are filled?

@nudge
What tells "the caller gave a module for this stage" apart from "the caller gave nothing here"?

@mine

@seen Eleven: the numbering, the `sType`s, the entry point and the create-info.

## Step 12 · The check {think sim=12} `std::vector<std::string> Validate(uint32_t deviceMaxRecursion) const;`

`Validate` says every rule the stages and groups break, one sentence each, in a fixed order; an empty list means the
pipeline can be built. It is given the device's `maxRayRecursionDepth` rather than the device, so the tests call it
with no GPU. It says the three mistakes of Step 5 that Vulkan built, and the other rules a group must keep:

```
RtPipelineBuilder rt;
uint32_t sky = rt.AddShader(FakeModule(1), ShaderStage::Miss);         // stage 0
uint32_t lit = rt.AddShader(FakeModule(2), ShaderStage::ClosestHit);   // stage 1
rt.AddGeneralGroup(lit);             // group 0: a closest hit in a general group
rt.AddTriangleHitGroup(sky, 5);      // group 1: a miss stage as its closest hit; an any hit, stage 5 of 2
rt.SetMaxRecursionDepth(4);
std::vector<std::string> problems = rt.Validate(3);
    // problems, in this order:
    //   "group 0: a general group's stage must be ray generation, miss or callable; stage 1 is a closest-hit stage"
    //   "group 1: its closest hit, stage 0, is a miss stage"
    //   "group 1: stage 5 does not exist; there are 2"
    //   "no ray generation group: nothing can start a ray"
    //   "recursion depth 4 exceeds the device's 3"
```

**The contract.** Group by group from 0, each stage a group names (closest hit, then any hit, then intersection): is
it a stage, and of the kind its field wants? A procedural group needs an intersection. Then a ray generation group, then
the depth.

An index past the end names no stage, so its kind is never read: "stage 5 does not exist; there are 2" is said
instead. A kind is said with `NameOf` (Lesson 21, Step 8: "Closest-hit", "Any-hit", "Miss"), its first letter in lower
case.

| The description, each with a ray generation group first | `Validate`'s sentences |
|---|---|
| ray generation, miss, closest hit (the usual trio), depth 2, `Validate(2)` | none: equal to the limit is allowed |
| the trio, depth 2, `Validate(1)` | "recursion depth 2 exceeds the device's 1" |
| the trio and a general group of a callable stage | none |
| a triangles hit group whose any hit is a closest-hit stage | "group 1: its any hit, stage 1, is a closest-hit stage" |
| a procedural group whose intersection is an any-hit stage | "group 1: its intersection, stage 1, is an any-hit stage" |
| a procedural group with a closest hit and no intersection | "group 1: a procedural hit group needs an intersection stage" |
| a procedural group whose any hit and intersection are both a miss stage | "group 1: its any hit, stage 1, is a miss stage", then "group 1: its intersection, stage 1, is a miss stage" |
| the trio and a general group of stage 3 | "group 3: stage 3 does not exist; there are 3" |

A ray generation stage in no group gives "no ray generation group: nothing can start a ray": the stage alone starts no
ray (Step 5).

@byhand
Q: A version stops walking the groups once it has a sentence. How many sentences does the trace's `rt` give, and which are lost?
A: Three: group 0's sentence, then the pipeline's two. Group 1's two sentences are lost.
Q: A version writes "a " before every kind. Which sentence of the table changes?
A: The intersection row: "is a any-hit stage". The test of the wrong kinds fails (`renders/mutations.out`, "12 validate: one article for all").
Q: A version counts an index as a stage when it is below or equal to the count. Which row reads a stage that is not there?
A: The last: stage 3 of 3 is past the end, and its kind would be read from beyond the list. The test "A stage index out of range is reported" catches it (`renders/mutations.out`, "12 validate: index <=").

@details Deeper: the Vulkan rules behind the sentences
A general group's stage must be ray generation, miss or callable
(`VUID-VkRayTracingShaderGroupCreateInfoKHR-type-03474`). A hit group's closest hit and any hit, when they are not
`VK_SHADER_UNUSED_KHR`, must be of their kinds (VUIDs 03478 and 03479). A procedural group must have an intersection
stage (VUID 03476). The depth must be "less than or equal to" the device's limit (VUID 03589), so equal is allowed.
@end

**Write** `Validate`, with one helper above it that gives a kind's words, "a miss stage".

@details Need a reminder? A lambda that uses the function's locals
`auto exists = [&](uint32_t index) { ... };` inside a function makes a small function, `exists(i)`, that can read and
change that function's locals, here the list of sentences, through `[&]`. Two of them keep a loop body short.
`std::tolower` takes an `int`: give it a `char` as `unsigned char` first, since a negative value is undefined for it.
@end

@nudge
A hit group's closest hit and any hit ask the same two questions. How do you write them once?

@nudge
Where in the loop does "a general group of a ray generation stage was seen" get noted, and where is it read?

@mine

@seen Twenty: every test of the check. The four GPU tests need `Build`.

## Step 13 · Build {think sim=13} `Core::Result<Pipelines::Pipeline> Build(const Devices::Device& device) const;`

`Build` turns the description into a `Pipeline` with the ray tracing bind point, or into one error that says what
stopped it. It is the only function here that creates anything: a module for each stage that came as words or as a
file, the pipeline layout unless you gave one, and the pipeline. The modules it made are gone when it returns; a
module of yours and a [[layout]] of yours are left as they were.

The loader exports no ray tracing function, so `vkGetDeviceProcAddr` asks the device for
`vkCreateRayTracingPipelinesKHR`; a device without `VK_KHR_ray_tracing_pipeline` answers null. The device's own
`maxRayRecursionDepth` comes from `VkPhysicalDeviceRayTracingPipelinePropertiesKHR`, chained to a
`VkPhysicalDeviceProperties2` and read with `vkGetPhysicalDeviceProperties2`: 31 here.

In this trace `device` has the three ray tracing extensions and their features, as the GPU tests make it. `gen` is a
`ShaderCode` of the tests' ray generation shader; `missModule` and `hitModule` are modules of yours, made from the
tests' miss and closest-hit shaders; `sceneLayout` is the set layout those shaders read:

```
RtPipelineBuilder rt;
rt.AddGeneralGroup(rt.AddShader(gen));
rt.AddGeneralGroup(rt.AddShader(missModule, ShaderStage::Miss));
rt.AddTriangleHitGroup(rt.AddShader(hitModule, ShaderStage::ClosestHit));
rt.AddDescriptorSetLayout(sceneLayout);
Result<Pipeline> traced = rt.Build(device);   // a pipeline, BindPoint() RAY_TRACING_KHR, a pipeline layout Build made
                                              // one module made from gen's words, and destroyed before Build returned
rt.SetMaxRecursionDepth(32);
Result<Pipeline> deep = rt.Build(device);     // an error, InvalidArgument: "the ray tracing pipeline description is
                                              //   not valid:", then "  recursion depth 32 exceeds the device's 31"
```

**The contract.** First the create function, asked of the device; then `Validate` against the device's limit; then
a module a stage, the [[layout]], `AssembleRayTracingPipeline` (Step 11) and one create call. Every failure has the
context `Could not build the ray tracing pipeline`.

| What went wrong | The error returned |
|---|---|
| a description `Validate` refuses | `InvalidArgument`: "the ray tracing pipeline description is not valid:", then each sentence on a line of its own, after two spaces |
| a device made without `VK_KHR_ray_tracing_pipeline` | `ExtensionMissing`: "vkCreateRayTracingPipelinesKHR is not available: enable VK_KHR_ray_tracing_pipeline" |
| a stage's file that does not exist | `LoadShaderCode`'s `FileNotFound`, with the context added |
| `vkCreatePipelineLayout` or the create call refused (not run: no test makes the driver refuse) | `VulkanCallFailed`, naming the call |

A module made here: SPIR-V words through `ShaderModule::Create` ([Lesson 21, Step 11](lesson:21#step-11)); a file
through `LoadShaderCode` ([Lesson 21, Step 10](lesson:21#step-10)) with its kind and defines, then
`ShaderModule::Create`. Each is kept until the create call has read it. A [[layout]] of yours goes into the pipeline
with a deleter that has no device, so the pipeline never destroys it; one made here, with one that has the device.

@byhand
Q: A version skips `Validate` and lets the driver decide. In an app, whose messenger (FRG's) answers `VK_FALSE`, what is `deep`?
A: A pipeline, built with success: Step 5 measured lavapipe building recursion 32 of 31. Under the tests' messenger the layer reports the depth and stops the call, `VK_ERROR_VALIDATION_FAILED` (`renders/make_stop.out`, case 5). The test "Build refuses a pipeline the device cannot build" fails all the same (`renders/mutations.out`, "13 build: validation skipped"): its last check is that the layer reported no error.
Q: `deep`'s description built on a device without `VK_KHR_ray_tracing_pipeline`. Which error comes back?
A: `ExtensionMissing`, not `InvalidArgument`: the create function is asked before `Validate`, so the description is never checked.
Q: A version gives your [[layout]] a deleter that has the device. Which test fails?
A: None: no test uses a [[layout]] of yours after its pipeline is gone (`renders/mutations.out`, "13 build: your [[layout]] destroyed", MISSED). It is checked only by reading it.

**Also required.** `Build`'s own failures (the extension, the description, a Vulkan call) are logged at Error, once. A
module that could not be made was logged already where it failed, by `CompileGlsl`, `LoadShaderCode` or
`ShaderModule::Create`. So it gets the context and is returned, not logged again (as in Lesson 21's `Build`,
[its Step 24](lesson:21#step-24)). The pipeline is named with the description's debug name through the device's
`SetObjectName` ([Lesson 15, Step 11](lesson:15#step-11)). The create call goes through the description's cache.
Success is logged at Info, "Ray tracing pipeline built: 3 stages, 3 groups" (in `sim/final.txt`). No test reads the
log, the name or the cache: those are checked only by reading them. No test runs `Build` on a device without the
extension or with a limit other than 31: the extension check and the limit read are checked only by reading them too.

**Write** `Build`.

@nudge
`Pipeline`'s members are private. What lets `Build` fill them?

@nudge
A module made here must outlive the create call and die with `Build`. Where do you keep it, and what do you take from
it before you move it there?

@nudge
Each of `Build`'s own failures adds the context and logs. How do you write that once?

@mine

@seen All 24: the pipeline built with three groups and three different group [[handles]], rays traced through it, stages from words and from a file, and the two refusals.

# Run the tests

## Step 14 · Run the tests {quick}

```
cd frg
TestEngine.bat 119
TestEngine.bat 119 upto
```

The first runs this lesson's tests; the second, this lesson's and every one before it.

@tests
Each stage gets its own Vulkan stage flag | the flags
Stages and groups are numbered in the order they are added | numbering
A general group marks every other field unused | general
A triangles hit group has no general or intersection stage | triangles
A procedural hit group names its intersection stage | procedural
Every structure carries its sType | sType
The usual trio validates clean | clean
A general group around a hit stage is reported | general kind
A hit group naming the wrong kind of stage is reported | hit kinds
A stage index out of range is reported | out of range
Recursion deeper than the device allows is reported | recursion
A pipeline without ray generation is reported | no ray generation
A callable stage in a general group is fine | callable
Flags add up, and a dynamic state is listed once | setters
A procedural hit group without an intersection stage is reported | no intersection
Every problem is said, the groups' in order, then the pipeline's | every problem
Shaders come from a path, code or a module — and only ray tracing stages | the shaders
The entry point's name belongs to the builder, not to your string | the entry point
The ray tracing create-info carries stages, groups, recursion, [[layout]] and your structures | the create-info
A ray tracing pipeline is built with the groups asked for | built
Traced rays hit the triangle where it is, and miss everywhere else | traced
Stages given as SPIR-V or as a file are made into modules for the pipeline | the modules
Build refuses a pipeline the device cannot build | refused
The remaining ray tracing setters land in the description | the rest

**Done when** all 24 pass, and `TestEngine.bat 119 upto` passes too. Four need a GPU with ray tracing pipelines; on
another GPU they are skipped, and say why.

**What the tests do not pin**: a push-constant range's offset (the test's is 0); an assembly filled twice; `Build`
without the extension (the course's GPU has it), with a limit other than 31, with a cache, or with a stage whose module
cannot be made; `vkCreatePipelineLayout` or the create call refusing; a [[layout]] of yours after its pipeline is gone;
a file whose extension names no stage; a procedural group's any hit; a null `pDynamicState`; and what `Build` logs.

@details Deeper: how the tests themselves were tested
`renders/mutations.py` makes 56 small changes to the [[reference]] engine's code for this lesson, each breaking one rule
of one step, and `renders/mutations.out` says which test caught each. Here, with this lesson's 24 tests and the 4 of
`TestCraft.cpp`, they caught 47. The other 9 pass every test. They are the rules the steps call "checked only by
reading", among them:

- a push range's offset lost;
- `Build` leaving a log line out or writing one twice;
- a [[layout]] of yours destroyed with the pipeline.
@end

@box At work
A renderer's ray tracing pipeline has a few ray generation shaders, one for each pass, a miss shader for each kind of
ray, and a hit group for each material, often hundreds. Lesson 123's binding table is laid out from the builder's
indices. A hit group in the wrong slot there draws the wrong material, and no error says so.
@end

# Where this shows up next

- [Lesson 120](lesson:120) writes the ray generation and miss shaders, and builds its pipeline with this builder.
- [Lesson 121](lesson:121) adds closest-hit and any-hit shaders, and [Lesson 122](lesson:122) intersection shaders.
- [Lesson 123](lesson:123) lays out the shader binding table from the group handles.
