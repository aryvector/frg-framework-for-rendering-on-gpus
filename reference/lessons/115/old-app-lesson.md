lesson: 115
title: BLAS and TLAS
emoji: 🌳
kind: Shader
time: about three hours: ten minutes of warm-up, forty of reading with measurements, then four steps and a run.

# Warm-up

One fixit from Lesson 114, about ten minutes. A colleague's conversion piles every instance up at the centre. Before
you open a hint, say which of the sixteen floats holds element (r, c) of a matrix stored column by column.

@fixit 114a

# Before you start

@outcome
The course's first ray-traced frame, from an app of yours: two bottom-level acceleration structures, four
[[instances]] of them in a top-level one, and a ray query that reads what the top level adds to each [[instance]], its
custom index, and that skips [[instances]] by their mask. Measured first, on the course's GPU: the scene as the lesson builds it, with the material
read another way, with the masks changed, and the memory one mesh a hundred times takes, instanced and merged. Then you
write all of it: `main.cpp`, which builds the structures with your Lesson 114 functions, and `shader.comp`, the trace.

**Time:** about three hours: ten minutes of warm-up, forty of reading with measurements, then four steps and a run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · What the top level adds {background}

Lesson 114 put one mesh in a BLAS and three [[instances]] of it in a TLAS. A scene has several meshes, so several
BLASes, and the TLAS holds an [[instance]] record for each place one of them appears. Besides its transform and its
BLAS, each record carries two numbers a shader can use:

- the **custom index**, 24 bits, any number the application chooses: "a 24-bit user-specified index value accessible
  to ray shaders in the InstanceCustomIndexKHR built-in", in the specification's words. Here, which material the
  [[instance]] has.
- the **mask**, 8 bits. A ray carries a **cull mask**, and "The [[instance]] may only be hit if
  `Cull Mask & instance.mask != 0`". Here, which rays see the [[instance]]. The shader never reads the mask: the
  traversal compares it with the ray's cull mask and skips what shares no bit.

A shader can also ask for the hit's **instance [[id]]**: the [[instance]]'s position in the TLAS's array, which is only the
order the records were written in.

The scene: the arrow and a glass panel, the glass above the arrows at z = 0.5, and four [[instances]] written in an
order that is not the order of their custom indices.

@figure table

## Step 2 · Measured: the material by custom index, and by position {background}

One ray per pixel of a 64 by 64 frame, straight down from z = 1, cull mask 0x01; each pixel the material of the custom
index it hits (`renders/measure115.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-10

@image 115-right.png,115-id.png Left: the material by custom index, four times as large. Right: by instance [[id]], the position in the top level.

By custom index, each arrow has its own material and the glass is not seen. By instance [[id]], the red arrow, at
position 2, is blue; the blue one, at position 1, green; the green one, at position 3, grey. Nothing reported either:
both are valid numbers to read. Built in another order, the scene would keep its custom indices and change its
positions.

## Step 3 · Measured: the masks {background}

@terminal renders/make.out 11-18

@image 115-cull.png The rays with cull mask 0xFF: the glass, grey, covers the green arrow but for its tail.

@figure masks

With a cull mask of 0xFF, every [[instance]] can be hit, and the rays stop at the glass: 675 grey pixels, 16 of the
green arrow's 128 left, its tail, past the glass's lower edge. The glass with mask 0x03 shares bit 0x01 with the rays,
and the picture is the same. A mask hides an [[instance]] only from rays whose cull mask has none of its bits.

## Step 4 · Measured: one mesh a hundred times {background}

What the device asks for when the same mesh appears 100 times: once in a BLAS and 100 [[instances]] in a TLAS, against
all 100 copies merged into one BLAS. `vkGetAccelerationStructureBuildSizesKHR` reads the counts, not the data, so no
buffer is needed to ask:

@terminal renders/make.out 19-26

@figure sizes

For the arrow, 17,944 bytes instanced against 31,232 merged: 1.7 times. For a mesh of 3,000 triangles, 329,640
against 31,199,992: 94.6 times, since merging stores every triangle a hundred times and the TLAS's 17,624 bytes do not
grow with the mesh. A copy that [[moves]] on its own needs an [[instance]] anyway; one that never [[moves]] can be merged, at
that price.

## Step 5 · What the app does, and its mistakes {background}

Lesson 112's app, with a device that has the three extensions and device addresses, two BLASes built from your
`DescribeTriangles`, a TLAS from your `MakeInstance`, a 64 by 64 RGBA8 storage image at binding 0 and the TLAS at
binding 1: eight by eight groups of 8 by 8. After the frame is written to `--out`, the app asks for Step 4's sizes and
logs them. The finished app changed one way at a time, through `RunApps` with the reference engine
(`renders/variants.py`, which needs the maintainer's reference app, and `renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 7 of 7 | |
| the material by instance [[id]] | stage 3 | the shader reads the instance [[id]], not the custom index |
| cull mask 0xFF | stage 5, 4 of 7 | pixels (46, 23), (46, 13) and (58, 8) grey |
| the glass's mask 0x03 | stage 5, 4 of 7 | the same three pixels grey |
| each custom index the TLAS position | stage 5, 1 of 7 | the red arrow blue, the blue one green, the green one grey |
| the turn the other way: the matrix transposed | stage 5, 5 of 7 | (34, 41) and (31, 41) black: the blue arrow points up and to the left |
| rays through the pixels' corners | stage 5, 6 of 7 | (31, 41) black |
| y not flipped | stage 5, 1 of 7 | the picture upside down |
| no `rayQueryProceedEXT` at all | stage 5, 1 of 7 | every arrow pixel black: nothing was committed |
| the committed type not tested | stage 4 | the app crashed, exit code 139 |
| the shader at `#version 450` | stage 3 | "'rayQueryEXT' : undeclared identifier" |
| the shader without `GL_EXT_ray_query` | stage 3 | "syntax error" at the scene's declaration |
| the `accelerationStructure` feature off | stage 4 | `VUID-vkCmdBuildAccelerationStructuresKHR-accelerationStructure-08923` and three more |
| the `rayQuery` feature off | stage 4 | `VUID-VkShaderModuleCreateInfo-pCode-08740` and `VUID-VkMemoryBarrier2-dstAccessMask-06256` |
| without `VK_KHR_deferred_host_operations` | stage 4 | `VUID-vkCreateDevice-ppEnabledExtensionNames-01387` |
| the device without buffer device addresses | stage 4 | `VUID-vkGetBufferDeviceAddress-bufferDeviceAddress-03324` and `VUID-VkMemoryAllocateInfo-flags-03331` |
| the allocator without device addresses | stage 4 | `VUID-vkBindBufferMemory-bufferDeviceAddress-03339` |
| the buffers without `SHADER_DEVICE_ADDRESS` usage | stage 4, exit code 1 | "Reading the vertices' address failed: InvalidArgument" |
| the structures' buffer without `ACCELERATION_STRUCTURE_STORAGE` usage | stage 4 | `VUID-VkAccelerationStructureCreateInfoKHR-buffer-03614` |
| the scratch without `STORAGE_BUFFER` usage | stage 4 | `VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03674` |
| a build's inputs without `BUILD_INPUT_READ_ONLY` usage | stage 4 | `VUID-vkCmdBuildAccelerationStructuresKHR-geometry-03673` |
| the descriptor allocator without an acceleration structure | stage 4, exit code 1 | "Allocating the set failed: OutOfMemory" |
| the top level not written to the set | stage 4 | `VUID-vkCmdDispatch-None-08114` |
| a function called by its name, not loaded | stage 2 | "The link failed", naming `vkGetAccelerationStructureBuildSizesKHR` |
| the [[instance]] records' address 4 bytes on, off a multiple of 16 | stage 4, exit code 1 | the app's check: "The [[instances]]' address is not 16-byte aligned" |
| the same, without the app's check | stage 4 | `VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03715` |

Two rows show what the two checks added on 11 November are for: the turn the other way and the rays through the
corners each passed the first five checks (`renders/variants-five-checks.out`), since those lie well inside each arrow,
near its axis, where both turns and both rays land on the same arrow (`renders/edges.out`).

Nine changes pass, and the rules say for each why. Four change nothing here: Lesson 112's red clear kept (the shader
writes every pixel), ray flags `gl_RayFlagsNoneEXT` (the meshes are opaque already), one `rayQueryProceedEXT` in place
of the loop (with only opaque geometry the first call runs the whole walk) and no bounds check (8 by 8 groups of 8 by
8 cover 64 by 64 exactly). Five are mistakes that this GPU or this scene does not show: the device without `SetComputeRequired`
and the command pool at its default queue family (this GPU has one queue family, which does both), the scratch not
aligned up (every scratch address here was a multiple of 8 already), the material index not limited to 3 (every custom
index here is 3 or less), and no barrier after a build. The last is undefined behaviour that happens to work here: no
check, and not the layer, can see it.

# Part 2 · Where the code goes

## Step 6 · Two files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson115/main.cpp` (new) | Lesson 112's app: the device and the build; the scene, the frame and the trace; the sizes | 7, 8, 9 |
| `apps/lesson115/shader.comp` (new) | the trace | 10 |

What the two files share is fixed by the app's set (Step 8): which binding holds the frame, and which the scene. And the
shader needs syntax the course has not used before: GLSL 4.60, the ray query extension, and a uniform that is an
acceleration structure. That much is the contract, so it is given here and in the README; the names are yours, the
version, the extension, the bindings and the types are not:

```
#version 460
#extension GL_EXT_ray_query : require
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
```

In words: the shader is GLSL 4.60, the version ray queries need. The second line turns on `GL_EXT_ray_query`, which
gives GLSL the types `accelerationStructureEXT` and `rayQueryEXT` and the `rayQuery...EXT` functions; without it the
compiler does not know them. The frame is Lesson 56's storage image, 8 bits a channel. The scene is a uniform of type
`accelerationStructureEXT`: the shader reads the top level through it, from a descriptor of type
`VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR`.

Given: `README.md` (the assignment), `expected.spec` (the checks) and `apps/common/WritePng.hpp`. Run `RunApps.bat 115`
(Linux: `./RunApps.sh 115`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The device and the build {think}

@job
`main.cpp`, new, from your Lesson 112 app: the program renamed, its input taken out, and in their place a device that
can build acceleration structures and run ray queries, and three small [[helpers]] the next steps build with. `buffer`
makes a host-visible buffer that has a device address, copies data into it, and keeps it alive to the end. `build`
builds one structure, bottom or top level, from one geometry and returns its device address. `bottom` describes a mesh
whose vertices and indices it is given, checks it, and builds its bottom level. Nothing is built yet: Step 8 builds the
scene, and until there is a shader `RunApps` stops before it runs the app, so for now it only has to build. `main.cpp`
includes the engine headers whose names it uses (`<Module/X.hpp>`, Lesson 05, Step 7), `../common/WritePng.hpp`, and
the standard headers it uses, since an app has no `Pch.hpp`.

@idea
Everything an acceleration structure build reads is named by a device address, not by a buffer handle: the vertices,
the indices, the [[instance]] records, the scratch, and each [[instance]]'s bottom level, which an [[instance]]
holds as "a BLAS's address" (Lesson 114, Step 1). So the
device must hand out addresses, the memory must be allocated for them, and every buffer must ask for one. A build has
three parts that are always the same: ask the device how many bytes the structure and its scratch need, make a buffer
of each and the structure on the first, then record the build and wait for it. Written once as `build`, the two
bottom levels and the top level are three calls. The figure is the order a build goes in, and what each part is told.

@figure build

@rules
== From your Lesson 112 app
your Lesson 112 app, renamed: the log category `Lesson115`, the program and application name `lesson115`, the title "BLAS and TLAS"; the option `out`, "Where to write the frame", default `frame.png`; `W` and `H` 64 | the log and `--help` then say which lesson's app this is; the checks read a 64 by 64 picture.
taken out: `frame.bin`, its buffer and its checks, and the list reversed and the second run (Lesson 112, Step 8); the check's lambda may stay, run once, or become one plain `ImmediateSubmit` | this app has no input file; the frame comes from the scene, and it is traced once.
kept: the instance with the validation layer, `Take` and `Fail`, the app's folder, and the command pool for the graphics queue's family | Lesson 112, Step 7: the same five stages judge it. Stage 4 fails on an exit code other than 0, on any validation or synchronisation message, on a timeout, and on no image at `--out` (`RunApps.sh`). The pool: `ImmediateSubmit` submits to the graphics queue, and "The commandBuffer ... must have been allocated from a VkCommandPool that was created for the same queue family queue belongs to" (`VUID-vkQueueSubmit2-commandBuffer-03878`). This GPU has one queue family (Lesson 56, Step 8): measured, a pool left at its default family passed all seven checks (`renders/variants.out`, lines 266 to 275), so that is checked only by reading it.
== The device
the three extensions by `AddRequiredExtension`: `VK_KHR_acceleration_structure`, `VK_KHR_ray_query` and `VK_KHR_deferred_host_operations` | the first two give the builds and the shader's queries; the first requires the third, and "All required device extensions for each extension in the VkDeviceCreateInfo::ppEnabledExtensionNames list must also be present in that list" (`VUID-vkCreateDevice-ppEnabledExtensionNames-01387`). Measured without the third: stage 4 stops on that VUID (lines 246 to 255).
two feature structures chained by `AddExtensionStruct`: the acceleration structure features with `accelerationStructure`, and the ray query features with `rayQuery`, both `VK_TRUE` | an extension enabled is not its feature on. "The ... accelerationStructure feature must be enabled" for a build (`VUID-vkCmdBuildAccelerationStructuresKHR-accelerationStructure-08923`): measured off, stage 4 stops on it and three more (lines 201 to 213). With `rayQuery` off, the shader module is refused, `VUID-VkShaderModuleCreateInfo-pCode-08740`, and so is the build's barrier to the compute stage, `VUID-VkMemoryBarrier2-dstAccessMask-06256` (lines 214 to 224).
`SetBufferDeviceAddress(true)`, `SetComputeRequired(true)` and, as before, `SetPresentRequired(false)` (Lesson 06, Steps 6 and 15) | device addresses: measured off, stage 4 stops on `VUID-vkGetBufferDeviceAddress-bufferDeviceAddress-03324` (lines 225 to 235). Compute: the trace is a compute dispatch on the graphics queue, so that queue's family must have compute. This GPU's one family has it: measured, left out, all seven checks pass (lines 256 to 265), so that is checked only by reading it.
the allocator from `AllocatorBuilder` with `SetDeviceAddresses(true)` (Lesson 11, Step 12) | memory behind an address must be allocated with `VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT`: measured without it, stage 4 stops on `VUID-vkBindBufferMemory-bufferDeviceAddress-03339` (lines 236 to 245).
the five functions `vkGetAccelerationStructureBuildSizesKHR`, `vkCreateAccelerationStructureKHR`, `vkDestroyAccelerationStructureKHR`, `vkCmdBuildAccelerationStructuresKHR` and `vkGetAccelerationStructureDeviceAddressKHR`, each by `vkGetDeviceProcAddr`; any of them null, `Fail` | they belong to an extension, and this machine's loader exports none of the five by name (`renders/loader.out`): measured, one of them called by its name, the app does not link: stage 2 says "The link failed", names it, and says that a name starting with vk is a Vulkan function the loader does not export, to get with `vkGetDeviceProcAddr` (lines 653 to 663).
the scratch alignment, the device's minimum scratch offset alignment, from the acceleration structure properties chained into one `vkGetPhysicalDeviceProperties2` | it is this device's number: 8 on the course's GPU, up to 256 elsewhere (`AlignUp`'s comment, Lesson 114).
== The [[helpers]]
`buffer`: a `FRG::Resources::Buffer` of the size asked, `MemoryUsage::HostVisible`, its usage the one asked plus `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT`; the data, when there is any, copied in through `MappedData`; kept in a `std::vector` of `std::unique_ptr<FRG::Resources::Buffer>`; a reference to it returned | every buffer here is read by its address, and without that usage your `DeviceAddress` refuses it (Lesson 15, Step 18): measured, the app stopped with exit code 1, "Reading the vertices' address failed: InvalidArgument" (lines 276 to 288). Host-visible: the CPU writes the meshes and records straight in. `std::unique_ptr`: a `std::vector<FRG::Resources::Buffer>` moves its buffers to new storage when it grows and frees the old, so a reference taken earlier would point into freed memory; a `std::unique_ptr`'s buffer never moves. Kept to the end: a structure reads its buffers whenever it is built or traced.
`build(type, geometry, count)`: a `VkAccelerationStructureBuildGeometryInfoKHR` of that type, mode `VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR`, one geometry; its sizes from `vkGetAccelerationStructureBuildSizesKHR`, the device build type, with `count` | `count` is the primitives of the one geometry: triangles for a bottom level, [[instances]] for a top level. The sizes say how many bytes the structure needs, and its scratch.
the structure's buffer: `accelerationStructureSize` bytes, the usage `..._ACCELERATION_STRUCTURE_STORAGE_BIT_KHR`; the structure created on it by `vkCreateAccelerationStructureKHR`, with that buffer, that size and that type, and kept in a `std::vector` for the end | "buffer must have been created with a usage value containing ... ACCELERATION_STRUCTURE_STORAGE ..." (`VUID-VkAccelerationStructureCreateInfoKHR-buffer-03614`): measured without it, stage 4 stops on that VUID (lines 289 to 298).
the scratch: a buffer of `buildScratchSize` plus the alignment, usage `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`; its address rounded up with your `AlignUp` (Lesson 114, Step 10) | the scratch "must be a multiple of" that alignment (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03710`); the extra bytes leave room to round up. In Lesson 114, Step 5, an address off the alignment was the one mistake the layer reported. Here a scratch not rounded up passed (lines 329 to 338), because every scratch address this allocator gave was a multiple of 8 already (`renders/scratch.out`): checked only by reading it. The usage: "must have been created with VK_BUFFER_USAGE_STORAGE_BUFFER_BIT" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03674`), measured (lines 299 to 308).
the build: the info's `dstAccelerationStructure` the new structure and its scratch the rounded address; one range, `count` primitives, offsets and first vertex 0; recorded with `vkCmdBuildAccelerationStructuresKHR` in one `ImmediateSubmit`; failed, `Fail` | `ImmediateSubmit` waits for the GPU (Lesson 15, Step 16), so the structure is built when `build` returns.
in the same command buffer, after the build, a memory barrier: from the acceleration structure build stage's writes, `ACCELERATION_STRUCTURE_WRITE`, to the reads, `ACCELERATION_STRUCTURE_READ`, of the next builds and the compute shader, stages `ACCELERATION_STRUCTURE_BUILD` and `COMPUTE_SHADER` | the top level reads the bottom levels as it builds, and the shader reads the top level: each build's writes must be visible to the next reader. Waiting on a fence does not do that: a fence signal's "second access scope is empty" (the specification, "Fence Signaling"). Measured without the barrier, all seven checks pass and synchronization validation says nothing (lines 339 to 348): that is undefined behaviour that works on this GPU, not a right app, and no check can see it.
`build` returns the structure's address from `vkGetAccelerationStructureDeviceAddressKHR` | an [[instance]] names its bottom level by this address (Lesson 114, Step 9).
`bottom(vertices, indices)`: the two buffers, the usage `..._BUILD_INPUT_READ_ONLY_BIT_KHR`; a `TriangleMeshDesc` of their addresses, the vertex count (three floats a vertex), the stride 12 and the index count; your `ValidateTriangles`, any sentence it returns logged by `Fail`; your `DescribeTriangles`; `build` of a bottom level with the range's primitive count | a build's input buffers must have that usage (`VUID-vkCmdBuildAccelerationStructuresKHR-geometry-03673`), measured (lines 309 to 318). Lesson 114, Step 4: a wrong count builds without a word, so the check comes before the build. The mesh is opaque, as `TriangleMeshDesc` starts. The two addresses must be multiples of 4, a float's and an index's size (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03711`, `-03712`): the allocator gave multiples of 64 here (`renders/scratch.out`), checked only by reading it.
at the end, before `return 0`: each structure destroyed with `vkDestroyAccelerationStructureKHR` | they are raw Vulkan handles the app made, not engine objects: nothing else destroys them. The buffers they live in are freed after, when the vector of buffers goes out of scope.

@checks `RunApps` stops at stage 3 after this step: there is no shader yet. The app first runs at Step 10.

@hint
`AddRequiredExtension` and `AddExtensionStruct` on `DeviceBuilder` (Lesson 06, Step 15) take the extension's name macro
and the address of your feature structure; set each structure's `sType`, the rest zero. `vkGetDeviceProcAddr` returns
a `PFN_vkVoidFunction`: `reinterpret_cast` it to the function's own `PFN_` type. `std::make_unique<FRG::Resources::Buffer>` takes
the `Buffer` that `Take` returns, by move. The full names: `VkPhysicalDeviceAccelerationStructureFeaturesKHR`,
`VkPhysicalDeviceRayQueryFeaturesKHR`, `VkPhysicalDeviceAccelerationStructurePropertiesKHR` and its
`minAccelerationStructureScratchOffsetAlignment`; `VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR`; the usages
`VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR` and
`VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR`; the barrier's
`VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR`, `VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR` and
`VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR`. The trap: `vkCmdBuildAccelerationStructuresKHR` takes an array of
pointers to range arrays, so a pointer to your one range goes in, by its address.

@pseudo
from your Lesson 112 app: rename to Lesson115 / "lesson115",
    Arguments("lesson115", "BLAS and TLAS"),
    out: "Where to write the frame", "frame.png", short name 'o'
    take out frame.bin, its buffer, its checks, the reversed run
    W = 64, H = 64
asFeatures: accelerationStructure = VK_TRUE
rqFeatures: rayQuery = VK_TRUE
device = DeviceBuilder: SetPresentRequired(false),
    SetComputeRequired(true), SetBufferDeviceAddress(true),
    AddRequiredExtension(acceleration structure), (ray query),
    (deferred host operations), AddExtensionStruct(asFeatures),
    (rqFeatures), Build(instance)
allocator = AllocatorBuilder().SetDeviceAddresses(true).Build(device)
pool: CommandPool on the graphics queue's family, as before
the five functions by vkGetDeviceProcAddr; any null:
    Fail("The acceleration-structure functions could not be loaded")
asProps (acceleration structure properties) by
    vkGetPhysicalDeviceProperties2

keep = a vector of unique_ptr<Buffer>
buffer(size, usage, data):
    BufferBuilder: size, usage | SHADER_DEVICE_ADDRESS, HostVisible
    into keep; if data: memcpy into its MappedData
    return a reference to it
structures = a vector of VkAccelerationStructureKHR
build(type, geometry, count):
    info: type, mode BUILD, 1 geometry
    sizes = getSizes(DEVICE build type, info, count)
    storage = buffer(accelerationStructureSize,
                     ACCELERATION_STRUCTURE_STORAGE, none)
    align = asProps.minAccelerationStructureScratchOffsetAlignment
    scratch = buffer(buildScratchSize + align, STORAGE_BUFFER, none)
    create the structure on storage, that size and type;
        not VK_SUCCESS: Fail; add it to structures
    info.dst = it; info.scratch = AlignUp(scratch's address, align)
    range = {count, 0, 0, 0}
    ImmediateSubmit: buildAs(1 info, the range's address);
        barrier BUILD / AS_WRITE -> BUILD | COMPUTE / AS_READ
    on failure: Fail("Building an acceleration structure failed")
    return addressOf(the structure)
bottom(vertices, indices):
    vb, ib = buffer(their bytes, BUILD_INPUT_READ_ONLY, their data)
    mesh: the two addresses, vertexCount = floats / 3, stride 12,
          indexCount
    for each sentence of ValidateTriangles(mesh): Fail(it)
    g = DescribeTriangles(mesh)
    return build(BOTTOM_LEVEL, g.geometry, g.range.primitiveCount)

at the end: destroyAs each of structures; return 0

@mine

@seen The shader is not there yet: stage 3 says so.

## Step 8 · The scene, the frame and the trace {think}

@job
`main.cpp` again, between the [[helpers]] and the end: the scene of Step 1, two bottom levels and four [[instances]] in a
top level, built with Step 7's [[helpers]]; then the frame, the set with the top level at binding 1, the pipeline and the
commands, as your Lesson 112 app had them; then the frame to `--out`. Its result is the frame in that file and exit
code 0; anything that fails is logged and ends the program with another code. The shader is not written yet, so the
app does not run: this step only has to build.

@idea
The scene is data the README gives: two meshes, and four rows of a table that say which mesh each [[instance]] is, how
it is turned and [[moved]], its custom index and its mask. Two things need thought. The order: the rows are stored in
the top level in the README's order, which is not the order of their custom indices, so a shader that reads an
[[instance]]'s place instead of its custom index shows it (Step 2). And the turn: each transform is a 4 by 4 matrix kept
column by column, and a turn's first column is where the x axis goes, (cos, sin); a matrix with the sines swapped turns
the other way (Lesson 114, Step 3 measured a transposed turn too, from copying the floats as they lie). The top level is then one more `build`, of
a geometry whose type is [[instances]] and whose data is the records' buffer. The rest is Lesson 112's frame and
commands, with binding 1 a different kind of descriptor. The figure is the table.

@figure table

@rules
== The scene
the two meshes of the README, three floats a vertex, 32-bit indices: the arrow (7 vertices, the indices 0, 1, 2, 3, 4, 5 and 5, 4, 6) and the glass (4 vertices at z 0.5, the indices 0, 1, 2 and 1, 3, 2), each by `bottom` | the checks read the arrows and the glass where the README puts them.
`TurnAndMove(deg, x, y)`: a turn of `deg` degrees anticlockwise about z, which takes the x axis to (cos, sin), then a move to (x, y, 0), as 16 floats column by column, `AsInstanceDesc`'s order | `AsInstanceDesc`'s transform is column-major (Lesson 114, Step 9): its first four floats are the first column, where the x axis goes. Measured: with `sin` and `-sin` in each other's places, the turn transposed, each arrow turned the other way, and the checks at (34, 41), on the back of the blue arrow's head, and (31, 41) came out black: 5 of 7 (lines 373 to 407).
the four [[instances]] through `MakeInstance`, in the README's order: the glass, not turned, custom index 3, mask 0x02; the arrow at 225 degrees, (0, -0.45), custom index 2, mask 0x01; the arrow at 0 degrees, (-0.45, 0.45), custom index 0, mask 0x01; the arrow at 90 degrees, (0.45, 0.40), custom index 1, mask 0x01; each with its bottom level's address; refused, `Fail` | Step 2: the places in the top level differ from the custom indices on purpose. Measured: each custom index set to the place instead, the red arrow came out blue, the blue one green and the green one grey, 1 of 7 (lines 115 to 190). The masks: Step 3; the glass's mask 0x03, which shares bit 0x01 with the rays, failed three checks (lines 75 to 114).
the records in one buffer, usage `BUILD_INPUT_READ_ONLY`, in that order | the top level reads them by the buffer's address, and an input buffer needs that usage: measured without it, `VUID-vkCmdBuildAccelerationStructuresKHR-geometry-03673` (lines 319 to 328).
the records' address checked to be a multiple of 16; otherwise `Fail`, "The [[instances]]' address is not 16-byte aligned" | the records' address "must be aligned to 16 bytes" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03715`). Vulkan promises a buffer an alignment of its own only for texel, uniform and storage usages (the specification, "Resource Memory Association"), and this buffer has none of them. The engine's allocator places each buffer at its memory's own alignment, and here every buffer's address was a multiple of 64 (`renders/scratch.out`); nothing promises that on another GPU. With the check, a device that gives less stops with a message, as Lesson 75's app does. Measured: the address taken 4 bytes on, stage 4 stops on that message (lines 664 to 676); without the check, the build ran and the layer reported `VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03715`, at stage 4 (lines 677 to 686).
the top level: `build` of type `VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR` with one geometry of type `VK_GEOMETRY_TYPE_INSTANCES_KHR`, its `instances` part's `sType` set and its data the records' buffer address, and a count of 4 | a top level's one geometry is the array of records, and its primitives are the [[instances]]; `arrayOfPointers` stays false, since the buffer holds the records themselves.
== The frame, the set and the trace
the frame: 64 by 64, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer-source usage; the read-back buffer 64 × 64 × 4 bytes, `HostCached`, transfer destination | the checks read a 64 by 64 picture; the shader's `rgba8` is this format; the copy reads the image (Lesson 56, Step 8).
Lesson 112's red clear may stay or go, with the transfer-destination usage it needs | the shader writes every pixel of the frame, so the clear changes nothing: measured, kept, all seven checks pass (lines 191 to 200). Without the usage, a kept clear stops stage 4 (Lesson 112, Step 5).
the set layout: binding 0 a storage image, binding 1 a `VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR`, both for the compute stage; the descriptor allocator with one set of one storage image and one acceleration structure | the shader's two declarations (Step 6). An allocator's pool holds only the types it is told (`SetDescriptorsPerSet`, Lesson 30, Step 17): measured without the second, the app stopped with exit code 1, "Allocating the set failed: OutOfMemory" (lines 349 to 362).
the set written: `WriteImage(0, ...)` with the frame's view, no sampler, `VK_IMAGE_LAYOUT_GENERAL` and the storage-image type; `WriteAccelerationStructure(1, ...)` with the top level (Lesson 31, Step 11) | a descriptor the dispatch uses must be written: measured without the second, stage 4 stops on `VUID-vkCmdDispatch-None-08114` (lines 363 to 372).
the pipeline from `shader.comp` in the app's folder, its group size from the SPIR-V, built with the set's [[layout]]; the groups `DispatchFor({64, 64, 1}, the group size)`, checked by `ValidateDispatch` | as Lesson 112's (Lesson 56, Step 10: without the set's [[layout]], the app crashed). For the shader's 8 by 8, 8 by 8 groups: one invocation for each pixel.
the commands, as Lesson 112's: the frame from `UNDEFINED` to `GENERAL`, the pipeline and the set bound at the compute bind point, the dispatch, the frame to `TRANSFER_SRC_OPTIMAL`, the copy and the host-read barrier; then `Invalidate`, and the frame to `--out` with `frgapp::WritePng` | Lesson 56, Steps 8 and 10: the layout each user of the image expects, and a transition between them that waits for the writes.

@checks `RunApps` still stops at stage 3: there is no shader yet. The app first runs at Step 10.

@hint
`MakeInstance` (Lesson 114, Step 9) takes an `AsInstanceDesc` and returns a `std::optional`: an empty one means
refused. `std::cos` and `std::sin` take radians: degrees times pi over 180. The top level's geometry is a
`VkAccelerationStructureGeometryKHR` whose `geometry` is a union: set `geometry.instances`, not `geometry.triangles`. The
trap: `build` takes the geometry by reference and records the build before it returns, so a geometry on the stack of
the code that calls it is fine.

@pseudo
TurnAndMove(deg, x, y):
    r = deg * pi / 180; c = cos(r), s = sin(r)
    return {c, s, 0, 0,  -s, c, 0, 0,  0, 0, 1, 0,  x, y, 0, 1}

arrow = bottom(the README's 7 vertices, {0, 1, 2, 3, 4, 5, 5, 4, 6})
glass = bottom(the README's 4 vertices, {0, 1, 2, 1, 3, 2})
rows, in this order:
    glass, TurnAndMove(0, 0, 0), custom 3, mask 0x02
    arrow, TurnAndMove(225, 0, -0.45), custom 2, mask 0x01
    arrow, TurnAndMove(0, -0.45, 0.45), custom 0, mask 0x01
    arrow, TurnAndMove(90, 0.45, 0.40), custom 1, mask 0x01
for each row: MakeInstance(transform, customIndex, mask, blas);
    empty: Fail("MakeInstance refused an instance")
records = buffer(their bytes, BUILD_INPUT_READ_ONLY, their data)
at = records' address; if at % 16 is not 0:
    Fail("The instances' address is not 16-byte aligned")
tg: geometryType INSTANCES; instances.sType set;
    instances.data.deviceAddress = at
build(TOP_LEVEL, tg, 4); scene = the last of structures

image: W x H, R8G8B8A8_UNORM, STORAGE | TRANSFER_SRC
readback: W * H * 4 bytes, TRANSFER_DST, HostCached
layout: binding 0 STORAGE_IMAGE, binding 1 ACCELERATION_STRUCTURE,
        both COMPUTE
sets: SetSetsPerPool(1), one STORAGE_IMAGE, one ACCELERATION_STRUCTURE
set = Allocate(layout); DescriptorWriter:
    WriteImage(0, image view, no sampler, GENERAL, STORAGE_IMAGE)
    WriteAccelerationStructure(1, scene); Update
the pipeline, groups = DispatchFor({W, H, 1}, local),
    ValidateDispatch: as Lesson 112's
ImmediateSubmit, recording as Lesson 112's, one dispatch;
    on failure: Fail("Tracing failed")
Invalidate; WritePng to --out

@mine

@seen The same as after Step 7: stage 3 finds no shader yet. Step 10 writes it.

## Step 9 · The sizes, instanced against merged {quick}

@job
`main.cpp` again, after the frame is written: Step 4's question asked of this device. How many bytes does one mesh a
hundred times take, as one bottom level and a top level of 100 [[instances]], against the hundred copies merged into
one bottom level? The app asks for the sizes of a bottom level of the arrow, 7 vertices and 3 triangles, one of 700
vertices and 300 triangles, and a top level of 100 [[instances]], and logs the two totals. Nothing is built. No stage of
`RunApps` reads the log: this step is yours to check, against the line under What you see now.

@idea
`vkGetAccelerationStructureBuildSizesKHR` reads the description of a build and the counts, and none of the data: "Any
VkDeviceOrHostAddressKHR or VkDeviceOrHostAddressConstKHR members of pBuildInfo are ignored by this command" (the
specification, except one pointer of a transform, which this app never sets). So a mesh that does not exist can be
asked about: a description with counts and no addresses is enough, and the question costs no memory. Instanced is the
first plus the top level; merged is the third alone (Step 4).

@figure sizes

@rules
a bottom level's size from counts alone: a `TriangleMeshDesc` with the vertex count, stride 12 and the index count, three a triangle, and no addresses; your `DescribeTriangles`; the build info of Step 7, bottom level, mode `BUILD`, one geometry; the sizes with the range's primitive count | the sizes depend on the counts and the format, not the addresses: `ValidateTriangles` would refuse the zero addresses, so it is not asked here. Two calls: 7 vertices and 3 triangles, the arrow; 700 and 300, the arrow 100 times.
the top level's size: Step 8's top-level geometry, a count of 100 | the same description, 100 [[instances]] where Step 8 has 4.
the result: `accelerationStructureSize` of each; logged at Info, the arrow's bottom level, the top level, the arrow's plus the top level's, and the merged one | Step 4: the two totals are the comparison. On the course's GPU the line is "the arrow's BLAS: 320 bytes; a TLAS of 100 [[instances]]: 17624; 100 arrows instanced: 17944, merged into one BLAS: 31232" (What you see now); another GPU gives other numbers. No check reads the log, so a wrong count shows only there: checked only by reading it.

@checks No check of `RunApps` sees this step. `RunApps` still stops at stage 3: there is no shader yet.

@hint
A second `VkAccelerationStructureBuildGeometryInfoKHR` for the top level points at Step 8's geometry; its count is a
`uint32_t` that the call takes by address. A small lambda that takes the two counts and returns the size keeps the two
bottom-level questions to one line each.

@pseudo
bottomSize(vertices, triangles):
    mesh: vertexCount = vertices, stride 12, indexCount = triangles * 3
    g = DescribeTriangles(mesh)
    info: BOTTOM_LEVEL, mode BUILD, 1 geometry, &g.geometry
    getSizes(DEVICE build type, info, &g.range.primitiveCount, sizes)
    return sizes.accelerationStructureSize
top: TOP_LEVEL, mode BUILD, 1 geometry, &tg; hundred = 100
getSizes(DEVICE build type, top, &hundred, topSizes)
one = bottomSize(7, 3); merged = bottomSize(700, 300)
log Info: "the arrow's BLAS: " one " bytes; a TLAS of 100 instances: "
    topSizes.accelerationStructureSize "; 100 arrows instanced: "
    one + that ", merged into one BLAS: " merged

@mine

@seen The same as after Step 8: stage 3 finds no shader yet. Once Step 10's shader is there and the app runs, its log,
`apps/lesson115/build/run.log`, holds this step's line; on the course's GPU, "the arrow's BLAS: 320 bytes; a TLAS of
100 [[instances]]: 17624; 100 arrows instanced: 17944, merged into one BLAS: 31232".

## Step 10 · The trace {think}

@job
`shader.comp`, new, beside `main.cpp`: one invocation for each pixel of the 64 by 64 frame. Each sends one ray straight
down through its pixel's centre with a ray query, skips the [[instances]] whose mask shares no bit with the ray's cull
mask, and writes into its pixel the material of the custom index of the [[instance]] it hit, or black if it hit
nothing. Its declarations are Step 6's contract. The custom index and the mask are what this step teaches,
and the checks see each: by [[instance]] [[id]], stage 3 fails; with the glass not skipped, three pixels come out grey.

@idea
A ray query is a ray traced from inside an ordinary shader: the shader starts it, lets it walk the structure, then asks
what it hit (Lesson 117 looks inside the walk). Here every [[surface]] is opaque, so the walk needs no help from the
shader: started, run to its end, asked. The answer it keeps at the end is the **committed** intersection, the nearest
hit; a ray that hit nothing has none, and its pixel is black. The ray itself comes from the pixel: its centre, from -1
to 1 in x and y, with y flipped, since an image's rows run down and the scene's y runs up. The figure is the masks.

@figure masks

@rules
== The shader's frame
the contract of Step 6: `#version 460`, `GL_EXT_ray_query` required, the frame at binding 0, the scene at binding 1 | the app's set (Step 8). Measured: at `#version 450`, stage 3 stops on "'rayQueryEXT' : undeclared identifier" (lines 408 to 419); without the extension, on a "syntax error" at the scene's declaration (lines 420 to 431).
the file `shader.comp`, beside `main.cpp`; the group 8 by 8 | stage 3 checks `shader.comp`, and the app loads it by that name and reads its group size (Step 8): 8 by 8 groups of 8 by 8 cover the frame exactly. 
the four materials, by custom index: 0 is (0.9, 0.2, 0.2), 1 is (0.2, 0.8, 0.2), 2 is (0.2, 0.4, 0.9) and 3 is (0.7, 0.7, 0.7) | the README's: the checks expect rgb(230, 51, 51) at (13, 17), rgb(51, 102, 230) at (34, 44), (34, 41) and (31, 41), and rgb(51, 204, 51) at (46, 23) and (46, 13), each within 3.
the pixel `p`: the global invocation [[id]]'s x and y; outside 64 by 64, return | Lesson 56, Step 4. Here the groups cover the frame exactly, so no invocation is outside: measured, without the check all seven pass (lines 643 to 652); it keeps the shader right for a frame that is not a multiple of 8.
== The ray
the point: (`p` + 0.5) / 64, times 2, less 1, in floats | the pixel's centre, from -1 to 1. Measured through the corner instead, (31, 41) was black: 6 of 7 (lines 432 to 452).
the origin (x, -y, 1), the direction (0, 0, -1), tMin 0.001, tMax 10.0 | straight down from above everything: the glass is at z 0.5 and the arrows at 0. `-y`: an image's rows go down and the scene's y goes up, so the frame's top row, y 0.984, is the scene's top. Not flipped, the picture was upside down, 1 of 7 (lines 453 to 525). tMin and tMax: the arrows are 1 away, and a tMax under 1 would miss them; their exact values are checked only by reading them.
one `rayQueryEXT` variable, started with `rayQueryInitializeEXT`, whose arguments are, in order (the function's signature from `GL_EXT_ray_query`, given as the contract, since the course has not used it): the query, the scene, the ray flags `gl_RayFlagsOpaqueEXT`, the cull mask 0x01, the origin, tMin, the direction and tMax | the cull mask is ANDed with each [[instance]]'s mask, and "The instance may only be hit if Cull Mask & instance.mask != 0" (Step 1): 0x01 skips the glass, 0x02. With 0xFF, three pixels came out grey, 4 of 7 (lines 35 to 74). The flags: every mesh here is opaque already (`TriangleMeshDesc`'s `opaque` starts true), so `gl_RayFlagsNoneEXT` passed as well (lines 526 to 535): the flag says what the shader means, and Lesson 117 shows what changes when a mesh is not opaque.
the walk: `rayQueryProceedEXT` in a loop with nothing in it, until it returns false | the specification: "Opaque geometries continue through traversal as normal, whereas non-opaque geometries need to be either confirmed or discarded by shader code". Here nothing is non-opaque, so the walk runs to its end inside the first call, and one call in place of the loop passed (lines 536 to 545); the loop is what stays right once a mesh is not opaque (Lesson 117). No call at all, and nothing is ever committed: every arrow pixel black (lines 546 to 618).
== The pixel
black, unless the committed intersection's type, asked with `rayQueryGetIntersectionTypeEXT` and a second argument `true`, is a triangle | a ray that hit nothing has no committed intersection, and asking it for a custom index is asking for something that is not there. The check at (58, 8), where only the skipped glass lies, expects black, rgb(0, 0, 0) within 2. Measured without the test, the app crashed, exit code 139, at stage 4 (lines 619 to 632).
then the material at the committed intersection's custom index, no larger than 3 | the number the app chose (Step 2). Stage 3's two checks look for `OpRayQueryGetIntersectionInstanceCustomIndexKHR` and forbid `OpRayQueryGetIntersectionInstanceIdKHR`, the [[instance]]'s place: measured, by [[instance]] [[id]], stage 3 fails both (lines 11 to 34). No larger than 3: there are four materials, and reading a GLSL array past its end is not defined. Every custom index here is 3 or less, so without it all seven pass (lines 633 to 642): checked only by reading it.
one `imageStore` at `p`, the colour with alpha 1 | each pixel is its own ray's.

@checks Stage 3 reads only the shader; with it, the app runs, and all seven of the picture's checks pass.

@hint
`rayQueryEXT q;` is how a query is declared, a local variable like any other. The query functions all take the query
first. The type and the custom index are `rayQueryGetIntersectionTypeEXT` and
`rayQueryGetIntersectionInstanceCustomIndexEXT`, each asked of the committed intersection by a second argument `true`;
a hit on a triangle is the type `gl_RayQueryCommittedIntersectionTriangleEXT`; `false`
asks of the candidate the walk stopped at, which Lesson 117 uses. `min` takes two `int`s. `imageStore` takes an
`ivec2`. The trap: the frame's y and the scene's y run opposite ways.

@pseudo
the contract of Step 6
the group: local size x 8, y 8
kMaterial = the four materials, a vec3 array of 4

main:
    p = ivec2(the global invocation id .xy)
    if p.x >= 64 or p.y >= 64: return
    xy = (vec2(p) + 0.5) / 64.0 * 2.0 - 1.0
    a rayQueryEXT q
    rayQueryInitializeEXT(q, scene, gl_RayFlagsOpaqueEXT, 0x01,
                          (xy.x, -xy.y, 1.0), 0.001, (0, 0, -1), 10.0)
    while rayQueryProceedEXT(q): nothing
    colour = black
    if the committed type is gl_RayQueryCommittedIntersectionTriangleEXT:
        colour = kMaterial[min(the committed custom index, 3)]
    imageStore(frame, p, vec4(colour, 1.0))

@mine

@seen

# Run it

## Step 11 · Run it {quick}

```
RunApps.bat 115           # Linux: ./RunApps.sh 115
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU: the reference app passed all
five stages, 7 of 7 (11 November). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and
passed; that run predates the change of 11 November to the include lines and the two checks added (the blue arrow's
turn and the pixel's centre), so it has not been repeated on Windows.

@box At work
A renderer's TLAS has an [[instance]] for each object that can be hit, its custom index naming the object, so a hit
leads back to its material and its transform; the masks separate what different rays see, such as shadow rays that
skip glass or a first-person [[view]] that skips the player's own body. Meshes that never move are often merged into one
BLAS, where the memory allows, since a ray then has fewer [[instances]] to sort through. That is common practice, not
measured here: this lesson measured memory (Step 4), not tracing time.
@end

# Where this shows up next

- [Lesson 116](lesson:116) is build, update and compaction.
