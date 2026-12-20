lesson: 21
title: Shaders and the pipeline builder
emoji: 🧱
kind: Engine
time: about four and three-quarter hours, in three sittings: the warm-up and Steps 1 to 11 (what a pipeline is made of, then shader code), Steps 12 to 20 (the description, the assembly and the setters), Steps 21 to 27 (the checks, the hash, Build, compute, and a buffer that binds itself). Steps 11 and 20 are good places to stop.
shape: 4

# Warm-up

One fixit from Lesson 17, about fifteen minutes. A colleague's stage check passes all three of their tests and is
still wrong: before you write a test, read their loop and say whose list it walks.

@fixit 17b

# Before you start

@outcome
The framework's pipeline builder. Shader code comes from a GLSL file compiled while the program runs, from a `.spv`
file, or from SPIR-V words already in memory. A description holds every fixed choice of a draw, is checked before
anything is created, and is built into a pipeline the GPU draws with. Fifteen of the 50 tests need a GPU, and eleven
of those draw and judge the picture.

**Time:** about four and three-quarter hours, in three sittings:

- the warm-up and Steps 1 to 11 (what a pipeline is made of, then shader code)
- Steps 12 to 20 (the description, the assembly and the setters)
- Steps 21 to 27 (the checks, the hash, Build, compute, and a buffer that binds itself)

Steps 11 and 20 are good places to stop.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One object for every fixed choice of a draw {background}

**What it is for.** A draw call says how many vertices to draw, and nothing else: `vkCmdDraw(commandBuffer, 3, 1, 0, 0)`
draws 3 vertices, once. Which shaders run on them, which pixels they cover and what colour lands there all come from
the {{pipeline|pipeline|pipeline,pipelines|One Vulkan object holding every fixed choice of a draw: its shader stages, how vertices are read and assembled, rasterisation, multisampling, the depth and stencil tests, blending, the attachments' formats and the layout of what the shaders read. Made once, then bound before drawing.}}
bound before it: one Vulkan object that holds every fixed choice of a draw.

**Where it sits.** One call, `vkCreateGraphicsPipelines`, reads them all from one structure and the structures it
points at, one box per group of choices:

@figure createinfo

Most are new words. Each, with the minimum this lesson needs and where its full story is:

| Choice | What it decides | An example | Set in | Full story |
|---|---|---|---|---|
| shader stages | which shaders run: a vertex shader, a fragment shader, sometimes more | `lit.vert` and `lit.frag` | Step 14 | Lessons 02 and 03 |
| vertex input | how the vertex shader's inputs are read from buffers: a *binding* is one buffer read in steps of a fixed size (its *stride*), an *attribute* one input inside a step | a position, 12 bytes into each 32-byte vertex | Step 16 | Lesson 03, Step 3 (locations) |
| topology | how the vertices are grouped: in threes into triangles, in twos into lines, ... | a triangle list | Step 16 | Lesson 22 |
| rasterisation | which triangles are kept and how they are filled: *culling* throws away the triangles that face away from you, and the *front face* says which order of the corners counts as facing you | back faces culled | Step 17 | Lesson 08, Step 4 showed culling; Lessons 23 to 25 |
| multisampling | how many samples a pixel is tested at | 1, or 4 | Step 18 | Lesson 45 |
| depth and stencil | the *depth test* compares a fragment's depth with the depth already stored at its pixel, by a comparison you choose: with `LESS`, only the nearest [[surface]] drawn there is kept; the *stencil test* keeps or drops a pixel by a small number stored for it | the depth test on, `LESS` | Step 19 | Lesson 08, Step 4 (the depth test) |
| blending | how the colour a fragment shader writes is mixed with the colour already there | half see-through glass | Steps 12 and 15 | Lesson 44 |
| attachments | the images a draw writes into, by format: one or more *colour attachments*, a depth one, a stencil one | one `R8G8B8A8_UNORM` colour attachment | Steps 15 and 19 | Lesson 26 makes images |
| pipeline layout | what the shaders read from outside: here, the push-constant ranges | 16 bytes for the fragment shader | Step 20 | Lesson 30 |
| dynamic state | the few choices that are not fixed: given while drawing instead | the viewport and the scissor | Step 20 | Lesson 18, Step 1 (viewport and scissor) |

Vulkan's name for drawing straight into images named while recording, with no separate object describing them, is
*dynamic rendering*. Your framework draws that way, so the pipeline says the attachments' formats itself.

**One pipeline, by numbers.** The pipeline most GPU tests draw with has two shader stages given as SPIR-V words, a
16-byte push-constant range for the fragment shader, culling off, and one colour attachment. On the course's GPU it
took 0.8 ms to build, by the tests' own log:

@terminal sim/final.txt 16-16

It is made once, before any draw, because making it is when the driver turns the SPIR-V into the GPU's own
instructions ([Lesson 02, Step 6](lesson:2#step-6)), for exactly these choices: another choice is another pipeline.
Dynamic state is the exception, and the builder lists two by default, the viewport and the scissor, because the window's
size is not known when a pipeline is made.

Built from GLSL files, the same kind of pipeline took far longer, because `Build` compiled both shaders first:

@terminal sim/final.txt 81-81

@details Deeper: on a hardware GPU
A hardware GPU's driver does more work when a pipeline is made, and was not measured here. Lesson 47 keeps that work
between runs, with a pipeline cache.
@end

## Step 2 · Structures that point at each other {background}

**What it is for.** Every arrow in Step 1's figure is a pointer, and Vulkan reads through them only during the one
call. Until then, everything they point at must still be where it was.

**One pointer, by numbers.** A `std::vector` keeps its elements in one block of memory. When it runs out of room it
moves them to a bigger block and frees the old one, so a pointer taken before then points at freed memory:

```
std::vector<VkFormat> formats;
formats.reserve(1);                             // room for one
formats.push_back(VK_FORMAT_R8G8B8A8_UNORM);    // formats: R8G8B8A8_UNORM, in block A
const VkFormat* first = formats.data();         // first points into block A
formats.push_back(VK_FORMAT_D32_SFLOAT);        // no room: both moved to a bigger block B, block A freed
                                                // first still points into block A
```

**Where it sits.** So the builder keeps two things apart:

@figure descassembly

The *description*, `GraphicsPipelineDesc`, is plain data: vectors of stages, bindings and attachments, numbers, and
three of Vulkan's own state structures held whole (rasterisation, multisample, depth and stencil). Nothing in it points
into itself, so it can be copied, kept and grown. Every setter writes only the description.

The *assembly*, `GraphicsPipelineAssembly`, holds the structures that point at each other, made from a description by
`AssembleGraphicsPipeline` just before the call. It can be neither copied nor moved: every structure in it points at
others in it, and a copy's pointers would still aim into the original. A `static_assert` in the tests checks that
when they are compiled.

## Step 3 · Where a shader's code comes from {background}

A stage names its code in one of three ways, and `Build` turns each into a *module*, the object Vulkan builds
pipelines from:

@figure sources

- **A file**, the usual way. Its name says its stage by glslang's convention (`.vert`, `.frag`, `.comp`, ...), looking
  past a final `.spv`, so `lit.frag.spv` is a fragment shader too. A `.spv` file is read and checked; any other file
  is GLSL, compiled there and then. [Lesson 02, Step 6](lesson:2#step-6) said that from this lesson your framework can
  compile shaders while it runs: edit the file, run again, and the change is there.
- **SPIR-V words in memory.** The tests use these, compiled ahead of time into `Test21Spirv.hpp`, so most pipeline
  tests need no compiler.
- **A module of yours**, made with `ShaderModule::Create` and kept, so that many pipelines can share it. `Build` uses it
  as it is and never destroys it.

The compiler is *shaderc*, a library that comes with the Vulkan SDK. `TestEngine.bat` links the SDK's when it finds it
(`Include\shaderc\shaderc.hpp` and `Lib\shaderc_shared.lib`, under `VULKAN_SDK`). Without shaderc everything else
still builds, and `.spv` files still load; one test, "The shader compiler is available", fails to say so.

## Step 4 · What Vulkan does with a wrong description {background}

A description can be wrong in ways the compiler cannot see:

- an attribute that reads a binding never added
- two attributes on one location
- a depth test with no depth attachment
- a pipeline with no colour attachment drawn into a rendering that has one

Breaking one of Vulkan's rules is *undefined*: the driver may do anything.

Here is what happened when each of those four was created without the builder's checks. The machine was the course's:
Windows 11 with Mesa's lavapipe (a software GPU, `llvmpipe (LLVM 21.1.7, 256 bits)`, Vulkan 1.4.318), with the
validation layer 1.4.357 on. The program is the course authors' own, built against a finished framework. It gets
its device as the GPU tests do, so two messengers hear the layer. FRG's own answers `VK_FALSE` (report, and let the
call go on). The tests' own answers `VK_TRUE` (report, then stop the call; [Lesson 108](lesson:108#step-3), Step 3,
measures both):

@terminal renders/make.out 1-34

The run's last lines name the layer and the GPU it used:

@terminal renders/make.out 35-38

Read it case by case:

| Case | What the layer did | What was created | What was drawn |
|---|---|---|---|
| attribute on binding 7 | reported `VUID-VkPipelineVertexInputStateCreateInfo-binding-00615`; the tests' messenger stopped the call | nothing: `VK_ERROR_VALIDATION_FAILED` | |
| two attributes at location 0 | reported `...-pVertexAttributeDescriptions-00617`, and stopped it | nothing | |
| depth test, no depth attachment | nothing to report | a pipeline, `VK_SUCCESS` | the far [[surface]], drawn last, over the near one |
| no colour attachment | nothing at creation; at the draw, `VUID-vkCmdDraw-colorAttachmentCount-06179`, and the draw was left out | a pipeline | the clear colour |

The first two refusals are the layer's own, made only while it is on and a messenger asks for them. With FRG's
messenger alone, or with the layer off as in a program shipped to players, the call goes to the driver. What this
driver does then was not measured. The depth test's row breaks no rule at all: the specification (Vulkan-Docs 1.4.357)
says "If there is no depth attachment then the depth test is skipped". It looks like a depth [[buffer]] bug and is a
pipeline bug.

So the builder checks what it can before anything is created, in `Validate`: with no device, layer or not, naming the
missing piece. For the depth test it is the only check there is.

@details Deeper: the missing colour attachment, in detail
Unless the `dynamicRenderingUnusedAttachments` feature is on (your framework does not turn it on), a draw's colour
attachment count must match the pipeline's. `Validate` catches a missing colour attachment only when there is no depth
or stencil format either, because a depth-only pipeline is allowed (Step 5). One drawn into a rendering that has a
colour attachment passes `Validate`, and only the draw's rule above is left to report it; that case itself was not run.
@end

## Step 5 · The rules Validate keeps {background}

| Rule | Why it is checked |
|---|---|
| a vertex stage (or a mesh stage), and a fragment stage whenever there is a colour attachment | a graphics pipeline needs a vertex or mesh stage (`VUID-VkGraphicsPipelineCreateInfo-stage-02096`). A colour attachment needs a fragment shader to write it; a depth-only pass, such as a shadow map, needs none |
| each stage with exactly one source | a stage with no code cannot be built |
| tessellation shaders and patch control points together, or neither | tessellation shaders turn each patch of control points into new points, lines or triangles ([Lesson 22, Step 5](lesson:22#step-5)); they need the number of points in a patch, and points given without them would be ignored |
| a colour attachment, or a depth or stencil format | a pipeline with none of them would write nothing |
| a depth format whenever the depth test is on; a stencil format whenever the stencil test is | Step 4: the test is otherwise silently off |
| every attribute's binding added; no two attributes at one location | Step 4: only the validation layer says so, and only when it is on |
| push constants within 128 bytes | below |
| `SetLayout` given, and no set layouts or push-constant ranges added | a [[layout]] of yours is used as it is, so ranges added beside it would be ignored |
| no DERIVATIVE flag without a base pipeline | a *derivative* pipeline is made as a variation of another, its *base*; Vulkan forbids the flag with no base (`VUID-VkGraphicsPipelineCreateInfo-flags-07984`), and `SetBasePipeline` asks for a derivative |

**The 128 bytes.** How much push-constant memory a device has is its `maxPushConstantsSize`. Vulkan 1.0 to 1.3
guarantee at least 128 bytes, and Vulkan 1.4 raised the floor to 256. The course's GPU has 256 (the second line of
Step 4's output). FRG asks for Vulkan 1.4 but accepts a 1.3 device. `Validate` has no device to ask, so it checks
the floor every accepted device meets. A range past 128 works on the machine you wrote it on and fails on one with
only 128.

## Step 6 · A number for a whole description {background}

**What it is for.** An engine with many materials builds many pipelines, and two materials often need the same one.
`Hash` makes one 64-bit number of a whole description, so a pipeline already built can be looked up by it instead of
built again.

**One rule, by numbers.** Two builders that add the same two attributes in the other order describe one pipeline, so
they must get one number:

@figure hashing

The same goes for the stages, the bindings, the push-constant ranges and the dynamic states. The order they were added
in is not part of the pipeline, so they are sorted before they are mixed in.

The number is the same for two builders that describe the same pipeline, and almost always different when any setting
differs. "Almost": 64 bits cannot tell every description apart, so a table that must never hand out the wrong pipeline
also compares the descriptions whenever it finds a match.

# Part 2 · Where the code goes

## Step 7 · Four new files, and one of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Shaders/ShaderModule.cpp` (new) | stages and their names, compiling GLSL, loading code, `ShaderModule` | 8 to 11 |
| `frg/src/Shaders/PipelineVariants.cpp` (new) | `Specialization::Info`, the one function of that file this lesson needs; Lesson 99 writes the rest | 12 |
| `frg/src/Pipelines/GraphicsPipelineBuilder.cpp` (new) | blend modes, the description, the assembly, every setter, the checks, the hash, `Build`, the compute description | 12 to 22, 24, 25 |
| `frg/src/Pipelines/Pipeline.cpp` (new) | `Pipeline`: its deleters and accessors; Lesson 47 adds the cache | 23 |
| `frg/src/Resources/Buffer.cpp` (yours, from Lesson 15) | `Buffer::BindAsVertexBuffer` and `BindAsIndexBuffer` | 26 |

`ShaderModule.hpp`, `GraphicsPipelineBuilder.hpp`, `Pipeline.hpp`, `PipelineVariants.hpp` and `Buffer.hpp` declare all
of it. Run `TestEngine.bat 21` before writing anything. All 50 tests wait, each for the first function it needs, and the
functions to write come after the results:

@terminal sim/step-0.txt 4-9

@terminal sim/step-0.txt 107-115

The list has 90 functions. It cannot list what nothing calls yet, so these come in the steps too:

- `ShaderModule::Create(const Device&, const ShaderCode&)`
- the `FromFile` that takes no stage
- `AddColorAttachment` with a blend state of your own
- two private [[helpers]], `AddStage` and `LastStage`

# Part 3 · Build it
## Step 8 · Stages and their names {quick sim=8} `VkShaderStageFlagBits ToVulkan(ShaderStage stage) noexcept;   std::string_view NameOf(ShaderStage stage) noexcept;   std::optional<ShaderStage> StageFromExtension(const std::filesystem::path& path);`

Three small functions that start the new file `frg/src/Shaders/ShaderModule.cpp`, inside `namespace FRG::Shaders`.
FRG names a stage with its own enum, `ShaderStage`, of fourteen values. A pipeline needs Vulkan's bit for the stage, a
message needs words a person reads, and a file's name says which stage it holds:

```
VkShaderStageFlagBits bit = ToVulkan(ShaderStage::TessControl);   // VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT
std::string_view name = NameOf(ShaderStage::TessControl);         // "Tessellation control"
auto a = StageFromExtension("shaders/lit.frag");    // Fragment
auto b = StageFromExtension("lit.frag.spv");        // Fragment: the final .spv is looked past
auto c = StageFromExtension("common.glsl");         // empty: .glsl names no stage
auto d = StageFromExtension("shader.spv");          // empty: past the .spv, "shader" has no extension
```

`StageFromExtension` answers with a `std::optional<ShaderStage>`: a stage, or *empty*, meaning the name says none.

**The contract.** `ToVulkan` and `NameOf` give each stage its bit and its name. `StageFromExtension` reads the stage from
the last extension, or from the one before a final `.spv`, and is empty when that names no stage.

The fourteen, exactly as the tests and the later messages use them:

| The stage | `ToVulkan` | `NameOf` | Extension |
|---|---|---|---|
| `ShaderStage::Vertex` | `VK_SHADER_STAGE_VERTEX_BIT` | `"Vertex"` | `.vert` |
| `ShaderStage::Fragment` | `VK_SHADER_STAGE_FRAGMENT_BIT` | `"Fragment"` | `.frag` |
| `ShaderStage::Compute` | `VK_SHADER_STAGE_COMPUTE_BIT` | `"Compute"` | `.comp` |
| `ShaderStage::Geometry` | `VK_SHADER_STAGE_GEOMETRY_BIT` | `"Geometry"` | `.geom` |
| `ShaderStage::TessControl` | `VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT` | `"Tessellation control"` | `.tesc` |
| `ShaderStage::TessEval` | `VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT` | `"Tessellation evaluation"` | `.tese` |
| `ShaderStage::Task` | `VK_SHADER_STAGE_TASK_BIT_EXT` | `"Task"` | `.task` |
| `ShaderStage::Mesh` | `VK_SHADER_STAGE_MESH_BIT_EXT` | `"Mesh"` | `.mesh` |
| `ShaderStage::RayGeneration` | `VK_SHADER_STAGE_RAYGEN_BIT_KHR` | `"Ray generation"` | `.rgen` |
| `ShaderStage::AnyHit` | `VK_SHADER_STAGE_ANY_HIT_BIT_KHR` | `"Any-hit"` | `.rahit` |
| `ShaderStage::ClosestHit` | `VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR` | `"Closest-hit"` | `.rchit` |
| `ShaderStage::Miss` | `VK_SHADER_STAGE_MISS_BIT_KHR` | `"Miss"` | `.rmiss` |
| `ShaderStage::Intersection` | `VK_SHADER_STAGE_INTERSECTION_BIT_KHR` | `"Intersection"` | `.rint` |
| `ShaderStage::Callable` | `VK_SHADER_STAGE_CALLABLE_BIT_KHR` | `"Callable"` | `.rcall` |

@byhand
Q: `StageFromExtension("notes.frag.txt")`?
A: Empty. Its last extension is `.txt`, which is not `.spv`, so `.frag` is never looked at.
Q: A version reads only the last extension. Which line of the trace gives another answer?
A: `b`: `lit.frag.spv` comes back empty, since `.spv` alone names no stage.
Q: `ToVulkan` is a `switch` with one case for every stage. Why no `default`?
A: Without one, the compiler can name any stage a `switch` leaves out, one added to the enum later, say; a `default` would silence it. MSVC 19.51's `cl` does so only with its warning C4062 turned on, and `TestEngine.bat` leaves it off, so its build says nothing. It is turned on with `/w34062`: the 3 is the warning level C4062 is given, so `/W3` shows it. With Compute left out, cl says "warning C4062: enumerator 'FRG::Shaders::ShaderStage::Compute' in switch of enum 'FRG::Shaders::ShaderStage' is not handled"; with a `default` added, nothing (`renders/switch.out`).

**Also required.** At the top of the file, inside the namespace, `FRG_LOG_CATEGORY_FILE(Shader)`
([Lesson 05, Step 5](lesson:5#step-5)): every function after these logs, and Step 10's test checks that the category is
`Shader`. C++ wants a `return` after a `switch` whose cases all return; no stage reaches it.

@details Need a reminder? std::optional
`std::optional<T>` holds a `T`, or nothing. `return std::nullopt;` returns nothing; `return value;` returns a value.
`if (a)` asks whether there is one, and `*a` reads it.
@end

@nudge
`std::filesystem::path` has a member that gives the last extension with its dot, and one that gives the name without
it. Which two, and what are they for `lit.frag.spv`?

@nudge
Fourteen extensions and fourteen stages: where can they live so that one loop compares a name against all of them?

@mine

@seen Two: the names and bits of the stages, and the extensions.

## Step 9 · Compiling GLSL {think sim=9} `bool ShaderCompilerAvailable() noexcept;   Result<ShaderCode> CompileGlsl(std::string_view source, ShaderStage stage, const std::filesystem::path& name, std::span<const ShaderDefine> defines = {});`

`CompileGlsl` turns GLSL text into SPIR-V words while the program runs, with shaderc (Step 3). A build may lack
shaderc, so `ShaderCompilerAvailable` says whether this one has it. The result is a `ShaderCode` (in the header): the
words, the stage, where they came from, whether they were compiled here, and how long that took.

`name` is normally the file's full path. It is written in every message the compiler makes, so an error reads
"C:/Users/you/demo/lit.frag:4: error: ...", which an editor turns into a link to the line.

```
std::string source = "#version 460\n"
                     "layout(location = 0) out vec4 colour;\n"
                     "void main() { colour = vec4(1.0, 0.5, 0.25, 1.0); }\n";
Result<ShaderCode> code = CompileGlsl(source, ShaderStage::Fragment, "C:/frg-lesson21/ok.frag");
    // code: 183 words, the first 0x07230203; stage Fragment; compiled true;
    //       source "C:/frg-lesson21/ok.frag"; milliseconds, how long it took
    // the log: one record, Info, category Shader,
    //   "Fragment shader compiled: C:/frg-lesson21/ok.frag (732 bytes of SPIR-V, " then the time and " ms)"
```

**The contract.** The words for that stage, or `ShaderCompileFailed` with the compiler's messages, their trailing
newlines removed. One record either way, at Info or at Error, as the trace and the table show.

The bytes are four a word, a comma before each group of three digits. The tests' log on the course's machine shows
`1,568 bytes` for 392 words; the size depends on the file's full name, which is in the debug information. The time is
in milliseconds, to one decimal. A failure's record is `Fragment shader failed to compile: `, the name, a newline,
then the messages.

| Called with | What comes back |
|---|---|
| line 4 of `broken.frag` is `colour = normalise(vec4(1.0));` | `ShaderCompileFailed`; its detail begins `C:/frg-lesson21/broken.frag:4: error: 'normalise' : no matching overloaded function found` |
| `tint.frag`, which stops with `#error` unless `TINT` is defined; no defines | `ShaderCompileFailed`; its detail begins `C:/frg-lesson21/tint.frag:3: error: '#error' : TINT must be defined` |
| the same, with the define `{"TINT", "0.5"}` | the words |
| `uses.frag`, which has `#include "colour.glsl"`, with `colour.glsl` in the same folder; the program running in another folder | the words |
| any of these, in a build without shaderc | `NotSupported`: `compiling C:/frg-lesson21/ok.frag needs shaderc, which this build does not have: load a .spv instead`, logged at Error |

A define is a `ShaderDefine` (in the header): a name and a value, as if the file began `#define TINT 0.5`.

**How `#include` works with shaderc.** shaderc opens no files itself. It asks an object of yours, an *includer*, derived
from `shaderc::CompileOptions::IncluderInterface`, with two functions:

@figure includer

`GetInclude(requested, type, requesting, depth)` is asked once per `#include`. `requested` is the name written;
`type` says `"colour.glsl"` (relative: beside `requesting`, the file that asks) or `<colour.glsl>` (as given). It
answers with a pointer to a `shaderc_include_result`: the file's full name and its text, each a pointer and a length,
and a `user_data` pointer of yours. shaderc reads the answer until it hands it back through `ReleaseInclude(result)`.
A file that cannot be opened is answered with an empty name, shaderc's sign of "not found", and the text
`"cannot open "` and its full path.

@byhand
Q: Where must the name and the text the answer points at live, and who frees them?
A: On the heap, in an object `GetInclude` makes with `new`: a local would be gone when `GetInclude` returns, while shaderc still reads it. `ReleaseInclude` deletes it, found through `user_data`.
Q: A version forgets to pass the defines to shaderc. Which row of the table changes?
A: The third: `tint.frag` with `TINT` defined still stops at its `#error`.
Q: A version opens `#include "colour.glsl"` from the folder the program runs in. Which row changes?
A: The fourth: `colour.glsl` is not there, so `uses.frag` fails to compile.
Q: The broken shader's compile fails. How many records are in the log, at which level?
A: One, at Error, starting "Fragment shader failed to compile: C:/frg-lesson21/broken.frag" and a newline, then the messages.

**Also required.**

- Everything that names shaderc, `<shaderc/shaderc.hpp>` included, inside one
  `#if defined(FRG_HAS_SHADERC) && FRG_HAS_SHADERC`; `ShaderCompilerAvailable` is `true` under it.
- Each stage compiled as its own kind (`shaderc_vertex_shader`, and one for each of the other thirteen).
- The target Vulkan 1.3 (`shaderc_target_env_vulkan`, `shaderc_env_version_vulkan_1_3`), the oldest FRG accepts, with
  debug information for a frame debugger; the entry point `"main"`; the name as `name.generic_string()`. The target,
  the debug information and the trailing newlines are checked only by reading them (`renders/mutations.out`).

@details Need a reminder? #if and a macro's value
`#if defined(X) && X` keeps the lines up to its `#else` or `#endif` only when the macro `X` is defined and not 0. The
build defines `FRG_HAS_SHADERC` as 1 when it finds shaderc (`-DFRG_HAS_SHADERC=1`), and not at all otherwise.
@end

@details Deeper: what shaderc does with the answer
The name you answer with is the one the compiler's messages use for lines of the included file: an error on line 1 of
`bad.glsl`, included by `usesbad.frag`, is reported as `C:/frg-lesson21/bad.glsl:1: error: ...`. That is why it is the
full path.
@end

@nudge
shaderc's C++ header has one class that holds the choices of a compile and one that compiles. Which of the contract's
choices go into the first?

@nudge
The success line needs the byte count with commas and the time to one decimal, and Step 10 needs the same. What small
[[helpers]], in an unnamed namespace, would both steps share?

@nudge
In the `#else` branch the function no longer uses `source`, `stage` or `defines`. How do you keep the compiler from
warning about them?

@mine

@seen Three: the compiler is available. The tests that compile do it through `LoadShaderCode`, next.

## Step 10 · Loading a shader's code {think sim=10} `Result<ShaderCode> LoadShaderCode(const std::filesystem::path& path, ShaderStage stage, std::span<const ShaderDefine> defines = {});   Result<ShaderCode> LoadShaderCode(const std::filesystem::path& path, std::span<const ShaderDefine> defines = {});`

`LoadShaderCode` reads a shader file. A `.spv` file is SPIR-V already ([Lesson 17, Step 2](lesson:17#step-2): a list
of 32-bit words, the first of them the magic number `0x07230203`): it is checked and copied into words. Any other file
is GLSL, and goes to Step 9's `CompileGlsl`. The first form is given the stage; the second takes it from the name
(Step 8).

In this trace `C:/frg-lesson21/ok.frag` holds Step 9's GLSL, and `ok.frag.spv` the 183 words Step 9 compiled from it:

```
Result<ShaderCode> code = LoadShaderCode("C:/frg-lesson21/ok.frag");
    // compiled by CompileGlsl: 183 words, stage Fragment, from the name; compiled true
Result<ShaderCode> spv = LoadShaderCode("C:/frg-lesson21/ok.frag.spv");
    // the same 183 words; stage Fragment; compiled false
    // the log, at Info: "Fragment shader loaded: C:/frg-lesson21/ok.frag.spv (732 bytes of SPIR-V)"
Result<ShaderCode> gone = LoadShaderCode("C:/frg-lesson21/sub/../gone.frag");
    // FileNotFound: "C:/frg-lesson21/gone.frag (no such file)", logged once, at Error
```

**The contract.** The path made absolute first, without "." or "..", named in full in every message; each error made
here logged once, at Error; for a GLSL file, the result of `CompileGlsl`, returned as it is.

| The file | What comes back |
|---|---|
| `odd.spv`, 5 bytes | `InvalidSpirv`: `C:/frg-lesson21/odd.spv: 5 bytes is not a whole number of 4-byte words` |
| `text.spv`, the 16 bytes `void main() {}` and two newlines | `InvalidSpirv`: `C:/frg-lesson21/text.spv: not SPIR-V (its first word is 0x64696F76, not 0x07230203)` |
| `common.glsl`, no stage given | `InvalidArgument`: `C:/frg-lesson21/common.glsl: the extension names no shader stage (.vert, .frag, .comp, ...): give the stage` |
| `broken.frag` (Step 9's) | `ShaderCompileFailed`: `CompileGlsl`'s error, as it was |
| `shaders/gone.frag`, relative | `FileNotFound`: the folder the program runs in, then `shaders/gone.frag (no such file)` |
| an empty `.spv` | `InvalidSpirv`: `0 bytes is not a whole number of 4-byte words` |

A `.spv` loaded is logged at Info, as `Fragment shader loaded: C:/frg-lesson21/p.frag.spv (504 bytes of SPIR-V)`, the
size grouped as in Step 9.

@byhand
Q: `text.spv` is 16 bytes. Which check refuses it, and which lets it through?
A: Its size is four whole words, so that check lets it through; its first word is not the magic number.
Q: Why does `text.spv`'s first word print as `0x64696F76`?
A: Its first four bytes are `v`, `o`, `i`, `d`: `76`, `6F`, `69`, `64`. Read as one little-endian word the last byte is the highest, so the word is `0x64696F76`. Letters in the word tell a person they gave a text file.
Q: Which must be checked first, the size or the magic number? Think of a 2-byte file.
A: The size: a file of fewer than four bytes has no first word to read.
Q: A version logs the error `CompileGlsl` returned before returning it. How many records does `broken.frag` leave?
A: Two Error records for one mistake, where the tests expect one.

**Also required.** The bytes reach the words through `std::memcpy`, never a cast. The file's bytes sit in a
[[buffer]] of `char` with no promise of 4-byte alignment, and reading them as `uint32_t` through a pointer cast is
undefined in C++. No test looks for a cast. A `.spv` loaded keeps the full path as its source, `compiled` false,
and the time.

@details Need a reminder? Reading a whole file
`std::ifstream in(path, std::ios::binary);` opens a file for reading as bytes, and `if (!in)` asks whether that
failed. `std::filesystem::absolute(path, ec)` makes a path absolute, putting any failure in the `std::error_code ec`
instead of throwing; `lexically_normal()` removes "." and "..".
@end

@nudge
Every refusal here does the same three things: make the error, log it, return it. What small piece of code inside the
function would let each refusal be one line?

@nudge
A path does not join text with `+`. What string do you build each message from?

@nudge
The second form only has to find the stage. Once it has one, what does it call?

@mine

@seen Ten: every shader-code test. Compiling, the compile error, the defines and the include, the `.spv`, and the three refusals.

## Step 11 · The shader module {quick sim=11} `static Core::Result<ShaderModule> Create(const Devices::Device& device, std::span<const uint32_t> spirv, ShaderStage stage);   static Core::Result<ShaderModule> Create(const Devices::Device& device, const ShaderCode& code);   static Core::Result<ShaderModule> FromFile(const Devices::Device& device, const std::filesystem::path& path, ShaderStage stage);   static Core::Result<ShaderModule> FromFile(const Devices::Device& device, const std::filesystem::path& path);`

A `ShaderModule` owns one `VkShaderModule`, made by `vkCreateShaderModule` from SPIR-V words. It keeps its stage and
a copy of its words: the driver's copy cannot be read back, and reflection (Lesson 17) reads the words later. The
handle is held in a `UniqueHandle` ([Lesson 01](lesson:1#step-5), which destroys it through its deleter), and the
deleter, `ModuleDeleter`, keeps the device it calls `vkDestroyShaderModule` with. `device` here is a `Device`, Lesson
10's object for the GPU in use, and `code` the `ShaderCode` of Step 10's trace:

```
Result<ShaderModule> module = ShaderModule::Create(device, *code);
    // module->Handle(): a VkShaderModule, not VK_NULL_HANDLE; Stage() Fragment; Spirv() 183 words
const uint32_t cut[] = {0x07230203u, 0x00010600u, 0u};
Result<ShaderModule> tooShort = ShaderModule::Create(device, cut, ShaderStage::Vertex);
    // InvalidSpirv: "these words are not SPIR-V: 3 words: fewer than SPIR-V's 5-word header"
    // logged at Error; vkCreateShaderModule never called
```

**The contract.** Fewer than SPIR-V's 5 header words, or a first word other than `0x07230203`: `InvalidSpirv`, logged,
before the driver sees them. Otherwise a module with the handle, the stage and a copy of the words.

| Called with | What comes back |
|---|---|
| the six words `0xDEADBEEF`, 0, 0, 0, 0, 0 | `InvalidSpirv`: `these words are not SPIR-V: the first word is 0xDEADBEEF, not the magic number 0x07230203` |
| `FromFile(device, "C:/frg-lesson21/ok.frag.spv")`: `LoadShaderCode`, then `Create` | a module, stage `Fragment` from the name |
| `FromFile(device, "C:/frg-lesson21/gone.frag")` | the load's `FileNotFound`, as it was: one record in the log, the load's |

**Also required.** `vkCreateShaderModule` is told the code's size in bytes, four times the word count (the
specification: `codeSize` "is the size, in bytes, of the code"). Told the word count, the driver reads a quarter of
the shader. With every function written, 13 of the 50 tests fail (`renders/mutations.out`, "11 module: codeSize in
words, not bytes"). A negative result is `VulkanCallFailed`, naming `vkCreateShaderModule`, logged. The deleter
destroys only when it has a device: checked only by reading it (`renders/mutations.out`). The constructor is private,
and `Create`, a member, may call it.

@nudge
Which check must come first so that an empty list of words is never read?

@nudge
`ShaderModule.hpp` only declares `Device`. Where is `device.Handle()` defined, so that you can call it?

@mine

@seen Eleven: a shader module knows its stage and its words. It is the first test here that needs a GPU. A good place to stop.

## Step 12 · The description {quick sim=12} `VkSpecializationInfo Info() const noexcept;   VkPipelineColorBlendAttachmentState BlendStateFor(BlendMode mode) noexcept;   GraphicsPipelineDesc();   GraphicsPipelineBuilder& Reset();`

Four pieces the setters and the assembly build on, in two new files.

### Specialization::Info

A *specialization constant* is a constant in a shader whose value is chosen when the pipeline is built:
`layout(constant_id = 0) const uint GREEN = 0u;` is 0 unless the pipeline says otherwise. A `Specialization` (in
`Shaders/PipelineVariants.hpp`) holds the values in `data`, each a `VkBool32` of four bytes, and one *map entry* per
constant in `entries`: its id, the byte its value starts at, and its size. `Info`, in
`frg/src/Shaders/PipelineVariants.cpp`, describes them as Vulkan reads them:

```
Specialization spec;
spec.entries = {{0u, 0u, 4u}};          // constant 0: its value at byte 0, 4 bytes long
spec.data = {200u};                     // that value: 200
VkSpecializationInfo info = spec.Info();
    // mapEntryCount 1, pMapEntries spec.entries.data()
    // dataSize 4: in bytes, not values; pData spec.data.data()
```

**The contract.** Counts and pointers into the `Specialization`, the size in bytes: good only while the
`Specialization` lives, which is why the builder's header asks you to keep it alive until `Build` returns.

### BlendStateFor

Blending mixes the colour a fragment shader writes, the *source*, with the colour already in the attachment, the
*destination*. It adds source times a factor to destination times a factor, once for the colour and once for alpha. A
`BlendMode` names four common choices of the four factors, and `BlendStateFor`, the first function of
`frg/src/Pipelines/GraphicsPipelineBuilder.cpp` (inside `namespace FRG::Pipelines`), turns one into a
`VkPipelineColorBlendAttachmentState`:

| `BlendMode` | blending | source colour factor | destination colour factor | source alpha factor | destination alpha factor |
|---|---|---|---|---|---|
| `Opaque` | off | `ONE` | `ZERO` | `ONE` | `ZERO` |
| `AlphaBlend` | on | `SRC_ALPHA` | `ONE_MINUS_SRC_ALPHA` | `ONE` | `ONE_MINUS_SRC_ALPHA` |
| `Additive` | on | `ONE` | `ONE` | `ONE` | `ONE` |
| `PremultipliedAlpha` | on | `ONE` | `ONE_MINUS_SRC_ALPHA` | `ONE` | `ONE_MINUS_SRC_ALPHA` |

Each factor is `VK_BLEND_FACTOR_` and the name. Every mode adds (`VK_BLEND_OP_ADD`, colour and alpha) and writes all
four channels in its `colorWriteMask`: a mask of 0 would be a silent "draw nothing". One pixel, by numbers:
`AlphaBlend` draws red at alpha 0.5 over blue as half of each, about `0x80` red and `0x80` blue, which Step 24's GPU
test measures.

### The description's constructor, and Reset

Vulkan's zero is not a safe default: a zero-filled state has no `sType`, and a line width of 0, which is invalid. So
the `GraphicsPipelineDesc` constructor gives the three states it holds whole (Step 2) their `sType` and the values most
draws want:

```
GraphicsPipelineDesc desc;
    // rasterization: its sType; polygonMode FILL, cullMode BACK_BIT, frontFace COUNTER_CLOCKWISE, lineWidth 1
    // multisample:   its sType; rasterizationSamples 1
    // depthStencil:  its sType; depthTestEnable off, depthWriteEnable on, depthCompareOp LESS
GraphicsPipelineBuilder b;
b.SetCullMode(CullMode::None).AddColorAttachment(VK_FORMAT_R8_UNORM);   // cullMode NONE, 1 attachment
b.Reset();                                                              // cullMode BACK_BIT again, no attachments
```

The rest of those defaults: `minSampleShading` 1 and `maxDepthBounds` 1; both stencil faces' compare and write masks
`0xFF`, their compare op `ALWAYS`. Every other field is zero.

**The contract.** `BlendStateFor` gives the table's row; the constructor these defaults; `Reset` leaves the builder
exactly as a new one, and returns it.

@byhand
Q: A version of `Info` gives the number of values as `dataSize`. For one value, what does Vulkan read?
A: 1 byte of the 4: `dataSize` is in bytes.
Q: A version of `Reset` clears the description's vectors by hand: stages, bindings, attributes, attachments, push ranges. In the trace, what is the cull mode after `Reset`?
A: Still `VK_CULL_MODE_NONE`: only what it names is cleared. Assigning a new `GraphicsPipelineDesc` resets every field, the ones added later too.

**Also required.** The validation layer, under which every GPU test builds, wants the `sType`s
(`VUID-VkPipelineRasterizationStateCreateInfo-sType-sType` and its siblings) and a line width of 1 without the
`wideLines` feature (`VUID-VkGraphicsPipelineCreateInfo-pDynamicStates-00749`; wide lines are
[Lesson 23, Step 5](lesson:23#step-5)'s). An alpha left out of the write mask is
checked only by reading it (`renders/mutations.out`).

@nudge
`BlendStateFor`: what do all four modes share, so that it can be set once before a `switch` on the mode?

@nudge
The two stencil faces are `depthStencil.front` and `depthStencil.back`, both a `VkStencilOpState`. How can one loop set
both alike?

@mine

@seen Still eleven. The tests that use these also need the setters of Steps 14 to 20.

## Step 13 · The assembly {think sim=13} `void AssembleGraphicsPipeline(const GraphicsPipelineDesc& desc, std::span<const VkShaderModule> modules, VkPipelineLayout layout, GraphicsPipelineAssembly& out);`

`AssembleGraphicsPipeline` fills a `GraphicsPipelineAssembly` (Step 2) from a description: every structure
`vkCreateGraphicsPipelines` reads (Step 1's figure), each pointing into the description or into the assembly itself.
It is given one module per stage, or fewer, and the pipeline layout. It creates nothing and cannot fail; `Build` calls
it just before the one Vulkan call (Step 24).

The setters come in the next steps, so this trace fills the description by hand. `FakeModule(1)` is a made-up module
handle, the number 1; nothing here gives it to Vulkan:

```
GraphicsPipelineDesc desc;
desc.stages.resize(2);                          // two stages, each with the entry point "main"
desc.stages[0].stage = ShaderStage::Vertex;
desc.stages[1].stage = ShaderStage::Fragment;
desc.stages[1].entryPoint = "fs";
desc.colorAttachments.push_back({VK_FORMAT_B8G8R8A8_SRGB, BlendStateFor(BlendMode::Opaque)});
const VkShaderModule modules[] = {FakeModule(1), FakeModule(2)};
GraphicsPipelineAssembly out;
AssembleGraphicsPipeline(desc, modules, VK_NULL_HANDLE, out);
    // out.info: stageCount 2; pStages[0] VERTEX_BIT, module 1; pStages[1] FRAGMENT_BIT, module 2, pName "fs"
    //   both pSpecializationInfo null: no constants
    // out.info.pColorBlendState: 1 attachment; out.rendering: 1 colour format, B8G8R8A8_SRGB
    // out.info.pNext: &out.rendering; out.info.pTessellationState: null, no control points
    // out.info.pDynamicState: 2 states, the viewport and the scissor
```

**The contract.** Every structure the table names, filled from the description; every pointer aims into the description
or into `out`, never at a copy that dies.

What each part of `out` holds:

| `out.info` points at | It holds |
|---|---|
| `pStages`, `stageCount` | `out.stages`, in the description's order: each stage's bit from `ToVulkan` (Step 8), the module at its index (`VK_NULL_HANDLE` when there are fewer modules), `pName` the entry point's characters in the description, its flags; `pSpecializationInfo` its slot (below), or null for a stage without constants |
| `pVertexInputState` | the counts and the data of the description's bindings and attributes |
| `pInputAssemblyState` | the topology; `primitiveRestartEnable` `VK_TRUE` or `VK_FALSE` |
| `pTessellationState` | the patch control points, or null when there are none |
| `pViewportState` | `viewportCount` and `scissorCount`, both the description's viewport count; the rectangles are dynamic state |
| `pRasterizationState`, `pMultisampleState`, `pDepthStencilState` | copies of the description's three states, whole, `pNext` and all; the sample mask is Step 18's |
| `pColorBlendState` | one blend state per attachment, in `out.blendAttachments`; the logic op on or off, the op, the four constants |
| `pDynamicState` | the count and data of the description's dynamic states, or null when there are none (the null case is checked only by reading it: `renders/mutations.out`) |
| `pNext` | `out.rendering`, chained first: the [[view]] mask, the colour formats (in `out.colorFormats`), the depth and stencil formats; its `pNext` what `LinkExtensionStructs` gives for your structures |
| `layout` | the [[layout]] given |
| `flags`, `basePipelineHandle`, `basePipelineIndex` | the description's flags, with `VK_PIPELINE_CREATE_DERIVATIVE_BIT` added when there is a base pipeline; the base; `-1`, "no index" |

`LinkExtensionStructs` ([Lesson 06, Step 14](lesson:6#step-14)) links a list of structures and gives back the first,
or null.

**Specialization slots.** A stage with constants points at its own `VkSpecializationInfo`, kept in
`out.specializations`, one slot per stage. A vector moves its elements when it grows (Step 2), so the slots must all
exist before the first stage points at one:

@figure specslots

@byhand
Q: A version always points `pTessellationState` at its state. What does the trace's `out.info.pTessellationState` hold then?
A: A state with 0 control points, where the header asks for none when there are no control points; the tests check it.
Q: Two stages each with constants, and the slots `push_back`ed one at a time as the stages are made. Where does the vertex stage's pointer aim?
A: Into the vector's old block, freed when the second `push_back` moved both slots.
Q: Why is the DERIVATIVE flag added exactly when there is a base pipeline, and never otherwise?
A: Vulkan reads a base pipeline only with the flag, and the flag with no base is invalid (`VUID-VkGraphicsPipelineCreateInfo-flags-07984`).

**Also required.** `out.stages`, `out.blendAttachments` and `out.colorFormats` are cleared before they are filled: an
assembly describes one pipeline. The clearing is checked only by reading it: every test assembles into a new one.
Every structure has its `sType`, and counts are `uint32_t`.

@nudge
The builder's header only declares `Specialization`. Which header must the file include to call its `Info()`?

@nudge
Which of `out`'s vectors must be sized, rather than grown, before the loop over the stages?

@mine

@seen Still eleven: the tests that read the assembly need the setters that fill the description.
## Step 14 · Shaders into the description {think sim=14} `GraphicsPipelineBuilder& AddShader(const std::filesystem::path& file);   GraphicsPipelineBuilder& AddShader(std::span<const uint32_t> spirv, Shaders::ShaderStage stage);   GraphicsPipelineBuilder& AddShader(VkShaderModule module, Shaders::ShaderStage stage);   GraphicsPipelineBuilder& SetEntryPoint(std::string name);   GraphicsPipelineBuilder& SetSpecialization(Shaders::ShaderStage stage, const Shaders::Specialization& specialization);`

The first setters: each `AddShader` adds one stage, its code given one of Step 3's three ways. Nothing is loaded yet: a
stage is only data until `Build`, so a description can be made and checked with no device and no compiler. Each stage
is a `ShaderStageDesc` (in the builder's header), one field for each source, and every setter returns the builder, so
calls chain. `Desc()` gives the description, to read it back. `code` is Step 10's `ShaderCode`, and `FakeModule(0x10)`
a made-up module handle, the number 0x10:

```
GraphicsPipelineBuilder b;
b.AddShader("a/b.vert");                                // stages: Vertex, file "a/b.vert", entry "main"
b.AddShader(*code).SetEntryPoint("fs_main");            // and Fragment, code's 183 words, entry "fs_main"
                                                        //   the Vertex stage's entry is still "main"
b.AddShader(FakeModule(0x10), ShaderStage::Geometry);   // and Geometry, module 0x10, entry "main"
const std::vector<ShaderStageDesc>& stages = b.Desc().stages;   // 3 stages, in that order
```

**The contract.** Each `AddShader` adds one stage, entry point `"main"`, with its file (as given), its words or its
handle. `SetEntryPoint` changes the stage added last, and `SetSpecialization` the stage of that kind.

`SetPatchControlPoints` stores the size of a tessellation patch (Step 5).

The other forms:

- `AddShader(file, stage, defines)` takes the stage and keeps the defines for Step 24's compile
- `AddShader(code)` is the words form with the code's words and stage, empty words included
- `AddShader(module)`, for a `ShaderModule` of yours, is the handle form with its handle and its stage

**A misuse is a bug.** A stage added twice, a path that names no stage, a setter with no stage to set: each is a
mistake in the calling code, so each is an assertion ([Lesson 05, Step 18](lesson:5#step-18)). `FRG_ASSERT` logs it at
Critical and calls the handler, and the default handler stops the program. In the tests the handler counts it and
returns, so the line after the assertion runs:

@figure asserts

Here a handler counts the assertions and keeps the last message (`SetAssertHandler` is Lesson 05, Step 18's):

```
int assertions = 0;
std::string last;
SetAssertHandler([&](const AssertionInfo& info) { ++assertions; last = info.message; });
GraphicsPipelineBuilder bad;
bad.AddShader("x.frag").AddShader("y.frag");   // assertions 1, last "a Fragment shader was added twice"
                                               // 1 stage: x.frag
bad.AddShader("common.glsl");                  // assertions 2, last
                                               //   "common.glsl: the extension names no shader stage: give the stage"
                                               // still 1 stage
GraphicsPipelineBuilder early;
early.SetEntryPoint("vs_main");                // assertions 3, last "SetEntryPoint called before any shader was added"
                                               // no stages
SetAssertHandler(nullptr);
```

Two private [[helpers]] do the shared work:

- `AddStage(stage)`, which every `AddShader` hands its stage to, adds it unless one of that kind is there
- `LastStage(what)` gives the stage added last, or null and an assertion naming `what`

@byhand
Q: `AddShader("a/b.vert")`, and no file `a/b.vert` exists. What happens?
A: Nothing is refused: the path is recorded exactly as given. It is loaded, or compiled, only when `Build` runs.
Q: A version of `AddStage` asserts on a second fragment shader and then carries on. After `x.frag` and `y.frag`, how many stages?
A: Two, where a pipeline can have one shader of each stage. After the assertion it must return without adding.
Q: `SetSpecialization(ShaderStage::Fragment, spec)` on a builder with only a vertex stage: what changes?
A: Nothing but the count: one assertion, and the vertex stage still has no specialization.

**Also required.** `SetSpecialization` keeps a pointer to your `Specialization` (Step 12).

@details Need a reminder? A string_view and a path in a message
`"a " + view` does not compile when `view` is a `std::string_view`: `+` joins text only to a `std::string`. A
`std::filesystem::path` does not join with `+` either; `generic_string()` gives its text with `/` between folders.
@end

@nudge
Six `AddShader`s and one rule, "one stage of each kind". Where does the rule live, so it is written once?

@nudge
`SetSpecialization` must find the stage of a kind. Which way through `desc_.stages` finds the last one added?

@mine

@seen Twelve: shaders come from a path, code or a module, one per stage.

## Step 15 · Colour {quick sim=15} `GraphicsPipelineBuilder& AddColorAttachment(VkFormat format, BlendMode blend = BlendMode::Opaque);   GraphicsPipelineBuilder& SetColorFormat(VkFormat format);   GraphicsPipelineBuilder& SetColorWriteMask(uint32_t attachment, VkColorComponentFlags mask);   GraphicsPipelineBuilder& SetBlendConstants(float r, float g, float b, float a);`

Eight colour setters, in three groups: adding attachments, changing one of them by its index, and three that only
store. Each colour attachment is a `ColorAttachmentDesc` (in the header): its format and its blend state.

### Adding attachments

Attachments are numbered in the order they are added: the first is attachment 0.

```
GraphicsPipelineBuilder b;
b.AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM, BlendMode::AlphaBlend);
                                               // 0: R8G8B8A8_UNORM, AlphaBlend's state
b.AddColorAttachment(VK_FORMAT_R16G16B16A16_SFLOAT, BlendMode::Additive);
                                               // 1: R16G16B16A16_SFLOAT, Additive's state
b.SetColorFormat(VK_FORMAT_B8G8R8A8_SRGB);     // only one now: 0: B8G8R8A8_SRGB, Opaque's state
VkPipelineColorBlendAttachmentState mine = BlendStateFor(BlendMode::Opaque);
mine.colorWriteMask = VK_COLOR_COMPONENT_R_BIT;
b.AddColorAttachment(VK_FORMAT_R8_UNORM, mine);   // 1: R8_UNORM, your state as it is
```

**The contract.** `AddColorAttachment` appends one attachment, its blend state from a mode through `BlendStateFor`
(Step 12) or yours as it is. `SetColorFormat` replaces every attachment with exactly one, `Opaque`.

### Changing one, by its index

`SetColorWriteMask(i, mask)` says which channels of attachment `i` are written. `SetBlendEquation(i, ...)` gives
attachment `i` its six factors and operations, beyond what a `BlendMode` offers, and turns its blending on: an
equation is used only with blending on. An index can be wrong, and naming an attachment that was never added is a bug:

```
GraphicsPipelineBuilder b;
b.AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).AddColorAttachment(VK_FORMAT_R16G16B16A16_SFLOAT);
                                               // 0 and 1, both Opaque: blending off, all four channels
b.SetColorWriteMask(1u, VK_COLOR_COMPONENT_R_BIT);   // 1 writes R alone
b.SetBlendEquation(0u, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE, VK_BLEND_OP_MAX,
                   VK_BLEND_FACTOR_ZERO, VK_BLEND_FACTOR_ONE, VK_BLEND_OP_ADD);
                                               // 0: blending on; colour: MAX of ONE and ONE;
                                               //    alpha: ADD of ZERO and ONE
int assertions = 0;
SetAssertHandler([&](const AssertionInfo&) { ++assertions; });   // each assertion adds 1 to assertions
GraphicsPipelineBuilder one;
one.SetColorFormat(VK_FORMAT_B8G8R8A8_SRGB);              // only attachment 0
one.SetColorWriteMask(1u, VK_COLOR_COMPONENT_R_BIT);      // assertions 1: "SetColorWriteMask for attachment 1,
                                                          //   which was not added"; attachment 0 as it was
SetAssertHandler(nullptr);
```

**The contract.** Each changes attachment `i` only. When `i` was not added: an assertion, its message as in the trace
(the same words for `SetBlendEquation`), and nothing changes.

### Three that store

Each stores what it is given; the details are in the box.

```
GraphicsPipelineBuilder b;
b.SetLogicOp(true, VK_LOGIC_OP_XOR);           // logicOpEnable true, logicOp XOR
b.SetBlendConstants(0.1f, 0.2f, 0.3f, 0.4f);   // blendConstants 0.1, 0.2, 0.3, 0.4
b.SetViewMask(0x3u);                           // viewMask 0x3: views 0 and 1
```

@details Deeper: what the three settings are
A *logic op* replaces blending with a bitwise operation on the stored colour, for integer formats. The *blend
constants* are the colour that the `CONSTANT_COLOR` blend factors read. The *[[view]] mask* says which array layers of
the attachments one draw renders into, a bit each (Lesson 18, Step 5's word). Vulkan calls that multiview. The mask
is part of dynamic rendering's description of the attachments, which is why it sits beside their formats.
@end

@byhand
Q: A version of `SetColorFormat` adds its attachment instead. A description with one attachment, then `SetColorFormat`: how many?
A: Two, where the header says one, "replacing any added".
Q: A version of `SetBlendEquation` forgets to turn blending on. What does the trace's attachment 0 hold?
A: The six values, with blending off: they are then never used. The test's attachment blends already, so the tests do not see it: checked only by reading it (`renders/mutations.out`).

@nudge
`AddColorAttachment` with a mode can be one line. What does it hand to the other form?

@nudge
`std::vector` has a member that replaces everything it holds with `n` copies of one value. Which?

@mine

@seen Thirteen: the colour setters, read back through the assembly.

## Step 16 · Vertex input, assembly and viewports {think sim=16} `GraphicsPipelineBuilder& AddVertexBinding(uint32_t binding, uint32_t stride, VkVertexInputRate rate = VK_VERTEX_INPUT_RATE_VERTEX);   GraphicsPipelineBuilder& AddVertexAttribute(uint32_t location, uint32_t binding, VkFormat format, uint32_t offset);   GraphicsPipelineBuilder& AddVertexLayoutFromReflection(const Shaders::ReflectionResult& reflection, uint32_t binding, uint32_t stride);`

How vertices reach the vertex shader (Step 1's vertex input), and three settings beside it. A *binding* is one vertex
buffer read in steps. It has a number and a *stride* (the bytes from one vertex to the next). Its *rate* is per vertex
or per [[instance]] (one step for each copy, when a draw draws its vertices several times). An *attribute* is one
shader input inside a step. It has a location (the vertex shader's `layout(location = N)`,
[Lesson 03, Step 3](lesson:3#step-3)), the binding it reads, a format, and an offset into the vertex:

```
GraphicsPipelineBuilder b;
b.AddVertexBinding(0u, 32u, VK_VERTEX_INPUT_RATE_INSTANCE);     // binding 0: stride 32, per instance
b.AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 0u);   // location 0: binding 0, three floats, offset 0
b.SetTopology(VK_PRIMITIVE_TOPOLOGY_LINE_STRIP);                // topology LINE_STRIP
b.SetPrimitiveRestart(true);                                    // primitiveRestart true
b.SetViewportCount(4u);                                         // viewportCount 4
```

**The contract.** `AddVertexBinding` and `AddVertexAttribute` each append one description of what they are given, the
rate per vertex unless given; the three setters after them store what they are given.

`SetPrimitiveRestart` lets a special index restart a strip (Lesson 22); Lesson 18 drew into two viewports at once.

**A [[layout]] from the shader.** `ReflectSpirv` ([Lesson 17, Step 14](lesson:17#step-14)) gives each of a vertex shader's
inputs its location and its number of components, sorted by location. It cannot know where a buffer puts them, so
`AddVertexLayoutFromReflection` assumes what the header says: float inputs, packed tightly in location order, each
starting where the one before ended. Here `twoInputs` is the SPIR-V of a vertex shader that reads
`layout(location = 0) in vec2 position;` and `layout(location = 1) in vec3 colour;`:

```
Result<ReflectionResult> reflected = ReflectSpirv(twoInputs);
    // inputs: location 0, 2 components; location 1, 3 components
GraphicsPipelineBuilder b;
b.AddVertexLayoutFromReflection(*reflected, 0u, 20u);
    // binding 0: stride 20, per vertex
    // location 0: R32G32_SFLOAT at offset 0;  location 1: R32G32B32_SFLOAT at offset 8
```

@figure vertexlayout

**The contract.** One binding of the stride, per vertex; then an attribute per input, in the order given, at the sum of
the widths before it, a 4-byte float per component. Any other [[layout]] is written attribute by attribute.

1 to 4 components are `VK_FORMAT_R32_SFLOAT`, `R32G32_SFLOAT`, `R32G32B32_SFLOAT`, `R32G32B32A32_SFLOAT`.

@byhand
Q: Three inputs: a `vec3` at location 0, a `vec2` at 1, a `float` at 2. Their offsets and formats?
A: 0 `R32G32B32_SFLOAT`, 12 `R32G32_SFLOAT`, 20 `R32_SFLOAT`.
Q: A version moves the offset on by the component count instead of by bytes. Where does `colour` start in the trace?
A: At byte 2, inside `position`. Step 24's GPU test of the reflected [[layout]] fails (`renders/mutations.out`, "16 vertex [[layout]]: offsets in components, not bytes").

**Also required.** The component count is kept between 1 and 4 before it picks the format, so a damaged reflection
cannot index past the table (checked only by reading it).

@nudge
The format comes from the component count. What small table, indexed by the count, gives it?

@nudge
The builder's header only declares `ReflectionResult`. Which header has its members?

@mine

@seen Fourteen: stages, vertex input, assembly, tessellation and viewports, read back through the assembly, specialization constants included.

## Step 17 · Rasterisation {quick sim=17} `GraphicsPipelineBuilder& SetPolygonMode(PolygonMode mode);   GraphicsPipelineBuilder& SetCullMode(CullMode mode);   GraphicsPipelineBuilder& SetFrontFace(FrontFace face);   GraphicsPipelineBuilder& SetDepthBias(float constantFactor, float slopeFactor, float clamp = 0.0f);`

Each writes a field of the description's `VkPipelineRasterizationStateCreateInfo`. A triangle's *front face* is decided
by the order its corners appear on screen, clockwise or counter-clockwise; culling then throws away the back faces, or
the fronts. [Lesson 08, Step 4](lesson:8#step-4) showed that a mirror turns every front into a back, which is why a
mirrored object needs the other front face. *Depth bias* adds a small amount to the depth of every fragment of a
triangle, which a decal drawn on a wall needs ([Lesson 25, Step 6](lesson:25#step-6)). *Depth clamp* turns off
clipping at the near and far planes and clamps each fragment's depth into range instead
([Lesson 24, Step 6](lesson:24#step-6)). A line's width in pixels is [Lesson 23](lesson:23)'s. FRG's own enums read
better than Vulkan's bits, and cannot be given to the wrong setter:

```
GraphicsPipelineBuilder b;
b.SetPolygonMode(PolygonMode::Line);           // polygonMode VK_POLYGON_MODE_LINE
b.SetCullMode(CullMode::Front);                // cullMode VK_CULL_MODE_FRONT_BIT
b.SetFrontFace(FrontFace::Clockwise);          // frontFace VK_FRONT_FACE_CLOCKWISE
b.SetLineWidth(2.0f);                          // lineWidth 2
b.SetDepthBias(1.25f, 1.75f, 0.5f);            // depthBiasEnable VK_TRUE; constant 1.25, slope 1.75, clamp 0.5
b.SetDepthClamp(true);                         // depthClampEnable VK_TRUE
b.SetRasterizerDiscard(true);                  // rasterizerDiscardEnable VK_TRUE: nothing reaches the pixels
VkPipelineRasterizationStateCreateInfo mine{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
mine.lineWidth = 1.0f;
b.SetRasterizationState(mine);                 // the whole state is yours: cullMode NONE, lineWidth 1, ...
```

Vulkan's booleans are 32-bit numbers, `VkBool32`: a `bool` is stored as `VK_TRUE` or `VK_FALSE`.

**The contract.** Each writes its field, a value of FRG's through the table below; `SetDepthBias` with factors also turns
the bias on. `SetRasterizationState` replaces the whole state with yours, `pNext` included (Step 2).

| FRG's value | Vulkan's |
|---|---|
| `PolygonMode::Fill`, `Line`, `Point` | `VK_POLYGON_MODE_FILL`, `_LINE`, `_POINT` |
| `CullMode::None`, `Front`, `Back`, `FrontAndBack` | `VK_CULL_MODE_NONE`, `_FRONT_BIT`, `_BACK_BIT`, `_FRONT_AND_BACK` |
| `FrontFace::CounterClockwise`, `Clockwise` | `VK_FRONT_FACE_COUNTER_CLOCKWISE`, `_CLOCKWISE` |

@byhand
Q: `SetDepthBias(1.0f, 1.0f).SetDepthBias(false)`: is the bias on?
A: Off: the second call sets the flag alone.
Q: Step 24's culling test draws one triangle whose corners run top-left, top-right, bottom-left on screen, with back faces culled. With counter-clockwise fronts, and with clockwise ones, is it drawn?
A: Those corners run clockwise on screen. Counter-clockwise fronts make it a back face: culled, black. Clockwise fronts: drawn.

@nudge
`CullMode` has four values, `PolygonMode` three, `FrontFace` two. Which needs a `switch`, and which a conditional expression?

@mine

@seen Fifteen: the rasterisation setters, read back through the assembly.

## Step 18 · Multisampling {quick sim=18} `GraphicsPipelineBuilder& SetSampleCount(VkSampleCountFlagBits samples);   GraphicsPipelineBuilder& SetSampleShading(bool enabled, float minSampleShading = 1.0f);   GraphicsPipelineBuilder& SetSampleMask(uint32_t mask);`

Multisampling tests each pixel at several *samples* and keeps a colour for each ([Lesson 45](lesson:45) makes those
images and resolves them; here each value only has to reach the create-info). The setters write fields of the
description's `VkPipelineMultisampleStateCreateInfo`, with one exception: the *sample mask*, one bit per sample that may
be written. Vulkan takes it through a pointer, which must aim at something that lives as long as the description.
So the mask is the description's own field, `sampleMask`: the assembly copies the state, then points its
`pSampleMask` at that field (Step 13). *Alpha to coverage* lets a fragment's alpha decide how many samples it
covers, and *alpha to one* then replaces its alpha with 1 ([Lesson 45, Step 7](lesson:45#step-7)):

```
GraphicsPipelineBuilder b;
b.SetSampleCount(VK_SAMPLE_COUNT_4_BIT);       // rasterizationSamples 4
b.SetSampleShading(true, 0.5f);                // sampleShadingEnable VK_TRUE, minSampleShading 0.5
b.SetSampleMask(0x5u);                         // sampleMask 0x5: samples 0 and 2 may be written
b.SetAlphaToCoverage(true);                    // alphaToCoverageEnable VK_TRUE
b.SetAlphaToOne(true);                         // alphaToOneEnable VK_TRUE
```

**The contract.** Each setter writes its field, `SetSampleMask` the description's `sampleMask`; `SetSampleShading`
takes the fraction of samples shaded at least. `SetMultisampleState` replaces the whole state with yours.

@byhand
Q: A whole state of yours whose `pSampleMask` points at `0x1`, then nothing else. What mask does the assembly point at?
A: The description's own, `0xFFFFFFFF` by default: every sample written. Give the mask with `SetSampleMask`. A version that also copies your state's mask into `sampleMask` passes the tests, which give the mask after the state: checked only by reading it (`renders/mutations.out`).

@nudge
Which setter writes outside `desc_.multisample`?

@mine

@seen Sixteen: the multisample setters.

## Step 19 · Depth and stencil {think sim=19} `GraphicsPipelineBuilder& SetDepthTest(bool enabled, VkCompareOp compare = VK_COMPARE_OP_LESS);   GraphicsPipelineBuilder& SetStencilOps(const VkStencilOpState& front, const VkStencilOpState& back);   GraphicsPipelineBuilder& SetStencilMasks(uint32_t compareMask, uint32_t writeMask, uint32_t reference);`

The depth test (Step 1) compares a fragment's depth with the depth stored at its pixel, by its comparison (`LESS`: keep
it if it is nearer; `GREATER`: if it is farther), and the depth write stores the new depth when it passes. The
*bounds test* drops fragments whose stored depth is outside a range. The stencil test (Step 1) compares a
small number stored per pixel with a *reference*, through a *compare mask*, and then changes it by an operation,
through a *write mask*. The tests are fields of the description's `VkPipelineDepthStencilStateCreateInfo`. The
formats sit beside them because a test with no attachment to test against is silently off (Step 4), and dynamic
rendering takes the formats from the description (Step 13).

```
GraphicsPipelineBuilder b;
b.SetDepthTest(true, VK_COMPARE_OP_GREATER);   // depthTestEnable VK_TRUE, depthCompareOp GREATER
b.SetDepthWrite(false);                        // depthWriteEnable VK_FALSE
b.SetDepthBoundsTest(true, 0.25f, 0.75f);      // depthBoundsTestEnable VK_TRUE, from 0.25 to 0.75
b.SetDepthFormat(VK_FORMAT_D32_SFLOAT);        // depthFormat D32_SFLOAT
b.SetStencilTest(true);                        // stencilTestEnable VK_TRUE
b.SetStencilFormat(VK_FORMAT_S8_UINT);         // stencilFormat S8_UINT
VkPipelineDepthStencilStateCreateInfo whole{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
whole.depthCompareOp = VK_COMPARE_OP_ALWAYS;
b.SetDepthStencilState(whole);                 // the whole state is yours: depthCompareOp ALWAYS, the tests off
```

**The contract.** Each writes its field, the comparison `LESS` unless given; the two format setters write the
description's formats, and `SetDepthStencilState` replaces the whole state.

**One structure, two questions.** Vulkan's `VkStencilOpState`, one per face, holds both what to do and with which
masks:

@figure stencilops

```
VkStencilOpState front{};                      // every field 0
front.passOp = VK_STENCIL_OP_REPLACE;
front.compareOp = VK_COMPARE_OP_EQUAL;
VkStencilOpState back{};
back.passOp = VK_STENCIL_OP_INVERT;
GraphicsPipelineBuilder b;
b.SetStencilMasks(0x0Fu, 0xF0u, 7u);           // both faces: compare mask 0x0F, write mask 0xF0, reference 7
b.SetStencilOps(front, back);                  // front: pass REPLACE, compare EQUAL; back: pass INVERT
                                               // both faces still: compare mask 0x0F, write mask 0xF0, reference 7
```

**The contract.** `SetStencilMasks` sets the three on both faces. `SetStencilOps` takes each face's four operations
from the face given and keeps its masks and reference, so the two calls may come in either order.

@byhand
Q: A version of `SetStencilOps` copies each face whole. In the second trace, what is the front's compare mask?
A: 0, from the face given: the masks set first are wiped.
Q: A version of `SetStencilMasks` sets the front face only. What is the back's write mask in the second trace?
A: `0xFF`, the default, where `0xF0` was asked for.

@nudge
`SetStencilOps` takes each face by `const` reference. How can you change a copy of it before storing it?

@mine

@seen Eighteen: the depth and stencil setters, and a state of your own replacing the builder's.

## Step 20 · The layout, and the rest {think sim=20} `GraphicsPipelineBuilder& AddPushConstantRange(VkShaderStageFlags stages, uint32_t offset, uint32_t size);   GraphicsPipelineBuilder& AddLayoutFromReflection(const Shaders::ReflectionResult& reflection);   GraphicsPipelineBuilder& AddDynamicState(VkDynamicState state);`

The last setters. A *pipeline layout* lists what a pipeline's shaders read from outside the vertex buffers: here, its
push-constant ranges. [Lesson 04, Step 1](lesson:4#step-1) met push constants, a small block handed to a draw
directly. A *push-constant range* is a run of those bytes, with the stages that read it. [Lesson 30](lesson:30) adds
the other half, descriptor set layouts. `Build` makes the [[layout]] from the ranges (Step 24), unless `SetLayout`
gave one of yours. `base` is a made-up pipeline handle, `FakeLayout(0x88)` a made-up [[layout]] handle, and `robust` a
structure of yours for the create-info's chain, here a `VkPipelineRobustnessCreateInfoEXT` (any would do):

```
const VkPipeline base = reinterpret_cast<VkPipeline>(uintptr_t{0x77});
VkPipelineRobustnessCreateInfoEXT robust{VK_STRUCTURE_TYPE_PIPELINE_ROBUSTNESS_CREATE_INFO_EXT};
GraphicsPipelineBuilder b;
b.AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u);   // one range: fragment, 16 bytes at offset 0
b.AddDynamicState(VK_DYNAMIC_STATE_LINE_WIDTH);                  // viewport, scissor, line width
b.AddDynamicState(VK_DYNAMIC_STATE_VIEWPORT);                    // the same three: the viewport is there already
b.AddFlags(VK_PIPELINE_CREATE_DISABLE_OPTIMIZATION_BIT);         // flags DISABLE_OPTIMIZATION
b.SetBasePipeline(base);                                         // basePipeline base; flags as they were
b.SetDebugName("sky");                                           // debugName "sky"
b.AddExtensionStruct(&robust);                                   // extensionStructs: &robust
b.SetLayout(FakeLayout(0x88));                                   // layout 0x88: Build will make none
b.AddFlags(VK_PIPELINE_CREATE_ALLOW_DERIVATIVES_BIT);            // flags DISABLE_OPTIMIZATION | ALLOW_DERIVATIVES
```

**The contract.** `AddDynamicState` adds a state only when it is not listed yet; `AddFlags` ORs into the flags; the
others store what they are given, `AddExtensionStruct` through `AppendExtensionStruct` ([Lesson 06, Step 14](lesson:6#step-14)).

Vulkan refuses a dynamic state listed twice (`VUID-VkPipelineDynamicStateCreateInfo-pDynamicStates-01442`), and the
assembly adds the DERIVATIVE flag for a base pipeline (Step 13).

**One push block, one range.** Reflection (Lesson 17) gives a shader's stage and the size of its push-constant block.
A shader declares the block's members up to the last one it reads, each at its byte offset (Lesson 04, Step 1). So a
vertex and a fragment shader that read the same 16 bytes declare a block of the same size. `AddLayoutFromReflection`
then widens the range already there to both stages instead of adding a second one at offset 0. `pushFrag` is the
SPIR-V of a fragment shader whose block is one `vec4`, 16 bytes; `asVertex` is its reflection with the stage changed:

```
Result<ReflectionResult> frag = ReflectSpirv(pushFrag);   // stage Fragment, pushConstantSize 16
ReflectionResult asVertex = *frag;
asVertex.stage = ShaderStage::Vertex;
GraphicsPipelineBuilder b;
b.AddLayoutFromReflection(*frag);              // one range: fragment, 16 bytes at offset 0
b.AddLayoutFromReflection(asVertex);           // still one range: vertex and fragment, 16 bytes at offset 0
```

**The contract.** Nothing for a stage with no push block. Otherwise a range at offset 0 of the same size gains the
stage's bit (`ToVulkan`, Step 8); with none, a range of that stage, offset 0 and that size is added.

@byhand
Q: A version always adds a new range. What does the second call leave, and what does Vulkan say?
A: Two ranges at offset 0, one per stage. Vulkan allows that for two stages, but then a push of those 16 bytes must name both stages (`VUID-vkCmdPushConstants-offset-01796`). The same stage reflected twice would give two ranges for one stage, which Vulkan refuses (`VUID-VkPipelineLayoutCreateInfo-pPushConstantRanges-00292`).
Q: A vertex shader that reads only the first 8 bytes of the block declares an 8-byte block. What do the two calls leave?
A: Two ranges: 16 bytes for the fragment stage, 8 for the vertex stage. They are not the same size, so they are not merged.

**Also required.** `AddFlags` ORs rather than replaces, as the trace's last line shows: the tests add one flag to a
builder with none, so that is checked only by reading it (`renders/mutations.out`). Adding nothing for a stage with
no push block is checked by no test either (`renders/mutations.out`, "20 reflection: a stage with no push block adds a
range": missed).

@nudge
Which algorithm in `<algorithm>` says whether a value is in a vector?

@nudge
`ToVulkan` gives a `VkShaderStageFlagBits`. How do you add it to a range's `stageFlags` in place?

@mine

@seen Twenty: rendering formats, your structures, flags, the base pipeline and the [[layout]]; and the remaining setters, reflection's push range among them. A good place to stop.
## Step 21 · The checks {think sim=21} `std::vector<std::string> Validate() const;`

`Validate` asks Step 5's questions of the description alone, and returns one message per problem: every problem, not
the first, so a person fixes them all in one go. Each names the piece that is wrong, in words a person, and the
tests, can find:

```
std::vector<std::string> none = GraphicsPipelineBuilder().Validate();
    // 2 messages: "no vertex shader stage was set", and
    //   "no colour attachment was added, and no depth or stencil format was set: the pipeline would write nothing"
GraphicsPipelineBuilder complete;
complete.AddShader("shaders/lit.vert").AddShader("shaders/lit.frag").AddColorAttachment(VK_FORMAT_B8G8R8A8_SRGB);
std::vector<std::string> ready = complete.Validate();   // empty: ready to build
```

**The contract.** Empty when the description is ready; otherwise one message per broken rule of Step 5, each naming
only its own problem, with its numbers.

| The description | Its message |
|---|---|
| a vertex stage and a colour attachment, no fragment stage | `no fragment shader stage was set` |
| a vertex stage, a depth format, the depth test on; nothing else | none: a depth-only pipeline |
| a mesh stage and a fragment stage, a colour attachment | none: a mesh stage stands in for the vertex stage (Lesson 89) |
| a stage with no source: an empty `ShaderCode`, empty words, or `VK_NULL_HANDLE` | `the Vertex shader has 0 sources: give exactly one`, with the stage's name |
| `t.tesc` and `t.tese`, no patch control points | `tessellation shaders without patch control points` |
| 3 patch control points, no tessellation stage | `patch control points without tessellation shaders` |
| `VK_PIPELINE_CREATE_DERIVATIVE_BIT` added by hand, no base | `the DERIVATIVE flag was given with no base pipeline: SetBasePipeline adds the flag itself` |
| the depth test on, no depth format | `depth testing is on but no depth format was set` |
| the stencil test on, no stencil format | `stencil testing is on but no stencil format was set` |
| an attribute at location 0 on binding 7, never added | `vertex attribute at location 0 refers to binding 7, which was not added` |
| two attributes at location 0, on any bindings | `two vertex attributes share location 0` |
| a push range of 256 bytes at offset 0 | `a push-constant range ends at byte 256, beyond the 128 every device guarantees` |
| a push range of exactly 128 bytes | none: 128 is the guarantee itself |
| `SetLayout` of yours and a push range | `SetLayout was given, so the descriptor set layouts and push-constant ranges added would be ignored` |

An empty `ShaderCode` is what a `LoadShaderCode` whose error was ignored leaves behind. Through the builder a stage
can have only 0 sources or 1, since each `AddShader` gives one and `AddStage` refuses a stage twice.

@byhand
Q: A push range at offset `0xFFFFFFF0` of `0x20` bytes. Where does it end, added in 32 bits, and in 64?
A: In 32 bits the sum wraps round past the largest number to 16, and looks fine. In 64 bits it is 4,294,967,312: refused, as `a push-constant range ends at byte 4294967312, beyond the 128 every device guarantees`. The same kind of wrap as [Lesson 15, Step 2](lesson:15#step-2)'s, there in 64 bits.
Q: The tests search an empty builder's messages for "colour" and a builder with no shaders for "depth". Why must the stage messages never say "depth"?
A: A depth test with a depth format must give no message containing "depth"; the stage messages are there too, since that description has no shaders.
Q: A version counts only a stage's words. What does the trace's `complete`, its two stages given as files, say?
A: `the Vertex shader has 0 sources: give exactly one`, and the same for the Fragment shader, for stages that each have one. Count all three sources, each `bool` adding as 0 or 1: the count is then right for any description, not only one the builder made.

**Also required.** The header's comment for `Validate` also lists a rule for primitive restart: that rule is
[Lesson 22](lesson:22)'s (its Step 13), and no test of this lesson looks for it.

@nudge
Several rules ask "is there a stage of this kind?". What small lambda answers it, with which algorithm?

@nudge
Two 32-bit numbers can be added without wrapping. How?

@mine

@seen Thirty-two: the twelve tests of the checks. Reset's test also needs the hash, next.

## Step 22 · The log line and the hash {think sim=22} `std::string DescribePipeline(const GraphicsPipelineDesc& desc);   uint64_t Hash() const noexcept;`

`DescribePipeline` turns a description into the words the log uses, so a log line says what was built without anyone
naming it. `Hash` is Step 6's number for a whole description:

```
GraphicsPipelineBuilder b;
b.AddShader("shaders/lit.vert").AddShader("shaders/lit.frag").AddColorAttachment(VK_FORMAT_B8G8R8A8_SRGB);
std::string first = DescribePipeline(b.Desc());    // "2 stages, 1 colour attachment"
b.SetDepthTest(true).SetDepthFormat(VK_FORMAT_D32_SFLOAT);
std::string second = DescribePipeline(b.Desc());   // "2 stages, 1 colour attachment, depth test LESS"
b.SetDepthTest(false).AddColorAttachment(VK_FORMAT_R8_UNORM).SetStencilTest(true).SetSampleCount(VK_SAMPLE_COUNT_4_BIT);
std::string third = DescribePipeline(b.Desc());    // "2 stages, 2 colour attachments, stencil test, 4x multisampled"
```

**The contract.** The two counts, `1 stage` or `2 stages`, `1 colour attachment` or `2 colour attachments`; then, only
when they apply and in the trace's order, the depth test and its comparison, the stencil test, the sample count.

The comparisons are named `NEVER`, `LESS`, `EQUAL`, `LESS_OR_EQUAL`, `GREATER`, `NOT_EQUAL`, `GREATER_OR_EQUAL` and
`ALWAYS`.

```
GraphicsPipelineBuilder one, two;
one.AddShader("shaders/lit.vert").AddShader("shaders/lit.frag").AddColorAttachment(VK_FORMAT_B8G8R8A8_SRGB);
two.AddShader("shaders/lit.frag").AddShader("shaders/lit.vert").AddColorAttachment(VK_FORMAT_B8G8R8A8_SRGB);
bool same = one.Hash() == two.Hash();          // true: the stages are taken in order of stage
two.SetCullMode(CullMode::None);
bool still = one.Hash() == two.Hash();         // false: culling is part of the pipeline
two.Reset();
bool fresh = two.Hash() == GraphicsPipelineBuilder().Hash();   // true: Reset gives a new description
```

**The contract.** Every field of the description, each by name, the three states' `flags` included; what Step 6 sorts,
sorted; attachments and set layouts in their order, since attachment 0 is not attachment 1.

**Fields by name, never bytes.** Vulkan's structures have *padding*, unused bytes between fields that hold whatever was
in memory, so two equal descriptions could differ in bytes nobody set. Each field is mixed on its own: a float by its
bits, a handle as a number, text and SPIR-V words through a hash of their bytes. A field left out of the hash is a
pipeline found by mistake, with no error anywhere. Only what changes nothing drawn is left out, the debug name and the
cache; a structure on a `pNext` chain is not seen.

@byhand
Q: A version mixes each float in as an integer, by converting it. Which two blend constants hash alike?
A: 0.25 and 0.75: both become 0. By their bits they differ. No test catches that version: checked only by reading it (`renders/mutations.out`).
Q: `SetBlendConstants(0.0f, ...)` and `SetBlendConstants(-0.0f, ...)` compare equal as numbers. Do they hash alike?
A: No: their bits differ. A harmless miss: one more pipeline built.
Q: Two stages, each with a specialization, differing only in a constant's value. Why must the data be mixed in?
A: Lesson 99 builds [[variants]] of one pipeline that differ only in their constants: hashed alike, a table would hand every [[variant]] the first one built.

**Also required.** A stage mixes in its stage, path, words, module, entry point, flags, defines and, when it has
one, its specialization's entries and data. The test changes 36 setters one at a time and names any whose change left
the hash as it was; raw bytes and the three states' `flags` it cannot see: checked only by reading them.

@details Need a reminder? std::tuple and std::sort
`std::tuple` compares field by field, element 0 first, so `std::sort` sorts a vector of tuples with no comparison of
your own.
@end

@details Deeper: the mixers, and the states' flags
Bytes become a number with FNV-1a: start at `0xCBF29CE484222325`, and for each byte XOR it in and multiply by
`0x100000001B3`. One number goes into the running hash with the combine step
`hash ^= value + 0x9E3779B97F4A7C15 + (hash << 6) + (hash >> 2)`, which makes the same values in another order give
another hash. Neither is cryptographic: this is a key, not a signature. The tests only compare hashes with each other,
so any good mixer passes.

The rasterisation and multisample states' `flags` have no bits to set (in `vulkan_core.h` they are a plain `VkFlags`);
the depth-stencil one has two, from `VK_EXT_rasterization_order_attachment_access`, which this machine's lavapipe
offers. A state given through `SetDepthStencilState` with one is another pipeline, so the flags are mixed in like any
other field. With the depth bit set, the description hashes apart from the same one without it (measured here).
@end

@nudge
`std::sort` needs the stages in an order of their own, without changing the description. What can you sort instead of
the stages themselves?

@nudge
How do you get a float's 32 bits as an integer, unchanged, in C++20?

@nudge
A braced list in a range-`for` must hold one type. How do you write `for (uint64_t v : { ... })` over fields of
different types?

@mine

@seen Thirty-five: the log line, the hash, and Reset, whose test compares the hash of a reset builder with a new one's.

## Step 23 · The pipeline object {quick sim=23} `VkPipeline Handle() const noexcept;   VkPipelineLayout Layout() const noexcept;   VkPipelineBindPoint BindPoint() const noexcept;   void Bind(VkCommandBuffer commandBuffer) const noexcept;`

A `Pipeline` owns one `VkPipeline` and its pipeline layout, each in a `UniqueHandle` (Lesson 01) with a deleter that
knows the device. It keeps its bind point: one `Pipeline` type serves graphics, compute and, later, ray tracing. A new
file, `frg/src/Pipelines/Pipeline.cpp`: the two deleters, three accessors, and `Bind`, which records
`vkCmdBindPipeline` into a command buffer. `Build` fills it, in the next step; here is what it gives back.
`fullscreenVert` is the SPIR-V of a vertex shader that covers the picture with one triangle, and `pushFrag` Step 20's
fragment shader, which writes the 16 bytes pushed to it as its colour:

```
GraphicsPipelineBuilder b;
b.AddShader(fullscreenVert, ShaderStage::Vertex).AddShader(pushFrag, ShaderStage::Fragment)
 .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM);
Result<Pipeline> made = b.Build(device);              // Step 24
VkPipeline handle = made->Handle();                   // not VK_NULL_HANDLE
VkPipelineLayout layout = made->Layout();             // not VK_NULL_HANDLE: Build made it
VkPipelineBindPoint point = made->BindPoint();        // VK_PIPELINE_BIND_POINT_GRAPHICS
```

**The contract.** The two deleters destroy their handle only when they know a device; the accessors give back what is
held, and `Bind` binds the pipeline at the bind point it keeps.

A [[layout]] of yours (`SetLayout`) is held with a `LayoutDeleter` that knows no device: the pipeline never destroys it,
and `Layout()` still returns it.

**Also required.** Vulkan ties the bind point to the pipeline's kind (`VUID-vkCmdBindPipeline-pipelineBindPoint-00779`
and `-00780`). Every GPU test binds a graphics pipeline, and every pipeline `Build` makes has its device, so the bind
point kept and the pipeline deleter's device check are checked only by reading them (`renders/mutations.out`).

@nudge
The deleters are declared inside `Pipeline`. What is the full name of their `operator()` outside the class?

@mine

@seen Still thirty-five: the GPU tests build pipelines, next.

## Step 24 · Build {think sim=24} `Core::Result<Pipeline> Build(const Devices::Device& device) const;`

`Build` turns the description into a `Pipeline` the GPU can draw with, or into one error that says what stopped it. It
is the only function of the builder that creates anything: the shader modules it needs, the pipeline layout unless you
gave one, and the pipeline. `mine`, in the second half, is a pipeline layout of your own, made with
`vkCreatePipelineLayout` with the same 16-byte range:

```
GraphicsPipelineBuilder b;
b.AddShader(fullscreenVert, ShaderStage::Vertex).AddShader(pushFrag, ShaderStage::Fragment)
 .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM)
 .SetDebugName("sky");
Result<Pipeline> sky = b.Build(device);
    // a pipeline, with a layout Build made
    // two modules made from the words, and destroyed again before Build returned
    // the log, at Info: "Pipeline built: 2 stages, 1 colour attachment (" then the time and " ms)"
GraphicsPipelineBuilder withMine;
withMine.AddShader(fullscreenVert, ShaderStage::Vertex).AddShader(pushFrag, ShaderStage::Fragment)
        .SetLayout(mine).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM);
{
    Result<Pipeline> p = withMine.Build(device);       // p->Layout() is mine
}                                                      // the pipeline is destroyed; mine is not
vkDestroyPipelineLayout(device.Handle(), mine, nullptr);   // yours to destroy: the layer says nothing
```

**The contract.** `Validate` first, and nothing created on a problem; then a module per stage, the [[layout]], the
assembly, one `vkCreateGraphicsPipelines`. Every failure carries the context `Could not build the pipeline`, logged once.

A module per stage: yours as it is, words through `ShaderModule::Create`, a file through `LoadShaderCode` with its stage
and defines. A description's problems come back as `InvalidArgument`, each on a line of its own (the table's first
row).

`Error::Context` ([Lesson 10, Step 15](lesson:10#step-15)) adds the context to an error on its way out. A stage's error
was logged where it happened; `Build` logs only its own:

| What went wrong | The error returned | Records at Error |
|---|---|---|
| no vertex stage | `Could not build the pipeline`, then `InvalidArgument: the pipeline description is not valid:` and `  no vertex shader stage was set` | 1, `Build`'s |
| `broken.frag` as a stage's file | `Could not build the pipeline`, then `ShaderCompileFailed` and the compiler's messages | 1, `CompileGlsl`'s |
| the words `0xDEADBEEF`, 0, 0, 0, 0, 0 as a stage | `Could not build the pipeline`, then `InvalidSpirv` | 1, `ShaderModule::Create`'s |
| `vkCreatePipelineLayout` or `vkCreateGraphicsPipelines` refused (not run: no test makes the driver refuse) | `Could not build the pipeline`, then `VulkanCallFailed` naming the call | 1, `Build`'s |

**What Build made, Build destroys.** The modules made here die when `Build` returns: "A shader module can be destroyed
while pipelines created using its shaders are still in use" (Vulkan-Docs 1.4.357, `vkDestroyShaderModule`). The
assembly (Step 13) is a local too, alive exactly as long as the one call that reads it. A module or a [[layout]] of
yours is left as it was.

@byhand
Q: A version keeps every module it makes alive for good. What does the validation layer say, and when?
A: Nothing at once; when the device is destroyed, that a child object is still alive (`VUID-vkDestroyDevice-device-05137`).
Q: A version gives a [[layout]] of yours a `LayoutDeleter` that knows the device. What happens when you destroy your [[layout]] after the pipeline?
A: It is destroyed twice: the pipeline destroyed it first. The test "A [[layout]] of yours is used as it is, and left for you to destroy" fails (`renders/mutations.out`, "24 build: your [[layout]] destroyed too").

**Also required.** The pipeline is named with the description's debug name through the device's `SetObjectName`
([Lesson 15, Step 11](lesson:15#step-11)), so a frame capture shows "sky" rather than a number. Nothing here reads the
name back, so that is checked only by reading it. Success is logged once at Info, `Pipeline built: ` and
`DescribePipeline`, then the time to one decimal (Step 1's log). The description's cache is null until Lesson 47 gives
the builder one; Vulkan accepts none. The header's "What must hold" also checks the device's features
(`MissingDeviceFeatures`): [Lesson 23](lesson:23) writes that function and adds the check to `Build` (its Step 11); no
test of this lesson needs it.

@nudge
`Pipeline`'s members are private. What lets `Build` fill them?

@nudge
Each module made has to outlive the call and die with `Build`. Where do you keep it, and what do you take from it
before you move it there?

@nudge
`SetObjectName` wants the handle as a number. Which cast turns a `VkPipeline` into a `uint64_t`?

@mine

@seen Forty-seven: every pipeline the GPU tests build draws what it should, a depth-only one among them. Shaders from SPIR-V, from a `.spv` file, from a module and from GLSL compiled while the test ran, a define included; vertex input given and reflected; culling, the depth test, blending, a specialization constant; a [[layout]] of yours, used and left for you to destroy; and the two refusals, with SPIR-V too short for its header among them.

## Step 25 · The compute description {quick sim=25} `VkComputePipelineCreateInfo MakeComputePipelineCreateInfo(const ComputePipelineDesc& desc, VkShaderModule module, VkPipelineLayout layout);`

A compute pipeline runs one compute shader, with no vertex input, rasterisation or blending, so its create-info holds
its one stage by value and needs no assembly. `MakeComputePipelineCreateInfo` turns a `ComputePipelineDesc` (in the
builder's header), a module and a [[layout]] into that create-info, and five of `ComputePipelineBuilder`'s setters fill the
description. [Lesson 55](lesson:55) writes the rest of that builder, and builds with it:

```
VkPipelineRobustnessCreateInfoEXT robust{VK_STRUCTURE_TYPE_PIPELINE_ROBUSTNESS_CREATE_INFO_EXT};
ComputePipelineBuilder b;
b.SetShader("cull.comp").SetEntryPoint("cs").AddFlags(VK_PIPELINE_CREATE_DISPATCH_BASE_BIT).AddExtensionStruct(&robust);
    // shader: Compute, file "cull.comp", entry point "cs"
VkComputePipelineCreateInfo info = MakeComputePipelineCreateInfo(b.Desc(), FakeModule(5), FakeLayout(9));
    // info: pNext &robust; flags DISPATCH_BASE; layout 9; basePipelineIndex -1
    // info.stage: its sType; COMPUTE_BIT, module 5, pName "cs"
b.AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, 16u);   // one range: compute, 16 bytes at offset 0
b.SetShader("other.comp");                     // a new shader: file "other.comp", entry point "main" again
```

**The contract.** The create-info the trace shows, its stage its own `sType`, pointing into the description, which must
outlive it. `SetShader(file, defines)` replaces the shader; the other setters work as the graphics builder's.

The base index `-1` and the push range stored are checked only by reading them (`renders/mutations.out`).

@mine

@seen Forty-eight: a compute pipeline's description and its create-info. The last two tests wait for the buffer, next.

## Step 26 · A buffer binds itself {quick sim=26} `void BindAsVertexBuffer(VkCommandBuffer commandBuffer, uint32_t binding = 0u, VkDeviceSize offset = 0u) const;   void BindAsIndexBuffer(VkCommandBuffer commandBuffer, VkIndexType type, VkDeviceSize offset = 0u) const;`

Two small members of [Lesson 15](lesson:15)'s `Buffer`, added to your `frg/src/Resources/Buffer.cpp`, so that a draw
binds its vertices and its indices in one line each. An *index buffer* holds a list of vertex numbers, so a corner two
triangles share is stored once and named twice. A `Buffer` keeps the usage flags it was made with (`Usage()`,
[Lesson 15, Step 15](lesson:15#step-15)), because Vulkan cannot be asked for them afterwards. Vulkan requires
`VK_BUFFER_USAGE_VERTEX_BUFFER_BIT` of a vertex buffer and `VK_BUFFER_USAGE_INDEX_BUFFER_BIT` of an index buffer.

`pool` is a `CommandPool` and `allocator` a `MemoryAllocator`, both Lesson 15's; `ImmediateSubmit` (Lesson 15, Step 16)
records into a new command buffer with the function given, submits it and waits:

```
Buffer vertices = BufferBuilder().SetSize(36u).AddUsage(VK_BUFFER_USAGE_VERTEX_BUFFER_BIT)
                      .SetMemory(MemoryUsage::HostVisible).Build(device, allocator).Value();
Buffer storage = BufferBuilder().SetSize(64u).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
                     .SetMemory(MemoryUsage::HostVisible).Build(device, allocator).Value();
int assertions = 0;
std::string condition;
SetAssertHandler([&](const AssertionInfo& info) { ++assertions; condition = info.condition; });
Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
    vertices.BindAsVertexBuffer(cb);                       // recorded: vertices at binding 0, offset 0
    storage.BindAsVertexBuffer(cb);                        // assertions 1, "vertex buffer usage"; nothing recorded
    storage.BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT32);   // assertions 2, "index buffer usage"; nothing recorded
});                                                        // ran, and the validation layer said nothing
SetAssertHandler(nullptr);
```

**The contract.** With the usage, one command, this buffer bound at the binding (vertex) or with the type (index), at
the offset given. Without it, an assertion with the trace's condition, and nothing recorded.

The offset is in bytes. The draw test's index buffer holds six 16-bit indices, bound 4 bytes in:

@figure bindbuffer

@byhand
Q: `FRG_ASSERT(cond, message)` records the text of its condition as written. Why call `AssertionFailed("vertex buffer usage", message)` yourself instead?
A: The tests read the condition `vertex buffer usage`, words, not an expression such as `(usage_ & VK_BUFFER_USAGE_VERTEX_BUFFER_BIT) != 0u`. `AssertionFailed` is what `FRG_ASSERT` calls ([Lesson 05, Step 18](lesson:5#step-18)).
Q: A version records the command after the assertion anyway. What does the validation layer say?
A: That the buffer lacks the usage (`VUID-vkCmdBindVertexBuffers-pBuffers-00627`); the test of the second trace expects no message (`renders/mutations.out`, "26 bind: recorded after the assertion").

**Also required.** A wrong binding or a lost vertex offset passes every test, whose draw binds at binding 0 with offset
0: both are checked only by reading them (`renders/mutations.out`).

@nudge
`vkCmdBindVertexBuffers` takes arrays of buffers and of offsets. How do you hand it an array of one?

@mine

@seen All 50 pass.

# Run the tests

## Step 27 · Run the tests {quick}

```
cd frg
TestEngine.bat 21
TestEngine.bat 21 upto
```

The first runs this lesson's tests; the second, this lesson's and every one before it. The table says which step makes
each test pass, as measured by running the steps in order; each test's name says what it checks:

@tests
Every stage has a name and a Vulkan stage bit
A file's extension names its stage, looking past .spv
The shader compiler is available
GLSL compiles to SPIR-V, and the log says what and where
A compile error names the file and line, and is logged once
Defines reach the preprocessor, and #include is found beside the file
A .spv file is loaded, not compiled
A .spv that is not SPIR-V is refused, saying why
A missing file is named in full
With no stage given, an extension that names none is refused
A shader module knows its stage and its words
Shaders come from a path, code or a module, one per stage
Colour setters land in the create-info
Stages, vertex input, assembly, tessellation and viewports land in the create-info
Rasterisation setters land in the create-info
Multisample setters land in the create-info
Depth and stencil setters land in the create-info
A state of your own replaces the builder's, pNext and all
Rendering formats, your structures, flags, base pipeline and [[layout]] land in the create-info
The remaining graphics setters land in the description
An empty builder reports what it is missing
A pipeline without shader stages is rejected
A pipeline with no colour attachment is rejected
A depth-only pipeline is accepted, and a colour attachment still needs a fragment stage
Depth testing without a depth format is rejected
Depth testing with a depth format is accepted
A vertex attribute referring to an absent binding is rejected
Two attributes at the same location are rejected
A push-constant range beyond the guaranteed minimum is rejected
A push-constant range within the guarantee is accepted
Reset clears everything so one builder can make several pipelines
A complete description validates cleanly
The new rules are checked before anything is created
The log describes a pipeline by what it is made of
The hash sees every kind of state
A pipeline built from SPIR-V draws what its shaders say
A [[layout]] of yours is used as it is, and left for you to destroy
Vertex input reaches the vertex shader
A vertex [[layout]] reflected from the shader places every input where it is
Culling removes exactly the faces it should
The depth test keeps the nearer [[surface]], whatever is drawn last
A depth-only pipeline writes depth, and a later draw is tested against it
Blending mixes colours as its mode says
A specialization constant reaches the fragment shader
Shader modules made from SPIR-V words and from a .spv file both draw
Bad SPIR-V, and a pipeline with no vertex stage, are refused before the driver sees them
A GLSL file is compiled while the program runs, and draws
A compute pipeline's description and create-info
A buffer binds itself as the vertex buffer and the index buffer of a draw
Binding a buffer made without that usage is a bug, and records nothing

**Done when** all 50 pass, and `TestEngine.bat 21 upto` passes too (on the course's machine: 314 of 314,
`renders/upto.out`). On a machine without a GPU the GPU tests are skipped, and say so. Without shaderc, the four
shader-code tests that compile return at once and count as passing, having checked nothing; the GLSL test of Step 24
says so in its output and runs nothing more; and "The shader compiler is available" fails and says why (read from the
tests' source; no build without shaderc was run here).

@details Deeper: how the tests themselves were tested
`renders/mutations.py` makes 140 small changes to the reference engine's code for this lesson, each breaking one rule
of one step, and `renders/mutations.out` says, for each, which test caught it. On the course's machine, with all 50
tests, they caught 120. The other 20 pass every test: they are the rules the steps call "checked only by reading it".
Among them are `Build` never naming the pipeline (Step 24), a lost vertex binding or offset (Step 26), and a shader
compiled for Vulkan 1.0 or without debug information (Step 9).
@end

@box At work
Pipelines are where an engine's state machine meets the driver's compiler, and most engines grow the same three
habits around them. Every pipeline is described in one place and built through one function, so validation, naming
and logging happen to all of them. Descriptions are hashed, and a table from hash to pipeline means a material asks for
a pipeline rather than building one. And pipelines are built ahead of time, during loading, because building one on the
first frame that needs it is the stutter players notice. A bug report that says "the glass is opaque" usually ends at
a blend state; one that says "everything vanished" at a front face. The tests in this lesson are those two reports,
written down.
@end

# Going deeper

@details Why the description holds three of Vulkan's structures and not their fields
The rasterisation, multisample and depth-stencil states have more fields than the builder has setters. Vulkan
extends two of them through `pNext` (conservative rasterisation, line rasterisation modes and depth clip enable on the
rasterisation state; sample [[locations]] on the multisample state). Holding the structures means a setter writes one
field and `Set...State` replaces the whole, so an engine can use an extension the builder never heard of without
changing the builder. The price is that `Hash` must name the fields it knows; an extension structure chained onto a
state is not in the hash, and two pipelines that differ only in one would hash the same.
@end

@details What this lesson does not write
`GraphicsPipelineBuilder::AddDescriptorSetLayout` (both forms) is Lesson 30's, where set layouts are made; `SetCache`
is Lesson 47's; `SetRenderPass` is Lesson 67's. The compute builder's other `SetShader` forms, `AddDescriptorSetLayout`,
`AddLayoutFromReflection`, `AddStageFlags`, `SetSpecialization`, `SetLayout`, `SetCache`, `SetDebugName`, `Reset` and
`Build` are Lesson 55's.
@end

# Where this shows up next

- [Lesson 26](lesson:26) makes images, which this lesson's tests had to make by hand: the attachments a pipeline draws
  into.
- [Lesson 30](lesson:30) makes descriptor set layouts from reflection, and adds them to the builder.
- [Lesson 47](lesson:47) keeps the driver's compiling between runs, with a pipeline cache.
- [Lesson 55](lesson:55) builds and dispatches compute pipelines.
- [Lesson 99](lesson:99) builds [[variants]] of one pipeline with specialization constants.
