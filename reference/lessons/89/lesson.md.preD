lesson: 89
title: The meshlet pipeline builder
emoji: 🧱
kind: Engine
time: about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then four steps, each tested.

# Warm-up

One fixit from Lesson 88, about ten minutes. A colleague's particles are written by C++ and moved by a shader, and not
one reads back what C++ wrote. Before you open a hint, say where the shader puts a `vec3` that follows a `vec3`.

@fixit 88a

# Before you start

@outcome
A pipeline with no vertex stage: `VK_EXT_mesh_shader`. Each mesh workgroup writes its own vertices and triangles, a
meshlet at a time, and `vkCmdDrawMeshTasksEXT` launches the workgroups by a count on three axes. Measured first, on the
course's GPU: five meshlets from a launch of 3 by 2, with and without an early exit; the rules of the stages and of
push constants, broken one at a time; the SPIR-V that needs `maintenance4`; and the limits. Then `MeshPipeline.cpp`:
what the device offers, the stages checked, a launch spread within the limits, and the SPIR-V read.

**Time:** about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then four steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A pipeline with no vertex stage {background}

A classic pipeline reads vertices through its vertex input, assembles them into triangles, and runs a vertex shader
on each vertex. A mesh pipeline replaces all three with one stage. A mesh shader runs as workgroups, like a compute shader,
and each workgroup writes a small mesh of its own: `SetMeshOutputsEXT` says how many vertices and triangles,
`gl_MeshVerticesEXT` takes their positions, `gl_PrimitiveTriangleIndicesEXT` their indices. A meshlet, a few dozen
triangles of a model, is one workgroup's work. An optional task stage runs first and launches the mesh workgroups
itself.

@figure pipelines

`vkCmdDrawMeshTasksEXT(cmd, x, y, z)` launches x by y by z workgroups. It is an extension command, so it is loaded
with `vkGetDeviceProcAddr`, as Lesson 84's commands were; the stages need the extension's `meshShader` feature, and
`taskShader` for a task stage.

## Step 2 · Measured: a launch of groups {background}

Five meshlets, each a [[quad]] inset in its own cell of a 3 by 2 grid of a 96 by 64 target, its red channel its number
plus 1. Each group makes its number from its place in the launch: `gl_WorkGroupID.x + gl_WorkGroupID.y * gl_NumWorkGroups.x`
(`renders/measure89.cpp`, run by `renders/make.sh`; measured with validation layer 1.4.357 on lavapipe, which is
llvmpipe, a software GPU that reports Vulkan 1.4.318. Its output is in `renders/make.out`, and the specification's
words for each VUID it met are in `renders/words.out`):

@terminal renders/make.out 1-17

@figure launch

A launch of 3 by 2 is six groups for five meshlets. With the early exit, a group whose number is past the last
meshlet writes nothing, and five meshlets were drawn; without it, group (2, 1) drew a sixth. A launch of 5 by 1 drew
the same five. A launch is spread over two axes when one axis cannot hold it: on the course's GPU an axis holds 65536
groups, so a million meshlets need more than one row. Its task limits are the same as its mesh limits, and it has both
features.

## Step 3 · Measured: the stages and the push constants {background}

The rules of a mesh pipeline, broken one at a time:

@terminal renders/make.out 19-42

The layer's words are layer 1.4.357's. A vertex stage beside the mesh shader brought three errors, 02095 first: a
pipeline is one kind or the other. The second, 08743, says that an input a stage reads must be written by the stage
before it: the fragment shader reads the meshlet's number, and this case's vertex shader writes no such output. The
third, 06480, came with the draw: a pipeline made with a vertex stage must not be drawn by `vkCmdDrawMeshTasksEXT`.
So that pipeline was made, and drawn. A task shader with no mesh shader was reported as 02096, beside 02097 (the
pipeline was given no vertex input state) and 08743 again (a task shader writes no such output either), and then the
course's GPU crashed: signal 11 inside
`vkCreateGraphicsPipelines`, the fault in lavapipe's own library, `libvulkan_lvp.so`. Vertex input and input assembly
state given with a mesh shader were not reported, and the draw was right: Vulkan ignores them in a mesh pipeline. And a
push-constant range for `VERTEX`, read by the mesh shader, was reported at the pipeline (07987) and at the push; the
range for `MESH` was not. A classic pipeline turned into a mesh pipeline keeps its `VERTEX` range unless something
says otherwise.

The program's callback returns `VK_FALSE`, so a call the layer reports still goes on to the driver: that is why case 5
drew, and why case 6 reached lavapipe and crashed it. The tests' callback returns `VK_TRUE`, and then the layer stops
the call it reported. The same cases, run that way (`STOP=1`, in `renders/stop.out`):

@terminal renders/stop.out 19-35

Each reported pipeline was refused with `VK_ERROR_VALIDATION_FAILED_EXT` and never made, so nothing was drawn with it,
and lavapipe never saw case 6: nothing crashed.

## Step 4 · Measured: the SPIR-V and the limits {background}

A mesh, a task and a compute shader compiled for Vulkan 1.3 and for 1.2; the mesh shader of each version on a device
made without the `maintenance4` feature; then the limits:

@terminal renders/make.out 43-65

Compiled for 1.3 (by shaderc, which is glslang inside), the mesh and the task shader declared their workgroup size with
`LocalSizeId`, which needs `maintenance4`; for 1.2, with `LocalSize`, which does not. The compute shader had `LocalSize`
from both. Nothing in the GLSL says which: the same source needs a feature or not by the version it is compiled for.
Layer 1.4.357 reported 06434, "If Execution Mode LocalSizeId is used, maintenance4 must be enabled", while the shader
modules were made, and nothing more at `vkCreateGraphicsPipelines`: it is the case's only error. With the tests'
callback the module was not made at all, and the pipeline was then refused for a stage with no module (08771;
`renders/stop.out`, case 11).

`max_vertices` 257 never reached the GPU: the compiler refused it. Its words say "less than", but case 14's 256
compiled, so the compiler's own limit, which knows no GPU, is 256, the same as the course's GPU's. Case 14's shader declares
32 locations of its own for each vertex and a maximum of 256 vertices (it writes only 4). The specification's formula
for mesh output memory counts the declared maximum: 131072 bytes before `gl_Position` is even counted, four times
`maxMeshOutputMemorySize`. The specification forbids it
(`VUID-RuntimeSpirv-maxMeshOutputMemorySize-08756`); layer 1.4.357 did not report it, and the course's GPU drew it
anyway. What another GPU does with such a shader was not measured. And a launch of 65537 groups on x was reported as
07326, the mesh limit on x for a pipeline without a task shader; the draw went on, and the early exit kept the picture
right. With the tests' callback the draw was stopped, and nothing was drawn (`renders/stop.out`, case 15).

## Step 5 · What the framework decides {background}

- **What the device offers**: the extension, its two features, and the launch limits, of mesh groups and of task
  groups.
- **The stages, checked**: a mesh or vertex shader, never both kinds; the stages a push-constant range must cover,
  which are never `VERTEX`.
- **A launch within the limits**: one row when it fits, the fewest rows when not, and nothing when one launch cannot
  hold it.
- **The SPIR-V that needs `maintenance4`**, found before the pipeline is made.

The output memory is not checked by the framework: it would need every output the SPIR-V declares, counted by Step 4's
formula, and Step 4 showed that the layer does not catch it either.

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/MeshShading/MeshPipeline.cpp` (new) | the support; the stages and push constants; the launch; the SPIR-V | 7 to 10 |

The file starts as frg/src/README.md shows: the module's `Pch.hpp` (it already has `<cstring>`, for comparing the
extensions' names, and `<string>` and `<vector>`, for the problems' sentences and the lists), then its own header,
`MeshShading/MeshPipeline.hpp`, which brings Vulkan's declarations with it. Its functions go inside the module's
namespace, `FRG::MeshShading`. They use nothing from another module of FRG, only Vulkan and the standard library, so
the file needs no `using namespace` line.

`MeshPipeline.hpp` is given, with `MeshLimits`, `MeshSupport`, `MeshPipelineStages` and `GroupCount`. Run
`TestEngine.bat 89` (Linux: `./TestEngine.sh 89`) before writing anything. All 13 tests wait:

@terminal sim/step-0.txt 3-32

# Part 3 · Build it

## Step 7 · What the device offers {quick} `MeshSupport QueryMeshSupport(VkPhysicalDevice physical);`

@job
`QueryMeshSupport`, in the new `frg/src/MeshShading/MeshPipeline.cpp`, says what a GPU offers for mesh pipelines:
whether it has `VK_EXT_mesh_shader`, and, if it has, its two features, `meshShader` and `taskShader`, and its limits:
the launch limits of mesh groups and of task groups (a count on each of three axes, and a total), and the most
vertices and primitives one mesh workgroup may write. It returns them as a `MeshSupport`, the header's structure. It
cannot fail.

@idea
1. **The extension, asked for by name.** `vkEnumerateDeviceExtensionProperties` gives the list of every extension the
   GPU has, as in [Lesson 84](lesson:84#step-7), Step 7: called once with no list, it says how many; called again
   with a list that long, it fills it. Whether
   `VK_EXT_mesh_shader` is in that list is the first answer, and everything else hangs on it.
2. **Its two structures, only with it.** The features live in `VkPhysicalDeviceMeshShaderFeaturesEXT` and the limits
   in `VkPhysicalDeviceMeshShaderPropertiesEXT`, structures that only a GPU with the extension knows. So they are asked
   for only when the extension is there, each chained into the `pNext` of the structure that `vkGetPhysicalDeviceFeatures2`
   or `vkGetPhysicalDeviceProperties2` fills. This is the shape of `QueryTransformFeedback` in
   [Lesson 87](lesson:87#step-9), Step 9, which also has two structures. Each structure carries its own `sType`: that
   is how Vulkan tells one structure in a chain from another. Without the extension, return at once: `MeshSupport`'s
   defaults, false and 0, already say "none", and Step 9 reads a 0 limit as "launch nothing".
3. **Each feature from its own member.** The structure's `meshShader` becomes the support's `meshShader`, and its
   `taskShader` the support's `taskShader`. The course's GPU has both (Step 2, case 1), so a test there cannot see one
   read from the other.
4. **Two sets of launch limits.** A launch is held to the task limits when the pipeline has a task shader and to the
   mesh limits when not (Step 9), so both sets are kept: for each, the count on each of the three axes and the total.
   With them, the most vertices and primitives one mesh workgroup may write. The course's GPU has the same values in
   both sets (Step 2: 65536 on each axis, 4194304 in all), so here too a test cannot see one read from the other.

@plan
1. In `MeshPipeline.cpp`, `QueryMeshSupport`: start from a default `MeshSupport`, everything false and 0.
2. Call `vkEnumerateDeviceExtensionProperties` for the GPU with no list, to learn the count; make a list of that many
   `VkExtensionProperties`, and call it again to fill the list.
3. If any name in the list is `VK_EXT_MESH_SHADER_EXTENSION_NAME` (compare with `std::strcmp`), set the support's
   extension flag. If none is, return the support as it is.
4. Make a `VkPhysicalDeviceMeshShaderFeaturesEXT` and a `VkPhysicalDeviceFeatures2`, each with its own `sType`, the
   first in the second's `pNext`, and call `vkGetPhysicalDeviceFeatures2` with the GPU and the second. Set the
   support's two feature flags, each from the member of the same name (true when it is `VK_TRUE`).
5. The same for the limits: a `VkPhysicalDeviceMeshShaderPropertiesEXT` in the `pNext` of a
   `VkPhysicalDeviceProperties2`, filled by `vkGetPhysicalDeviceProperties2`. Copy into the support's limits the three
   mesh counts and the mesh total, the three task counts and the task total, and the most output vertices and
   primitives, each from the member of the same name.
6. Return the support.

@rules
`extension` is true exactly when `VK_EXT_mesh_shader` is in the GPU's list of extensions | the header: "`extension` is whether VK_EXT_mesh_shader is among the device's extensions". The test lists the GPU's extensions itself and compares. Never finding it is caught (`renders/mutations.out`).
the two structures go into the queries only when the GPU has the extension; without it, both features are false and every limit 0 | the header: "Without it, nothing more is asked of the device, and the rest stays false and 0." The test expects both features false and `maxMeshWorkGroupCount[0]` 0 on a GPU without it; Step 9 reads that 0 as "launch nothing". The course's GPU has the extension, so asking without it passes every test there (`renders/mutations.out`): checked only by reading it.
`meshShader` and `taskShader` from `VkPhysicalDeviceMeshShaderFeaturesEXT`, each from its own member | the header: "the two features of its VkPhysicalDeviceMeshShaderFeaturesEXT". The test compares each. The course's GPU has both, so `taskShader` read from `meshShader` passes every test there (`renders/mutations.out`): checked only by reading it.
`maxMeshWorkGroupCount[0..2]`, `maxMeshWorkGroupTotalCount`, `maxTaskWorkGroupCount[0..2]` and `maxTaskWorkGroupTotalCount` from the same-named members of `VkPhysicalDeviceMeshShaderPropertiesEXT` | the header: "`limits` come from its VkPhysicalDeviceMeshShaderPropertiesEXT". The test compares all eight; a total not read is caught (`renders/mutations.out`). On the course's GPU the two sets are the same (65536 on each axis, 4194304 in all), so the mesh counts read from the task ones pass every test there: checked only by reading it.
`maxMeshOutputVertices` and `maxMeshOutputPrimitives` from their members | the most one workgroup may write (256 and 256 on the course's GPU, Step 2). The test compares both; the vertices not read is caught (`renders/mutations.out`).
each structure has its own `sType`, and the queries raise no validation error | Vulkan: VUID-VkPhysicalDeviceMeshShaderFeaturesEXT-sType-sType and VUID-VkPhysicalDeviceMeshShaderPropertiesEXT-sType-sType. The test listens to the layer while it runs and fails on any error. The features structure without its `sType` is caught (`renders/mutations.out`), but not by the layer: that run's whole output (`renders/keep-stype.out`) has the test's two comparisons failed, `meshShader` and `taskShader` false where the GPU has them, and no validation error. The same query in plain Vulkan under layer 1.4.357, its callback returning `VK_TRUE` as the tests' does (`renders/stype.cpp`, `renders/stype.out`): no error, and the structure, its `sType` left 0, came back with both features false. No mutation here makes the layer speak, so "no validation error" is checked only by reading it.

@checks It needs a GPU; without one it is skipped, and says so.

@hint
Lesson 87's `QueryTransformFeedback` is the same shape. The structures are `VkPhysicalDeviceMeshShaderFeaturesEXT` and
`VkPhysicalDeviceMeshShaderPropertiesEXT`, each with its `sType`. The counts are arrays of three: a loop of three, or
three lines, copies each set.

@pseudo
support = MeshSupport{}                  (false and 0 everywhere)
if VK_EXT_MESH_SHADER_EXTENSION_NAME is among
   vkEnumerateDeviceExtensionProperties(physical):
    support.extension = true
if not support.extension: return support

features = { sType ..._MESH_SHADER_FEATURES_EXT }
vkGetPhysicalDeviceFeatures2(physical, { sType, pNext = &features })
support.meshShader = features.meshShader is VK_TRUE
support.taskShader = features.taskShader is VK_TRUE

properties = { sType ..._MESH_SHADER_PROPERTIES_EXT }
vkGetPhysicalDeviceProperties2(physical, { sType, pNext = &properties })
for k in 0, 1, 2:
    limits.maxMeshWorkGroupCount[k] = properties.maxMeshWorkGroupCount[k]
    limits.maxTaskWorkGroupCount[k] = properties.maxTaskWorkGroupCount[k]
limits: the two totals, maxMeshOutputVertices, maxMeshOutputPrimitives,
        each from its own member
return support

@mine

@seen

## Step 8 · The stages {quick} `std::vector<std::string> ValidateMeshStages(const MeshPipelineStages& stages);   VkShaderStageFlags PushConstantStages(const MeshPipelineStages& stages) noexcept;`

@job
Two functions over a `MeshPipelineStages`, the header's four flags saying which stages a pipeline is being given
(task, mesh, fragment, vertex). `ValidateMeshStages` returns every way those stages would be rejected, one exact
sentence a problem, empty when they are fine. `PushConstantStages` returns the stage flags a push-constant range
shared by the pipeline's stages must cover.

@idea
1. **One kind or the other.** Step 1's figure: a pipeline is the classic kind, with a vertex shader, or the mesh kind,
   with a mesh shader and an optional task shader before it. Step 3 gave a vertex stage beside the mesh shader, and
   the layer reported 02095 and two errors after it. So the first question: is a vertex shader mixed in with a task
   or a mesh shader?
2. **Something must make the vertices.** A mesh shader or a vertex shader makes them; a task shader only launches mesh
   workgroups, and makes none itself. Step 3 gave a task shader and a fragment shader alone: the layer reported 02096,
   and then, with the call let through, the course's GPU crashed. So the second question: is there a mesh shader or a
   vertex shader at all?
3. **Everything else is free.** A fragment shader is optional in Vulkan (a depth-only pass needs none), with a mesh
   shader as with a vertex shader. Vertex input and input assembly state are ignored with a mesh shader (Step 3: the
   draw was right and the layer silent), and `MeshPipelineStages` has no flag for them: there is nothing to check.
4. **One fixed sentence a problem.** Each problem is a sentence that ends with its VUID in brackets, so that a reader
   can look the rule up; there is no other text to make, and the tests compare each sentence whole.
5. **Push constants for the stages that exist.** A push-constant range is read by the stages the pipeline has, and in
   a mesh pipeline `VERTEX` is not one of them. Step 3: a range for `VERTEX`, read by the mesh shader, was reported at
   the pipeline (07987) and, with the call let through, twice at the push; the range for `MESH` was not. The header keeps a `vertex` flag only so
   that 02095 can be reported, so even a vertex flag adds no `VERTEX` bit. Testing a few flags cannot fail, which is
   why the header declares `PushConstantStages` `noexcept`; the definition says it too (GCC refuses a definition whose
   exception specification differs from its declaration's; MSVC was not tried).

@figure pipelines

@plan
1. In `MeshPipeline.cpp`, `ValidateMeshStages`: start an empty list of problems.
2. If the stages have a vertex shader and also a task or a mesh shader, add the 02095 sentence from the rules, exactly.
3. If they have neither a mesh shader nor a vertex shader, add the 02096 sentence, exactly.
4. Return the list.
5. `PushConstantStages`, declared `noexcept` as the header declares it: start from no flags; add
   `VK_SHADER_STAGE_TASK_BIT_EXT` if there is a task shader, `VK_SHADER_STAGE_MESH_BIT_EXT` if there is a mesh shader,
   and `VK_SHADER_STAGE_FRAGMENT_BIT` if there is a fragment shader; return the flags. Never add
   `VK_SHADER_STAGE_VERTEX_BIT`.

@rules
a vertex stage beside a task or mesh shader is exactly the problem `a vertex shader beside a task or mesh shader (VUID-VkGraphicsPipelineCreateInfo-pStages-02095)` | the header's "What to check", word for word. Step 3: 02095, and two errors after it. The test compares the sentence with a vertex shader beside mesh and fragment, and looks for `pStages-02095` beside a task shader with no mesh. Never reporting it, and reporting it beside a mesh shader only, are each caught (`renders/mutations.out`).
neither a mesh shader nor a vertex shader is exactly the problem `no mesh shader and no vertex shader (VUID-VkGraphicsPipelineCreateInfo-stage-02096)`; a task shader does not count | the header: "a task shader alone is not enough". Step 3: a task shader and a fragment shader alone were 02096, and, with the call let through, the course's GPU crashed inside `vkCreateGraphicsPipelines`. The test compares the sentence for task and fragment, and looks for `stage-02096` with a fragment shader alone. Never reporting it, and counting a task shader as a mesh shader, are each caught (`renders/mutations.out`).
a mesh shader alone, mesh and fragment, and task, mesh and fragment give no problem; so does a classic vertex and fragment pipeline | the header: "A task shader is optional, and so is a fragment shader". FRG's `GraphicsPipelineBuilder` ([Lesson 21](lesson:21#step-5), Step 5) still asks for one, as every pipeline of this course writes colour. The tests expect each of these four empty. Asking for a fragment shader here is caught (`renders/mutations.out`).
`PushConstantStages` is `VK_SHADER_STAGE_TASK_BIT_EXT`, `VK_SHADER_STAGE_MESH_BIT_EXT` and `VK_SHADER_STAGE_FRAGMENT_BIT`, each when that stage is present, and never `VK_SHADER_STAGE_VERTEX_BIT`, even when a vertex stage is given | the header: "`TASK`, `MESH` and `FRAGMENT`, for whichever of them are present; never `VERTEX`." Step 3: a range for `VERTEX` read by the mesh shader was 07987. The test expects all three for task, mesh and fragment, only `MESH` for a mesh shader alone, exactly `MESH` and `FRAGMENT` for mesh, fragment and vertex, and no `VERTEX` bit with all four. The task bit left out, the fragment bit left out, and the vertex bit added are each caught (`renders/mutations.out`).

@checks

@hint
`ValidateMeshStages` is two `if`s, each appending one fixed sentence; there is no other text to make. Copy the sentences
from the rules exactly: the tests compare them whole. `PushConstantStages` starts at 0 and ORs in a bit for each flag
that is set.

@pseudo
ValidateMeshStages(stages):
    problems = empty list
    if stages.vertex and (stages.task or stages.mesh):
        add "a vertex shader beside a task or mesh shader
             (VUID-VkGraphicsPipelineCreateInfo-pStages-02095)"
    if not stages.mesh and not stages.vertex:
        add "no mesh shader and no vertex shader
             (VUID-VkGraphicsPipelineCreateInfo-stage-02096)"
    return problems
    (each "add" is one line of text, one space before the "(")

PushConstantStages(stages):
    flags = 0
    if stages.task:     flags |= VK_SHADER_STAGE_TASK_BIT_EXT
    if stages.mesh:     flags |= VK_SHADER_STAGE_MESH_BIT_EXT
    if stages.fragment: flags |= VK_SHADER_STAGE_FRAGMENT_BIT
    return flags                    (never VERTEX)

@mine

@seen

## Step 9 · The launch {think} `GroupCount SplitGroupCount(uint32_t groups, const MeshLimits& limits, bool taskShader = false) noexcept;`

@job
`SplitGroupCount` turns a number of workgroups, `groups`, into the three counts that `vkCmdDrawMeshTasksEXT` takes,
within the device's limits: the task limits when the pipeline has a task shader (`taskShader`), the mesh limits when
not. When they fit on x it is one row; when not, the fewest rows, each as short as it can be. When one launch cannot
hold them at all, or the limits were never read, the answer is `{0, 0, 0}`: no launch, and the caller splits the work
into several draws.

@idea
1. **Nothing to launch, and which limits.** No groups is no launch. With a task shader the draw launches task groups,
   so the task limits hold (VUIDs 07322 to 07325); without one, the mesh limits (07326 to 07329). An x limit of 0 means
   the limits were never read (`MeshLimits` starts at 0: a device without mesh shaders), and dividing the groups by it
   would be a division by 0. C++ leaves that undefined; on the course's machine (x86-64 Linux) it ends the whole run
   (Step 11). So that answer, no launch, comes before anything divides.
2. **One row when it fits.** Groups no more than the x limit need nothing spread: Step 2's launch of 5 by 1 drew the
   same five meshlets as the 3 by 2.
3. **The fewest rows.** Otherwise each row holds at most the x limit, so the fewest rows that hold the groups is the
   groups over the x limit, rounded up.
4. **The fewest columns for those rows.** A grid can be more groups than asked, never fewer, and each spare group must
   exit (Step 2's early exit; the header's warning). So for that many rows, take the fewest columns that cover the
   groups: the groups over the rows, rounded up. Fewer than one group a row is then spare, at most one less than the
   rows. Not the x limit as the columns: 1000001 groups at an x limit of 65535 are 16 rows; 16 rows of 62501 are 15
   too many, 16 rows of 65535 would be 48559 too many.
5. **In 64 bits.** Rounding a division up adds before it divides. Near 2^32 groups, that sum passes 32 bits: wrapped,
   the rows come out 0, and the columns divide by them. And the columns times the rows can pass 32 bits before it is
   compared. So both are worked out from the groups made a 64-bit number first.
6. **Does one launch hold it?** The rows against the y limit, and the whole grid, columns times rows, against the
   total. Past either, no launch: Step 4's launch past a limit was reported, and the caller splits the work into
   draws. Exactly at a limit is still a launch. The columns need no check: there are enough rows that no row needs
   more than the x limit. And z is 1, which every device allows.
7. **Back to 32 bits.** What is left fits within the limits, which are 32-bit numbers, so each count goes back to
   32 bits. Arithmetic on numbers already checked cannot fail, which is why the header declares the function
   `noexcept`; the definition says it too.

The first figure is the order of the questions; the second, Step 2's result: a launch of 3 by 2 for five meshlets,
each group making its number from its place, and the sixth exiting.

@figure split

@figure launch

@plan
1. In `MeshPipeline.cpp`, `SplitGroupCount`, declared `noexcept` as the header declares it: if there are no groups,
   return all three counts 0.
2. Choose the limits: the task counts and the task total if the pipeline has a task shader, the mesh ones if not.
3. If the chosen x limit is `0u`, return all three 0.
4. If the groups are no more than the x limit, return the groups on x, and `1u` on y and on z.
5. Work out the rows: the groups, as a 64-bit number, divided by the x limit, rounded up. Then the columns: the
   groups, as a 64-bit number, divided by the rows, rounded up.
6. If the rows are more than the y limit, or the columns times the rows (in 64 bits) are more than the total, return
   all three 0.
7. Otherwise return the columns on x, the rows on y and `1u` on z, each as a 32-bit number.

@rules
0 groups is `{0, 0, 0}` | the header: "None, or an x limit of 0: {0, 0, 0}." The test asks for 0 and expects all three 0. Returning `{0, 1, 1}` is caught (`renders/mutations.out`).
with `taskShader`, the counts and the total are `maxTaskWorkGroupCount` and `maxTaskWorkGroupTotalCount`; without it, the mesh ones | the header: "the task limits when the pipeline has a task shader, the mesh limits when not". The draw launches task groups then (VUIDs 07322 to 07325), mesh groups when not (07326 to 07329). The test gives the task limit an x of 4 and the mesh limit 65535: 10 groups are 4 by 3 with a task shader, 10 by 1 without. The mesh limits used always is caught (`renders/mutations.out`).
an x limit of 0 is `{0, 0, 0}`, before anything divides by it | the header, as above. `MeshLimits` starts at 0, so limits never read launch nothing rather than a guess; and groups over a limit of 0 would divide by 0. The last test passes a default-made `MeshLimits`. Leaving the check out crashes there (`renders/mutations.out`).
`groups` no more than the x limit is `{groups, 1, 1}` | the header: "Within the x limit: {groups, 1, 1}." Step 2's launch of 5 by 1 drew the same five. The test expects 5 at a limit of 65535 and 3 at a limit of 3 (exactly at the limit) to be one row. The row put on y instead of x is caught (`renders/mutations.out`).
otherwise `rows` is `groups` over the x limit, rounded up, and `columns` is `groups` over `rows`, rounded up | the header: "rows is `groups` over the x limit rounded up, and columns `groups` over rows rounded up". The fewest rows; each row but the last is full, at most `rows - 1` groups too many, each of which exits. Columns over rows, not the limit: 1000001 groups with an x limit of 65535, the least Vulkan allows and the test's, are 16 rows of 62501, 15 too many; 16 rows of 65535 would be 48559 too many. The test expects 3 by 2 for 5 groups at a limit of 3, and 62501 by 16 for 1000001. Columns set to the x limit, and rows not rounded up, are each caught (`renders/mutations.out`).
`rows` and `columns` are worked out in 64 bits, from `uint64_t(groups)`, and `columns` times `rows` is compared as 64 bits | the header: "both worked out in 64 bits". Near 2^32 groups, `groups + count[0] - 1` passes 32 bits: wrapped, `rows` comes out 0 and `columns` divides by it. The last test asks for 4294967295 groups with the course's GPU's limits and expects `{0, 0, 0}`. The rows worked out in 32 bits crash there (`renders/mutations.out`).
more rows than the y limit, or columns times rows above the total, is `{0, 0, 0}`; exactly at either limit is the launch | the header: "More rows than the y limit, or columns times rows above the total limit: {0, 0, 0}, as one launch cannot hold them." Step 4: a launch past the limit was reported; the caller splits the work into draws. The test expects nothing for 10 groups at limits of 3 and 3 (4 rows), and for 10 at a total of 11 (3 by 4 is 12), but 3 by 3 for 9 groups at a y limit of 3, and 3 by 4 for 12 groups at a total of 12. Each limit left unchecked, and each checked with "or equal", is caught (`renders/mutations.out`).
otherwise `{columns, rows, 1}`, each back to `uint32_t` | the header: "Otherwise {columns, rows, 1}". The GPU test splits 5 groups at an x limit of 3, launches the 3 by 2, and expects five meshlets drawn and no sixth. The rows put on x and the columns on y is caught (`renders/mutations.out`).

@checks On the course's machine (x86-64 Linux) a division by 0 stops the whole run, so the two cases that divide by 0 without their guards are this lesson's
last test: if the run stops with a crash there, it is one of them. The GPU test that launches the 3 by 2 also needs
Step 10's `NeedsMaintenance4`: it passes there.

@hint
Rounding up a division is `(a + b - 1) / b`; make `a` a `uint64_t` first, or the sum is made in 32 bits. A pointer to
the chosen count array, `const uint32_t* count = taskShader ? ... : ...;`, lets the rest of the function use `count[0]`
and `count[1]` once. `GroupCount` is `{x, y, z}`, and `return {};` gives all three 0.

@pseudo
if groups == 0: return {0, 0, 0}
count = limits.maxTaskWorkGroupCount if taskShader
        else limits.maxMeshWorkGroupCount
total = limits.maxTaskWorkGroupTotalCount if taskShader
        else limits.maxMeshWorkGroupTotalCount
if count[0] == 0: return {0, 0, 0}            (limits never read)
if groups <= count[0]: return {groups, 1, 1}
rows    = (64-bit groups + count[0] - 1) / count[0]
columns = (64-bit groups + rows - 1) / rows
if rows > count[1] or columns * rows > total: return {0, 0, 0}
return { columns, rows, 1 }                   (each as 32 bits)

@mine

@seen

## Step 10 · The SPIR-V {think} `bool NeedsMaintenance4(const std::vector<uint32_t>& spirv) noexcept;`

@job
`NeedsMaintenance4` reads a shader's SPIR-V, the words a compiler wrote, and says whether it declares its workgroup
size with `LocalSizeId`, which needs the `maintenance4` feature on the device (Step 4). It returns `true` when it
finds that, and `false` otherwise, including for SPIR-V too broken to read to the end. It must always return: on a
broken stream it stops, rather than loop or read past the array.

@idea
1. **Why read the SPIR-V at all.** Step 4: nothing in the GLSL says whether a shader needs `maintenance4`; the same
   source needs it compiled for Vulkan 1.3 and not for 1.2. And the layer reported 06434 only as the shader module was
   made, by when the device has long been made. So the question is asked of the words themselves, before the device:
   the GPU test asks this function whether to enable `maintenance4` when it makes its device.
2. **A list of words.** SPIR-V is a list of 32-bit words: a header of five, then instructions one after another. The
   walk starts at word 5, and runs while it is still inside the list: a stream shorter than its header has no
   instruction, and the answer is `false`.
3. **Each instruction says its length.** An instruction's first word holds its length in words in the high 16 bits
   and its opcode in the low 16 (the header's "What must hold"). So the walk steps from one instruction to the next by
   the length, and looks only at the ones it wants.
4. **What it looks for.** Opcode 331, `OpExecutionModeId`, whose third word, the mode, is 38, `LocalSizeId`: what
   glslang wrote for a mesh or a task shader compiled for 1.3 (Step 4). Found: `true`.
5. **The trust is the trap.** A length is only a number in the stream. A length of 0 would never move on: stop,
   `false`. A length that runs past the end would read past the list: stop, `false`. And an instruction of two words
   has no third word of its own, so the mode is read only from one of at least three. Each is checked before the walk
   relies on it.
6. **It cannot fail.** Reading a list inside its bounds cannot fail, which is why the header declares the function
   `noexcept`; the definition says it too.

The figure is the walk.

@figure walk

@plan
1. In `MeshPipeline.cpp`, `NeedsMaintenance4`, declared `noexcept` as the header declares it: start an index at word
   `5u`, past the header.
2. While the index is inside the stream: take the instruction's length from its first word's high 16 bits, and its
   opcode from the low 16.
3. If the length is `0u`, or the instruction would run past the end of the stream, return `false`.
4. If the opcode is `331u`, the instruction has at least `3u` words, and its third word is `38u`, return `true`.
5. Otherwise move the index on by the length.
6. When the walk reaches the end, return `false`.

@rules
the walk starts at word 5, past the header, and runs only while it is inside the stream: a stream shorter than its header is `false` | the header: "an instruction after the five-word header". The test's streams are a header of five words, then instructions; it passes a stream of two words and expects `false`. A walk from word 0, which reads the header's first word as an instruction, is caught (`renders/mutations.out`).
each instruction's length is its first word's high 16 bits, its opcode the low 16, and the walk [[moves]] on by the length | the header: "An instruction's first word has its word count in the high 16 bits and its opcode in the low 16." That is how SPIR-V lays out every instruction. The two halves swapped is caught (`renders/mutations.out`).
`OpExecutionModeId` (opcode 331) of at least 3 words whose third word is 38 (`LocalSizeId`) is `true` | the header: "opcode 331 (OpExecutionModeId) whose third word, the mode, is 38 (LocalSizeId)". Step 4: glslang wrote it for a mesh or task shader compiled for Vulkan 1.3, and layer 1.4.357 reported 06434 as its shader module was made, on a device without `maintenance4`. The test expects true for it, false for `OpExecutionMode` (16) with `LocalSize` (17), false for 331 with another mode (37), and true for the GPU test's mesh shader, compiled for 1.3. The mode not checked, and `OpExecutionMode` counted too, are each caught (`renders/mutations.out`).
a length of 0 stops the walk: `false` | the header: "A word count of 0 ... ends the walk: false". The loop would never move on. The test runs these calls on a thread of their own and fails after 10 seconds rather than hang every test after it. Not stopping at 0 is caught (`renders/mutations.out`).
a length that runs past the end stops the walk: `false` | the header: "one that runs past the end, ends the walk: false". It would read past the list. The test's instruction claims 9 words where 3 are there. Not checking it is caught (`renders/mutations.out`).
the mode is read only from an instruction of at least 3 words | a two-word instruction has no mode: its third word is the next instruction's first. The test's two-word 331 is followed by a 38 that is not its own. Reading the mode from any length is caught (`renders/mutations.out`).

@checks If the malformed-stream test fails after 10 seconds, the walk never [[moved]] on: a length of 0 is not stopped.

@hint
Use a `size_t` index, not an iterator, so the bounds check is a comparison: the instruction fits when `i + words` is not
past `spirv.size()`. The third word of the instruction at `i` is `spirv[i + 2]`. A `while` loop that starts at 5 also
[[handles]] a stream shorter than its header: it never runs.

@pseudo
i = 5                                   (past the five-word header)
while i < spirv.size():
    words  = spirv[i] >> 16
    opcode = spirv[i] & 0xFFFF
    if words == 0 or i + words > spirv.size(): return false
    if opcode == 331 and words >= 3 and spirv[i + 2] == 38:
        return true                     (OpExecutionModeId LocalSizeId)
    i = i + words
return false

@mine

@seen

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 89)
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
drawing one a GPU with mesh shaders; elsewhere they are skipped, and say so. If the run stops with a crash in the last
test, it is a division by 0 in `SplitGroupCount` (Step 9).

Of 34 small changes to the reference FRG's code for this lesson, 31 were seen by these tests
(`renders/mutations.py`, `renders/mutations.out`): 29 fail a test, and two crash the run. Those two, the guard on an x
limit of 0 left out and the rows worked out in 32 bits, crash in the last test with a division by 0, as
Step 9 says. On the course's machine, x86-64 Linux, the test runner names the crash "SIGFPE - Floating point error
signal", and the run stops there, with the other 12 tests of this lesson already run (`renders/keep-noguard.out`,
`renders/keep-rows32.out`). The runner's advice under it, about memory written where it should not have been, is for
other crashes. C++ leaves a division by 0 undefined, and other machines were not tried; on Windows the test runner's
source names this crash "Divide by zero error". A walk that never [[moves]] on
fails its test after 10 seconds. The two missed cannot be seen on the course's GPU, whose mesh and task limits and
features are the same (Step 2): `taskShader` read from `meshShader`, and the mesh group counts read from the task ones. And one passes every test by design: the two structures asked for on a
GPU without the extension, which only such a GPU could show.

@box At work
Renderers that draw with mesh shaders cut each model into meshlets ahead of time, a few dozen vertices and triangles
each, and keep them in buffers the mesh shader reads by its workgroup's number. A task shader usually culls them
first, a group of meshlets a workgroup, and launches mesh workgroups only for the ones that survive.
@end

# Where this shows up next

- [Lesson 90](lesson:90) is mesh and task shaders.
