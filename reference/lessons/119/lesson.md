lesson: 119
title: The ray tracing pipeline builder
emoji: 🚧
kind: Engine
time: about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then six steps, each tested.

# Warm-up

One fixit from Lesson 118, about ten minutes. A colleague's placement puts two structures in the same bytes. Before you
open a hint, say what `320 & ~255` is.

@fixit 118a

# Before you start

@outcome
A builder for ray tracing pipelines: shader stages, the groups that name them, the create-info Vulkan reads, a check
of the rules the groups' stages must keep, and the pipeline built. Measured first, on the course's GPU: Lesson 114's three
arrows traced by a pipeline of three stages and three groups, then with the groups and stages broken one way at a time.
Then `RtPipelineBuilder.cpp`, in six steps.

**Time:** about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then six steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Stages, groups and a binding table {background}

Lessons 114 to 118 traced rays with a ray query, from a compute shader that decides everything itself. A **ray tracing
pipeline** splits the work into stages the GPU calls: a **ray generation** shader starts each ray with `traceRayEXT`; when
the ray hits, a **closest-hit** shader runs for the nearest hit; when it hits nothing, a **miss** shader runs. Any-hit
and intersection stages come in Lessons 121 and 122. A callable stage, which another shader calls with
`executeCallableEXT`, has a general group of its own and a region of the table (Lesson 123); the course writes none.

The pipeline is made of a list of stages and a list of **groups**. A group names stages by their index in the list: a
**general** group one ray generation, miss or callable stage; a **triangles hit** group a closest hit and an any hit,
either one optional; a **procedural hit** group an intersection as well. Vulkan then gives one **handle** a group, in group
order, and the **shader binding table** holds copies of them, its records, in regions the trace is given: which group
starts the rays, which ones a miss and a hit run. A group's handle can be in many records, or in none.

@figure pieces

## Step 2 · Measured: the pipeline as the lesson builds it {background}

Lesson 114's three arrows, three stages and three groups, and a minimal binding table, one record a region; the ray
generation shader writes what the **payload** holds after the trace (the payload is the variable a ray carries out to
the shader it runs, and back); the closest-hit shader sets it to the [[instance]]'s custom index plus one, the miss
shader to 9 (`renders/measure119.cpp`, run by `renders/make.sh` with the validation layer 1.4.357 on lavapipe, that is
llvmpipe, a software GPU, Vulkan 1.4.318; everything it printed is in `renders/make.out`). Its messenger asks for the
layer's errors only, so "layer: nothing" in the output means no error was reported. It answers `VK_FALSE`, as the
specification asks of an application: the layer reports what is wrong, and the call still goes on to the driver. So
each case below shows what the driver did with it; Step 5 shows what changes under the course's tests.

@terminal renders/make.out 1-9

@image 119-right.png The trace, four times as large: the arrows from the closest-hit shader, the background from the miss shader.

The same 125, 128 and 122 pixels as Lesson 114's ray query, and every other ray ran the miss shader. Each handle is 32
bytes. The stride between records must be a multiple of 16, the handle alignment; here it is 32, one handle, so no
record runs into the next. Each region starts at a multiple of 32, the base alignment.

## Step 3 · Measured: the fields not used, left at 0 {background}

@figure fields

@terminal renders/make.out 10-18

A group zeroed but for its `sType` (the output's "value-initialised") has every stage field 0, and 0 names stage 0. The layer (1.4.357) reported four errors of
three rules, each rule printed once: "If type is
VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR then closestHitShader, anyHitShader, and intersectionShader must be
VK_SHADER_UNUSED_KHR" (`VUID-VkRayTracingShaderGroupCreateInfoKHR-type-03475`), and the two for the hit group. The
trace was right, the same pixel counts as Step 2: on this GPU the stray indices did nothing. A field not used is `VK_SHADER_UNUSED_KHR`, set.

## Step 4 · Measured: the miss stage given the ray generation flag {background}

@terminal renders/make.out 19-22

The miss shader's module has a miss entry point; told it is a ray generation stage, the pipeline could not be made:
`VK_ERROR_UNKNOWN` from the driver, which says nothing, and the layer (1.4.357) gave the reason, "pName must be the
name of an OpEntryPoint in module with an execution model that matches stage"
(`VUID-VkPipelineShaderStageCreateInfo-pName-00707`). The stage flag comes from the stage's kind, and the builder takes
the kind with the shader.

## Step 5 · Measured: three mistakes the pipeline was built with {background}

@terminal renders/make.out 23-38

The hit group's closest hit naming the miss stage: built, the layer reported
`VUID-VkRayTracingShaderGroupCreateInfoKHR-closestHitShader-03478`, and no shader set the payload of the 375 rays that hit an arrow: it came back 0,
as the ray generation shader had set it (the output's "nothing written"). The **recursion depth** counts how deep
rays are traced from inside shaders: the ray generation shader is at depth 0, a shader its ray runs at depth 1, a shader
run by a ray traced from there at depth 2; a pipeline states the deepest it will go, and 1 means only the ray generation
shader traces. Recursion one deeper than the device's 31: built and traced, the layer reported
`VUID-VkRayTracingPipelineCreateInfoKHR-maxPipelineRayRecursionDepth-03589`. No ray generation group: built, and the
layer reported no error. The specification (Vulkan-Docs 1.4.357) asks for a ray generation stage, not a group: "the
stage member of at least one element of pStages ... must be VK_SHADER_STAGE_RAYGEN_BIT_KHR"
(`VUID-VkRayTracingPipelineCreateInfoKHR-stage-03425`), and that stage was still in the list. But with no group for it,
there is no handle to start a ray with. Vulkan returned success all three times.

The course's tests answer the layer's messenger with `VK_TRUE`, and then the layer stops the call it reported: nothing
reaches the driver. The same program run that way (`STOP=1`; `renders/make_stop.out`, the same layer and GPU):

@terminal renders/make_stop.out 21-32

The first two were stopped, `VK_ERROR_VALIDATION_FAILED`, and nothing was made; the third was still built, with
success, since the layer reports no error for it. With no layer nothing stops them: the driver gets all three, as it did in
`renders/make.out`'s run, where the messenger answers `VK_FALSE`. The
builder's check says each one before Vulkan is asked, with the layer or without it.

## Step 6 · What the framework decides {background}

- **Stages**: a file, SPIR-V or a module of yours, each with its kind; a stage that is not a ray tracing stage is a
  bug, an assertion, and nothing is added. Each `AddShader` and each `Add...Group` returns the index, since groups and the table name things by it.
- **Groups**: every stage field `VK_SHADER_UNUSED_KHR` but the ones the group uses.
- **The create-info**: assembled from the description, the modules given replacing the stages' own.
- **The check**: every group's indices and kinds, then a ray generation group and the recursion, one sentence each.
- **Build**: the function looked up, the check against the device's limit, the modules made, the [[layout]] made unless
  given, and the pipeline.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/RayTracing/RtPipelineBuilder.cpp` (new) | stages; groups; the setters; the create-info; the check; Build | 8 to 13 |

The file's functions go in the module's namespace, `FRG::RayTracing`, which `RtPipelineBuilder.hpp` declares them in.
The file starts with the module's `Pch.hpp`, then `RayTracing/RtPipelineBuilder.hpp`, and names the four modules it
uses with `using namespace` lines: `FRG::Core` (`Result`, `Error`, the log, `AssertionFailed`), `FRG::Devices`
(`Device`, and Lesson 06's [[helpers]] for structures of yours), `FRG::Shaders` (`ShaderStage` and its [[helpers]],
`ShaderModule`, `LoadShaderCode`) and `FRG::Pipelines` (`Pipeline` and `ShaderStageDesc`, which the graphics builder
of Lesson 21 already uses).

`RtPipelineBuilder.hpp` is given, with `RayTracingPipelineDesc`, `RtPipelineAssembly`, the builder and the sentences
`Validate` gives. Run `TestEngine.bat 119` (Linux: `./TestEngine.sh 119`) before writing anything. All 24 tests wait:

@terminal sim/step-0.txt 3-81

# Part 3 · Build it

## Step 8 · Stages {think} `bool IsRayTracingStage(Shaders::ShaderStage stage) noexcept;   uint32_t AddShader(const std::filesystem::path& file);   the three other AddShader`

@job
`IsRayTracingStage` says whether a `ShaderStage` is one of the six ray tracing stages. The four `AddShader` add a stage
to the builder's description: from a file whose extension names the stage; from a file, a stage you name and its
defines; from SPIR-V already in memory, a `ShaderCode`; or from a module of yours, with its stage and entry point. Each
returns the index the stage was given, or `VK_SHADER_UNUSED_KHR` when nothing was added. They go in the new
`RtPipelineBuilder.cpp`, with the private `AddStage` that the four share.

@idea
1. **A stage is written down, not loaded.** `AddShader` loads and compiles nothing: it keeps where the code will come
   from, in a `ShaderStageDesc`, the graphics builder's description of one stage (Lesson 21): its kind, and a file
   with its defines, or SPIR-V words, or a module with its entry point. `Build` makes the modules later (Step 13), when
   it has a device. So the four `AddShader` differ only in which fields they fill.
2. **One private `AddStage` for all four.** Every way in ends with the same three things: refuse a stage that is not a
   ray tracing stage, append the rest, return the index. Written once, the refusal cannot be forgotten in one of the
   four.
3. **A wrong stage is a bug, so an assertion.** A vertex or fragment stage in a ray tracing pipeline is a mistake in the
   caller's code, not something that happens at run time, so it is reported with `AssertionFailed`
   ([Lesson 05, Step 18](lesson:5#step-18): it logs the failure, then calls the handler installed, as the tests do,
   or with none breaks into a debugger if one is attached and stops the program), not returned as an error.
   `IsRayTracingStage` is the question asked: is the kind one of the six? When it is not, nothing is added, and the
   answer is `VK_SHADER_UNUSED_KHR`, the value a group's field takes for "no stage": a group made from it names
   nothing, rather than stage 0.
4. **The kind comes with the shader.** For a file alone, `StageFromExtension` ([Lesson 21, Step 8](lesson:21#step-8))
   gives the kind from the extension (`.rmiss` is a miss stage, and a `.spv` after it is looked through), or nothing
   when the extension names no stage: the caller's mistake again, an assertion. Every other form is given its kind.
   Step 4 measured why it must be right: told a miss shader was a ray generation stage, Vulkan could not make the
   pipeline, and its result said nothing of why.
5. **The index is the answer.** Groups name stages by their position in the list (the figure), so each `AddShader`
   returns it, 0 for the first. That is why these calls do not chain.
6. **The entry point is copied.** A module of yours comes with the name of its entry point. Vulkan reads that name in
   `Build`'s create call, long after `AddShader` returned, when a pointer into the caller's string could point at
   freed memory. So the description keeps a `std::string` of its own.

@figure pieces

@plan
1. `IsRayTracingStage`: return true when the stage is `ShaderStage::RayGeneration`, `ShaderStage::Miss`,
   `ShaderStage::ClosestHit`, `ShaderStage::AnyHit`, `ShaderStage::Intersection` or `ShaderStage::Callable`, and false
   for every other.
2. The private `AddStage`, given a filled `ShaderStageDesc`: if its kind is not a ray tracing stage, call
   `AssertionFailed` with the condition `"IsRayTracingStage(stage)"` and a message naming the kind with its `NameOf`,
   and return `VK_SHADER_UNUSED_KHR`.
3. Otherwise move the stage onto the end of the description's stages, and return its index: the number of stages less
   one.
4. `AddShader` with a file alone: ask `StageFromExtension` for the file's kind. If there is none, call
   `AssertionFailed` with a message naming the file, and return `VK_SHADER_UNUSED_KHR`. Otherwise return what
   `AddShader` with the file and that kind returns.
5. `AddShader` with a file, a kind and defines: a `ShaderStageDesc` holding the kind, the file as given and the defines
   (moved in); return what `AddStage` returns for it.
6. `AddShader` with a `ShaderCode`: a `ShaderStageDesc` holding the code's kind and a copy of its SPIR-V words; to
   `AddStage`.
7. `AddShader` with a module, a kind and an entry point: a `ShaderStageDesc` holding the kind, the module and the entry
   point (moved in); to `AddStage`.

@rules
`IsRayTracingStage` is true for the six ray tracing kinds and false for every other | the header: "True for the six ray tracing stages: ray generation, miss, closest hit, any hit, intersection, callable". The test checks that `ShaderStage::Callable` is one and `ShaderStage::Fragment` is not. `Callable` left out is caught by that test and by the test of a callable stage in a general group (`renders/mutations.out`, "8 stage: callable not ray tracing").
a stage that is not a ray tracing stage: an assertion, nothing added, `VK_SHADER_UNUSED_KHR` returned; a ray tracing stage, no assertion | the header: "A stage that is not a ray tracing stage is a bug: FRG_ASSERT". The test adds a vertex stage and expects exactly one assertion (it counts them; it does not read the message), that index, and still four stages. Every other test but two (the stage flags and the remaining setters, which add no stage) installs a handler that fails it when an assertion it did not expect fires; without a handler, `FRG_ASSERT` would stop the whole run. Any stage accepted is caught ("8 stage: any stage accepted").
`AddShader(file)`: the kind from the file's extension, then as `AddShader(file, kind)` | the header: "the stage from the extension". The test adds `shaders/gen.rgen` and `shaders/sky.rmiss` and expects the second to be a miss stage; the GPU test adds `frg_test119_sky.rmiss.spv`. The extension ignored is caught ("8 stage: the extension ignored"). No test gives a file whose extension names no stage: that assertion is checked only by reading it.
the file, the kind and the defines kept as given; nothing loaded | `Build` loads or compiles the file (Step 13). The test reads the path back exactly as given, and the define `SHADOWS` = `1`. Caught: "8 stage: file not kept", "8 stage: defines not kept".
a `ShaderCode`'s SPIR-V words and its kind kept | the test compares the words and the kind; the GPU test builds a pipeline from such a stage. Caught: "8 stage: code SPIR-V not kept", "8 stage: code stage not kept".
a module's entry point copied into the description | Vulkan reads it in `Build`'s create call. The test names the entry point with a temporary `std::string`, `"trace_main"`, and reads it back from the create-info (Step 11). Caught ("8 stage: entry point not kept").
each returns the stage's index in the list, 0 for the first | the header: they "return the index the stage or group was given — groups refer to stages by index". The test expects 0, 1, 2, 3. Caught ("8 stage: index off by one").

@checks Two tests that use these functions read the create-info as well, the stages' numbering and the entry point: they pass at Step 11.

@hint
`AssertionFailed` takes the condition, as text, and a message; `NameOf` (Lesson 21, Step 8) gives a stage's name for
it, as a `std::string_view`. `StageFromExtension` returns a `std::optional<ShaderStage>`, empty when the extension
names no stage. A `ShaderStageDesc` has `stage`, `file`, `defines`, `spirv`, `module` and `entryPoint`; `std::move` it
into the list, since it holds vectors.

@pseudo
IsRayTracingStage(stage):
    true for RayGeneration, Miss, ClosestHit, AnyHit,
             Intersection and Callable;  false otherwise

AddStage(stage):                                   (private)
    if not IsRayTracingStage(stage.stage):
        AssertionFailed("IsRayTracingStage(stage)",
                        "a " + NameOf(its kind)
                        + " shader is not a ray tracing stage")
        return VK_SHADER_UNUSED_KHR
    append stage to desc_.stages
    return its index, the number of stages less one

AddShader(file):
    stage = StageFromExtension(file)
    none: AssertionFailed(...);  return VK_SHADER_UNUSED_KHR
    return AddShader(file, stage)
AddShader(file, stage, defines) = AddStage({ stage, file, defines })
AddShader(code)                 = AddStage({ code.stage, code.spirv })
AddShader(module, stage, entry) = AddStage({ stage, module, entry })

@mine

@seen

## Step 9 · Groups {think} `uint32_t AddGeneralGroup(uint32_t stage);   uint32_t AddTriangleHitGroup(uint32_t closestHit, uint32_t anyHit = VK_SHADER_UNUSED_KHR);   uint32_t AddProceduralHitGroup(uint32_t intersection, uint32_t closestHit = VK_SHADER_UNUSED_KHR, uint32_t anyHit = VK_SHADER_UNUSED_KHR);`

@job
Each of the three appends one `VkRayTracingShaderGroupCreateInfoKHR` to the description's groups and returns its index:
`AddGeneralGroup` for one ray generation, miss or callable stage; `AddTriangleHitGroup` for a closest hit and an
optional any hit; `AddProceduralHitGroup` for an intersection, with an optional closest hit and any hit. They take stage
indices, as `AddShader` returned them, and check nothing: that is Step 12's `Validate`.

@idea
1. **Four stage fields, and the type says which count.** A group has `generalShader`, `closestHitShader`,
   `anyHitShader` and `intersectionShader`, each a stage index. A general group uses the first; a triangles hit group
   the closest hit and the any hit; a procedural hit group those two and the intersection (the figure).
2. **A field not used must say "no stage".** That is `VK_SHADER_UNUSED_KHR`, and 0 is not that: 0 is stage 0. Step 3
   measured groups zeroed but for their `sType`, their unused fields left at 0: the layer reported three rules broken.
3. **So every group starts with all four unused.** One small helper makes a group of a given type, with its `sType` and
   all four fields `VK_SHADER_UNUSED_KHR`; each of the three functions then sets only the fields its type uses. The rule
   is the same for every type, so it is written once.
4. **"None" is already the default.** The any hit, and a procedural group's closest hit, default to
   `VK_SHADER_UNUSED_KHR` in the header, so a triangles hit group with no any hit, the common case, comes out right with
   nothing more to write.
5. **Append, and return the index.** `vkGetRayTracingShaderGroupHandlesKHR` gives one handle a group, in group order,
   and the shader binding table's records are copies of them, placed region by region ([Lesson 123](lesson:123)). So a
   group's index is how a record names its group, and it is what the caller keeps: 0 for the first.
6. **Nothing is checked here.** A group naming the wrong stage is kept as asked. `Validate` (Step 12) says what is
   wrong with it, with every other fault, at once.

@figure fields

@plan
1. Above the three, in an unnamed namespace, a helper given a group type: a `VkRayTracingShaderGroupCreateInfoKHR` with
   every field zero, its structure type `VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR`, the type given,
   and all four stage fields `VK_SHADER_UNUSED_KHR`. Return it.
2. `AddGeneralGroup`: a group from the helper of type `VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR`, its general
   stage set to the stage given.
3. `AddTriangleHitGroup`: a group of type `VK_RAY_TRACING_SHADER_GROUP_TYPE_TRIANGLES_HIT_GROUP_KHR`, its closest hit
   and its any hit set to the two given.
4. `AddProceduralHitGroup`: a group of type `VK_RAY_TRACING_SHADER_GROUP_TYPE_PROCEDURAL_HIT_GROUP_KHR`, its
   intersection, its closest hit and its any hit set to the three given.
5. In each of the three: append the group to the description's groups, and return its index, the number of groups
   less one.

@rules
every group's `sType` is `VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR` | the specification requires it (`VUID-VkRayTracingShaderGroupCreateInfoKHR-sType-sType`): with a zero `sType` the structure is not a group to the driver. The test checks every group's. Caught (`renders/mutations.out`, "9 group: no sType").
every stage field is `VK_SHADER_UNUSED_KHR` but the ones the group's type uses | `VUID-VkRayTracingShaderGroupCreateInfoKHR-type-03475` for a general group's other three, `-type-03477` for a triangles hit group's intersection; Step 3 measured the layer reporting them. A hit group's `generalShader` has no such rule, only the specification's description of the member (Vulkan-Docs 1.4.357): the stage's index for a general group, "and VK_SHADER_UNUSED_KHR otherwise"; in Step 3 the layer reported nothing for it. The tests read all four fields of a general and a triangles hit group. Caught: "9 group: closest hit left 0", "9 group: intersection left 0".
a general group: type `VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR`, its `generalShader` the stage given | the test reads the miss group of a trio: type general, stage 1, the other three unused. Caught ("9 group: general stage lost").
a triangles hit group: type `VK_RAY_TRACING_SHADER_GROUP_TYPE_TRIANGLES_HIT_GROUP_KHR`, its `closestHitShader` and `anyHitShader` as given | the test reads all four fields. An any hit lost is caught by Step 12's test of the any-hit slot ("9 group: triangle any hit lost").
a procedural hit group: type `VK_RAY_TRACING_SHADER_GROUP_TYPE_PROCEDURAL_HIT_GROUP_KHR`, its `intersectionShader`, `closestHitShader` and `anyHitShader` as given | procedural geometry has no triangles: its intersection shader decides where a ray hits it. The test reads the type, the intersection, the closest hit and that `generalShader` is unused. Caught ("9 group: procedural intersection lost"). No test gives a procedural group an any hit: that field is checked only by reading it.
each returns the group's index in the list, 0 for the first | the header: they return "the index the stage or group was given", which the shader binding table (Lesson 123) refers to groups by. The numbering test expects 0 and 1. Caught ("9 group: index off by one").
every group is kept as asked, whatever its fields name | the tests of Step 12 build faulty groups with these functions and expect `Validate`'s sentences about them. A general group of a closest-hit stage dropped here is caught ("9 group: a general hit stage dropped").

@checks The test that every structure carries its sType reads the stages' too, from the create-info: it passes at Step 11, with the numbering test.

@hint
`VkRayTracingShaderGroupCreateInfoKHR` has `sType`, `type`, `generalShader`, `closestHitShader`, `anyHitShader` and
`intersectionShader`; `{}` makes one with every field zero. Each of the three then sets one, two or three fields,
appends, and returns `desc_.groups.size() - 1` as a `uint32_t`.

@pseudo
UnusedGroup(type):                            (unnamed namespace)
    g = a zeroed group, sType set, type = type
    all four stage fields = VK_SHADER_UNUSED_KHR
    return g

AddGeneralGroup(stage):
    g = UnusedGroup(GENERAL);  g.generalShader = stage
    append g;  return its index
AddTriangleHitGroup(closestHit, anyHit):
    g = UnusedGroup(TRIANGLES_HIT_GROUP)
    g.closestHitShader, g.anyHitShader = the two given
    append g;  return its index
AddProceduralHitGroup(intersection, closestHit, anyHit):
    g = UnusedGroup(PROCEDURAL_HIT_GROUP)
    g.intersectionShader, g.closestHitShader, g.anyHitShader
        = the three given
    append g;  return its index

@mine

@seen

## Step 10 · The setters {quick} `RtPipelineBuilder& SetMaxRecursionDepth(uint32_t depth);   RtPipelineBuilder& AddDynamicState(VkDynamicState state);   RtPipelineBuilder& AddFlags(VkPipelineCreateFlags flags);   the six other setters`

@job
The nine setters store into the builder's `RayTracingPipelineDesc` and return the builder, so that calls chain: the
recursion depth; the descriptor set layouts and push-constant ranges a [[layout]] is made from; a [[layout]] of yours; the
dynamic states; the flags; a pipeline cache; a debug name; and structures of yours for the create-info's chain. Nothing
is checked or created here.

@idea
1. **Collect now, make in `Build`.** The pattern of Lesson 21's graphics builder: each setter stores into the
   description and returns the builder, so calls chain; `Build` (Step 13) makes everything from what was collected.
   Most setters are one assignment or one append.
2. **One of each: a later call replaces.** The recursion depth, a [[layout]] of yours, a cache and a debug name: the
   description holds one of each.
3. **Lists: a call appends.** Descriptor set layouts and push-constant ranges are what `Build` makes the [[layout]]
   from, in order: the first set layout is set 0.
4. **Three need a thought about a second call.** Flags are bits, so a second flag adds to the first (OR), never
   replaces it. The same dynamic state given twice is still one state: Vulkan forbids a state listed twice
   (`VUID-VkPipelineDynamicStateCreateInfo-pDynamicStates-01442`). And a structure of yours goes in through
   `AppendExtensionStruct` ([Lesson 06, Step 14](lesson:6#step-14)), which keeps your structures in order and refuses a
   null one or one given twice; Step 11 links them.

@plan
1. `SetMaxRecursionDepth`, `SetLayout` and `SetCache`: store the value given in the description's matching field.
   `SetDebugName`: move the name given into the description's debug name.
2. `AddDescriptorSetLayout`: append the set layout to the description's set layouts.
3. `AddPushConstantRange`: append a `VkPushConstantRange` of the stages, the offset and the size given to the
   description's push-constant ranges.
4. `AddDynamicState`: append the state to the description's dynamic states only when the list does not hold it yet.
5. `AddFlags`: combine the flags given into the description's flags with OR.
6. `AddExtensionStruct`: give `AppendExtensionStruct` the description's list of structures and the structure.
7. Every setter returns the builder itself, by reference.

@rules
`SetMaxRecursionDepth`, `SetLayout`, `SetCache` and `SetDebugName` store their value, a later call replacing an earlier one | the description holds one of each. The test of the remaining setters reads back a [[layout]], a cache and the name `"paths"`; the recursion depth is read by Step 11's create-info and Step 12's `Validate`, whose tests fail when it is ignored (`renders/mutations.out`, "10 setter: recursion ignored").
`AddDescriptorSetLayout` appends | `Build` makes the [[layout]] from the list, in order. The GPU tests give their shaders' set layout this way; one not kept is caught ("10 setter: set layouts not kept").
`AddPushConstantRange` appends a range of the stages, the offset and the size given | the test adds one for ray generation, 8 bytes, and reads the stages and the size back. It uses offset 0, which a lost offset also gives ("10 setter: push offset lost (passes)"): the offset is checked only by reading it.
`AddDynamicState` adds a state only when it is not in the list yet | "Each element of pDynamicStates must be unique" (`VUID-VkPipelineDynamicStateCreateInfo-pDynamicStates-01442`). The test adds the stack-size state twice and expects one. Caught ("10 setter: dynamic state twice").
`AddFlags` ORs its flags into the description's | two calls with two flags mean both: the test adds `VK_PIPELINE_CREATE_RAY_TRACING_SKIP_AABBS_BIT_KHR` and then `VK_PIPELINE_CREATE_RAY_TRACING_NO_NULL_MISS_SHADERS_BIT_KHR`, and expects both. Caught ("10 setter: flags replaced").
`AddExtensionStruct` keeps your structure with `AppendExtensionStruct` | Lesson 06's rule for structures of yours: kept in order, a null or a repeated one refused, linked when the create-info is made. Step 11's test finds yours in the create-info's `pNext`. Caught ("10 setter: your structure not kept").

@checks

@hint
`std::find` over the dynamic states says whether one is there already: it returns their `end()` when it is not.
`AppendExtensionStruct` (and Step 11's `LinkExtensionStructs`) are declared in `Devices/FeatureChain.hpp`, Lesson 06's
header: nothing the file includes so far brings it in, so the file needs it. The name arrives by value: `std::move` it into the field. Each setter ends with `return *this;`.

@pseudo
SetMaxRecursionDepth, SetLayout, SetCache, SetDebugName:
    store into desc_ (the name moved in)
AddDescriptorSetLayout(l):  append l to desc_.setLayouts
AddPushConstantRange(stages, offset, size):
    append { stages, offset, size } to desc_.pushConstants
AddDynamicState(s):  if s is not in desc_.dynamicStates: append s
AddFlags(f):         desc_.flags |= f
AddExtensionStruct(p):
    AppendExtensionStruct(desc_.extensionStructs, p)
every setter returns *this

@mine

@seen

## Step 11 · The create-info {think} `void AssembleRayTracingPipeline(const RayTracingPipelineDesc& desc, std::span<const VkShaderModule> modules, VkPipelineLayout layout, RtPipelineAssembly& out);`

@job
`AssembleRayTracingPipeline` fills an `RtPipelineAssembly` with the `VkRayTracingPipelineCreateInfoKHR` that
`vkCreateRayTracingPipelinesKHR` reads, and with the arrays it points at: one `VkPipelineShaderStageCreateInfo` a stage,
the groups, and the dynamic-state create-info. It is given the description, the modules `Build` made (one entry a stage,
null where it made none), and the pipeline layout. It is a free function, so the tests can read exactly what `Build`
will hand Vulkan, with no GPU at all.

@idea
1. **A structure of pointers.** The create-info points at arrays: the stages, the groups, the dynamic states
   ([Lesson 21, Step 2](lesson:21#step-2): structures that point at each other). Every pointer must point at something
   that lives as long as the create call that reads it.
2. **So the arrays live in the assembly.** `RtPipelineAssembly` holds the create-info and the arrays it points at, and
   can be neither copied nor moved: a copy's create-info would still point at the original's arrays. The entry-point
   names are not copied again: they are read in place from the description, which must therefore outlive the assembly
   (the header's warning).
3. **The arrays first, then the pointers.** A vector that grows moves its elements, so a pointer taken before the last
   element is in would point at the old ones. Fill the stages and the groups, then point the create-info at them.
4. **One decision for each stage: its module.** `Build` passes the modules it made, one entry a stage, null where it
   made none: a stage that came as a module of yours has its module already. So a stage's module is the entry given,
   when there is one and it is not null, and otherwise the stage's own. Its stage bit is what `ToVulkan`
   ([Lesson 21, Step 8](lesson:21#step-8)) gives for its kind.
5. **The rest comes from the description.** Your structures, chained by `LinkExtensionStructs`
   ([Lesson 06, Step 14](lesson:6#step-14): it links the list in the order given and returns its head, or null for an
   empty list); the flags; the recursion depth; the [[layout]] given; and the dynamic states, pointed at only when there
   are any: a null pointer is how the create-info says "none". The base pipeline index is -1, which says "no base
   pipeline"; Vulkan reads it only for a derivative pipeline (one made as a variation of another, its base), which this one is not.
6. **The same function for the tests and for `Build`.** `Build` (Step 13) fills its create-info with this function too,
   so what the tests read here is what Vulkan is handed.

@plan
1. Empty the assembly's stages. For each stage of the description, in order, add a `VkPipelineShaderStageCreateInfo`
   with its structure type, the stage bit `ToVulkan` gives for the stage's kind, its module, and its entry point's text
   as `pName`.
2. The module: the entry of the modules given at the stage's position, when there is one and it is not null; otherwise
   the stage's own module.
3. Copy the description's groups into the assembly's groups.
4. Fill the assembly's dynamic-state create-info afresh: its structure type, the number of the description's dynamic
   states, and where they are.
5. Clear the assembly's create-info and give it `VK_STRUCTURE_TYPE_RAY_TRACING_PIPELINE_CREATE_INFO_KHR`. Its `pNext`
   is what `LinkExtensionStructs` returns for the description's structures; its flags and its recursion depth are the
   description's.
6. Only now, with both arrays filled: its stage count and stages, and its group count and groups, from the assembly's
   two arrays.
7. Its dynamic state: the assembly's dynamic-state create-info when the description has dynamic states, null when it
   has none. Its [[layout]] is the [[layout]] given, and its base pipeline index `-1`.

@rules
one stage create-info for each stage of the description, in order, each with its `sType`, the stage bit `ToVulkan` gives, its module and its entry point | the header: "one stage per desc.stages entry"; the specification requires the `sType` (`VUID-VkPipelineShaderStageCreateInfo-sType-sType`). The test reads the miss stage's bit and module, and every stage's `sType`. Caught (`renders/mutations.out`, "11 assemble: no stage sType").
the stages are filled afresh: the assembly's earlier stages emptied first | one stage per entry of this description: an assembly filled twice would otherwise hold the first call's stages too. No test fills one twice ("11 assemble: not cleared (passes)"): checked only by reading it.
the module is the entry of `modules` at the stage's position when there is one and it is not null; otherwise the stage's own | the header: "its module the matching non-null entry of modules, else the stage's own module". The test passes `{Fake(5), VK_NULL_HANDLE}` and expects 5 for the first stage and the second stage's own 7. Caught ("11 assemble: given module ignored").
`pName` points at the description's entry point | the header: the assembly "points into desc — entry point names — so desc must outlive it". The test checks the very pointer, not only the text `"trace_main"`. Caught ("11 assemble: pName a literal").
the assembly's groups are a copy of the description's, and the create-info points at the copy | the header allows the assembly's groups to be edited in place before the create call, to break one on purpose, as this lesson's measurements do to the same Vulkan structures, in plain Vulkan (`renders/measure119.cpp`). The test reads a group's closest hit through `pGroups`. Caught ("11 assemble: groups not copied").
`pNext` is your structures, chained in the order given | Lesson 06's rule for structures of yours. The test finds its interface structure there. Caught ("11 assemble: no pNext").
the flags, the recursion depth and the [[layout]] come from the description and the argument | the test expects `VK_PIPELINE_CREATE_RAY_TRACING_SKIP_AABBS_BIT_KHR`, a depth of 2 and the [[layout]] it passed. Caught: "11 assemble: recursion 1", "11 assemble: no [[layout]]".
`stageCount`, `pStages`, `groupCount` and `pGroups` describe the assembly's two arrays | before every `Build`, the GPU tests assemble the builder's description themselves and require the counts and both pointers, so that a wrong create-info fails one test instead of crashing the driver and the whole run. A stage count of 0 is caught ("11 assemble: no stage count").
`pDynamicState` points at the assembly's dynamic-state create-info when there are dynamic states, and is null when there are none | the header: "a dynamic state only when there are dynamic states". The test adds one state and reads it through the pointer. Caught ("11 assemble: no dynamic when given"); the null case is checked only by reading it.

@checks

@hint
`ToVulkan` is Lesson 21's, Step 8. A `std::span` has `size()`. Take `out.stages.data()` only once every stage is in the
vector. `out.dynamic = {};` and `out.info = {};` clear a structure, and the assembly's earlier stages go with
`out.stages.clear()`. A `std::string` gives its text as a pointer with `c_str()`.

@pseudo
AssembleRayTracingPipeline(desc, modules, layout, out):
    out.stages = empty
    for each stage i of desc.stages:
        append { sType, stage = ToVulkan(its kind),
                 module = modules[i] if there is one, not null,
                          else the stage's own module,
                 pName = its entryPoint.c_str() }
    out.groups = desc.groups
    out.dynamic = { sType, the count and data of desc.dynamicStates }
    out.info = zeroed, sType RAY_TRACING_PIPELINE_CREATE_INFO_KHR
    out.info.pNext = LinkExtensionStructs(desc.extensionStructs)
    out.info.flags = desc.flags
    out.info.stageCount, pStages = out.stages' size and data
    out.info.groupCount, pGroups = out.groups' size and data
    out.info.maxPipelineRayRecursionDepth = desc.maxRecursionDepth
    out.info.pDynamicState = &out.dynamic, or null if none
    out.info.layout = layout;  out.info.basePipelineIndex = -1

@mine

@seen

## Step 12 · The check {think} `std::vector<std::string> Validate(uint32_t deviceMaxRecursion) const;`

@job
`Validate` says every rule the stages and groups break, one sentence each, in a fixed order; an empty list means the
pipeline can be built. It is given the device's `maxRayRecursionDepth` rather than the device, so the tests can call it
with no GPU. `Build` calls it before it creates anything (Step 13).

@idea
1. **Vulkan built three of the mistakes.** Step 5 measured a closest hit naming the miss stage, a recursion deeper than
   the device's limit, and no ray generation group: with the call let through to the driver, each pipeline was built,
   with success. The layer, where it stops what it reports, stops only the first two. So the builder must say them
   itself, before Vulkan is asked.
2. **The groups in order, numbered from 0.** For each stage field the group's type uses, two questions, in this order:
   does the index name a stage at all, and is that stage the kind the field wants? The fields a type does not use are
   `VK_SHADER_UNUSED_KHR` (Step 9), so they are not looked at.
3. **Existence first.** Past the end of the list there is no stage, so no kind to look at: asking would read past the
   stages. An index equal to the count or above is said, "stage 7 does not exist; there are 3", and its kind is not
   asked.
4. **A general group: one stage, three kinds allowed.** Ray generation, miss or callable (VUID 03474). While walking,
   note whether some general group holds a ray generation stage.
5. **A hit group: each slot its own kind.** The closest hit, then the any hit, each only when it is not
   `VK_SHADER_UNUSED_KHR` (VUIDs 03478 and 03479); then, for a procedural group, the intersection, which it must have
   (VUID 03476).
6. **Then the pipeline as a whole.** No ray generation group: nothing can start a ray. Then a recursion depth above
   the limit given (VUID 03589); equal to it is allowed. The figure is the whole walk.
7. **Every fault, said as a sentence.** Nothing stops the walk: a description with five faults says five things, and
   they are fixed at once. A stage's kind is said with `NameOf` ([Lesson 21, Step 8](lesson:21#step-8): "Miss",
   "Closest-hit", "Any-hit"...), its first letter in lower case, after "an" when that letter is a vowel and "a"
   otherwise: "a miss stage", "an any-hit stage".

@figure check

@plan
1. Above `Validate`, in an unnamed namespace, a helper given a stage kind: the kind's `NameOf` as a string, its first
   letter made lower case; return `"an "` before it when that letter is a vowel, otherwise `"a "`, and `" stage"` after
   it.
2. In `Validate`: an empty list of sentences, the number of stages, and a flag for "a ray generation group was found",
   false.
3. For each group, numbered from 0, every sentence about it starting "group N: ". To ask whether an index exists: below
   the number of stages it does; otherwise add "stage I does not exist; there are COUNT" and say no.
4. A general group: if its general stage does not exist, go on to the next group. A ray generation stage sets the
   flag. A kind that is not ray generation, miss or callable adds "a general group's stage must be ray generation, miss
   or callable; stage I is" and the helper's words for the kind. Then go on to the next group.
5. A hit group: its closest hit, then its any hit, each only when it is not `VK_SHADER_UNUSED_KHR`: when the index
   exists and its stage is not of the slot's kind, add "its SLOT, stage I, is" and the helper's words (the slot is
   "closest hit" or "any hit").
6. Then, for a procedural group only: an intersection of `VK_SHADER_UNUSED_KHR` adds "a procedural hit group needs an
   intersection stage"; any other is asked as in item 5, with the slot "intersection".
7. After every group: without the flag, add `"no ray generation group: nothing can start a ray"`. Then, when the
   description's recursion depth is above the limit given, add "recursion depth D exceeds the device's M". Return the
   sentences.

@rules
an index past the stages, in any field the group uses: "group 3: stage 7 does not exist; there are 3", and that field's kind is not looked at | the header's sentence. Past the list there is no kind to compare: reading one would read past the stages. The test adds a hit group naming stage 7 and a general group naming stage 3, of three, and expects both sentences; an index equal to the count is past the end. Caught (`renders/mutations.out`, "12 validate: index past not said", "12 validate: index <=").
a general group's stage that is not ray generation, miss or callable: "group 1: a general group's stage must be ray generation, miss or callable; stage 1 is a closest-hit stage" | `VUID-VkRayTracingShaderGroupCreateInfoKHR-type-03474`. The test puts a closest hit in a general group; another puts a callable stage in one and expects nothing. Caught: "12 validate: general kind unchecked", "12 validate: callable refused".
a hit group, triangles or procedural: its closest hit, then its any hit, each only when it is not `VK_SHADER_UNUSED_KHR`, must exist and be of its kind: "group 1: its closest hit, stage 1, is a miss stage", "group 1: its any hit, stage 1, is a closest-hit stage" | `VUID-VkRayTracingShaderGroupCreateInfoKHR-closestHitShader-03478` and `-anyHitShader-03479`; the header's order, closest hit, any hit, intersection. Step 5: the closest hit naming the miss stage built a pipeline whose hits set no payload. Caught: "12 validate: hit kinds unchecked", "12 validate: any hit unchecked".
then, for a procedural group: no intersection, "group 1: a procedural hit group needs an intersection stage"; otherwise it must exist and be one: "group 1: its intersection, stage 1, is an any-hit stage" | `VUID-VkRayTracingShaderGroupCreateInfoKHR-type-03476`: only an intersection shader can say where a ray hits procedural geometry. The test leaves it out once, and gives an any hit in its place once. Caught ("12 validate: procedural needs nothing").
the kind in a sentence is the stage's `NameOf`, its first letter in lower case, after "an" when that letter is a vowel and "a" otherwise, then "stage" | the tests compare whole sentences, so the article and the case are part of the rule: "an any-hit stage". One article for every kind is caught ("12 validate: one article for all").
after every group: without a general group of a ray generation stage, "no ray generation group: nothing can start a ray" | the header: "one rule of the framework's: a ray generation group to start rays". Step 5: the stage was in the list, the layer reported no error, and no group could start a ray. The test adds a ray generation stage in no group, and expects the sentence. Caught: "12 validate: no ray generation not said", "12 validate: any raygen stage counts".
then a recursion depth above `deviceMaxRecursion`: "recursion depth 2 exceeds the device's 1" | `VUID-VkRayTracingPipelineCreateInfoKHR-maxPipelineRayRecursionDepth-03589`: "less than or equal to" the device's limit, so a depth equal to it is allowed. The test accepts 2 of 2 and of 31, and refuses 2 of 1. Caught ("12 validate: recursion >=").
every rule is asked, in this order, groups numbered from 0; an empty list when nothing is wrong | the header: "Every rule the stages and groups break, one sentence each. For each group in order", then the pipeline's two. The test gives one description five faults and expects the five sentences in this order. Stopping at the first is caught ("12 validate: first problem only").

@checks

@hint
`NameOf` returns a `std::string_view`; make a `std::string` of it to change its first letter. `std::tolower` takes an
`int`: give it the character as `unsigned char`, since a negative `char` is undefined for it. Two small lambdas inside
the loop keep it short: one that asks whether an index exists and says so when it does not, and one that asks the kind
of a hit group's slot, given the slot's name. `std::to_string` turns the numbers into text.

@pseudo
KindOf(stage):                                (unnamed namespace)
    name = NameOf(stage) as a string, its first letter lower case
    return ("an " if name starts with a vowel, else "a ")
           + name + " stage"

Validate(deviceMaxRecursion):
    count = the number of stages;  rayGen = false
    for each group n, in order:
        exists(i): i < count, or else add "group N: stage I does
                   not exist; there are COUNT" and answer no
        want(i, kind, slot): if i is not UNUSED and exists(i)
            and stage i is not of kind:
                add "group N: its SLOT, stage I, is " + KindOf
        a general group:
            if not exists(generalShader): next group
            ray generation: rayGen = true
            not miss or callable: add "group N: a general group's
                stage must be ray generation, miss or callable;
                stage I is " + KindOf
            next group
        want(closestHitShader, ClosestHit, "closest hit")
        want(anyHitShader, AnyHit, "any hit")
        a procedural group:
            intersection UNUSED: add "group N: a procedural hit
                                      group needs an intersection
                                      stage"
            else: want(intersectionShader, Intersection,
                       "intersection")
    if not rayGen: add "no ray generation group: nothing can
                        start a ray"
    if desc_.maxRecursionDepth > deviceMaxRecursion:
        add "recursion depth D exceeds the device's M"
    return the sentences

@mine

@seen

## Step 13 · Build {think} `Core::Result<Pipelines::Pipeline> Build(const Devices::Device& device) const;`

@job
`Build` turns the description into a `Pipeline` with the ray tracing bind point, or into one error that says what
stopped it. It is the only function here that creates anything: a module for each stage that came as code or as a
file, the pipeline layout unless you gave one, and the pipeline. The modules it made are gone when it returns; a module
of yours and a [[layout]] of yours are left as they were.

@idea
1. **First, the create function, asked of the device.** The loader exports no ray tracing function, so
   `vkGetDeviceProcAddr` asks the device for `vkCreateRayTracingPipelinesKHR`. It answers null for a command of an
   extension the device did not enable (the specification's table "vkGetDeviceProcAddr behavior": "any other case" is
   `NULL`), so null means `VK_KHR_ray_tracing_pipeline` is missing: nothing else can work, so it is asked first, and
   that is the reason to give.
2. **Then the check, against this device's limit.** `Validate` (Step 12) is given the device's own
   `maxRayRecursionDepth`, read from its ray tracing pipeline properties through `vkGetPhysicalDeviceProperties2`: 31
   here, and the specification allows as little as 1. Any sentence it returns stops `Build` before anything is created:
   Step 5 measured the driver building three such mistakes with success, and the layer stopping only two of them.
3. **A module for each stage that needs one.** SPIR-V words become a module with `ShaderModule::Create`
   ([Lesson 21, Step 11](lesson:21#step-11): a module, or an error). A file is first loaded or compiled with
   `LoadShaderCode` ([Lesson 21, Step 10](lesson:21#step-10): a `.spv` file's words, or GLSL compiled, with the stage
   and the defines; or an error). A module of yours is used as it is. The modules made here are kept until the create
   call has read them, the pipeline is compiled from them inside that call, and they are destroyed when `Build`
   returns.
4. **The [[layout]]: yours, or made here.** A [[layout]] of yours may be shared with other pipelines and must outlive
   this one, so the pipeline holds it with a deleter that destroys nothing. Otherwise `Build` makes one from the set
   layouts and push-constant ranges, and the pipeline owns it.
5. **One create call, from the create-info the tests read.** `AssembleRayTracingPipeline` (Step 11) fills it with
   these modules and this [[layout]]; the call goes through the description's cache. The pipeline gets the ray tracing
   bind point and its debug name (Lesson 15's `SetObjectName`, [its Step 11](lesson:15#step-11)), and the success is
   logged.
6. **Each failure said once.** `Build`'s own failures (the extension, the description, a Vulkan call) get the context
   "Could not build the ray tracing pipeline" (`Context`, [Lesson 10, Step 15](lesson:10#step-15), adds what the error
   stopped) and are logged at Error. A stage's module that could not be made was logged already, where it happened, by
   `CompileGlsl`, `LoadShaderCode` or `ShaderModule::Create`: it gets the context and is returned, not logged again, as
   in Lesson 21's `Build` ([its Step 24](lesson:21#step-24)). The figure is the order of it all.

@figure build

@plan
1. Every failure of `Build`'s own below "fails": the error gets the context `"Could not build the ray tracing pipeline"`,
   is logged at Error with the builder's log category, and is returned.
2. Ask `vkGetDeviceProcAddr`, with the device's handle, for `"vkCreateRayTracingPipelinesKHR"`, and turn the answer
   into a `PFN_vkCreateRayTracingPipelinesKHR`. If it is null, fail with `ErrorCode::ExtensionMissing` and
   `"vkCreateRayTracingPipelinesKHR is not available: enable VK_KHR_ray_tracing_pipeline"`.
3. Read the physical device's `VkPhysicalDeviceRayTracingPipelinePropertiesKHR`, chained to a
   `VkPhysicalDeviceProperties2`, with `vkGetPhysicalDeviceProperties2`. Call `Validate` with its
   `maxRayRecursionDepth`.
4. If it returned any sentence, fail with `ErrorCode::InvalidArgument` and the detail
   `"the ray tracing pipeline description is not valid:"` followed by every sentence, each after a line break and two
   spaces.
5. For each stage, in order: a module of yours goes into a list of module handles as it is. A stage with SPIR-V:
   `ShaderModule::Create` with the device, the words and the kind. Otherwise: `LoadShaderCode` with the file, the kind
   and the defines, then `ShaderModule::Create` with the device and the code.
6. When a module could not be made: add the same context to its error and return it, without logging it. Otherwise put
   its handle in the list of handles, and keep the module itself in a list of modules made, which lives until `Build`
   returns.
7. The `Pipeline` to return gets `VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR`. With a [[layout]] of yours, it holds that
   one with a `Pipeline::LayoutDeleter` that has no device. Otherwise create one with `vkCreatePipelineLayout` from the
   set layouts and the push-constant ranges; a negative result fails with `ErrorCode::VulkanCallFailed`,
   `"vkCreatePipelineLayout"` and the result; the pipeline holds the new one with a deleter that has the device.
8. In a local `RtPipelineAssembly`, call `AssembleRayTracingPipeline` with the description, the list of handles and the
   [[layout]]. Call the create function with the device, no deferred operation, the description's cache, the one
   create-info and the place for the handle; a negative result fails with `ErrorCode::VulkanCallFailed`,
   `"vkCreateRayTracingPipelinesKHR"` and the result.
9. The pipeline holds its handle with a deleter that has the device. Name it with the description's debug name through
   the device's `SetObjectName`, log at Info "Ray tracing pipeline built: S stages, G groups" with the two counts, and
   return the pipeline.

@rules
without `VK_KHR_ray_tracing_pipeline` enabled, nothing is attempted: `ExtensionMissing`, "vkCreateRayTracingPipelinesKHR is not available: enable VK_KHR_ray_tracing_pipeline" | the header: "Without the extension, ExtensionMissing". The device answers null for the command of an extension it did not enable. The GPU tests are skipped on a device without it, and the course's GPU has it, so no test reaches this ("13 build: no extension check (passes)"): checked only by reading it.
the recursion limit `Validate` is given is the device's own `maxRayRecursionDepth` | the header: `Build` refuses what `Validate` reports "against the device's maxRayRecursionDepth"; `VUID-VkRayTracingPipelineCreateInfoKHR-maxPipelineRayRecursionDepth-03589`. The test asks for one more than the device's limit, which is 31 here, so a 31 written in where the device's limit belongs passes here ("13 build: the limit taken as 31 (passes)"): on this GPU it is checked only by reading it.
any sentence from `Validate`: `InvalidArgument`, "the ray tracing pipeline description is not valid:" and each sentence on its own line, before anything is created | the header: "Refuses what Validate reports ... (InvalidArgument, every sentence on its own line)". Step 5: three of the measured mistakes built a pipeline when the call reached the driver, and the layer stops only two. The test builds once with recursion one past the device's limit and once with a closest hit in a general group, and checks that `Build` fails, not which error it returns; the run's log (`sim/final.txt`) shows each refusal with its sentence. Skipping the check is caught (`renders/mutations.out`, "13 build: validation skipped").
each failure of `Build`'s own (the extension, the description, a Vulkan call) gets the context "Could not build the ray tracing pipeline" and is logged at Error | the header: "Logs ... a failure once". No test reads the log ("13 build: own failure not logged (passes)"): checked only by reading it. The run's log (`sim/final.txt`) shows each refusal of the description once.
a stage that came as SPIR-V or as a file gets a module made here; a module of yours is used as it is; the modules made live until the create call has read them | the header: `Build` "loads or compiles each stage as the graphics builder does". The GPU test gives ray generation as SPIR-V in memory, the miss stage as a `.spv` file and the closest hit as a module of yours. Caught: "13 build: SPIR-V ignored", "13 build: modules not kept".
a stage whose module cannot be made: its error, with the context added, returned and not logged again | the header's "a failure once": it was logged by the function that found it, `CompileGlsl`, `LoadShaderCode` or `ShaderModule::Create` (Lesson 21, Steps 9 to 11). No test makes a stage's module fail ("13 build: module failure logged twice (passes)"): checked only by reading it.
a [[layout]] of yours is never destroyed by the pipeline; otherwise `Build` makes one from the set layouts and push-constant ranges, and the pipeline owns it; a refusal is `VulkanCallFailed`, naming `vkCreatePipelineLayout` | the header: `Build` "makes the [[layout]] unless given one, and never destroys one given". No test of the course's uses a [[layout]] of yours after its pipeline is gone, so destroying it passes every test ("13 build: your [[layout]] destroyed"): checked only by reading it. Step 14 says what a test that tried saw.
the bind point is `VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR` | the test checks `BindPoint()`, and a trace with the wrong bind point fails the traced test too. Caught ("13 build: wrong bind point").
one create call makes the one pipeline, from the create-info Step 11's `AssembleRayTracingPipeline` fills with these modules and this [[layout]], through the description's cache; a negative result is `VulkanCallFailed`, naming `vkCreateRayTracingPipelinesKHR` | the header: `Build` "assembles, and calls vkCreateRayTracingPipelinesKHR: a negative VkResult is VulkanCallFailed". The test reads the three groups' [[handles]] back and expects three different ones. No test gives `Build` a cache ("13 build: the cache ignored (passes)") or makes the driver refuse: those two are checked only by reading it.
the success is logged at Info: "Ray tracing pipeline built: 3 stages, 3 groups" | the header's words. The line is in the run's log (`sim/final.txt`); no test reads it ("13 build: success not logged (passes)"): checked only by reading it.

@checks All four run on the course's GPU, and are expected to pass here; on a GPU without ray tracing pipelines they are skipped, and say why.

@hint
`PFN_vkCreateRayTracingPipelinesKHR` is the type to cast `vkGetDeviceProcAddr`'s answer to, with `reinterpret_cast`.
Modules: for SPIR-V, `ShaderModule::Create(device, words, stage)`; for a file, `LoadShaderCode(file, stage, defines)`,
then `ShaderModule::Create(device, code)`. The device's ray tracing limits are read from `device.PhysicalHandle()`. A [[layout]] of yours goes in
`Pipeline::LayoutDeleter{}`, a deleter with no device (my code writes `LayoutDeleter{VK_NULL_HANDLE}`, the same thing); one made with `vkCreatePipelineLayout` in `LayoutDeleter{device.Handle()}`. `vkCreateRayTracingPipelinesKHR`
takes a deferred operation first (`VK_NULL_HANDLE`: none) and then the cache. The builder's header only declares
`Device`, so `Build` needs `Devices/Device.hpp`. `Pipeline`'s `pipeline_`, `layout_` and `bindPoint_` are private, and
`RtPipelineBuilder` is its friend. Keep the modules made in a `std::vector<ShaderModule>`, taking each one's handle
before you move it in. A small lambda, `fail`, given an `Error`, adds the context, logs it and returns it.
`SetObjectName` wants the handle as a number: cast it to `uint64_t`.

@pseudo
Build(device):
    fail(e): e.Context("Could not build the ray tracing pipeline")
             log e at Error;  return e
    create = vkGetDeviceProcAddr(device,
                                 "vkCreateRayTracingPipelinesKHR")
    if null: return fail(Error(ExtensionMissing,
             "vkCreateRayTracingPipelinesKHR is not available:
              enable VK_KHR_ray_tracing_pipeline"))   (one string)
    rt = the device's ray tracing pipeline properties,
         through VkPhysicalDeviceProperties2
    problems = Validate(rt.maxRayRecursionDepth)
    if any: return fail(Error(InvalidArgument,
            "the ray tracing pipeline description is not valid:"
            + "\n  " + each problem))
    made = no modules;  modules = no handles
    for each stage:
        a module of yours: append it to modules;  next stage
        m = ShaderModule::Create(device, spirv, stage) if SPIR-V,
            else: code = LoadShaderCode(file, stage, defines)
                  m = its error, or ShaderModule::Create(device, code)
        on failure: add "Could not build the ray tracing pipeline"
                    to m's error;  return it      (not logged again)
        append m's handle to modules;  move m into made
    pipeline.bindPoint_ = RAY_TRACING
    if desc_.layout: pipeline.layout_ = { it, LayoutDeleter{} }
    else: vkCreatePipelineLayout(set layouts, push ranges)
          on failure: return fail(Error(VulkanCallFailed,
                                        "vkCreatePipelineLayout", r))
          pipeline.layout_ = { it, LayoutDeleter{device} }
    assembly (a local)
    AssembleRayTracingPipeline(desc_, modules, layout, assembly)
    r = create(device, no deferred operation, desc_.cache, 1,
               &assembly.info, &handle)
    on failure: return fail(Error(VulkanCallFailed,
                                  "vkCreateRayTracingPipelinesKHR", r))
    pipeline.pipeline_ = { handle, PipelineDeleter{device} }
    name it (PIPELINE, desc_.debugName)
    log Info: "Ray tracing pipeline built: S stages, G groups"
    return pipeline                 (made's modules destroyed here)

@mine

@seen

# Run the tests

## Step 14 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 119)
TestEngine.bat 119
REM this lesson and every one before it
TestEngine.bat 119 upto
```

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

**Done when** all 24 pass, and `TestEngine.bat 119 upto` passes too. Four need a GPU with ray tracing pipelines;
elsewhere they are skipped, and say why.

Of 56 small changes to the reference implementation's code for this lesson, 47 were caught by these tests
(`renders/mutations.py`, `renders/mutations.out`). Eight of the nine missed were made to show what no test here can see,
and the rules of Steps 10, 11 and 13 say so where they belong. The ninth gives the pipeline a [[layout]] of yours to
destroy with it. A test that builds a second pipeline with that [[layout]], after the first is gone, was tried on 8
November with the 1.3.275 layer: the layer reported the destroyed handle, and then the test process crashed, ending the
whole run (`renders/layout_reuse_275.out`, an excerpt of that run kept by hand, the layer's line shortened; no script
of that run was kept, and it was not run again). So the test was left out of the course. Tried again with layer 1.4.357
(`renders/layout_reuse.py`, `renders/layout_reuse.out`), the layer reported the destroyed handle
(`VUID-VkRayTracingPipelineCreateInfoKHR-layout-parameter`) and stopped the call, which returned
`VK_ERROR_VALIDATION_FAILED`; `Build` failed with `VulkanCallFailed`, the test failed, and the run went on: 28 of 29
passing (this lesson's 24 tests, the four of `TestCraft.cpp` and the draft). That test is still not among the course's
tests, so Step 13's "never destroyed by the pipeline" is checked only by reading it.

**What the tests do not pin**: a push-constant range's offset (the test's is 0); an assembly filled twice; `Build`
without the extension (the course's GPU has it), with a limit other than 31 (the course's GPU's), with a cache, or with
a stage whose module cannot be made; `vkCreatePipelineLayout` or the create call refusing; a [[layout]] of yours after
its pipeline is gone; a file whose extension names no stage; a procedural group's any hit; a null `pDynamicState` when
there are no dynamic states; and what `Build` logs.

@box At work
A renderer's ray tracing pipeline has a few ray generation shaders, one for each pass, a miss shader for each kind of
ray, and a hit group for each material, often hundreds; the builder's indices are what the binding table, Lesson 123's,
is laid out from. The check is worth most there: a hit group in the wrong slot draws the wrong material without a word.
@end

# Where this shows up next

- [Lesson 120](lesson:120) is ray generation and miss shaders.
