lesson: 68
title: Barriers, stages, access masks
emoji: 🚧
kind: Shader
time: about three hours: ten minutes of warm-up, forty-five of reading with measurements, then nine steps over two apps, each run.

# Warm-up

One fixit from Lesson 67, about ten minutes. A colleague's deferred render pass is refused before Vulkan ever sees it:
before you open a hint, say at which stage a subpass reads an input attachment.

@fixit 67a

# Before you start

@outcome
A barrier in full: what each of its four masks promises, and which stages there are to name. Measured first, on the
course's GPU, with the validation layer's synchronization checks on: two dispatches, the second reading what the first
wrote, with the barrier between them right, missing, and with each of its parts wrong; and what those checks can and
cannot see. Then two apps of yours, which `RunApps` checks, the fourth of its five stages running those same checks.
App A draws a neon sign that glows: a compute shader writes the sign, blits shrink it level by level into a mip chain,
and a fragment shader samples the chain, the sign from its first level and the glow from the smaller ones, with a
barrier of yours between every two of those steps. App B paints five brush strokes from one buffer in one frame: a
copy puts the strokes into the buffer, a compute shader turns them into ribbons of vertices in the same buffer, and a
draw reads those vertices as its vertex input, with a buffer barrier between each two.

**Time:** about three hours: ten minutes of warm-up, forty-five of reading with measurements, then nine steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two promises in one command {background}

A [[pipeline]] barrier between two pieces of work makes two promises, and its four masks say what each covers:

- **Execution**, the stage masks. The work before the barrier, in its source stages, finishes before the work after it,
  in its destination stages, starts.
- **Memory**, the access masks. What the work before wrote with its source accesses is made available, and then visible
  to the destination accesses of the work after. Without this half, the work is in order and a read may still not see
  the write: a GPU keeps data in caches close to where it was written.

@figure promises

## Step 2 · The stages, and what happens at each {background}

A barrier names stages by what happens in them. A draw goes through its stages in order (the figure shows the main
ones; tessellation, geometry and a few more sit among them when a pipeline has them); a dispatch, a copy, a blit and a
clear each have one of their own (Step 5 says why a blit is not a copy):

@figure stages

Each access is done only at the stages that can do it: Lesson 67, Step 3 measured `INPUT_ATTACHMENT_READ` named with
`COLOR_ATTACHMENT_OUTPUT`, VUID 03089, because input attachments are read in the fragment shader. Lesson 66's table
gives each usage its stage. For this lesson's two dispatches: `COMPUTE_SHADER` on both sides, `SHADER_STORAGE_WRITE`
before and `SHADER_STORAGE_READ` after.

## Step 3 · Measured: one barrier, each part wrong {background}

Two dispatches of 64: the first writes image A, at x a grey of `4x + 3`; the second writes image B, at x what A holds at
x + 1 (at the last x, 63, A's first texel: `(x + 1) % 64`), a value another invocation wrote in the dispatch before. Between them, one barrier on A, right and with each part
wrong; B is then compared with what it should hold (`renders/measure68.cpp`, run by `renders/make.sh` with validation
layer 1.3.275, loaded by `renders/with275.sh`; everything it printed is in `renders/make.out`, the layer's words in
`renders/words.out`). The program's messenger only listens: it returns `VK_FALSE`, so each call the layer reports on
is still made, and every dispatch ran:

@terminal renders/make.out 1-28

On the course's GPU, B was right every time, with no barrier at all. Layer 1.3.275's checks reported every barrier
that was wrong, each as the read of A after its write with nothing ordering the two:

- the stages alone (case 3): the work in order, and nothing made visible;
- one access without the other (cases 4 and 5): a write made available and visible to nothing, or a read made ready
  for a write nobody made available;
- a stage that is not the one the work runs at (cases 6 and 7): `FRAGMENT_SHADER` or `VERTEX_SHADER` covers no
  dispatch.

`ALL_COMMANDS` with `MEMORY_WRITE` and `MEMORY_READ` passed (case 8), and makes everything after wait for everything
before: right, and Lesson 66's `BarrierIsOverbroad` is the check that finds it. A memory barrier for all memory, with
case 1's masks, passed too (case 9): A's layout does not change, so the image barrier's layouts add nothing here.

## Step 4 · Measured: what the checks can see {background}

The checks decide what a dispatch reads and writes from its shader: from what the shader does to each resource, a
store counting as a write and a load as a read, by a static reading of its SPIR-V. Case 1's shaders also declare A
`writeonly` in the first pass, which only stores to it, and `readonly` in the second, which only loads from it.
Declared neither way, and as one shader for both passes, choosing its pass by a push constant:

@terminal renders/make.out 29-37

Declared neither way (cases 10 and 11), the shaders do what case 1's do, and the checks said what they said for cases
2 and 1: the missing barrier found as a read after a write ("usage: SYNC_COMPUTE_SHADER_SHADER_STORAGE_READ,
prior_usage: SYNC_COMPUTE_SHADER_SHADER_STORAGE_WRITE", `renders/words.out`), and the barrier to a storage read
passed: the second pass, which only loads from A, was counted as a reader. The qualifiers changed nothing the layer
saw. Case 12 is one shader, bound for both dispatches; it contains a store to A and a load from it, chosen at run
time. Layer 1.3.275, the one these runs were made with, reported nothing; why is not known from here.

The apps of this lesson run under another layer, 1.4.357, the one `RunApps` found on the machine these runs were made
on. Measured
again with it (`renders/make14.sh`; everything in `renders/make14.out`, the layer's words in `renders/words14.out`),
the same twelve cases came out otherwise. Asked as these runs ask, with the synchronization feature alone, it
reported nothing in any of them, the missing barrier of case 2 among them:

@terminal renders/make14.out 1-8

Layer 1.4.357 counts what a shader reads and writes through its descriptors only with a setting,
`syncval_shader_accesses_heuristic`, off by default, which your framework turns on ([Lesson 37](lesson:37#step-14),
Step 14). Its manifest's words: "Take into account memory accesses performed by the shader based on SPIR-V static
analysis. Warning: can produce false-positives, can ignore certain types of accesses, does not support
VK_EXT_descriptor_buffer." With it, eleven of the twelve came out as with layer 1.3.275: cases 2 to 7 and 10
reported, cases 1, 8, 9 and 11 passing. Case 12 was reported too, as a write after a write: by its static reading,
the one shader stores to A, so both dispatches count as writing it.

@terminal renders/make14.out 67-76

So whether a missing barrier is seen depends on the layer's version and on how it is asked: a check that says nothing
has proved nothing. Both apps of this lesson keep one pipeline for each kind of work, each shader doing to each
resource only what that work does: the arrangement in which both layers, the newer with its setting on, found every
missing or wrong barrier measured here (cases 2 to 7, and 10). Their shaders also declare `writeonly` where they only
store and `readonly` where they only load: not for the layer, which reads the instructions, but for the reader, and
for the compiler, which then refuses a load from a write-only image or a store to a read-only buffer.

## Step 5 · Three more stages, and how far a barrier reaches {background}

The two apps meet work that Steps 1 to 4 did not: a blit, a draw's vertex input, a mip chain, and one buffer used by
three kinds of work. Each brings a stage to name, and a question of how much of the resource a barrier covers.

- **A blit is not a copy.** `VK_PIPELINE_STAGE_2_COPY_BIT` "specifies the execution of all copy commands, including
  vkCmdCopyQueryPoolResults, with the exception of vkCmdBlitImage2 and vkCmdBlitImage", and
  `VK_PIPELINE_STAGE_2_BLIT_BIT` "specifies the execution of vkCmdBlitImage2 and vkCmdBlitImage" (the specification's
  synchronization chapter as Vulkan-Docs 1.4.367 has it; the exception is there from 1.4.362 on). In 1.4.357, the
  version of the validation layer these runs use, the words are older, as in 1.3.275: `COPY_BIT` covers "all copy
  commands, including vkCmdCopyQueryPoolResults", with no exception, and `BLIT_BIT` names only `vkCmdBlitImage`;
  layer 1.4.357 already counts a blit at `BLIT` and not at `COPY` (Step 6, run a03). Lesson 66's table has rows for copies, and they name `COPY`
  ([Lesson 66](lesson:66#step-7), Step 7): right for `vkCmdCopyImage` and `vkCmdCopyBuffer`, wrong for a blit. Both
  write with `TRANSFER_WRITE` and read with `TRANSFER_READ`, which (in 1.4.357's words, the same in 1.4.367) "occurs in the VK_PIPELINE_STAGE_2_COPY_BIT,
  VK_PIPELINE_STAGE_2_BLIT_BIT, or VK_PIPELINE_STAGE_2_RESOLVE_BIT [[pipeline]] stages": the access is the same, the stage
  is not. Measured in Step 6: App A's barriers with the blits at `COPY` stop at stage 4.
- **Vertex input is a stage before any shader.** A draw reads its vertex buffers itself, before the vertex shader
  runs: `VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT` (1.4.357) "specifies read access to a vertex buffer as part of a drawing command,
  bound by vkCmdBindVertexBuffers. Such access occurs in the VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT [[pipeline]]
  stage." A compute shader's writes that a draw reads as vertices are made visible to that access at that stage, not
  to a shader's storage read at `VERTEX_SHADER`.
- **An image barrier names its levels.** `VkImageMemoryBarrier2`'s `subresourceRange` says which mip levels (and [[layers]])
  it covers: its layouts change on those levels, and its promises cover those levels only. A mip chain is built level
  by level, each level written by one blit and read by the next, so each barrier between two blits is on one level
  ([Lesson 29](lesson:29#step-1), Step 1 said so; Lesson 26's `TransitionImage` with an aspect [[moves]] every level at once; its range form, one level).
- **A buffer barrier names its bytes.** `VkBufferMemoryBarrier2` has an `offset` and a `size`. One buffer can hold
  several things, used by different work: a barrier on bytes the work before did not write, or the work after does not
  read, promises nothing about the bytes that matter.
- **A read leaves nothing to make available.** A level a blit only read has no write to make available, so its next
  barrier's source half is the blit's stage and no access, as Lesson 26's table has it for a layout last used for
  reading (`TRANSFER_SRC_OPTIMAL`: `TRANSFER`, `NONE`; [Lesson 26](lesson:26#step-3), Steps 3 and 4). The stage still matters: the change of layout must
  wait for the read to finish.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework, under
validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318) (`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every
line of what was said is in `renders/appvariants.out`):

| Run | Lesson | The change | Where `RunApps` stops | What fails, or what the layer says |
|---|---|---|---|---|
| a01 | 68 | after the dispatch, level 0's barrier from no stage and no access | stage 4 | a hazard: the change of layout after the dispatch's write |
| a02 | 68 | the same barrier from the dispatch's stage, but no access | stage 4 | the same hazard |
| a03 | 68 | the blits' sides at `COPY`, Lesson 66's copy rows, not `BLIT` | stage 4 | hazards at the blits and at the barriers after them, 19 reported |
| a04 | 68 | the barrier between two blits on every level | stage 4 | layout errors, and hazards |
| a05 | 68 | the level just written made ready for a write, not a read | stage 4 | a hazard at each next blit |
| a06 | 68 | no barrier between two blits | stage 4 | layout errors, and hazards |
| a07 | 68 | the chain made ready for `VERTEX_SHADER`, not `FRAGMENT_SHADER` | stage 4 | a hazard at the draw |
| a08 | 68 | the chain made ready for `COMPUTE_SHADER` | stage 4 | the same hazard |
| a09 | 68 | level 8 into the fragment shader with no access | stage 4 | a hazard: the change of layout after the last blit's write |
| a10 | 68 | every barrier of the chain `ALL_COMMANDS`, `MEMORY_WRITE` to `MEMORY_READ` and `MEMORY_WRITE` | passes, 6 of 6 | none: below |
| a11 | 68 | the dispatch's descriptor the whole chain's view, not level 0's | stage 4 | levels 1 to 8 not in `GENERAL`, and a hazard |
| a20 | 29 | every level blitted from level 0 | stage 5, 2 of 6 | the ring, its edge, and both checks of the glow |
| a21 | 29 | the blits with a nearest filter | stage 5, 2 of 6 | the same four |
| a22 | 29 | the glow read with `texture()` | stage 3 | "No level is left to the GPU" |
| a25 | 29 | every read with `texture()`, the sign's too | stage 3 | both checks of the shader |
| a23 | 29 | the glow from levels 0 to 4, not 1 to 5 | stage 5, 2 of 6 | the ring, its edge, and both checks of the glow |
| a24 | 29 | every level's half texel from level 0's size | stage 5, 5 of 6 | "Under the bar, the widest levels glow" |
| a30 | 28 | the sampler left to repeat, its default | stage 5, 4 of 6 | the wall, and the edge tube's glow |
| a31 | 28 | the sampler nearest | stage 5, 3 of 6 | the tube's edge, and both checks of the glow |
| a32 | 28 | the sampler's levels limited to 0 | stage 5, 2 of 6 | the ring, its edge, and both checks of the glow |
| b01 | 68 | no barrier between the copy and the dispatch | stage 4 | a hazard at the dispatch |
| b02 | 68 | the copy waited for at `CLEAR`, not `COPY` | stage 4 | the same hazard |
| b03 | 68 | the copy's stage, but no access | stage 4 | the same hazard |
| b04 | 68 | no barrier between the dispatch and the draw | stage 4 | a hazard at each draw |
| b05 | 68 | the vertices made ready for `VERTEX_SHADER`'s storage reads | stage 4 | the same hazard |
| b06 | 68 | `VERTEX_ATTRIBUTE_INPUT`, but no access | stage 4 | the same hazard |
| b07 | 68 | the barrier before the draw on the strokes' bytes | stage 4 | the same hazard |
| b08 | 68 | the barrier before the draw on the whole buffer | passes, 7 of 7 | none: below |
| b09 | 68 | the barrier before the draw recorded before the dispatch | stage 4 | the same hazard |
| b10 | 68 | both barriers `ALL_COMMANDS`, `MEMORY_WRITE` to `MEMORY_READ` and `MEMORY_WRITE` | passes, 7 of 7 | none: below |
| b20 | 21 | the rendering loads the target, not clears it | stage 5, 6 of 7 | "The canvas is cleared" |
| b21 | 21 | the colour attribute at offset 8, the brush's | stage 5, 1 of 7 | all six of the strokes |
| b22 | 21 | the vertex binding's stride 16, not 32 | stage 5, 1 of 7 | all six of the strokes |
| b23 | 21 | the pipeline made for `R8G8B8A8_SRGB` | stage 4 | a validation error at each draw |
| b30 | 22 | a triangle list, not a strip | stage 5, 2 of 7 | five: the strokes in pieces |
| b31 | 22 | each section's right vertex first | stage 5, 1 of 7 | all six of the strokes: nothing drawn |
| b32 | 22 | each strip begun one vertex late | stage 5, 1 of 7 | all six of the strokes: nothing drawn |
| b40 | App B | the strokes painted last first | stage 5, 5 of 7 | the two crossings |

The lessons are those each mistake belongs to: this lesson's (68), and the older ones the apps use. Run a11 was made again
on 22 November (`renders/fence_now.sh`, `renders/fence_now.out`): in `renders/appvariants.out`, of 13 November, its last
report is "vkResetFences(): pFences[0] (VkFence ... [Glow frame]) is in use" (`VUID-vkResetFences-pFences-01123`), an
error of the reference framework's frame loop of then, not of the mistake, which today's framework no longer gives.

Every check of both apps fails for at least one mistake aimed at it, and each older lesson's mistakes are caught: by
a check of the picture, at stage 3, or (b23) by the layer at stage 4. Every barrier mistake measured here stops at stage 4, before the picture is looked at; Step 3 measured
why the picture would not have helped: on this GPU, the read after a missing barrier saw the right values every time.
The hazards read as the layer writes them, for instance run a03's:

@terminal renders/appvariants.out 63-70

Two of the mistakes of the picture, as they drew: App A's sampler left to repeat (run a30), where the coarse levels'
reads past the right edge take the left edge's texels and the edge tube glows on the wrong side; and App B's strokes
drawn as a triangle list (run b30), where every three vertices make one triangle and every second one faces away
(the captures of those two runs of `renders/appvariants.sh`):

@image 68a-sampler-repeats.png,68b-triangle-list.png Left, App A with the sampler repeating: magenta glow along the right edge. Right, App B's strokes as a triangle list: each stroke 32 separate triangles, the 16 that face the screen drawn, where its strip has 94.

Three runs pass, and none of them is a mistake, only wider than it must be: a10 and b10 make all the work
after a barrier wait for all the work before it (`ALL_COMMANDS`), and b08 covers the whole buffer where only the vertices' bytes
needed it. Each is correct and costs time on a GPU that could have overlapped the work; Lesson 66's
`BarrierIsOverbroad` finds such barriers, and here they are checked only by reading them. A fourth thing no check can
see is a barrier between one frame and the next: neither app has one (each frame's first barrier waits for
nothing), and the next frame's dispatch writes what this frame's draw read. Over three frames, both apps pass every
stage (`renders/appvariants.out`, lines 9 to 17 and 25 to 32): the framework waits for each frame's fence before the
next begins, and with that wait between them the layer reports nothing. The apps rely on that wait: with two frames
at once ([Lesson 37](lesson:37#step-1), Step 1), one frame's work could overlap the next one's. Checked only by
reading it.

# Part 2 · Where the code goes

## Step 7 · Two apps, six files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/68a/Source/` (new) | `main.cpp`, `Glow.hpp`, `Glow.cpp`, `Shaders/sign.comp`, `Shaders/glow.vert`, `Shaders/glow.frag` | 8 to 12 |
| `Apps/68b/Source/` (new) | `main.cpp`, `Painter.hpp`, `Painter.cpp`, `Shaders/ribbons.comp`, `Shaders/brush.vert`, `Shaders/brush.frag` | 13 to 16 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21), as Lesson 56's two are: `Setup` makes what every frame
uses, `ExecuteIteration` records and submits one frame, and `main.cpp` runs the class. The framework takes the
ceremony and never the topic: every barrier's stages and accesses are the app's (`Framework/App.hpp`). Each app also
uses two older lessons, where it needs them:

- App A uses [Lesson 29](lesson:29) (a mip chain, built level by level with blits, and the levels read by the shader's
  own choice, `textureLod`) and [Lesson 28](lesson:28) (a sampler: linear filtering, and clamping at the edge).
- App B uses [Lesson 21](lesson:21) (the pipeline builder: vertex input read from a buffer, and a pipeline made for
  dynamic rendering into the target) and [Lesson 22](lesson:22) (a triangle strip: each vertex and the two before
  it make a triangle, every second one turned round).

`RunApps 68` runs both apps, App A and then App B, each through the five stages of [Lesson 56](lesson:56#step-6),
Step 6; `RunApps 68a` runs only App A. Stage 3 checks the shader the spec's `shader` line names: App A's `glow.frag`.
App B's spec names none, and `RunApps` says so at stage 3 and goes on. Stage 4 is this lesson's: `RunApps` runs each
app with the validation layer and its synchronization checks on, and stops on anything the layer reports, a
validation error or a synchronization hazard. The framework's messenger only listens (it returns `VK_FALSE`): a call
the layer reports on is still made, the app runs to its end and captures its frame, and stage 4 then fails on the
count, "The validation layer reported N error(s)". So "stage 4 stops on" below names the report that made it fail.
Run `RunApps.bat 68a` (Linux: `./RunApps.sh 68a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a wall {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Glow.hpp` and `Glow.cpp`, the class
`Apps::Glow`. `Setup` makes the device, with a queue family that can draw and dispatch. Each frame, for now, draws
nothing: one rendering of the target whose load clears it to the colour the wall will have, `120F2A`, then the target
in the layout the framework expects. Its input is the command line, which the framework reads; its result, a captured
frame of the wall alone. A device that cannot be made, or a submission that fails, comes back as an error, which the
framework logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and the
   frame loop ([Lesson 37](lesson:37), Steps 11 to 21); an app says what it makes and what a frame does. `main.cpp`
   hands the class to `FRG::Framework::Run`, as Lesson 56's apps do ([Lesson 56](lesson:56#step-8), Step 8).
2. **Setup as named steps.** `RunSteps` (Lesson 37, Step 11) runs a list of named steps in order and stops at the
   first failure, saying which. The first is `CreateDevice`, given a `DeviceFeatureSet`
   ([Lesson 06](lesson:6#step-16), Step 16) that asks for `GraphicsOperations()` and `ComputeOperations()`: this app
   draws and dispatches, on one queue.
3. **The target is drawn into, not copied onto.** App A's second pass is a draw, so the target is the rendering's
   colour attachment: `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL` before it (`TransitionImage`,
   [Lesson 26](lesson:26#step-14), Step 14), `FinalLayout()` after it. `vkCmdBeginRendering` takes the attachment and
   how it is loaded and stored, a `VkRenderingAttachmentInfo` as [Lesson 45](lesson:45#step-15), Step 15 builds them,
   in a `VkRenderingInfo` that adds the area and the layer count. A rendering
   starts with a load of each attachment: `VK_ATTACHMENT_LOAD_OP_CLEAR` writes the clear colour everywhere, which is all
   this step's frame does.
4. **A stand-in that looks like the end.** The finished picture's wall, far from the sign, is `120F2A` (Step 12's
   run): the stand-in clears to that. No check reads it: `RunApps` stops at stage 3 until Step 11 writes `glow.frag`,
   and Step 11 replaces the clear, since its triangle covers every pixel and the load there need not clear.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Glow.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Glow`.
2. `Glow.hpp`: the class `Glow`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides, `Setup` and `ExecuteIteration`.
3. `Glow.cpp`: in an unnamed namespace the wall's colour, `0x120F2A`. The constructor passes `"Glow"` and a one-line
   brief to `App`.
4. `Setup`: return `RunSteps` of one step, `"device"`: a `DeviceFeatureSet`, its `GraphicsOperations()` and
   `ComputeOperations()`, then `CreateDevice` given the set, moved in.
5. `ExecuteIteration`: begin the frame's command buffer for one submission; move the target, the `Image()` of the
   frame's `Target()`, from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL` with
   `TransitionImage`.
6. A `VkRenderingAttachmentInfo`: the target's `View()`, `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`, load
   `VK_ATTACHMENT_LOAD_OP_CLEAR` with the wall from `Colour::FromHex()` as the clear colour, store
   `VK_ATTACHMENT_STORE_OP_STORE`. A `VkRenderingInfo`: the target's `Area()`, one layer, that one attachment.
7. `vkCmdBeginRendering()`, then at once `vkCmdEndRendering()`. Move the target to its `FinalLayout()`; end the
   command buffer; return what the frame's `Submit` returns.

@rules
the class `Apps::Glow` in `Source/Glow.hpp` and `Source/Glow.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README names them.
a device with `GraphicsOperations()` and `ComputeOperations()` | the app draws and dispatches on the one queue the framework submits to. The course's GPU has one queue family that does both (vulkaninfo), so no run here can leave either out: checked only by reading it.
the target from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL` before the rendering | the rendering's attachment says it is in that layout, and the framework starts every frame with the target in `UNDEFINED`.
the clear colour `120F2A`, through `Colour::FromHex` | the finished app's wall at (490, 30), 18, 15, 42, which "The wall far from the sign is dark" reads at Step 12. The target is `UNORM`: it stores the clear's numbers as they are. A stand-in no check reads (stage 3 stops first): checked only by reading it.
the target left in `FinalLayout()`; one `Submit` | the framework reads the target from that layout after the frame (`Framework/App.hpp`, `TargetImage::FinalLayout`), and a frame submits once: a second `Submit` is refused by `Submit` itself ("Frame::Submit called twice in frame N: a frame submits once"), and none is reported after the frame ("ExecuteIteration must Submit exactly once; frame N submitted 0 times"), both in `Framework/App.hpp`.

@checks Stage 3 first looks for `Source/Shaders/glow.frag`, which Step 11 writes: no check is read until then.

@hint
Lesson 56's `Postcard` files are the shape: change the names and the features, and replace the clear command with a
rendering whose load clears. `VkRenderingAttachmentInfo` and `VkRenderingInfo` each need their `sType`;
`clearValue.color` takes `AsClearColor()` of a `Colour`. The trap: `DeviceFeatureSet` cannot be copied, so call its
setters first, then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Glow>(argc, argv)

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet
              features.GraphicsOperations().ComputeOperations()
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    TransitionImage(cb, target, colour, UNDEFINED -> COLOR_ATTACHMENT)
    colour: target's View(), COLOR_ATTACHMENT, load CLEAR to
            FromHex(0x120F2A), store STORE
    rendering: Area(), 1 layer, the one colour attachment
    vkCmdBeginRendering(cb, rendering); vkCmdEndRendering(cb)
    TransitionImage(cb, target, COLOR_ATTACHMENT -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen Stopped at stage 3: the spec names `Shaders/glow.frag`, which Step 11 writes.

## Step 9 · The chain, and the sampler {think}

@job
Two more steps of `Setup`, and the app's two options. `"chain"` makes the image both passes use: 256 by 256,
`R16G16B16A16_SFLOAT`, a full mip chain, with the four usages its users need, and a second view of it that sees level 0
alone. `"sampler"` makes the sampler the fragment shader will read the chain through: linear filtering, linear between
levels, clamped to the edge. Inputs: `--strength` (1) and `--widest` (5). A `--widest` outside 1 to 7 is refused,
`InvalidArgument`, before the chain is made; a failure to make the image, the view or the sampler comes back as it was.

@idea
1. **Options are members.** `AddOption` (`Framework/App.hpp`) in the constructor ties `--strength` and `--widest` to
   members; the framework writes the parsed values into them before `Setup`.
2. **A chain, from one call.** `ImageBuilder`'s `SetFullMipChain()` (`Resources/Image.hpp`) gives the image every level
   down to 1 by 1, `MipLevelCount` of its size ([Lesson 26](lesson:26#step-12), Step 12): 9 for 256. The glow is made
   of those levels: level k is the sign averaged over blocks of 2^k by 2^k texels, which is a blur that costs nothing
   to read ([Lesson 29](lesson:29#step-1), Step 1).
3. **Four users, four usages.** The dispatch stores into level 0 (storage), each blit reads one level (transfer source)
   and writes the next (transfer destination), and the fragment shader samples them all (sampled). A use the image was
   not made for is a validation error.
4. **Light brighter than white.** A tube is 4 times brighter than 1 (Step 10), so that after the chain has averaged a
   tube a few texels wide over a block 32 texels wide, there is still light to glow. `R16G16B16A16_SFLOAT` holds
   numbers above 1; `UNORM` would cut them at 1.
5. **A view of level 0.** The image's own view sees every level, which the fragment shader needs. The dispatch writes
   level 0 only, so its descriptor gets a view of that level alone, `ImageView::Create` with a range of level 0
   ([Lesson 48](lesson:48#step-12), Step 12). Through the whole chain's view, the descriptor would say that the
   dispatch uses every level, in `GENERAL`, while levels 1 to 8 are not in it (Step 6 measures it).
6. **How the chain is read.** A sampler is the policy of every read ([Lesson 28](lesson:28#step-3), Steps 3 and 4):
   linear, the four nearest texels mixed; clamped to the edge, a read past the edge takes the edge's texels, not those
   of the far side, which repeating would bring in. `SamplerBuilder` (Lesson 26, Steps 22 and 24) repeats unless told.

@plan
1. `Glow.hpp`: the members `strength_` (1) and `widest_` (5); `chainDesc_` (a `Resources::ImageDesc`), `levels_`, and
   `std::optional`s of `Resources::Image`, `Resources::ImageView` and `Resources::Sampler`: `chain_`, `level0_`,
   `sampler_`; the functions `MakeChain` and `MakeSampler`.
2. `Glow.cpp`: the sign's size, `kSign`, 256. The constructor: `AddOption` of `"strength"` and
   of `"widest"`, each with a line of help and its member.
3. `Setup`: two more steps after `"device"`, `"chain"` and `"sampler"`.
4. `MakeChain`: an `ImageBuilder`: `SetExtent()` 256 by 256, `SetFormat()` `VK_FORMAT_R16G16B16A16_SFLOAT`,
   `SetFullMipChain()`, `AddUsage()` of storage, transfer source, transfer destination and sampled, the name `"chain"`.
   Keep its `Desc()` in `chainDesc_` and the level count in `levels_`.
5. If `widest_` is below 1, or not below `levels_` less 1, return `Failed` with `ErrorCode::InvalidArgument` and a
   sentence that names the range and the value.
6. `Build()` the image into `chain_`, returning a failure. Log the chain's size and its number of levels at Info, the
   numbers from `kSign` and `levels_`.
7. A `Resources::ImageViewDesc` whose range is the colour aspect, level 0, one level, layer 0, one layer; return
   `ImageView::Create()` with the device, the chain's `Handle()`, `chainDesc_` and that, moved into `level0_`.
8. `MakeSampler`: a `SamplerBuilder` with `SetFilter()` linear, `SetMipmapMode()` linear, `SetAddressMode()` clamp to
   edge; `Build()` into `sampler_`.

@rules
the chain: 256 by 256, `VK_FORMAT_R16G16B16A16_SFLOAT`, every level | the shaders and the checks are worked out for 256 texels across, spread over the 512 pixels of the target; the glow reads levels 1 to 5 of 9. The shader's `rgba16f` is this format (Step 10).
the usages: storage, transfer source, transfer destination, sampled | one for each user: "the imageView member of each element of pImageInfo must have been created with the VK_IMAGE_USAGE_STORAGE_BIT usage flag set" (`VUID-VkWriteDescriptorSet-descriptorType-00339`, 1.4.357), and the blits' and the sampler's rules alike.
`--widest` from 1 to 7, refused otherwise with `InvalidArgument` | level 0 is the sign itself, not its glow; level 8 is 1 by 1, one colour over the whole target. The refusal comes before the chain is made, with a sentence, not as a picture that is wrong.
a second view, of level 0 alone, for the dispatch | the dispatch stores into one level, and its descriptor should name exactly that. Through the chain's own view, every level, the descriptor would say that the dispatch uses all 9 levels in `GENERAL`, while levels 1 to 8 are in another layout or none: stage 4 stops on the layer's report at the submission, which "expects VkImage ... [chain] (subresource: ... mipLevel = 1 ...) to be in layout VK_IMAGE_LAYOUT_GENERAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED", and the same for levels 2 to 8, and on a hazard: the layer counts the dispatch as writing every level (run a11).
the sampler linear, linear between levels, clamped to the edge | the glow's reads of the coarse levels reach past the image's edge near it, and a read of a level between its texels mixes four of them. Measured: left to repeat, the right edge glows magenta with the edge tube's light from the left, and two checks fail (run a30); nearest, the tube's edge and the glow are blocky, three checks fail (run a31); the levels limited to 0 to 0 (`SetLodRange`), every read is level 0 and there is no glow, four checks fail (run a32). Linear between levels: the shader reads whole levels only, so no run here can tell it from nearest; checked only by reading it.

@checks Still stage 3: the spec's shader, `glow.frag`, is Step 11's.

@hint
`ImageBuilder`, `SetFullMipChain` and `Desc()` are in `Resources/Image.hpp`; `ImageView` and `ImageViewDesc` in
`Resources/ImageView.hpp`; `SamplerBuilder` and the `Filter`, `MipmapMode` and `AddressMode` enums in
`Resources/Sampler.hpp`. Call `Desc()` before `Build()`: the view needs the description the image was made from. The
trap: the builder's default address mode repeats.

@pseudo
constants: kSign = 256

Glow(): AddOption("strength", ..., strength_)
        AddOption("widest", ..., widest_)
Setup: ... "device", then "chain": MakeChain(), "sampler": MakeSampler()

MakeChain:
    builder = ImageBuilder: extent 256 x 256, R16G16B16A16_SFLOAT,
              SetFullMipChain(), usage STORAGE | TRANSFER_SRC |
              TRANSFER_DST | SAMPLED, name "chain"
    chainDesc_ = builder.Desc(); levels_ = chainDesc_.mipLevels
    if widest_ < 1 or widest_ >= levels_ - 1:
        return Failed(InvalidArgument, "--widest must be from 1 to ...")
    builder.Build(Device(), Allocator()) into chain_   (failure: return it)
    log "the chain: 256 x 256, <levels_> levels"
    view: range = colour, level 0, 1 level, layer 0, 1 layer
    return ImageView::Create(Device(), chain_.Handle(), chainDesc_, view)
           into level0_

MakeSampler: SamplerBuilder: SetFilter(Linear), SetMipmapMode(Linear),
             SetAddressMode(ClampToEdge), Build(Device()) into sampler_

@mine

@seen Still stage 3. The two new steps of `Setup` first run at Step 11.

## Step 10 · The sign: a compute pass into level 0 {think}

@job
The first pass. `Source/Shaders/sign.comp`, new: one invocation a texel of level 0, it works out the light of the wall
and three tubes there and stores it. In the app: the descriptor set both pipelines will share (binding 0 the storage
view of level 0, binding 1 the whole chain with the sampler), the compute pipeline, and each frame, before the target
is touched, the first barrier of the chain and the dispatch. Nothing reads level 0 yet: the picture is still the wall.

@idea
1. **One invocation a texel.** 256 by 256 texels are 32 by 32 groups of 8 by 8, exactly: no invocation is past the
   edge. Texel (x, y)'s middle is (x + 0.5, y + 0.5).
2. **A tube is a distance.** A tube's light at a texel depends only on how far the texel's middle is from the tube's
   middle line: full within 1 texel, falling to nothing at 2, `clamp(2 - d, 0, 1)`. The ring's distance is how far
   the point is from the circle, `| |p - centre| - radius |`; a straight tube's, the distance to a segment: the point's
   projection onto the segment, clamped to its ends.
3. **Light, not colour.** The tubes' light adds to the wall's, times 4: brighter than white, which `rgba16f` keeps
   (Step 9). The fragment shader turns light into colour at the end (Step 11).
4. **The first barrier: from nothing.** Each frame the dispatch writes every texel of level 0, so what was there does
   not matter: the barrier comes from `UNDEFINED`, stage `NONE`, no access, nothing to wait for. Its destination is
   the dispatch: `COMPUTE_SHADER`, `SHADER_STORAGE_WRITE`, `GENERAL`, which is Lesson 66's row for a storage write,
   `StageAccessFor(Usage::StorageWrite)` ([Lesson 66](lesson:66#step-7), Step 7).
5. **A barrier of your own, from two sides.** Each side of a barrier is a stage, an access and a layout: Lesson 66's
   `StageAccess`. A small function makes one `VkImageMemoryBarrier2` from two of them and a range of levels; another
   records several as one dependency, with `vkCmdPipelineBarrier2`. Every barrier of the chain is then one line that
   names its levels and its two sides.

@figure frame_a

@plan
1. `Source/Shaders/sign.comp`: GLSL 450; local size 8 by 8; set 0, binding 0: `rgba16f`, `writeonly`, an `image2D`
   named `sign`.
2. A function of a point and two ends: the distance from the point to the segment between them (the projection's
   fraction along it, clamped from 0 to 1). A function `Tube` of a distance: `clamp()` of 2 less it, from 0 to 1.
3. `main`: the texel from the global invocation [[id]]'s x and y; p is that plus 0.5; the light starts as the wall,
   (0.012, 0.010, 0.030); add 4 times each tube's colour times its `Tube`: the ring (centre (128, 112), radius 64,
   (0.15, 0.85, 1.00)), the bar ((64, 212) to (192, 212), (1.00, 0.50, 0.08)), the edge tube ((6, 40) to (6, 216),
   (1.00, 0.10, 0.60)). `imageStore()` the light, alpha 1, at the texel.
4. `Glow.hpp`: include `FrameGraph/RenderGraph.hpp` and the set and pipeline headers; members `setLayout_`, `sets_`,
   `set_` and `sign_` (as Lesson 56's App A has them); the functions `MakeSet`, `MakePipelines` and `RecordChain`, the
   last `const`, taking the command buffer.
5. `Glow.cpp`, in the unnamed namespace: `kGroup`, 8; `kNothing`, a `StageAccess` of `VK_PIPELINE_STAGE_2_NONE`,
   `VK_ACCESS_2_NONE`, `VK_IMAGE_LAYOUT_UNDEFINED`. `Levels`: given the image, the first level, the count and the two
   sides, a `VkImageMemoryBarrier2` with the before side's stage, access and layout as its source half, the after
   side's as its destination half, both families `VK_QUEUE_FAMILY_IGNORED`, and the range colour, those levels, layer
   0, one layer. `Record`: a `VkDependencyInfo` of a span of image barriers, recorded with `vkCmdPipelineBarrier2()`.
6. `Setup`: two more steps, `"set"` and `"pipelines"`. `MakeSet`: the set layout, binding 0 a storage image for the
   compute stage and binding 1 a combined image sampler for the fragment stage; an allocator of one set with one of
   each; the set; `WriteImage` of `level0_`'s `Handle()` at 0, no sampler, `VK_IMAGE_LAYOUT_GENERAL`, storage image;
   `WriteImage` of the chain's `View()` at 1, with the sampler, `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`; `Update`.
   `MakePipelines`: the compute pipeline from `ShaderPath()` of `"Shaders/sign.comp"`, with the set layout, into
   `sign_`.
7. `RecordChain`: `written` is `StageAccessFor()` of `Usage::StorageWrite`. `Record` one barrier, `Levels` of the
   chain, level 0, one level, from `kNothing` to `written`. Bind `sign_`, bind the set at the compute bind point, and
   `vkCmdDispatch()` 32 by 32 by 1 (the size over `kGroup`).
8. `ExecuteIteration`: after beginning, `RecordChain()` with the command buffer; the rest as Step 8.

@rules
the shader's image: set 0, binding 0, `rgba16f`, `writeonly` `image2D` | the set's binding 0 is level 0 of the chain, `R16G16B16A16_SFLOAT`. `writeonly`: the pass only stores to it, which a reader then sees at a glance, and the compiler refuses a load from it. The layer's checks go by what the shader does, not by the qualifier (Step 4).
32 by 32 groups of 8 by 8 | one invocation a texel of 256 by 256; no group is partly past the edge.
the tubes as the README gives them: the wall (0.012, 0.010, 0.030); each tube 4 times its colour times `clamp(2 - d, 0, 1)` | every check of the picture reads colours made from this light, at texels whose distance from each tube is known (`expected.spec`'s first lines). The light above 1 is what the glow is made of: the checks of the glow read it after the chain has averaged it.
the first barrier: level 0 only, from `NONE`, no access, `UNDEFINED`, to `COMPUTE_SHADER`, `SHADER_STORAGE_WRITE`, `GENERAL` | the dispatch writes level 0 in `GENERAL`, the layout its descriptor names ("the imageLayout member of each element of pImageInfo must be a member of the list given in Storage Image", `VUID-VkWriteDescriptorSet-descriptorType-04152`). From `UNDEFINED`, because the dispatch writes every texel. Without it, level 0 is still in `UNDEFINED` when the dispatch stores to it: a validation error at the submission, as Lesson 56, Step 5 measured for its card (run a10 there); not measured for this app. The source half is `NONE`, no access: before it in this frame there is nothing; the frame before is the framework's fence's business.
the set: binding 0 storage image, compute stage; binding 1 combined image sampler, fragment stage; one set for both pipelines | each pipeline uses its own binding, and a binding a pipeline's shader does not use is allowed: every run of the finished app binds the one set for both, and stage 4 passes.
the compute pipeline built with the set layout | "If a resource variable is declared in a shader and layout is not VK_NULL_HANDLE, the corresponding descriptor set in layout must match the shader stage" (`VUID-VkComputePipelineCreateInfo-layout-07988`, 1.4.357).

@checks Still stage 3: `glow.frag` is Step 11's.

@hint
`gl_GlobalInvocationID` is a `uvec3`: `ivec2(gl_GlobalInvocationID.xy)`. The segment's distance: `t = clamp(dot(p - a,
b - a) / dot(b - a, b - a), 0, 1)`, then `length(p - (a + t (b - a)))`. `StageAccess` and `StageAccessFor` are in
`FrameGraph/RenderGraph.hpp`; `std::span` takes a `std::array` as it is. `VkImageMemoryBarrier2` and `VkDependencyInfo`
each need their `sType`.

@pseudo
sign.comp:
    local size 8 x 8; binding 0: rgba16f writeonly image2D sign
    Segment(p, a, b): t = clamp(dot(p - a, b - a) / dot(b - a, b - a), 0, 1)
                      return length(p - (a + t * (b - a)))
    Tube(d): return clamp(2 - d, 0, 1)
    main: texel = ivec2(global id .xy); p = vec2(texel) + 0.5
          light = (0.012, 0.010, 0.030)
              + 4 * ring colour * Tube(abs(length(p - (128, 112)) - 64))
              + 4 * bar colour * Tube(Segment(p, (64, 212), (192, 212)))
              + 4 * edge colour * Tube(Segment(p, (6, 40), (6, 216)))
          imageStore(sign, texel, vec4(light, 1))

Levels(image, first, count, before, after):
    b = VkImageMemoryBarrier2: before's stage, access, layout -> after's;
        families IGNORED; image; {COLOR, first, count, layer 0, 1}
Record(cb, barriers): vkCmdPipelineBarrier2(cb, dependency of them all)

RecordChain(cb):
    written = StageAccessFor(StorageWrite)
    Record(cb, { Levels(chain, 0, 1, kNothing, written) })
    sign_.Bind(cb); bind set_ at COMPUTE with sign_.Layout()
    vkCmdDispatch(cb, 256 / 8, 256 / 8, 1)

@mine

@seen Still stage 3: `RunApps` checks the fragment shader before it runs the app, so the dispatch first runs at Step 11.

## Step 11 · The second pass: the fragment shader samples {think}

@job
The pass the glow is drawn by. `Source/Shaders/glow.vert` and `glow.frag`, new: one triangle over the target, and for
each pixel the sign from level 0 of the chain plus the glow, levels 1 to `widest`, each read softly, through the
sampler; the sum of light turned into a colour. In the app: the draw pipeline, the barrier between the two passes, and
the draw in the rendering, which no longer clears. The blits are Step 12's: for now levels 1 to 8 hold nothing that was
written, and the barrier between the passes takes level 0 straight from the dispatch to the fragment shader.

@idea
1. **The barrier between the passes.** The fragment shader samples what the dispatch stored. Its source half is the
   dispatch: `COMPUTE_SHADER`, `SHADER_STORAGE_WRITE`, `GENERAL`. Its destination half is the fragment shader's read
   through a sampler: `FRAGMENT_SHADER`, `SHADER_SAMPLED_READ`, `SHADER_READ_ONLY_OPTIMAL`, Lesson 66's row for a
   sampled texture, `StageAccessFor(Usage::SampledTexture)`. Not `VERTEX_SHADER`, not `COMPUTE_SHADER`: the stage that
   reads (Step 6 measures both).
2. **Every level the shader can read must be in the layout the set says.** The descriptor at binding 1 is the chain's
   view of all 9 levels, in `SHADER_READ_ONLY_OPTIMAL`. Until Step 12 writes levels 1 to 8, they come from nothing
   into that layout, in the same dependency: their contents are whatever was there.
3. **Light into colour, once.** The sign at level 0 is `textureLod(chain, uv, 0)`. Each glow level is read four
   times, half a texel of that level away from uv along each diagonal, and the four averaged: with uv at a texel's
   middle, that weighs a 3 by 3 block of the level's texels 1, 2, 1 each way, a softer blur than one linear read, which
   shows the level's squares. `textureSize(chain, level)` gives the level's size in texels. The pixel is
   `1 - exp(-light)`: 0 stays 0, bright light goes towards 1 and never past it.
4. **The shader chooses the level.** `textureLod` reads the level it is given. `texture()` would let the GPU choose
   from how fast uv changes across the screen ([Lesson 29](lesson:29#step-2), Steps 2 to 4): here 256 texels over 512
   pixels, a magnification, level 0 every time, and no glow.
5. **One triangle over the target.** Its corners (-1, -1), (-1, 3), (3, -1) cover the whole of clip space; uv is the
   corner times 0.5 plus 0.5, 0 to 1 across the target. The triangle writes every pixel, so the rendering need not
   clear: load `DONT_CARE`.

@plan
1. `glow.vert`: GLSL 450; the three corners in a constant array, chosen by `gl_VertexIndex`; uv out at location 0.
2. `glow.frag`: binding 1 a `sampler2D` named `chain`; a push block of two floats, `strength` and `widest`; uv in at
   location 0; the colour out at location 0. A function `Soft` of a level: half a texel is 0.5 over `textureSize()` of
   that level, as a `vec2`; return the mean of four `textureLod()` reads at uv plus (-h.x, -h.y), (h.x, -h.y),
   (-h.x, h.y) and (h.x, h.y), at that level.
3. `main`: the light is `textureLod()` at level 0; add `strength` times the sum of `Soft` of each level from 1 to
   `widest`; the colour is 1 less `exp()` of minus the light, alpha 1.
4. `Glow.hpp`: a member `glow_`. `MakePipelines`: after the compute pipeline, the draw pipeline:
   `GraphicsPipelineBuilder` with `AddShader()` of both files, `AddColorAttachment()` of `TargetFormat()`, the set
   layout, `AddPushConstantRange()` for the fragment stage, 0, 8 bytes; `Build()` into `glow_`.
5. `RecordChain`, after the dispatch: `sampled` is `StageAccessFor()` of `Usage::SampledTexture`; `Record` two
   barriers as one dependency: `Levels` of level 0, one level, from `written` to `sampled`; `Levels` of levels 1 to 8,
   from `kNothing` to `sampled`.
6. `ExecuteIteration`: the load becomes `VK_ATTACHMENT_LOAD_OP_DONT_CARE`, with no clear value; inside the rendering:
   bind `glow_`, `SetViewportAndScissor()`, bind the set at the graphics bind point, push the two floats, strength and
   widest as a float, `vkCmdDraw()` of 3 vertices.

@rules
`glow.frag` reads the chain with `textureLod` only | stage 3: "The glow reads the levels it chooses" wants `OpImageSampleExplicitLod`, which `textureLod` compiles to, and "No level is left to the GPU" forbids `OpImageSampleImplicitLod`, which `texture()` compiles to. Measured: the glow read with `texture()`, stage 3 stops on "No level is left to the GPU" (run a22).
the glow: levels 1 to `widest`, each the mean of four reads half a texel of that level apart on the diagonals; `strength` times their sum | Measured: levels 0 to 4 in place of 1 to 5, four checks fail (run a23); every level's half texel from level 0's size, "Under the bar, the widest levels glow" fails (run a24).
the pixel `1 - exp(-light)`, alpha 1 | every check of the picture reads colours this makes from the light.
the barrier between the passes, after the dispatch: level 0 from `COMPUTE_SHADER`, `SHADER_STORAGE_WRITE`, `GENERAL` to `FRAGMENT_SHADER`, `SHADER_SAMPLED_READ`, `SHADER_READ_ONLY_OPTIMAL`; levels 1 to 8 from nothing, in the same dependency | the fragment shader samples what the dispatch wrote, through a descriptor of every level in that layout. Step 12 replaces it, with the blits between. Measured: at this step, stage 4 passes (What you see now).
the push range: fragment stage, offset 0, 8 bytes; pushed each frame | the shader's push block is two floats.
the draw pipeline with `TargetFormat()` | dynamic rendering takes the attachment's format from the pipeline ([Lesson 21](lesson:21#step-13), Step 13), and it must be the target's.
the rendering's load `DONT_CARE` | the triangle writes every pixel; nothing loaded is kept.

@checks The shader passes stage 3, and the app runs with no validation error and no hazard: the barrier between the passes is right. No check of the picture passes yet: levels 1 to 8 hold nothing written, which reads as black on this GPU, so there is no glow, and the wall, with no glow of its own, is darker than the finished one.

@hint
In GLSL, `textureLod(chain, uv, lod)` takes the level as a `float`; `textureSize(chain, level)` takes it as an `int`
and returns an `ivec2`. `vkCmdPushConstants` takes the pipeline's `Layout()`, the stage, the offset, the size and a
pointer: a `std::array<float, 2>` is the block. The trap: `widest_` is a `uint32_t`, the block's field a `float`.

@pseudo
glow.vert: corners = (-1, -1), (-1, 3), (3, -1)
           uv = corners[gl_VertexIndex] * 0.5 + 0.5
           gl_Position = (corners[gl_VertexIndex], 0, 1)

glow.frag:
    Soft(level): h = 0.5 / vec2(textureSize(chain, level))
                 return mean of textureLod(chain, uv + (+-h.x, +-h.y),
                                           float(level)).rgb, four ways
    main: light = textureLod(chain, uv, 0).rgb
          for level = 1 .. int(widest): halo += Soft(level)
          light += strength * halo; colour = (1 - exp(-light), 1)

RecordChain, after the dispatch:            (until Step 12)
    sampled = StageAccessFor(SampledTexture)
    Record(cb, { Levels(chain, 0, 1, written, sampled),
                 Levels(chain, 1, levels_ - 1, kNothing, sampled) })

ExecuteIteration, in the rendering (load DONT_CARE now):
    glow_.Bind(cb); frame.SetViewportAndScissor(cb)
    bind set_ at GRAPHICS with glow_.Layout()
    push {strength_, float(widest_)} to FRAGMENT; vkCmdDraw(cb, 3, 1, 0, 0)

@mine

@seen The sign, sharp, with no glow, on a wall darker than it will be: every check of the picture fails until Step 12 fills the chain.

## Step 12 · The chain: each level from the one before {think}

@job
`RecordChain` in full: between the dispatch and the draw, the blits that make levels 1 to 8, each from the level
before, and the barriers they need. After the dispatch, level 0 goes to the blits' source and every other level to
their destination; after each blit, the level it wrote, alone, becomes the next blit's source; after the last, every
level goes to the fragment shader. This replaces Step 11's barrier between the passes. The result is the glow.

@idea
1. **Each level from the one before.** A blit of the whole of level k - 1 into the whole of level k, half its size,
   with `VK_FILTER_LINEAR`: each new texel's middle is the corner of four old ones, so its one linear read is their
   mean ([Lesson 29](lesson:29#step-1), Step 1). From level 0 straight to level 5, a read of 4 texels would stand for
   32 by 32, and thin tubes would fall between them (Step 6 measures it). The sizes come from `MipExtent`
   ([Lesson 48](lesson:48#step-9), Step 9).
2. **The blits' stage is `BLIT`.** Step 5: not `COPY`, Lesson 66's copy rows. So the blits' two sides are the app's
   own: reading, `BLIT`, `TRANSFER_READ`, `TRANSFER_SRC_OPTIMAL`; writing, `BLIT`, `TRANSFER_WRITE`,
   `TRANSFER_DST_OPTIMAL`.
3. **After the dispatch, two barriers in one dependency.** Level 0 from the dispatch to the first blit's read; levels 1
   to 8 from nothing to the blits' writes, since every one of them is written whole before it is read.
4. **Between two blits, one level.** Blit k writes level k; blit k + 1 reads it. The barrier is on level k alone, from
   the write to the read. On more levels it would also change the layout of levels that are not in the layout it
   names (Step 6 measures it). After the last blit nothing reads level 8 as a source: no barrier there.
5. **Into the fragment shader, two sources.** Levels 0 to 7 were last read by a blit: the source is `BLIT`, no access,
   since a read leaves nothing to make available (Step 5). Level 8 was last written: `BLIT`, `TRANSFER_WRITE`. Both to
   `FRAGMENT_SHADER`, `SHADER_SAMPLED_READ`, `SHADER_READ_ONLY_OPTIMAL`, in one dependency.

@figure chain

@plan
1. In the unnamed namespace: `kBlitRead` (`VK_PIPELINE_STAGE_2_BLIT_BIT`, `VK_ACCESS_2_TRANSFER_READ_BIT`,
   `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`), `kBlitWrite` (the same stage, `VK_ACCESS_2_TRANSFER_WRITE_BIT`,
   `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`), `kBlitReadDone` (the same stage, `VK_ACCESS_2_NONE`,
   `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`).
2. `RecordChain`, in place of Step 11's barrier: `Record` two barriers as one dependency: level 0, from `written` to
   `kBlitRead`; levels 1 to 8 (from level 1, `levels_` less 1 of them), from `kNothing` to `kBlitWrite`.
3. For each level from 1 to `levels_` less 1: `from` and `to` are `MipExtent()` of 256 by 256 by 1 at the level before
   and at this one. One `VkImageBlit`: source the colour aspect, the level before, layer 0, one layer, from 0, 0, 0 to
   `from`'s width, height and 1; destination this level, from 0, 0, 0 to `to`'s width, height and 1.
   `vkCmdBlitImage()` from the chain in `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL` to the chain in
   `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`, that region, `VK_FILTER_LINEAR`.
4. Still in the loop: if this is not the last level, `Record` one barrier on this level alone, from `kBlitWrite` to
   `kBlitRead`.
5. After the loop: `Record` two barriers as one dependency: levels 0 to 7 (`levels_` less 1 of them from level 0) from
   `kBlitReadDone` to `sampled`; the last level from `kBlitWrite` to `sampled`.

@rules
each level blitted from the level before, the whole of one into the whole of the other, `VK_FILTER_LINEAR` | Lesson 29, Step 1: each new texel the mean of four, and so each level the mean of the one before. Measured: every level blitted from level 0, four checks fail, the ring and its edge among them (run a20); with a nearest filter, each new texel one of the four, the same four fail (run a21).
the blits' sides at `BLIT`, not `COPY` | Step 5. Measured: with the blits' sides at `COPY`, stage 4 stops on hazards at the blits and at the barriers after them, 19 reported, "vkCmdBlitImage reads VkImage ... [chain], which was previously written during an image layout transition" among them (run a03): nothing ordered the blits after the barriers.
after the dispatch: level 0 from `COMPUTE_SHADER`, `SHADER_STORAGE_WRITE` to `BLIT`, `TRANSFER_READ`, `TRANSFER_SRC_OPTIMAL` | the dispatch's writes must be done, and made available, before the change of layout and the first blit's read. Measured: with no stage and no access before it (run a01), or the dispatch's stage and no access (run a02), stage 4 stops: "WRITE_AFTER_WRITE hazard detected. vkCmdPipelineBarrier2 performs image layout transition on the VkImage ... [chain], which was previously written by vkCmdDispatch". A change of layout is itself a write.
levels 1 to 8 from nothing to `BLIT`, `TRANSFER_WRITE`, `TRANSFER_DST_OPTIMAL`, before the first blit | each is a blit's destination, in the layout the blit names: "dstImageLayout must specify the layout of the image subresources of dstImage specified in pRegions at the time this command is executed on a VkDevice" (`VUID-vkCmdBlitImage-dstImageLayout-00226`). From nothing, because each is written whole before it is read.
between two blits: the level just written, alone, from `BLIT`, `TRANSFER_WRITE` to `BLIT`, `TRANSFER_READ`, `TRANSFER_SRC_OPTIMAL` | the blit into level k must be done, and its write made available, before the next blit reads level k. Measured: on every level (run a04), stage 4 stops on the layouts, "cannot transition the layout of ... level=0 ... from VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL when the previous known layout is VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL"; made ready for a write, not a read (run a05), on a `READ_AFTER_WRITE` hazard at the next blit; with no barrier (run a06), on both.
into the fragment shader: levels 0 to 7 from `BLIT`, no access, `TRANSFER_SRC_OPTIMAL`; level 8 from `BLIT`, `TRANSFER_WRITE`, `TRANSFER_DST_OPTIMAL`; all to `FRAGMENT_SHADER`, `SHADER_SAMPLED_READ`, `SHADER_READ_ONLY_OPTIMAL` | the fragment shader samples every level at `FRAGMENT_SHADER`. Measured: made ready for `VERTEX_SHADER` (run a07) or `COMPUTE_SHADER` (run a08), stage 4 stops on a report at the draw: "READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_FRAGMENT_BIT reads VkImageView ..., which was previously written during an image layout transition"; level 8 with no access, as if only read (run a09), on a `WRITE_AFTER_WRITE` hazard at the change of layout.
no barrier wider than it must be | measured: every barrier of the chain `ALL_COMMANDS` on both sides, `MEMORY_WRITE` before, `MEMORY_READ` and `MEMORY_WRITE` after, passes all five stages (run a10). It is correct, and makes all the work after wait for all the work before, which a GPU that runs work side by side pays for. Lesson 66's `BarrierIsOverbroad` finds it; here, checked only by reading it.

@checks

@hint
`MipExtent` is in `Resources/ImageView.hpp` and takes a `VkExtent3D`. `VkImageBlit`'s `srcOffsets` and `dstOffsets` are
two corners each: the first stays 0, 0, 0; the second is the level's width, height and 1, as `int32_t`. The source and
the destination of every blit are the same image, two different levels.

@pseudo
kBlitRead     = {BLIT, TRANSFER_READ,  TRANSFER_SRC_OPTIMAL}
kBlitWrite    = {BLIT, TRANSFER_WRITE, TRANSFER_DST_OPTIMAL}
kBlitReadDone = {BLIT, NONE,           TRANSFER_SRC_OPTIMAL}

RecordChain, after the dispatch (in place of Step 11's barrier):
    Record(cb, { Levels(chain, 0, 1, written, kBlitRead),
                 Levels(chain, 1, levels_ - 1, kNothing, kBlitWrite) })
    for level = 1 .. levels_ - 1:
        from = MipExtent({256, 256, 1}, level - 1)
        to   = MipExtent({256, 256, 1}, level)
        blit: src {COLOR, level - 1, 0, 1}, (0,0,0) to (from.w, from.h, 1)
              dst {COLOR, level, 0, 1},     (0,0,0) to (to.w, to.h, 1)
        vkCmdBlitImage(cb, chain, TRANSFER_SRC, chain, TRANSFER_DST,
                       1, blit, LINEAR)
        if level + 1 < levels_:
            Record(cb, { Levels(chain, level, 1, kBlitWrite, kBlitRead) })
    Record(cb, { Levels(chain, 0, levels_ - 1, kBlitReadDone, sampled),
                 Levels(chain, levels_ - 1, 1, kBlitWrite, sampled) })

@mine

@seen

## Step 13 · App B: the app, and a canvas {think}

@job
App B's three C++ files, in a first form that runs, as App A's did at Step 8: `main.cpp`, `Painter.hpp`,
`Painter.cpp`, the class `Apps::Painter`. `Setup` makes the device; each frame is one rendering of the target, cleared
to the canvas, `F2E8D5`, by its load, and the target in its final layout. The strokes are drawn inside that rendering
at Step 16.

@idea
1. **The same shape as App A.** One line of `main`, a class derived from `App`, `Setup` as `RunSteps` with the device
   first, `GraphicsOperations()` and `ComputeOperations()`: this app copies, dispatches and draws on one queue.
2. **Dynamic rendering.** A draw writes into the attachments of a rendering begun with `vkCmdBeginRendering`, which
   takes each attachment and how it is loaded and stored (a `VkRenderingAttachmentInfo`, as
   [Lesson 45](lesson:45#step-15), Step 15 builds them) in a `VkRenderingInfo` that adds the area and the layer count:
   App A's at Step 8. The pipeline, for its part, names the formats it draws into
   ([Lesson 21](lesson:21#step-13), Step 13). The canvas is the load: `VK_ATTACHMENT_LOAD_OP_CLEAR`, every pixel the
   clear colour, before any stroke. Here, unlike App A, the strokes cover only part of the target, so the clear is
   needed.

@plan
1. `main.cpp` runs `Apps::Painter`, as App A's runs `Apps::Glow`.
2. `Painter.hpp`: the class `Painter`, final, in the namespace `Apps`, derived from `FRG::Framework::App`: a
   constructor, `Setup`, `ExecuteIteration`.
3. `Painter.cpp`: in an unnamed namespace the canvas, `0xF2E8D5`. The constructor passes `"Painter"` and a brief;
   `Setup` is `RunSteps` with the one step `"device"`, as App A's.
4. `ExecuteIteration`: as App A's at Step 8, with the canvas as the clear colour.

@rules
the class `Apps::Painter` in `Source/Painter.hpp` and `Source/Painter.cpp`; `main.cpp` only runs it | as App A's (Step 8).
the rendering's load: `CLEAR`, to `F2E8D5`; its store `STORE` | the strokes cover only part of the target. Measured: loaded instead of cleared, the canvas is black on this GPU and "The canvas is cleared" fails (run b20).
the target from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL` before the rendering, to `FinalLayout()` after; one `Submit` | as App A's (Step 8).

@checks App B's spec names no shader, so stage 3 checks nothing and the app runs: the canvas passes. The strokes' six checks wait for Step 16.

@hint
App A's Step 8 is this step, with another class name and another colour.

@pseudo
main(argc, argv): return Run<Apps::Painter>(argc, argv)
Setup: RunSteps("Setup", { "device": features.GraphicsOperations()
    .ComputeOperations(); CreateDevice(move(features)) })
ExecuteIteration(frame): begin; target UNDEFINED -> COLOR_ATTACHMENT
    rendering: target's View(), load CLEAR to FromHex(0xF2E8D5), store STORE
    vkCmdBeginRendering; vkCmdEndRendering
    target -> FinalLayout(); end; return frame.Submit(cb)

@mine

@seen The canvas alone, and "The canvas is cleared" passing.

## Step 14 · The buffers, and the copy {think}

@job
The strokes, and the one buffer all three kinds of work share. Two structs as the shaders will lay them out: `Stroke`
(48 bytes) and `Vertex` (32 bytes). `"buffers"`, a step of `Setup`: the five strokes in a host-visible buffer, the copy's
source; and the paint buffer, device-local, 1024 bytes plus room for every vertex, usable as a copy's destination, a
storage buffer and a vertex buffer. Each frame, first: the copy of the 240 bytes of strokes to the paint buffer's
start. The options `--sections` (48) and `--reverse`; a `--sections` outside 2 to 256 is refused, `InvalidArgument`.

@idea
1. **One struct, laid out twice.** The compute shader will read a std430 array of `Stroke` and write one of `Vertex`.
   std430 aligns a struct to its largest member, a `vec4` here, 16 bytes, and rounds its size up to that: `Stroke` is
   two `vec2`, a `vec4`, two floats, 40 bytes, rounded to 48, so the C++ struct ends with two unused floats; `Vertex`
   is two `vec2` and a `vec4`, 32. A `static_assert` on each size turns a mismatch into a build error.
2. **Why copy at all.** The strokes could be written straight into a host-visible buffer the shader reads. They are
   copied into the device-local paint buffer so that one buffer holds every stage of the work: written by a copy,
   then by a dispatch, then read by a draw, each needing the barrier this lesson is about. `HostBuffer`
   ([Lesson 15](lesson:15#step-19), Step 19) makes the source with the data in it.
3. **Two parts, one buffer.** Bytes 0 to 239 hold the strokes, and the vertices start at 1024, a multiple of 256: the
   vertices' descriptor will start there, and a storage buffer's offset must be a multiple of
   `minStorageBufferOffsetAlignment`, which Vulkan allows to be at most 256 (the specification's table of required
   limits; 16 on the course's GPU, vulkaninfo). Room for 256 sections of every stroke: 5 x 256 x 2 vertices.
4. **One buffer, three usages.** Transfer destination for the copy, storage buffer for the dispatch, vertex buffer for
   the draw. The draw is Step 16's, but the buffer is made once, with everything it will be.
5. **The copy first.** `vkCmdCopyBuffer` runs at the `COPY` stage and writes with `TRANSFER_WRITE`. Nothing reads its
   bytes yet, so no barrier follows it until Step 15.

@figure buffer

@plan
1. `Painter.hpp`: the public structs `Stroke` (`from`, `to`, `glm::vec2`; `colour`, `glm::vec4`; `bend`, `width`,
   floats; an array of two unused floats) and `Vertex` (`position`, `brush`, `glm::vec2`; `colour`, `glm::vec4`);
   members `sections_` (48), `reverse_` (false), `strokes_` and `paint_` (`std::optional`s of `Resources::Buffer`);
   the function `MakeBuffers`.
2. `Painter.cpp`, in the unnamed namespace: a `static_assert` of each struct's size; `kStrokes` (5), `kMaxSections`
   (256), `kStrokeBytes` (5 strokes), `kVertexOffset` (1024), `kVertexBytes` (5 x 256 x 2 vertices); the five paints
   and shapes as the README's table.
3. The constructor: `AddOption` of `"sections"` and of `"reverse"`. `Setup`: a step `"buffers"`, `MakeBuffers()`.
4. `MakeBuffers`: refuse a `sections_` below 2 or above 256 with `Failed` and `ErrorCode::InvalidArgument`. Fill an
   array of five `Stroke`s from the table, each paint through `Colour::FromHex()`, alpha 1.
5. `HostBuffer` of that array, `VK_BUFFER_USAGE_TRANSFER_SRC_BIT`, `"strokes"`, into `strokes_`, returning a failure.
6. A `BufferBuilder`: size 1024 plus the vertices' bytes; usages transfer destination, storage buffer, vertex buffer;
   `GpuMemory::MemoryUsage::DeviceLocal`; `"paint"`; `Build()` into `paint_`.
7. `ExecuteIteration`, after beginning: one `VkBufferCopy` of 240 bytes from 0 to 0; `vkCmdCopyBuffer()` from
   `strokes_` to `paint_`.

@rules
`Stroke`: 48 bytes, `from`, `to`, `colour`, `bend`, `width`, two floats unused; `Vertex`: 32 bytes, `position`, `brush`, `colour` | the shaders' std430 structs (Step 15): a float [[moved]], or a missing pad, puts every later number in the wrong place. The `static_assert`s catch a size; the order is checked only by reading it.
the strokes' table as the README gives it | every check of the picture is worked out from these strokes.
the paint buffer: transfer destination, storage buffer, vertex buffer; device-local; the vertices from byte 1024 | one usage for each kind of work ("the buffer member of each element of pBufferInfo must have been created with the VK_BUFFER_USAGE_STORAGE_BUFFER_BIT usage flag set", `VUID-VkWriteDescriptorSet-descriptorType-00331`, 1.4.357; the copy's destination and the vertex binding have rules of the same kind). 1024: a multiple of the largest `minStorageBufferOffsetAlignment` Vulkan allows, 256 (Step 15's descriptor starts there).
`--sections` from 2 to 256, refused otherwise with `InvalidArgument` | one section has no length; more than 256 would not fit the vertices' room.
the copy: 240 bytes, to the paint buffer's start, every frame | the dispatch reads the strokes there (Step 15). The source is written once, by the CPU, in `Setup`: a submission makes the host's earlier writes visible to the work in it, so the copy needs no barrier before it.

@checks Nothing new: the copy writes bytes nothing reads yet.

@hint
`HostBuffer` and `BufferBuilder` are in `Resources/Buffer.hpp`; `HostBuffer` takes a `std::span` of any plain struct.
`glm/glm.hpp` gives `glm::vec2` and `glm::vec4`. The trap: std430 rounds `Stroke` up to 48 bytes; the C++ struct must
too.

@pseudo
struct Stroke { vec2 from, to; vec4 colour; float bend, width, unused[2]; }
struct Vertex { vec2 position, brush; vec4 colour; }
static_assert(sizeof(Stroke) == 48); static_assert(sizeof(Vertex) == 32)

MakeBuffers:
    if sections_ < 2 or > 256: return Failed(InvalidArgument, ...)
    strokes[i] = from, to, FromHex(paint i) with alpha 1, bend, width
    HostBuffer(Device(), Allocator(), span(strokes), TRANSFER_SRC,
               "strokes") into strokes_                (failure: return it)
    return BufferBuilder: size 1024 + 5 * 256 * 2 * 32,
           TRANSFER_DST | STORAGE_BUFFER | VERTEX_BUFFER, DeviceLocal,
           "paint", Build into paint_

ExecuteIteration, first: vkCmdCopyBuffer(cb, strokes_, paint_,
                                         1 region: {0, 0, 240 bytes})

@mine

@seen The same canvas. Stage 4 passes: a copy with no reader after it needs no barrier yet.

## Step 15 · The ribbons: a dispatch on the same buffer {think}

@job
`Source/Shaders/ribbons.comp`, new: invocation (i, s) makes cross-section i of stroke s, its two vertices, on the
stroke's left and right. In the app: a set of two storage buffers, both [[views]] of the paint buffer (the strokes from
byte 0, the vertices from byte 1024); the compute pipeline, with a push range for the section count; and each frame,
after the copy, the first barrier, then the dispatch. Nothing draws the vertices yet.

@idea
1. **A barrier between the copy and the dispatch.** The dispatch reads what the copy wrote. Source half: `COPY`,
   `TRANSFER_WRITE`, the copy's stage and its write. Destination half: `COMPUTE_SHADER`, `SHADER_STORAGE_READ`. On a
   buffer there is no layout, only bytes: `VkBufferMemoryBarrier2`, on bytes 0 to 239, the bytes written and read.
2. **A barrier of your own for buffers.** As App A's `Levels`, from two sides: here a side is a stage and an access, a
   small struct of the app's own, `Use`; one function records one buffer barrier, on the bytes it is given.
3. **The ribbon.** The stroke's middle line is the chord pushed sideways by `bend` times `sin(pi u)`: 0 at both ends,
   all of `bend` in the middle. Its direction at u is the derivative of that. Across is the direction turned a
   quarter; the half width shrinks towards the ends, `0.3 + 0.7 sqrt(sin(pi u))` of `width`.
4. **Left first, right second.** Vertex 2i is on the left as one walks from `from` to `to` on the screen, 2i + 1 on
   the right. Drawn as a strip (Step 16), each triangle then goes round counter-clockwise on the screen, the front
   face of the pipeline builder's default, which culls back faces (Lesson 21, Step 12). The other way round, every
   triangle is a back face, and nothing is drawn (Step 6 measures it).
5. **Clip space from the shader.** Positions are 0 to 1 across the canvas; times 2 less 1 is clip space, so the vertex
   shader passes them on as they are.

@figure strip

@plan
1. `ribbons.comp`: GLSL 450; local size 64; the structs `Stroke` and `Vertex` as Step 14's; binding 0 a `readonly`
   std430 buffer of `Stroke`s, binding 1 a `writeonly` std430 buffer of `Vertex`es; a push block of one `uint`,
   `sections`.
2. `main`: i and s are the global invocation [[id]]'s x and y; if i is not below `sections`, return. u is i over
   sections less 1, in floats. chord, side, the middle line, its direction, across and the half width as the README
   gives them.
3. The first vertex is (s times sections plus i) times 2; there, the left vertex: the middle less across times the
   half width, times 2 less 1, brush (u, 1), the stroke's colour; after it the right: plus, brush (u, -1).
4. `Painter.hpp`: members `setLayout_`, `sets_`, `set_`, `ribbons_`; functions `MakeSet` and `MakePipelines`.
5. `Painter.cpp`: `kGroup`, 64; the struct `Use` (a stage, an access); `kCopyWrite` (`VK_PIPELINE_STAGE_2_COPY_BIT`,
   `VK_ACCESS_2_TRANSFER_WRITE_BIT`), `kComputeRead` (`VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT`,
   `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`). `RecordRange`: one `VkBufferMemoryBarrier2`, the two sides' stages and
   accesses, both families `VK_QUEUE_FAMILY_IGNORED`, the buffer, offset and size, in a `VkDependencyInfo`, recorded
   with `vkCmdPipelineBarrier2()`.
6. `MakeSet`: two storage buffers for the compute stage; an allocator of one set of two; the set; `WriteBuffer` of the
   paint buffer at 0, offset 0, the strokes' bytes, and at 1, offset 1024, the vertices' bytes. `MakePipelines`: the
   compute pipeline from `"Shaders/ribbons.comp"`, the set layout, a push range for the compute stage of 4 bytes.
7. `ExecuteIteration`, after the copy: `RecordRange` on bytes 0 to 239 from `kCopyWrite` to `kComputeRead`; bind the
   pipeline and the set; push `sections_`; `vkCmdDispatch()` of `sections_` over 64 rounded up, by 5, by 1.

@rules
the barrier after the copy: bytes 0 to 239, from `COPY`, `TRANSFER_WRITE` to `COMPUTE_SHADER`, `SHADER_STORAGE_READ` | the dispatch reads what the copy wrote. Measured: no barrier (run b01), the copy waited for at `CLEAR` (run b02), or its write not made available (run b03): stage 4 stops on "READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads VkBuffer ... [paint], which was previously written by vkCmdCopyBuffer".
the shader's buffers: binding 0 `readonly` strokes, binding 1 `writeonly` vertices, std430 | Step 14's structs. The qualifiers say what the pass does, for the reader and the compiler (a store to a `readonly` buffer does not compile); the layer's checks go by the loads and stores themselves (Step 4).
the bindings: the strokes at offset 0, 240 bytes; the vertices at offset 1024, 5 x 256 x 2 x 32 bytes | the two parts of the one buffer (Step 14).
vertex 2i on the stroke's left, 2i + 1 on its right; positions times 2 less 1 | the strip winds as its first triangle does (Lesson 22, Step 3), and the builder's default culls back faces. Measured: right first, every triangle faces away, nothing is drawn, six checks fail (run b31).
the dispatch: `sections_` over 64 rounded up, by 5 groups; an invocation past `sections` returns | one invocation a section of each stroke; 48 sections are one group of 64, 16 of them idle.
the push block: `sections`, 4 bytes, compute stage | the shader divides by it and indexes by it.

@checks Nothing new: the vertices are written, and Step 16 draws them.

@hint
The shader's `Vertex(...)` constructor takes the three fields in order. In GLSL, a quarter turn of `v` is
`vec2(-v.y, v.x)`; `normalize`, `mix`, `sin`, `cos` and `sqrt` are built in. `VkBufferMemoryBarrier2` has `offset`
and `size`, in bytes.

@pseudo
ribbons.comp:
    i = global id .x; s = global id .y; if i >= sections: return
    st = strokes[s]; u = float(i) / float(sections - 1)
    chord = st.to - st.from; side = normalize((-chord.y, chord.x))
    middle = mix(st.from, st.to, u) + side * st.bend * sin(pi u)
    along = chord + side * st.bend * pi * cos(pi u)
    across = normalize((-along.y, along.x))
    half = st.width * (0.3 + 0.7 * sqrt(sin(pi u)))
    first = (s * sections + i) * 2
    vertices[first]     = ((middle - across * half) * 2 - 1, (u, 1), colour)
    vertices[first + 1] = ((middle + across * half) * 2 - 1, (u, -1),
                           colour)

ExecuteIteration, after the copy:
    RecordRange(cb, paint, 0, 240, kCopyWrite, kComputeRead)
    ribbons_.Bind(cb); bind set_ at COMPUTE; push sections_
    vkCmdDispatch(cb, (sections_ + 63) / 64, 5, 1)

@mine

@seen The same canvas, and stage 4 passes: the barrier after the copy is right. Without it, this is where stage 4 would stop (Step 6, run b01).

## Step 16 · The strokes: the buffer as vertex input {think}

@job
The draw. `Source/Shaders/brush.vert` and `brush.frag`, new: the vertex shader passes the compute shader's vertex on,
and the fragment shader paints it, streaked by bristles and darker at the edges. In the app: the draw pipeline, which
reads its vertices from the paint buffer as a triangle strip; the second barrier, between the dispatch and the draw;
and in the rendering, five draws, one a stroke, in order. The result is the painting.

@idea
1. **The barrier between the dispatch and the draw.** The draw reads what the dispatch wrote, not in a shader but at
   the vertex input (Step 5): source `COMPUTE_SHADER`, `SHADER_STORAGE_WRITE`; destination `VERTEX_ATTRIBUTE_INPUT`,
   `VERTEX_ATTRIBUTE_READ`; on the vertices' bytes, from 1024.
2. **Vertex input, from Lesson 21.** The pipeline says how a vertex is read from a buffer: one binding of stride 32
   (one `Vertex`), and three attributes, each a location, the binding, a format and its offset in the vertex
   ([Lesson 21](lesson:21#step-16), Step 16). `BindAsVertexBuffer` (Lesson 21, Step 26) binds the paint buffer at byte
   1024, where vertex 0 is.
3. **A strip, from Lesson 22.** `TRIANGLE_STRIP`: each vertex and the two before it make a triangle, and Vulkan swaps
   the last two of every odd one so that all wind the same way ([Lesson 22](lesson:22#step-3), Step 3). 2 x sections
   vertices give 2 x sections - 2 triangles with no gap. As a list, the same vertices would be cut into separate
   triangles, a third as many, every other one turned the wrong way (Step 6 measures it).
4. **One draw a stroke, in order.** Stroke s's vertices start at 2 x sections x s. Within one rendering, draws are
   drawn in the order recorded, so each stroke is painted over the ones before: the painter's order. `--reverse`
   records them the other way.

@plan
1. `brush.vert`: GLSL 450; in at locations 0, 1, 2: `position` and `brush` (`vec2`), `colour` (`vec4`); out at 0 and
   1 the brush and the colour; the position, with 0 and 1, is `gl_Position`.
2. `brush.frag`: the brush and colour in; with u and v the brush's x and y, `bristles` is 0.5 plus 0.5 times `sin()` of (23 v plus 2 `sin()` of 9 u); `edge` is
   1 less 0.3 times |v| to the 6th; out: the colour times (0.86 plus 0.14 bristles) times edge, alpha 1.
3. `Painter.hpp`: a member `brush_`. `Painter.cpp`: `kComputeWrite` (`VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT`,
   `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`) and `kVertexRead` (`VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT`,
   `VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT`).
4. `MakePipelines`, after the compute pipeline: `GraphicsPipelineBuilder` with both shaders, `AddVertexBinding()` 0 of
   the size of a `Vertex`, `AddVertexAttribute()` 0, 1 and 2 (`VK_FORMAT_R32G32_SFLOAT` at the `offsetof` of
   `position`, the same at `brush`'s, `VK_FORMAT_R32G32B32A32_SFLOAT` at `colour`'s), `SetTopology()`
   `VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP`, `AddColorAttachment()` of `TargetFormat()`; `Build()` into `brush_`.
5. `ExecuteIteration`, after the dispatch: `RecordRange` on the vertices' bytes from `kComputeWrite` to `kVertexRead`.
6. In the rendering: bind `brush_`, `SetViewportAndScissor()`, `BindAsVertexBuffer()` of the paint buffer, binding 0,
   at 1024; for k from 0 to 4, the stroke k (or 4 less k when `reverse_` is set), `vkCmdDraw()` of 2 x sections vertices,
   one instance, from vertex 2 x sections x stroke.

@rules
the barrier after the dispatch: the vertices' bytes, from `COMPUTE_SHADER`, `SHADER_STORAGE_WRITE` to `VERTEX_ATTRIBUTE_INPUT`, `VERTEX_ATTRIBUTE_READ` | the draw reads what the dispatch wrote, at the vertex input. Measured: no barrier (run b04), the vertex shader's storage read in place of the vertex input (run b05), the vertex input with no access (run b06), or the strokes' bytes in place of the vertices' (run b07): each stops at stage 4 on "READ_AFTER_WRITE hazard detected. vkCmdDraw reads vertex VkBuffer ... [paint], which was previously written by vkCmdDispatch". On the whole buffer it passes (run b08): correct, and wider than it must be.
the barrier after the dispatch, not before it | a barrier orders the work recorded before it with the work after it. Measured: recorded before the dispatch, it orders nothing the draw needs, and stage 4 stops on the same hazard (run b09).
the vertex input: binding 0, stride 32; attribute 0 `R32G32_SFLOAT` at 0, 1 `R32G32_SFLOAT` at 8, 2 `R32G32B32A32_SFLOAT` at 16 | the compute shader writes `Vertex` as std430 lays it out, and the vertex input must read it the same way. Measured: the colour at the brush's offset, the strokes are drawn in other colours and six checks fail (run b21); a stride of 16, the strokes break apart and the same six fail (run b22).
the topology `TRIANGLE_STRIP`; each stroke drawn from its own first vertex, 2 x sections of them | Lesson 22, Steps 2 and 3. Measured: as a list, 32 triangles a stroke where the strip has 94, half of them facing away: the strokes are in pieces, and five checks fail (run b30); each strip begun one vertex late, its first triangle and so all of them face away, the same six fail (run b32).
the draw pipeline with `TargetFormat()` | the pipeline must be made for the format it draws into. Measured: made for `R8G8B8A8_SRGB`, stage 4 stops on a report at each draw: "VkRenderingInfo::pColorAttachments[0].imageView format (VK_FORMAT_R8G8B8A8_UNORM) must match the corresponding format in VkPipelineRenderingCreateInfo::pColorAttachmentFormats[0]" (run b23).
five draws in the order 0 to 4 | draws in one rendering are drawn in the order recorded, so a stroke drawn later is on top. Measured: reversed, the two checks of the crossings fail (run b40).

@checks

@hint
`offsetof` gives a member's offset. `BindAsVertexBuffer` is `Buffer`'s own (`Resources/Buffer.hpp`). In GLSL, `pow(abs(v),
6.0)` is |v| to the 6th. The trap: `vkCmdDraw`'s third number is the first vertex, counted from where the buffer was
bound, not from the buffer's start.

@pseudo
brush.vert: in position, brush, colour; out brush, colour
            gl_Position = (position, 0, 1)
brush.frag: bristles = 0.5 + 0.5 * sin(23 * v + 2 * sin(9 * u))
            edge = 1 - 0.3 * pow(abs(v), 6)
            colour = (colour.rgb * (0.86 + 0.14 * bristles) * edge, 1)

MakePipelines, then: GraphicsPipelineBuilder: both shaders,
    AddVertexBinding(0, sizeof(Vertex)),
    AddVertexAttribute(0, 0, R32G32_SFLOAT, offsetof(Vertex, position)),
    ... (1, brush), (2, R32G32B32A32_SFLOAT, colour),
    SetTopology(TRIANGLE_STRIP), AddColorAttachment(TargetFormat())

ExecuteIteration, after the dispatch:
    RecordRange(cb, paint, 1024, vertex bytes, kComputeWrite, kVertexRead)
in the rendering:
    brush_.Bind(cb); SetViewportAndScissor(cb)
    paint_.BindAsVertexBuffer(cb, 0, 1024)
    for k = 0 .. 4: s = reverse_ ? 4 - k : k
        vkCmdDraw(cb, 2 * sections_, 1, s * 2 * sections_, 0)

@mine

@seen

# Run it

## Step 17 · Run it {quick}

```
REM Linux: ./RunApps.sh 68
RunApps.bat 68
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe: llvmpipe, a software GPU; Vulkan 1.4.318),
validation layer 1.4.357 and the
course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or on
a hardware GPU, and no window was opened: this machine has no display. The framework's `--headless_surface` runs the
same window path on a surface with no screen: a swapchain, its `B8G8R8A8_UNORM` images as the targets, each frame
presented. Both finished apps on it, three frames each, each capture checked against its `expected.spec`
(`renders/window.sh`):

@terminal renders/window.out 1-11

On the course's GPU, a missing or wrong barrier
is not what the picture shows: in Step 3, every read after a missing or wrong barrier saw the right values. On a GPU
that runs work side by side and keeps it in caches, some of these mistakes could show in the picture, sometimes; no
such GPU was available to try.

Then play: App A's `--widest 7` fills the ring with its own glow, and `--strength 0` turns the glow off; App B's
`--sections 4` makes each stroke a few flat pieces, and `--reverse` paints the first stroke last.

@box At work
Synchronization validation is a test instrument: off unless a program asks for it (`RunApps` does), and it finds what
the picture does not. Step 4 found its limits: one layer that missed a missing barrier when one shader did both
passes, and a newer one that sees no shader's accesses at all unless a setting asks it to. A renderer that keeps one pipeline per pass, each pass's shader doing to each resource only what that pass does, and whose barriers name
exactly the stage, the access, the levels and the bytes of the work on each side, is the one the checks found every
mistake in here, and the one whose barriers a graph can derive (Lesson 66).
@end

# Where this shows up next

- [Lesson 69](lesson:69) is events and split barriers: a barrier's two halves recorded apart, with other work between
  them.
