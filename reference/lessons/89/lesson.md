lesson: 89
title: The meshlet pipeline builder
emoji: 🧱
kind: Engine
shape: 4
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then four steps, each tested.

# Warm-up

One fixit from Lesson 88, about ten minutes. A colleague's particles are written by C++ and moved by a shader, and not
one reads back what C++ wrote. Before you open a hint, say where the shader puts a `vec3` that follows a `vec3`.

@fixit 88a

# Before you start

@outcome
A pipeline with no vertex stage: `VK_EXT_mesh_shader`. Each mesh workgroup writes its own vertices and triangles, a
meshlet at a time, and `vkCmdDrawMeshTasksEXT` launches the workgroups by a count on three axes. Measured first, on
the course's GPU: five meshlets from a launch of 3 by 2, with and without an early exit. Also measured: the rules of
the stages and of push constants, broken one at a time; the SPIR-V that needs `maintenance4`; and the limits. Then
`MeshPipeline.cpp`: what the device offers, the stages checked, a launch spread within the limits, and the SPIR-V
read.

**Time:** about two hours. Ten minutes of warm-up, thirty of reading with measurements, then four steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A pipeline with no vertex stage {background}

**What it is for.** In a classic pipeline every vertex passes three stages before the rasterizer: the vertex input,
the vertex shader, and primitive assembly ([Lesson 22](lesson:22#step-1), Step 1). A renderer that wants to skip whole
pieces of a model before one vertex is read needs those three replaced by code of its own, and `VK_EXT_mesh_shader`
gives it that.

**Where it sits.** One new word. A
{{mesh shader|mesh shader|mesh shaders|A shader that runs as workgroups, like a compute shader, each workgroup writing a small mesh of its own: its vertices' positions and the triangles between them. It replaces the vertex input, the vertex shader and primitive assembly.}}
runs as workgroups, like a compute shader. Each workgroup writes a small mesh of its own, in place of all three.

@figure pipelines

Re-explained from [Lesson 56](lesson:56#step-1), Step 1: a workgroup is a group of invocations launched together. Each
invocation reads its group's place in the launch from the built-in `gl_WorkGroupID`, and the launch's size from
`gl_NumWorkGroups`, each with an x, a y and a z. A launch of 3 by 2 groups gives `gl_WorkGroupID` (0, 0) to (2, 1),
and every group sees `gl_NumWorkGroups` (3, 2, 1).

A second new word: a
{{meshlet|meshlet|meshlets|One mesh workgroup's share of a model: a few dozen vertices and the triangles between them.}}
is one mesh workgroup's share of a model, a few dozen vertices and the triangles between them.

**One meshlet, by numbers.** A mesh workgroup that writes one [[quad]], a square of two triangles, uses a function
and two arrays the extension adds to GLSL. `SetMeshOutputsEXT(vertices, triangles)` says how many it writes.
`gl_MeshVerticesEXT` is the array of its vertices, each with a `.gl_Position`. `gl_PrimitiveTriangleIndicesEXT` is
the array of its triangles, each three places in the vertex array.

| The mesh shader writes | For the [[quad]] |
|---|---|
| `SetMeshOutputsEXT(4u, 2u)` | how many: 4 vertices, 2 triangles |
| `gl_MeshVerticesEXT[0]` to `[3]`, each `.gl_Position` | the four corners |
| `gl_PrimitiveTriangleIndicesEXT[0]` and `[1]` | (0, 1, 2) and (0, 2, 3): each triangle as three corners |

**The launch.** `vkCmdDrawMeshTasksEXT(cmd, x, y, z)` launches x by y by z mesh workgroups. It is the extension's
command, so it is found with `vkGetDeviceProcAddr`, as Lesson 84 found its two
([Lesson 84](lesson:84#step-9), Step 9). The device is made with the extension's `meshShader` feature.

**The task stage.** A third new word: a
{{task shader|task shader|task shaders|An optional stage before the mesh shader: its workgroups run first and decide how many mesh workgroups to launch.}}
is an optional stage before the mesh shader, whose workgroups launch the mesh workgroups (Lesson 90 uses one). It
needs the extension's `taskShader` feature as well.

## Step 2 · Measured: a launch of groups {background}

Five meshlets, each a [[quad]] in its own cell of a 3 by 2 grid on a 96 by 64 target, its red channel its number
plus 1. Each group makes its number from its place: `gl_WorkGroupID.x + gl_WorkGroupID.y * gl_NumWorkGroups.x`. The
*early exit*: a group whose number is 5 or more writes nothing, `SetMeshOutputsEXT(0u, 0u)`, and returns. Measured by
`renders/measure89.cpp`, which `renders/make.py` builds with cl and runs on this machine's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`, under validation layer 1.4.357 (the specification's words for each VUID in
`make.out` are in `renders/words.out`):

@terminal renders/make.out 1-17

@figure launch

A launch of 3 by 2 is six groups for five meshlets. With the early exit five meshlets were drawn, 572 pixels each;
without it, group (2, 1), number 5, drew a sixth. A launch of 5 by 1 drew the same five. On this GPU one [[axis]]
holds 65536 groups, so a million meshlets need 16 rows. Its task limits are its mesh limits, and it has both features.

## Step 3 · Measured: the stages and the push constants {background}

The rules of a mesh pipeline, broken one at a time, under a messenger that returns `VK_FALSE`, so a call the layer
reports still goes on to the driver:

@terminal renders/make.out 18-42

What layer 1.4.357 said. A pipeline is one kind or the other: a vertex stage beside the mesh shader was 02095 first,
and, let through, was made and drawn. Something must make the vertices: a task shader with no mesh shader was 02096.
Let through, it crashed lavapipe inside `vkCreateGraphicsPipelines`, in its own `vulkan_lvp.dll`. Exception
0xC0000005 is Windows' code for an access violation, a read or write of memory the program may not touch. Each case
runs in a process of its own. A push-constant range for `VERTEX`, read by the mesh shader, was 07987; the range for
`MESH` was not. The vertex input state and the primitive assembly state
(`pInputAssemblyState`), given in case 7, are ignored: not reported, and drawn right.

Under the tests' messenger, which returns `VK_TRUE`, the layer stops the call it reported: each reported pipeline was
refused with `VK_ERROR_VALIDATION_FAILED_EXT`, nothing was drawn with it, and nothing crashed (`renders/stop.out`).

@details Deeper: the other errors, and the run under the tests' messenger
08743 says that an input a stage reads must be written by the stage before it: the fragment shader reads the
meshlet's number, and neither case's vertex or task shader writes it. 06480 came with case 5's draw: a pipeline made
with a vertex stage must not be drawn by `vkCmdDrawMeshTasksEXT`. 02097: case 6's pipeline was given no vertex input
state, which a pipeline without a mesh shader needs. Case 8's push was reported twice more, 01796 and 01795, because
the push named `MESH` and the range `VERTEX`. The same cases with `set STOP=1` before `python make.py`:

@terminal renders/stop.out 18-35
@end

## Step 4 · Measured: the SPIR-V and the limits {background}

A mesh, a task and a compute shader compiled for Vulkan 1.3 and for 1.2. Then the mesh shader of each version on a
device made without `maintenance4`, a feature core in Vulkan 1.3 that still must be enabled
([Lesson 17](lesson:17#step-15), Step 15):

@terminal renders/make.out 43-54

Compiled for 1.3 by shaderc, the mesh and the task shader declared their workgroup size with `LocalSizeId`, which
needs `maintenance4`; for 1.2, with `LocalSize`, which does not. Nothing in the GLSL says which. The compute shader,
whose sizes are plain numbers, got `LocalSize` from both: only a mesh or a task shader needs the feature. On a device
made without `maintenance4`, layer 1.4.357 reported 06434, "If Execution Mode LocalSizeId is used, maintenance4 must be
enabled", while the program made its three shader modules (mesh, fragment and vertex). The line after them says so.
Nothing follows `vkCreateGraphicsPipelines:`: the layer said nothing there, and the pipeline was made. The shaders
compiled for 1.2 drew with no report.

Then the limits, a launch past the mesh limit on x:

@terminal renders/make.out 63-65

A launch of 65537 groups on x was 07326, the mesh limit on x; the draw went on, and the early exit kept the picture
right.

@details Deeper: the compiler's limit, the output memory, and the tests' messenger
A mesh shader declares the most vertices it may write, `max_vertices` in GLSL (Lesson 90 writes it), and the most
triangles. Two shaders past the limits:

@terminal renders/make.out 55-62

`max_vertices` 257 never reached the GPU: shaderc refused it. Its words say "less than", but case 14's 256 compiled,
so shaderc's own limit is 256, the same as this GPU's. Case 14's shader declares 32 locations of its own for each
vertex and at most 256 vertices (it writes 4). The specification's formula for mesh output memory is in Vulkan
1.4.357, "Mesh Shader Output", copied in `renders/mesh-output-1.4.357.txt`. It multiplies the scalars of each vertex,
4 bytes each, by the declared maximum of vertices, not by the number written. Here 256 x 32 x 4 x 4 is 131072 bytes
before `gl_Position` is counted, four times `maxMeshOutputMemorySize` (arithmetic, printed by the program). The
specification forbids it (`VUID-RuntimeSpirv-maxMeshOutputMemorySize-08756`: "must be less than or equal to
maxMeshOutputMemorySize according to the formula in Mesh Shader Output"); layer 1.4.357 did not report it, and
lavapipe drew it anyway. What another GPU does with such a shader was not measured here. Under the tests' messenger
(`renders/stop.out`), case 11's module was not made and the pipeline was refused for a stage with no module (08771),
and case 15's draw was stopped: nothing was drawn.
@end

## Step 5 · What the framework decides {background}

- **What the device offers**: the extension, its two features, and the launch limits, of mesh groups and of task
  groups.
- **The stages, checked**: a mesh or a vertex shader, never both kinds; the stages a push-constant range must cover,
  which are never `VERTEX`.
- **A launch within the limits**: one row when it fits, the fewest rows when not, and nothing when one launch cannot
  hold it.
- **The SPIR-V that needs `maintenance4`**, found before the device is made.

The output memory (Step 4's Deeper box) is not checked: the layer does not catch it either.

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/MeshShading/MeshPipeline.cpp` (new) | the support; the stages and push constants; the launch; the SPIR-V | 7 to 10 |

The file starts as frg/src/README.md shows: the module's `Pch.hpp` (it already has `<cstring>`, `<string>` and
`<vector>`), then its own header, `MeshShading/MeshPipeline.hpp`, which brings Vulkan's declarations. Its
functions go inside the module's namespace, `FRG::MeshShading`. They use nothing from another module of FRG, so the
file needs no `using namespace` line.

`MeshPipeline.hpp` is given, with `MeshLimits`, `MeshSupport`, `MeshPipelineStages` and `GroupCount`. Run
`TestEngine.bat 89` before writing anything. All 13 tests wait:

@terminal sim/step-0.txt 4-45

# Part 3 · Build it

## Step 7 · What the device offers {quick sim=7} `MeshSupport QueryMeshSupport(VkPhysicalDevice physical);`

`QueryMeshSupport` says what a GPU offers for mesh pipelines, in the shape of `QueryTransformFeedback`
([Lesson 87](lesson:87#step-9), Step 9): whether it has the extension and, only if it has, its two features and its
limits. `MeshSupport`, given, holds them; its defaults, false and 0, mean "none". It cannot fail.

Re-explained from Lesson 87: `vkEnumerateDeviceExtensionProperties`, called once for the count and once to fill a
list, gives every extension the GPU has. Features come in a structure in the `pNext` of a `VkPhysicalDeviceFeatures2`,
filled by `vkGetPhysicalDeviceFeatures2`; limits the same way, through `VkPhysicalDeviceProperties2`. Each structure
carries its own `sType`. Here they are `VkPhysicalDeviceMeshShaderFeaturesEXT` and
`VkPhysicalDeviceMeshShaderPropertiesEXT`.

With `device` an FRG device on the course's GPU:

```
MeshSupport s = QueryMeshSupport(device.PhysicalHandle());
// s.extension, s.meshShader, s.taskShader: all true
// s.limits.maxMeshWorkGroupCount 65536, 65536, 65536; maxMeshWorkGroupTotalCount 4194304
// s.limits.maxTaskWorkGroupCount 65536, 65536, 65536; maxTaskWorkGroupTotalCount 4194304
// s.limits.maxMeshOutputVertices 256, maxMeshOutputPrimitives 256
```

**The contract.** `extension` is true when `VK_EXT_mesh_shader` is in the GPU's list; only then are the two structures
asked for, and each member copied from the field of the same name. Without the extension the defaults stand.

@byhand
Q: The extension's name never found in the list. What does `s` hold?
A: All false and 0, as for a GPU without the extension. The support's test fails on its first comparison, and the GPU test is skipped, as on a GPU without mesh shaders: 11 of 12 passing ("7 support: extension never found" in `renders/mutations.out`).
Q: `maxMeshWorkGroupTotalCount` never copied. What does it read, and which tests see it?
A: 0, the rest right. The support's test fails, and so does the GPU test: its launch of 3 by 2 is 6 groups, more than a total of 0, so `SplitGroupCount` gives no launch ("7 support: total not read").
Q: The features' structure without its `sType`. What do the two features read?
A: Both false, though the GPU has both; the limits are still right. The support's test fails on the two comparisons, and the GPU test is skipped, "the GPU lacks VK_EXT_mesh_shader or its meshShader feature" (`renders/keep/7_support_features_sType_left_out.txt`). Layer 1.4.357 reported nothing there, nor in the same query in plain Vulkan (`renders/stype.out`).

**Also required.** No validation error, as the test listens to the layer. Checked only by reading, as this GPU passes
every test without them (`renders/mutations.out`): the structures asked for only with the extension, `taskShader`
from its own field, the mesh counts from the mesh fields.

**Write** `QueryMeshSupport`, in the new `MeshPipeline.cpp`.

@details Need a reminder? std::strcmp
`std::strcmp(a, b)` (`<cstring>`) compares two C strings letter by letter and returns 0 when they are equal.
`VkExtensionProperties::extensionName` is such a string, in a `char` array.
@end

@mine

@seen One of the 13: the support's test.

## Step 8 · The stages {quick sim=8} `std::vector<std::string> ValidateMeshStages(const MeshPipelineStages& stages);   VkShaderStageFlags PushConstantStages(const MeshPipelineStages& stages) noexcept;`

Two functions over a `MeshPipelineStages`, the header's four flags `task`, `mesh`, `fragment` and `vertex`.
`ValidateMeshStages` returns every way those stages would be rejected, one fixed sentence a problem, by Step 3's rules;
`PushConstantStages`, the stage flags a shared push-constant range must cover. A task shader makes no vertices, and a
fragment shader is optional (a pass that writes only depth needs none).

```
MeshPipelineStages s;                                    // task, mesh, fragment, vertex: all false
s.mesh = true;
s.fragment = true;                                       // a mesh and a fragment shader
std::vector<std::string> p = ValidateMeshStages(s);     // p: empty
VkShaderStageFlags f = PushConstantStages(s);           // f: MESH | FRAGMENT
s.vertex = true;
p = ValidateMeshStages(s);                              // p: one problem, the 02095 sentence
f = PushConstantStages(s);                              // f: still MESH | FRAGMENT
```

**The contract.** `ValidateMeshStages` adds, in this order and word for word, `a vertex shader beside a task or mesh
shader (VUID-VkGraphicsPipelineCreateInfo-pStages-02095)` when there is a vertex shader and a task or mesh shader, and
`no mesh shader and no vertex shader (VUID-VkGraphicsPipelineCreateInfo-stage-02096)` when there is neither.
`PushConstantStages` is `VK_SHADER_STAGE_TASK_BIT_EXT`, `VK_SHADER_STAGE_MESH_BIT_EXT` and
`VK_SHADER_STAGE_FRAGMENT_BIT` for those present, never `VK_SHADER_STAGE_VERTEX_BIT`.

More cases, each a test's:

| The stages | Problems | `PushConstantStages` |
|---|---|---|
| mesh alone | none | `MESH` |
| task, mesh, fragment | none | `TASK`, `MESH`, `FRAGMENT` |
| vertex, fragment: a classic pipeline | none | `FRAGMENT` |
| task, fragment | the 02096 sentence | `TASK`, `FRAGMENT` |
| fragment alone | the 02096 sentence | `FRAGMENT` |
| task, mesh, fragment, vertex | the 02095 sentence | `TASK`, `MESH`, `FRAGMENT`: no `VERTEX` |

@byhand
Q: A task shader counted as making vertices, as a mesh shader does. What do task and fragment give?
A: No problem, where the 02096 sentence belongs. Step 3: that pipeline was 02096, and, let through, crashed lavapipe. The 02096 test fails ("8 stages: task counts as mesh").
Q: 02095 asked only beside a mesh shader, `vertex && mesh`. What do task, fragment and vertex give?
A: No problem at all: the vertex shader makes the vertices, so 02096 does not apply either. The test looks for `pStages-02095` there ("8 stages: vertex beside mesh only").
Q: A fragment shader required as well. Which test fails?
A: "A mesh shader is enough; task and fragment shaders are optional": a mesh shader alone gets a problem ("8 stages: fragment required").

**Also required.** `noexcept` on `PushConstantStages`'s definition, as in the header: MSVC 19.51 refuses a definition
without it, "error C2382: 'Flags': redefinition; different exception specifications" (a small function of the same
shape).

**Write** `ValidateMeshStages` and `PushConstantStages`.

@mine

@seen Four more of the 13: the optional stages, 02095, 02096 and the push constants.

## Step 9 · The launch {think sim=9} `GroupCount SplitGroupCount(uint32_t groups, const MeshLimits& limits, bool taskShader = false) noexcept;`

`SplitGroupCount` turns a number of workgroups into the three counts `vkCmdDrawMeshTasksEXT` takes, within the
limits, or `{0, 0, 0}` when one launch cannot hold them (the caller then splits the work into several draws). With a
task shader the draw launches task groups, so the task limits hold (VUIDs 07322 to 07325). Without one, the mesh
limits hold (07326 to 07329). Either set is a count for each [[axis]], as for a compute dispatch
([Lesson 55](lesson:55#step-10), Step 10), and, for a mesh draw, a total of all groups. `MeshLimits` starts
at 0, so an x limit of 0 means "never read".

**One launch, by numbers.** 5 groups, an x limit of 3. The rows: 5 over 3, rounded up, 2. The columns: 5 over those 2
rows, rounded up, 3. So 3 by 2, and the spare group exits (Step 2's early exit). Columns over rows, not the x limit,
keep the spare groups fewer than the rows.

```
MeshLimits l;                                    // every count and total 0: never read
GroupCount g = SplitGroupCount(5u, l);           // g: {0, 0, 0}: an x limit of 0
l.maxMeshWorkGroupCount[0] = 3u;                 // x: at most 3 groups a row
l.maxMeshWorkGroupCount[1] = 65535u;             // y: at most 65535 rows
l.maxMeshWorkGroupTotalCount = 4194304u;         // at most 4194304 groups in all
g = SplitGroupCount(5u, l);                      // g: {3, 2, 1}: 2 rows of 3, one group spare
g = SplitGroupCount(3u, l);                      // g: {3, 1, 1}: exactly the x limit, one row
g = SplitGroupCount(0u, l);                      // g: {0, 0, 0}: nothing to launch
```

**The contract.** No groups, or an x limit of 0: `{0, 0, 0}`. No more groups than the x limit: `{groups, 1, 1}`.
Otherwise rows = groups over the x limit and columns = groups over rows, each rounded up and worked out in 64 bits.
More rows than the y limit, or columns times rows above the total, is `{0, 0, 0}`; else `{columns, rows, 1}`.

More cases, each a test's (y 65535 and total 4194304 where not named):

| The call | Result | Why |
|---|---|---|
| 1000001 groups, x 65535 | `{62501, 16, 1}` | 16 rows; 62501 a row cover them, 15 spare |
| 10 groups, `taskShader` true, task x 4, mesh x 65535 | `{4, 3, 1}` | the task limits; with `taskShader` false, `{10, 1, 1}` |
| 10 groups, x 3, y 3 | `{0, 0, 0}` | 4 rows, past the y limit |
| 9 groups, x 3, y 3 | `{3, 3, 1}` | 3 rows: exactly at the y limit is a launch |
| 10 groups, x 3, total 11 | `{0, 0, 0}` | 3 by 4 is 12, past the total |
| 12 groups, x 3, total 12 | `{3, 4, 1}` | exactly the total |
| 4294967295 groups, the course's GPU's limits (Step 2) | `{0, 0, 0}` | 65536 by 65536, far past the total |

@byhand
Q: The columns set to the x limit. What is 1000001 groups at an x limit of 65535?
A: `{65535, 16, 1}`: 48559 spare groups where 15 would do. The test expects 62501 ("9 split: columns the limit").
Q: The rows not rounded up, 5 over 3 giving 1. What is 5 groups at an x limit of 3?
A: `{5, 1, 1}`: a row of 5 on an [[axis]] that holds 3. Four tests fail, the GPU test with them ("9 split: rows not rounded").
Q: The rows worked out in 32 bits. What happens to 4294967295 groups at the x limit of the course's GPU, 65536?
A: 4294967295 + 65535 wraps to 65534, which over 65536 is 0 rows, and the columns then divide by 0. TestEngine shows the last test as `CRASHED`, with doctest's words for it, "Divide by zero error", and says "This one is an integer division by zero" (`renders/keep/9_split_rows_in_32_bits.txt`).
Q: The guard for an x limit of 0 left out. What does 10 groups with a default `MeshLimits` do?
A: (10 + 0 − 1) over 0: a division by 0, and the same crash in the same test ("9 split: no-limits guard").
Q: Rows exactly at the y limit refused, as if past it. What is 9 groups at x 3, y 3?
A: `{0, 0, 0}`, where 3 rows fit exactly. The boundaries test fails ("9 split: y limit or equal").

**Also required.** `noexcept`, as Step 8. The last of this lesson's tests runs the two cases that divide by 0 without
their guards, so a crash there is this function.

**Write** `SplitGroupCount`.

@details Need a reminder? Widening before adding
`uint32_t a = 4294967295u;` then `a + 1u` is made in 32 bits and wraps to 0. `uint64_t(a) + 1u` converts first, so the
sum is made in 64 bits: 4294967296.
@end

@nudge
Before anything divides by the x limit, what must be true of it?

@nudge
How many rows of at most the x limit hold the groups? With that many rows, how few groups a row cover them?

@nudge
Which sum can pass 2^32 before it is divided?

@mine

@seen Four more: one row, rows, the task limits, the boundaries; and the last test, no limits and 2^32.

## Step 10 · The SPIR-V {think sim=10} `bool NeedsMaintenance4(const std::vector<uint32_t>& spirv) noexcept;`

`NeedsMaintenance4` says whether a shader's SPIR-V declares its workgroup size with `LocalSizeId`, which needs the
`maintenance4` feature (Step 4). The GPU test asks it before making its device. On a broken stream it stops, rather
than loop or read past the list.

Re-explained from [Lesson 17](lesson:17#step-2), Steps 2 and 3: SPIR-V is a list of 32-bit words, a header of five,
then instructions. An instruction's first word holds its length in words, that word included, in the high 16 bits, and
its opcode in the low 16. So a reader steps from one instruction to the next by the length.

The tests' mesh shader, compiled for Vulkan 1.3 (`frg/tests/Test89Spirv.hpp`), words 33 to 38:

| Word | Value | Read as |
|---|---|---|
| 33 | `0x0006014B` | length 6, opcode 331: `OpExecutionModeId` |
| 34 | 4 | the entry point it is for, id 4 |
| 35 | 38 | the mode: 38, `LocalSizeId` |
| 36 to 38 | 7, 7, 7 | the ids of the constants that give the size on x, y and z |

```
std::vector<uint32_t> spirv = {0x07230203u, 0x00010600u, 0u, 20u, 0u,   // the header: five words
                               0x0006014Bu, 1u, 38u, 1u, 1u, 1u};       // 6 words, opcode 331; mode 38
bool needs = NeedsMaintenance4(spirv);                                   // needs: true
spirv[7] = 17u;                                                          // the mode: 17
needs = NeedsMaintenance4(spirv);                                        // needs: false
```

**The contract.** The walk starts at word 5 and runs while it is inside the list. True at an instruction of opcode
331, at least 3 words long, whose third word is 38; an opcode 331 with another mode does not end the walk. False at a
length of 0, at a length that runs past the end, or at the end.

More cases, each a test's (each stream is the five-word header, then the instruction):

| The instruction | Result | Why |
|---|---|---|
| `OpExecutionMode` (opcode 16), 6 words, mode 17, `LocalSize` | false | another instruction |
| opcode 331, 3 words, mode 37 | false | another mode |
| opcode 331, length 0, then 1 and 38 | false | a length of 0 never [[moves]] on: stop |
| opcode 331, length 9, then 1 and 38: 3 words there | false | it runs past the end: stop |
| no instruction: a stream of 2 words | false | shorter than its header: the walk never starts |
| opcode 331, length 2, then 1 and 38 | false | 2 words: the 38 is the next instruction's first word |

@byhand
Q: The walk started at word 0. What does the tests' mesh shader give?
A: False, where it needs `maintenance4`. Word 0 is the magic number `0x07230203`: length `0x0723`, 1827, which runs past the end of a stream of fewer words, so the walk stops at once ("10 m4: walk from word 0").
Q: The mode read from an instruction of any length. What does opcode 331 of length 2, then 1 and 38, give?
A: True: the 38 is the next instruction's word ("10 m4: no length guard").
Q: The length 9 not checked against the end. What does that stream give?
A: True: the third word, 38, is still inside the list, and the walk never reaches the step past the end ("10 m4: overrun not checked").
Q: A length of 0 not stopped. What does the malformed-stream test see?
A: A walk that never [[moves]] on. The test runs its calls on a thread of their own and fails after 10 seconds instead of hanging every test after it ("10 m4: zero not stopped").

**Also required.** `noexcept`, as Step 8.

**Write** `NeedsMaintenance4`.

@nudge
Which two numbers does an instruction's first word hold, and which one [[moves]] the walk on?

@nudge
A length is only a number in the stream. What could a wrong one make your walk do?

@nudge
An instruction of two words: whose word is the third?

@mine

@seen Three more: `LocalSizeId`, the malformed stream, and the GPU test, which draws the five meshlets.

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
REM this lesson
TestEngine.bat 89
REM this lesson and every one before it
TestEngine.bat 89 upto
```

@tests
The support is what Vulkan reports for it | support
A mesh shader is enough; task and fragment shaders are optional | optional stages
A vertex shader beside a task or mesh shader is reported | 02095
No mesh shader and no vertex shader is reported, a task shader alone included | 02096
Push constants cover the stages that are present, and never VERTEX | push constants
A count that fits in x is one row | one row
A count past the x limit spreads over rows, less than a row more than asked | rows
With a task shader the task limits are used | task limits
Zero groups, or more than one launch can hold, give nothing; exactly at a limit is one launch | nothing, and the boundaries
LocalSizeId is detected, LocalSize is not | LocalSizeId
A malformed stream stops rather than looping or overrunning | malformed
On the GPU: a mesh pipeline draws five meshlets from a 3 x 2 launch | on the GPU
Limits never read, or a count near 2^32, give nothing rather than a division by 0 | no limits, 2^32

**Done when** all 13 pass, and `TestEngine.bat 89 upto` passes too. Two need a GPU, the support and the drawing, and the
drawing one a GPU with mesh shaders; elsewhere they are skipped, and say so.

@details Deeper: what these tests catch
Of 34 small changes to the [[reference]] FRG's code for this lesson, 31 were seen by these tests
(`renders/mutations.py`, `renders/mutations.out`). Of those, 29 fail a test. Two crash the last test with a division
by 0: the guard on an x limit of 0 left out, and the rows worked out in 32 bits (Step 9). The two missed cannot be
seen on the course's GPU, whose mesh and task limits and features are the same (Step 2). They are `taskShader` read
from `meshShader`, and the mesh group counts read from the task ones. And one passes every test by design: the two structures asked for
on a GPU without the extension, which only such a GPU could show. The outputs in `renders/keep/` come from that
run, which builds the reference FRG as `Reference.cpp`: the tag at the end of each log line names that file.
@end

@box At work
Renderers that draw with mesh shaders cut each model into meshlets ahead of time, a few dozen vertices and triangles
each, and keep them in buffers the mesh shader reads by its workgroup's number. A task shader usually culls them
first, a group of meshlets a workgroup, and launches mesh workgroups only for those that survive.
@end

# Where this shows up next

- [Lesson 90](lesson:90) is mesh and task shaders.
