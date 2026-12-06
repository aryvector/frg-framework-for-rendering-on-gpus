lesson: 75
title: Buffer device address
emoji: 🔗
kind: Shader
time: about three hours: ten minutes of warm-up, forty of reading with measurements, then ten steps over two apps, each run.

# Warm-up

One fixit from Lesson 74, about ten minutes. A colleague's streamer evicts the sky in the very frame that draws it.
Before you open a hint, say which number `ChooseEvictions` reads to decide that an item is in flight.

@fixit 74a

# Before you start

@outcome
Shaders with no descriptor for their data: each is given 64-bit numbers, the addresses of buffers, and reaches
everything it reads by following them. Measured first, on the course's GPU: a pointer followed, a vec3 array read in
two layouts, an address placed where the shader reads it and where it does not, and what the validation layer checks
of an address and what it does not. Then two apps of yours, which `RunApps` checks, neither with a descriptor set. App
A is an orrery: a sun, a planet, its moon and two more, each orbiting the one before, kept as a linked list in one
buffer and walked by address in the shaders, with trails of where each body has been, drawn with four samples a pixel.
App B is a particle soup: 4096 particles in 64 strands swimming round a bowl, moved by a compute shader from one array
of positions into another and drawn as round points, the positions and the colours read through two addresses into
one buffer.

**Time:** about three hours: ten minutes of warm-up, forty of reading with measurements, then ten steps over two apps,
each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · An address, and what it skips {background}

Every buffer a shader has read so far came through a descriptor: the CPU wrote the buffer into a set and bound the
set, and the shader named a binding. With the `bufferDeviceAddress` feature (Vulkan 1.2), a buffer made with
`VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT` has an address, a 64-bit number, from `vkGetBufferDeviceAddress`; FRG's
`Buffer::DeviceAddress` ([Lesson 15](lesson:15#step-18), Step 18) asks for it. A shader that has the number can read
the buffer through it, with GLSL's `GL_EXT_buffer_reference`: a `buffer_reference` block is a type, and a number cast to
that type is a reference to follow.

@figure two_ways

A number can be written into a buffer like any other. So a buffer can hold the addresses of other buffers, and a
shader can follow them: a table of objects, each with the address of its material, chosen by data the CPU never
looked at. What a descriptor carried goes with it: its size, and the type Lesson 31 checked a write against. An
address carries neither: it is a number, and the shader's declaration of what is there is all there is.

## Step 2 · Measured: a pointer followed, and an address misplaced {background}

Eight objects of 16 bytes, object `i` holding the address of material `(3i) % 4`, four materials of one `vec4`. The
shader gets two addresses in its push constants, the table's and the output's, and no descriptor set at all; each
invocation writes the colour of its object's material (`renders/measure75.cpp`, plain Vulkan, run by
`renders/make.sh`; everything it printed is in `renders/make.out`, the layer's words in `renders/words.out`):

@terminal renders/make.out 1-5

@figure chain

Every colour matched the material its object points at, and every address was a multiple of 256: the layer had nothing
to say. Then one value and one address in the push constants, the shader declaring `{ uint value; Out out_; }`: the
GLSL rules place the 8-byte reference at offset 8, after 4 bytes of padding. Written at 8, and written at 4, packed
after the `uint` as a C struct with `#pragma pack` would put it:

@terminal renders/make.out 6-10

At offset 4, the address filled bytes 4 to 11 of the push constants, and the shader read bytes 8 to 15: the address's
upper half as its lower half, and the 4 zero bytes after it as its upper half. It wrote through that, and the program
died: signal 11, a segmentation fault, with no message from the layer first. On the course's GPU, which is the CPU, a
wrong address is in the process's own memory; on a GPU with memory of its own, it may be a device lost, or a write into
something else. That was not measured here.

## Step 3 · Measured: a vec3 array, two layouts {background}

Four points of 3 floats each, 12 bytes a point, as a C++ `struct { float x, y, z; }` lays them out. Read through a
`buffer_reference` block of `vec3 p[]` declared `std430`, then declared `scalar` (`GL_EXT_scalar_block_layout`, with
the `scalarBlockLayout` feature):

@terminal renders/make.out 11-22

@figure stride

In `std430`, an array of `vec3` has a stride of 16 bytes: point 1 began at the 5th float. Every point after the first
read wrong, and the last read past what was written. With `scalar`, a `vec3` takes 12 bytes, as on the CPU, and all
four are right. Nothing reported the first: the layer cannot know what the bytes at an address were meant to be. So
the [[layout]] of a block reached by address is the shader's word against the CPU's, and the two must be written to
agree: a `vec4` where the CPU writes 16 bytes, or `scalar` where it writes 12. App B's colours are `vec4`s for this
reason, and Step 6 measures what 12 bytes a colour does to them.

## Step 4 · Measured: what the validation layer checks {background}

Each way of making an address wrong, in a new device, and an address kept after its buffer was destroyed (validation
layer 1.4.357; the program's own messenger prints each report and returns `VK_FALSE`, which lets the call go on to the
driver):

@terminal renders/make.out 23-35

Three rules, and the layer reported each: the buffer needs the usage (`VUID-VkBufferDeviceAddressInfo-buffer-02601`,
"buffer must have been created with the `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT` usage flag set", in the words of
the layer of the 1.4.357 SDK, `renders/words.out`); its memory needs the allocate flag
(`VUID-vkBindBufferMemory-bufferDeviceAddress-03339`); the device needs the feature (03324, and 03331 for the flag
itself). FRG's allocator sets the flag when it is made with `SetDeviceAddresses` ([Lesson 11](lesson:11#step-12), Step
12), and your framework makes its allocator that way exactly when the app's features enable `bufferDeviceAddress`
([Lesson 37](lesson:37#step-15), Step 15). `Buffer::DeviceAddress` refuses a buffer without the usage before it asks.
And each time the call, let go on by that messenger, still returned an address. (The tests' messenger returns
`VK_TRUE`, which has the layer stop the call instead; what the call returns then was not measured here.) The last
case is the one nothing checks: the buffer destroyed and
its memory freed, the address kept and written through. The program died, signal 11, and the layer had said nothing.

## Step 5 · What the two apps draw {background}

**App A, an orrery.** Five bodies in a chain, each orbiting the one before it: a sun at the middle of the target, a
planet 150 pixels out, its moon, the moon's moon, and a last small one. Body k's centre is body k − 1's plus its orbit
at the angle `phase + speed × t`, t the frame's index, so a body's place depends on every body before it. The chain is
a linked list in one buffer, the pool, 8 nodes of 32 bytes: each node holds its body's numbers and, in its first 8
bytes, the address of the next body's node. The bodies sit in the pool out of order (the sun in slot 5, the planet in
slot 2, and on), so the only way along the chain is to follow the addresses:

@figure pool

The vertex shaders are pushed one address, the sun's node, and walk from there: one instance a body, and for each of
the four that orbit, a trail of the 720 places it had in the frames before, fading into the sky. The fragment shader is
handed the body's node as a number and reads the colour through it. There is no descriptor set in the app at all.
Each body is a disc of 48 triangles, drawn with four samples a pixel and resolved, so its rim is smooth
([Lesson 45](lesson:45#step-1), Step 1). `RunApps` captures frame 59. The bodies' centres there, worked out on the CPU
(`renders/modela.py`), and the colour the capture has at each; the last line is the trail check's box (Step 6):

@terminal renders/models.out 1-7

**App B, particle soup.** 64 strands of 64 particles. Each strand's head swims a looping path round the bowl, worked
out from the time; every other particle goes half way, each frame, from where it was towards where the particle ahead
of it was. All of it in one buffer: two arrays of positions, a ring of two, and one array of colours. Each frame a
compute shader reads the positions of the frame before through one address and writes the new ones through another;
the vertex shader then reads the new positions and the colours through two more: four addresses pushed, three places in
the one buffer. Every particle is a round point, a head 9 pixels across and the rest 4. `RunApps` captures frame 149, the
positions of time 150. The whole picture, worked out on the CPU (`renders/modelb.py`: the same arithmetic in 32-bit
floats, and points drawn as Lesson 23, Step 1 says a GPU draws them), against the capture:

@terminal renders/models.out 8-12

The one pixel that differs is (128, 426), at the rim of particle 223 (strand 3, j = 31): its middle is 0.0005 of a
pixel inside the point in the model's arithmetic, and the GPU left it out. The GPU does not place a point exactly where
the float says: it snaps the place to its own grid of fractions of a pixel, 2 to the power `subPixelPrecisionBits`
a pixel, 256 on the course's GPU (the last line), so a middle that close to the rim may fall either way. (Lesson 23,
Step 1 found a related choice: a middle exactly on a point's edge is the GPU's to decide.) The line before it: every
pixel a check reads is more than a pixel from the rim of the points that decide its colour, in the model's arithmetic,
so no check depends on such a choice.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every
line of what was said is in `renders/appvariants.out`, and each rule the validation layer named, with how many times,
in `renders/vuids.out`, written by `renders/vuids.sh`; the layer reports one message 10 times at most, its
`duplicate_message_limit`). Measured with validation layer 1.4.357 on the course's GPU, through the framework's own
messenger, which logs each report and lets the call go on (`VK_FALSE`): every run the layer reported on (a08, a09, a12
to a14, a16, b10) ran to its end and captured its frame, and stage 4 failed it on the count ("The validation layer
reported 5 error(s)", run a08). App A has 8 checks of the picture, App B 7:

| Run | Lesson | The change | Where `RunApps` stops | What fails |
|---|---|---|---|---|
| a01 | 75 | the walk takes the next node of the pool, the address plus 32, not the one `next` holds | stage 5, 3 of 8 | the four orbiting bodies, the trails |
| a02 | 75 | each `next` written as the next body's slot number, not its address | stage 4 | the program crashed: exit code 139 |
| a03 | 75 | the head pushed as the pool's own address, slot 0, not slot 5 | stage 5, 1 of 8 | all but the sky |
| a04 | 75 | the colour handed down from the vertex shaders: the fragment shader reads no address | stage 3 | "The fragment shader makes the body's address a reference again" |
| a05 | 75 | the fragment shader's reference declared `const` | stage 3 | glslang: "variables with reference type can't have qualifier 'const'" |
| a06 | 75 | each colour stored as `0xRRGGBB` as it is | stage 5, 2 of 8 | the five bodies, the rim: red and blue swapped |
| a07 | 75 | the pool made without `SHADER_DEVICE_ADDRESS` usage | stage 4 | `Setup` failed at step 2, chain: "this buffer was made without ..." |
| a08 | 75 | the device made without `bufferDeviceAddress` | stage 4 | `VUID-vkGetBufferDeviceAddress-bufferDeviceAddress-03324`, then `VUID-VkShaderModuleCreateInfo-pCode-08740` at each shader module |
| a09 | 75 | the device made without `shaderInt64` | stage 4 | `VUID-VkShaderModuleCreateInfo-pCode-08740` at each shader module: "Capability Int64 was declared" |
| a10 | 75 | the C++ `Push` with the size first and the head after it | stage 4 | the program crashed: exit code 139 |
| a11 | 21 | the time pushed as 0 every frame | stage 5, 4 of 8 | the four orbiting bodies |
| a12 | 21 | the bodies' pipeline made without its push-constant range | stage 4 | `VUID-VkGraphicsPipelineCreateInfo-layout-07987`, and `VUID-vkCmdPushConstants-offset-01795` at the pushes |
| a13 | 21 | the bodies' range, and their push, for the fragment stage | stage 4 | `VUID-VkGraphicsPipelineCreateInfo-layout-07987` |
| a14 | 21 | the bodies' range 8 bytes, an address's size, not 24 | stage 4 | `VUID-VkGraphicsPipelineCreateInfo-layout-10069`, and 01795 at the pushes |
| a15 | 45 | no samples image: drawn straight into the target, one sample a pixel | stage 5, 7 of 8 | the rim |
| a16 | 45 | the samples image of 4, the pipelines made for 1 | stage 4 | `VUID-vkCmdDraw-multisampledRenderToSingleSampled-07285` at the draws |
| a17 | 45 | the samples never resolved (mode `NONE`) | stage 5, 0 of 8 | all eight: the target black |
| a18 | 75 | the trails drawn as [[instances]] 0 to 3, not 1 to 4 | stage 5, 7 of 8 | the trails: 0.0995, just under 0.10 |
| a19 | 75 | every point of a trail at the frame's own time, not j frames ago | stage 5, 7 of 8 | the trails: 0.0719, the sky |
| a20 | 21 | the bodies' pipeline with the builder's default culling | stage 5, 2 of 8 | the five bodies, the rim |
| a21 | 75 | the fragment shader's integer input `body` not `flat` | stage 3 | glslang: "must be qualified as flat in" |
| a22 | | the samples loaded, not cleared, when the rendering begins | stage 5, 5 of 8 | the sky, the trails, the rim |
| a23 | 75 | the nodes at the buffer's own address, not rounded up to a multiple of 16 | passes, 8 of 8 | none: below |
| a24 | 75 | the nodes written at the buffer's byte 0, the addresses counted from the rounded one | passes, 8 of 8 | none: below |
| b01 | 75 | the colours' address the soup's own, without the 65536 | stage 5, 2 of 7 | the five checks that read a particle: the points white |
| b02 | 75 | the colours written as 3 floats each, 12 bytes, read as `vec4`s | stage 5, 2 of 7 | the five checks that read a particle |
| b03 | 75 | the compute shader's push block holds two `Positions` references: no cast | stage 3 | "The positions' addresses are numbers, made references" |
| b04 | 75 | the time pushed as the frame's index, not the index plus 1 | stage 5, 2 of 7 | 9 pixels, round, the colour, follows, this frame's |
| b05 | 75 | the soup made without `SHADER_DEVICE_ADDRESS` usage | stage 4 | `Setup` failed at step 2, soup |
| b06 | 37 | the frame writes the array it reads: both addresses `SlotFor(f)` | stage 5, 5 of 7 | the colour, follows |
| b07 | 37 | a ring of 1 | stage 5, 4 of 7 | round, the colour, follows |
| b08 | 37 | the points drawn from the array the frame read | stage 5, 2 of 7 | 9 pixels, round, the colour, follows, this frame's |
| b09 | 26 | no barrier between the compute shader's writes and the vertex shader's reads | passes, 7 of 7 | none: below |
| b10 | 23 | `gl_PointSize` never written | stage 4 | `VUID-VkGraphicsPipelineCreateInfo-topology-08773` |
| b11 | 23 | every point size 4, the heads too | stage 5, 5 of 7 | 9 pixels, this frame's |
| b12 | 23 | no `discard`: every point a whole square | stage 5, 6 of 7 | round |
| b13 | 23 | the device made without `largePoints` | passes, 7 of 7 | none: below |
| b14 | | the target loaded, not cleared, when the rendering begins | stage 5, 5 of 7 | the bowl, round |
| b15 | | a strand's angle from s / 64 in integers, 0 for every strand | stage 5, 2 of 7 | the head's place, 9 pixels, the colour, follows, this frame's |
| b16 | 75 | the soup at the buffer's own address, not rounded up to a multiple of 16 | passes, 7 of 7 | none: below |
| b17 | 75 | the soup written from the buffer's byte 0, the addresses counted from the rounded one | passes, 7 of 7 | none: below |

The lessons are those each mistake belongs to: this lesson's (75), the older ones the apps use (21 and 45 in App A, 23
and 37 in App B), and one that App B needs on the way, [Lesson 26](lesson:26#step-25)'s barrier inside a frame (b09).
Runs a22, b14 and b15 belong to no lesson's topic: they are aimed at the checks of the sky, the bowl and a head's place,
so that every check is measured to fail for a mistake made at it. The short names are the checks': in App A "the rim"
is "Edges are smoothed" and "the trails" "The trails show where the bodies were"; in App B "the head's place", "9
pixels", "round", "the colour", "follows" and "this frame's" are, in order, the six checks after the bowl's.

Every check of both apps fails for at least one mistake aimed at it, and most mistakes of the older lessons are caught
too: by a check of the picture, at stage 3, or at stage 4, where the layer names the rule broken (a08, a09, a12 to a14,
a16, b10), `Setup` refuses (a07, b05), or the program crashes. Two of the runs crashed, and those are this lesson's
warning: a `next` that is not an address (a02) and a head pushed where the shaders do not read it (a10), each followed
as if it were one, as in Step 2; the layer said nothing first. On the course's GPU, which is the CPU, that is a
segmentation fault; on a GPU with memory of its own, a read through a wrong address is undefined: a device lost, a wrong
picture, or by luck the right one (not measured here).

Run a17's black is this GPU's: a target nothing wrote has contents Vulkan leaves undefined. Run b14's corner (203, 86)
was the head's colour because the target, never cleared, kept what earlier frames drew there; another GPU need not keep
it. Runs b06 and b07 read and write one array, so a particle may read the particle ahead of it before or after that one
has [[moved]] this frame, as the invocations happen to run: Vulkan promises no order. Run twice each, here, they gave the
same colour at every pixel the checks read, both times (the runs named b06-in-place-again and b07-ring-of-one-again):
two runs found no difference, which says nothing of another GPU, or of more runs.

Six runs pass, and each is a mistake all the same, checked only by reading it:

- **b09**: with the barrier left out, the layer reported nothing, and the picture was right. Vulkan promises nothing of
  the kind: without the barrier, the vertex shader may read positions the compute shader has not yet written.
  Synchronization validation was on, with the setting `syncval_shader_accesses_heuristic` that the framework turns on
  ([Lesson 37](lesson:37#step-14), Step 14), without which layer 1.4.357 judges no shader's reads and writes at all.
  Why the picture was right, this run does not show; a likely reason is that the course's
  GPU happened to finish the dispatch before the draw read the positions. Why the layer was silent, it does not show
  either; a likely reason is that synchronization validation follows the accesses it can tie to a buffer (one bound in
  a descriptor, or named by a command), and these positions are reached by address. Not measured: no run here made the
  same mistake with the positions read through a descriptor.
- **b13**: this GPU draws points 9 pixels across without `largePoints`, and the layer says nothing, as
  [Lesson 23](lesson:23#step-7), Step 7 found for a point of size 4; another GPU need not.
- **a23, a24, b16, b17**: the pool or the soup not rounded up to a multiple of 16 (a23, b16), or written from the
  buffer's byte 0 while the addresses count from the rounded one (a24, b17). This GPU starts every such buffer on a
  multiple of 64, so the rounding skips 0 bytes and neither mistake changes a byte here. With the buffer's address
  forced 4 bytes off (`renders/offset.out`, Steps 9 and 15), the writes from byte 0 fail: a24 crashes, exit code 139,
  and b17 passes 2 of 7. The checks of `RunApps` cannot see the addresses not rounded: this GPU read them right at 4
  past a multiple of 16, 8 of 8 and 7 of 7. The layer's GPU-assisted validation does: with it switched on, a23 and b16
  at that offset each stop on `VUID-RuntimeSpirv-PhysicalStorageBuffer64-06315` (`renders/gpuav.out`). A GPU that
  relies on the shaders' `Aligned 16` (App A) or `Aligned 8` (App B) need not read them right. In the table, the four
  runs stay "passes". They use this GPU's own addresses, where not rounding changes nothing. So no access is
  misaligned, and no check has anything to see. And `RunApps` does not switch GPU-assisted validation on.

# Part 2 · Where the code goes

## Step 7 · Two apps, six files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/75a/Source/` (new) | `main.cpp`, `Orrery.hpp`, `Orrery.cpp`, `Shaders/orrery.vert`, `Shaders/trail.vert`, `Shaders/orrery.frag` | 8 to 13 |
| `Apps/75b/Source/` (new) | `main.cpp`, `Soup.hpp`, `Soup.cpp`, `Shaders/soup.comp`, `Shaders/soup.vert`, `Shaders/soup.frag` | 14 to 17 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses,
`ExecuteIteration` records and submits one frame, and `main.cpp` runs the class. Each app also uses two older lessons,
where it needs them:

- App A uses [Lesson 21](lesson:21#step-20) (a pipeline's push-constant range: the address and the time reach the
  vertex shaders as push constants) and [Lesson 45](lesson:45) (four samples a pixel, resolved into the target).
- App B uses [Lesson 23](lesson:23) (points: a point list, `gl_PointSize` and the `largePoints` feature, and
  `gl_PointCoord` to make each point round) and [Lesson 37](lesson:37#step-8) (a ring: `FrameRing` picks which array
  of positions a frame reads and which it writes).

`RunApps 75` runs both apps, App A and then App B, each through the five stages of [Lesson 56](lesson:56#step-6),
Step 6; `RunApps 75a` runs only App A. Stage 3 checks the shader the spec's `shader` line names: App A's
`orrery.frag`, App B's `soup.comp`. Run `RunApps.bat 75a` (Linux: `./RunApps.sh 75a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, a device for addresses, and the sky {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Orrery.hpp` and `Orrery.cpp`, the class
`Apps::Orrery`. `Setup` makes the device, with the `bufferDeviceAddress` and `shaderInt64` features, both required.
Each frame, for now, is one rendering that clears the target to the sky, `0A0E1F`, and draws nothing; the target is
left in the layout the framework expects. A device that cannot be made, or a submission that fails, comes back as an
error, which the framework logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and the
   frame loop ([Lesson 37](lesson:37), Steps 11 to 21); an app says what it makes and what a frame does. `main.cpp`
   hands the class to `FRG::Framework::Run`.
2. **Setup as named steps.** `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs a list of named steps in order,
   stops at the first failure and logs which one failed and why. The first is `CreateDevice`, given a
   `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16).
3. **An address needs a feature, and so does a 64-bit integer.** Step 4: without `bufferDeviceAddress` the layer
   reports every address asked for. It is a Vulkan 1.2 feature, asked for by its member, `Require` of
   `VkPhysicalDeviceVulkan12Features::bufferDeviceAddress` (the example at the top of `Devices/DeviceFeatureSet.hpp`
   shows the form); the framework then chooses only a GPU that has it, turns it on, and makes its allocator give memory
   the address flag (Lesson 37, Step 15). The shaders hold addresses as `uint64_t`, a 64-bit integer, which needs the
   Vulkan 1.0 feature `shaderInt64`: `Require` of `VkPhysicalDeviceFeatures::shaderInt64`. Drawing is on by default.
4. **A frame that draws.** The bodies are drawn by a graphics pipeline into the target, which every target allows: the
   offscreen image is made "usable as a colour attachment" (`Framework/App.hpp`, `CreateDevice`). So a frame is one
   rendering, as Lesson 64's App A draws ([Lesson 64](lesson:64#step-9), Step 9): the target from `UNDEFINED` to
   `COLOR_ATTACHMENT_OPTIMAL` (`TransitionImage`, [Lesson 26](lesson:26#step-14), Step 14), `vkCmdBeginRendering` with
   the target's `View()`, cleared when the rendering begins and kept when it ends, over its `Area()`; then
   `vkCmdEndRendering`, the target to `FinalLayout()`, one `Submit`. Step 13 changes where it draws, not this shape.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Orrery.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Orrery`.
2. `Orrery.hpp`: the class `Orrery`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides `Setup` and `ExecuteIteration`.
3. `Orrery.cpp`: in an unnamed namespace the sky's colour, `kSky`, `0x0A0E1F`. The constructor passes `"Orrery"` and a
   one-line brief to `App`.
4. `Setup`: return `RunSteps` of one step, `"device"`: a `DeviceFeatureSet`, its `Require()` of the member
   `VkPhysicalDeviceVulkan12Features::bufferDeviceAddress` and of the member `VkPhysicalDeviceFeatures::shaderInt64`,
   then `CreateDevice` given the set, moved in.
5. `ExecuteIteration`: begin the frame's command buffer for one submission; move the target from
   `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`.
6. A `VkRenderingAttachmentInfo`: the target's `View()`, `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`,
   `VK_ATTACHMENT_LOAD_OP_CLEAR`, `VK_ATTACHMENT_STORE_OP_STORE`, the clear colour `Colour::FromHex()` of `kSky`. A
   `VkRenderingInfo`: the target's `Area()`, one layer, that one colour attachment.
7. `vkCmdBeginRendering()`, then `vkCmdEndRendering()`; move the target to its `FinalLayout()`; end the command
   buffer; return what `Submit` returns.

@rules
the class `Apps::Orrery` in `Source/Orrery.hpp` and `Source/Orrery.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README names them.
`bufferDeviceAddress`, required | every address the app asks for needs it (Step 4, `VUID-vkGetBufferDeviceAddress-bufferDeviceAddress-03324`), and the framework gives memory the address flag only when it is on. Measured: without it, stage 4 stops on `VUID-vkGetBufferDeviceAddress-bufferDeviceAddress-03324`, and on `VUID-VkShaderModuleCreateInfo-pCode-08740` at each shader module, whose SPIR-V declares the `PhysicalStorageBufferAddresses` capability (Step 6, run a08).
`shaderInt64`, required | the shaders hold an address as a `uint64_t`, which SPIR-V's `Int64` capability declares, and a module that declares it needs the feature. Measured: without it, stage 4 stops on `VUID-VkShaderModuleCreateInfo-pCode-08740` at each shader module: "SPIR-V Capability Int64 was declared" (run a09).
the target to `COLOR_ATTACHMENT_OPTIMAL` before the rendering, cleared to `0A0E1F` and stored, then to `FinalLayout()`; one `Submit` | the framework starts every frame with the target in `UNDEFINED` and reads it in `FinalLayout()`; "ExecuteIteration must Submit exactly once" (`Framework/App.hpp`). "The sky is cleared" reads `(10, 14, 31)` at (20, 20).

@checks Stage 3 first looks for `Source/Shaders/orrery.frag`, which Step 10 writes: no check is read until then.

@hint
`Require` takes a pointer to a member, written with `&` before the structure's name and `::bufferDeviceAddress` after
it, and returns the set, so two can be chained. `Colour::FromHex()` gives a `Colour`; its `AsClearColor()` gives the
`VkClearColorValue` the attachment's clear value holds. The trap: `DeviceFeatureSet` cannot be copied, so call its
setters first, then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Orrery>(argc, argv)

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet
              features.Require(&VkPhysicalDeviceVulkan12Features
                                   ::bufferDeviceAddress)
                      .Require(&VkPhysicalDeviceFeatures::shaderInt64)
              return CreateDevice(move(features)) })

ExecuteIteration(frame): begin cb; target UNDEFINED -> COLOR_ATTACHMENT
    colour = { target view, COLOR_ATTACHMENT, CLEAR, STORE, kSky }
    vkCmdBeginRendering(cb, { target area, 1 layer, colour })
    vkCmdEndRendering(cb)
    target -> FinalLayout(); end; return Submit(cb)

@mine

@seen Stopped at stage 3: the spec names `Shaders/orrery.frag`, which Step 10 writes.

## Step 9 · The chain: a pool of nodes that point into it {think}

@job
`Orrery.hpp` and `Orrery.cpp` again: a second step of `Setup`, `"chain"`, which makes one host-visible buffer whose
address the shaders can use, big enough for 8 nodes of 32 bytes and 15 bytes more; asks for its address and rounds it
up to a multiple of 16, which is where the pool of nodes starts; writes the five bodies into their slots there, with
each node's `next` the address of the next body's node; and keeps the head: the sun's node's address. A buffer that
cannot be made, an address that cannot be had, or a write that fails, comes back as an error.

@idea
1. **The node, laid out for the shader.** The shaders will read a node through a `std430` reference (Step 10):
   `next` first, a 64-bit address at offset 0; four floats at 8, 12, 16 and 20; the colour, a `uint`, at 24; an unused
   `uint` at 28. A C++ struct of a `VkDeviceAddress`, four `float`s and two `uint32_t`s has the same bytes, 32 in all,
   with no padding: a `static_assert` of its size says so at compile time, as Step 3 says it must be said, since
   nothing at run time will.
2. **A buffer an address can be taken of.** `BufferBuilder` ([Lesson 15](lesson:15#step-10), Step 10) with the size,
   the usages `STORAGE_BUFFER` and `SHADER_DEVICE_ADDRESS`, and `HostVisible` memory, so that the CPU writes the nodes
   straight in; `Build` gives the buffer or an error, and `MoveInto` ([Lesson 10](lesson:10#step-35), Step 35) puts it
   in an `std::optional` member or hands the error back. Without the address usage, `DeviceAddress` refuses (Step 4).
3. **The list points into its own buffer.** A node's `next` is the address of another node of the same pool, and a
   buffer has an address only once it exists. So: make the buffer, ask `DeviceAddress()` (Lesson 15, Step 18: the
   address, or an error), and only then write the nodes. Node k of the pool is at the pool's address (idea 6) plus
   32 k.
4. **Out of order, on purpose.** Each body sits in the slot the README gives it, so the chain's order is not the pool's:
   a shader that reads the pool in order, instead of following `next`, draws the wrong bodies in the wrong places
   (Step 6). The last body's `next` is 0, the end of the chain, as a null pointer ends a list in C.
5. **The colour as the bytes the shader unpacks.** `unpackUnorm4x8` in the shader reads a `uint`'s lowest byte as red.
   `0xRRGGBB` written as it is would put blue there; the app packs each colour as the bytes red, green, blue, 255.
6. **The nodes on a multiple of 16, whatever the buffer's address.** The shaders' references say
   `buffer_reference_align = 16`: the compiler may load through them as if every node were 16-byte aligned, and it
   does. In the vertex shader's SPIR-V, the loads of `next` (byte 0 of a node) and of `phase` (byte 16) are marked
   `Aligned 16`: the compiler's word to the driver that the address is a multiple of 16 (`renders/aligned.out`).
   Making that true is the app's job. The specification says so: "If the `PhysicalStorageBuffer64` addressing model is
   enabled the pointer value of a memory access instruction must be at least as aligned as specified by the `Aligned`
   memory access operand" (`VUID-RuntimeSpirv-PhysicalStorageBuffer64-06315`, Vulkan-Docs 1.4.357). The Vulkan Guide
   puts it plainly: "The user is responsible to confirm the address they use is aligned to it" ("Buffer Device Address
   Alignment"). No rule names the number 16: it comes from the shaders' `Aligned` operands. Vulkan promises the
   buffer's own address less. The address satisfies the
   buffer's `VkMemoryRequirements::alignment` (`vkGetBufferDeviceAddress`), and for storage usage that alignment is a
   multiple of `minStorageBufferOffsetAlignment` ("Resource Memory Association"; both in the specification,
   Vulkan-Docs 1.4.357): a power of two up to 256, 16 on the course's GPU (vulkaninfo), so it may be less than 16
   elsewhere. The later Vulkan-Docs 1.4.367 loosens even that: the alignment may hold for the address less the
   buffer's offset in its memory, instead of for the address itself. So the app makes its own multiple of 16: the
   buffer is 15 bytes larger than the 8 nodes, and the pool starts at the buffer's first address that is a multiple
   of 16. That is the buffer's address plus 15, divided by 16 and times 16, in whole numbers: adding 15 carries any
   address that is not a multiple into the next 16, and the division drops what is left over. The pool starts at most
   15 bytes in, so the nodes always fit. `Write` ([Lesson 15](lesson:15#step-15), Step 15) takes an offset in the
   buffer: the pool's address less the buffer's. Every node is 32 bytes from the pool's start, so they are all on a
   multiple of 16.

@figure pool

@figure pad

@plan
1. `Orrery.hpp`: in the class, public, a struct `Node`: `next` a `VkDeviceAddress`; `orbit`, `size`, `phase`, `speed`
   floats; `colour` and `unused` `uint32_t`s. Private: `MakeChain`, the members `pool_` (an optional `Buffer`) and
   `head_` (a `VkDeviceAddress`, 0).
2. `Orrery.cpp`: in the unnamed namespace, `kSlots`, 8; `kBodies`, 5; a `static_assert` that `Node` is 32 bytes; a
   struct `Body` of the slot, orbit, size, phase, speed and colour; `kChain`, an array of the README's five bodies, in
   the chain's order; and `Packed`, which turns `0xRRGGBB` into the bytes red, green, blue, 255, red the lowest.
3. `Setup`: a second step, `"chain"`, which returns `MakeChain()`.
4. `MakeChain`: build the buffer with `BufferBuilder`: 8 nodes' bytes plus 15, the usages
   `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT` and `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT`, `MemoryUsage::HostVisible`, a
   debug name; `Build()` with `Device()` and `Allocator()`; `MoveInto()` the member `pool_`, returning a failure as it is.
5. Ask the buffer's `DeviceAddress()`, `MoveInto()` a local; on failure return it. The pool's address: that address
   plus 15, divided by 16, times 16.
6. An array of 8 nodes, all zero. For each body k of `kChain`: its `next` is the pool's address plus the next body's
   slot times 32, or 0 for the last; write its numbers and `Packed()` colour into the node at its slot.
7. `head_`: the pool's address plus the sun's slot times 32. Log at Info where the chain starts: `LogInfo()` from
   `Core/Log.hpp`, with `LogCategory()`, the app's own name, which `App` gives. Return what the
   buffer's `Write()` of the array's bytes returns, at the offset the pool's address less the buffer's.

@rules
`Node`: 32 bytes, `next` at 0, the floats at 8 to 20, `colour` at 24 | the shaders' `Node` reads those offsets (Step 10). The `static_assert` stops a build whose struct has other bytes; a field in another place would compile and read wrong, unreported (Step 3).
the pool with the usages `STORAGE_BUFFER` and `SHADER_DEVICE_ADDRESS` | Step 4, 02601; `DeviceAddress` refuses a buffer without the address usage before it asks. Measured: without the address usage, `Setup` stops at its step 2, chain: "this buffer was made without VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, so it has no device address" (run a07).
each body at its slot; `next` the address of the next body's node, the last 0 | the README's chain. The checks of the planet, the moon, the moon's moon and the last body read each where the chain, followed, puts it. Measured: each `next` the slot number instead, the shaders followed the number 2 as an address and the program crashed, exit code 139, with no message from the layer first (run a02).
the head: the pool's address plus 5 × 32 | the sun is in slot 5. Measured: the pool's own address pushed instead, the walk began at slot 0, the moon's moon: only the sky's check passed, 1 of 8 (run a03).
the colour as the bytes red, green, blue, 255 | `unpackUnorm4x8` reads the lowest byte as red. Measured: written as `0xRRGGBB` as it is, every body's red and blue changed places: 2 of 8 (run a06).
the buffer 15 bytes larger than the nodes; the pool at its first address that is a multiple of 16, and the nodes written there | the references say 16 (`buffer_reference_align`), and the compiler marks the loads of `next` and `phase` `Aligned 16` (`renders/aligned.out`). The address must be as aligned as each `Aligned` operand says (`VUID-RuntimeSpirv-PhysicalStorageBuffer64-06315`). Vulkan promises the address "the alignment requirement specified by `VkMemoryRequirements::alignment` for the buffer", and for a buffer with storage usage that alignment "must be an integer multiple of" `minStorageBufferOffsetAlignment` (the specification, `vkGetBufferDeviceAddress` and "Resource Memory Association", Vulkan-Docs 1.4.357): 16 on the course's GPU, any power of two up to 256 elsewhere. This GPU starts every such buffer on a multiple of 64. So here the pool is always 0 bytes in, and runs a23 (not rounded) and a24 (written at byte 0) both pass. The address can be forced 4 or 8 bytes past a multiple of 64: the app is told its buffer begins that much later (`renders/offset.out`). Forced, the pool lands 16 bytes past it, and the app passes 8 of 8 both times. Written at byte 0, the walk follows garbage, and the program crashes, exit code 139. Not rounded, the pool is 4 past a multiple of 16, and the app still passes, 8 of 8: this GPU read it right there. The layer's GPU-assisted validation sees it: switched on, that run stops on 06315, "The OpLoad at buffer device address 0x...c is not aligned to the instruction Aligned operand of 8" (`renders/gpuav.out`). It says so ten times: the most the layer reports of one message (Step 6). With the pool rounded, it reports nothing. The course's reference version of this app ran on an AMD RX 9070 XT before the padding (Step 18).

@checks Still stage 3: the shaders are Step 10's.

@hint
`std::as_bytes(std::span(nodes))` is the array's bytes, which `Write` takes, with the offset second. A
`VkDeviceAddress` is a `uint64_t`, so `(address + 15u) / 16u * 16u` rounds up in whole numbers. The address of slot s
is the pool's plus s times `sizeof(Node)`. Ask for the address before you fill the array, since the array holds
addresses.

@pseudo
struct Node { VkDeviceAddress next; float orbit, size, phase, speed;
              uint32_t colour, unused; }           static_assert: 32 bytes
kChain = { {5, 0, 34, 0, 0, 0xFFC94A}, ... the README's five }
Packed(rgb) = (rgb >> 16 & 0xFF) | (rgb & 0xFF00) | (rgb & 0xFF) << 16
              | 0xFF000000

MakeChain:
    pool_ = BufferBuilder: 8 x 32 + 15 bytes, STORAGE_BUFFER |
            SHADER_DEVICE_ADDRESS, HostVisible; Build   (failure: return it)
    first = pool_.DeviceAddress()                       (failure: return it)
    pool = (first + 15) / 16 * 16       the buffer's first multiple of 16
    nodes[8] = {}
    for k in 0..4:
        next = k < 4 ? pool + kChain[k + 1].slot * 32 : 0
        nodes[kChain[k].slot] = { next, kChain[k]'s numbers,
                                  Packed(kChain[k].colour), 0 }
    head_ = pool + kChain[0].slot * 32;  log it
    return pool_.Write(as_bytes(nodes), pool - first)

@mine

@seen Still stopped at stage 3. The app's log, `Output/RunApps/Orrery.log`, has the line the step writes, once Step 10
lets the app run: "the chain starts at slot 5, 160 bytes into the pool".

## Step 10 · The shaders: a walk, and a colour by address {think}

@job
`orrery.vert` and `orrery.frag`, new, in `Source/Shaders/`. The vertex shader draws body k for instance k: it casts the
pushed head address to a `Node` reference, follows `next` k times, adding each body's orbit to the centre on the way,
and places vertex v on the body's disc; it hands the fragment shader the body's node as a number. The fragment shader
makes that number a `Node` reference again and writes the colour it reads through it. No set, no binding: everything
comes by address. Nothing draws with them until Step 11, but stage 3 now reads `orrery.frag`.

@idea
1. **A reference type, declared once and used for itself.** A `buffer` block with the qualifiers `buffer_reference`,
   `std430`, `buffer_reference_align` of 16 and `readonly` makes `Node` a type whose values are addresses. Its first
   member, `next`, is itself a `Node`, so the type must be named before its block: a line that declares only the name,
   as a `buffer_reference` buffer, comes first. The members are Step 9's bytes, in order.
2. **A number, made a reference.** The push constants hold the head as a `uint64_t` (the GLSL [[extension]]
   `GL_EXT_shader_explicit_arithmetic_types_int64` gives the type). A cast to `Node`, written like a constructor, makes
   it a reference: SPIR-V's `OpConvertUToPtr`, the moment a number becomes something to follow. A reference cannot be `const`: glslang refuses
   it (Step 6).
3. **The walk.** Start at the head with the centre at the target's middle. At each node: its angle is `phase + speed ×
   time`; add `orbit` times (cos, sin) of it to the centre; if this is the instance's body, stop; otherwise follow
   `next`, and stop if it is 0. A loop of at most 8, the pool's size, so that a chain broken into a circle cannot spin
   for ever. An instance past the chain's end is put outside the clip volume.
4. **A disc from the vertex's number.** No vertex buffer: vertex v is corner v % 3 of triangle v / 3 of 48. Corner 0 is
   the centre; corners 1 and 2 are on the rim, at angles 2π × (v / 3) / 48 and 2π × (v / 3 + 1) / 48, `size` pixels out.
   A pixel becomes clip space as pixel / size × 2 − 1, the target's size pushed.
5. **The address handed on.** An output can be an integer, if it is `flat`. `uint64_t(node)` is the node's address as
   a number (`OpConvertPtrToU`); `unpackUint2x32` splits it into a `uvec2`, which the fragment shader joins again with
   `packUint2x32` and casts back. The fragment shader then reads only what it needs, the colour, from the node.

@figure handoff

@plan
1. `orrery.vert`: version 450; the [[extensions]] `GL_EXT_buffer_reference` and
   `GL_EXT_shader_explicit_arithmetic_types_int64`, each required. The name `Node` declared as a `buffer_reference`
   buffer; then its block, `buffer_reference`, `std430`, `buffer_reference_align` 16, `readonly`: `next` a `Node`,
   `orbit`, `size`, `phase`, `speed` floats, `colour` and `unused` uints.
2. The push-constant block `Push`, instance `push`: `head` a `uint64_t`, `size` a `vec2`, `time` a float, `trail` a
   uint. Outputs: location 0, `flat`, a `uvec2` `body`; location 1, a float `fade`. Constants `kMaxNodes` 8 and
   `kSegments` 48.
3. `main`: a `Node` cast from the pushed head; the centre at half the target's size. Loop i from 0 below `kMaxNodes`: add the
   node's orbit offset at its angle; if i is the instance, note it is found and stop; follow `next`; if that is 0,
   stop.
4. Not found: `gl_Position` outside the clip volume, `body` zero, return.
5. The disc's corner from `gl_VertexIndex`, as in the idea; `gl_Position` from the pixel; `body` is
   `unpackUint2x32()` of the node as a `uint64_t`; `fade` 0.
6. `orrery.frag`: the same version, [[extensions]] and `Node` declarations; inputs `body` (`flat`) and `fade`; output a
   `vec4` at location 0; the sky, `kSky`, as `vec3` of 10, 14 and 31 over 255.
7. `main`: a `Node` cast from `packUint2x32()` of `body`, not `const`; write `unpackUnorm4x8()` of its colour, mixed
   with the sky by `fade`, alpha 1.

@rules
the head pushed as a `uint64_t` and cast to `Node` in the vertex shaders | the cast is where a number becomes a reference. Declared as a `Node` in the push block instead, it would be valid too; the course pushes the number so that the cast is in your code. Stage 3 reads only the fragment shader, so no check reads the vertex shaders' cast: checked only by reading it.
the fragment shader reads the colour through the node's address, cast from the number it is handed | stage 3's one check, "The fragment shader makes the body's address a reference again", looks for `OpConvertUToPtr` in `orrery.frag`. Measured: the colour handed down from the vertex shader instead, stage 3 stops: "OpConvertUToPtr does not appear in the compiled shader" (run a04).
`next` followed; the pool not read in order | the bodies sit in the pool out of order (Step 9). Measured: the node after it in the pool taken instead, the address plus 32, the four orbiting bodies and the trails are not where the checks look: 3 of 8 (run a01).
a reference variable not `const` | glslang refuses it: "variables with reference type can't have qualifier 'const'", and stage 3 stops (run a05).
the walk stops at a `next` of 0, and after 8 nodes | the last body's `next` is 0. The bound of 8 keeps a chain made into a circle by mistake from running for ever; no check reads it, and no run here made such a chain: checked only by reading it.
the fragment shader's `body` `flat` | an integer input of a fragment shader must be `flat`: there is nothing between two addresses to interpolate. Measured: without `flat`, glslang refuses the fragment shader, "must be qualified as flat in", and stage 3 stops (run a21).

@checks

@hint
The forward declaration is one line, `layout(buffer_reference) buffer Node;`. A cast is written like a constructor:
the type, then the number in brackets. To compare a reference with 0, make it a number first: `uint64_t(node) == 0ul`. The
vertex shader's `gl_InstanceIndex` and `gl_VertexIndex` are `int`s; make them `uint`s for the arithmetic.

@pseudo
Node: forward-declared, then { Node next; float orbit, size, phase,
      speed; uint colour, unused; }  std430, align 16, readonly
push: { uint64_t head; vec2 size; float time; uint trail; }
out: flat uvec2 body (0), float fade (1)

main (vertex):
    node = Node(push.head); centre = push.size / 2; found = false
    for i in 0 .. 7:
        a = node.phase + node.speed * push.time
        centre += node.orbit * (cos a, sin a)
        if i == instance: found = true; break
        node = node.next; if uint64_t(node) == 0: break
    if not found: position outside, body = 0, fade = 0; return
    t = vertex / 3; c = vertex % 3; p = centre
    if c != 0: p += node.size * (cos, sin)(2 pi (t + c - 1) / 48)
    gl_Position = (p / push.size * 2 - 1, 0, 1)
    body = unpackUint2x32(uint64_t(node)); fade = 0

main (fragment):
    node = Node(packUint2x32(body))
    target = (mix(unpackUnorm4x8(node.colour).rgb, kSky, fade), 1)

@mine

@seen The app runs: stage 3 finds the cast in `orrery.frag`, and the picture is the sky alone, since nothing draws with the shaders yet. One check of eight passes, the sky's.

## Step 11 · The bodies drawn: a pipeline with a push-constant range {think}

@job
`Orrery.hpp` and `Orrery.cpp` again: a third step of `Setup`, `"pipelines"`, which builds the bodies' graphics pipeline
from the two shaders, with one push-constant range and no descriptor set layout; and, in each frame's rendering, the
pipeline bound, the viewport set, the 24 bytes pushed, and one draw of 5 [[instances]] of 144 vertices. The app gains the
`Push` struct, and the trail's length as a member, 720, which Step 12 makes an option.

@idea
1. **The push constants, laid out as the shader's block.** `uint64_t head` at 0, `vec2 size` at 8, `float time` at 16,
   `uint trail` at 20: 24 bytes. In C++, a `VkDeviceAddress`, two floats, a float and a `uint32_t` in that order have
   the same offsets; a `static_assert` of 24 says the size. Step 2 measured an address pushed where the shader does not
   read it: a crash. Step 6 measures it again here.
2. **A range in the pipeline's [[layout]].** A pipeline may be pushed only the bytes its [[layout]] has a range for,
   for the stages the range names: `AddPushConstantRange` ([Lesson 21](lesson:21#step-20), Step 20) adds one, the
   vertex stage, offset 0, 24 bytes. No `AddDescriptorSetLayout` at all: a [[layout]] of no sets is a valid [[layout]].
3. **The pipeline.** `GraphicsPipelineBuilder` (Lesson 21): the two shaders, the target's format as the colour format,
   culling off (the disc's triangles are wound the way the angles grow, which the default culls: Step 6, run a20), the range; `Build` gives the
   pipeline or an error. Triangle lists are its default topology.
4. **The draw.** Bind the pipeline; `SetViewportAndScissor` (Lesson 37, Step 12) covers the target; push the head, the
   target's size, the frame's `Index()` as the time, and the trail's length with `vkCmdPushConstants`, the vertex stage,
   offset 0; then `vkCmdDraw` of 3 × 48 vertices and 5 [[instances]]. [[Instances]] are drawn in order, so each body lands over
   the one before.

@plan
1. `Orrery.hpp`: a public struct `Push`: `head` a `VkDeviceAddress`, `size` two floats, `time` a float, `trail` a
   `uint32_t`. Private: `MakePipelines`; `trail_`, a `uint32_t` of 720; `bodies_`, an optional `Pipeline`.
2. `Orrery.cpp`: `kSegments`, 48, in the unnamed namespace; a `static_assert` that `Push` is 24 bytes. `Setup`: a third
   step, `"pipelines"`, returning `MakePipelines()`.
3. `MakePipelines`: a `GraphicsPipelineBuilder` with `AddShader()` of `ShaderPath()` of `"Shaders/orrery.vert"` and of
   `"Shaders/orrery.frag"`, `SetColorFormat()` of `TargetFormat()`, `SetCullMode()` of `CullMode::None`,
   `AddPushConstantRange()` of `VK_SHADER_STAGE_VERTEX_BIT`, offset 0, the size of `Push`; `Build()` with the device,
   `MoveInto()` `bodies_`, and return that.
4. `ExecuteIteration`, inside the rendering: `SetViewportAndScissor()` of the frame; a `Push` of the head, the target's
   width and height as floats, the frame's `Index()` as a float, and `trail_`.
5. Bind `bodies_`; `vkCmdPushConstants()` with its `Layout()`, `VK_SHADER_STAGE_VERTEX_BIT`, offset 0, the size of
   `Push` and the push's address; `vkCmdDraw()` of 3 times `kSegments` vertices, `kBodies` [[instances]], from 0 and 0.

@rules
`Push`: the head at 0, the size at 8, the time at 16, the trail at 20; 24 bytes | the shader's `Push` block, `std430` for push constants: a `uint64_t` at 0, a `vec2` at 8, floats and uints after. Measured: the size first and the head after it in C++, the shaders followed the size's bytes as an address and the program crashed, exit code 139 (run a10), as Step 2's did.
one push-constant range: the vertex stage, offset 0, 24 bytes | the shaders read 24 bytes, at the vertex stage. Measured, each at stage 4: without the range, `VUID-VkGraphicsPipelineCreateInfo-layout-07987` at the pipeline and `VUID-vkCmdPushConstants-offset-01795` at the pushes (run a12); the range and the push for the fragment stage, 07987 (run a13); a range of 8 bytes, `VUID-VkGraphicsPipelineCreateInfo-layout-10069` (in the 1.4.357 registry, not in 1.3.275's) and 01795 at the pushes (run a14).
the time pushed: the frame's index | the checks read frame 59, where each body is at time 59. Measured: the time pushed as 0, the bodies are where they were at time 0: 4 of 8 (run a11).
no descriptor set layout | nothing in the app is reached through a set: the topic of the lesson. A set layout added and never bound would change no pixel: checked only by reading it.
culling off | the builder's default culls back faces, a front face being counter-clockwise (`GraphicsPipelineDesc`: "back faces culled, counter-clockwise"), and the disc's triangles, their corners in the order the angles grow, are back faces to it. Measured: with the builder's default culling, the discs are not drawn, only the trails: 2 of 8 (run a20).

@checks

@hint
`vkCmdPushConstants(cb, layout, stages, offset, size, pointer)`: the pipeline's `Layout()`, and `&push`. The target's
width and height are `TargetWidth()` and `TargetHeight()`, `uint32_t`s: cast each to `float` for the push.

@pseudo
struct Push { VkDeviceAddress head; float size[2]; float time;
              uint32_t trail; }                    static_assert: 24 bytes
MakePipelines:
    return GraphicsPipelineBuilder: AddShader(orrery.vert),
        AddShader(orrery.frag), SetColorFormat(TargetFormat()),
        SetCullMode(None), AddPushConstantRange(VERTEX, 0, sizeof(Push))
        Build(Device()).MoveInto(bodies_)

ExecuteIteration, inside the rendering:
    frame.SetViewportAndScissor(cb)
    push = { head_, {width, height}, float(frame.Index()), trail_ }
    bodies_.Bind(cb)
    vkCmdPushConstants(cb, bodies_.Layout(), VERTEX, 0, sizeof(Push),
                       &push)
    vkCmdDraw(cb, 3 * 48, 5, 0, 0)

@mine

@seen The five bodies, each where the chain puts it at time 59: six of eight. The trails are Step 12's, and the rim, at one sample a pixel, is all sun or all sky.

## Step 12 · The trails: the same walk at earlier times {think}

@job
A third shader, `trail.vert`, and a second pipeline that draws it: for each orbiting body, a line strip of `--trail`
points, point j where the body was j frames ago, its colour fading into the sky. The app gains its one option,
`--trail`. The trails are drawn before the bodies, so the bodies cover them.

@idea
1. **The walk, for another time.** A trail's vertex j walks the chain exactly as Step 10's vertex shader does, to body
   `gl_InstanceIndex`, but at time `push.time − j`: the place the body had j frames ago. It is the same chain, followed
   again: the CPU wrote it once, and every vertex of every trail reads it.
2. **One draw, four strips.** A line strip of `trail` vertices; 4 [[instances]], starting at [[instance]] 1, the planet: each
   instance is a strip of its own. The sun never [[moves]], and has no trail.
3. **Fading by the same colour.** The vertex hands on the body's node, as Step 10's does, and the fade j / trail; the
   fragment shader is Step 10's, unchanged: the colour, mixed towards the sky by the fade.
4. **An option.** `AddOption` (`Framework/App.hpp`), in the constructor, ties `--trail` to `trail_`: the framework
   writes the parsed value into it before `Setup`, and 720 is the default.

@plan
1. `trail.vert`: Step 10's version, [[extensions]], `Node`, `Push`, outputs and `kMaxNodes`. In `main`: `ago`, the vertex's
   index as a float; `time`, the pushed time less `ago`; the same walk to body `gl_InstanceIndex` at `time`.
2. Not found: outside the clip volume, as Step 10's. Found: `gl_Position` from the centre; `body` the node as a
   `uvec2`; `fade` is `ago` over the pushed trail, as a float.
3. `Orrery.hpp`: `trails_`, an optional `Pipeline`. The constructor: `AddOption()` of `"trail"`, a help sentence, and
   `trail_`.
4. `MakePipelines`, first: a `GraphicsPipelineBuilder` of `"Shaders/trail.vert"` and `"Shaders/orrery.frag"`,
   `SetTopology()` of `VK_PRIMITIVE_TOPOLOGY_LINE_STRIP`, the target's colour format, the same push-constant range;
   `Build()`, `MoveInto()` `trails_`, returning a failure. Then the bodies' pipeline, as before.
5. `ExecuteIteration`, after the push is made and before the bodies: bind `trails_`, push the same 24 bytes with its
   `Layout()`, and `vkCmdDraw()` of `trail_` vertices, `kBodies` less 1 [[instances]], first vertex 0, first instance 1.

@rules
the trails before the bodies, in the same rendering | a later draw covers an earlier one where they meet: the bodies stay whole. No check reads a pixel where a trail crosses a body: checked only by reading it.
vertex j at the time less j; [[instances]] 1 to 4 | "The trails show where the bodies were" reads a box the moons' loops cross. Measured: every point at the frame's own time, each trail is a point under its body and the box is the sky, 0.0719 (run a19); the [[instances]] from 0, the sun's trail (a point) is drawn and the last body's is not, 0.0995, just under 0.10 (run a18).
the push made again after the trail pipeline is bound, with the bodies' | each pipeline has a [[layout]] of its own; push constants pushed with one [[layout]] are kept for another only if the two are compatible for push constants, which these are (the same one range). Pushing with each is the rule that needs no such reasoning. Checked only by reading it.

@checks

@hint
`vkCmdDraw(cb, vertexCount, instanceCount, firstVertex, firstInstance)`: `gl_InstanceIndex` counts from
`firstInstance`, so the planet's strip is instance 1. The fade is `ago / float(push.trail)`.

@pseudo
trail.vert main:
    ago = float(gl_VertexIndex); time = push.time - ago
    the walk of Step 10 to body gl_InstanceIndex, with time
    if not found: outside, body = 0, fade = 0; return
    gl_Position = (centre / push.size * 2 - 1, 0, 1)
    body = unpackUint2x32(uint64_t(node)); fade = ago / float(push.trail)

Orrery(): AddOption("trail", "How many frames ...", trail_)
MakePipelines, first:
    GraphicsPipelineBuilder: trail.vert, orrery.frag, LINE_STRIP,
        the colour format, the same range; Build; MoveInto(trails_)
ExecuteIteration, before the bodies:
    trails_.Bind(cb); vkCmdPushConstants(... trails_.Layout() ...)
    vkCmdDraw(cb, trail_, 4, 0, 1)

@mine

@seen The trails loop round the bodies: seven of eight. Only the rim is left.

## Step 13 · Four samples a pixel, resolved {think}

@job
The last step of App A: a fourth step of `Setup`, `"samples"`, which chooses 4 samples a pixel for the target's format
(refusing a GPU that cannot, `NotSupported`) and makes an image of 4 samples the target's size; both pipelines made
for 4 samples; and each frame's rendering draws into that image, cleared to the sky, and resolves it into the target
when it ends.

@idea
1. **Why.** At one sample a pixel, a pixel on a disc's rim is all body or all sky: a staircase. At four, each pixel's
   samples are covered or not one by one, and the resolve averages them ([Lesson 45](lesson:45#step-1), Steps 1 and 5).
2. **Ask before relying on 4.** `ChooseSampleCount` ([Lesson 45](lesson:45#step-13), Step 13) gives the highest count,
   at most the one asked for, that every attachment format can be drawn with; anything but 4 here is refused, since the
   checks expect 4.
3. **An image of samples.** `ImageBuilder` (Lesson 26) with the target's size and format, `SetSamples` of 4, usage
   colour attachment and transient (its samples are never read after the resolve). The target itself cannot hold
   samples: it is the swapchain's image, or the offscreen one, of one sample.
4. **The pipelines must say so.** A pipeline draws into attachments of the sample count it was made for:
   `SetSampleCount` on both builders.
5. **The resolve, as part of the rendering.** `MakeResolvingColorAttachment` ([Lesson 45](lesson:45#step-15), Step 15)
   gives the attachment that draws into the samples image, cleared first, and resolves it by averaging into another
   view when the rendering ends: the target's `View()`. Both are in `COLOR_ATTACHMENT_OPTIMAL`, so the samples image
   is [[moved]] there from `UNDEFINED` too, each frame (its contents are not kept: the clear replaces them).

@plan
1. `Orrery.hpp`: private `MakeSamples`; members `samples_`, a `VkSampleCountFlagBits` of `VK_SAMPLE_COUNT_1_BIT`, and
   `samplesImage_`, an optional `Image`.
2. `Setup`: a step `"samples"`, between the chain and the pipelines, returning `MakeSamples()`.
3. `MakeSamples`: an array of one format, `TargetFormat()`; `ChooseSampleCount()` of the device's `PhysicalHandle()`,
   that array and `VK_SAMPLE_COUNT_4_BIT`, `MoveInto()` `samples_`, returning a failure. If it is not 4, return
   `Failed` with `ErrorCode::NotSupported`.
4. Return an `ImageBuilder` of the target's width and height, its format, `SetSamples()` of `samples_`, the usages
   `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT` and `VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT`, a debug name; `Build()`,
   `MoveInto()` `samplesImage_`.
5. `MakePipelines`: `SetSampleCount()` of `samples_` in both builders.
6. `ExecuteIteration`: move the samples image and the target from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`; the colour attachment is now `MakeResolvingColorAttachment()` of the
   samples image's `View()`, the target's `View()` and the sky as the clear colour. The rest of the frame is unchanged.

@rules
4 samples, chosen with `ChooseSampleCount`, or `NotSupported` | "Edges are smoothed: four samples a pixel, resolved" reads (222, 250), on the sun's rim: two samples in the sun, two in the sky. Measured: drawn straight into the target with one sample, (222, 250) is the sky, (10, 14, 31): 7 of 8 (run a15).
both pipelines made for 4 samples | the pipeline's sample count must be the attachment's. Measured: the pipelines made for 1, stage 4 stops on `VUID-vkCmdDraw-multisampledRenderToSingleSampled-07285` at the draws (run a16).
the samples resolved into the target, averaged | the target is what the framework captures, and the samples image is not. Measured: resolve mode `NONE`, nothing writes the target, and here it was black: 0 of 8 (run a17).

@checks

@hint
`ChooseSampleCount` takes a `std::span` of formats: a `std::array<VkFormat, 1>` converts to one. The samples image's
`Handle()` is what `TransitionImage` takes, and its `View()` what the attachment takes.

@pseudo
MakeSamples:
    formats = { TargetFormat() }
    samples_ = ChooseSampleCount(Device().PhysicalHandle(), formats, 4)
                                                   (failure: return it)
    if samples_ != 4: return Failed(NotSupported, "...")
    return ImageBuilder: target's size and format, SetSamples(samples_),
        COLOR_ATTACHMENT | TRANSIENT_ATTACHMENT; Build
        .MoveInto(samplesImage_)
MakePipelines: SetSampleCount(samples_) in both builders
ExecuteIteration:
    samplesImage_ and target: UNDEFINED -> COLOR_ATTACHMENT
    colour = MakeResolvingColorAttachment(samplesImage_.View(),
                 frame.Target().View(), kSky as a clear colour)

@mine

@seen Every check passes: the orrery of frame 59, smooth-rimmed, with the trails of the last 720 frames.

## Step 14 · App B: the app, a device for points and addresses, and the bowl {think}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Soup.hpp` and `Soup.cpp`, the class
`Apps::Soup`. `Setup` makes the device with a queue family that can also dispatch compute work and the
`bufferDeviceAddress` and `shaderInt64` features, required. Each frame is, for now, one rendering that clears the target
to the bowl, `10242A`, and draws nothing.

@idea
1. **As App A began.** The class, `main`, `RunSteps` and a `"device"` step (Step 8), the frame one rendering that
   clears the target.
2. **Compute as well as drawing.** The particles are [[moved]] by a compute shader (Step 16), so the set also asks for
   `ComputeOperations()`: a queue family that can dispatch compute work as well as draw. The addresses and the 64-bit
   integers need the same two features as App A's (Step 8).

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Soup.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Soup`.
2. `Soup.hpp`: the class `Soup`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a constructor
   and the two overrides.
3. `Soup.cpp`: `kBowl`, `0x10242A`, in an unnamed namespace. The constructor passes `"Soup"` and a one-line brief.
4. `Setup`: `RunSteps` of one step, `"device"`: a `DeviceFeatureSet`, its `ComputeOperations()`, its `Require()` of
   `VkPhysicalDeviceVulkan12Features::bufferDeviceAddress` and of `VkPhysicalDeviceFeatures::shaderInt64`; then
   `CreateDevice` given the set, moved in.
5. `ExecuteIteration`: Step 8's frame, with `kBowl` as the clear colour.

@rules
the class `Apps::Soup` in `Source/Soup.hpp` and `Source/Soup.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program, and the README names them.
`ComputeOperations()`, `bufferDeviceAddress` and `shaderInt64`, required | the compute shader of Step 16; Step 8's two reasons, measured in App A (Step 6, runs a08 and a09).
the target cleared to `10242A`, left in `FinalLayout()`, one `Submit` | "The bowl is cleared" reads `(16, 36, 42)` at (256, 256), the middle of the bowl, where no particle goes.

@checks Stage 3 first looks for `Source/Shaders/soup.comp`, which Step 16 writes.

@hint
Step 8's files are the shape: the class, the device step, the frame. `ComputeOperations()` returns the set, like
`Require()`.

@pseudo
main(argc, argv): return Run<Apps::Soup>(argc, argv)

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet; features.ComputeOperations()
              features.Require(bufferDeviceAddress).Require(shaderInt64)
              return CreateDevice(move(features)) })

ExecuteIteration(frame): Step 8's frame, cleared to kBowl

@mine

@seen Stopped at stage 3: the spec names `Shaders/soup.comp`, which Step 16 writes.

## Step 15 · The soup: one buffer, three arrays, three addresses {think}

@job
A second step of `Setup`, `"soup"`: one host-visible buffer whose address the shaders can use, of 131072 bytes and
15 more; the soup starts at its first address that is a multiple of 16, as Step 9's pool does, and holds the
positions at time 0 in its first array and every particle's colour in its third; and the three addresses, each where
an array starts. A buffer that cannot be made, a write or an address that fails, comes back as an error.

@idea
1. **Three arrays, one soup, back to back.** Counted from the soup's start: positions 0, 4096 `vec2`s, 8 bytes each,
   32768 bytes from 0; positions 1, the same, from 32768; colours, 4096 `vec4`s, 16 bytes each, from 65536. `std430` gives an array of
   `vec2` a stride of 8 and of `vec4` 16, as C++ `float`s written 2 and 4 at a time lay them out (Step 3: the stride is
   the shader's word against the CPU's, and these agree).
2. **An address is a place, so an address plus an offset is another.** A shader that reads through an address reads
   from that byte on. The soup's address (idea 4) is the start of positions 0; plus 32768 is the start of positions 1;
   plus 65536 the colours. Three numbers, one buffer, no descriptors: the colours need no buffer of their own to be read
   apart from the positions.
3. **Time 0, written by the CPU.** Each strand's particles all start at its head's place at time 0: `Head` (the
   README's formula, the same arithmetic as the shader's in Step 16). The colours: strand s's colour, s % 8 of the
   README's eight, as numbers from 0 to 1 (`Colour::FromHex`: each 8-bit value over 255, no sRGB decoding), dimmed along
   the strand by 1 − 0.75 j / 63. `Write`
   ([Lesson 15](lesson:15#step-15), Step 15) takes bytes and an offset in the buffer: positions at the soup's
   offset, colours at the soup's offset plus 65536. Positions 1 is written by the GPU, in frame 0.
4. **Multiples of 16, as Step 9 makes them.** The shaders' references say 16, so the soup starts at the buffer's first
   address that is a multiple of 16: the buffer's address plus 15, divided by 16 and times 16, in whole numbers, which
   the 15 spare bytes leave room for. Its offset in the buffer, the soup's address less the buffer's, is where the
   writes go. 32768 and 65536 are multiples of 16, so the other two addresses are too. The compiler used here marks
   these shaders' loads and stores `Aligned 8` and `Aligned 4` only (`renders/aligned.out`): less than the 16
   declared. So, with this compiler, 8 would do. The app still rounds to 16, the number the shaders declare: another
   compiler may mark the same loads `Aligned 16`, and Vulkan promises the buffer's own address not even 8 (Step 9).

@figure soup

@plan
1. `Soup.hpp`: private `MakeSoup`; members `soup_` (an optional `Buffer`), `positions_` (an array of two
   `VkDeviceAddress`es) and `colours_` (a `VkDeviceAddress`, 0).
2. `Soup.cpp`, unnamed namespace: `kStrands` and `kLength`, 64 each; `kParticles`, their product; `kPositionBytes`,
   `kParticles` times 8; `kColourOffset`, twice that; `kSoupBytes`, that plus `kParticles` times 16; `kPalette`, the
   README's eight colours; and `Head`, which writes strand s's head's x and y at time t, in floats.
3. `Setup`: a second step, `"soup"`, returning `MakeSoup()`.
4. `MakeSoup`: build the buffer with `BufferBuilder`: `kSoupBytes` plus 15, the usages
   `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT` and `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT`, `MemoryUsage::HostVisible`, a
   name; `Build()` with `Device()` and `Allocator()`; `MoveInto()` `soup_`.
5. Two vectors of floats: the start, 2 for each particle; the colours, 4 for each. For each strand s and particle j:
   index s times 64 plus j; its start from `Head()` at time 0; its colour, the palette's s % 8 from `FromHex()`, each of
   red, green and blue times the dimming, alpha 1.
6. `DeviceAddress()` of the buffer into a local, returning a failure; the soup's address, `base`: it plus 15, divided
   by 16, times 16; the soup's offset in the buffer: `base` less the buffer's address.
7. `Write()` the start's bytes at the soup's offset, then the colours' bytes at the soup's offset plus
   `kColourOffset`; return any failure. `positions_` is `base` and `base` plus `kPositionBytes`; `colours_` `base`
   plus `kColourOffset`. Log the [[layout]] at Info, as Step 9 logs (`LogCategory()`,
   `Core/Log.hpp`); return `Ok()`.

@rules
positions 0 at byte 0, positions 1 at 32768, colours at 65536; a position 8 bytes, a colour 16 | the shaders' `vec2` and `vec4` arrays, `std430`. Measured: the colours written as 3 floats each, 12 bytes, and read as `vec4`s of 16, every colour but the first comes from the wrong bytes, as Step 3 found for `vec3`: 2 of 7 (run b02).
the colours' address: the soup's plus 65536 | "Each particle's colour comes through the colours' address" reads particle 148's colour at (144, 396). Measured: the soup's own address pushed for the colours, the shader read positions as colours, numbers far above 1, and every particle the checks read was white: 2 of 7 (run b01).
the buffer with the usages `STORAGE_BUFFER` and `SHADER_DEVICE_ADDRESS` | Step 4, 02601. Measured: without it, `Setup` stops at its step 2, soup (run b05).
the buffer 15 bytes larger than the soup; the soup at its first address that is a multiple of 16, and written there | Step 9's rule: the references declare 16, and Vulkan promises the buffer's own address less. Here the soup is always 0 bytes in, so runs b16 (not rounded) and b17 (written from byte 0) both pass. Forced 4 and then 8 bytes past a multiple of 64, the soup lands 16 bytes past it, and the app passes 7 of 7 both times (`renders/offset.out`). Written from byte 0, every particle the checks read has the wrong position or colour: 2 of 7. Not rounded, the soup is 4 past a multiple of 16, and the app still passes, 7 of 7: this GPU read it right there. The layer's GPU-assisted validation sees it: switched on, that run stops on `VUID-RuntimeSpirv-PhysicalStorageBuffer64-06315`, at loads and stores whose `Aligned` operand is 8 (`renders/gpuav.out`). The layer reports it ten times, the most it reports of one message (Step 6). Not rounded but 8 past a multiple of 64, it reports nothing: these shaders, as compiled here, ask for 8. The course's reference version of this app ran on an AMD RX 9070 XT before the padding (Step 18).
the colours as `vec4`s of the 8-bit values over 255, alpha 1 | the target is `UNORM`, so the colour written is stored as it is: F9F871 dimmed for particle 148 is (190, 189, 86), which "Each particle's colour comes through the colours' address" reads. No run made this mistake alone (run b02 is the stride, 12 bytes): checked only by reading it.

@checks Still stage 3.

@hint
`soup_->Write(std::as_bytes(std::span(colours)), at + kColourOffset)`, with `at` the soup's offset in the buffer.
`Colour::FromHex()` gives `r`, `g`, `b` floats from 0 to 1. Ask for the address before the writes: their offset
depends on it. The vector of start positions is already called `start`: give the buffer's address another name.

@pseudo
MakeSoup:
    soup_ = BufferBuilder: kSoupBytes (131072) + 15, STORAGE_BUFFER |
            SHADER_DEVICE_ADDRESS, HostVisible; Build  (failure: return it)
    start[2 * 4096], colours[4 * 4096]
    for s in 0..63, j in 0..63:   i = 64 s + j
        Head(s, 0, start[2i], start[2i + 1])
        c = FromHex(kPalette[s % 8]); dim = 1 - 0.75 j / 63
        colours[4i .. 4i + 3] = c.r dim, c.g dim, c.b dim, 1
    first = soup_.DeviceAddress()                       (failure: return it)
    base = (first + 15) / 16 * 16       the buffer's first multiple of 16
    at = base - first                   the soup's offset in the buffer
    soup_.Write(bytes of start, at)                     (failure: return it)
    soup_.Write(bytes of colours, at + 65536)           (failure: return it)
    positions_ = { base, base + 32768 }; colours_ = base + 65536
    log the layout; return Ok()

@mine

@seen Still stage 3.

## Step 16 · The particles moved: a compute shader, two addresses, a ring {think}

@job
`soup.comp`, new: one invocation a particle, reading the positions of the frame before through one pushed address and
writing the new ones through another. In the app: a third step of `Setup`, `"move"`, which checks `--follow` (above 0
and at most 1, or `InvalidArgument`) and builds the compute pipeline with one push-constant range; and each frame, the
ring picks which array is read and which written, and the shader is dispatched over the 4096 particles. Nothing is
drawn yet.

@idea
1. **A reference to an array.** A `buffer` block with the qualifiers `buffer_reference`, `std430` and
   `buffer_reference_align` of 16, holding one unsized array of `vec2`, `p`: a value of `Positions` is an address, and
   element i of `p` the `vec2` 8 i bytes on from it. Not `readonly`: the same type is written through.
2. **Two numbers, two references.** The push constants hold the read and written addresses as `uint64_t`s; the shader
   casts each to `Positions`. Stage 3's check looks for that cast, `OpConvertUToPtr`, in this shader.
3. **A head, and a follower.** Invocation i is particle j = i % 64 of strand i / 64. A head goes to `Head(strand,
   time)`, the README's path, which the shader works out as the CPU did in Step 15. Any other particle goes `follow` of
   the way from where it was towards where particle i − 1 was: `mix` of the two, both read from the frame before.
4. **Why two arrays.** Particle i reads particle i − 1. If the frame wrote into the array it reads, particle i might read
   i − 1's new place or its old one, depending on which invocation ran first, and Vulkan promises no order. Reading one
   array and writing the other, every read is of the frame before. That is Lesson 37's ring: `FrameRing` of 2
   ([Lesson 37](lesson:37#step-8), Step 8), `SlotFor(f)` the array frame f reads, `SlotFor(f + 1)` the one it writes,
   which frame f + 1 then reads. With addresses, the ring picks a number to push, not a set to bind.
5. **One frame, one step of time.** Frame f reads the positions of time f and writes those of time f + 1: the time
   pushed is the frame's `Index()` plus 1. Frame 0 reads positions 0, which Step 15 wrote.
6. **The dispatch.** 4096 invocations in groups of 64: `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) gives 64
   groups. The shader still returns for an invocation past the last particle, so that a size not a multiple of 64 would
   be safe.

@figure ring

@plan
1. `soup.comp`: version 450; the two [[extensions]], required; local size 64 along x. `Positions`: a `buffer_reference`,
   `std430`, `buffer_reference_align` 16 buffer of a `vec2` array `p`.
2. The push-constant block `Move`, instance `move`: `read` and `written` `uint64_t`s, `time` and `follow` floats.
   Constants `kStrands` and `kLength`, 64; `Head()` of a strand and a time: the README's formula, in floats.
3. `main`: i, the global invocation's x; return if it is at least 4096. `read` and `written`: `Positions` cast from
   the two numbers. j is i % 64. If j is 0, write `Head()` of i / 64 and the time as element i of `written`;
   otherwise write `mix()` of element i of `read`, element i − 1 of `read`, and the follow.
4. `Soup.hpp`: a public struct `Move` of `read` and `written` `VkDeviceAddress`es and `time` and `follow` floats.
   Private: `MakeMove`; `follow_`, 0.5; `ring_`, a `FrameRing` of 2; `move_`, an optional `Pipeline`; `groups_`, a
   `DispatchSize`.
5. `Soup.cpp`: `kGroup`, 64; a `static_assert` that `Move` is 24 bytes. The constructor: `AddOption()` of `"follow"`.
   `Setup`: a third step, `"move"`, returning `MakeMove()`.
6. `MakeMove`: if `follow_` is not above 0 and at most 1, return `Failed` with `ErrorCode::InvalidArgument`.
   `groups_` is `DispatchFor()` of 4096 by 1 by 1 in groups of 64. Return a `ComputePipelineBuilder` of
   `ShaderPath()` of `"Shaders/soup.comp"`, `AddPushConstantRange()` of `VK_SHADER_STAGE_COMPUTE_BIT`, 0, the size of
   `Move`; `Build()`, `MoveInto()` `move_`.
7. `ExecuteIteration`, before the target's barrier: `read`, `positions_` at the ring's `SlotFor()` of the frame's
   `Index()`; `written`, at `SlotFor()` of the index plus 1. A `Move` of the two, the index plus 1 as a float, and
   `follow_`. Bind `move_`, `vkCmdPushConstants()` with its `Layout()` and the compute stage, `vkCmdDispatch()` of
   `groups_`.

@rules
`read` and `written` pushed as `uint64_t`s and cast to `Positions` in the shader | stage 3's check, "The positions' addresses are numbers, made references", looks for `OpConvertUToPtr` in `soup.comp`. Measured: the push block holding two `Positions` references instead, the shader is right, but has no cast: stage 3 stops (run b03).
frame f reads `SlotFor(f)` and writes `SlotFor(f + 1)`, a ring of 2 | "Each particle follows the one ahead as it was the frame before" reads particle 104 (strand 1, j = 40) at (213, 435). Measured: the frame writing the array it reads, 5 of 7 (run b06); a ring of 1, 4 of 7 (run b07). Each was the same in a second run (Step 6).
the time pushed: the frame's index plus 1 | frame 149 writes, and draws, time 150, where the checks of the heads look. Measured: the index itself pushed, every head is where it was at time 149, a frame behind: 2 of 7 (run b04).
`--follow` above 0 and at most 1, or `InvalidArgument` | the README's rule: a follow of 0 never [[moves]] a body, and above 1 overshoots. Measured: `--follow 2` and `--follow 0` each stop `Setup` at its step 3, move (`renders/options.out`, written by `renders/options.sh`).
`Move`: `read` at 0, `written` at 8, `time` at 16, `follow` at 20; 24 bytes; the range for the compute stage | the shader's `Move` block, `std430`. No run here [[moved]] a member or the range: checked only by reading it (App A's runs a10 and a12 to a14 show what such mistakes do).

@checks

@hint
`Positions read = Positions(move.read);` is the cast; a reference is not `const`. `mix(a, b, t)` is a + (b − a) t
for each component. `ring_.SlotFor(frame.Index() + 1u)` is the array written.

@pseudo
soup.comp:
    Positions: buffer_reference, std430, align 16 { vec2 p[]; }
    push Move { uint64_t read; uint64_t written; float time, follow; }
    main: i = global x; if i >= 4096: return
        read = Positions(move.read); written = Positions(move.written)
        if i % 64 == 0: written.p[i] = Head(i / 64, move.time)
        else: written.p[i] = mix(read.p[i], read.p[i - 1], move.follow)

MakeMove:
    if not (0 < follow_ <= 1): return Failed(InvalidArgument, "...")
    groups_ = DispatchFor({4096, 1, 1}, {64, 1, 1})
    return ComputePipelineBuilder: SetShader(soup.comp),
        AddPushConstantRange(COMPUTE, 0, sizeof(Move)); Build; MoveInto
ExecuteIteration, first:
    read = positions_[ring_.SlotFor(f)]
    written = positions_[ring_.SlotFor(f + 1)]
    move_.Bind(cb); push { read, written, f + 1, follow_ }
    vkCmdDispatch(cb, groups_)

@mine

@seen The app runs and the shader [[moves]] the soup every frame, but nothing draws it: the bowl alone. Two of seven pass, the bowl's and the round head's, whose corner is the bowl too.

## Step 17 · The points: two addresses into one buffer {think}

@job
`soup.vert` and `soup.frag`, new, and their pipeline, `"draw"`, the last step of `Setup`; the device gains the
`largePoints` feature. Each frame, after the dispatch: a barrier from the compute shader's writes to the vertex shader's
reads, then in the rendering one draw of 4096 points, pushed the positions the frame wrote and the colours. Vertex v
draws particle (v % 64) × 64 + 63 − v / 64, a round point 9 pixels across for a head and 4 for the rest.

@idea
1. **Two references, two types.** `Positions` (`vec2 p[]`) and `Colours` (`vec4 c[]`), both `readonly` here. The push
   constants hold both addresses; each is cast to its type. The positions' address is the array the frame wrote; the
   colours', the buffer's plus 65536 (Step 15).
2. **Heads last.** Particles drawn later cover earlier ones. Vertex v takes j = 63 − v / 64 and strand v % 64: every
   strand's last particle first, then the next to last of every strand, and so on, the 64 heads at the end. No body
   covers a head.
3. **A point's size.** A point list draws each vertex as a square `gl_PointSize` pixels across, a pixel covered when
   its middle is inside ([Lesson 23](lesson:23#step-1), Step 1). The vertex shader must write it: a point list without
   it is an invalid pipeline unless the `maintenance5` feature is on, which this app does not turn on (Lesson 23,
   Step 1). A size other than 1 needs `largePoints`: without it, only 1 is
   promised (Lesson 23, Step 1). Heads 9, the rest 4.
4. **Round.** `gl_PointCoord` is where in its square a fragment is, 0 to 1 each way
   ([Lesson 23](lesson:23#step-2), Step 2): discarding where `length(gl_PointCoord − 0.5) > 0.5` draws a disc.
5. **A barrier inside the frame.** The compute shader writes the positions; the vertex shader reads them. Without a
   barrier between, Vulkan lets the two overlap: `RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25) from the compute stage's storage
   writes to the vertex stage's storage reads. What the validation layer says of it, when the accesses are by address,
   Step 6 measures.

@plan
1. `soup.vert`: version 450, the two [[extensions]]; `Positions` and `Colours`, `buffer_reference`, `std430`,
   `buffer_reference_align` 16, `readonly`; the push-constant block `Draw`, instance `draw`: `positions` and `colours`
   `uint64_t`s, `size` a `vec2`; output location 0, a `vec3` `colour`.
2. `main`: v from `gl_VertexIndex`; j is 63 less v / 64; i is v % 64 times 64 plus j. Cast both addresses. Position:
   element i of `positions` over the size, times 2, less 1, z 0, w 1. `gl_PointSize`: 9.0 when j is 0, else 4.0.
   `colour`: the red, green and blue of element i of `colours`.
3. `soup.frag`: input `colour`; output a `vec4`. If the length of `gl_PointCoord` less 0.5 is above 0.5, `discard`;
   otherwise the colour, alpha 1.
4. `Soup.hpp`: a public struct `Draw`: `positions` and `colours` `VkDeviceAddress`es, `size` two floats. Private:
   `MakeDraw`; `draw_`, an optional `Pipeline`.
5. `Soup.cpp`: a `static_assert` that `Draw` is 24 bytes. The device step: `Require()` of
   `VkPhysicalDeviceFeatures::largePoints` too. `Setup`: a fourth step, `"draw"`, returning `MakeDraw()`.
6. `MakeDraw`: a `GraphicsPipelineBuilder` of `"Shaders/soup.vert"` and `"Shaders/soup.frag"`, `SetTopology()` of
   `VK_PRIMITIVE_TOPOLOGY_POINT_LIST`, the target's colour format, `AddPushConstantRange()` of the vertex stage, 0, the
   size of `Draw`; `Build()`, `MoveInto()` `draw_`.
7. `ExecuteIteration`: after the dispatch, `RecordMemoryBarrier()` from `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and
   `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to `VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT` and
   `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`. In the rendering: bind `draw_`, `SetViewportAndScissor()`, a `Draw` of
   `written`, `colours_` and the target's size, pushed for the vertex stage; `vkCmdDraw()` of 4096 vertices, 1
   instance.

@rules
the positions drawn: the array the frame wrote | "The points drawn are the positions this frame wrote" reads (210, 92), just ahead of strand 16's head at time 150. Measured: drawn from the array the frame read, the picture is a frame late: 2 of 7 (run b08).
`gl_PointSize` written: 9 for a head, 4 for the rest | "A head is 9 pixels across" reads (328, 377), 3.4 pixels ahead of strand 45's head. Measured: `gl_PointSize` not written, stage 4 stops on `VUID-VkGraphicsPipelineCreateInfo-topology-08773` (run b10); every point 4, 5 of 7 (run b11).
`largePoints`, required | Lesson 23, Step 1: only size 1 is promised without it. Measured: made without it, every check passes and the layer says nothing (run b13): this GPU draws the heads 9 pixels across anyway, as Lesson 23, Step 7 found for a point of size 4. Checked only by reading it.
`discard` where `length(gl_PointCoord - 0.5) > 0.5` | "A head is round" reads (203, 86), inside the square of strand 16's head, 6 pixels from its middle. Measured: without the `discard`, (203, 86) is the head's colour: 6 of 7 (run b12).
vertex v draws particle (v % 64) × 64 + 63 − v / 64 | heads last: "A head is where its path is at time 150" reads strand 16's head's middle, (207, 90), which no body may cover. No run drew the particles in another order: checked only by reading it.
a barrier from the compute shader's writes to the vertex shader's reads | without one, Vulkan lets the vertex shader read before the compute shader has written. Measured: left out, the layer said nothing, synchronization validation on, and every check passed (run b09); why, Step 6 can only guess. Checked only by reading it.

@checks

@hint
`gl_VertexIndex` is an `int`: `uint(gl_VertexIndex)`. The barrier is one call of `Sync::RecordMemoryBarrier(cb,
srcStage, srcAccess, dstStage, dstAccess)`. The device step's `Require()` can be a statement of its own:
`features.Require(&VkPhysicalDeviceFeatures::largePoints);`.

@pseudo
soup.vert:
    Positions { vec2 p[]; }, Colours { vec4 c[]; }: readonly references
    push Draw { uint64_t positions, colours; vec2 size; }
    main: v = vertex; j = 63 - v / 64; i = (v % 64) * 64 + j
        positions = Positions(draw.positions)
        colours = Colours(draw.colours)
        gl_Position = (positions.p[i] / draw.size * 2 - 1, 0, 1)
        gl_PointSize = j == 0 ? 9 : 4; colour = colours.c[i].rgb
soup.frag: if length(gl_PointCoord - 0.5) > 0.5: discard
           target = (colour, 1)

ExecuteIteration, after the dispatch:
    RecordMemoryBarrier(cb, COMPUTE_SHADER, SHADER_STORAGE_WRITE,
                        VERTEX_SHADER, SHADER_STORAGE_READ)
    in the rendering: draw_.Bind(cb); frame.SetViewportAndScissor(cb)
        push { written, colours_, {width, height} } for VERTEX
        vkCmdDraw(cb, 4096, 1, 0, 0)

@mine

@seen Every check passes: the soup at time 150, 64 coloured strands swimming round the bowl, their heads drawn last.

# Run it

## Step 18 · Run it {quick}

```
REM Linux: ./RunApps.sh 75
RunApps.bat 75
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and the
course's reference framework in place of yours (What you see now, at each step). Both apps also ran on the window's
path, with a headless surface and a swapchain of `B8G8R8A8_UNORM` images, under validation layer 1.4.357 with
synchronization validation on, and no validation error or hazard in either run's log (`renders/window.out`, whose first
line names the layer); no window was opened: this machine has no display. This machine has not run them on Windows or
on a GPU with memory of its own, where an address followed wrong (Step 6's crashes) may be a device lost or a wrong
picture rather than a crash.

The course's reference apps were run on Windows with an AMD Radeon RX 9070 XT on 23 November. App A passed all five
stages. App B stopped at stage 4, for another reason. That machine's newer shader compiler turned its round points'
`discard` into a capability whose feature the device had not enabled. The framework enables it now. Both were the earlier version, which only checked that each
address was a multiple of 16; App B logged its soup, so its addresses passed that check too. The version here, with
the data at the buffer's first multiple of 16, has not run there. Here the data always lands 0 bytes in. Forced 16
bytes in (Steps 9 and 15), both apps passed every check. So run both there again. Run the course's reference apps as
before, with `VerifyWindows.bat --references` and the folder of the maintainer references: its test 22 is that run.
Run your own apps with `RunApps.bat 75`.

Then play: App A takes `--frames 400`, or `--trail 2000` for longer loops; App B `--follow 0.2` for long strands, or
`--frames 600`. The checks were worked out for the defaults only.

@box At work
GPU-driven renderers keep their scenes this way: a buffer of objects holding the addresses of their meshes, materials
and transforms, built and culled on the GPU, read by shaders that follow the addresses. App A's hand-off, a node's
address passed from one stage to the next instead of what it holds, keeps what travels between the stages to 8 bytes,
however much the node holds. App B's one buffer of several arrays is sub-allocation: one large allocation, many
addresses into it. Ray tracing needs addresses outright: Lessons 114 and on give acceleration structures their vertex
and index data by address.
@end

# Where this shows up next

- [Lesson 76](lesson:76) is residency and streaming.
