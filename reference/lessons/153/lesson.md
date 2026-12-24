lesson: 153
title: Cooperative matrices from a shader
emoji: 🧮
kind: Shader
time: about three hours: ten minutes of warm-up, forty of reading with measurements, then eleven steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 152, about ten minutes. A colleague's per-pixel history says the noise is nothing. Before you
open a hint, say what the variance of 0.1, 0.5, 0.1, 0.5 and 0.3 is.

@fixit 152a

# Before you start

@outcome
Two apps on your framework whose work is a matrix product, sixteen rows at a time, and `RunApps` checks both. App A
grades a sunset four ways at once: each pixel's colour turned into 16 terms, each look a set of weights on them, the
whole grade one product. App B makes a picture four times larger with a tiny neural network: two [[layers]], each a
product, a ReLU between them, and its error against the truth added up on the GPU. On a GPU that offers **cooperative
matrices**, a whole subgroup multiplies a 16 x 16 tile with one shader instruction, `coopMatMulAdd`, which the matrix
hardware runs: the **real path**. On one that does not, the same products are shared out by hand: the **emulated
path**. Each app asks the GPU, takes the path it can, says which, and draws the same picture either way, so the same
checks judge both. The course's GPU (lavapipe, a software GPU) has {os|no cooperative matrices|cooperative matrices, but not in the shape these apps need}, so here the emulated
paths run (Step 4).

**Time:** about three hours. Ten minutes of warm-up, forty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A grade and a network, each a matrix product {background}

A colour grade turns each pixel's colour into another. Many grades can be written as a weighted sum. Take a handful of
numbers made from the colour, its **terms**: red, green, blue, 1, and the same times the pixel's light L, its square
and its cube. L is `0.2126 r + 0.7152 g + 0.0722 b`, how bright the colour looks. Give each output channel its own
weight for each term. Sixteen terms, and four looks of four channels each, sixteen outputs: one pixel's grade is a
row of 16 numbers times a 16 x 16 matrix of weights. Stack every pixel's row into a matrix A and the whole picture's
grade, every look at once, is one matrix product:

@figure product

One pixel, by numbers: App A's pixel (20, 20) is sky, (0.074, 0.107, 0.318), and its light is 0.115. The first look,
as shot, has a weight of 1 on the terms red, green and blue and 0 on the rest. So its three outputs are the colour as
it went in: the bytes 19, 27 and 81.

A small neural network is the same thing twice. App B's takes a low-resolution pixel's 4 x 4 neighbourhood, 16 numbers,
and multiplies them by a 16 x 16 matrix of learned weights: 16 hidden numbers. Every negative one is cut to 0, the
**ReLU**. The 16 that remain times a second 16 x 16 matrix give 16 outputs: the pixel's own 4 x 4 block at four times
the size. Sixty-four pixels' rows stacked, each [[layer]] is a product of 64 x 16 by 16 x 16.

Networks such as learned upscalers are made of such products, many and large. Some GPUs have matrix hardware for
them: one instruction multiplies a small tile, 16 x 16 by 16 x 16 for example, all 4,096 multiply-adds of it. How
much faster that is than ordinary shader arithmetic was not measured here: the course's GPU has none (Step 4).

## Step 2 · Cooperative matrices {background}

Vendors call such hardware tensor cores, matrix cores or XMX units. Vulkan reaches them through
`VK_KHR_cooperative_matrix`, and GLSL through `GL_KHR_cooperative_matrix`. A **cooperative matrix**, in GLSL
a `coopmat`, is a matrix held jointly by a whole subgroup: the lanes that run one instruction stream
together, which [Lesson 19](lesson:19) made the unit of work. No lane has the matrix; the subgroup has it. Three
functions work on it: `coopMatLoad` fills it from an array, `coopMatMulAdd(a, b, c)` gives `a x b + c`, and
`coopMatStore` writes it to an array. In `a x b + c`, c is the **accumulator**: what the product is added to; the
result has its type.

@figure tile

A cooperative matrix's type says five things: its element type, its scope (here `gl_ScopeSubgroup`, held by the
subgroup), its rows, its columns, and which operand it is. A's tile is
`coopmat<float16_t, gl_ScopeSubgroup, 16, 16, gl_MatrixUseA>`, B is the same with `gl_MatrixUseB`, and the result is
`coopmat<float, gl_ScopeSubgroup, 16, 16, gl_MatrixUseAccumulator>`. `gl_ScopeSubgroup` needs a second [[extension]],
`GL_KHR_memory_scope_semantics`, and halves need two more, `GL_EXT_shader_explicit_arithmetic_types_float16` (the type
`float16_t`) and `GL_EXT_shader_16bit_storage` (halves in a buffer).

A load names where the matrix's first element is, counted in elements of the array, how far apart its rows are, also
in elements, and their order: row-major is a row after a row. It says nothing about which lane holds what. That is the
GPU's choice, and the shader need never know it.

The inputs are **halves**, fp16: a float in 16 bits, 1 sign bit, 5 exponent bits with a bias of 15, and 10 fraction
bits.

@figure half

[Lesson 49](lesson:49#step-10), Step 10 wrote the function that makes the 16 bits: `FloatToSmallFloat(value, 5, 10,
true)`, the value, the exponent's bits, the fraction's bits and whether there is a sign bit, rounding to the nearest
half.

@details Deeper: why the two paths should agree
Each product of two halves is exact in fp32: 11 significant bits times 11 is at most 22, and fp32 has 24. So the only
rounding left is in the sums. Both of this lesson's paths are expected to agree to far below one level of 255: they
multiply the same halves, and should differ at most in the order of the 16 adds. It is an expectation, not a
measurement: the real paths have not run (Step 4), and Vulkan does not say how exactly the matrix hardware must
multiply and add. The checks allow 2 or 3 levels.
@end

## Step 3 · Asking the device first {background}

Nothing about cooperative matrices is promised. A GPU may lack the extension, and one that has it lists the
shapes it does, and only those may be used. Of the five things below, the first three decide the path in both apps.
The fourth does in App B; App A ends its run on it. The fifth decides nothing: the shaders rely on it.

@figure device

- **The extension and the features.** Each app asks for `VK_KHR_cooperative_matrix` and the features the real path's
  shader needs as optional ([Lesson 06](lesson:6#step-16), Step 16): a GPU without them is still chosen. The app's
  `Features()` (`Framework/App.hpp`) is then the set as `CreateDevice` applied it, and its `IsEnabled` and
  `IsExtensionEnabled` ([Lesson 10](lesson:10#step-37), Step 37) say what was enabled. A shader's SPIR-V says which
  features it needs. Compiled, App A's `grade_coop.comp` declares the capabilities `Float16`, `VulkanMemoryModel` and
  `CooperativeMatrixKHR` (Step 4's output). Each is allowed only with its feature: `shaderFloat16`,
  `vulkanMemoryModel` and `cooperativeMatrix`.
- **The shapes.** `vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR` lists them, asked twice, the count and then the
  list, each element's `sType` set. It is an extension's function, which the Vulkan loader need not export: the app
  finds it with `vkGetInstanceProcAddr`. Both apps need one shape: M = N = K = 16, A and B
  `VK_COMPONENT_TYPE_FLOAT16_KHR`, C and the result `VK_COMPONENT_TYPE_FLOAT32_KHR`, `VK_SCOPE_SUBGROUP_KHR`.
- **The stage.** `cooperativeMatrixSupportedStages`, a member of `VkPhysicalDeviceCooperativeMatrixPropertiesKHR` read
  with `vkGetPhysicalDeviceProperties2`, says which shader stages may use cooperative matrices. The apps need compute.
  That structure belongs to the extension, so the apps chain it only once they know the extension is enabled.
- **The group's size.** With subgroup scope, the group's x size must be a multiple of the subgroup's size. Subgroup
  sizes are powers of two, so a group of 64 is a multiple of every size up to 64. On a GPU whose `maxSubgroupSize` is
  larger, App A ends its run with a sentence (Step 10) and App B takes the emulated path (Step 17). A group of 64 may
  then hold one subgroup or several, and the shader cannot know which in advance. So **each subgroup takes its own
  tile**, numbered from the group's number, the subgroups a group, `gl_NumSubgroups`, and its own, `gl_SubgroupID`
  ([Lesson 62](lesson:62#step-2), Steps 2 and 3). Two subgroups that took the same tile would both write it: a data
  race, which no application may have.
- **Full subgroups.** A subgroup may have fewer lanes than its size ([Lesson 19](lesson:19#step-4), Step 4); a
  cooperative matrix needs every lane there. A pipeline asks for that with the stage flag
  `VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT`, which needs the `computeFullSubgroups` feature; a shader
  of SPIR-V 1.6 or later has full subgroups without the flag. Your framework compiles for Vulkan 1.3
  ([Lesson 21](lesson:21#step-9), Step 9), and for that target its compiler writes SPIR-V 1.6 (measured:
  `renders/spirv16.cpp` asks the compiler the same way, and `renders/spirv16.out` says
  `shaderc, target Vulkan 1.3: SPIR-V 1.6`). App A sets the flag anyway: its emulated path depends on full
  subgroups (Step 10), and the flag says so in the app itself, whatever version a shader is compiled to.

An app takes the real path only when `--emulated` is not given (Step 8), the first three hold, and, in App B, the
subgroups are at most 64 wide. Otherwise it takes the emulated one and logs the first reason, in its README's order.
On a GPU whose subgroups may be wider than 64, App A takes neither: it ends its run (Step 10). Full subgroups are no
test: App A's pipeline asks for them, and the shader of App B's real path, SPIR-V 1.6, has them without asking.

@details Deeper: each rule in the specification's words
The capabilities: "If pCode is a pointer to SPIR-V code, and pCode declares any of the capabilities listed in the
SPIR-V Environment appendix, one of the corresponding requirements must be satisfied"
(`VUID-VkShaderModuleCreateInfo-pCode-08740`).

The shapes. The rule begins: "For OpTypeCooperativeMatrixKHR, if the cooperativeMatrixFlexibleDimensions feature is
not enabled, the component type, scope, number of rows, and number of columns must match one of the matrices in any of
the supported VkCooperativeMatrixPropertiesKHR". It goes on to say which sizes and type each of A, B and the
accumulator must match (`VUID-RuntimeSpirv-OpTypeCooperativeMatrixKHR-10163`). The multiply-add's operands must also
match one listed shape as a whole (`VUID-RuntimeSpirv-OpCooperativeMatrixMulAddKHR-10060`).

The stage: "OpTypeCooperativeMatrixKHR and OpCooperativeMatrix* instructions must not be used in shader stages not
included in VkPhysicalDeviceCooperativeMatrixPropertiesKHR::cooperativeMatrixSupportedStages"
(`VUID-RuntimeSpirv-cooperativeMatrixSupportedStages-08985`).

The group's size: "If module uses the OpTypeCooperativeMatrixKHR instruction with a Scope equal to Subgroup, then the
local workgroup size in the X dimension of the pipeline must be a multiple of the effective subgroup size"
(`VUID-VkPipelineShaderStageCreateInfo-module-08987`).

Full subgroups: "Any pipeline containing a shader with OpTypeCooperativeMatrixKHR or OpCooperativeMatrix*KHR
instructions must be created with the VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT flag or the shader
module must be version 1.6 or greater" (`VUID-RuntimeSpirv-OpTypeCooperativeMatrixKHR-10770`). SPIR-V 1.6 brings the
full subgroups themselves as well. The specification (Vulkan-Docs 1.4.357, "Full Subgroups"): "Full subgroups are
required when the X dimension of the workgroup size is a multiple of the reported value of the SubgroupSize built-in,
and one of the following is true". The list that follows has both "The shader was created from SPIR-V with version
number of 1.6 or higher" and the flag. The flag's own rule: "If flags has the
VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT flag set, the computeFullSubgroups feature must be enabled"
(`VUID-VkPipelineShaderStageCreateInfo-flags-02785`).
@end

## Step 4 · Two paths, and what was run here {background}

The course's GPU, checked first, and the [[reference]] apps' six shaders compiled for Vulkan 1.3 with the SDK's
`glslangValidator` and checked with `spirv-val` (everything printed is in `renders/make.out`):

@terminal renders/make.out 1-21

- {os|**The course's GPU, lavapipe, has no cooperative matrices**: `VK_KHR_cooperative_matrix` is listed 0 times.|**The
  course's GPU, lavapipe, has cooperative matrices, but not in the shape both apps need**: `VK_KHR_cooperative_matrix` is
  listed 1 time, and both apps log `this GPU does not offer 16 x 16 x 16, fp16 x fp16 -> fp32, subgroup scope`.} It has
  everything else both apps ask for, and subgroups of exactly 8 lanes.
- **All six shaders are valid SPIR-V 1.6.** The two real paths' shaders hold the three cooperative-matrix
  instructions; `upscale_coop.comp` has four loads, all in one function: a tile and a [[layer]]'s weights for [[layer]]
  1, and the same two for [[layer]] 2.
- **The emulated paths ran here**, through `RunApps` with the [[reference]] framework, every stage passing: App A 6 of
  6, App B 5 of 5 (What you see now, Steps 11 and 17). Their pictures:

@image 153a-step-11.png App A on the course's GPU, the emulated path: as shot, teal and orange, faded film, noir.

@image 153b-step-17.png App B on the course's GPU, the emulated path: the input drawn 4 x 4, the network's, the truth, and each row's error, amber for the nearest pixel, cyan for the network, with the whole picture's below.

- **The real paths were not run here**, and these two apps have not run on any GPU {os|with cooperative matrices|that lists the shape they need}. Step 18
  says what to expect on one. The apps do not assume it: they ask. The course's own checker of the extension,
  `tools\verify\coopmat\VerifyCoopMat.bat` (test 21 of `VerifyWindows.bat`), did run a cooperative shader of the same
  shape on an AMD Radeon RX 9070 XT. `docs\STATUS.md` records `ALL PASSED, cooperative path included` for 8 November,
  and for 10 November a second pass, its cooperative path included. That was another program, not these apps.

## Step 5 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the course's [[reference]]
framework and the validation layer 1.4.357 on the course's GPU, so on the emulated paths. Each mistake is a patch in
`renders/variants/`; what each run printed, less the Why and Hint paragraphs under a failed check, is in
`renders/appvariants.out`. A mistake here shows in one of three ways:

- **Stage 3** stops: the shader the spec names does not compile (run a19), or lacks an instruction the spec looks for
  (runs a17, a18, a22 and b03).
- **Stage 4** stops. Either the layer reports a validation error or a hazard (runs a05, a09, a12, a16, b13 and b14).
  The framework's own messenger lets the reported call go on to the driver. So the app runs to its end, and the run
  finishes as failed on the count of errors. Or a step of `Setup` returns an error before any frame ({os|runs a21 and b15|run b15}).
- **Stage 5** fails some of the checks of the picture (6 for App A, 5 for App B), and names them.

One run, a01, App A's lanes stepping through their tile by 32, a size written in:

@terminal renders/appvariants.out 20-40

The last two lines are the app's own, from its log: the path it took, and the subgroups it found.

Two changes pass every check, each for a reason said where its code is written: the pipeline without its full-subgroups
flag (a06), and `grade_coop.comp` loading B column-major (a20). {os||On Linux a third does: the extension required, not optional (a21),
since this GPU lists it.} {os|A third|One more} sometimes does: App B without the `barrier()`
after its inputs (b01) has no defined result. Of four runs kept {os|here|on Windows} it passed three (`renders/barriers.out`, three
rounds of the four mistakes that leave out or misplace one `barrier()`) and failed one{os| (`renders/appvariants.out`)|; the one run
kept on Linux passed (`renders/appvariants.out`)}. The
By-hand answers name the runs; the tables have all of them.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to:

- this lesson's (153);
- the older ones the apps use (19 and 49 for App A, 57 and 58 for App B);
- Lesson 26, for the barrier between two passes.

A run named a.. changes App A, b.. App B.

| Run | Lesson | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 19 | the lanes step through the tile by 32, a size written in | stage 5, 3 of 6 | every lane's share, faded film and noir fail, each rgb(0, 0, 0) |
| a02 | 19 | the tile numbered by the group alone | stage 5, 1 of 6 | all but as shot fail |
| a03 | 19 | the lanes numbered by `gl_LocalInvocationIndex` | stage 5, 3 of 6 | every lane's share, the hills' teal and faded film fail |
| a04 | 19 | 64 groups, as if each invocation graded a tile | stage 5, 1 of 6 | all but as shot fail |
| a05 | 19 | full subgroups asked of the pipeline, `computeFullSubgroups` not required | stage 4 | 1 validation error at the pipeline |
| a06 | 19 | no `REQUIRE_FULL_SUBGROUPS` | passes, 6 of 6 | nothing |
| a07 | 49 | the halves made with 8 exponent and 7 fraction bits | stage 5, 0 of 6 | five of the six pixels read rgb(255, 255, 255), noir's rgb(99, 102, 107) |
| a08 | 49 | A and B read by the shader as 32-bit floats | stage 5, 0 of 6 | every pixel read is rgb(0, 0, 0) |
| a09 | 49 | no `storageBuffer16BitAccess` | stage 4 | 3 validation errors at the shader's module |
| a10 | 153 | B read transposed in `grade.comp` | stage 5, 0 of 6 | all six fail |
| a11 | 153 | a tile's first row its number, not 16 times it | stage 5, 0 of 6 | every pixel read is rgb(0, 0, 0) |
| a12 | 153 | the real path taken without asking | stage 4 | {os|2 validation errors at the shader's module|1 validation error at the pipeline} |
| a13 | 153 | A's terms channel by channel | stage 5, 0 of 6 | all six fail |
| a14 | 153 | the powers of L never raised | stage 5, 2 of 6 | the four checks of the three looks that use L fail |
| a15 | 153 | B's columns numbered 4 x channel + look | stage 5, 0 of 6 | all six fail |
| a16 | 26 | no barrier between the product and the picture | stage 4 | a read-after-write hazard |
| a17 | 153 | `grade_coop.comp` without its store | stage 3, 2 of 3 | the store's check fails |
| a18 | 153 | `grade_coop.comp` without its multiply-add | stage 3, 2 of 3 | the multiply-add's check fails |
| a19 | 153 | `grade_coop.comp` without `GL_KHR_memory_scope_semantics` | stage 3 | the compiler's error |
| a20 | 153 | `grade_coop.comp` loads B column-major | passes, 6 of 6 | nothing: this GPU never runs that shader |
| a21 | 153 | the extension required, not optional | {os|stage 4|passes, 6 of 6} | {os|no GPU is chosen: llvmpipe "lacks extension VK_KHR_cooperative_matrix"|nothing: this GPU lists the extension} |
| a22 | 153 | `grade_coop.comp` makes its tiles from a constant, never loading them | stage 3, 2 of 3 | the loads' check fails |

| Run | Lesson | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| b01 | 57 | no `barrier()` between gathering the inputs and [[layer]] 1 | not defined: {os|5 of 5 in three runs, 4 of 5 in one|passes, 5 of 5, in the one run on Linux} | {os|the network's whole-picture bar, the once it failed|nothing in that run} |
| b02 | 57 | no `barrier()` between the hidden [[layer]] and [[layer]] 2 | stage 5, {os|3 of 5 in all four runs|4 of 5 in the one run on Linux} | the ring's edge, {os|rgb(255, 255, 255), and the network's whole-picture bar fail|rgb(214, 214, 214), fails} |
| b03 | 57 | no `barrier()` in `upscale.comp` at all | stage 3, 0 of 1 | the `barrier()` check fails |
| b04 | 57 | the inputs written into shared memory column by column | stage 5, 3 of 5 | the ring's edge 26, the stripes 225 |
| b05 | 153 | no ReLU | stage 5, 4 of 5 | the stripes 156 |
| b06 | 153 | [[layer]] 1 read transposed | stage 5, 3 of 5 | the ring's edge 255, the stripes 255 |
| b07 | 153 | the [[layers]] in the other order | stage 5, 3 of 5 | the ring's edge 149, the stripes 255 |
| b08 | 58 | the tree's first stride 16, not 32 | stage 5, 2 of 5 | row 8 and both whole-picture bars fail |
| b09 | 58 | no `barrier()` between the tree's steps | stage 5, 2 of 5 in all four runs | row 8 and both whole-picture bars fail |
| b10 | 58 | invocation 0 writes its own error, not the tree's sum | stage 5, 2 of 5 | row 8 and both whole-picture bars fail |
| b11 | 58 | the whole picture's sums over 32 rows, not 64 | stage 5, 3 of 5 | both whole-picture bars fail |
| b12 | 58 | the tree's `barrier()` inside its `if` | stage 5, 2 of 5 in all four runs | row 8 and both whole-picture bars fail |
| b13 | 153 | the real path taken without asking | stage 4 | {os|2 validation errors at the shader's module|1 validation error at the pipeline} |
| b14 | 153 | no `shaderFloat16` | stage 4 | 1 validation error at the shader's module |
| b15 | 153 | `upscale_coop.comp` without `GL_KHR_memory_scope_semantics` | stage 4 | the compiler's error, in `Setup`'s step `"path"` |

Every check of both apps fails for at least one mistake aimed at it. What only the real paths do (the {os|stage, shape and
width tests|width test}, and the cooperative shaders' tiles) is checked here only by reading it and by stage 3. Only a GPU
{os|with cooperative matrices|that lists the shape} runs it.
@end

# Part 2 · Where the code goes

## Step 6 · Two apps, six and seven files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/153a/Source/` (new) | `main.cpp`, `Grade.hpp`, `Grade.cpp`, `Shaders/grade_coop.comp`, `Shaders/grade.comp`, `Shaders/show.comp` | 7 to 11 |
| `Apps/153b/Source/` (new) | `main.cpp`, `Upscaler.hpp`, `Upscaler.cpp`, `Weights.hpp`, `Shaders/upscale.comp`, `Shaders/show.comp`, `Shaders/upscale_coop.comp` | 12 to 17 |

Given: each app's `README.md`, the whole assignment, and `expected.spec` (the checks). The README gives:

- what the app draws, its numbers, the shaders' sets and sizes, its option, its log lines and its checks;
- the code to copy this lesson is not about: App A's scene, App B's truth and the network's trained weights.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and submits
one frame, and `main.cpp` is the one line that runs it. Each app also uses two older lessons, where it needs them:

- App A uses [Lesson 19](lesson:19), the subgroup as the unit of work. Its size is read from `gl_SubgroupSize`, never
  written in, and every subgroup is full, so its size is the number of lanes really there. It also uses
  [Lesson 49](lesson:49): halves, made on the CPU as Step 2 says and read in the shader as `float16_t`.
- App B uses [Lesson 57](lesson:57): the row's inputs, its hidden [[layer]] and its outputs in shared memory, each read
  by invocations that did not write it, a `barrier()` between. It also uses [Lesson 58](lesson:58): each row's error
  added up by a tree in shared memory, a `barrier()` after every step, and the rows' sums added up again for the whole
  picture.

`RunApps.bat 153` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 153a` runs only App A. Run `RunApps.bat 153a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · App A: the app, and a device that may have matrix hardware {think sim=7}

App A's first form runs: `main.cpp`, `Grade.hpp` and `Grade.cpp`. Its device can run compute shaders, keep halves in
buffers and promise full subgroups, and has cooperative matrices where the GPU offers them. Each frame clears the whole
target to dusk until Step 11 draws:

```
VkClearColorValue dusk{{0.05f, 0.06f, 0.10f, 1.f}};                        // the stand-in until Step 11 draws
VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
long red = std::lround(dusk.float32[0] * 255.f);                           // 13: the byte an 8-bit target keeps for 0.05
long green = std::lround(dusk.float32[1] * 255.f);                         // 15
long blue = std::lround(dusk.float32[2] * 255.f);                          // 26
```

**The contract.** `Setup` runs one step, `"device"`: a `DeviceFeatureSet` with `ComputeOperations()`, the features
`storageBuffer16BitAccess` and `computeFullSubgroups` required, and the extension `VK_KHR_cooperative_matrix` and the
features `cooperativeMatrix`, `shaderFloat16` and `vulkanMemoryModel` optional, given to `CreateDevice`. Each frame
clears `whole` of the target to `dusk`, leaves it in `FinalLayout()`, and submits once.

The framework owns the command line, the log, the device, the target and the frame loop. `main.cpp` hands the class to
`FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
([Lesson 37](lesson:37#step-21), Step 21). `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in
order and logs the first that fails.

`Require` and `Optional` take a pointer to a feature's member, and `OptionalExtension` an extension's name
([Lesson 06](lesson:6#step-16), Step 16). The framework chooses a GPU that has everything required
([Lesson 37](lesson:37#step-15), Step 15), and enables each optional thing where the GPU has it. Both paths read
halves from buffers, which is `storageBuffer16BitAccess`, a member of `VkPhysicalDeviceVulkan11Features`. Step 10's
pipeline asks for full subgroups, which needs `computeFullSubgroups`, of `VkPhysicalDeviceVulkan13Features`. The other
three are the real path's alone (Step 3): `cooperativeMatrix`, of `VkPhysicalDeviceCooperativeMatrixFeaturesKHR`, and
`shaderFloat16` and `vulkanMemoryModel`, of `VkPhysicalDeviceVulkan12Features`. A device that cannot be made comes back
from `Setup` as an error, which the framework logs before it ends the run with code 1.

The target is in `UNDEFINED` at the start of every frame. `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14)
takes it to `TRANSFER_DST_OPTIMAL`, a layout a clear may write in ("imageLayout must be
VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL",
`VUID-vkCmdClearColorImage-imageLayout-01394`). `vkCmdClearColorImage` fills it, and it goes on to `FinalLayout()`, the
layout the framework captures it from.

@byhand
Q: `storageBuffer16BitAccess` left out of the device. Where does `RunApps` stop, in the finished app?
A: Stage 4. At the product's shader module the layer (1.4.357) reports three errors: twice "vkCreateShaderModule(): SPIR-V contains a 16-bit OpVariable with StorageBuffer StorageClass, but storageBuffer16BitAccess was not enabled.", and "vkCreateShaderModule(): SPIR-V Capability StorageBuffer16BitAccess was declared, but one of the following requirements is required (VkPhysicalDeviceVulkan11Features::storageBuffer16BitAccess)." (run a09). The framework's messenger lets the call go on, so the app runs to its end and fails on the count of errors.
Q: `computeFullSubgroups` left out, with Step 10's flag still set?
A: Stage 4, one error at the pipeline: "vkCreateComputePipelines(): pCreateInfos[0].stage.flags includes VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT, but the computeFullSubgroups feature was not enabled." (run a05).
Q: The extension required, not optional?
A: {os|On the course's GPU no device is made: "NoSuitableDevice: no GPU has everything this app needs:" and under it "llvmpipe (LLVM 21.1.7, 256 bits): lacks extension VK_KHR_cooperative_matrix". `Setup` returns the error and stage 4 stops (run a21).|Here nothing shows: this GPU lists the extension, and all five stages pass, 6 of 6 (run a21). On a GPU without it no device is made. The Windows run, whose older lavapipe lacks the extension, stopped at stage 4 with "NoSuitableDevice: no GPU has everything this app needs:".}
Q: Two `Submit`s in a frame, or none?
A: The header says (`Framework/App.hpp`, `Frame::Submit`): a second is refused by `Submit` itself, `InvalidArgument`, "Frame::Submit called twice in frame N: a frame submits once". None is reported after `ExecuteIteration` returns, "ExecuteIteration must Submit exactly once; frame N submitted 0 times". No run here made either mistake: checked only by reading.

**Also required.** The class `Apps::Grade`, final, in `Source/Grade.hpp` and `Source/Grade.cpp`, `main.cpp` only
running it (the README's names; `RunApps` builds every `.cpp` of `Source/`). Step 11 replaces the clear and its two
layouts, and no run here changed them: checked only by reading.

**Write** `main.cpp`, `Grade.hpp` and `Grade.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into the function that keeps it.
@end

@details Need a reminder? A pointer to a member
`&T::m` is a pointer to a member: it names the member `m` of any `T`, without an object. A function that takes one can
read or set that member in an object it holds: given `&Point::x` and a `Point p`, it reaches `p.x`.
@end

@nudge
Which of the five features does the emulated path use? A GPU without one of those cannot run the app at all.

@nudge
`DeviceFeatureSet` cannot be copied. How does it get into `CreateDevice`?

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, `Source\Shaders\grade_coop.comp`, which Step 8 writes.

## Step 8 · App A: the real path, asked for and written {think sim=8}

`Setup` gains a step `"path"`: it compiles the real path's shader on every GPU, asks the GPU everything Step 3 lists,
and decides between the paths. An option, `--emulated`, takes the emulated path on any GPU, so that you can compare
both on yours. And `Shaders/grade_coop.comp`, new, grades one tile of 16 pixels a subgroup with cooperative matrices.

**The contract.** `ChoosePath()` returns the compiler's error if `grade_coop.comp` does not compile. Else it logs
`grade_coop.comp compiled: N words` and sets `real_` true only when every test of the README's list holds. It logs each
shape the GPU lists as `offered: ...`, then `path: real, ...`, or `path: emulated, ` and the first reason that failed,
in the README's order, and returns success on either path.

`LoadShaderCode` ([Lesson 21](lesson:21#step-10), Step 10; in `Shaders/ShaderModule.hpp`) compiles a GLSL file to
SPIR-V words, or returns the compiler's error. `ShaderPath` ([Lesson 37](lesson:37#step-13), Step 13) gives the path of
one of the app's own shader files. Done before anything is decided, the compile makes the real path's shader
part of every run: a mistake in it stops the run on the course's GPU too, which never runs it. The words are only
counted.

`AddOption` ([Lesson 37](lesson:37#step-17), Step 17), in the constructor, with a `bool` member, declares a flag: false
unless given. It comes first among the reasons for the emulated path. Then `Features().IsExtensionEnabled` and
`Features().IsEnabled` ([Lesson 10](lesson:10#step-37), Step 37) say whether the extension and each optional feature
made it into the device. Only then are the stage and the shapes asked, as Step 3 has them. The extension's properties
structure is chained behind a `VkPhysicalDeviceProperties2`. The shapes' function is found by name with
`vkGetInstanceProcAddr`, given the `Handle()` of the framework's `Instance()`.

**The maths, whole.** A group of 64 holds `64 / S` subgroups, S whatever size the GPU gave them. The shader reads
that count as `gl_NumSubgroups` and its own subgroup's number within the group as `gl_SubgroupID`
([Lesson 62](lesson:62#step-2), Steps 2 and 3). Each subgroup takes its own tile:

`tile = gl_WorkGroupID.x * gl_NumSubgroups + gl_SubgroupID`

Tile t is rows `16 t` to `16 t + 15` of A and of C: 16 pixels' rows of 16, 256 elements from element `256 t`. Its
product is that tile of A times all of B, 16 x 16 by 16 x 16, and it fills the same rows of C. Every offset and stride
counts elements of its array, halves for A and B and floats for C, never bytes. There are 4,096 tiles, 0 to 4,095.

On the course's GPU, the scene's pixel (113, 200), which the check "Every subgroup grades its own tile, every lane its
share" reads:

```
uint32_t lanes = 8u;                         // gl_SubgroupSize on the course's GPU; another GPU may give 32 or 64
uint32_t subgroupsAGroup = 64u / lanes;      // 8: gl_NumSubgroups, in a group of 64 whose subgroups are full
uint32_t row = 200u * 256u + 113u;           // 51313: the scene's pixel (113, 200) is this row of A and of C
uint32_t tile = row / 16u;                   // 3207: rows 51312 to 51327
uint32_t group = tile / subgroupsAGroup;     // 400: gl_WorkGroupID.x of the group that grades it
uint32_t subgroup = tile % subgroupsAGroup;  // 7: gl_SubgroupID, the group's last subgroup
uint32_t first = tile * 256u;                // 820992: the tile's first element, in A and in C
```

@question 201 0
**Another GPU.** On a GPU of 32 lanes, which tile does subgroup 1 of group 100 take?
@hint
A group of 64 then holds 2 subgroups.
@worked
`gl_NumSubgroups` is 2, so the tile is `100 x 2 + 1 = 201`.
@end

@question 51456 0
**Where that tile starts.** Tile 201's first element in A, as `coopMatLoad` wants it?
@hint
The offset counts elements, 256 a tile.
@worked
`201 x 256 = 51456`. In bytes it would be 102,912, since a half is two bytes; the load counts halves.
@end

@question 4096 0
**One instruction.** How many multiply-adds does one `coopMatMulAdd` of 16 x 16 by 16 x 16 do?
@hint
Each of the result's 256 elements is a sum of 16 products.
@worked
`16 x 16 x 16 = 4096`.
@end

@question 4096 0
**Past the last tile.** Step 10 dispatches 4,096 groups on a GPU whose subgroups may be 64 lanes. If that GPU gives
them 32 lanes instead, how many subgroups return at once?
@hint
Count the subgroups, and take away the tiles.
@worked
4,096 groups of 2 subgroups are 8,192 subgroups for 4,096 tiles. Groups 0 to 2,047 take every tile; the 4,096 subgroups
of groups 2,048 and up find a tile of 4,096 or more, and return.
@end

**Write** the option `--emulated`, the step `"path"`, a private `ChoosePath()`, the members `real_` and `emulated_`,
and `Shaders/grade_coop.comp`:

- version 460;
- the [[extensions]] `GL_KHR_cooperative_matrix`, `GL_KHR_memory_scope_semantics`,
  `GL_EXT_shader_explicit_arithmetic_types_float16`, `GL_EXT_shader_16bit_storage` and `GL_KHR_shader_subgroup_basic`,
  each required;
- local size 64;
- set 0's bindings 0, 1 and 2 as the README gives them.

Its edge cases:

- a subgroup whose tile is past the last: all its lanes must leave together, since a cooperative matrix is held by a
  whole subgroup;
- what the accumulator holds before the product;
- where B starts for each subgroup;
- a load, a multiply-add and a store, each of which stage 3 looks for.

@byhand
Q: `grade_coop.comp` without `GL_KHR_memory_scope_semantics`?
A: Stage 3 stops on the compiler's words: "ERROR: Source\[[Shaders]]\grade_coop.comp:19: 'gl_ScopeSubgroup' : required extension not requested: GL_KHR_memory_scope_semantics" (run a19; line 19 is where the [[reference]] app's shader first names the scope).
Q: The real path taken without asking: `real_` true on the course's GPU?
A: Stage 4, in the finished app. {os|At the shader's module the layer (1.4.357) reports two errors: "vkCreateShaderModule(): SPIR-V Capability CooperativeMatrixKHR was declared, but one of the following requirements is required (VkPhysicalDeviceCooperativeMatrixFeaturesKHR::cooperativeMatrix)." and "vkCreateShaderModule(): SPIR-V Extension SPV_KHR_cooperative_matrix was declared, but one of the following requirements is required (VK_KHR_cooperative_matrix)." (run a12). The framework's messenger lets the call go on; lavapipe then prints lines of its own, "Unsupported intrinsic: @cmat_copy (%27, %9)" and one for `@cmat_store`, and the run ends as failed on the count of errors.|The shader's module passes, since this GPU has the extension and its feature. At the pipeline the layer (1.4.370) reports one error, from `vkCreateComputePipelines()` (run a12). The framework's messenger lets the call go on, the app captures its frame, and the run ends as failed on the count of errors.}
Q: The shader without its store, without its multiply-add, or with both tiles made from a constant and never loaded?
A: Stage 3, 2 of 3 each time. "OpCooperativeMatrixStoreKHR does not appear in the compiled shader" under "The graded tile is stored by the whole subgroup" (run a17). The same for `OpCooperativeMatrixMulAddKHR` under "Each tile is graded by one multiply-add" (run a18), and for `OpCooperativeMatrixLoadKHR` under "The tiles are loaded by the whole subgroup" (run a22).
Q: B loaded column-major?
A: That is B transposed. Every check here still passes, 6 of 6 (run a20), because the course's GPU never runs this shader. On a GPU that does, every look should come out wrong, as the emulated path's own B transposed does (run a10, Step 10): expected, not measured.
Q: With 64 lanes, which tile does group 4,095 take?
A: 4,095, the last: a group is one subgroup, so `gl_NumSubgroups` is 1 and `gl_SubgroupID` 0.

**Also required.** The log lines in the README's words: Step 18 reads them on your GPU, and no check reads the log.
{os|The stage, shape and feature tests are checked only by reading: the course's GPU stops at the first reason after the
option, the extension.|The course's GPU passes the extension, feature and stage tests and stops at the last, the shape. What
each does on a GPU that fails it earlier is checked only by reading.} `--emulated` itself was run here: both finished apps log `path: emulated, --emulated asked for
it` and pass (`renders/emulated.out`).

@details Need a reminder? reinterpret_cast, and a function found by name
`vkGetInstanceProcAddr` returns a `PFN_vkVoidFunction`: a pointer to a function of no particular signature.
`reinterpret_cast<T>(p)` tells the compiler to treat that pointer as a `T`. It is right only if the function really has
`T`'s signature, which the name you asked for promises. A null result means there is no such function: test it before
the call.
@end

@details Need a reminder? A vector made with a count and a value
`std::vector<int> v(3, 7)` holds 7, 7, 7: the first argument is how many elements, the second the value each one
copies. With a structure as the value, every element starts as a copy of it.
@end

@nudge
Two subgroups of one group must not take the same tile. Which built-in tells them apart?

@nudge
The offsets of `coopMatLoad` and `coopMatStore` count elements. How many elements is one tile from the next?

@mine

@seen Stage 3's three checks pass, the app runs without a validation message, and stage 5's six fail: every pixel they read is still dusk, rgb(13, 15, 26). The app's log, `Apps\153a\Output\RunApps\Grade.log`, says why the emulated path, as App A's runs in `renders/appvariants.out` do: {os|`path: emulated, this GPU does not offer VK_KHR_cooperative_matrix`|`path: emulated, this GPU does not offer 16 x 16 x 16, fp16 x fp16 -> fp32, subgroup scope`}.

## Step 9 · App A: the scene, as halves {think sim=9}

`Setup` gains a step `"matrices"`. It makes the scene on the CPU with the README's code. It turns every pixel into its
16 terms, the rows of A, and the four looks into B, both as halves in buffers the shaders can read. It also makes C's
buffer, which the product will fill. The pixel (20, 20), and one of B's weights:

```
Rgb c = Scene(20u, 20u);                                        // (0.0744, 0.1066, 0.3184): the sky near the top
float L = 0.2126f * c.r + 0.7152f * c.g + 0.0722f * c.b;        // 0.1150: the pixel's light
float term7 = 1.f * L, term8 = c.r * (L * L);                   // 0.1150 and 0.00098: L itself, and red times L squared
uint32_t one = Formats::FloatToSmallFloat(1.f, 5u, 10u, true);  // 0x3C00: sign 0, exponent 15, fraction 0
uint32_t red = Formats::FloatToSmallFloat(c.r, 5u, 10u, true);  // 0x2CC3: the half 0.07440, the nearest to 0.07438
uint32_t place = 7u * 16u + 4u * 1u + 2u;                       // 118: where B keeps term 7's weight for look 1's blue
```

A pixel's row is its 16 terms: term `4 p + k` is the k-th of (r, g, b, 1) times L to the power p, the power starting
at 1 and multiplied by L after each p. So term 7 is L itself and term 8 red times L squared: the powers are the
light's, not the channel's. `FloatToSmallFloat` (Step 2; in `Formats/Formats.hpp`) returns the half's 16 bits in a
`uint32_t`, and the app keeps the low 16 in a `uint16_t`. B's element (term, 4 x look + channel) is at
`term * 16 + 4 * look + channel`, row-major, as the shaders read it: at `place` goes the README's
`orange[2] - teal[2]`, -0.30.

**The contract.** `"matrices"` makes A, 65,536 rows of 16 halves, row `y * 256 + x` the pixel's terms, and B, 256
halves, every element 0 but the README's table, both in host-visible storage buffers. C, 65,536 rows of 16 floats, is a
storage buffer with no data. A buffer that cannot be made comes back as its error.

`HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) makes a host-visible buffer holding the data given: A, 2 MiB,
and B, 512 bytes. C, 4 MiB, is written and read only by the GPU: a `BufferBuilder` with a size and a usage, built with
the device and the allocator, and no data.

@byhand
Q: Look 0's red, green and blue of pixel (20, 20), as bytes?
A: 19, 27 and 81. Look 0 has a 1 on terms 0, 1 and 2 and nothing else, so the halves come out as they went in. The check "As shot: the sky arrives as halves, unchanged" reads them.
Q: How many of B's 256 elements are not 0?
A: 31: the four alphas, three for look 0, nine each for looks 1 and 2, six for look 3.
Q: Is the half of 0.3 exactly 0.3?
A: No: it is 0x34CD, 0.30005. A half keeps 11 significant bits; both paths read the same halves, so both round 0.3 the same way.
Q: The halves made with 8 exponent bits and 7 fraction bits?
A: All six picture checks fail (run a07): five of the pixels they read are white, rgb(255, 255, 255), and noir's is rgb(99, 102, 107). The shader's `float16_t` reads the 16 bits as 5 and 10.
Q: The terms channel by channel, `4 k + p`?
A: All six fail (run a13): the looks' weights are given for the order `4 p + k`.
Q: The powers of L never raised, every term the plain colour?
A: 2 of 6 (run a14): the four checks of the three looks that use L fail. "As shot" and "Every subgroup grades its own tile, every lane its share" read look 0, which uses no L, and pass.
Q: B's columns numbered `4 * channel + look`?
A: All six fail (run a15). Look 1's blue, for one, lands in column 9, which the shaders read as look 2's green.

**Also required.** The scene exactly as the README's code: the checks read its pixels. C's size: the product writes
every element and `show.comp` reads them. No run here changed either: checked only by reading.

**Write** the step `"matrices"`, a private `MakeMatrices()` and the three buffers as members. In the unnamed namespace:
the README's `Rgb`, `Mix`, `Sky` and `Scene`, a function that returns B's 256 floats, and one that makes a half.

@details Need a reminder? std::span
`std::span<const T>` is a [[view]] of a run of `T`s that something else owns: a pointer and a count, made from a
vector or an array without copying. A function that takes one accepts either.
@end

@nudge
The trap is in the powers. Is term 8 red squared, or red times something squared?

@nudge
In B, which index is the row: the term, or the look's channel?

@mine

@seen The same dusk, 0 of 6: the matrices are made, and nothing multiplies them yet.

## Step 10 · App A: the emulated path, a subgroup a tile {think sim=10}

`Setup` gains two steps. `"subgroups"` asks the GPU about its subgroups and works out how many groups the product
needs. `"multiply"` makes the product's set and its pipeline, from `grade_coop.comp` on the real path and `grade.comp`
on the emulated one. Each frame then dispatches the product. `Shaders/grade.comp`, new, does what `grade_coop.comp`
does, a tile a subgroup, with no cooperative matrices: the subgroup's lanes share the tile's 256 elements out.

**The contract.** `"subgroups"` returns `NotSupported` if compute is not among the subgroup stages, or if
`maxSubgroupSize` is over 64, each with a sentence; else it keeps `4096 / (64 / maxSubgroupSize)` groups and logs the
README's `subgroups: ...` line. `"multiply"` makes one set of three storage buffers, A, B and C at bindings 0, 1 and 2,
and a compute pipeline from the path's shader with the stage flag
`VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT`. Each frame binds both and dispatches the groups, before
the clear.

The subgroups are asked as Lesson 62's App A asked ([Lesson 62](lesson:62#step-10), Step 10):
`VkPhysicalDeviceSubgroupProperties` and `VkPhysicalDeviceSubgroupSizeControlProperties`, chained with
`LinkExtensionStructs` ([Lesson 06](lesson:6#step-14), Step 14; in `Devices/FeatureChain.hpp`) behind a
`VkPhysicalDeviceProperties2`. The first says which stages have subgroups ([Lesson 19](lesson:19#step-2), Step 2), the
second the smallest and largest size the GPU may give them. A group of 64 holds at least `64 / maxSubgroupSize`
subgroups, a tile each: that fewest decides the groups. The set comes from a `DescriptorSetLayoutBuilder`, a
`DescriptorAllocatorBuilder` sized for 2 sets of 3 storage buffers and 1 storage image (Step 11's set too) and a
`DescriptorWriter`, all in `Descriptors/DescriptorSetLayout.hpp`. The pipeline comes from a `ComputePipelineBuilder`,
in `Pipelines/GraphicsPipelineBuilder.hpp`, whose `AddStageFlags` ([Lesson 55](lesson:55#step-12), Step 12) takes the
flag.

**The maths, whole.** With full subgroups, every subgroup has `gl_SubgroupSize` lanes, S of them, numbered 0 to S - 1
by `gl_SubgroupInvocationID` ([Lesson 62](lesson:62#step-2), Step 2). Lane i takes the tile's elements i, i + S,
i + 2S and so on below 256: every element once, whatever S is. That needs S read from the GPU and all S lanes
there. Element e is row `16 tile + e / 16` and column `e % 16` of C:

`C(row, column) = the sum over k of float(A(row, k)) x float(B(k, column))`

16 products of halves, each half converted to `float` first, added in `float`. A's element (row, k) is at
`row * 16 + k`, B's (k, column) at `k * 16 + column`, C's at `row * 16 + column`. The tile and its return are
`grade_coop.comp`'s.

@figure lanes

On the course's GPU, lane 5 of the subgroup that grades Step 8's tile:

```
uint32_t lanes = 8u, lane = 5u;                       // gl_SubgroupSize here, and one lane's gl_SubgroupInvocationID
uint32_t share = (256u - lane + lanes - 1u) / lanes;  // 32: this lane computes elements 5, 13, 21, ..., 253
uint32_t e = lane + 3u * lanes;                       // 29: the fourth of them
uint32_t row = 3207u * 16u + e / 16u;                 // 51313: Step 8's tile, its second row
uint32_t column = e % 16u;                            // 13: look 3's green, 4 x 3 + 1
uint32_t groups = 4096u / (64u / lanes);              // 512: each group of 64 grades 8 tiles
```

@question 8 0
**A wider subgroup.** On a GPU of 32 lanes, how many of a tile's elements does each lane compute?
@hint
256 elements, shared by 32 lanes.
@worked
`256 / 32 = 8`: lane i computes i, i + 32, ..., i + 224.
@end

@question 4096 0
**The groups.** `maxSubgroupSize` is 64. How many groups does the product need?
@hint
A group of 64 may then be one subgroup.
@worked
`4096 / (64 / 64) = 4096`: a group may hold only one subgroup, so every tile needs a group of its own. With a largest
size of 16 it is `4096 / 4 = 1024`.
@end

@question 64 0
**A size written in.** The loop steps by 32, written in, on the course's GPU of 8 lanes. How many of a tile's 256
elements are computed?
@hint
Lanes 0 to 7 are there, and each takes e = lane, lane + 32, and so on.
@worked
Each of the 8 lanes computes 8 elements, `8 x 8 = 64`: columns 0 to 7 of the tile's rows 0, 2, 4, ..., 14. Looks 2 and
3 are never computed, nor any odd row.
@end

@question 0.600 0.002
**One element.** Noir's green is `0.97 x (3 L^2 - 2 L^3)`, the weights on terms 11 and 15. At the scene's pixel
(150, 112), in the sun's glow, L is 0.5795. Its value?
@hint
L squared is 0.336 and L cubed 0.195.
@worked
`0.97 x (1.008 - 0.390) = 0.97 x 0.618 = 0.600`, the byte 153: the green that "Noir: the S-curve of the light, a
cold grey" reads, in 145, 153, 166.
@end

**Write** the steps `"subgroups"` and `"multiply"`, `AskSubgroups()` and `MakeMultiply()`, the members they fill, the
frame's dispatch, and `Shaders/grade.comp`: version 460; `GL_EXT_shader_explicit_arithmetic_types_float16`,
`GL_EXT_shader_16bit_storage` and `GL_KHR_shader_subgroup_basic`, required; the group size and the buffers of
`grade_coop.comp`. Its edge cases:

- the tile and its return as `grade_coop.comp`'s;
- the loop starts at the lane's own number and steps by the size the GPU gave, neither written in;
- A and B are `float16_t`, each element converted to `float` before it is multiplied;
- the sum is a `float` that starts from 0.

@byhand
Q: With the step of 32 written in, which of the six checks still pass on the course's GPU?
A: Three (run a01). "As shot" reads the scene's (20, 20), row 5,140 of C, row 4 of its tile and look 0. Both teal and orange checks read look 1 in rows 36,016 and 28,822, rows 0 and 6 of their tiles. The other three read rgb(0, 0, 0): the scene's (113, 200) is row 1 of its tile, odd, and faded film and noir are looks 2 and 3.
Q: The tile numbered by the group alone, `gl_WorkGroupID.x`?
A: Every subgroup of a group grades the same tile, and the 512 groups reach only tiles 0 to 511: the scene's rows 0 to 31. 1 of 6: all but "As shot" fail (run a02).
Q: The lanes numbered by `gl_LocalInvocationIndex`?
A: It runs from 0 to 63 over the group, so on this GPU subgroup s starts at element 8 s and never computes its tile's elements before that; the first subgroup alone is whole. 3 of 6: every lane's share, the hills' teal and faded film fail (run a03).
Q: 64 groups dispatched, as if each invocation graded a tile?
A: 64 groups of 8 subgroups reach tiles 0 to 511, as in run a02: 1 of 6 (run a04).
Q: B read transposed, `k` and `column` swapped? A tile's first row taken as `tile`, not `16 tile`? A and B declared `float`?
A: All six fail, each time (runs a10, a11 and a08). With `float`, 32 bits are read where 16 were written, and every pixel read is black.
Q: The pipeline made without `REQUIRE_FULL_SUBGROUPS`?
A: All six pass (run a06), and by rule, not by luck. This shader is SPIR-V 1.6, for which Vulkan requires full subgroups when the group's x size is a multiple of the subgroup size, flag or no flag (Step 3). The flag says it in the app, and is what would hold it for a shader compiled as an older SPIR-V. So the flag is checked only by reading.
Q: A GPU whose `maxSubgroupSize` is 128?
A: `"subgroups"` fails with `NotSupported`, and the run ends with code 1 before any frame: 64 is not a multiple of 128. No run here: this GPU has 8 lanes. Checked only by reading.

**Also required.** The pipeline's shader chosen by Step 8's `real_`. On the course's GPU it is always `grade.comp`:
checked only by reading.

@nudge
One built-in numbers a lane within its subgroup, another within its group. Which does the loop start from?

@nudge
What is the loop's step on a GPU you have never seen?

@mine

@seen Still dusk, 0 of 6: C is graded every frame, and nothing draws it yet.

## Step 11 · App A: the picture {quick sim=11}

`Setup` gains a last step, `"picture"`: an image of the app's own, and the set and pipeline that write it. Each frame,
after the product: a barrier, the picture, and the picture blitted onto the target, in place of Step 7's dusk.
`Shaders/show.comp`, new, draws the four looks two by two. One of its pixels:

```
uint32_t x = 432u, y = 140u;                  // a pixel of the picture, in its top right quarter
uint32_t look = x / 256u + 2u * (y / 256u);   // 1: teal and orange
uint32_t row = (y % 256u) * 256u + x % 256u;  // 36016: the scene's pixel (176, 140), in the dark hills
uint32_t first = row * 16u + look * 4u;       // 576260: C's element with that look's red; green, blue, alpha follow
```

**The contract.** `"picture"` makes:

- a 512 x 512 `R8G8B8A8_UNORM` image, usage storage and transfer source;
- a set of C at binding 0 and the picture's view at binding 1, in `GENERAL`, from Step 10's allocator;
- a pipeline from `Shaders/show.comp`.

Each frame, after the product:

- a barrier from the compute stage's storage writes to its storage reads;
- the picture from `UNDEFINED` to `GENERAL`;
- `show.comp`, 32 by 32 groups;
- the picture to `TRANSFER_SRC_OPTIMAL`;
- the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`;
- a `VK_FILTER_NEAREST` blit of the whole picture onto the whole target;
- the target to `FinalLayout()`;
- one `Submit`.

`show.comp` stores, for each pixel, C's four floats from `first`, each clamped to 0 to 1.

A compute shader writes through a storage image. With `--window` the target is a swapchain image, made for colour
attachment and transfers, not storage ([Lesson 37](lesson:37#step-16), Step 16). So the shader writes a picture of the
app's own, and a blit copies it. The product writes C and `show.comp` reads it, in one command buffer.
`RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25; in `Sync/Sync.hpp`) makes the reads wait for the
writes: from `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` with `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to the same stage
with `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`. Lesson 57's App A needed a barrier between its two passes for the same
reason, though there a layout change records it ([Lesson 57](lesson:57#step-16), Step 16).

@byhand
Q: Pixel (300, 300) of the picture?
A: Look 3, noir, of the scene's pixel (44, 44).
Q: What does the trace's pixel store?
A: rgb(21, 31, 76). As shot the hills there are 43, 24, 50, dark, their light 0.117, so teal and orange turns them teal: the blue is `b + 0.14 - 0.30 L`, 0.300. The check "Teal and orange: the hills' shadows turn teal" reads it.
Q: No barrier between the product and the picture?
A: Stage 4. Synchronization validation reports "vkCmdDispatch(): READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads VkBuffer 0xb000000000b[graded], which was previously written by another vkCmdDispatch command." (run a16; the handle is this run's): nothing else orders the two dispatches.

**Also required.** `show.comp` as the README gives it: version 460, local size 16 by 16, binding 0 C, binding 1 the
picture, `rgba8`, a `writeonly` `image2D`. No run here changed them or the picture's two layouts.

**Write** the step `"picture"`, `MakePicture()`, its members, the frame's barrier, second dispatch and blit in place of
the clear, and `Shaders/show.comp`.

@mine

@seen All five stages, 6 of 6: the four looks. App A is done.

## Step 12 · App B: the app, and its device {quick sim=12}

App B's first form runs: `main.cpp`, `Upscaler.hpp` and `Upscaler.cpp`, App A's Step 7 with two features changed. Each
frame clears the target to the truth's background grey until Step 15 draws:

```
VkClearColorValue grey{{0.12f, 0.12f, 0.12f, 1.f}};  // the truth's background, until Step 15 draws
long level = std::lround(grey.float32[0] * 255.f);   // 31: what every check's pixel reads until then
```

**The contract.** `Setup` runs one step, `"device"`: `ComputeOperations()`, the features `storageBuffer16BitAccess` and
`shaderFloat16` required, and the extension `VK_KHR_cooperative_matrix` and the features `cooperativeMatrix` and
`vulkanMemoryModel` optional. Each frame clears the whole target to `grey`, leaves it in `FinalLayout()`, and submits
once.

`shaderFloat16` is required here, where App A had it optional. Both of App B's paths keep the inputs and the hidden
[[layer]] as `float16_t` values in shared memory, the memory a group's invocations share
([Lesson 57](lesson:57#step-1), Step 1). That is more than halves in a buffer: a `float16_t` variable outside a buffer
makes the shader declare the capability `Float16` (Step 4's output, for `upscale.comp`). App B sets no full-subgroups
flag. So it does not ask for `computeFullSubgroups`: its emulated path shares the work out by invocation, not by lane
(Step 14), and its real path's shader is SPIR-V 1.6 (Step 3).

@byhand
Q: `shaderFloat16` left out. Where does `RunApps` stop, in the finished app?
A: Stage 4. At `upscale.comp`'s module the layer (1.4.357) reports one error: "vkCreateShaderModule(): SPIR-V Capability Float16 was declared, but one of the following requirements is required (VkPhysicalDeviceVulkan12Features::shaderFloat16 OR VK_AMD_gpu_shader_half_float)." (run b14).
Q: `storageBuffer16BitAccess` left out?
A: Not measured in this app. App A's run a09 measured the same rule: stage 4.

**Also required.** The class `Apps::Upscaler`, final, in `Source/Upscaler.hpp` and `Source/Upscaler.cpp`, `main.cpp`
only running it, and one `Submit` a frame, as App A's.

**Write** `main.cpp`, `Upscaler.hpp` and `Upscaler.cpp`.

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs `Source\Shaders\upscale.comp`, which Step 14 writes.

## Step 13 · App B: the truth, the input and the weights {think sim=13}

`Setup` gains a step `"data"`: the truth made on the CPU with the README's code, the input made from it, and six
buffers. And `Weights.hpp`, copied from the README. The ring's outer edge, where the check "The network sharpens the
ring's edge" will read:

```
float inside = Truth(26u, 80u);          // 0.92: on the ring, byte 235
float outside = Truth(24u, 80u);         // 0.12: just outside it, byte 31
float mean = 0.f;
for (uint32_t y = 80u; y < 84u; ++y)
    for (uint32_t x = 24u; x < 28u; ++x)
        mean += Truth(x, y) / 16.f;      // all 16 added: 0.710, byte 181: the input's pixel (6, 20)
```

The input is what a camera four times coarser would see: pixel (x, y) of the 64 x 64 input is the mean of the truth's
4 x 4 block from (4x, 4y). So every truth pixel adds a sixteenth of itself to the input's pixel (x / 4, y / 4), in
whole-number division. This block straddles the ring's edge, and its mean is neither side's value.

**The contract.** `"data"` makes the truth, 65,536 floats, and the input, 4,096. It also makes six host-visible storage
buffers:

- the input and the truth;
- [[layer]] 1 and [[layer]] 2, 256 halves each, straight from `kLayer1` and `kLayer2`;
- the upscaled picture, 4,096 rows of 16 floats, zeros;
- the errors, 64 pairs of floats, zeros.

The first buffer that cannot be made stops the rest and comes back as its error.

The weights are given: 256 halves a [[layer]], row-major, row the input (or the hidden unit), column the hidden unit
(or the output). A maintainer's program learned them from random shapes like the truth's (`renders/train153.py`; what
it printed is `renders/train153.out`); the app only uses them. `HostBuffer` (Step 9) makes each buffer from a
`std::span` of its data. `Result`'s `&&` ([Lesson 10](lesson:10#step-35), Step 35) chains the six `MoveInto`s: the
first error stops the rest.

@byhand
Q: Each truth pixel's whole value added, not a sixteenth?
A: The input's pixel (6, 20) would be 11.36, 16 times too large, and so every input. No run here measured it: checked only by reading.
Q: The truth's pixel (47, 190), and its input pixel?
A: 54 as a byte, on the dark side of a stripe's edge. Its input pixel, (11, 47), averages it with lighter ones: 199. "The stripes come back from their averages" reads what the network makes of it (Step 14).
Q: [[Layer]] 1 read transposed, or the two [[layers]] given in the other order?
A: The ring's edge and the stripes fail, 3 of 5 each time (runs b06 and b07). The three bars' checks still pass; each reads whether one pixel of a bar is lit, and no run here measured these bars' lengths.

**Also required.** The truth exactly as the README's code, and `Weights.hpp` as it is given. The upscaled picture and
the errors start as zeros; from Step 16 the shaders write all of both each frame, and no run here changed their start:
checked only by reading.

**Write** the step `"data"`, a private `MakeData()`, the six buffers as members, `Weights.hpp`, and in the unnamed
namespace the README's `Cover` and `Truth`.

@details Need a reminder? A span of an array
`std::span<const int>(a)` of `int a[4]` is a [[view]] of all four: the count comes from the array's type, so there is no
size to write. It works for an array declared `inline constexpr` in a header as well.
@end

@nudge
Which input pixel does the truth's pixel (26, 80) add to, and how much of itself?

@nudge
Six buffers, and the first that fails should stop the rest. Which operator of `Result` does that?

@mine

@seen Still stopped at stage 3: `RunApps` checks the shader before it runs the app, and `upscale.comp` is Step 14's.

## Step 14 · App B: two layers, through shared memory {think sim=14}

`Setup` gains a step `"upscale"`, which makes the network's set and pipeline, and each frame dispatches 64 groups, one
a row of the input. `Shaders/upscale.comp`, new: in each group the shader gathers the row's 64 neighbourhoods, runs
both [[layers]], and writes each pixel's 4 x 4 block to the upscaled picture. Nothing draws it yet.

**The contract.** `"upscale"` makes a set of six storage buffers at bindings 0 to 5: the input, the truth, [[layer]] 1,
[[layer]] 2, the upscaled picture, the errors. The set comes from an allocator sized for 2 sets of 6 storage buffers
and 1 storage image, the pipeline from `Shaders/upscale.comp`. Each frame binds both and dispatches 64, 1, 1, before
the clear.

**The maths, whole.** Local size 64: one group a row of the input, `gl_WorkGroupID.x`, and one invocation a pixel of
it, `gl_LocalInvocationID.x`. For the row, each [[layer]] is a product of 64 x 16 by 16 x 16, kept in shared arrays of
64 x 16, row r the row's pixel r.

- **The inputs.** Pixel i's input k is the input picture at `(i + k % 4 - 1, row + k / 4 - 1)`, each coordinate
  clamped to 0 to 63, as a half: `inputs(i, k)`, at `i * 16 + k`.
- **[[Layer]] 1 and the ReLU.** `hidden(r, j) = max(the sum over k of inputs(r, k) x w1(k, j), 0)`, rounded to a half:
  what [[layer]] 2's matrix hardware takes on the real path.
- **[[Layer]] 2.** `outputs(r, s) = the sum over j of hidden(r, j) x w2(j, s)`, kept as a `float`.
- **The block.** Pixel i's row of `outputs` is its 4 x 4 block: `outputs(i, s)` goes to the upscaled picture's element
  `(row * 64 + i) * 16 + s`.

The two products are shared out by hand, as a cooperative matrix's elements are spread over lanes that did not load
them. Invocation i computes elements i, i + 64, ..., i + 960 of each product, element e being row `e / 16`, column
`e % 16`. Those are rows of 16 different pixels, whose inputs other invocations gathered. That is why the products
need shared memory, and a `barrier()` ([Lesson 57](lesson:57#step-3), Step 3) between each write and the reads of it.
No invocation passes one until all 64 have reached it, so every invocation must reach each one.

@figure network

The invocation of the input's pixel (6, 20):

```
uint32_t i = 6u, row = 20u;                        // invocation 6 of group 20: the input's pixel (6, 20)
uint32_t k = 12u;                                  // its input 12: the first of the 4 x 4's last row
int x = std::clamp(int(i + k % 4u) - 1, 0, 63);    // 5: one pixel to the left
int y = std::clamp(int(row + k / 4u) - 1, 0, 63);  // 22: two rows down
uint32_t e = i + 5u * 64u;                         // 326: the sixth element invocation 6 computes of each product
uint32_t r = e / 16u, column = e % 16u;            // row 20, column 6: pixel 20's hidden unit 6, not pixel 6's
```

@question 0 0
**A corner.** For the input's pixel (0, 0), which x does input 0 read?
@hint
`0 + 0 % 4 - 1`, then the clamp.
@worked
-1, clamped to 0: a pixel at the picture's edge reads the edge for the neighbours it lacks. Work in `int`: in
unsigned arithmetic 0 - 1 is 4,294,967,295, and the clamp would give 63.
@end

@question 63 0
**The last element.** Invocation 63's last element of a product is `63 + 15 x 64`. Which row is it in?
@hint
Row `e / 16`.
@worked
`e = 1023`, row `1023 / 16 = 63`, column 15: the product's last element. The 64 invocations' 16 elements each are all
1,024, each once.
@end

@question 16 0
**Other pixels' rows.** In one product, in how many different rows does invocation 6 compute an element?
@hint
Its elements are 64 apart, and a row is 16 elements.
@worked
16: rows 0, 4, 8, ..., 60, column 6 of each. Row 6, its own pixel's, is not among them.
@end

@question 4 0
**Tiles.** A cooperative matrix here has 16 rows. How many tiles is one row's product of 64 x 16?
@hint
64 rows, 16 a tile.
@worked
`64 / 16 = 4`: Step 17's real path shares the four out by subgroup.
@end

**Write** the step `"upscale"`, `MakeUpscale()`, its members, the frame's dispatch, and `Shaders/upscale.comp`:

- version 460;
- `GL_EXT_shader_explicit_arithmetic_types_float16` and `GL_EXT_shader_16bit_storage`, required;
- local size 64;
- the input (binding 0, `float`), the [[layers]] (2 and 3, `float16_t`), the upscaled picture (4, `float`,
  `writeonly`);
- the shared `inputs` and `hidden` (`float16_t`) and `outputs` (`float`).

Its edge cases:

- the inputs at the picture's edges;
- a negative sum, and the half it is rounded to;
- `hidden[e]` and `outputs[e]`, written at e but read at `r * 16 + k`, other invocations' elements, and so the
  `barrier()`s.

@byhand
Q: What does the network put at the truth's pixel (26, 80)?
A: Output 2 of the input's pixel (6, 20): 0.866, the byte 221, where the truth is 235 and the input's pixel 181. Two of that pixel's 16 hidden units come out 0. "The network sharpens the ring's edge" reads it, from Step 15 on.
Q: No ReLU?
A: The stripes fail: pixel (303, 190) reads 156 where 84 belongs (run b05, 4 of 5; the same arithmetic on the CPU gives 156 too). Without it the two [[layers]] are one linear map, and the edge stays soft.
Q: The inputs written column by column, `inputs[k * 64 + i]`, and read row by row?
A: The ring's edge and the stripes fail, 26 and 225 where 221 and 84 belong (run b04, 3 of 5).
Q: No `barrier()` at all?
A: Stage 3 stops: "OpControlBarrier does not appear in the compiled shader", under "The rows in shared memory are whole before anyone reads them" (run b03).
Q: Only one `barrier()` left out: the one after the inputs, or the one after the hidden [[layer]]?
A: A read may then come before the write it needs, and the result is not defined. {os|Of four runs kept here, the first passed three times, 5 of 5, and failed once, 4 of 5 (run b01). The second failed every time, 3 of 5, the ring's edge white (run b02; `renders/barriers.out` has three of the four runs, `renders/appvariants.out` the other).|In the one run of each kept on Linux, the first passed, 5 of 5 (run b01), and the second failed, 4 of 5, the ring's edge 214 where 221 belongs (run b02; `renders/appvariants.out`). On Windows the first failed once in four runs.} Stage 3 sees only that some `barrier()` is there: each one alone is checked only by reading.

**Also required.** [[Layer]] 1's element (k, j) at `k * 16 + j` and [[layer]] 2's (j, s) at `j * 16 + s`: row-major, as
given (runs b06 and b07, Step 13).

@details Need a reminder? std::clamp
`std::clamp(v, lo, hi)`, from `<algorithm>`, gives `lo` when `v` is below `lo`, `hi` when `v` is above `hi`, and `v`
otherwise. All three arguments are of one type.
@end

@nudge
Which array does [[layer]] 2 read, and which invocation wrote the element it reads?

@nudge
A `clamp` of an unsigned number cannot see -1. What type does the subtraction need?

@mine

@seen Stage 3's check passes, and the app runs; stage 5's five fail: the target is still Step 12's grey, rgb(31, 31, 31).

## Step 15 · App B: the picture {quick sim=15}

`Setup` gains a step `"picture"`, as App A's Step 11: the picture, and the set and pipeline that write it. Each frame,
after the network: the barrier, the picture, and the blit onto the target, in place of Step 12's grey.
`Shaders/show.comp`, new, draws three panels for now: the input, the network's, the truth. The errors' panel stays
dark until Step 16. A pixel of the network's panel:

```
uint32_t x = 282u, y = 80u;                                 // a pixel of the picture, in the top right panel: the network's
uint32_t qx = x % 256u, qy = y % 256u;                      // (26, 80) within its panel
uint32_t pixel = (qy / 4u) * 64u + qx / 4u;                 // 1286: the input's pixel (6, 20)
uint32_t element = pixel * 16u + (qy % 4u) * 4u + qx % 4u;  // 20578: output 2 of that pixel's block
```

**The contract.** `"picture"` makes:

- the picture, as App A's;
- a set of the input, the truth, the upscaled picture and the errors at bindings 0 to 3 and the picture's view at
  binding 4, in `GENERAL`, from Step 14's allocator;
- a pipeline from `Shaders/show.comp`.

Each frame, after the network: Step 11's barrier, `show.comp` in 32 by 32
groups, and the blit, with the same layouts. `show.comp` stores a grey for each pixel, alpha 1, with q the pixel within
its panel:

- top left, the input's pixel `(q.x / 4, q.y / 4)`;
- top right, the upscaled picture's `element`;
- bottom left, the truth at q;
- bottom right, the background, (0.06, 0.07, 0.1).

@byhand
Q: Pixel (303, 190)?
A: The network's panel, q = (47, 190): output 11 of the input's pixel (11, 47), from `(190 % 4) * 4 + 47 % 4`. It stores 84, which "The stripes come back from their averages" reads.
Q: Pixel (26, 80), in the top left panel?
A: The input's pixel (6, 20), 181, as all 16 pixels of its block are: the nearest pixel's picture.
Q: The block's row and column swapped, `(q.x % 4) * 4 + q.y % 4`?
A: The trace's pixel would read output 8, not 2: every block mirrored about its diagonal. No run here measured it: checked only by reading.
Q: No barrier between the network and the picture?
A: Not measured in this app. App A's run a16 measured the same barrier left out: a read-after-write hazard, stage 4.

**Also required.** `show.comp` as the README gives it: version 460, local size 16 by 16, bindings 0 to 2 the three
buffers it reads, binding 4 the picture, `rgba8`, a `writeonly` `image2D`. Binding 3 is Step 16's.

**Write** the step `"picture"`, `MakePicture()`, its members, the frame's barrier, second dispatch and blit in place of
the clear, and `Shaders/show.comp`.

@mine

@seen The network's two checks pass, 2 of 5. The three bars' checks fail: their pixels read the background, rgb(15, 18, 26), until Step 16.

## Step 16 · App B: the errors, added up by a tree {think sim=16}

`upscale.comp` and `show.comp` again. Each invocation now measures its block against the truth: its 16 squared errors,
the network's and the nearest pixel's, as a pair. A tree in shared memory adds the group's 64 pairs into one, the
row's, which invocation 0 writes. `show.comp` draws a bar for each row and each of the two, and below them the same
over the whole picture. The tree, with whole numbers in place of the errors, and one bar:

```
std::array<float, 64> sums{};
for (uint32_t i = 0u; i < 64u; ++i)
    sums[i] = float(i + 1u);                       // 1, 2, ..., 64: stand-ins for the 64 invocations' errors
for (uint32_t stride = 32u; stride > 0u; stride /= 2u)
    for (uint32_t i = 0u; i < stride; ++i)
        sums[i] += sums[i + stride];               // stride 32 leaves 1 + 33 in sums[0]; all six leave 2080
float bar = 1000.f * std::sqrt(4.8428f / 1024.f);  // 68.8: row 8's network bar is lit where x is 0 to 68
```

A tree ([Lesson 58](lesson:58#step-2), Step 2) adds 64 numbers in six steps. The stride halves from 32 to 1, and at
each step the invocations below the stride each add the element a stride above their own into their own. In the trace
the array is `sums` and the inner loop stands for those invocations. In the shader the array is the shared `tree` and
they all run at once, so a `barrier()` follows every step ([Lesson 58](lesson:58#step-3), Step 3). A bar is lit from
its panel's left edge while x is below 1,000 times the square root of the sum over its pixels: the root-mean-square
error, 1,000 pixels a unit. Row 8's sum for the network is 4.8428 over its 1,024 pixels.

@figure tree

**The contract.** In `upscale.comp`, in place of the copy: output s of invocation i is copied as before and compared
with the truth's pixel `(4 i + s % 4, 4 row + s / 4)`. The pair (the output less it, squared; the input's pixel less
it, squared) is summed over the 16 into `tree[i]`. After a `barrier()` the tree adds the 64, and invocation 0 writes
`tree[0]` to the errors' element `row`. In `show.comp`, the bottom right panel: above line 192, row `q.y / 3`, whose
line `3 r` is the nearest pixel's bar, amber, `3 r + 1` the network's, cyan, and `3 r + 2` the background. From line
192 the 64 rows' pairs are added: lines 200 to 223 the nearest pixel's bar over 65,536 pixels, and 230 to 253 the
network's.

The second level of the sum ([Lesson 58](lesson:58#step-6), Step 6) is in `show.comp`. Every invocation that draws
the panel's last 64 lines adds the 64 rows' pairs for itself, 64 reads for each of 16,384 pixels.

@byhand
Q: Which truth pixel does invocation 6 of group 20 compare its output 6 with?
A: (26, 81): `4 x 6 + 6 % 4` and `4 x 20 + 6 / 4`, the truth's element `81 x 256 + 26`.
Q: The tree started at a stride of 16?
A: Half the pairs are never added: on the trace's numbers `sums[0]` ends as 528, 1 + 2 + ... + 32. In the app row 8's network bar is its left half's only, 45 pixels where 69 belong. So the pixel the check reads, 60, is dark: row 8 and both whole-picture bars fail (run b08, 2 of 5).
Q: No `barrier()` between the tree's steps?
A: An invocation may add an element its neighbour has not finished: not defined. In all four runs kept here, row 8 and both whole-picture bars failed (run b09, 2 of 5; `renders/barriers.out`).
Q: The `barrier()` inside the `if`?
A: Only the adding invocations reach it, and "behavior is undefined unless all invocations within Execution execute the same dynamic [[instance]] of this instruction" (the rule Lesson 57, Step 3 quoted). Here the same three failed in all four runs (run b12), though Lesson 58's App A passed with this mistake (its run a03): one tree on one GPU survived it.
Q: Invocation 0 writes its own pair, not `tree[0]`?
A: Row 8's bar is less than one pixel long: the same three fail (run b10).
Q: The whole picture's sums over 32 rows, not 64?
A: By the arithmetic the network's bar then ends at x = 37.7 and the nearest pixel's at 60.9. That is short of the pixels the checks read, 60 and 105: both whole-picture bars fail (run b11, 3 of 5). Over all 64 rows the arithmetic gives the network an error of 0.0642, lit where x is 0 to 64, and the nearest pixel 0.1109, lit where x is 0 to 110.

**Also required.** The bars' colours and lines as the README gives them: amber (1.0, 0.6, 0.15), cyan (0.2, 0.85,
1.0). The checks read row 8's network bar at the panel's pixel (60, 25), and the whole picture's two at (60, 240) and
(105, 210).

**Write** in `upscale.comp`: bindings 1, the truth, and 5, the errors (`vec2`, `writeonly`); the shared `tree`; the
comparison, the tree and invocation 0's write. In `show.comp`: binding 3; the two colours; a function of x, a sum, a
count and a colour; and the bottom right panel. The function gives the colour where the bar is lit and the background
elsewhere.

@nudge
The `if (i < stride)` guards the add. Does it guard the `barrier()` too?

@nudge
Which invocation holds the row's sum after the last step, and when may it write it?

@mine

@seen All five stages, 5 of 5: App B draws its four panels, on the emulated path.

## Step 17 · App B: the real path {think sim=17}

`Setup` gains a step `"path"`, after `"data"`: App A's Step 8 with one more test, subgroups no wider than the group.
The option `--emulated` again, and `"upscale"` then builds its pipeline from the path's shader.
`Shaders/upscale_coop.comp`, new, is `upscale.comp` with its two products done by cooperative matrices, a tile a
subgroup, from shared memory to shared memory.

**The contract.** `ChoosePath()` is App A's with these changes:

- the shader is `upscale_coop.comp`, logged as `upscale_coop.comp compiled: N words`;
- the optional features are `cooperativeMatrix` and `vulkanMemoryModel`;
- no `offered: ...` lines;
- after the shape, a `maxSubgroupSize` over 64 is one more reason, the README's last.

`"upscale"` takes `Shaders/upscale_coop.comp` when `real_` is true, else `Shaders/upscale.comp`.

`maxSubgroupSize` is read from a `VkPhysicalDeviceSubgroupSizeControlProperties` chained behind the stage's structure:
the group of 64 must be a multiple of every subgroup size the GPU may give it (Step 3). App A logs the shapes on the
same GPU, so App B does not.

**The maths, whole.** The row's 64 pixels are four tiles of 16 rows, and the group's subgroups share them out. A
subgroup takes tile `gl_SubgroupID`, then steps by `gl_NumSubgroups` while below 4: one subgroup of 64 lanes takes all
four, two of 32 take two each, four of 16 one each. The loop's count is the same for every lane of a subgroup, so each
matrix is held by a whole subgroup.

Tile t of a product is rows `16 t` to `16 t + 15`, 256 elements from element `256 t`, 16 a row, row-major. Its rows
are of `inputs` for [[layer]] 1 or `hidden` for [[layer]] 2, times all of that [[layer]]'s weights, `w1` or `w2`, into
the same rows of `outputs`, as floats. A cooperative matrix is loaded from shared memory and stored to it as from and
to a buffer.

[[Layer]] 1's result reaches [[layer]] 2 through the ReLU. Each element of `outputs`, negatives cut to 0, becomes a
half in `hidden`: elements e = i, i + 64, ... for invocation i, as in Step 14. Step 16's comparison and tree follow
as they are. Since the ReLU and the change to halves are done on what the subgroups stored, the only shape the GPU
must offer is the one App A uses.

On a GPU of 32 lanes:

```
uint32_t lanes = 32u, subgroups = 64u / lanes;  // a GPU of 32 lanes: 2 subgroups in the group, gl_NumSubgroups
uint32_t first = 1u;                            // subgroup 1 (its gl_SubgroupID) starts at tile 1
uint32_t second = first + subgroups;            // 3: its next tile
uint32_t third = second + subgroups;            // 5: not below 4, so it has no third
uint32_t element = second * 256u;               // 768: tile 3's first element in inputs, hidden and outputs
```

@question 4 0
**Idle subgroups.** With 8 lanes a group of 64 has 8 subgroups. How many of them take no tile?
@hint
Subgroup s starts at tile s.
@worked
Subgroups 4 to 7 start at 4 or more: those 4 take none, and subgroups 0 to 3 take one tile each.
@end

@question 4 0
**One subgroup.** With 64 lanes, how many tiles does subgroup 0 take?
@hint
`gl_NumSubgroups` is 1.
@worked
Tiles 0, 1, 2 and 3: all 4.
@end

@question 512 0
**Tile 2.** Tile 2's first element in `inputs`?
@hint
256 elements a tile.
@worked
`2 x 256 = 512`: the first input of the row's pixel 32.
@end

@question 8 0
**The instructions.** On that GPU of 64 lanes, how many `coopMatMulAdd`s run for one row of the input, both [[layers]]?
@hint
Four tiles a [[layer]].
@worked
`4 x 2 = 8`, where `upscale.comp`'s invocations do the two [[layers]]' 16,384 multiply-adds each one by one.
@end

**Write** the option, the step `"path"`, `ChoosePath()`, `real_` and `emulated_`, the pipeline's shader by path, and
`Shaders/upscale_coop.comp`: version 460; the five [[extensions]] of `grade_coop.comp`; `upscale.comp`'s bindings and
shared arrays. Its edge cases: the `barrier()`s, now that each product is a
loop whose count depends on the subgroup; each tile's accumulator; a subgroup that has no tile.

@byhand
Q: `upscale_coop.comp` without `GL_KHR_memory_scope_semantics`?
A: Stage 3 passes, since App B's spec checks `upscale.comp`. Stage 4 stops: `Setup` fails at its step `"path"` with `ShaderCompileFailed`, "'gl_ScopeSubgroup' : required extension not requested: GL_KHR_memory_scope_semantics" (run b15). Compiling the shader on every GPU is what catches it here.
Q: The real path taken without asking?
A: Stage 4: at the {os|module the layer reports the two errors|pipeline the layer reports the one error} of App A's run a12, and the run ends as failed (run b13).
Q: With 16 lanes, which tiles does subgroup 3 take?
A: Tile 3 only: its next would be 7. Four subgroups, one tile each.
Q: A GPU whose subgroups may be 128 lanes wide?
A: The emulated path, with the reason `this GPU's subgroups may be wider than a group of 64`: 64 is not a multiple of 128. No run here: checked only by reading.

**Also required.** The four tiles from `gl_SubgroupID`, stepping by `gl_NumSubgroups`; the loads and the store at
`256 t`, 16 elements a row, row-major: the same elements `upscale.comp` computes, in the same [[layout]]. Checked only
by reading here, and by the five checks on a GPU that takes the real path.

@nudge
A `barrier()` must be reached by every invocation of the group. Is that so inside a loop whose count depends on the
subgroup?

@nudge
Where must [[layer]] 1's result be before the ReLU can turn it into halves?

@mine

@seen The same 5 of 5: on the course's GPU the app takes the emulated path, as before, and now says so in its log.

# Run it

## Step 18 · Run it {quick}

```
RunApps.bat 153
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here, on lavapipe,
with the course's [[reference]] framework in place of yours; there both apps take the emulated path. In a window,
`RunApps.bat 153a window` and `RunApps.bat 153b window`; both finished apps ran so here, each capture checked against
its spec (`renders/window.out`):

@terminal renders/window.out 1-18

**On your GPU**, run `RunApps.bat 153`, then open each app's log,
`Apps\153a\Output\RunApps\Grade.log` and `Apps\153b\Output\RunApps\Upscaler.log`. What to expect there, not run:

- App A's lines `offered: ...`, one for each shape the driver lists, among them, if it offers the shape both apps need,
  `offered: 16 x 16 x 16, A fp16, B fp16, C fp32, result fp32, subgroup scope`;
- then `path: real, cooperative matrices 16 x 16 x 16, fp16 x fp16 -> fp32, subgroup scope` in both logs;
- in App A's, a `subgroups:` line with your GPU's sizes.

Then every check should pass as it does here: the checks were written for
both paths (Step 2). If a log says `path: emulated`, the reason after it says which test failed. If a check fails on
the real path only, run that app again with `--emulated` and compare the two pictures: the difference is the real
path's. `RunApps` passes no options of yours, so run the program it built, `Apps\153a\Build\app.exe --emulated`, from
the course's folder.

@box At work
A learned denoiser or upscaler can run its [[layers]] as App B does: each [[layer]] a matrix product of many pixels'
features by a matrix of weights, cut into tiles the matrix hardware takes. The extension began as NVIDIA's,
`VK_NV_cooperative_matrix`, and became the Khronos extension `VK_KHR_cooperative_matrix` in 2023 (the registry's
version history). Each device lists its own shapes: code that asks first, as these apps do, runs on any device that
lists the shape it needs, and keeps a path for those that list none. Which renderers use it, and which vendors'
drivers offer it today, was not checked here.
@end

# Where this shows up next

- [Lesson 154](lesson:154) is the capstone, whose warm-up is a matrix product with a mistake in it.
