lesson: 153
title: Cooperative matrices from a shader
emoji: 🧮
kind: Shader
time: about three hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two apps, each run.

# Warm-up

One fixit from Lesson 152, about ten minutes. A colleague's per-pixel history says the noise is nothing. Before you
open a hint, say what the variance of 0.1, 0.5, 0.1, 0.5 and 0.3 is.

@fixit 152a

# Before you start

@outcome
Two apps on your framework whose work is a matrix product, sixteen rows at a time, and `RunApps` checks both. App A
grades a sunset four ways at once: each pixel's colour turned into 16 terms, each look a set of weights on them, the
whole grade one product. App B makes a small picture four times larger with a tiny neural network: two [[layers]], each a
product, a ReLU between them, and its error against the truth added up on the GPU. On a GPU that offers **cooperative
matrices**, a whole subgroup multiplies a 16 x 16 tile with one shader instruction, `coopMatMulAdd`, which the matrix
hardware runs: the **real path**. On one that does not, the same products are shared out by hand: the **emulated
path**. Each app asks the GPU, takes the path it can, says which, and draws the same picture either way, so the same
checks judge both. The course's GPU has no cooperative matrices: here the emulated paths run, and the real paths'
shaders are compiled and checked but not run. Your GPU, an AMD Radeon RX 9070 XT, offers them.

**Time:** about three hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A grade and a network, each a matrix product {background}

A colour grade turns each pixel's colour into another. Many grades can be written as a weighted sum: take a handful of
numbers made from the colour, its **terms** (red, green, blue, 1, and the same times the pixel's light L, its square
and its cube), and give each output channel its own weight for each term. Sixteen terms, and four looks of four
channels each, sixteen outputs: one pixel's grade is a row of 16 numbers times a 16 x 16 matrix of weights. Stack every
pixel's row into a matrix A and the whole picture's grade, every look at once, is one matrix product:

@figure product

A small neural network is the same thing twice. App B's takes a low-resolution pixel's 4 x 4 neighbourhood, 16 numbers,
and multiplies them by a 16 x 16 matrix of learned weights: 16 hidden numbers. Every negative one is cut to 0, the
**ReLU**, and the 16 that remain times a second 16 x 16 matrix give 16 outputs: the pixel's own 4 x 4 block at four
times the size. Sixty-four pixels' rows stacked, each [[layer]] is a product of 64 x 16 by 16 x 16.

Learned denoisers and upscalers are made of such products, many and large. Recent GPUs have hardware that does little
else: it multiplies small tiles of matrices, 16 x 16 by 16 x 16 for example, far faster than ordinary shader
arithmetic, because one instruction does all 4,096 multiply-adds of a tile.

## Step 2 · Cooperative matrices {background}

Tensor cores, matrix cores, XMX units: most recent GPUs multiply small tiles of matrices in a few instructions. Vulkan
reaches them through `VK_KHR_cooperative_matrix`, and GLSL through `GL_KHR_cooperative_matrix`: a `coopmat` is a matrix
held jointly by a whole subgroup ([Lesson 19](lesson:19), the lanes that run together), loaded with `coopMatLoad`,
multiplied with `coopMatMulAdd` and stored with `coopMatStore`.

@figure tile

A cooperative matrix's type says five things: its element type, its scope (here `gl_ScopeSubgroup`: the subgroup holds
it), its rows, its columns, and which operand it is. A's tile is
`coopmat<float16_t, gl_ScopeSubgroup, 16, 16, gl_MatrixUseA>`, B is the same with `gl_MatrixUseB`, and the result is
`coopmat<float, gl_ScopeSubgroup, 16, 16, gl_MatrixUseAccumulator>`. `gl_ScopeSubgroup` needs a second [[extension]],
`GL_KHR_memory_scope_semantics`, and halves need two more, `GL_EXT_shader_explicit_arithmetic_types_float16` (the type
`float16_t`) and `GL_EXT_shader_16bit_storage` (halves in a buffer). A load names where the matrix's first element is,
counted in elements of the array, how far apart its rows are, and their order; it says nothing about which lane holds
what. That is the GPU's choice, and the shader never needs to know it.

The inputs are **halves**, fp16: a float in 16 bits, 1 sign bit, 5 exponent bits with a bias of 15, and 10 fraction
bits.

@figure half

Each product of two halves is exact in fp32 (11 significant bits times 11 is at most 22, and fp32 has 24), so the only
rounding left is in the sums. That is why both of this lesson's paths are expected to agree to far below one level of
255: they multiply the same halves, and should differ at most in the order of the 16 adds. It is an expectation, not a
measurement: the real paths have not run (Step 4), and Vulkan does not say how exactly the matrix hardware must
multiply and add. The checks allow 2 or 3 levels. [Lesson 49](lesson:49#step-10), Step 10 wrote
the function that makes the 16 bits: `FloatToSmallFloat(value, 5, 10, true)`, rounding to the nearest.

## Step 3 · Asking the device first {background}

Nothing about cooperative matrices is promised. A GPU may not have the extension at all (the course's GPU does not);
and one that has it lists the shapes it does, and only those may be used. So each app asks before it decides.

@figure device

- **The extension and the features.** Each app asks for `VK_KHR_cooperative_matrix` and the features the real path's
  shader needs as optional ([Lesson 06](lesson:6#step-16), Step 16): a GPU without them is still chosen, and `Features()`
  then says what was enabled ([Lesson 10](lesson:10#step-37), Step 37). Which features the shader needs is in its
  SPIR-V: compiled, App A's `grade_coop.comp` declares the capabilities `Float16`, `VulkanMemoryModel` and
  `CooperativeMatrixKHR` (Step 4's output), and each is allowed only with its feature: "If pCode is a pointer to SPIR-V
  code, and pCode declares any of the capabilities listed in the SPIR-V Environment appendix, one of the corresponding
  requirements must be satisfied" (`VUID-VkShaderModuleCreateInfo-pCode-08740`).
- **The shapes.** `vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR` lists them, asked twice, the count and then the
  list, each element's `sType` set. It is an extension's function, which the Vulkan loader need not export: the app
  finds it with `vkGetInstanceProcAddr`. Both apps need one shape: M = N = K = 16, A and B `VK_COMPONENT_TYPE_FLOAT16_KHR`,
  C and the result `VK_COMPONENT_TYPE_FLOAT32_KHR`, `VK_SCOPE_SUBGROUP_KHR`. The rule begins: "For
  OpTypeCooperativeMatrixKHR, if the cooperativeMatrixFlexibleDimensions feature is not enabled, the component type,
  scope, number of rows, and number of columns must match one of the matrices in any of the supported
  VkCooperativeMatrixPropertiesKHR", and goes on to say which sizes and type each of A, B and the accumulator must
  match (`VUID-RuntimeSpirv-OpTypeCooperativeMatrixKHR-10163`); and the multiply-add's operands must match one listed shape
  as a whole (`VUID-RuntimeSpirv-OpCooperativeMatrixMulAddKHR-10060`).
- **The stage.** "OpTypeCooperativeMatrixKHR and OpCooperativeMatrix* instructions must not be used in shader stages
  not included in VkPhysicalDeviceCooperativeMatrixPropertiesKHR::cooperativeMatrixSupportedStages"
  (`VUID-RuntimeSpirv-cooperativeMatrixSupportedStages-08985`), read with `vkGetPhysicalDeviceProperties2`. The apps
  need compute. That properties structure belongs to the extension, so the apps chain it only once they know the
  extension is enabled.
- **The group's size.** "If module uses the OpTypeCooperativeMatrixKHR instruction with a Scope equal to Subgroup, then
  the local workgroup size in the X dimension of the pipeline must be a multiple of the effective subgroup size"
  (`VUID-VkPipelineShaderStageCreateInfo-module-08987`). Subgroup sizes are powers of two, so a group of 64 is a multiple
  of every size up to 64. On a GPU whose `maxSubgroupSize` is larger, App A ends its run with a sentence (Step 10) and
  App B takes the emulated path (Step 17). A group of 64 may then hold one
  subgroup or several, and the shader cannot know which in advance: so **each subgroup takes its own tile**, numbered
  from the group's number, the subgroups a group, `gl_NumSubgroups`, and its own, `gl_SubgroupID` ([Lesson 62](lesson:62#step-2),
  Steps 2 and 3). Two subgroups that took the same tile would both write it: a data race, which no application may have.
- **Full subgroups.** "Any pipeline containing a shader with OpTypeCooperativeMatrixKHR or OpCooperativeMatrix*KHR
  instructions must be created with the VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT flag or the shader
  module must be version 1.6 or greater" (`VUID-RuntimeSpirv-OpTypeCooperativeMatrixKHR-10770`). Your framework
  compiles for Vulkan 1.3 ([Lesson 21](lesson:21#step-9), Step 9), and for that target its compiler writes SPIR-V 1.6
  (measured: `renders/spirv16.cpp` asks the compiler the same way, and `renders/spirv16.out` says
  `shaderc, target Vulkan 1.3: SPIR-V 1.6`), so that holds. SPIR-V 1.6 brings the full subgroups themselves as well. The
  specification (Vulkan-Docs 1.4.357, "Full Subgroups"): "Full subgroups are required when the X dimension of the
  workgroup size is a multiple of the reported value of the SubgroupSize built-in, and one of the following is true",
  and the list that follows has both "The shader was created from SPIR-V with version number of 1.6 or higher" and the
  flag. App A sets the flag all the same: its emulated path depends on full subgroups (Step 10), and the flag says so
  in the app itself, whatever version a shader is compiled to. The flag needs the `computeFullSubgroups` feature
  (`VUID-VkPipelineShaderStageCreateInfo-flags-02785`).

Only when every one of these holds does an app take the real path. Otherwise it takes the emulated one, and logs the
first reason.

## Step 4 · Two paths, and what was run here {background}

The course's GPU, checked first, and the reference apps' six shaders compiled for Vulkan 1.3 with `glslangValidator`
and checked with `spirv-val` (`renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-20

- **The course's GPU, lavapipe, has no cooperative matrices**: no `VK_KHR_cooperative_matrix` in its list. It has
  everything else both apps ask for, and subgroups of exactly 8 lanes.
- **All six shaders are valid SPIR-V 1.6.** The two real paths' shaders hold the three cooperative-matrix
  instructions; `upscale_coop.comp` has four loads, all in one function: a tile and a [[layer]]'s weights for [[layer]]
  1, and the same two for [[layer]] 2.
- **The emulated paths ran here**, through `RunApps` with the reference framework, every stage passing: App A 6 of 6,
  App B 5 of 5 (What you see now, Steps 11 and 17). Their pictures:

@image 153a-step-11.png App A on the course's GPU, the emulated path: as shot, teal and orange, faded film, noir.

@image 153b-step-17.png App B on the course's GPU, the emulated path: the input drawn 4 x 4, the network's, the truth, and each row's error, amber for the nearest pixel, cyan for the network, with the whole picture's below.

- **The real paths were not run here**, and these two apps have not run on any GPU with cooperative matrices. On your
  GPU each app should log `path: real`, list the shapes the driver offers, and draw the same pictures within the checks'
  tolerance. AMD's RDNA 3 and RDNA 4 GPUs are expected to offer 16 x 16 x 16 with fp16 inputs and an fp32 accumulator;
  that was not verified here, and the apps do not assume it: they ask. The GPU report you gave says
  `VK_KHR_cooperative_matrix` revision 2, `cooperativeMatrix`, and compute as the only stage; it does not list the
  shapes. The course's own checker of the extension (`tools/verify/coopmat`, run by `VerifyCoopMat.bat`) did run a
  cooperative shader of the same shape on an AMD Radeon RX 9070 XT: on 27 September and on 8 November it printed
  `ALL PASSED, cooperative path included`, and on 10 November it passed again, its cooperative path included (that
  day's record does not quote the line). That was another program, not these apps.

## Step 5 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework and
validation layer 1.4.357, on the course's GPU (lavapipe: llvmpipe, a software GPU, Vulkan 1.4.318), so on the emulated
paths (`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`;
every line of what was said, less the Why and Hint paragraphs under a failed check, is in `renders/appvariants.out`).
Where the table says a validation error, the framework's own messenger was listening: it lets the call go on to the
driver, so the layer reports, the app runs to its end, and the run finishes as failed on the count of errors. That is
where stage 4 stops.

| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 19 | the lanes step through the tile by 32, a size written in | stage 5, 3 of 6 | every lane's share, faded film, noir |
| a02 | 19 | the tile numbered by the group alone | stage 5, 1 of 6 | all but as shot |
| a03 | 19 | the lanes numbered by `gl_LocalInvocationIndex` | stage 5, 3 of 6 | every lane's share, teal shadows, faded film |
| a04 | 19 | 64 groups, as if each invocation graded a tile | stage 5, 1 of 6 | all but as shot |
| a05 | 19 | full subgroups asked of the pipeline, `computeFullSubgroups` not required | stage 4 | a validation error at the pipeline |
| a06 | 19 | no `REQUIRE_FULL_SUBGROUPS` | passes, 6 of 6 | none |
| a07 | 49 | the halves made with 8 exponent and 7 fraction bits | stage 5, 0 of 6 | all six |
| a08 | 49 | A and B read by the shader as 32-bit floats | stage 5, 0 of 6 | all six |
| a09 | 49 | no `storageBuffer16BitAccess` | stage 4 | a validation error at the shader's module |
| a10 | 153 | B read transposed in `grade.comp` | stage 5, 0 of 6 | all six |
| a11 | 153 | a tile's first row its number, not 16 times it | stage 5, 0 of 6 | all six |
| a12 | 153 | the real path taken without asking | stage 4 | a validation error at the shader's module |
| a13 | 153 | A's terms channel by channel | stage 5, 0 of 6 | all six |
| a14 | 153 | the powers of L never raised | stage 5, 2 of 6 | the four checks of the three looks that use L |
| a15 | 153 | B's columns numbered 4 x channel + look | stage 5, 0 of 6 | all six |
| a16 | 26 | no barrier between the product and the picture | stage 4 | a read-after-write hazard |
| a17 | 153 | `grade_coop.comp` without its store | stage 3, 2 of 3 | the store |
| a18 | 153 | `grade_coop.comp` without its multiply-add | stage 3, 2 of 3 | the multiply-add |
| a19 | 153 | `grade_coop.comp` without `GL_KHR_memory_scope_semantics` | stage 3 | the compiler's error |
| a20 | 153 | `grade_coop.comp` loads B column-major | passes, 6 of 6 | none |
| a21 | 153 | the extension required, not optional | stage 4 | "no GPU has everything this app needs": llvmpipe "lacks extension VK_KHR_cooperative_matrix" |
| a22 | 153 | `grade_coop.comp` makes its tiles from a constant, never loading them | stage 3, 2 of 3 | the loads |
| b01 | 57 | no `barrier()` between gathering the inputs and [[layer]] 1 | passes, 5 of 5 | none |
| b02 | 57 | no `barrier()` between the hidden [[layer]] and [[layer]] 2 | stage 5, 4 of 5 | the ring's edge |
| b03 | 57 | no `barrier()` in `upscale.comp` at all | stage 3, 0 of 1 | the `barrier()` check |
| b04 | 57 | the inputs written into shared memory column by column | stage 5, 3 of 5 | the ring's edge, the stripes |
| b05 | 153 | no ReLU | stage 5, 4 of 5 | the stripes |
| b06 | 153 | [[layer]] 1 read transposed | stage 5, 3 of 5 | the ring's edge, the stripes |
| b07 | 153 | the [[layers]] in the other order | stage 5, 3 of 5 | the ring's edge, the stripes |
| b08 | 58 | the tree's first stride 16, not 32 | stage 5, 2 of 5 | row 8, both whole-picture bars |
| b09 | 58 | no `barrier()` between the tree's steps | stage 5, 2 of 5 | row 8, both whole-picture bars |
| b10 | 58 | invocation 0 writes its own error, not the tree's sum | stage 5, 2 of 5 | row 8, both whole-picture bars |
| b11 | 58 | the whole picture's sums over 32 rows, not 64 | stage 5, 3 of 5 | both whole-picture bars |
| b12 | 58 | the tree's `barrier()` inside its `if` | stage 5, 2 of 5 | row 8, both whole-picture bars |
| b13 | 153 | the real path taken without asking | stage 4 | a validation error at the shader's module |
| b14 | 153 | no `shaderFloat16` | stage 4 | a validation error at the shader's module |
| b15 | 153 | `upscale_coop.comp` without `GL_KHR_memory_scope_semantics` | stage 4 | the compiler's error, in `Setup`'s step `"path"` |

The lessons are those each mistake belongs to: this lesson's (153); the older ones the apps use (19 and 49 for App A,
57 and 58 for App B); and Lesson 26 for the barrier between two passes.

Every check of both apps fails for at least one mistake aimed at it, and each older lesson has mistakes that are
caught. Three mistakes pass every stage, measured, and the steps' rules say so where each belongs. No
`REQUIRE_FULL_SUBGROUPS` (a06): the shader is SPIR-V 1.6, for which Vulkan requires full subgroups with or without the
flag (Step 3), so nothing changed. `grade_coop.comp` loading B column-major (a20): the
course's GPU never runs that shader; on yours, every look would be wrong, as the emulated path's own B transposed is
(a10). No `barrier()` between gathering App B's inputs and its first [[layer]] (b01): it came out in order here, which
only the `barrier()` promises. Beyond these, what only the real paths do (the stage, shape and width tests, and the cooperative
shaders' tiles) is checked here only by reading it and by stage 3: only a GPU with cooperative matrices runs it.

# Part 2 · Where the code goes

## Step 6 · Two apps, six and seven files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/153a/Source/` (new) | `main.cpp`, `Grade.hpp`, `Grade.cpp`, `Shaders/grade_coop.comp`, `Shaders/grade.comp`, `Shaders/show.comp` | 7 to 11 |
| `Apps/153b/Source/` (new) | `main.cpp`, `Upscaler.hpp`, `Upscaler.cpp`, `Weights.hpp`, `Shaders/upscale.comp`, `Shaders/show.comp`, `Shaders/upscale_coop.comp` | 12 to 17 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, the shaders' sets and sizes, its
option, its checks, and the code to copy that this lesson is not about: App A's scene, App B's truth and the network's
trained weights) and `expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from your
framework's `FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses,
`ExecuteIteration` records and submits one frame, and `main.cpp` is the one line that runs it. Both are compute apps:
the target, a swapchain's image with `--window`, has no storage usage, so each writes a picture of its own and blits
it onto the target ([Lesson 37](lesson:37#step-16), Step 16). Each app also uses two older lessons, where it needs them:

- App A uses [Lesson 19](lesson:19) (the subgroup as the unit of work: its size read from `gl_SubgroupSize`, never
  written in, and every subgroup full, so that its size is the number of lanes really there) and
  [Lesson 49](lesson:49) (halves: `FloatToSmallFloat` with 5 exponent bits and 10 fraction bits, read in the shader as
  `float16_t`).
- App B uses [Lesson 57](lesson:57) (the row's inputs, its hidden [[layer]] and its outputs in shared memory, each read by
  invocations that did not write it, a `barrier()` between) and [Lesson 58](lesson:58) (each row's error added up by a
  tree in shared memory, a `barrier()` after every step, and the rows' sums added up again for the whole picture).

`RunApps 153` runs both apps, App A and then App B, each through the five stages; `RunApps 153a` runs only App A. Run
`RunApps.bat 153a` (Linux: `./RunApps.sh 153a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · App A: the app, and a device that may have matrix hardware {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Grade.hpp` and `Grade.cpp`. The class
`Apps::Grade` makes a device that can run compute shaders, keep halves in buffers and promise full subgroups, and that
also has cooperative matrices where the GPU offers them; each frame, it clears the whole target to dusk and leaves it in
the layout the framework expects. Its input is the command line, which the framework reads; its result, a captured
frame of one colour. A GPU without the two required features is not chosen, and a device that cannot be made comes back
from `Setup` as an error, which the framework logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **What both paths need, required.** `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order
   and logs the first that fails. The first is `CreateDevice`, given a `DeviceFeatureSet`
   ([Lesson 06](lesson:6#step-16), Step 16) that asks for compute and requires two features: `storageBuffer16BitAccess`,
   halves in buffers, which both paths read; and `computeFullSubgroups`, which Step 10's pipeline needs for its full
   subgroups. The framework chooses a GPU that has everything required ([Lesson 37](lesson:37#step-15), Step 15).
3. **What only the real path needs, optional.** The extension `VK_KHR_cooperative_matrix`, and three features its
   shader's capabilities need (Step 3): `cooperativeMatrix`, `shaderFloat16` and `vulkanMemoryModel`. Optional, each is
   enabled where the GPU has it, and a GPU without it is still chosen: the course's GPU, which has no such extension,
   runs this app on the emulated path.
4. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame. `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) [[moves]] it to `TRANSFER_DST_OPTIMAL`, a layout a clear may write in;
   `vkCmdClearColorImage` fills it with dusk, (0.05, 0.06, 0.10); then it goes to its `FinalLayout()`, the layout the
   framework captures it from. Step 11 replaces the clear with the picture.
5. **One submission.** The frame's command buffer is begun, recorded, ended and given to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Grade.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Grade`.
2. `Grade.hpp`: the class `Grade`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides, `Setup` and `ExecuteIteration`.
3. `Grade.cpp`: the constructor passes the name `"Grade"` and a one-line brief to `App`.
4. `Setup`: return `RunSteps` of one step, `"device"`: a `DeviceFeatureSet`, its `ComputeOperations()`; `Require()` of
   `storageBuffer16BitAccess` (in `VkPhysicalDeviceVulkan11Features`) and of `computeFullSubgroups` (in
   `VkPhysicalDeviceVulkan13Features`); `OptionalExtension()` of `VK_KHR_COOPERATIVE_MATRIX_EXTENSION_NAME`;
   `Optional()` of `cooperativeMatrix` (in `VkPhysicalDeviceCooperativeMatrixFeaturesKHR`), of `shaderFloat16` and of
   `vulkanMemoryModel` (in `VkPhysicalDeviceVulkan12Features`). Return `CreateDevice` given that set, moved in.
5. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
6. Move the frame's target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with
   `TransitionImage`, colour aspect; clear it with `vkCmdClearColorImage()` to red `0.05f`, green `0.06f`, blue
   `0.10f`, alpha `1.f`, over its one level and one [[layer]]; move it on to the target's `FinalLayout()`.
7. End the command buffer; return what the frame's `Submit` returns.

@rules
the class `Apps::Grade`, derived from `FRG::Framework::App`, in `Source/Grade.hpp` and `Source/Grade.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
`storageBuffer16BitAccess` required | both paths keep halves in buffers. Measured, left out: at the product's shader module the layer reports "SPIR-V Capability StorageBuffer16BitAccess was declared, but one of the following requirements is required (VkPhysicalDeviceVulkan11Features::storageBuffer16BitAccess)"; the framework's messenger lets the call go on, the run ends as failed with 3 validation errors, and stage 4 stops (run a09).
`computeFullSubgroups` required | Step 10's pipeline asks for full subgroups, and "If flags has the VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT flag set, the computeFullSubgroups feature must be enabled" (`VUID-VkPipelineShaderStageCreateInfo-flags-02785`). Measured, left out: the layer reports "the computeFullSubgroups feature was not enabled" at the pipeline, the run ends as failed with 1 validation error, and stage 4 stops (run a05).
the extension, `cooperativeMatrix`, `shaderFloat16` and `vulkanMemoryModel` optional | a required one the GPU lacks means the GPU is not chosen. Measured, the extension required: on the course's GPU, which lacks it, no GPU is chosen and stage 4 stops (run a21).
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, and left in `FinalLayout()` | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`); the framework reads the target from `FinalLayout()` after the frame (`Framework/App.hpp`, `TargetImage::FinalLayout`). Step 11 replaces this part, so these two are checked only by reading them here.
one `Submit` a frame | the header (`Framework/App.hpp`, `Frame::Submit`): a second `Submit` is refused by `Submit` itself, `InvalidArgument`, "Frame::Submit called twice in frame N: a frame submits once"; none is reported by the framework after `ExecuteIteration` returns, "ExecuteIteration must Submit exactly once; frame N submitted 0 times". Checked only by reading it here: no run of this lesson makes either mistake.

@checks Stage 3 first looks for `Source/Shaders/grade_coop.comp`, which Step 8 writes: no check is read until then.

@hint
The sample in `Framework/App.hpp`'s comment is the shape. `RunSteps` is in `Framework/Steps.hpp`. `Require` and `Optional` take a pointer to a member,
`&VkPhysicalDeviceVulkan11Features::storageBuffer16BitAccess`, and return the set, so the calls chain after
`ComputeOperations()`. A `VkClearColorValue` holds its four floats in `float32`. The trap: `DeviceFeatureSet` cannot be
copied, so make it, call its setters, then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Grade>(argc, argv)

Grade(): App("Grade", "A sunset graded four ways at once, ...")

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet
              features.ComputeOperations()
                  .Require(Vulkan11 storageBuffer16BitAccess)
                  .Require(Vulkan13 computeFullSubgroups)
                  .OptionalExtension(VK_KHR_cooperative_matrix)
                  .Optional(cooperativeMatrix)
                  .Optional(Vulkan12 shaderFloat16)
                  .Optional(Vulkan12 vulkanMemoryModel)
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cb, target, TRANSFER_DST,
                         (0.05, 0.06, 0.10, 1), the whole image)
    TransitionImage(cb, target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 8 writes.

## Step 8 · App A: the real path, asked for and written {think}

@job
`Grade.hpp` and `Grade.cpp` again, and the real path's shader, `Shaders/grade_coop.comp`. A second step of `Setup`,
`"path"`, compiles that shader on every GPU, asks the GPU everything Step 3 lists, and decides between the paths: a
`bool` the later steps read, and a log line that says which and why. An option, `--emulated`, takes the emulated path
on any GPU, so that you can compare both on yours. The shader grades one tile of 16 pixels a subgroup with cooperative
matrices. A shader that does not compile ends the run with its compiler's message, on every GPU.

@idea
1. **The shader, compiled first, everywhere.** `LoadShaderCode` ([Lesson 21](lesson:21#step-10), Step 10) compiles a
   GLSL file to SPIR-V words, or returns the compiler's error. Done before anything is decided, it makes the real
   path's shader a part of every run: a mistake in it stops the run on the course's GPU too, which never runs it. The
   words are only counted and logged.
2. **The option.** `AddOption` ([Lesson 37](lesson:37#step-17), Step 17), in the constructor, with a `bool`: a flag,
   `--emulated`, false unless given. It comes first among the reasons for the emulated path.
3. **What was enabled.** `Features().IsExtensionEnabled` and `Features().IsEnabled` ([Lesson 10](lesson:10#step-37),
   Step 37) say whether the extension and each optional feature made it into the device.
4. **The stage.** `VkPhysicalDeviceCooperativeMatrixPropertiesKHR`, chained behind a `VkPhysicalDeviceProperties2` and
   read with `vkGetPhysicalDeviceProperties2`, holds `cooperativeMatrixSupportedStages`: compute must be among them.
   Only with the extension enabled: before that, the structure is not the device's to fill.
5. **The shapes.** `vkGetInstanceProcAddr`, given the instance's handle and the function's name, returns the function,
   cast to `PFN_vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR`. Called with no array it gives the count; called
   again with an array of that many, each element's `sType` set, it fills them. Each is logged; the one the app needs
   is looked for: 16, 16, 16, `FLOAT16`, `FLOAT16`, `FLOAT32`, `FLOAT32`, subgroup scope.
6. **The decision, said.** `real_` true only when every test held; else the first reason that failed, in the order
   they were asked. `path: real, ...` or `path: emulated, ` and the reason, in the log, where you can read it on your GPU.
7. **The shader: one tile a subgroup.** A group of 64 holds 64 / S subgroups, S whatever the GPU gave it. Each takes the
   tile `gl_WorkGroupID.x * gl_NumSubgroups + gl_SubgroupID`: its 16 rows of A are elements `256 tile` on, 16 a row.
   One load of that tile and one of B, as cooperative matrices; an accumulator from 0; one multiply-add; one store to
   C's same rows. A subgroup past the last tile, 4,096, returns before any of it: the return is the same for all its
   lanes, so the matrices are still held by whole subgroups.

@figure tile

@plan
1. `Grade.hpp`: a private `ChoosePath()` returning a `Result`; two `bool` members, `real_` and `emulated_`, false.
2. `Grade.cpp`: in the constructor, `AddOption()` of `"emulated"`, a one-line help, and `emulated_`. In `Setup`, a
   second step, `"path"`, which returns `ChoosePath()`.
3. `ChoosePath`: `LoadShaderCode()` of `ShaderPath()` of `"Shaders/grade_coop.comp"`; on an error, return it. Log
   "grade_coop.comp compiled: ", the number of words, and " words".
4. Set `real_` false, and an empty reason. If `emulated_`: the reason is "--emulated asked for it". Else if
   `IsExtensionEnabled()` of the extension's name is false: "this GPU does not offer VK_KHR_cooperative_matrix". Else
   if any of the three optional features is not enabled: "this GPU lacks cooperativeMatrix, shaderFloat16 or
   vulkanMemoryModel".
5. Otherwise: a `VkPhysicalDeviceCooperativeMatrixPropertiesKHR` behind a `VkPhysicalDeviceProperties2`, filled by
   `vkGetPhysicalDeviceProperties2()` for the device's `PhysicalHandle()`.
6. The function from `vkGetInstanceProcAddr()` with the `Handle()` of `Instance()` and
   `"vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR"`; if there is one, the count; a vector of that many
   `VkCooperativeMatrixPropertiesKHR`, each with its `sType`; the list.
7. For each shape: log "offered: ", M x N x K, the four types (`"fp16"`, `"fp32"`, or "type " and the number) and the
   scope; it is the one if M, N and K are 16, A and B `VK_COMPONENT_TYPE_FLOAT16_KHR`, C and the result
   `VK_COMPONENT_TYPE_FLOAT32_KHR`, and the scope `VK_SCOPE_SUBGROUP_KHR`.
8. If the stages lack `VK_SHADER_STAGE_COMPUTE_BIT`: "this GPU has no cooperative matrices in compute shaders"; else if
   no shape was the one: "this GPU does not offer 16 x 16 x 16, fp16 x fp16 -> fp32, subgroup scope"; else `real_` is
   true.
9. Log "path: real, cooperative matrices 16 x 16 x 16, fp16 x fp16 -> fp32, subgroup scope", or "path: emulated, "
   and the reason. Return success.
10. `grade_coop.comp`: version 460; the [[extensions]] `GL_KHR_cooperative_matrix`, `GL_KHR_memory_scope_semantics`,
    `GL_EXT_shader_explicit_arithmetic_types_float16`, `GL_EXT_shader_16bit_storage` and
    `GL_KHR_shader_subgroup_basic`, each required; local size 64; set 0, bindings 0, 1 and 2, `std430` buffers of
    `float16_t`, `float16_t` and `float`: A, B and C.
11. Its `main`: the tile from the group's number, `gl_NumSubgroups` and `gl_SubgroupID`; return if it is `4096u` or
    more; A's tile, B and the accumulator (from `0.0`) as Step 2's three types; `coopMatLoad()` of A from element
    tile times `256u`, of B from `0u`, each stride `16u`, `gl_CooperativeMatrixLayoutRowMajor`; `coopMatMulAdd()` into
    the accumulator; `coopMatStore()` of it into C at tile times `256u`, stride `16u`, row-major.

@rules
== Asking
`grade_coop.comp` compiled on every GPU, before the decision | otherwise a mistake in it would pass on any GPU without cooperative matrices. Measured, without `GL_KHR_memory_scope_semantics`: the compiler stops at `gl_ScopeSubgroup`, and so does stage 3 (run a19).
the real path only when every one of Step 3's tests holds | a cooperative-matrix shader on a GPU without the extension: measured, the path taken without asking, the layer reports at the module "SPIR-V Capability CooperativeMatrixKHR was declared, but one of the following requirements is required (VkPhysicalDeviceCooperativeMatrixFeaturesKHR::cooperativeMatrix)"; the call goes on to the driver, the run ends as failed with 2 validation errors, and stage 4 stops (run a12). The stage, shape and feature tests themselves are checked only by reading them: the course's GPU fails at the first, the extension.
the shape: M = N = K = 16, A and B `FLOAT16`, C and the result `FLOAT32`, subgroup scope | `VUID-RuntimeSpirv-OpTypeCooperativeMatrixKHR-10163` and `VUID-RuntimeSpirv-OpCooperativeMatrixMulAddKHR-10060` (Step 3): the shader's types are exactly these.
compute among `cooperativeMatrixSupportedStages`, its structure chained only with the extension enabled | `VUID-RuntimeSpirv-cooperativeMatrixSupportedStages-08985` (Step 3).
the lines `grade_coop.comp compiled: N words`, `path: ...` and `offered: ...` | the README asks for them, and Step 18 tells you to read them on your GPU. No check reads the log.
== The shader
the three cooperative-matrix instructions | stage 3's three checks. Measured: without the store, "The graded tile is stored by the whole subgroup" fails (run a17); without the multiply-add, "Each tile is graded by one multiply-add" (run a18); the tiles made from a constant, never loaded, "The tiles are loaded by the whole subgroup" (run a22).
one tile a subgroup, `gl_WorkGroupID.x * gl_NumSubgroups + gl_SubgroupID`, and the return past 4,096 | `VUID-VkPipelineShaderStageCreateInfo-module-08987` allows any number of subgroups in a group of 64; two subgroups on one tile would race. Checked only by reading it: the real path does not run here.
A from element `256 tile`, B from 0, C at `256 tile`, stride 16, row-major | B loaded column-major is B transposed: measured, every check here still passes (run a20), because this GPU never runs this shader. On yours, every look would be wrong, as the emulated path's own B transposed is (run a10, Step 10).

@checks
- The tiles are loaded by the whole subgroup
- Each tile is graded by one multiply-add
- The graded tile is stored by the whole subgroup

@hint
`Instance()` is the framework's, beside `Device()`. `LoadShaderCode` is in `Shaders/ShaderModule.hpp`, in the
namespace `FRG::Shaders`. `std::vector` can be made with a count and one value to copy, so
every element gets its `sType`. In the shader, `coopmat<float, gl_ScopeSubgroup, 16, 16, gl_MatrixUseAccumulator>(0.0)`
makes the accumulator. The trap: the offsets and the stride count elements of the array, halves for A and B and floats
for C, never bytes.

@pseudo
Grade(): AddOption("emulated", "Take the emulated path ...", emulated_)
Setup: ..., "path": ChoosePath()

ChoosePath:
    code = LoadShaderCode(ShaderPath("Shaders/grade_coop.comp"))
    if not code: return its error
    log "grade_coop.comp compiled: " + code.spirv.size() + " words"
    real_ = false; why = ""
    if emulated_:                     why = "--emulated asked for it"
    else if extension not enabled:    why = "this GPU does not offer ..."
    else if a feature not enabled:    why = "this GPU lacks ..."
    else:
        stages: COOPERATIVE_MATRIX_PROPERTIES behind PROPERTIES_2
        vkGetPhysicalDeviceProperties2(gpu, &properties)
        list = vkGetInstanceProcAddr(instance, "vkGet...PropertiesKHR")
        count, then shapes (each sType set)
        for each shape: log "offered: ..."
            found |= 16, 16, 16, fp16, fp16, fp32, fp32, subgroup
        if COMPUTE not in stages:   why = "... in compute shaders"
        else if not found:          why = "this GPU does not offer ..."
        else:                       real_ = true
    log "path: real, ..." or "path: emulated, " + why
    return Ok()

grade_coop.comp: 460, five extensions, local size 64, A B C
main:
    tile = gl_WorkGroupID.x * gl_NumSubgroups + gl_SubgroupID
    if tile >= 4096: return
    a: A type; b: B type; acc: accumulator type, from 0.0
    coopMatLoad(a, A, tile * 256, 16, row-major)
    coopMatLoad(b, B, 0, 16, row-major)
    acc = coopMatMulAdd(a, b, acc)
    coopMatStore(acc, C, tile * 256, 16, row-major)

@mine

@seen Stage 3's three checks pass, the app runs without a validation message, and stage 5's six fail: the picture is still dusk. Its log, `Output/RunApps/Grade.log`, says why the emulated path, as App A's runs in `renders/appvariants.out` do: `path: emulated, this GPU does not offer VK_KHR_cooperative_matrix`.

## Step 9 · App A: the scene, as halves {think}

@job
`Grade.cpp` and `Grade.hpp` again: a third step of `Setup`, `"matrices"`. It makes the scene on the CPU (the README's
code), turns every pixel into its 16 terms, the rows of A, and the four looks into B, both as halves, and puts them in
buffers the shaders can read; and it makes C's buffer, which the product will fill. A buffer that cannot be made comes
back as its error.

@idea
1. **The scene.** The README's `Rgb`, `Mix`, `Sky` and `Scene`, copied as they are: 256 x 256 pixels, each channel from 0
   to 1. The checks depend on them to the pixel, and this lesson is not about them.
2. **A pixel's terms.** Its light `L = 0.2126 r + 0.7152 g + 0.0722 b`; then, for the powers of L from 1 (L to the 0)
   to L cubed, each the one before times L, the four values r, g, b and 1 times that power: term `4 p + k` is the k-th
   of (r, g, b, 1) times L to the power p. Row `y * 256 + x` of A, 16 halves.
3. **The looks.** B's element (term, 4 x look + channel) is at `term * 16 + 4 * look + channel`, row-major, as the
   shader reads it. Every element is 0 but the README's table: a function fills a 256-float array from it.
4. **Halves.** `FloatToSmallFloat(value, 5, 10, true)` ([Lesson 49](lesson:49#step-10), Step 10) gives a half's 16
   bits, rounded to the nearest, in a `uint32_t`: the app keeps the low 16 in a `uint16_t`.
5. **The buffers.** `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) makes a host-visible buffer holding the data
   given, usage storage here: A, 2 MiB, and B, 512 bytes. C, 65,536 rows of 16 floats, 4 MiB, is written and read only
   by the GPU: a `BufferBuilder` with storage usage, and no data.

@figure product

@plan
1. `Grade.hpp`: a private `MakeMatrices()`; three optional `FRG::Resources::Buffer` members: the features (A), the
   looks (B), the graded colours (C).
2. `Grade.cpp`, in the unnamed namespace: `kSide` 256, `kRows` 256 x 256; the README's `Rgb`, `Mix`, `Sky` and `Scene`;
   `Looks()`, returning a `std::array` of 256 floats, all 0 but the README's weights at term x 16 + 4 x look + channel;
   `Half()`, a float to the `uint16_t` of `FloatToSmallFloat()` with `5u`, `10u` and `true`.
3. In `Setup`, a third step, `"matrices"`, returning `MakeMatrices()`.
4. `MakeMatrices`: a vector of `kRows` x 16 `uint16_t`; for each pixel, its colour from `Scene()`, its L, and its
   row of 16 terms as halves, term p x 4 + k, the power of L starting at 1 and multiplied by L after each p.
5. A vector of 256 `uint16_t`: the halves of `Looks()`.
6. `HostBuffer()` of each vector, usage `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`, named `"features"` and `"looks"`, moved
   into its member; on an error, return it.
7. C: a `BufferBuilder`, its size `kRows` x 16 x the size of a float, storage usage, named `"graded"`, built and moved
   into its member; return what that gives.

@rules
the scene exactly as the README's code | the checks read pixels of it: as shot, pixel (20, 20) is the scene's (0.074, 0.107, 0.318) as halves, 19, 27, 81.
halves with 5 exponent and 10 fraction bits | `float16_t` in the shader is that [[layout]]. Measured, made with 8 and 7: every one of the six picture checks fails (run a07).
term `4 p + k`, the power of L multiplied after each p | the looks' weights are given for that order. Measured: the terms channel by channel, `4 k + p`, all six fail (run a13); the powers never raised, every term the plain colour, the four checks of the three looks that use L fail (run a14).
B's element (term, 4 x look + channel) at `term * 16 + 4 * look + channel` | the shader reads B row-major, a row a term. Measured, the columns numbered 4 x channel + look: all six fail (run a15).
C's buffer: 65,536 x 16 floats, storage usage | the product writes every element of it, and `show.comp` reads it.

@checks Still stage 5's six fail: the matrices exist, and nothing multiplies them yet.

@hint
`Formats::FloatToSmallFloat` is in `Formats/Formats.hpp`. A `std::span<const uint16_t>` of each vector is what
`HostBuffer`'s template takes. The trap: the powers of L, not the powers of the channel: r times L squared, not r
squared.

@pseudo
Looks(): b = 256 zeros
    set(term, look, channel, w): b[term * 16 + look * 4 + channel] = w
    every look: set(3, look, 3, 1)                       (alpha)
    look 0: set(c, 0, c, 1) for c in r, g, b
    look 1: set(c, 1, c, 1); set(3, 1, c, teal[c]);
            set(7, 1, c, orange[c] - teal[c])
    look 2: set(3, 2, c, lift[c]); set(c, 2, c, gain[c]);
            set(8 + c, 2, c, -0.15)
    look 3: set(11, 3, c, 3 tint[c]); set(15, 3, c, -2 tint[c])
Half(v): return FloatToSmallFloat(v, 5, 10, true) as 16 bits

MakeMatrices:
    a = kRows * 16 halves
    for each pixel (x, y): c = Scene(x, y)
        l = 0.2126 c.r + 0.7152 c.g + 0.0722 c.b
        power = 1
        for p in 0..3: for k in 0..3:
            a[(y*256 + x)*16 + p*4 + k] = Half((r, g, b, 1)[k] * power)
            (after each p: power *= l)
    b = Half of each of Looks()
    features_ = HostBuffer(a, STORAGE, "features")
    looks_    = HostBuffer(b, STORAGE, "looks")
    graded_   = BufferBuilder: kRows * 16 * 4 bytes, STORAGE, "graded"

@mine

@seen The same dusk: the matrices are made, and nothing multiplies them yet.

## Step 10 · App A: the emulated path, a subgroup a tile {think}

@job
`Grade.hpp` and `Grade.cpp` again, and the emulated path's shader, `Shaders/grade.comp`. Two more steps of `Setup`:
`"subgroups"` asks the GPU about its subgroups and works out how many groups the product needs; `"multiply"` makes the
product's set and its pipeline, from `grade_coop.comp` on the real path and `grade.comp` on the emulated one. Each frame
then dispatches the product. `grade.comp` does what `grade_coop.comp` does, a tile a subgroup, with no cooperative
matrices: the subgroup's lanes share the tile's 256 elements out. A GPU whose subgroups are not usable here ends the run
with a sentence.

@idea
1. **The subgroups.** `VkPhysicalDeviceSubgroupProperties` and `VkPhysicalDeviceSubgroupSizeControlProperties`, chained
   with `LinkExtensionStructs` ([Lesson 06](lesson:6#step-14), Step 14) behind a `VkPhysicalDeviceProperties2`: which
   stages have subgroups ([Lesson 19](lesson:19#step-2), Step 2), and the smallest and largest size the GPU may give
   them. Compute must be there, and the largest at most 64, so that a group of 64 is a multiple of every size it may
   get (Step 3).
2. **The groups.** A group of 64 holds at least 64 / `maxSubgroupSize` subgroups, a tile each: 4,096 tiles over that
   many. On the course's GPU, 8 lanes, 512 groups; on yours, at most 64 lanes, 4,096 groups, where any subgroup past the
   last tile returns.
3. **The set and the pipeline.** One set of three storage buffers, A, B and C, at bindings 0, 1 and 2, for the compute
   stage; the pipeline from the path's shader, with the stage flag `REQUIRE_FULL_SUBGROUPS`
   ([Lesson 55](lesson:55#step-12), Step 12, `AddStageFlags`).
4. **Why full subgroups.** [Lesson 19](lesson:19#step-4), Step 4 found subgroups with fewer lanes than their size.
   `grade.comp` shares a tile out by `gl_SubgroupSize`: lane i takes elements i, i + S, i + 2S. If a lane were missing,
   its elements would never be computed. With the flag, every subgroup is full: S lanes are really there.
5. **The lanes.** Element e of the tile is row `16 tile + e / 16`, column `e % 16`: the sum of 16 products of halves,
   A's (row, k) times B's (k, column), each converted to `float`, summed in `float`. The loop starts at
   `gl_SubgroupInvocationID` and steps by `gl_SubgroupSize`: read from the GPU, never written in.
6. **The dispatch.** Each frame, before anything else: bind the pipeline and the set, dispatch the groups. Nothing
   reads C yet.

@figure lanes

@plan
1. `Grade.hpp`: private `AskSubgroups()` and `MakeMultiply()`; members: the widest subgroup (`uint32_t`), a descriptor
   allocator, the product's set layout, its set, its pipeline (each optional, but the set a `VkDescriptorSet`), and the
   group count.
2. `Grade.cpp`: `kTiles` 4,096 and `kGroup` 64; in `Setup`, after `"matrices"`, the steps `"subgroups"` and
   `"multiply"`.
3. `AskSubgroups`: the two properties structures linked behind a `VkPhysicalDeviceProperties2`, filled by
   `vkGetPhysicalDeviceProperties2()`. If compute is not in `supportedStages`, fail with `NotSupported`, "this GPU has
   no subgroups in compute shaders"; if `maxSubgroupSize` is over `kGroup`, fail with a sentence that names it.
4. Keep `maxSubgroupSize`; the groups: `kTiles` over (`kGroup` over it). Log "subgroups: ", the size, the smallest and
   largest, and the groups.
5. `MakeMultiply`: a `DescriptorSetLayoutBuilder` with bindings 0, 1 and 2, `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`, compute
   stage; a `DescriptorAllocatorBuilder` for 2 sets of 3 storage buffers and 1 storage image (Step 11's set too); one
   set; `DescriptorWriter` with the three buffers, each whole.
6. The pipeline: `ComputePipelineBuilder`, its shader `ShaderPath()` of `"Shaders/grade_coop.comp"` when `real_`, else
   `"Shaders/grade.comp"`; `AddStageFlags()` of `VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT`; the set
   layout; built and moved into its member.
7. `ExecuteIteration`, after the begin: bind the pipeline, bind the set at `VK_PIPELINE_BIND_POINT_COMPUTE`,
   `vkCmdDispatch()` of the groups, 1, 1.
8. `grade.comp`: version 460; `GL_EXT_shader_explicit_arithmetic_types_float16`, `GL_EXT_shader_16bit_storage` and
   `GL_KHR_shader_subgroup_basic`, required; the same group size and buffers as `grade_coop.comp`.
9. Its `main`: the same tile and return; then for e from `gl_SubgroupInvocationID` while below `256u`, stepping by
   `gl_SubgroupSize`: the row and column, the sum of the 16 products, written to C's (row, column).

@rules
== The groups
compute among the subgroup stages, `maxSubgroupSize` at most 64 | Step 3: a group of 64 a multiple of every size; an app on a GPU with 128-wide subgroups would break `VUID-VkPipelineShaderStageCreateInfo-module-08987`. Checked only by reading it here: 8 lanes on this GPU.
4,096 / (64 / `maxSubgroupSize`) groups | the fewest subgroups a group holds, each a tile: enough tiles whatever size the GPU gives. Measured, a tile counted for each invocation, 64 groups: the picture below row 32 is never graded, and five of the six fail (run a04).
== The pipeline
`REQUIRE_FULL_SUBGROUPS` | only a full subgroup has `gl_SubgroupSize` lanes (Lesson 19, Step 4). Checked only by reading it: measured without the flag, all six pass (run a06), and by rule, not by luck: this shader is SPIR-V 1.6, for which Vulkan requires full subgroups when the group's x size is a multiple of the subgroup size, flag or no flag (Step 3). The flag says it in the app, and is what would hold it for a shader compiled as an older SPIR-V.
the shader from the path's file | Step 8's `real_`: the emulated shader on the course's GPU, the real one on yours.
== The lanes
the tile `gl_WorkGroupID.x * gl_NumSubgroups + gl_SubgroupID` | each subgroup its own. Measured, the tile from the group alone: every subgroup of a group grades the same tile, and five of the six fail (run a02).
lane i from `gl_SubgroupInvocationID`, stepping by `gl_SubgroupSize` | Lesson 19: the size read, never written in. Measured: stepping by 32, a size written in, three fail, lanes 8 to 31 not existing here (run a01); lanes numbered by `gl_LocalInvocationIndex`, which runs from 0 to 63 over the group, so that every subgroup but the first starts at 8 or later and never computes its tile's first elements: three fail (run a03).
element e: row `16 tile + e / 16`, column `e % 16`; B's element (k, column) at `k * 16 + column` | row-major, as Step 9 made them. Measured: B read transposed, all six fail (run a10); a tile's first row `tile`, not `16 tile`, all six (run a11).
A and B declared `float16_t` | they hold halves. Measured, declared `float`: all six fail (run a08).

@checks Still the six of stage 5 fail: C is computed, and nothing draws it yet.

@hint
The subgroup structures and the check are Lesson 62's App A's, Step 10, with a limit of 64. `LinkExtensionStructs`
is in `Devices/FeatureChain.hpp`, the set layout, the allocator and the writer in
`Descriptors/DescriptorSetLayout.hpp`, and `ComputePipelineBuilder` in `Pipelines/GraphicsPipelineBuilder.hpp`.
`gl_NumSubgroups` and
`gl_SubgroupID` come with `GL_KHR_shader_subgroup_basic`. The trap: `gl_SubgroupSize`, not 32 and not 64, which are
right only on some GPUs.

@pseudo
AskSubgroups:
    subgroups, sizes behind PROPERTIES_2; vkGetPhysicalDeviceProperties2
    if COMPUTE not in subgroups.supportedStages: fail "no subgroups ..."
    if sizes.maxSubgroupSize > 64: fail "... a group of 64 would not ..."
    maxSubgroupSize_ = sizes.maxSubgroupSize
    groups = 4096 / (64 / maxSubgroupSize_)
    log "subgroups: ..."

MakeMultiply:
    layout: bindings 0, 1, 2: STORAGE_BUFFER, COMPUTE
    allocator: 2 sets, 3 storage buffers, 1 storage image; one set
    write the set: 0 features, 1 looks, 2 graded
    pipeline: shader real_ ? grade_coop.comp : grade.comp
              + REQUIRE_FULL_SUBGROUPS, the layout

frame: bind; bind the set; vkCmdDispatch(groups, 1, 1)

grade.comp: 460, three extensions, local size 64, A B C
main:
    tile = gl_WorkGroupID.x * gl_NumSubgroups + gl_SubgroupID
    if tile >= 4096: return
    for e = gl_SubgroupInvocationID; e < 256; e += gl_SubgroupSize:
        row = tile * 16 + e / 16; column = e % 16
        sum = the sum over k < 16 of
              float(A[row * 16 + k]) * float(B[k * 16 + column])
        C[row * 16 + column] = sum

@mine

@seen Still dusk: C is graded every frame, and nothing draws it yet.

## Step 11 · App A: the picture {quick}

@job
`Grade.hpp` and `Grade.cpp` again, and `Shaders/show.comp`: a last step of `Setup`, `"picture"`, makes an image of the
app's own and the set and pipeline that write it; each frame, after the product, a barrier, the picture, and the
picture blitted onto the target, in place of Step 7's dusk.

@idea
1. **A picture of its own.** 512 x 512, `R8G8B8A8_UNORM`, usage storage (the shader writes it) and transfer source (the
   blit reads it): the target with `--window` is a swapchain image with no storage usage.
2. **`show.comp`.** One invocation a pixel, groups of 16 x 16: pixel (x, y) is look `x / 256 + 2 (y / 256)` of the
   scene's pixel `(x % 256, y % 256)`: row `(y % 256) * 256 + x % 256` of C, its four columns from `4 look`, clamped to 0
   to 1 and stored.
3. **The barrier between.** The product writes C; `show.comp` reads it. `RecordMemoryBarrier`
   ([Lesson 26](lesson:26#step-25), Step 25) makes the reads wait for the writes: compute shader, storage write, to
   compute shader, storage read.
4. **The picture onto the target.** The picture from `UNDEFINED` to `GENERAL`, `show.comp`, then to
   `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`, the blit, nearest, to the target's
   size, and the target to its `FinalLayout()`.

@plan
1. `Grade.hpp`: a private `MakePicture()`; members: the picture, an optional `FRG::Resources::Image`; the show set
   layout, its set, its pipeline.
2. `Grade.cpp`: `kPicture` 512; in `Setup`, a last step, `"picture"`.
3. `MakePicture`: an `ImageBuilder`, `kPicture` by `kPicture`, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer-source
   usage, named `"picture"`; a set layout of binding 0, a storage buffer, and binding 1, `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`,
   both compute; a set from Step 10's allocator, written with C and the picture's view in `VK_IMAGE_LAYOUT_GENERAL`;
   a pipeline from `"Shaders/show.comp"`.
4. `ExecuteIteration`: after the dispatch, `RecordMemoryBarrier()` from `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and
   `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to the same stage and `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`.
5. The picture to `GENERAL`; bind and dispatch `show.comp`, 32 by 32 groups; the picture to
   `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`.
6. In place of the clear: the target to `TRANSFER_DST_OPTIMAL`; `vkCmdBlitImage()` of the whole picture to the whole
   target, `VK_FILTER_NEAREST`; the target to its `FinalLayout()`.
7. `show.comp`: version 460, local size 16 by 16; binding 0, C, `readonly`; binding 1, the picture, `rgba8`,
   a `writeonly` `image2D`; its `main` as idea 2.

@rules
the barrier from the product's writes to `show.comp`'s reads | measured without it: synchronization validation reports a read-after-write hazard on C, and stage 4 stops (run a16).
the picture's own image, storage and transfer-source usage, blitted | the swapchain's image has no storage usage (Lesson 37, Step 16). The picture's layouts: `GENERAL` while the shader writes it, `TRANSFER_SRC_OPTIMAL` for the blit.
look `x / 256 + 2 (y / 256)`, columns from `4 look` | the checks read look 1 top right, 2 bottom left, 3 bottom right, as the README says.

@checks
- As shot: the sky arrives as halves, unchanged
- Every subgroup grades its own tile, every lane its share
- Teal and orange: the hills' shadows turn teal
- Teal and orange: the glow turns orange
- Faded film: the blacks are lifted
- Noir: the S-curve of the light, a cold grey

@hint
This is Lesson 57's App A's frame, Step 16, with a buffer in place of the sky. `imageStore` takes an `ivec2`. The trap:
the barrier between the two dispatches; nothing else orders them.

@pseudo
MakePicture:
    picture_ = ImageBuilder: 512 x 512, R8G8B8A8_UNORM,
               STORAGE | TRANSFER_SRC
    layout: 0 STORAGE_BUFFER, 1 STORAGE_IMAGE, COMPUTE; a set:
        0 graded, 1 the picture's view in GENERAL
    show_ = ComputePipelineBuilder: "Shaders/show.comp", the layout

frame, after the product:
    RecordMemoryBarrier(COMPUTE, STORAGE_WRITE -> COMPUTE, STORAGE_READ)
    picture: UNDEFINED -> GENERAL; bind show_, its set
    vkCmdDispatch(32, 32, 1); picture: GENERAL -> TRANSFER_SRC
    target: UNDEFINED -> TRANSFER_DST; blit, nearest, to its size
    target: TRANSFER_DST -> FinalLayout()

show.comp main:
    p = gl_GlobalInvocationID.xy
    look = p.x / 256 + 2 * (p.y / 256)
    row = (p.y % 256) * 256 + p.x % 256; first = row * 16 + look * 4
    imageStore(picture, p, clamp(C[first .. first + 3], 0, 1))

@mine

@seen All five stages, six of six: the four looks.

## Step 12 · App B: the app, and its device {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Upscaler.hpp` and `Upscaler.cpp`. The class
`Apps::Upscaler` makes a device that runs compute shaders and keeps halves in buffers and in shared memory, with
cooperative matrices where the GPU offers them; each frame, it clears the target to the truth's background grey and
leaves it as the framework expects. A GPU without the two required features is not chosen; a device that cannot be made
comes back from `Setup` as an error.

@idea
1. **The class, and one line of `main`.** As App A's, Step 7: `FRG::Framework::Run<Apps::Upscaler>`.
2. **Halves everywhere, required.** `storageBuffer16BitAccess`, for the [[layers]]' halves in buffers, and `shaderFloat16`:
   both paths keep the inputs and the hidden [[layer]] as `float16_t` values in shared memory, which is more than storage:
   a `float16_t` variable outside a buffer makes the shader declare the capability `Float16` (Step 4's output, for
   `upscale.comp`).
3. **The real path's, optional.** The extension, `cooperativeMatrix` and `vulkanMemoryModel`, as in App A: Step 17
   reads them.
4. **The frame.** The target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`, cleared to (0.12, 0.12, 0.12), then to its
   `FinalLayout()`; one `Submit`. Step 15 replaces the clear.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Upscaler.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Upscaler`.
2. `Upscaler.hpp`: the class `Upscaler`, final, in `Apps`, derived from `FRG::Framework::App`: a constructor, `Setup`,
   `ExecuteIteration`.
3. `Upscaler.cpp`: the constructor passes `"Upscaler"` and a one-line brief to `App`.
4. `Setup`: `RunSteps` of one step, `"device"`: a `DeviceFeatureSet`, `ComputeOperations()`; `Require()` of
   `storageBuffer16BitAccess` (1.1) and `shaderFloat16` (1.2); `OptionalExtension()` of the cooperative matrix
   extension; `Optional()` of `cooperativeMatrix` and of `vulkanMemoryModel` (1.2); `CreateDevice` of the set, moved in.
5. `ExecuteIteration`: begin; the target to `TRANSFER_DST_OPTIMAL`; `vkCmdClearColorImage()` to `0.12f`, `0.12f`,
   `0.12f`, `1.f`; the target to `FinalLayout()`; end; return what `Submit` returns.

@rules
the class `Apps::Upscaler` in `Source/Upscaler.hpp` and `Source/Upscaler.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` (stage 2), and the README asks for these names.
`shaderFloat16` required | halves in shared memory and in arithmetic declare `Float16`. Measured, left out: at `upscale.comp`'s module the layer reports "SPIR-V Capability Float16 was declared, but one of the following requirements is required (VkPhysicalDeviceVulkan12Features::shaderFloat16 OR VK_AMD_gpu_shader_half_float)"; the run ends as failed with 1 validation error, and stage 4 stops (run b14).
`storageBuffer16BitAccess` required | the [[layers]] are halves in buffers: App A's run a09 measured the same rule.
the target's layouts, and one `Submit` | as App A's Step 7.

@checks Stage 3 first looks for `Source/Shaders/upscale.comp`, which Step 14 writes.

@hint
App A's Step 7 with two features changed. The trap, as there: the feature set is moved into `CreateDevice`, not copied.

@pseudo
main(argc, argv): return Run<Apps::Upscaler>(argc, argv)

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet
              features.ComputeOperations()
                  .Require(Vulkan11 storageBuffer16BitAccess)
                  .Require(Vulkan12 shaderFloat16)
                  .OptionalExtension(VK_KHR_cooperative_matrix)
                  .Optional(cooperativeMatrix)
                  .Optional(Vulkan12 vulkanMemoryModel)
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    begin; target UNDEFINED -> TRANSFER_DST
    clear to (0.12, 0.12, 0.12, 1); target -> FinalLayout()
    end; return frame.Submit(cb)

@mine

@seen The framework and the app build. Stage 3 needs `Shaders/upscale.comp`, Step 14's.

## Step 13 · App B: the truth, the input and the weights {think}

@job
`Upscaler.hpp` and `Upscaler.cpp` again, and `Weights.hpp`: a second step of `Setup`, `"data"`. It makes the truth on
the CPU (the README's code), the input from it, and six buffers: the input, the truth, the two [[layers]], the upscaled
picture and the errors, the last two zeros for the GPU to fill. A buffer that cannot be made comes back as its error.

@idea
1. **The truth.** The README's `Cover` and `Truth`, copied: 256 x 256 grey values, a ring, a disc, a diamond and a patch
   of stripes, each edge spread over one pixel, as a picture of hard shapes is when it is drawn well.
2. **The input: what a camera four times coarser would see.** Pixel (x, y) of the 64 x 64 input is the mean of the
   truth's 4 x 4 block from (4x, 4y): every truth pixel adds a sixteenth of itself to the input pixel (x / 4, y / 4).
3. **The weights, given.** `Weights.hpp`, copied from the README: `kLayer1` and `kLayer2`, 256 halves each, row-major,
   row the input (or the hidden unit), column the hidden unit (or the output). They were learned by a maintainer's
   program from random shapes like these (`renders/train153.py`): the app only uses them.
4. **The buffers.** `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19), usage storage, for all six: the input
   (4,096 floats), the truth (65,536), the [[layers]] (256 halves each, straight from the arrays), the upscaled picture
   (4,096 rows of 16 floats, zeros) and the errors (64 pairs, zeros). Result's `&&` ([Lesson 10](lesson:10#step-35),
   Step 35) chains the six `MoveInto`s: the first error stops the rest.

@plan
1. `Upscaler.hpp`: a private `MakeData()`; six optional `FRG::Resources::Buffer` members: the input, the truth, [[layer]] 1,
   [[layer]] 2, the upscaled picture, the errors.
2. `Weights.hpp`: as the README gives it.
3. `Upscaler.cpp`: include `Weights.hpp`; in the unnamed namespace, `kLow` 64 and `kHigh` 256; the README's `Cover` and
   `Truth`.
4. In `Setup`, a second step, `"data"`, returning `MakeData()`.
5. `MakeData`: a vector of 65,536 floats for the truth and one of 4,096 zeros for the input; for each truth pixel
   (x, y), its value from `Truth()`, and a sixteenth of it added to input pixel (x / 4, y / 4).
6. A vector of 128 zeros (the errors) and one of 65,536 (the upscaled picture).
7. Return the six `HostBuffer()` calls, each with `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT` and a name, each `MoveInto()`
   its member, joined by a logical and, so that the first error stops the rest.

@rules
the truth exactly as the README's code; the input the mean of each 4 x 4 block | the checks read the network's pixels, which are made from the input: the ring's edge, 221, and a stripe's, 84.
the [[layers]]' halves as given, row-major | the shader reads row k of [[layer]] 1 as input k. Measured, [[layer]] 1 read transposed: the ring's edge and the stripes fail (run b06); the [[layers]] in the other order, the same two (run b07). The bars do not see them: a worse network draws a longer bar, and the checks read pixels that a longer bar still lights.
the upscaled picture and the errors made with zeros | the shader writes all of both each frame; zeros are what `show.comp` would draw before.

@checks Still stage 3: `upscale.comp` is Step 14's.

@hint
`std::span<const uint16_t>(kLayer1)` is a span of the given array. The trap: the input pixel is `y / 4` and `x / 4`,
whole-number division, and each truth pixel adds a sixteenth, not the whole.

@pseudo
MakeData:
    truth = 65536 floats; low = 4096 zeros
    for each (x, y) below 256:
        truth[y * 256 + x] = Truth(x, y)
        low[(y / 4) * 64 + x / 4] += Truth(x, y) / 16
    errors = 128 zeros; upscaled = 65536 zeros
    return HostBuffer(low, STORAGE, "low").MoveInto(low_)
        && HostBuffer(truth, ...).MoveInto(truth_)
        && HostBuffer(kLayer1, ...).MoveInto(layer1_)
        && HostBuffer(kLayer2, ...).MoveInto(layer2_)
        && HostBuffer(upscaled, ...).MoveInto(upscaled_)
        && HostBuffer(errors, ...).MoveInto(errors_)

@mine

@seen Still stage 3.

## Step 14 · App B: two layers, through shared memory {think}

@job
`Upscaler.hpp` and `Upscaler.cpp` again, and `Shaders/upscale.comp`: a step of `Setup`, `"upscale"`, makes the set and
the pipeline; each frame dispatches 64 groups, one a row of the input. In each group the shader gathers the row's 64
neighbourhoods, runs both [[layers]], and writes each pixel's 4 x 4 block to the upscaled picture. Nothing draws it yet.

@idea
1. **A row, a group.** Local size 64, one invocation a pixel; 64 groups for 64 rows. Each [[layer]]'s product for the row
   is 64 x 16 times 16 x 16.
2. **The inputs, in shared memory.** Each invocation gathers its own pixel's 16 inputs, offsets -1 to 2 clamped to the
   picture, as halves, into its row of a shared `float16_t inputs[64 * 16]` ([Lesson 57](lesson:57#step-1), Step 1:
   memory the group shares).
3. **The products, shared out.** Invocation i computes the elements i, i + 64, ..., i + 960 of each product: rows of 16
   different pixels, whose inputs other invocations gathered. It is how a cooperative matrix's elements are spread over
   lanes that did not load them, done by hand, and it is why the products need shared memory at all.
4. **A [[barrier]] after each write.** `barrier()` ([Lesson 57](lesson:57#step-3), Step 3) after the inputs, after the
   hidden [[layer]], after the outputs: no invocation reads a row until all 64 have written theirs. Each is at the top of
   `main`, where every invocation reaches it.
5. **[[Layer]] 1 and the ReLU.** Element (r, j) of the hidden [[layer]] is `max` of the sum over k of input (r, k) times [[layer]]
   1's (k, j), and 0, rounded to a half: what [[layer]] 2's matrix hardware will take on the real path.
6. **[[Layer]] 2, and the blocks.** Element (r, s) of a shared `float outputs[64 * 16]` is the sum over j of hidden (r, j)
   times [[layer]] 2's (j, s). Then each invocation copies its own row, its pixel's 16 outputs, to the upscaled picture.

@figure network

@plan
1. `Upscaler.hpp`: a private `MakeUpscale()`; a descriptor allocator, the upscale set layout, its set, its pipeline.
2. `Upscaler.cpp`: in `Setup`, a step `"upscale"`. `MakeUpscale`: a set layout of six storage buffers, bindings 0 to 5,
   compute; an allocator for 2 sets of 6 storage buffers and 1 storage image; one set, written with the input, the
   truth, [[layer]] 1, [[layer]] 2, the upscaled picture and the errors, in that order; a pipeline from `"Shaders/upscale.comp"`.
3. `ExecuteIteration`, after the begin: bind the pipeline and the set; `vkCmdDispatch()` of `kLow`, 1, 1.
4. `upscale.comp`: version 460; `GL_EXT_shader_explicit_arithmetic_types_float16` and `GL_EXT_shader_16bit_storage`,
   required; local size 64; the input (binding 0, `float`), the [[layers]] (2 and 3, `float16_t`), the upscaled picture (4,
   `float`, `writeonly`); shared `inputs` and `hidden` (`float16_t`, 64 x 16) and `outputs` (`float`, 64 x 16).
5. Its `main`: i is `gl_LocalInvocationID.x`, the row `gl_WorkGroupID.x`. For each k below 16: x is i plus k mod 4,
   less 1, and y the row plus k / 4, less 1, each clamped to 0 and 63; input (i, k) is the half of that input pixel.
   `barrier()`.
6. For e from i below `1024u`, stepping by `64u`: r is e / 16 and j e mod 16; the sum over k of the `float` of input
   (r, k) times the `float` of [[layer]] 1's (k, j); hidden e is the half of `max()` of it and `0.0`. `barrier()`.
7. The same loop for [[layer]] 2, from `hidden` and [[layer]] 2, into `outputs` as `float`. `barrier()`.
8. For each s below 16: the upscaled picture's element (row x 64 + i) x 16 + s is output (i, s).

@rules
== The group
local size 64, 64 groups, a group a row | a product of 64 x 16 by 16 x 16 a group: four tiles of 16, which Step 17's real path shares out by subgroup.
inputs offsets -1 to 2, clamped, row by row, as halves into row i | the network was trained on exactly these 16 (`renders/train153.py`). Measured, written column by column (`inputs[k * 64 + i]`) and read row by row: the ring's edge and the stripes fail (run b04).
== Shared memory and `barrier()`
a `barrier()` after the inputs, after the hidden [[layer]] and after the outputs, where all 64 reach it | each product reads rows that other invocations wrote. Measured: no `barrier()` at all, stage 3 stops on "The rows in shared memory are whole before anyone reads them" (run b03). Without only the second, the ring's edge fails (run b02). Without only the first, all five pass here (run b01): the gathering and [[layer]] 1 came out in order on this GPU, which nothing promises without the `barrier()`; that one is checked only by reading it, and by stage 3 when no `barrier()` is there at all.
== The [[layers]]
hidden (r, j) = max(sum over k of input (r, k) x [[layer]] 1 (k, j), 0), as a half | the ReLU, and the half [[layer]] 2 takes on the real path. Measured without the ReLU: the stripes fail, pixel (303, 190) 156 for 84: the edge stays soft (run b05).
[[layer]] 1 (k, j) at `k * 16 + j`, [[layer]] 2 (j, s) at `j * 16 + s` | Step 13: row-major, as given. Runs b06 and b07 (Step 13).
output (i, s) to element (row x 64 + i) x 16 + s of the upscaled picture | `show.comp` reads pixel (x, y)'s block there, Step 15.

@checks
- The rows in shared memory are whole before anyone reads them

@hint
Lesson 57's App A tile (Step 14) was gathered the same way, every invocation its share, then one `barrier()`. `clamp` takes
an `int`: work in `int` and convert once. The trap: `hidden[e]` and `outputs[e]` are written at e, but read at
`r * 16 + k`: other invocations' elements.

@pseudo
upscale.comp: 460, two extensions, local size 64
    bindings: 0 low, 2 w1, 3 w2 (halves), 4 up (writeonly)
    shared half inputs[1024], hidden[1024]; shared float outputs[1024]
main:
    i = local id .x; row = group id .x
    for k < 16:
        x = clamp(i + k % 4 - 1, 0, 63); y = clamp(row + k / 4 - 1, 0, 63)
        inputs[i * 16 + k] = half(low[y * 64 + x])
    barrier()
    for e = i; e < 1024; e += 64:
        r = e / 16; j = e % 16
        hidden[e] = half(max(sum over k of inputs[r*16+k] * w1[k*16+j], 0))
    barrier()
    for e = i; e < 1024; e += 64:
        outputs[e] = sum over k of hidden[r*16+k] * w2[k*16+j]
    barrier()
    for s < 16: up[(row * 64 + i) * 16 + s] = outputs[i * 16 + s]

@mine

@seen Stage 3's check passes, and the app runs; stage 5's five fail: the target is still the grey of Step 12, 31 of 255.

## Step 15 · App B: the picture {quick}

@job
`Upscaler.hpp` and `Upscaler.cpp` again, and `Shaders/show.comp`: a step of `Setup`, `"picture"`, makes the picture and
its set and pipeline; each frame, after the network, a barrier, the picture, and the blit onto the target, in place of
Step 12's grey. Three panels for now: the input, the network's, the truth; the errors' panel stays dark until Step 16.

@idea
1. **The picture.** As App A's, Step 11: 512 x 512 of the app's own, storage and transfer source.
2. **Three panels.** Pixel (x, y), and q = (x % 256, y % 256): top left, the input pixel `(q.x / 4, q.y / 4)`, each
   drawn 4 x 4; top right, the upscaled picture's block of that pixel, element `(q.y % 4) * 4 + q.x % 4`; bottom left,
   the truth at q. Grey: the value in red, green and blue, alpha 1.
3. **The barrier.** The network writes the upscaled picture (and, from Step 16, the errors); `show.comp` reads them: compute storage
   write to compute storage read, as App A's.

@plan
1. `Upscaler.hpp`: a private `MakePicture()`; the picture; the show set layout, its set, its pipeline.
2. `Upscaler.cpp`: `kPicture` 512; a step `"picture"`. `MakePicture`: the image as App A's; a set layout of bindings 0
   to 3, storage buffers, and 4, a storage image, compute; a set written with the input, the truth, the upscaled
   picture, the errors and the picture's view in `GENERAL`; a pipeline from `"Shaders/show.comp"`.
3. `ExecuteIteration`: after the network, the barrier; the picture to `GENERAL`, `show.comp`, 32 by 32 groups, the
   picture to `TRANSFER_SRC_OPTIMAL`; in place of the clear, the target to `TRANSFER_DST_OPTIMAL`, the blit, the target
   to `FinalLayout()`.
4. `show.comp`: version 460, local size 16 by 16; bindings 0 to 2 (`readonly`), 4 the picture (`rgba8`, a `writeonly`
   `image2D`); the three panels as idea 2, the fourth the background (0.06, 0.07, 0.1).

@rules
the panels: top left the input, top right the network's, bottom left the truth | the checks read the network's at (282, 80) and (303, 190), as the README says.
the barrier from the network's writes to `show.comp`'s reads | App A's run a16 measured the same barrier left out: a read-after-write hazard, stage 4.

@checks
- The network sharpens the ring's edge
- The stripes come back from their averages

@hint
App A's Step 11, with five bindings. The trap: the block's element is the row within the block times 4, plus the
column: `(q.y % 4) * 4 + q.x % 4`.

@pseudo
show.comp main:
    p = gl_GlobalInvocationID.xy; q = p % 256
    if p.y < 256:
        p.x < 256: c = low[(q.y / 4) * 64 + q.x / 4]
        else:      c = up[((q.y / 4) * 64 + q.x / 4) * 16
                          + (q.y % 4) * 4 + q.x % 4]
    else if p.x < 256: c = truth[q.y * 256 + q.x]
    else: c = the background
    imageStore(picture, p, (clamp(c, 0, 1), 1))

@mine

@seen The network's two checks pass. The three bars' fail: the errors' panel is dark until Step 16.

## Step 16 · App B: the errors, added up by a tree {think}

@job
`upscale.comp` and `show.comp` again. Each invocation now measures its block against the truth: its 16 squared errors,
the network's and the nearest pixel's, as a pair. A tree in shared memory adds the group's 64 pairs into one, the row's,
which invocation 0 writes. `show.comp` draws a bar for each row and each of the two, and below them the same over the
whole picture, adding the 64 rows' pairs: the second level of the sum.

@idea
1. **What is measured.** For output s of invocation i's block, the truth pixel `(4 i + s % 4, 4 row + s / 4)`: the
   network's error is the output less it, the nearest pixel's the input pixel less it. Each squared, summed over the 16:
   a `vec2`.
2. **A tree** ([Lesson 58](lesson:58#step-2), Step 2). The 64 pairs into a shared `tree[64]`; `barrier()`; then the
   stride halves from 32 to 1: invocations below the stride add `tree[i + stride]` into `tree[i]`, and after every step a
   `barrier()` ([Lesson 58](lesson:58#step-3), Step 3), outside the `if`, so that every invocation reaches it. Six steps;
   `tree[0]` holds the row's pair, and invocation 0 writes it.
3. **The second level** ([Lesson 58](lesson:58#step-6), Step 6). The 64 rows' pairs are added once more, in `show.comp`,
   by every invocation that draws the whole picture's bars: 64 reads each, a few thousand pixels, little enough here.
4. **The bars.** A bar is lit from the panel's left edge while x is below 1,000 times the square root of the sum over
   its pixels: the root-mean-square error, 1,000 pixels a unit. A row's 1,024 pixels, the whole picture's 65,536.

@figure tree

@plan
1. `upscale.comp`: bindings 1, the truth, and 5, the errors (`vec2`, `writeonly`); a shared array of 64 `vec2`, `tree`.
2. In place of the copy: a `vec2` error, 0; for each s below 16, the output v, written to the upscaled picture as
   before; t, the truth's element (row x 4 + s / 4) x 256 + i x 4 + s mod 4; the error plus the pair (v less t, squared; the
   input pixel less t, squared).
3. Tree i is the error; `barrier()`. For the stride from `32u` while above 0, halved each time: if i is below it, tree i
   plus tree i + stride; then `barrier()`.
4. If i is 0: the errors' element `row` is tree 0.
5. `show.comp`: binding 3, the errors; the colours amber (1.0, 0.6, 0.15) and cyan (0.2, 0.85, 1.0); a function `Bar()`
   of x, a sum, a count and a colour: the colour when x is below 1,000 times `sqrt()` of the sum over the count, else
   the background.
6. In the bottom-right panel: below line 192, the row q.y / 3; line 3r the nearest pixel's bar (the pair's second,
   1,024), 3r + 1 the network's (its first), 3r + 2 the background. From 192: the 64 pairs added; lines 200 to 223 the
   nearest pixel's bar over 65,536, 230 to 253 the network's, the rest background.

@rules
== The tree
each step's `barrier()` outside the `if`, reached by every invocation | every invocation of the group must reach the same `barrier()`: "behavior is undefined unless all invocations within Execution execute the same dynamic instance of this instruction" (the rule Lesson 57, Step 3 quoted, and Lesson 58, Step 3 applied to the tree). Measured: no `barrier()` between the steps, row 8 and both whole-picture bars fail (run b09); the `barrier()` inside the `if`, the same three fail here (run b12), though Lesson 58's App A passed with that mistake (its run a03): undefined behaviour, which one tree on one GPU happened to survive.
the stride from 32 down to 1 | 64 pairs need six halvings. Measured, starting at 16: half the pairs never added, row 8 and both whole-picture bars fail (run b08).
invocation 0 writes `tree[0]`, after the last `barrier()` | Measured, writing its own pair instead: the same three fail (run b10).
== The second level and the bars
the whole picture's sums over all 64 rows | measured over 32: both whole-picture bars fail (run b11).
a bar to 1,000 x the square root of the sum over the count | the checks read row 8's network bar at its pixel 60, and the whole picture's two bars at their pixels 60 (0.065) and 105 (0.111), as the README says.

@checks
- Row 8's error is added up whole
- The network's error over the whole picture
- The nearest pixel's error over the whole picture

@hint
Lesson 58's App A tree, Step 12, with a `vec2` for a `uint` and `+` for `max`. The trap: the `if (i < stride)` guards
only the add; the `barrier()` after it is for everyone.

@pseudo
upscale.comp, step 4 on:
    error = vec2(0)
    for s < 16:
        v = outputs[i * 16 + s]; up[(row * 64 + i) * 16 + s] = v
        t = truth[(row * 4 + s / 4) * 256 + i * 4 + s % 4]
        error += ((v - t)^2, (low[row * 64 + i] - t)^2)
    tree[i] = error; barrier()
    for stride = 32; stride > 0; stride /= 2:
        if i < stride: tree[i] += tree[i + stride]
        barrier()
    if i == 0: rowError[row] = tree[0]

show.comp, the bottom-right panel:
    Bar(x, sum, count, colour): colour if x < 1000 sqrt(sum / count)
    q.y < 192: e = rowError[q.y / 3]
        q.y % 3 == 0: Bar(q.x, e.y, 1024, amber)
        q.y % 3 == 1: Bar(q.x, e.x, 1024, cyan); else background
    else: all = the sum of rowError[0..63]
        200 <= q.y < 224: Bar(q.x, all.y, 65536, amber)
        230 <= q.y < 254: Bar(q.x, all.x, 65536, cyan); else background

@mine

@seen All five stages, five of five.

## Step 17 · App B: the real path {think}

@job
`Upscaler.hpp` and `Upscaler.cpp` again, and `Shaders/upscale_coop.comp`. A step of `Setup`, `"path"`, compiles the
real shader on every GPU, asks the GPU, decides and logs, as App A's Step 8 does, with one more test: subgroups no wider
than the group. The option `--emulated` again. `"upscale"` then builds its pipeline from the path's shader.
`upscale_coop.comp` is `upscale.comp` with its two products done by cooperative matrices, a tile a subgroup, from
shared memory to shared memory.

@idea
1. **Asking, as App A.** Step 8's stations: the shader compiled first (`LoadShaderCode`), the option, the extension and
   features enabled (here `cooperativeMatrix` and `vulkanMemoryModel`; `shaderFloat16` is required), the stage, the
   shapes. The shapes are not logged here: App A logs them on the same GPU.
2. **One more test: the subgroups' width.** `VkPhysicalDeviceSubgroupSizeControlProperties`, chained behind the stage's
   structure: `maxSubgroupSize` at most 64, so that the group of 64 is a multiple of every subgroup size the GPU may
   give it (`VUID-VkPipelineShaderStageCreateInfo-module-08987`, Step 3).
3. **Four tiles, shared out by subgroup.** The row's 64 pixels are four tiles of 16 rows. A subgroup takes tile
   `gl_SubgroupID`, then steps by `gl_NumSubgroups` while below 4: one subgroup of 64 takes all four, two of 32 two each.
   The loop's count is the same for every lane of a subgroup, so each matrix is held by a whole subgroup.
4. **From shared memory, to shared memory.** A load takes its tile from `inputs` or `hidden`, from element `256 t`, and
   the [[layer]] from its buffer; the accumulator from 0; one `coopMatMulAdd`; the result stored into `outputs` at `256 t`,
   as floats. A cooperative matrix may be loaded from and stored to shared memory as from a buffer.
5. **The ReLU, between.** [[Layer]] 1's result is floats in `outputs`; after a `barrier()`, every invocation turns its elements
   e = i, i + 64, ... into halves in `hidden`, negatives cut to 0; a `barrier()`; then [[layer]] 2. The ReLU and the change to
   halves happen element by element, on what the subgroup stored, so the only shape the GPU must offer is the one App A
   uses.

@plan
1. `Upscaler.hpp`: a private `ChoosePath()`; `real_` and `emulated_`, false.
2. `Upscaler.cpp`: the option `"emulated"` in the constructor; a step `"path"` after `"data"`; in `MakeUpscale`, the
   shader `"Shaders/upscale_coop.comp"` when `real_`, else `"Shaders/upscale.comp"`.
3. `ChoosePath`: as App A's Step 8, with these changes: the shader `upscale_coop.comp`, logged as
   "upscale_coop.comp compiled: "; the features `cooperativeMatrix` and `vulkanMemoryModel`, reason "this GPU lacks
   cooperativeMatrix or vulkanMemoryModel"; a `VkPhysicalDeviceSubgroupSizeControlProperties` behind the stage's
   structure; no "offered: " lines; after the shape, `maxSubgroupSize` over 64 is the reason "this GPU's subgroups
   may be wider than a group of 64".
4. `upscale_coop.comp`: version 460; the five [[extensions]] of `grade_coop.comp`; `upscale.comp`'s bindings and shared
   arrays.
5. A function `Product()` of a `bool`, which [[layer]]: for t from `gl_SubgroupID` while below `4u`, stepping by
   `gl_NumSubgroups`: A's type loaded from `hidden` ([[layer]] 2) or `inputs` ([[layer]] 1) at t times `256u`, B's from `w2` or
   `w1` at `0u`, each stride `16u`, row-major; the accumulator from `0.0`; `coopMatMulAdd()`; `coopMatStore()` into
   `outputs` at t times `256u`, stride `16u`, row-major.
6. `main`: `upscale.comp`'s gathering and `barrier()`; `Product()` of false; `barrier()`; for e from i below `1024u`,
   stepping by `64u`, hidden e is the half of `max()` of output e and `0.0`; `barrier()`; `Product()` of true;
   `barrier()`; then `upscale.comp`'s step 4 and its tree, as they are.

@rules
`upscale_coop.comp` compiled on every GPU | measured, without `GL_KHR_memory_scope_semantics`: the compile fails in `"path"`, and stage 4 stops on the compiler's message (run b15).
the real path only when every test holds | measured, taken without asking: the layer reports the same two errors at the module as App A's run a12, the run ends as failed, and stage 4 stops (run b13).
`maxSubgroupSize` at most 64 | `VUID-VkPipelineShaderStageCreateInfo-module-08987` (Step 3). Checked only by reading it: the course's GPU stops at the extension.
four tiles from `gl_SubgroupID`, stepping by `gl_NumSubgroups` | every tile once, whatever the subgroups' size. Checked only by reading it: the real path does not run here.
the products from `inputs` and `hidden` at `256 t`, into `outputs` at `256 t`, stride 16, row-major; the ReLU between, through a `barrier()` | the same elements `upscale.comp` computes, in the same [[layout]]. Checked only by reading it here, and by the five checks on your GPU.

@checks All five still pass: on the course's GPU the emulated path runs, as before.

@hint
App A's `ChoosePath` is most of it. In the shader, a `coopMatLoad` takes a shared array as it takes a buffer's. The
trap: a `barrier()` inside `Product()`'s loop would be reached by some invocations and not others; the `barrier()` calls stay in
`main`, between the calls.

@pseudo
ChoosePath: App A's, with these changes:
    LoadShaderCode("Shaders/upscale_coop.comp"); log its words
    features: cooperativeMatrix, vulkanMemoryModel
    sizes: SUBGROUP_SIZE_CONTROL_PROPERTIES behind the stages' structure
    after the shape: if sizes.maxSubgroupSize > 64: why = "... wider ..."
MakeUpscale: shader real_ ? upscale_coop.comp : upscale.comp

upscale_coop.comp:
Product(second):
    for t = gl_SubgroupID; t < 4; t += gl_NumSubgroups:
        a: A type; w: B type; acc: accumulator type, from 0.0
        coopMatLoad(a, second ? hidden : inputs, t * 256, 16, row-major)
        coopMatLoad(w, second ? w2 : w1, 0, 16, row-major)
        acc = coopMatMulAdd(a, w, acc)
        coopMatStore(acc, outputs, t * 256, 16, row-major)
main:
    gather, barrier(); Product(false); barrier()
    for e = i; e < 1024; e += 64: hidden[e] = half(max(outputs[e], 0))
    barrier(); Product(true); barrier()
    the errors and the tree, as upscale.comp

@mine

@seen The same five of five: on the course's GPU the app takes the emulated path, as before, and now says so in its log.

# Run it

## Step 18 · Run it {quick}

```
REM Linux: ./RunApps.sh 153
RunApps.bat 153
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and the
course's reference framework in place of yours (What you see now, at each step), and there both apps take the
emulated path. Neither has run on Windows or on a GPU with cooperative matrices, and no window was opened: this machine
has no display.

**On your GPU**, the AMD Radeon RX 9070 XT, run `RunApps.bat 153`, then open each app's log,
`Apps\153a\Output\RunApps\Grade.log` and `Apps\153b\Output\RunApps\Upscaler.log`. What to expect there, from your GPU's
report (not run): App A's lines `offered: ...`, one a shape the driver lists, among them, if the expectation of Step 4
holds, `offered: 16 x 16 x 16, A fp16, B fp16, C fp32, result fp32, subgroup scope`; then
`path: real, cooperative matrices 16 x 16 x 16, fp16 x fp16 -> fp32, subgroup scope` in both logs; and
`subgroups: 64 lanes, between 32 and 64; 4096 groups of 64 for 4096 tiles` in App A's. Then every check should pass as
it does here: the checks were written for both paths (Step 4). If a log says `path: emulated`, the reason after it says
which test failed. If a check fails on the real path only, run that app again with `--emulated`
(`RunApps` passes no options of yours: run the program it built, `Apps\153a\Build\app.exe --emulated`, from the course's folder; its log and capture go to `Apps\153a\Output`, the framework's default) and compare the two
pictures: the difference is the real path's.

@box At work
Learned denoisers and upscalers run their convolutions this way, and so do neural texture compression and the small
networks some renderers use to cache lighting: each [[layer]] a matrix product of many pixels' features by a matrix of
weights, cut into tiles the matrix hardware takes. The extension began as NVIDIA's, `VK_NV_cooperative_matrix`, and
became the Khronos extension `VK_KHR_cooperative_matrix` in 2023. Each device lists its own shapes: code that asks
first, as these apps do, runs on any device that lists the shape it needs, and keeps a path for those that list none.
Which vendors' drivers offer it today was not checked here.
@end

# Where this shows up next

- [Lesson 154](lesson:154) is the capstone, whose warm-up is a matrix product with a mistake in it.
