lesson: 68
title: Barriers, stages, access masks
emoji: 🚧
kind: Shader
shape: 4
time: about three hours: ten minutes of warm-up, thirty of reading with measurements, then thirteen steps over two apps, each run.

# Warm-up

One fixit from Lesson 67, about ten minutes. A colleague's deferred render pass is refused before Vulkan ever sees it:
before you open a hint, say at which stage a subpass reads an input attachment.

@fixit 67a

# Before you start

@outcome
A barrier's four masks: what each promises, and the stages they name, measured first on two dispatches with the
validation layer's synchronization checks on. Then two apps of yours, with a barrier between every two kinds of work,
which `RunApps` checks at its fourth stage. App A, a neon sign that glows: a compute pass, blits into a mip chain, a
fragment pass. App B, five brush strokes made in one buffer: a copy, a compute pass, a draw that reads the vertices.

**Time:** about three hours. Ten minutes of warm-up, thirty of reading with measurements, then thirteen steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two promises in one command {background}

A barrier ([Lesson 26](lesson:26#step-2), Step 2) is a command recorded between two pieces of work. Its four masks
make two promises. One case, followed through: dispatch 0 writes 7 into texel 1 of image A; dispatch 1 then reads
texel 1 of A (Step 3 runs it).

@figure promises

**Order.** A *stage* is one part of the GPU's work on a command: a dispatch runs its shader at `COMPUTE_SHADER`. The
two *stage masks* name a stage on each side. The work before the barrier, at its source stage, finishes before the
work after it, at its destination stage, starts. Here both are `COMPUTE_SHADER`: dispatch 1 starts once dispatch 0
has finished.

**Memory.** An *access* is what the work does to memory at its stage: dispatch 0's is `SHADER_STORAGE_WRITE`, dispatch
1's `SHADER_STORAGE_READ`. The two *access masks* name them. A GPU keeps what it writes in a cache near the unit that
wrote it, and a reader may still hold an older copy in its own cache. So the memory promise has two parts:

- *Available*: the source accesses' writes are out of the writer's cache, in memory every unit can reach. The 7 in
  texel 1 leaves dispatch 0's cache.
- *Visible*: the destination accesses see the available writes, with no older copy left in the reader's cache.
  Dispatch 1's read of texel 1 finds the 7.

With the stage masks alone, the work is in order, and the read may still find the older value.

## Step 2 · The stages this lesson names {background}

A draw goes through its stages in order; a dispatch, a copy, a blit and a clear each run at one stage of their own.
The ones this lesson names:

@figure stages

| Stage | What runs there | Here |
|---|---|---|
| `VERTEX_ATTRIBUTE_INPUT` | a draw reading its vertex buffers, before any shader | App B's draw |
| `VERTEX_SHADER` | a draw's vertex shader | a wrong stage (Step 3, case 7) |
| `FRAGMENT_SHADER` | a draw's fragment shader | App A's draw |
| `COMPUTE_SHADER` | a dispatch's shader | Step 3; both apps' compute passes |
| `COPY` | `vkCmdCopyBuffer`, `vkCmdCopyImage` | App B's copy |
| `BLIT` | `vkCmdBlitImage` (Step 5) | App A's mip chain |
| `CLEAR` | clear commands such as `vkCmdClearColorImage`, but not `vkCmdClearAttachments` | a wrong stage (App B, run b02) |

`NONE` names no stage: nothing to wait for. `ALL_COMMANDS` names every stage. An access is done only at the stages
that can do it: a dispatch writes at `COMPUTE_SHADER`, so a barrier that names `FRAGMENT_SHADER` for its write covers no
dispatch (Step 3, case 6). Lesson 66's `StageAccessFor` gives each usage its stage, access and layout
([Lesson 66](lesson:66#step-7), Step 7).

## Step 3 · Measured: one barrier, each part wrong {background}

Step 1's two dispatches run 64 invocations each. The first writes image A, at x a grey of `4x + 3`. The second writes
image B, at x what A holds at x + 1 (at x = 63, A's texel 0). Between them, one barrier on A: right, missing, or with
one part wrong. `renders/measure68.cpp` does it in plain Vulkan, each case in a process of its own; `renders/make.py`
builds it with cl and runs it (it printed `renders/make.out`; the layer's whole messages are `renders/words.out`).
This machine: Windows 11, lavapipe (llvmpipe, a software GPU), validation layer 1.4.357. The program's messenger
returns `VK_FALSE`, so every call the layer reports on is still made.

With its synchronization checks alone, the layer reported nothing in any case (`renders/make.out`, lines 2 to 38). It
counts what a shader reads and writes through its descriptors only with a setting,
`syncval_shader_accesses_heuristic`, off by default, which your framework turns on
([Lesson 37](lesson:37#step-14), Step 14). With it:

@terminal renders/make.out 39-66

B was right in every case, even with no barrier: on this GPU the second dispatch saw the first one's writes.
The layer reported each wrong barrier as a read after a write with nothing ordering the two:

- the stages alone (case 3);
- one access without the other (cases 4 and 5);
- a stage the dispatch does not run at (cases 6 and 7).

Two wider barriers passed: `ALL_COMMANDS` with `MEMORY_WRITE` and `MEMORY_READ` (case 8), and a memory barrier for
all memory with case 1's masks (case 9). A's layout does not change here, so the image barrier's layouts add nothing.

## Step 4 · Measured: what the checks can see {background}

The setting's own words, in the layer's manifest: "Take into account memory accesses performed by the shader based on
SPIR-V static analysis. Warning: can produce false-positives, can ignore certain types of accesses, does not support
VK_EXT_descriptor_buffer." Static analysis means reading the shader's instructions without running them: a store to a
resource counts as a write, a load as a read. Case 1's shaders declare A `writeonly` in the first pass and `readonly`
in the second. The same shaders declared neither way (cases 10 and 11), and one shader for both passes, choosing its
pass by a push constant (case 12):

@terminal renders/make.out 67-76

Cases 10 and 11 gave what cases 2 and 1 gave: the qualifiers changed nothing the layer saw. The last sentence of its
message for the missing barrier (`renders/words.out` has the message whole): "No sufficient synchronization is
present to ensure that a read (VK_ACCESS_2_SHADER_STORAGE_READ_BIT) at VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT does
not conflict with a prior write (VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT) at the same stage." Case 12 was reported twice
(`the layer's errors in all: 2`; the program prints each kind of message once), and as a write after a write. The one
shader holds a store to A, so the layer counts both dispatches as writing it.

So the layer reports a missing barrier as what it is when each shader does to each resource only what its pass does.
Both apps keep one pipeline for each kind of work for that reason. Their shaders also declare `writeonly` where they
only store and `readonly` where they only load: for the reader, and for the compiler, which then refuses the other use.
Version 16.4.0 of glslangValidator refuses a load from a `writeonly` image and a store to a `readonly` buffer, each
with exit code 2 (`renders/qualifiers.out` holds its messages).

## Step 5 · Three more stages, and how far a barrier reaches {background}

The two apps meet work that Steps 1 to 4 did not: a blit, a draw's vertex input, a mip chain, and one buffer used by
three kinds of work.

- **A blit is not a copy.** A blit (`vkCmdBlitImage`) copies a region of one image into a region of another, scaling
  and filtering on the way ([Lesson 29](lesson:29#step-1), Step 1 makes a mip chain with it). It runs at `BLIT`; a copy
  (`vkCmdCopyImage`, `vkCmdCopyBuffer`) runs at `COPY`, the stage of Lesson 66's copy rows
  ([Lesson 66](lesson:66#step-7), Step 7), which are therefore wrong for a blit. Layer 1.4.357 counts a blit at `BLIT`
  and not at `COPY` (Step 14, run a03). The accesses are a copy's: `TRANSFER_READ` and `TRANSFER_WRITE`.
- **Vertex input is a stage before any shader.** A draw reads its vertex buffers itself, before the vertex shader
  runs: `VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT` "specifies read access to a vertex buffer as part of a drawing command,
  bound by vkCmdBindVertexBuffers. Such access occurs in the VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT [[pipeline]]
  stage." (1.4.357). It is not a shader's storage read at `VERTEX_SHADER`.
- **An image barrier names its levels.** `VkImageMemoryBarrier2`'s `subresourceRange` says which mip levels (and
  [[layers]]) it covers: its layouts change on those levels, and its promises cover those levels only.
- **A buffer barrier names its bytes.** `VkBufferMemoryBarrier2` has an `offset` and a `size`. A barrier on bytes the
  work before did not write, or the work after does not read, promises nothing about the bytes that matter.
- **A read leaves nothing to make available.** A level a blit only read has no write to make available. So its next
  barrier's source half is the blit's stage and no access. Lesson 26's table has the same for a layout last used for
  reading (`TRANSFER_SRC_OPTIMAL`: `TRANSFER`, `NONE`; [Lesson 26](lesson:26#step-3), Steps 3 and 4). The stage still
  matters: the change of layout must wait for the read to finish.

@details Deeper: what the specification says about a blit's stage
In Vulkan-Docs 1.4.357's synchronization chapter, `VK_PIPELINE_STAGE_2_COPY_BIT` "specifies the execution of all copy
commands, including vkCmdCopyQueryPoolResults", and `VK_PIPELINE_STAGE_2_BLIT_BIT` "specifies the execution of
vkCmdBlitImage". Vulkan-Docs 1.4.367 settles which one a blit is: `COPY_BIT` now goes on "with the exception of
vkCmdBlitImage2 and vkCmdBlitImage". The accesses are the same for both: `TRANSFER_READ` "occurs in the
VK_PIPELINE_STAGE_2_COPY_BIT, VK_PIPELINE_STAGE_2_BLIT_BIT, or VK_PIPELINE_STAGE_2_RESOLVE_BIT [[pipeline]] stages"
(1.4.357), and `TRANSFER_WRITE` in those and in `CLEAR_BIT`.
@end

## Step 6 · Measured: what each mistake looks like {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the course's [[reference]] framework,
on this machine. The changes are `renders/variants/*.patch`; what each run printed, less the Why and Hint paragraphs,
is `renders/appvariants.out`. The framework's messenger logs each error the layer reports and lets the call go on. So
the app runs to its end and then fails on the count ("The validation layer reported 19 error(s)", run a03). `RunApps`
stops at stage 4. Run a03's first reports, as the layer writes them (`refimpl.cpp:5467` at each line's end is the
place in the [[reference]] framework that logs them):

@terminal renders/appvariants.out 63-70

Every barrier mistake measured here stops at stage 4, so no app picture with one was compared with the reference.
Step 3 measured, for two dispatches only, that a read after a missing barrier saw the right values on this GPU. No GPU
that runs work side by side was available to try, and the apps have not been run on one.

Three changes pass every stage, and are not mistakes:

- a10 and b10 make all the work after a barrier wait for all the work before it (`ALL_COMMANDS`);
- b08 covers the whole buffer where only the vertices' bytes needed it.

Each is correct, and costs time on a GPU that could have overlapped the work. Lesson 66's `BarrierIsOverbroad` finds
the kind of a10 and b10: stages and accesses wider than the work needs. b08 is wide in bytes, which that function does
not see (its `Barrier` holds no bytes). Here all three are checked only by reading.

The older lessons' mistakes are caught by a check of the picture, at stage 3 or 5, or (b23) by the layer at stage 4.
Two of them, as they drew: App A's sampler left to repeat (run a30, Step 9), and App B's strokes drawn as a triangle
list (run b30, Step 20).

@image 68a-sampler-repeats.png,68b-triangle-list.png Left, App A with the sampler repeating: magenta glow along the right edge. Right, App B's strokes as a triangle list: each stroke 32 separate triangles, the 16 that face the screen drawn, where its strip has 94.

Every check of both apps fails for at least one of these runs, and each build step's By-hand answers name its runs.

@details Deeper: the barrier between one frame and the next
No check sees it: neither app has one (each frame's first barrier waits for nothing), and the next frame's dispatch
writes what this frame's draw read. Over three frames both apps pass every stage (`renders/appvariants.out`, lines 9
to 17 and 25 to 32): the framework waits for each frame's fence before the next begins. With two frames at once
([Lesson 37](lesson:37#step-1), Step 1), one frame's work could overlap the next one's. Checked only by reading it.
@end

# Part 2 · Where the code goes

## Step 7 · Two apps, six files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/68a/Source/` (new) | `main.cpp`, `Glow.hpp`, `Glow.cpp`, `Shaders/sign.comp`, `Shaders/glow.vert`, `Shaders/glow.frag` | 8 to 14 |
| `Apps/68b/Source/` (new) | `main.cpp`, `Painter.hpp`, `Painter.cpp`, `Shaders/ribbons.comp`, `Shaders/brush.vert`, `Shaders/brush.frag` | 15 to 20 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its options, its checks), and
`expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21), as Lesson 56's two are. `Setup` makes what every frame
uses, `ExecuteIteration` records and submits one frame, and `main.cpp` runs the class. The framework takes the
ceremony and never the topic: every barrier's stages and accesses are the app's (`Framework/App.hpp`). The README
names the work on each side of each barrier, never its stages, accesses or layouts: you work those out from Steps 1
to 5 and Lesson 66's table ([Lesson 66](lesson:66#step-7), Step 7). App A also
uses [Lesson 29](lesson:29) (a mip chain) and [Lesson 28](lesson:28) (a sampler); App B, [Lesson 21](lesson:21) (the
pipeline builder) and [Lesson 22](lesson:22) (a triangle strip).

`RunApps.bat 68` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 68a` runs only App A. Stage 3 checks the shader the spec's
`shader` line names: App A's `glow.frag`; App B's spec names none, and `RunApps` says so and goes on. Stage 4 is this
lesson's: `RunApps` runs each app with the validation layer and its synchronization checks on, and stops on anything
the layer reports. Run `RunApps.bat 68a` before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, and a wall {quick sim=8}

App A's first form runs and clears the target to `120F2A`, the colour the finished app's wall will have, until Step 13
draws over it. The colour, as the code will give it:

```
Colour wall = Colour::FromHex(0x120F2A);        // wall: r 0.071, g 0.059, b 0.165: each byte over 255
VkClearColorValue clear = wall.AsClearColor();  // clear.float32: 0.071, 0.059, 0.165, 1
```

**The contract.** `Setup` makes, in one named step `"device"`, a device that draws and dispatches. Each frame records
one rendering whose load clears the target to `120F2A`, leaves the target in `FinalLayout()`, and submits once.

The app has the shape of Lesson 56's ([Lesson 56](lesson:56#step-8), Step 8): `main.cpp` hands the class to
`FRG::Framework::Run`, and `Setup` returns `RunSteps` of named steps. A `DeviceFeatureSet`
([Lesson 06](lesson:6#step-16), Step 16) asks for `GraphicsOperations()` and `ComputeOperations()`. A rendering is
begun with `vkCmdBeginRendering`, given a `VkRenderingInfo` and a `VkRenderingAttachmentInfo` for the target
([Lesson 45](lesson:45#step-15), Step 15 builds them); the load `VK_ATTACHMENT_LOAD_OP_CLEAR` writes the clear colour
everywhere. The framework starts every frame with the target in `UNDEFINED`: `TransitionImage`
([Lesson 26](lesson:26#step-14), Step 14) [[moves]] it to `COLOR_ATTACHMENT_OPTIMAL` before the rendering, and to
`FinalLayout()` after.

@byhand
Q: Which bytes does the target hold after this frame? It is `R8G8B8A8_UNORM`.
A: 18, 15, 42 everywhere: 0.071, 0.059 and 0.165, each times 255, rounded. The finished app's wall at pixel (490, 30) is the same colour, which "The wall far from the sign is dark" reads at Step 14 (`expected.spec`).

**Also required.** The class `Apps::Glow` in `Source/Glow.hpp` and `Source/Glow.cpp`; `main.cpp` only runs it (the
README's names). One `Submit` a frame: `Frame::Submit` refuses a second, and the framework reports a frame with none
(`Framework/App.hpp`). `ComputeOperations()`: no run here leaves it out. All three checked only by reading.

**Write** `main.cpp`, `Glow.hpp` and `Glow.cpp`.

@details Need a reminder? Result&lt;void&gt;, Ok and RunSteps
`Setup` and `ExecuteIteration` return `FRG::Core::Result<void>`: a success that carries nothing, or an `Error`
([Lesson 10](lesson:10#step-2), Step 2). `RunSteps("Setup", {{"device", lambda}, ...})` runs named steps in order and
stops at the first failure, logging it once ([Lesson 37](lesson:37#step-11), Step 11). A `DeviceFeatureSet` cannot be
copied: make it, call its setters, then hand it over with `std::move`.
@end

@nudge
`Setup` hands back what `RunSteps` returns. How many named steps does it need now, and what does the one step make?

@nudge
The rendering wants the target in `COLOR_ATTACHMENT_OPTIMAL`, and the frame begins with it in `UNDEFINED`. Which call
changes its layout, and where do the two changes go around `vkCmdBeginRendering` and `vkCmdEndRendering`?

@mine

@seen Stopped at stage 3: the spec names `Shaders/glow.frag`, which Step 13 writes.

## Step 9 · The chain, and the sampler {think sim=9}

`Setup` gains two steps, `"chain"` and `"sampler"`, and the app two options, `--strength` (1) and `--widest` (5). The
chain is the image both passes use: 256 by 256, `R16G16B16A16_SFLOAT`, every mip level. Level k is the sign averaged
over blocks of 2^k by 2^k texels: a blur that costs nothing to read ([Lesson 29](lesson:29#step-1), Step 1). Its sizes,
from Lesson 26's `MipLevelCount` and Lesson 48's `MipExtent`:

```
uint32_t levels = MipLevelCount({256u, 256u});        // 9: 256, 128, 64, 32, 16, 8, 4, 2, 1 texels across
VkExtent3D fifth = MipExtent({256u, 256u, 1u}, 5u);   // 8 x 8 x 1: level 5, each texel a block of 32 x 32
VkExtent3D last = MipExtent({256u, 256u, 1u}, 8u);    // 1 x 1 x 1: level 8, the whole sign in one texel
uint32_t widest = levels - 2u;                        // 7: the largest --widest; level 8 is no glow
```

**The contract.** `"chain"` refuses a `--widest` outside 1 to 7 with `InvalidArgument` before the image is made, then
makes the chain with four usages, logs `the chain: 256 x 256, 9 levels`, and makes a view of level 0 alone. `"sampler"`
makes a sampler that filters linearly, linearly between levels too, and clamps to the edge.

`AddOption` (`Framework/App.hpp`), called in the constructor, ties an option to a member; the framework writes the
parsed value into it before `Setup`. `ImageBuilder`'s `SetFullMipChain()` gives the image every level down to 1 by 1
([Lesson 26](lesson:26#step-12), Step 12). Four users, four usages: the dispatch stores into level 0 (storage), each
blit reads one level (transfer source) and writes the next (transfer destination), and the fragment shader samples
them all (sampled). `R16G16B16A16_SFLOAT` holds the light above 1 that a tube has (Step 10), so a thin tube averaged
over a block of 32 by 32 still glows. The dispatch writes level 0 only, so its descriptor gets a view of that level
alone, `ImageView::Create` with a range of level 0 ([Lesson 48](lesson:48#step-12), Step 12). A sampler is the policy
of every read ([Lesson 28](lesson:28#step-3), Steps 3 and 4): linear mixes the four nearest texels; clamped to the
edge, a read past the edge takes the edge's texels. `SamplerBuilder` ([Lesson 26](lesson:26#step-22), Steps 22 and
24) repeats unless told.

@byhand
Q: The sampler left to repeat, its default?
A: Stage 5, 4 of 6 (run a30). "The wall far from the sign is dark" reads pixel (490, 30) as rgb(23, 15, 45), and "The edge tube's glow stays on the left" fails too. The coarse levels' reads past the right edge take the left edge's texels, the edge tube's magenta (the picture in Step 6).
Q: The sampler nearest?
A: 3 of 6 (run a31): "The tube's edge is smooth", "The glow spreads past the ring" and "Under the bar, the widest levels glow" fail. Each read takes one texel whole, and the edge and the glow are blocky.
Q: The sampler's levels limited to 0 (`SetLodRange(0.0f, 0.0f)`)?
A: 2 of 6 (run a32): every read is level 0, whatever `textureLod` asks, so there is no glow; the ring, its edge and both checks of the glow fail.
Q: The dispatch's descriptor given the chain's own view, every level, not the view of level 0?
A: Stage 4 (run a11). The descriptor says the dispatch uses all 9 levels in `GENERAL`, and the submission finds levels 1 to 8 elsewhere. Once for each of levels 1 to 8: "expects VkImage [...][chain] (subresource: aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, mipLevel = 1, arrayLayer = 0) to be in layout VK_IMAGE_LAYOUT_GENERAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED." The layer also counts the dispatch as writing every level, and reports the change of layout after it as a hazard.
Q: `--widest 7`: which level is the coarsest the glow reads, and how many texels across is it?
A: Level 7, 2 by 2: `MipExtent` of 256 at level 7.

**Also required.** Linear between levels: the shader reads whole levels only, so no run here can tell it from nearest;
checked only by reading. Each usage is a rule of its own, the storage one
`VUID-VkWriteDescriptorSet-descriptorType-00339` (1.4.357), and the blits' and the sampler's alike.

**Write** the two options, `"chain"` and `"sampler"`.

@nudge
`ImageBuilder::Desc()` gives the description before `Build()`. Where does the level count come from, and what must you
check before you build the image?

@nudge
An `ImageViewDesc` has a `range`, a `VkImageSubresourceRange`. Which five numbers name level 0 of a colour image with
one layer?

@mine

@seen Still stage 3. The two new steps of `Setup` first run at Step 13.

## Step 10 · The sign, worked {background}

The first pass writes the sign into level 0: `Source/Shaders/sign.comp`, one invocation a texel, works out the light
of the wall and three tubes there. A tube's light at a texel depends only on how far the texel's middle is from the
tube's middle line: full within 1 texel, nothing past 2. The ring's distance is how far the point is from the circle,
`| |p - centre| - radius |`. A straight tube's is the distance to a segment: from the point to its projection onto the
segment, the projection clamped to the segment's ends. The ring's centre is (128, 112), its radius 64, its colour
(0.15, 0.85, 1.00); the README gives the wall and the other two tubes. One texel on the ring, worked on the CPU as
`sign.comp` works it:

```
float px = 192 + 0.5f, py = 112 + 0.5f;                     // texel (192, 112)'s middle
float d = std::fabs(std::hypot(px - 128, py - 112) - 64);   // 0.502: its distance from the ring's middle line
float tube = std::clamp(2 - d, 0.0f, 1.0f);                 // 1: within 1 texel, full light
float green = 0.010f + 4 * 0.85f * tube;                    // 3.41: the wall's green and the ring's, brighter than 1
```

The light is kept as light, not colour: times 4 it is brighter than white, which `rgba16f` keeps (Step 9). The
fragment shader turns it into a colour at the end (Step 12).

## Step 11 · The sign: a compute pass into level 0 {think sim=10}

In the app, `Setup` gains `"set"` and `"pipelines"` (the compute pipeline). Both pipelines share the descriptor set:
binding 0 the view of level 0 as a storage image, binding 1 the whole chain with the sampler, for Step 13. Each
frame gains, before touching the target, the first barrier and the dispatch. The dispatch's side of that barrier, from
Lesson 66's table, and the groups:

```
StageAccess written = StageAccessFor(Usage::StorageWrite);  // the dispatch's side: Lesson 66's row for a storage write
uint32_t groups = 256 / 8;                                  // 32: groups each way, of 8 x 8 invocations
```

**The contract.** Each frame first records one barrier on level 0 alone, which waits for nothing and readies level 0
for the dispatch's writes; then it dispatches `sign.comp` over every texel of level 0. `sign.comp` stores at each texel
the wall's light plus, for each tube, 4 × its colour × `clamp(2 - d, 0, 1)` (Step 10).

The barrier waits for nothing because each frame the dispatch writes every texel of level 0: what was there does not
matter. Each side of a barrier is a stage, an access and a layout: Lesson 66's `StageAccess`
([Lesson 66](lesson:66#step-7), Step 7). The frame this step begins, with the work on each side of every barrier:

@figure frame_a

@byhand
Q: The first barrier's two sides: the stage, access and layout of each?
A: From `NONE`, no access, `UNDEFINED`: nothing to wait for, and nothing in level 0 to keep. To `COMPUTE_SHADER`, `SHADER_STORAGE_WRITE`, `GENERAL`: Lesson 66's row for a storage write, the trace's `written`.
Q: Texel (195, 112)?
A: Its middle is 67.502 from the centre, 3.502 from the ring's line: the tube gives nothing, and the light is the wall's alone, green 0.010.
Q: Texel (6, 128), on the edge tube's line?
A: Its middle, (6.5, 128.5), is 0.5 from the segment from (6, 40) to (6, 216): full light, red 0.012 + 4 × 1.00 = 4.012.
Q: Texel (40, 212), left of the bar, which runs from (64, 212) to (192, 212)?
A: The projection falls before the bar's start and is clamped to (64, 212): the distance is 23.505, and the bar gives nothing.
Q: How many invocations fall past the edge of level 0?
A: None: 32 groups of 8 are 256 texels each way, exactly.

**Also required.** `sign.comp` as the README gives it: local size 8 by 8; set 0, binding 0, an `rgba16f`, `writeonly`
`image2D`. The compute pipeline is built with the set's layout
(`VUID-VkComputePipelineCreateInfo-layout-07988`, 1.4.357). One set serves both pipelines: a binding a pipeline's
shader does not use is allowed, and every run of the finished app binds the one set for both and passes stage 4.
Without the first barrier, level 0 is still `UNDEFINED` at the dispatch: Lesson 56, Step 5 measured the same for its
card (run a10 there), not measured for this app.

**Write** `sign.comp`, `"set"`, `"pipelines"`, and a `RecordChain` that records the barrier and the dispatch.

@details Need a reminder? A span over an array
`std::span<const VkImageMemoryBarrier2>` is a view of barriers that lie somewhere else: a pointer and a count. A
`std::array<VkImageMemoryBarrier2, 2>` converts to one as it is, and `.data()` and `.size()` give what
`VkDependencyInfo` wants.
@end

@nudge
`gl_GlobalInvocationID` is a `uvec3`. How do you make it the texel's integer coordinates, and then the texel's middle?

@nudge
Every barrier of this app is two `StageAccess` sides and a range of levels, recorded with `vkCmdPipelineBarrier2`.
What would a small function that makes one `VkImageMemoryBarrier2` take, and which queue family fields does it set?

@mine

@seen Still stage 3: `RunApps` checks the fragment shader before it runs the app, so the dispatch first runs at Step 13.

## Step 12 · The glow, worked {background}

The second pass draws: `glow.vert` and `glow.frag`, one triangle over the target, and for each pixel the sign from
level 0 of the chain plus the glow from levels 1 to `widest`. The light is `textureLod` of level 0 at uv, plus
`strength` × the sum of `Soft(level)` for levels 1 to `widest`. `Soft` reads its level four times, half a texel of
that level away from uv along each diagonal, and averages the four: a softer blur than one linear read, which shows
the level's squares. `textureSize(chain, level)` gives the level's size in texels. The pixel's colour is
`1 - exp(-light)`: 0 stays 0, and bright light goes towards 1, never past it. Texel (192, 112) of Step 10, as pixel
(384, 224) shows it while levels 1 to 8 hold nothing:

```
float u = (384 + 0.5f) / 512;                // 0.751: the pixel's middle across, inside texel 192 of level 0
float red = 1 - std::exp(-0.612f);           // 0.458: level 0's red light there as a colour, stored 117
float green = 1 - std::exp(-3.41f);          // 0.967: its green, stored 247: bright light goes towards 1
float h5 = 0.5f / 8;                         // 0.0625: half a texel of level 5, 8 texels across, in uv
```

`textureLod` reads the level it is given. `texture()` would let the GPU choose the level from how fast uv changes
across the screen ([Lesson 29](lesson:29#step-2), Steps 2 to 4). Stage 3 refuses it here (Step 13, run a22), so no
picture of it was made.

## Step 13 · The second pass: the fragment shader samples {think sim=11}

In the app: the draw pipeline, the barrier between the two passes, and the draw in the rendering, which no longer
clears. Until Step 14, levels 1 to 8 hold nothing written. The fragment shader's side of the barrier, from Lesson 66's
table, and the triangle:

```
StageAccess sampled = StageAccessFor(Usage::SampledTexture);  // the fragment shader's side: Lesson 66's row for a sampled texture
float right = 3 * 0.5f + 0.5f;                                // 2: corner (3, -1)'s u, past the target's right edge at 1
```

**The contract.** After the dispatch, one dependency readies every level of the chain for the fragment shader's
sampled reads: level 0 after the dispatch's writes, levels 1 to 8 from nothing. The rendering loads `DONT_CARE` and
draws 3 vertices with the glow pipeline, pushing `strength` and `widest`; `glow.frag` gives each pixel Step 12's colour.

The descriptor at binding 1 is the chain's view of all 9 levels, so every level must be in the layout the sampled
read needs: levels 1 to 8 too, holding whatever was there. The triangle's corners (-1, -1), (-1, 3), (3, -1) cover the
whole of clip space; uv is a corner times 0.5 plus 0.5, 0 to 1 across the target. It writes every pixel, so the load
need not clear.

@byhand
Q: The two barriers' sides: level 0's, and levels 1 to 8's?
A: Level 0: from `COMPUTE_SHADER`, `SHADER_STORAGE_WRITE`, `GENERAL` (the dispatch, `written`) to `FRAGMENT_SHADER`, `SHADER_SAMPLED_READ`, `SHADER_READ_ONLY_OPTIMAL` (`sampled`, Lesson 66's row for a sampled texture). Levels 1 to 8: from `NONE`, no access, `UNDEFINED` to the same.
Q: Pixel (384, 224) at this step: which colour do you expect, and why is it not the spec's 199, 255, 255?
A: 117, 247, 250: level 0's light, (0.612, 3.41, 4.03), as a colour (blue 1 - exp(-4.03) = 0.982). Levels 1 to 8 hold nothing yet, black on this GPU: no glow is added.
Q: The glow read with `texture()`?
A: Stage 3 stops: "No level is left to the GPU" finds `OpImageSampleImplicitLod` 4 times (run a22). With every read by `texture()`, the sign's too, both checks of the shader fail (run a25).
Q: The glow from levels 0 to 4, not 1 to 5?
A: 2 of 6 (run a23): the ring, its edge and both checks of the glow fail. Level 0 is counted twice and level 5 never.
Q: Every level's half texel worked from level 0's size, 256?
A: 5 of 6: "Under the bar, the widest levels glow" fails (run a24). At level 5 half a texel is 0.0625; from level 0's size it is 0.00195, so the four reads fall on one spot and the blur is lost.
Q: Half a texel of level 3?
A: 0.5 / 32 = 0.0156.

**Also required.** The push range: the fragment stage, offset 0, 8 bytes, pushed every frame, the shader's block of
two floats. The draw pipeline made for `TargetFormat()`: dynamic rendering takes the attachment's format from the
pipeline ([Lesson 21](lesson:21#step-13), Step 13). `glow.vert` and `glow.frag` as the README gives them.

**Write** `glow.vert`, `glow.frag`, the draw pipeline, the barrier between the passes, and the draw.

@details Need a reminder? A float from an unsigned number
`static_cast<float>(widest_)` makes the `uint32_t` option a `float`, which the push block holds. A
`std::array<float, 2>` of the two is 8 bytes in a row, and `.data()` is what `vkCmdPushConstants` copies from.
@end

@nudge
`textureLod(chain, uv, lod)` takes the level as a `float`; `textureSize(chain, level)` takes it as an `int`. Which does
`Soft` need, and where does half a texel come from?

@nudge
After the dispatch, which levels does each of the two barriers name, and what is each one's source side?

@mine

@seen The sign, sharp, with no glow, on a wall darker than it will be: every check of the picture fails until Step 14 fills the chain.

## Step 14 · The chain: each level from the one before {think sim=12}

`RecordChain` in full: between the dispatch and the draw, the blits that make levels 1 to 8, each from the level
before, and the barriers they need. This replaces Step 13's barrier between the passes. A blit copies the whole of
level k - 1 into the whole of level k, half its size, with `VK_FILTER_LINEAR`. Each new texel's middle falls on the
corner of four old ones, so its one linear read is their mean ([Lesson 29](lesson:29#step-1), Step 1). One blit, and
the count of barriers:

```
VkExtent3D from = MipExtent({256u, 256u, 1u}, 4u);   // 16 x 16 x 1: level 4, the blit's source
VkExtent3D to = MipExtent({256u, 256u, 1u}, 5u);     // 8 x 8 x 1: level 5, its destination
float x = (3 + 0.5f) * from.width / to.width;        // 7: texel 3's middle, in level 4's texels: between 6 and 7
uint32_t blits = 9u - 1u;                            // 8: one for each level after 0
uint32_t between = blits - 1u;                       // 7: a barrier after each blit but the last
uint32_t barriers = 1u + 1u + between + 1u;          // 10: vkCmdPipelineBarrier2 calls a frame, the first included
```

**The contract.** Each blit makes level k from the whole of level k - 1 with `VK_FILTER_LINEAR`. Each barrier names
only the levels between two uses, and on each side the stage, access and layout of exactly that work.

A blit runs at `BLIT` (Step 5), not at the `COPY` of Lesson 66's copy rows, so the blits' sides are `StageAccess`
values of your own. The work each barrier sits between, in order:

@figure chain

- After the dispatch: level 0, between the dispatch's writes and the first blit's read; levels 1 to 8, between nothing
  and the blits' writes, since each is written whole before it is read.
- After the blit into level k, for k from 1 to 7: level k alone, between that write and the next blit's read. Nothing
  reads level 8 as a source, so the last blit has no such barrier after it.
- After the last blit, before the fragment shader's reads: every level. Levels 0 to 7 were last read by a blit; level
  8 was last written by one.

`MipExtent` ([Lesson 48](lesson:48#step-9), Step 9) gives each level's size. A `VkImageBlit` names a level on each side
and two corners of each region: the first (0, 0, 0), the second the level's width, height and 1.

@byhand
Q: The barrier after the blit into level 3: the stage, access and layout of each side?
A: Level 3 alone, from `BLIT`, `TRANSFER_WRITE`, `TRANSFER_DST_OPTIMAL` to `BLIT`, `TRANSFER_READ`, `TRANSFER_SRC_OPTIMAL`: the accesses and layouts of Lesson 66's copy rows, at the blit's stage.
Q: In the last dependency, level 2's source side, and level 8's?
A: Level 2: `BLIT`, no access, `TRANSFER_SRC_OPTIMAL`; blit 3 only read it, and a read leaves nothing to make available (Step 5). Level 8: `BLIT`, `TRANSFER_WRITE`, `TRANSFER_DST_OPTIMAL`, the last blit's write.
Q: Level 0's barrier after the dispatch from no stage and no access, or from the dispatch's stage with no access?
A: Stage 4 either way (runs a01 and a02): "vkCmdPipelineBarrier2(): WRITE_AFTER_WRITE hazard detected. vkCmdPipelineBarrier2 performs image layout transition on the VkImage [...][chain], which was previously written by vkCmdDispatch." A change of layout is itself a write, and nothing made the dispatch's write available before it.
Q: The blits' sides at `COPY`, Lesson 66's copy rows?
A: Stage 4, 19 errors (run a03): hazards at each blit and at each barrier after one, among them "vkCmdBlitImage reads VkImage [...][chain], which was previously written during an image layout transition initiated by vkCmdPipelineBarrier2." Nothing ordered the blits after the barriers.
Q: The barrier between two blits on every level?
A: Stage 4 (run a04), on the layouts first: "cannot transition the layout of aspect=1, level=0, layer=0 from VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL when the previous known layout is VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL", and hazards after them.
Q: The level just written made ready for a write, not for the next blit's read? And no barrier between two blits?
A: Stage 4 both. Made ready for a write (run a05): a `READ_AFTER_WRITE` hazard at each next blit. No barrier (run a06): the next blit finds its source in `TRANSFER_DST_OPTIMAL`, not the layout it names, and the same hazard.
Q: The chain made ready for `VERTEX_SHADER`, or for `COMPUTE_SHADER`?
A: Stage 4 (runs a07, a08), on a report at the draw: "READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_FRAGMENT_BIT reads VkImageView [...], which was previously written during an image layout transition initiated by vkCmdPipelineBarrier2."
Q: Level 8 into the fragment shader with no access, as if a blit had only read it?
A: Stage 4 (run a09): a `WRITE_AFTER_WRITE` hazard at the change of layout, after the last blit's write.
Q: Every barrier of the chain `ALL_COMMANDS` on both sides, `MEMORY_WRITE` before, `MEMORY_READ` and `MEMORY_WRITE` after?
A: All five stages pass (run a10): correct, and wider than it must be (Step 6).
Q: Every level blitted from level 0? With a nearest filter?
A: 2 of 6 each (runs a20, a21): the ring, its edge and both checks of the glow fail. From level 0, a read of 4 texels stands for a block of 32 by 32 at level 5, and thin tubes fall between them. With nearest, each new texel is one of the four, not their mean.

**Write** the rest of `RecordChain`: the blits and their barriers, in place of Step 13's barrier.

@nudge
Which levels are still in `TRANSFER_SRC_OPTIMAL` when the loop ends, which one is in `TRANSFER_DST_OPTIMAL`, and what
did each last do?

@nudge
In the loop, how do you know a level is the last one, so that no barrier follows its blit?

@mine

@seen

## Step 15 · App B: the app, and a canvas {quick sim=13}

App B's first form runs as App A's did at Step 8: one rendering of the target, cleared to the canvas, `F2E8D5`. The
strokes are drawn inside that rendering at Step 20. The canvas, as the code will give it:

```
Colour canvas = Colour::FromHex(0xF2E8D5);        // canvas: r 0.949, g 0.910, b 0.835
VkClearColorValue clear = canvas.AsClearColor();  // clear.float32: 0.949, 0.910, 0.835, 1: stored 242, 232, 213
```

**The contract.** `Setup` makes, in its step `"device"`, a device that draws and dispatches (this app copies too, which
any such queue can). Each frame records one rendering whose load clears the target to `F2E8D5`, leaves the target in
`FinalLayout()`, and submits once.

Here, unlike App A, the strokes will cover only part of the target, so the clear is needed: the target starts every
frame in `UNDEFINED`, holding nothing a frame can count on.

@byhand
Q: The rendering loads the target instead of clearing it?
A: 6 of 7 (run b20): "The canvas is cleared" reads pixel (5, 5) as rgb(0, 0, 0), black on this GPU, where 242, 232, 213 is expected.

**Also required.** The class `Apps::Painter` in `Source/Painter.hpp` and `Source/Painter.cpp`; `main.cpp` only runs
it. One `Submit` a frame. As App A's, checked only by reading.

**Write** App B's three files.

@nudge
Which parts of App A's Step 8 stay as they are here, and which one value changes?

@nudge
Which field of `VkRenderingAttachmentInfo` holds the colour that `VK_ATTACHMENT_LOAD_OP_CLEAR` writes?

@mine

@seen The canvas alone, and "The canvas is cleared" passing.

## Step 16 · The buffers, and the copy {think sim=14}

The strokes, and the one buffer all three kinds of work share. `Setup` gains `"buffers"`: the five strokes in a
host-visible buffer, the copy's source; and the paint buffer, device-local, the strokes at its start and room for
every vertex from byte 1024. Each frame begins with the copy of the strokes into the paint buffer. The app gains
`--sections` (48) and `--reverse`. The compute shader will read an array of `Stroke` laid out by GLSL's std430 rules,
and write one of `Vertex`. Under std430 a `vec2` is 8 bytes, aligned to 8, and a `vec4` is 16, aligned to 16. A
struct is aligned to its largest member, and its size rounded up to it ([Lesson 88](lesson:88) works the rules in
full). The offsets, worked:

```
size_t colourAt = 8 + 8;                    // 16: after from and to, two vec2; a vec4 starts on 16
size_t bendAt = colourAt + 16;              // 32: after the colour
size_t used = bendAt + 4 + 4;               // 40: after bend and width, two floats
size_t stroke = (used + 15) / 16 * 16;      // 48: rounded up to the vec4's 16: 8 bytes unused at the end
size_t vertex = 8 + 8 + 16;                 // 32: position and brush, two vec2, then the colour, a vec4 at 16
size_t copied = 5 * stroke;                 // 240: the five strokes, bytes 0 to 239
size_t paint = 1024 + 5 * 256 * 2 * vertex; // 82944: the vertices from 1024, room for 256 sections a stroke
```

**The contract.** `"buffers"` refuses a `--sections` outside 2 to 256 with `InvalidArgument`, then makes the strokes'
buffer from the README's table and the paint buffer of 82944 bytes. Each frame first copies the 240 bytes of strokes to
the paint buffer's start.

So the C++ `Stroke` is `from`, `to` (`glm::vec2`), `colour` (`glm::vec4`), `bend`, `width` and two unused floats; a
`static_assert` on its size and on `Vertex`'s turns a mismatch into a build error. The strokes are copied into the
device-local paint buffer so one buffer holds every stage of the work: written by a copy, then by a dispatch,
then read by a draw. `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) makes the source with the data in it,
written once, in `Setup`. The vertices start at 1024, where their descriptor will start (Step 18). The paint buffer
has three usages, one for each kind of work: transfer destination, storage buffer, vertex buffer.

@details Deeper: no barrier before the copy, and why byte 1024
A submission makes the host's earlier writes visible to the work it submits (the specification's "Host Write
Ordering Guarantees", 1.4.357), so the copy needs no barrier before it; checked only by reading. A storage buffer's
offset must be a multiple of `minStorageBufferOffsetAlignment`, which Vulkan allows to be at most 256 (the
specification's table of required limits). 1024 is a multiple of 256, so the vertices' descriptor is aligned on any GPU.
@end

@figure buffer

@byhand
Q: The C++ `Stroke` without its two unused floats?
A: It is 40 bytes, and stage 2 stops at the `static_assert`: cl (MSVC 19.51) gives "error C2338: static assertion failed: 'Stroke must be the shader's 48-byte std430 struct'", with the message the answer's `static_assert` carries. Without the check, stroke 1 would be written at byte 40 and read at byte 48.
Q: Where does stroke 3 start in the paint buffer, and where does its colour start?
A: Byte 144 (3 × 48); its colour at 160.
Q: `--sections 4`: how many vertices does each stroke have, and how many bytes of the vertex room do the five use?
A: 8 a stroke, 40 in all: 1280 bytes, from byte 1024 to byte 2303.

**Also required.** The strokes' table as the README gives it: every check of the picture is worked out from it. The
paint buffer device-local. The order of `Stroke`'s members: the `static_assert`s catch a size, not an order; checked
only by reading.

**Write** `Stroke`, `Vertex`, the two options, `"buffers"`, and the copy.

@details Need a reminder? sizeof, offsetof and static_assert
`sizeof(T)` is the bytes a `T` takes; `offsetof(T, member)`, from `<cstddef>`, the byte where a member starts.
`static_assert(sizeof(Stroke) == 48u, "why")` is checked by the compiler: when it is false, the build stops with the
message.
@end

@nudge
`HostBuffer` takes a `std::span` of bytes or of a plain struct. What do you fill first, and with which colour for each
stroke?

@nudge
`BufferBuilder` takes a size, the usages and the kind of memory. Which three usages, and which size?

@mine

@seen The same canvas. Stage 4 passes: a copy with no reader after it needs no barrier yet.

## Step 17 · A ribbon, worked {background}

`Source/Shaders/ribbons.comp` turns each stroke into a ribbon of vertices: invocation (i, s) makes cross-section i of
stroke s, two vertices, one on each side of the stroke's middle line. The middle line is the chord pushed sideways by
`bend` × `sin(pi u)`: 0 at both ends, all of `bend` in the middle, with u = i / (sections - 1). Its direction at u is
`chord + side × bend × pi × cos(pi u)`; across is that direction turned a quarter, `(-y, x)`, normalized. The half
width is `0.3 + 0.7 sqrt(sin(pi u))` of `width`. Stroke 0 at its middle, worked on the CPU as the shader works it:

```
float cx = 0.92f - 0.08f, cy = 0.22f - 0.30f;            // chord (0.84, -0.08): stroke 0 from (0.08, 0.30) to (0.92, 0.22)
float n = std::hypot(cx, cy);                            // 0.844: the chord's length
float sx = -cy / n, sy = cx / n;                         // side (0.095, 0.995): the chord turned a quarter, length 1
float mx = 0.5f + sx * 0.08f, my = 0.26f + sy * 0.08f;   // (0.508, 0.340): at u = 0.5, the chord's middle pushed by bend
float half = 0.045f * (0.3f + 0.7f * 1.0f);              // 0.045: the half width at the middle, where sin(pi u) is 1
```

(0.508, 0.340) is pixel (260, 174) of the 512 by 512 canvas: the middle of the blue stroke. Vertex 2i is on the left
as one walks from `from` to `to` on the screen, 2i + 1 on the right. Drawn as a strip (Step 20), each triangle then
goes round counter-clockwise on the screen, the front face of the pipeline builder's default, which culls back faces
([Lesson 21](lesson:21#step-12), Step 12). Positions are 0 to 1 across the canvas; times 2 less 1 they are clip space,
so the vertex shader passes them on as they are.

@figure strip

## Step 18 · The ribbons: a dispatch on the same buffer {think sim=15}

In the app:

- a set of two storage buffers, both [[views]] of the paint buffer (the strokes from byte 0, the vertices from byte
  1024);
- the compute pipeline, with a push constant of the section count;
- each frame, after the copy, a barrier, then the dispatch.

The dispatch's groups:

```
uint32_t groupsX = (48 + 63) / 64;   // 1: 48 sections in one group of 64, 16 invocations idle
uint32_t groupsY = 5;                // 5: one row of groups for each stroke
```

**The contract.** After the copy, one buffer barrier on exactly the bytes the copy wrote and the dispatch reads, which
makes the copy's writes visible to those reads; then the dispatch. Invocation (i, s) writes vertex (s × sections + i)
× 2 on the stroke's left and the next one on its right, in clip space (Step 17).

A buffer has no layout, only bytes: a `VkBufferMemoryBarrier2` names them. A side here is a stage and an access, with
no layout: a small struct of your own, and one function that records one buffer barrier on the bytes it is given.

@byhand
Q: This barrier's two sides, and its bytes?
A: From `COPY`, `TRANSFER_WRITE` (the copy; Lesson 66's row for a copy's destination) to `COMPUTE_SHADER`, `SHADER_STORAGE_READ` (Lesson 66's row for a storage read), on bytes 0 to 239.
Q: No barrier between the copy and the dispatch?
A: Stage 4 (run b01): "vkCmdDispatch(): READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads VkBuffer [...][paint], which was previously written by vkCmdCopyBuffer."
Q: The copy waited for at `CLEAR`, not `COPY`? Or at `COPY` with no access?
A: The same hazard, stage 4 (runs b02, b03): a clear's stage covers no copy, and a write not made available is not seen.
Q: Each cross-section's two vertices the other way round, right first?
A: 1 of 7 (run b31): every triangle faces away and is culled. "The first stroke is drawn from the buffer" reads pixel (264, 173) as the canvas, rgb(242, 232, 213), and the other five strokes' checks fail with it.
Q: Stroke 0 at u = 0: where is the middle, and how wide is the ribbon there?
A: At `from`, (0.08, 0.30), since sin 0 = 0; the half width is 0.3 × 0.045 = 0.0135.

**Also required.** The shader's buffers: binding 0 the strokes, `readonly`; binding 1 the vertices, `writeonly`; both
std430, as Step 16's structs. The bindings: the strokes at offset 0, 240 bytes; the vertices at offset 1024, 81920
bytes. The push block, `sections`, 4 bytes, for the compute stage. `ribbons.comp` as the README gives it.

**Write** `ribbons.comp`, your buffer-barrier function, `"set"`, `"pipelines"`, the barrier and the dispatch.

@nudge
In GLSL, how do you turn a `vec2` a quarter round, and why does `normalize` come after it?

@nudge
A `VkBufferMemoryBarrier2` has `offset` and `size`. Which bytes did the copy write, and which does the dispatch read?

@mine

@seen The same canvas, and stage 4 passes: the barrier after the copy is right. Without it, this is where stage 4 would stop (run b01).

## Step 19 · The paint, worked {background}

`brush.vert` passes the compute shader's vertex on; `brush.frag` paints it, streaked by bristles and darker at the
edges. (u, v) is the brush coordinate the compute shader gave each vertex, blended across the triangle. `bristles` is
0.5 + 0.5 `sin`(23 v + 2 `sin`(9 u)), and `edge` is 1 - 0.3 |v|^6; the paint is the stroke's colour times
`0.86 + 0.14 bristles`, times `edge`. The middle of stroke 0, at u 0.5 and v 0:

```
float bristles = 0.5f + 0.5f * std::sin(23 * 0.0f + 2 * std::sin(9 * 0.5f));   // 0.036: the bristles at u 0.5, v 0
float shade = (0.86f + 0.14f * bristles) * 1.0f;   // 0.865: edge is 1 in the middle, v 0
float blue = (0xA0 / 255.0f) * shade;              // 0.543: the paint 2A4BA0's blue, stored 138
```

The paint's red and green give 36 and 65: "The first stroke is drawn from the buffer" expects 36, 65, 139 within 3 at
pixel (264, 173).

## Step 20 · The strokes: the buffer as vertex input {think sim=16}

In the app:

- the draw pipeline, which reads its vertices from the paint buffer as a triangle strip;
- the second barrier, between the dispatch and the draw;
- in the rendering, five draws, one a stroke, in order.

The draws:

```
uint32_t perStroke = 2 * 48;                       // 96: vertices a stroke
uint32_t first = 2 * perStroke;                    // 192: stroke 2's first vertex, counted from byte 1024
uint32_t strip = perStroke - 2;                    // 94: triangles of one strip
uint32_t list = perStroke / 3;                     // 32: triangles the same vertices make as a list
```

**The contract.** After the dispatch, one buffer barrier on exactly the vertices' bytes, which makes the dispatch's
writes visible to the draw's vertex reads. In the rendering, the paint buffer bound at byte 1024, and five draws of
2 × sections vertices. Stroke s from vertex 2 × sections × s, in the order 0 to 4, or 4 to 0 with `--reverse`.

The pipeline says how a vertex is read from a buffer: one binding of stride 32 (one `Vertex`), and three attributes,
as the README gives them. Each is a location, the binding, a format and its offset in the vertex
([Lesson 21](lesson:21#step-16), Step 16). `BindAsVertexBuffer` ([Lesson 21](lesson:21#step-26), Step 26) binds the
paint buffer at byte 1024, where vertex 0 is, and `vkCmdDraw`'s first vertex counts from there. `TRIANGLE_STRIP`:
each vertex and the two before it make a triangle, and Vulkan swaps the order of every second one so all wind the
same way ([Lesson 22](lesson:22#step-3), Step 3). Within one rendering, draws are drawn in the order recorded, so
each stroke is painted over the ones before: the painter's order.

@byhand
Q: This barrier's two sides, and its bytes?
A: From `COMPUTE_SHADER`, `SHADER_STORAGE_WRITE` (the dispatch) to `VERTEX_ATTRIBUTE_INPUT`, `VERTEX_ATTRIBUTE_READ` (the draw's vertex reads, Step 5), on the bytes from 1024.
Q: No barrier between the dispatch and the draw?
A: Stage 4 (run b04), at each of the five draws: "vkCmdDraw(): READ_AFTER_WRITE hazard detected. vkCmdDraw reads vertex VkBuffer [...][paint], which was previously written by vkCmdDispatch."
Q: The vertices made ready for `VERTEX_SHADER`'s storage reads? `VERTEX_ATTRIBUTE_INPUT` with no access? The barrier on the strokes' bytes? The barrier recorded before the dispatch?
A: The same hazard each time (runs b05, b06, b07, b09): the wrong stage, nothing made visible, the wrong bytes, and a barrier ordering the work recorded before it, which did not yet include the dispatch.
Q: The barrier on the whole buffer? Both barriers as `ALL_COMMANDS`, `MEMORY_WRITE` to `MEMORY_READ` and `MEMORY_WRITE`?
A: All five stages pass (runs b08, b10): correct, and wider than they must be (Step 6).
Q: The colour attribute at the brush's offset, 8? The binding's stride 16?
A: 1 of 7 each (runs b21, b22): all six checks of the strokes fail. With the colour at 8, pixel (264, 173) is rgb(113, 0, 36): the brush coordinates read as a colour.
Q: The pipeline made for `R8G8B8A8_SRGB`?
A: Stage 4 (run b23), at each draw: "VkRenderingInfo::pColorAttachments[0].imageView format (VK_FORMAT_R8G8B8A8_UNORM) must match the corresponding format in VkPipelineRenderingCreateInfo::pColorAttachmentFormats[0] (VK_FORMAT_R8G8B8A8_SRGB)."
Q: A triangle list, not a strip? Each strip begun one vertex late?
A: As a list, 2 of 7 (run b30): 32 triangles a stroke, half of them facing away, the strokes in pieces (the picture in Step 6). Begun late, 1 of 7 (run b32): the first triangle, and with it every one, faces away.
Q: The strokes painted last first?
A: 5 of 7 (run b40): the two crossings fail; at pixel (94, 152) the blue stroke 0, rgb(35, 63, 135), is on top of the ochre.

**Also required.** `brush.vert` and `brush.frag` as the README gives them. The pipeline made for `TargetFormat()` (run
b23 above).

**Write** `brush.vert`, `brush.frag`, the draw pipeline, the second barrier, and the five draws.

@nudge
`vkCmdDraw(cb, vertexCount, instanceCount, firstVertex, firstInstance)`: which first vertex does stroke s start at, and
counted from where?

@nudge
Which stage reads a vertex buffer, and which access names that read?

@mine

@seen

# Run it

## Step 21 · Run it {quick}

```
RunApps.bat 68
```

**Done when** both apps pass all five stages. To watch an app in a window, `RunApps.bat 68a window` (or `68b`)
builds it with window support and runs it with `--window`, each frame presented. Both finished apps ran here with
`--window`, built with GLFW and the course's [[reference]] framework, three frames each, each capture checked against
its `expected.spec`:

@terminal renders/window.out 1-11

Then try each app's options, from the table in its README.

@box At work
Synchronization validation is a test instrument: off unless a program asks for it (`RunApps` does), and it finds what
the picture does not. Step 4 found its limits: without its setting it sees no shader's accesses, and one shader that
does both passes is reported as another hazard than the one there is. Keep one pipeline per pass, each shader doing
only what its pass does, and each missing barrier is reported as what it is. Barriers that name exactly the stage, the
access, the levels and the bytes of the work on each side are also the ones a graph can derive (Lesson 66).
@end

# Where this shows up next

- [Lesson 69](lesson:69) is events and split barriers: a barrier's two halves recorded apart, with other work between
  them.
