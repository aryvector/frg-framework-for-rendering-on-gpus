lesson: 120
title: Ray generation and miss
emoji: 🌅
kind: Shader
time: about two and a half hours: ten minutes of warm-up, thirty-five of reading with measurements, then four steps and a run.

# Warm-up

One fixit from Lesson 119, about ten minutes. A colleague's groups all name stage 0. Before you open a hint, say what a
`uint32_t` field holds after `Group g{}`.

@fixit 119a

# Before you start

@outcome
The course's first app with a ray tracing pipeline: a camera and a sky. A ray generation shader sends one perspective
ray through each pixel's centre, a miss shader colours the sky by the ray's direction, and a closest-hit shader sends a
shadow ray toward a light, with a miss shader of its own. Measured first, on the course's GPU: the four shaders as the
reference app writes them, then the camera's rays changed two ways and the shadow ray two ways. Then you write all of it:
the app, Lesson 115's with your `RtPipelineBuilder` and a binding table of four records, and its four shaders.

**Time:** about two and a half hours: ten minutes of warm-up, thirty-five of reading with measurements, then four steps
and a run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · The four shaders {background}

The app has four shaders, and you write each of them (Steps 9 to 11). What each one does:

- `shader.rgen`, **ray generation**: for each launch [[id]], the pixel's centre in -1 to 1, a direction through it from a
  camera at z 2 with a 60-degree field of [[view]], and one `traceRayEXT` with miss index 0; the payload it gets back, a
  colour, goes into the frame.
- `sky.rmiss`, **miss 0**: the colour of the sky in the ray's direction, warm looking down, blue looking up.
- `hit.rchit`, **closest hit**: the [[instance]]'s colour, and a **shadow ray** toward a light at (1, 1, 2), with flags
  that end it at the first hit and skip its closest hit, and miss index 1. Shadowed, the colour is 35 per cent.
- `shadow.rmiss`, **miss 1**: the light is visible, `lit = 1`.

The pipeline has two miss records, and a ray picks one by its **miss index**: the record at the miss region's address
plus its stride times the index. The camera's rays use 0, the shadow rays 1.

What the shaders share is fixed by the app's set (Step 7) and by one another: which set and binding holds the frame and
the scene, and at which location each ray's **payload** sits, the variable a ray carries out and back. That much is the
contract, so it is given here and in the README; the names are yours, the sets, bindings, locations and types are not.
A shader that traces declares its payload `rayPayloadEXT`; the shader the ray then runs declares it `rayPayloadInEXT`:

```
shader.rgen   layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
              layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
              layout(location = 0) rayPayloadEXT vec3 colour;
sky.rmiss     layout(location = 0) rayPayloadInEXT vec3 colour;
hit.rchit     layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
              layout(location = 0) rayPayloadInEXT vec3 colour;
              layout(location = 1) rayPayloadEXT float lit;
shadow.rmiss  layout(location = 1) rayPayloadInEXT float lit;
```

@figure camera

## Step 2 · Measured: the frame the four shaders make {background}

Lesson 114's three arrows and one thing more, a **blocker**: a small square at z 1.5, out of the camera's [[view]], between
the tip of the blue arrow and the light. The three arrows lie in the plane z = 0 and the light is above them, so without
the blocker nothing could stand between an arrow and the light, and no shadow ray would ever meet anything. The arrows
are stored in the top level as custom indices 2, 0, 1 (Step 7 says why). Then the four shaders as the reference app
writes them, four groups, and a binding table whose miss region holds two records (`renders/measure120.cpp`, run by
`renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-8

@image 120-right.png The frame, four times as large: the arrows against the sky, and the blue arrow's tip in the blocker's shadow.

243 arrow pixels fully lit, and 33 of the blue arrow's at 35 per cent, rgb(18, 36, 80) at (30, 45): their shadow rays
met the blocker. The sky runs from blue at the top row to warm at the bottom.

## Step 3 · Measured: the camera's rays changed {background}

@terminal renders/make.out 9-18

@image 120-corner.png,120-unflipped.png Left: rays through the pixels' corners. Right: launch y not flipped.

Through the corners, the picture [[moves]] half a pixel, and 3,031 of 4,096 pixels change, the sky's gradient included.
Not flipped, launch y runs down the image as world y runs up, and the picture is upside down: 4,090 pixels. The layer
said nothing: each ray is a valid ray.

## Step 4 · Measured: the shadow ray changed {background}

@figure table

@terminal renders/make.out 19-29

@image 120-missindex.png The shadow ray sent to miss index 0: the sky shader ran for it, and every lit arrow pixel came out darker.

Sent to miss index 0, the shadow ray ran the sky shader, which writes a colour into a payload at location 0; the shadow
ray's payload is the one float at location 1. All 243 lit arrow pixels came out at 57 to 66 per cent, and the layer said
nothing; the 33 in the blocker's shadow did not change, since their shadow rays met the blocker and no miss shader ran. The specification forbids it: "The ray payload for a shader invoked by a ray tracing command must be the same
structure for all shader stages using the payload for that ray." Three floats where the ray has one breaks that rule,
and what follows is this GPU's answer, not a rule of Vulkan's.

Starting at distance 0 instead of 0.001, the shadow ray changed nothing here: not one of the 243 lit pixels darkened, so
no shadow ray reported a hit on the arrow it starts from, and the 33 in shadow stayed in shadow. That is this GPU's
answer for a ray that starts exactly on a [[surface]]; another GPU may report that hit and shadow the arrow by its own
[[surface]]. The reference app's closest-hit shader starts the ray at 0.001, off the [[surface]] it leaves.

## Step 5 · What the app does, and its mistakes {background}

Lesson 115's app, with a ray tracing pipeline device; the arrow's bottom level, the blocker's, and four [[instances]];
the frame at binding 0 for the ray generation stage, the scene at binding 1 for it and the closest-hit stage; your
`RtPipelineBuilder` with the four stages, four groups and recursion 2; the binding table of four records; one
`vkCmdTraceRaysKHR` over 64 by 64. The finished app changed one way at a time, through `RunApps` with the reference
engine (`renders/variants.py`, `renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 6 of 6 | |
| rays through pixel corners | stage 5, 5 of 6 | (44, 13) the sky's |
| launch y not flipped | stage 5, 0 of 6 | every checked pixel wrong |
| the camera's direction not normalised | stage 5, 4 of 6 | the sky at (32, 0) and (32, 63) |
| a 90-degree field of [[view]], k = 1 | stage 5, 0 of 6 | every checked pixel wrong |
| the camera at z 3 | stage 5, 2 of 6 | the four arrow pixels the sky's |
| the sky by the direction's y, not halved | stage 5, 4 of 6 | the sky at (32, 0) and (32, 63) |
| a miss shader at `#version 450` | stage 4 | "ray tracing shaders require non-es profile with version 460 or above" |
| the miss groups in the other order | stage 5, 1 of 6 | the sky white and pink, the lit arrows darker |
| the shadow ray to miss index 0 | stage 5, 3 of 6 | the three lit arrows darker |
| the shadow miss leaves `lit` alone | stage 5, 3 of 6 | the three lit arrows at 35 per cent |
| no shadow ray: the colour is the base | stage 5, 5 of 6 | (30, 45) fully lit, rgb(51, 102, 230) |
| `lit` not set before the shadow ray | stage 5, 5 of 6, in each of five runs | (30, 45) fully lit |
| the shadow ray without `gl_RayFlagsSkipClosestHitShaderEXT` | stage 5, 5 of 6 | (30, 45) rgb(24, 49, 110) |
| the shadow ray without `gl_RayFlagsTerminateOnFirstHitEXT` | passes, 6 of 6 | |
| the shadow ray from distance 0 | passes, 6 of 6 | |
| the instance's own index for its custom index | stage 5, 2 of 6 | each arrow in another's colour |
| the same, with the arrows stored in custom-index order | passes, 6 of 6 | |
| no blocker | stage 5, 5 of 6 | (30, 45) fully lit |
| the pipeline without the set layout | stage 4 | a crash, exit code 139, after `VUID-VkRayTracingPipelineCreateInfoKHR-layout-07988` |

Two rows show what the blocker and the order are for: without the blocker, (30, 45) is lit, so the check
there is the scene's, not luck; and with the arrows stored in custom-index order, the instance's own index would pass.

Two mistakes pass. The shadow ray from distance 0, because this GPU does not report a hit on the [[surface]] the ray
leaves (Step 4): no check here can see it, and another GPU may. And the shadow ray without
`gl_RayFlagsTerminateOnFirstHitEXT`: without it the trace looks on for the nearest hit instead of stopping at the first,
but it is still a hit, so no miss shader runs and `lit` stays 0 (the specification, "Ray Result Determination"). The
flag saves work; it does not change the answer, so no check can see it. Every other mistake measured here fails
something.

# Part 2 · Where the code goes

## Step 6 · Five files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson120/main.cpp` (new) | Lesson 115's app: the device and the scene; then the pipeline, the binding table, the trace | 7, 8 |
| `apps/lesson120/shader.rgen` (new) | the camera: the ray generation shader | 9 |
| `apps/lesson120/sky.rmiss` (new) | the sky: miss 0 | 10 |
| `apps/lesson120/shadow.rmiss` (new) | the light seen: miss 1 | 10 |
| `apps/lesson120/hit.rchit` (new) | the arrow's colour, and the shadow ray | 11 |

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. Run `RunApps.bat 120`
(Linux: `./RunApps.sh 120`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The device and the scene {think}

@job
`main.cpp`, new: the first half of the app, from your Lesson 115 app. A device that can run a ray tracing pipeline; the
scene, which is the arrow's bottom level, a blocker's bottom level and the four [[instances]] in a top level; the 64 by
64 frame and its read-back buffer; and the set the shaders read. Nothing is traced yet: Step 8 adds the pipeline, the
table and the trace, and until there is a shader `RunApps` stops before it runs the app, so for now it only has to
build. `main.cpp` includes the engine headers whose names it uses (`<Module/X.hpp>`, Lesson 05, Step 7),
`../common/WritePng.hpp`, and the standard headers it uses, since an app has no `Pch.hpp`.

@idea
Lesson 115's app already builds acceleration structures from meshes and [[instances]]. What changes is who reads them:
there a compute shader did; here two ray tracing stages do, ray generation for the camera's rays and closest hit for
the shadow rays. So the device, the barrier after each build and the set all name ray tracing stages. Two things in the
scene are there for the checks, not for the picture. The blocker, out of the camera's [[view]], gives some shadow rays
something to meet (Step 2). And the arrows are stored out of custom-index order, so that a shader reading an
[[instance]]'s place instead of its custom index shows it (Step 5).

@rules
== From Lesson 115
Lesson 115's app, renamed: the log category `Lesson120`, the program `lesson120`, the title "Ray generation and miss"; without the glass (its fourth [[instance]]) and without the sizes it logs | the scene is Lesson 114's three arrows and the blocker below: the checks read those and nothing else.
the command pool for the graphics queue's family | `ImmediateSubmit` submits to the graphics queue (Lesson 15), and "The commandBuffer ... must have been allocated from a VkCommandPool that was created for the same queue family queue belongs to" (`VUID-vkQueueSubmit2-commandBuffer-03878`). This GPU has one queue family, 0 (`renders/queues.out`), and a `CommandPoolDesc`'s family starts at 0, so a pool left at its default passes here: checked only by reading it.
== The device
`VK_KHR_ray_tracing_pipeline` and its `rayTracingPipeline` feature, in place of the ray query extension and feature; the acceleration structure and deferred host operations extensions, the acceleration structure feature and device addresses as before | "The rayTracingPipeline feature must be enabled" to create the pipeline (`VUID-vkCreateRayTracingPipelinesKHR-rayTracingPipeline-03586`); an extension enabled is not its feature on (Lesson 115).
`vkGetRayTracingShaderGroupHandlesKHR` and `vkCmdTraceRaysKHR` by `vkGetDeviceProcAddr`, beside the five of Lesson 115; any missing ends the program | they belong to an extension: the loader does not export them (Lesson 115).
`VkPhysicalDeviceRayTracingPipelinePropertiesKHR`, read in the same `vkGetPhysicalDeviceProperties2` as the acceleration structure properties | the table's sizes and alignments are this device's: a handle of 32 bytes, a handle alignment of 16 and a base alignment of 32 here (Lesson 119, Step 2), and other numbers elsewhere.
the build's barrier: to the ray tracing shader stage, not the compute shader's | without the rayQuery feature, "dstStageMask must not include any of the VK_PIPELINE_STAGE_*_SHADER_BIT stages except VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR" for a read of the structures (`VUID-VkMemoryBarrier2-dstAccessMask-06256`).
== The scene
the blocker: a bottom level of two triangles, the vertices (0.69, 0.55, 1.5), (0.76, 0.55, 1.5), (0.69, 0.73, 1.5) and (0.76, 0.73, 1.5), the indices 0, 1, 2 and 1, 3, 2 | at z 1.5 the camera, at z 2 with 60 degrees across, sees only x and y between -0.289 and 0.289 (0.5 times tan 30 degrees), so the blocker is out of [[view]]; it stands between the blue arrow's tip and the light. Its shadow covers 33 pixels (Step 2), and the check at (30, 45) reads one: without the blocker it fails, 5 of 6 (`renders/variants.out`, lines 735 to 758).
the four [[instances]] through `MakeInstance`, stored in the top level in this order: the arrows of custom index 2, 0 and 1, then the blocker, custom index 3; each arrow with the README's turn and move, the blocker neither turned nor [[moved]]; all with the default mask, 0xFF | the closest-hit shader colours each arrow by its custom index (Step 11), and here an arrow's place in the top level is not its custom index: so reading the place instead fails, 2 of 6 (lines 569 to 625), where stored in custom-index order it passed (lines 725 to 734). A ray's cull mask and an [[instance]]'s mask are ANDed, and "the intersection is dropped" when that is 0 (the specification, "Ray Mask Culling"): the shaders trace with 0xFF.
== The frame and the set
the frame: 64 by 64, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer source; the read-back buffer as Lesson 56's | the checks read a 64 by 64 picture; the shader's `rgba8` is this format; the copy reads the image (Lesson 56, Step 8).
the set: binding 0 the storage image, for the ray generation stage; binding 1 the top level, for the ray generation and the closest-hit stages | Step 1: the closest-hit shader traces the shadow ray, so it reads the top level as well.
each acceleration structure destroyed at the end | they are raw Vulkan [[handles]] the app made, not engine objects: nothing else destroys them.

@checks `RunApps` stops at stage 3 after this step: there is no shader in the folder yet. The app first runs at Step 9.

@hint
`AlignUp` (Lesson 114) for the scratch, as in Lesson 115; `MakeInstance` (Lesson 114) takes an `AsInstanceDesc`, whose
`mask` starts at 0xFF; `DescriptorWriter::WriteAccelerationStructure` (Lesson 31). The trap: the blocker needs its own
bottom level, a second call of the same function that built the arrow's, and the top level then counts four
[[instances]], not three.

@pseudo
from your Lesson 115 app: rename to Lesson120 / "lesson120",
    Arguments("lesson120", "Ray generation and miss")
    take out the glass (its mesh and instance) and the sizes
pool: CommandPool on the graphics queue's family, as before
device features: VkPhysicalDeviceAccelerationStructureFeaturesKHR
    (accelerationStructure) and
    VkPhysicalDeviceRayTracingPipelineFeaturesKHR (rayTracingPipeline)
device: as Lesson 115, but VK_KHR_ray_tracing_pipeline in place
    of VK_KHR_ray_query, and the two feature structures
functions: Lesson 115's five, and vkGetRayTracingShaderGroupHandlesKHR,
    vkCmdTraceRaysKHR; any null: Fail
properties: rtProps (VkPhysicalDeviceRayTracingPipelinePropertiesKHR)
    chained after the acceleration structure properties, one
    vkGetPhysicalDeviceProperties2
the build's barrier: dstStage ACCELERATION_STRUCTURE_BUILD |
    RAY_TRACING_SHADER
arrow = the arrow's bottom level
blocker = bottom({0.69, 0.55, 1.5,  0.76, 0.55, 1.5,
                  0.69, 0.73, 1.5,  0.76, 0.73, 1.5}, {0, 1, 2,  1, 3, 2})
places: k = 0: TurnAndMove(0, -0.45, 0.45); 1: (90, 0.45, 0.40);
        2: (225, 0, -0.45); 3: TurnAndMove(0, 0, 0)
for k in 2, 0, 1, 3: MakeInstance(transform places[k],
        customIndex k, blas arrow if k < 3 else blocker)
the top level of the four
frame and read-back as Lesson 115; the set layout:
    binding 0 STORAGE_IMAGE for RAYGEN
    binding 1 ACCELERATION_STRUCTURE for RAYGEN | CLOSEST_HIT
    written with WriteImage(0, ..., GENERAL, STORAGE_IMAGE) and
    WriteAccelerationStructure(1, the top level)
at the end: destroy each structure; return 0

@mine

@seen Stages 1 and 2 pass: your engine and your app build. Stage 3 finds no shader in the folder yet; Step 9 writes the
first, `shader.rgen`.

## Step 8 · The pipeline, the table and the trace {think}

@job
`main.cpp` again, between the set and the end: the ray tracing pipeline of four stages in four groups, built with your
`RtPipelineBuilder` (Lesson 119) and the set's [[layout]]; the shader binding table that lays the groups' [[handles]] out
in memory; and the trace, one ray for each pixel of the frame, then the frame to `--out`. Its result is the frame in
that file and exit code 0; anything that fails is logged, and the program ends with another code.

@idea
A ray tracing pipeline is a list of stages, and a list of groups that name them (Lesson 119, Step 1); the GPU runs a
group's shaders as rays start, hit and miss. A trace does not take the groups from the pipeline: it finds them in
memory, by address. Each region of the table holds records, each record one group's handle, and a ray's miss index
picks the record at the miss region's start plus the stride times the index (Step 1). The thinking is all in that
[[layout]]: every region starts at a multiple of the base alignment, the records inside one sit a stride apart, and the
two miss records must be in the order the shaders' miss indices expect. The figure is this lesson's table.

@figure table

@rules
== The pipeline
the four files `shader.rgen`, `sky.rmiss`, `shadow.rmiss` and `hit.rchit`, from the app's folder, by `AddShader`; general groups for the first three, in that order, and a triangles hit group for `hit.rchit` | a group's place is its handle's place (below). The miss groups in that order: in the other order, the camera's rays ran the shadow miss and the shadow rays the sky's, 1 of 6 (Step 5). The app's folder as Lesson 56's (Step 8): `RunApps` runs the app from the course's folder.
the pipeline's [[layout]] built with the set's [[layout]] (`AddDescriptorSetLayout`) | the shaders name set 0, and "a descriptor slot in [[layout]] must match the shader stage" (`VUID-VkRayTracingPipelineCreateInfoKHR-layout-07988`). Measured: without it, the layer reports that VUID three times and the app crashes: stage 4 stops on "Your app exited with code 139" (`renders/variants.out`, lines 706 to 724).
recursion depth 2 | the closest-hit shader traces from inside a trace: one level deeper than the camera's rays.
== The table
`stride`, the handle size aligned up to the handle alignment; `region`, `stride` aligned up to the base alignment; and two offsets in bytes from the table's start, `missAt` = `region` and `hitAt`, `missAt` plus two strides aligned up to the base alignment | every region's address must be a multiple of `shaderGroupBaseAlignment` (`VUID-vkCmdTraceRaysKHR-pRayGenShaderBindingTable-03682`, `-pMissShaderBindingTable-03685`, `-pHitShaderBindingTable-03689`), 32 here; the records inside one a multiple of the handle alignment apart (`VUID-vkCmdTraceRaysKHR-stride-03686`, `-stride-03690`), 16 here. Offsets that are multiples of 32 keep each region's address one, once the start is.
the table's buffer: host visible, with the shader binding table usage and a device address, `hitAt` plus one stride plus the base alignment in bytes; `base`, its address aligned up to the base alignment | "The buffer from which the pMissShaderBindingTable->deviceAddress is queried must have been created with the VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR usage flag" (`VUID-vkCmdTraceRaysKHR-pMissShaderBindingTable-03684`, and the same for the other regions). The base alignment more is room to move the table's start up to a multiple of 32: the code does not rely on the buffer's own address being one.
the four [[handles]], group 0's to group 3's, at the offsets 0, `missAt`, `missAt` plus one stride, and `hitAt` from `base`: in the mapping, from its start plus `base` less the buffer's own address | `vkGetRayTracingShaderGroupHandlesKHR` returns group k's handle at k times the handle size. A record is found at the region's address plus the stride times the index (Step 4): the shadow ray's miss index 1 needs the second record.
the regions, each an address, a stride and a size: ray generation {`base`, `region`, `region`}; miss {`base` + `missAt`, `stride`, two strides}; hit {`base` + `hitAt`, `stride`, `stride`}; callable all zeros | "The size member of pRayGenShaderBindingTable must be equal to its stride member" (`VUID-vkCmdTraceRaysKHR-size-04023`): one record, which every ray of the launch starts from. There is no callable shader to find: `{}` is what the reference app passes, and `RunApps`, which fails a run with any validation error, passed it.
== The trace
the command buffer: the frame from `UNDEFINED` to `GENERAL`; the pipeline and the set bound at the ray tracing bind point; one trace of 64 by 64 by 1; the frame from `GENERAL` to `TRANSFER_SRC_OPTIMAL`; the copy and the host-read barrier; then the frame to `--out` | Lesson 56, Steps 8 and 10: the layout each user of the image expects, and a transition between them that waits for the writes.

@checks `RunApps` still stops at stage 3: there is no shader yet. The app first runs at Step 9.

@hint
Your `RtPipelineBuilder` (Lesson 119): `AddShader`, `AddGeneralGroup`, `AddTriangleHitGroup`, `SetMaxRecursionDepth`,
`AddDescriptorSetLayout`, `Build`. `AlignUp` (Lesson 114), `Buffer::DeviceAddress` (Lesson 15). The region is a
`VkStridedDeviceAddressRegionKHR` {address, stride, size}. The trap: the buffer's own address need not be a multiple
of 32, so the [[handles]] go into the mapping at `base` less that address, not at its start.

@pseudo
rt = RtPipelineBuilder
gen = AddShader(folder / "shader.rgen"); sky = ... "sky.rmiss"
shadow = ... "shadow.rmiss"; hit = ... "hit.rchit"
AddGeneralGroup(gen), (sky), (shadow); AddTriangleHitGroup(hit)
pipeline = SetMaxRecursionDepth(2), AddDescriptorSetLayout(layout),
           Build(device)

hs = rtProps.shaderGroupHandleSize
stride = AlignUp(hs, shaderGroupHandleAlignment)
region = AlignUp(stride, shaderGroupBaseAlignment)
missAt = region; hitAt = AlignUp(missAt + 2 * stride, base alignment)
handles = 4 * hs bytes from vkGetRayTracingShaderGroupHandlesKHR
          (groups 0 to 3); not VK_SUCCESS: Fail
table = buffer(hitAt + stride + base alignment, SHADER_BINDING_TABLE)
raw = its device address; base = AlignUp(raw, base alignment)
bytes = its mapping + (base - raw)
copy handle 0 to bytes, 1 to bytes + missAt,
     2 to bytes + missAt + stride, 3 to bytes + hitAt
regions: gen {base, region, region}
         miss {base + missAt, stride, 2 * stride}
         hit {base + hitAt, stride, stride}; callable {}

ImmediateSubmit, recording:
    TransitionImage: UNDEFINED -> GENERAL
    pipeline.Bind; vkCmdBindDescriptorSets at the RAY_TRACING point
    traceRays(gen, miss, hit, callable regions, W, H, 1)
    TransitionImage: GENERAL -> TRANSFER_SRC_OPTIMAL
    the copy; RecordHostReadBarrier(COPY, TRANSFER_WRITE)
on failure: Fail("Tracing failed")
Invalidate; WritePng to --out

@mine

@seen The same as after Step 7: stage 3 finds no shader yet. Step 9 writes the first, `shader.rgen`.

## Step 9 · The camera {think}

@job
`shader.rgen`, new: the ray generation shader, run once for each pixel of the 64 by 64 launch. It works out the ray
through its pixel's centre, from a camera at (0, 0, 2) looking along -z with a field of [[view]] 60 degrees across,
traces it into the scene with miss index 0, and writes the colour the ray brings back into the frame at its pixel. Its
declarations are Step 1's contract: the frame at binding 0, the scene at binding 1, the payload at location 0.

@idea
No other shader of the pipeline runs until the ray generation shader traces. Each invocation knows its pixel (its
launch [[id]]) and the launch's size: from them, a point from -1 to 1 across the frame, then a direction through it.
Two traps, both measured in Step 3: the pixel's centre is half a pixel in from its corner, and launch y runs down the
picture while world y runs up. What the trace brings back is decided elsewhere: it returns once the hit or miss shader
the ray ran has written the payload. The figure is the camera.

@figure camera

@rules
`#version 460`, and the extension `GL_EXT_ray_tracing`, required | the compiler refuses a ray tracing shader below 460: measured, a miss shader at 450 stops stage 4 on "ray tracing shaders require non-es profile with version 460 or above" (`renders/variants.out`, lines 654 to 671).
the file is `shader.rgen`, beside `main.cpp` | stage 3 checks the methods of `shader.rgen` (the spec says `methods rgen`), and the app loads it by that name (Step 8).
the declarations of Step 1 | Step 7's set has the frame at binding 0 and the scene at binding 1; the payload "must be the same structure for all shader stages using the payload for that ray" (Step 4): a `vec3` at location 0, as `sky.rmiss` and `hit.rchit` declare it.
the point: (launch [[id]] + 0.5) / launch size, times 2, less 1, in floats | the pixel's centre, from -1 to 1. Through the corner instead (Step 3), the picture [[moved]] half a pixel, 3,031 pixels changed, and stage 5 passed 5 of 6: (44, 13) the sky's.
the direction: (p.x times k, -p.y times k, -1), normalised, with k = tan 30 degrees = 0.57735027 | k sets the field of [[view]], 60 degrees across: with k = 1 (90 degrees), 0 of 6 (`renders/variants.out`, lines 250 to 324). `-p.y`: launch y runs down, world y up; not flipped, the picture was upside down, 0 of 6 (Step 3). Normalised: the sky reads the direction's y as how far up it points (Step 10); not normalised, 4 of 6, the two sky checks failing (lines 222 to 249).
the origin: (0, 0, 2) | the checks read the arrows where this camera sees them: at z 3, 2 of 6, the four arrow pixels the sky's (lines 325 to 381).
one `traceRayEXT`: the scene, `gl_RayFlagsOpaqueEXT`, cull mask 0xFF, record offset 0, record stride 1, miss index 0, the origin, tMin 0.001, the direction, tMax 100.0, payload location 0 | opaque: no any-hit shader is looked for. The hit group has none and the arrow is built opaque (`TriangleMeshDesc`'s `opaque` starts true, Lesson 114), so here the flag changes nothing: checked only by reading it (Lesson 121 is where an any-hit shader runs). Mask 0xFF: the [[instances]]' masks are 0xFF, and a ray whose mask ANDed with an [[instance]]'s is 0 drops it (Step 7). Offset 0 and stride 1: the hit region holds one record, the one group. Miss index 0: the sky's record (Step 4's table). tMin and tMax: the arrows are 2 away, and 100 is past everything; checked only by reading them. Location 0: the colour. And stage 3's one check, "The ray generation shader traces a ray", looks for `OpTraceRayKHR`, which this call compiles to.
the frame written at the launch [[id]]: the payload's colour, alpha 1 | each pixel is its own ray's.

@checks Stage 3 checks this file's methods. Then stage 4 stops: the app's pipeline needs all four shaders, and the next it loads is `sky.rmiss` (What you see now).

@hint
The built-ins are `gl_LaunchIDEXT` and `gl_LaunchSizeEXT`, each a `uvec3`: take `.xy` and convert with `vec2()`. The
trace's eleven arguments, in order: the scene, the flags, the cull mask, the record offset, the record stride, the miss
index, the origin, tMin, the direction, tMax, and the payload's location (the spec's hint lists them). `imageStore`
takes an `ivec2`.

@pseudo
#version 460, extension GL_EXT_ray_tracing : require
the three declarations of Step 1 for shader.rgen

main:
    p = (vec2(launch id .xy) + 0.5) / vec2(launch size .xy) * 2.0 - 1.0
    k = 0.57735027                         (tan 30 degrees)
    origin = (0.0, 0.0, 2.0)
    dir = normalize((p.x * k, -p.y * k, -1.0))
    traceRayEXT(scene, gl_RayFlagsOpaqueEXT, 0xFF, 0, 1, 0,
                origin, 0.001, dir, 100.0, 0)
    imageStore(frame, ivec2(launch id .xy), vec4(colour, 1.0))

@mine

@seen Stage 3 passes: the shader traces. Stage 4 stops because the pipeline cannot be built without `sky.rmiss`, the next
shader the app loads; Step 10 writes it.

## Step 10 · The two miss shaders {quick}

@job
`sky.rmiss` and `shadow.rmiss`, new. A miss shader runs for a ray that hits nothing, and writes that ray's payload.
`sky.rmiss`, miss index 0, is for the camera's rays: the colour of the sky in the ray's direction, warm looking down,
blue looking up. `shadow.rmiss`, miss index 1, is for the shadow rays: it sets the shadow ray's payload to 1, which
means nothing was in the way and the light is seen. Each declares Step 1's incoming payload for its ray.

@idea
A miss shader knows the ray it runs for (its origin, its direction) and the payload it carries, but no hit: there was
none. The sky is a blend of two colours by how far up the ray points: the y of a direction of length 1 runs from -1,
straight down, to 1, straight up, so half of it plus a half is a blend weight from 0 to 1. The shadow miss is the whole
meaning of a shadow ray turned into one number: reaching the miss shader means no geometry lay between the point and
the light.

@rules
both `#version 460`, with `GL_EXT_ray_tracing` | as Step 9: measured with this very file, `sky.rmiss` at 450 stops stage 4.
the files `sky.rmiss` and `shadow.rmiss`, beside `main.cpp` | the app loads them by those names (Step 8); stage 3 does not check them, so a wrong name shows at stage 4.
`sky.rmiss`: the incoming payload at location 0, a `vec3` | the camera's rays carry a `vec3` at location 0 (Step 9), and the payload "must be the same structure for all shader stages using the payload for that ray" (the specification, "Ray Tracing Pipeline Interface").
`up` = the ray's world direction's y, times 0.5, plus 0.5 | the blend weight, 0 looking down, 1 looking up. By the y alone, 4 of 6, the two sky checks failing (`renders/variants.out`, lines 626 to 653).
the colour: (0.85, 0.75, 0.6) blended toward (0.2, 0.35, 0.7) by `up` | the checks expect rgb(93, 115, 172) at (32, 0), the top row, and rgb(175, 165, 159) at (32, 63), the bottom row.
`shadow.rmiss`: the incoming payload at location 1, a `float`, set to 1.0 | the shadow ray carries its float at location 1 (Step 11). Left alone, `lit` stays at the 0 the closest-hit shader set, and the lit arrows came out at 35 per cent: 3 of 6 (lines 526 to 568).
one incoming payload in each | "Any shader with an incoming ray payload, incoming callable data, or hit attribute must only declare one variable of that type" (the specification, the same section).

@checks Stage 4 still stops: the pipeline needs `hit.rchit` as well (What you see now). The miss shaders' own checks are the picture's, and the picture comes at Step 11.

@hint
The ray's direction is `gl_WorldRayDirectionEXT`, a `vec3`. GLSL's `mix(a, b, w)` is a + (b - a) times w: `a` at a
weight of 0, `b` at 1.

@pseudo
sky.rmiss:
    #version 460, extension GL_EXT_ray_tracing : require
    the incoming payload of Step 1 (location 0, vec3 colour)
    main:
        up = world ray direction .y * 0.5 + 0.5
        colour = mix((0.85, 0.75, 0.6), (0.2, 0.35, 0.7), up)

shadow.rmiss:
    #version 460, extension GL_EXT_ray_tracing : require
    the incoming payload of Step 1 (location 1, float lit)
    main: lit = 1.0

@mine

@seen Both compile: the log says "Miss shader compiled" for each. The pipeline now stops at the last of its four shaders,
`hit.rchit`, which Step 11 writes.

## Step 11 · The closest hit, and the shadow ray {think}

@job
`hit.rchit`, new: it runs for a camera ray's nearest hit on an arrow. It picks the arrow's colour by the [[instance]]'s custom
index, finds the hit point in the world, traces a shadow ray from there toward a light at (1, 1, 2), and writes the
colour into the camera ray's payload: the full colour where the light is seen, 35 per cent of it where it is not. Its
declarations are Step 1's: the scene at binding 1, the camera ray's incoming payload at location 0, and the shadow
ray's own payload at location 1. The shadow ray is this step's technique, and the check at (30, 45) is the one that
fails without it: the blocker's shadow (Step 2).

@idea
In this pipeline, the closest-hit shader is the one place that knows what a ray hit: which [[instance]], and how far
along the ray. The hit
point is the ray's origin plus its direction times that distance. A shadow ray asks one yes-or-no question, is anything
between here and the light, so it needs no colour and no closest hit: it stops at the first thing it meets, and only
its miss shader ever writes. So the default is the answer for a hit: set `lit` to 0, shadowed, before tracing, and let
the shadow miss say otherwise, since for a shadow ray that hits, no shader runs at all. The table (Step 4) is why its
miss index is 1.

@figure table

@rules
`#version 460`, with `GL_EXT_ray_tracing` | as Step 9.
the file `hit.rchit`, beside `main.cpp` | the app loads it by that name, and makes it the hit group (Step 8).
the declarations of Step 1: the scene at set 0, binding 1; the incoming `vec3` at location 0; its own `float` at location 1 | the camera's ray carries the `vec3`, and a shader may declare only one incoming payload (Step 10); the shadow ray needs a payload of its own, the `float` that `shadow.rmiss` writes. Binding 1 is visible to this stage (Step 7).
the base colour by the [[instance]]'s custom index: 0 is (0.9, 0.2, 0.2), 1 is (0.2, 0.8, 0.2), 2 is (0.2, 0.4, 0.9) | the checks expect rgb(230, 51, 51) at (19, 19), rgb(51, 204, 51) at (44, 13) and rgb(51, 102, 230) at (34, 43), each arrow fully lit. Read with the [[instance]]'s own index, its place in the top level, each arrow took another's colour, 2 of 6 (`renders/variants.out`, lines 569 to 625): Step 7 stores them out of custom-index order for that. The blocker, custom index 3, is never coloured: no camera ray reaches it, and shadow rays skip this shader.
the hit point: the ray's world origin plus its world direction times the hit's distance | the distance is the parametric distance along the ray, in lengths of its direction: so the point is right whatever the direction's length.
`lit` set to 0.0 before the shadow ray | for a shadow ray that hits something, the closest-hit shader "is skipped if ... the ray flags included SkipClosestHitShaderKHR" (the specification, "Ray Result Determination"), and no miss runs: nothing writes `lit`, so it keeps what it had, and 0 says shadowed. Measured: left unset, (30, 45) came out fully lit, rgb(51, 102, 230), 5 of 6, in each of five runs (lines 406 to 525). An unset payload holds no defined value, so another GPU may give another colour there.
the shadow ray: from the hit point, tMin 0.001, toward the light normalised, tMax the distance to the light | anything beyond the light does not shadow; 0.001 starts it off the [[surface]] it leaves. From distance 0 all six checks still pass (lines 151 to 160), because this GPU does not report a hit on the [[surface]] the ray leaves (Step 4): no check here can see it, and another GPU may.
its flags: `gl_RayFlagsOpaqueEXT`, `gl_RayFlagsTerminateOnFirstHitEXT` and `gl_RayFlagsSkipClosestHitShaderEXT` | skip the closest hit: without it, this shader runs again for every shadow ray that meets the blocker, with the camera's payload type, and traces again, one level deeper than the pipeline's recursion of 2 (Step 8) allows. Measured: (30, 45) came out rgb(24, 49, 110), 5 of 6, and the layer said nothing (lines 672 to 695). Terminate on the first hit: any hit is enough to say shadowed, "once the first hit is confirmed, the ray trace is terminated" (the specification, "Ray Closest Hit Determination"). Without it the trace looks on for the nearest hit, but a hit is still a hit and `lit` stays 0, so all six checks pass (lines 696 to 705): the flag saves work, and no check can see it.
its cull mask 0xFF, record offset 0, record stride 1, miss index 1, payload location 1 | miss index 1 is the shadow miss's record (Step 4's table); sent to 0, the sky shader ran into a payload meant for one float, and the lit arrows came out darker, 3 of 6 (Step 4). Location 1: `lit`.
the colour: the base times (0.35 + 0.65 times `lit`) | lit, the base itself, as the checks expect; shadowed, 35 per cent: rgb(18, 36, 80) at (30, 45). With no shadow ray at all, the colour simply the base, (30, 45) came out fully lit, 5 of 6 (lines 382 to 405).

@checks All six picture checks start passing at once: each needs all four shaders.

@hint
The built-ins: `gl_InstanceCustomIndexEXT` (an `int`), `gl_WorldRayOriginEXT`, `gl_WorldRayDirectionEXT` and
`gl_HitTEXT`. `length` and `normalize` of the vector to the light give the shadow ray's tMax and direction. The flags
combine with `|`.

@pseudo
#version 460, extension GL_EXT_ray_tracing : require
the three declarations of Step 1 for hit.rchit

main:
    i = the instance's custom index
    base = (0.9, 0.2, 0.2) if i is 0, (0.2, 0.8, 0.2) if i is 1,
           else (0.2, 0.4, 0.9)
    p = world ray origin + world ray direction * hit distance
    toLight = (1.0, 1.0, 2.0) - p
    lit = 0.0                      (shadowed, unless the shadow miss runs)
    traceRayEXT(scene, Opaque | TerminateOnFirstHit | SkipClosestHitShader,
                0xFF, 0, 1, 1, p, 0.001, normalize(toLight),
                length(toLight), 1)
    colour = base * (0.35 + 0.65 * lit)

@mine

@seen

# Run it

## Step 12 · Run it {quick}

```
RunApps.bat 120           # Linux: ./RunApps.sh 120
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU: the reference app passed all five stages, 6 of 6 (12 November). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and passed; that run predates this lesson's change of scene (the blocker, the order of the arrows, the sixth check) and the move of the four shaders out of the folder, so it has not been repeated on Windows.

@box At work
A renderer's ray generation shaders are its cameras: one for the primary [[view]], often jittered within the pixel a
little each frame for antialiasing, and others for reflections or for baking light. Its miss shaders are as many as its
kinds of ray: the sky for what the camera sees, "nothing in the way" for shadows, an environment for reflections, each
reached by its own miss index.
@end

# Where this shows up next

- [Lesson 121](lesson:121) is closest hit and any hit.
