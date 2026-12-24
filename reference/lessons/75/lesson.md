lesson: 75
title: Buffer device address
emoji: 🔗
kind: Shader
shape: 4
time: about three hours: ten minutes of warm-up, thirty of reading with measurements, then ten steps over two apps, each run.

# Warm-up

One fixit from Lesson 74, about ten minutes. A colleague's streamer evicts the sky in the very frame that draws it.
Before you open a hint, say which number `ChooseEvictions` reads to decide that an item is in flight.

@fixit 74a

# Before you start

@outcome
Shaders with no descriptor for their data: each is handed 64-bit numbers, the addresses of buffers, and reaches
everything it reads by following them. First, four measurements on the course's GPU: a pointer followed, an address
placed where the shader does not read it, a `vec3` array in two layouts, and what the validation layer checks of an
address. Then two apps of yours, which `RunApps` checks, neither with a descriptor set. App A is an orrery: five bodies,
each orbiting the one before, kept as a linked list in one buffer and walked by address in the shaders. App B is a
particle soup: 4096 particles moved by a compute shader and drawn as round points, all read through addresses into one
buffer.

**Time:** about three hours. Ten minutes of warm-up, thirty of reading with measurements, then ten steps over two apps,
each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · An address, and what it skips {background}

**What it is for.** Every buffer a shader has read so far came through a descriptor: the CPU wrote the buffer into a
set and bound the set, and the shader named a binding. Some data does not fit that well: a table of objects, each
pointing at its own material, chosen by data the CPU never looked at. A shader can follow a pointer instead.

**Where it sits.** The pointer is a buffer's {{device address|device address|device addresses|A 64-bit number that names a buffer's first byte as the GPU sees it; a shader can read the buffer through it.}}:
a 64-bit number that names the buffer's first byte as the GPU sees it. Three things give a buffer one: the device's
`bufferDeviceAddress` feature (Vulkan 1.2), the usage `VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT`, and the call
`vkGetBufferDeviceAddress`, which FRG's `Buffer::DeviceAddress` makes ([Lesson 15](lesson:15#step-18), Step 18).

@figure two_ways

GLSL's extension `GL_EXT_buffer_reference` adds the second new word, a **[[reference]]**. A block declared
`buffer_reference` is a type, and a 64-bit number cast to that type is something to follow, as a pointer is in C.

**One address, by numbers.** A buffer at address 4096 holds four `vec4` colours of 16 bytes each: colour 2 is at
4096 + 2 × 16 = 4128. An address is a number, so a buffer can hold the addresses of other buffers. What a descriptor
carried stays behind: its size, and the type [Lesson 31](lesson:31#step-1) checked a write against. The shader's
declaration of what is at an address is all there is.

## Step 2 · Measured: a pointer followed, and an address misplaced {background}

Eight objects of 16 bytes, object `i` holding the address of material `(3i) % 4`, and four materials of one `vec4`
each. The shader is pushed two addresses, the table's and the output's, and has no descriptor set; each invocation
writes the colour of its object's material (`renders/measure75.cpp`, plain Vulkan; its output is `renders/make.out`).
The shader's declarations, and the two lines of its `main` that follow the addresses:

```
layout(buffer_reference, std430, buffer_reference_align = 16) readonly buffer Material { vec4 colour; };
struct Object { Material material; uint pad0; uint pad1; };
layout(buffer_reference, std430, buffer_reference_align = 16) readonly buffer Objects { Object o[]; };
layout(buffer_reference, std430, buffer_reference_align = 4) writeonly buffer Out { uint rgba[]; };
layout(push_constant) uniform P { uint64_t objects; uint64_t out_; } p;
// in main(), invocation i:
Objects objects = Objects(p.objects);
Out(p.out_).rgba[i] = packUnorm4x8(objects.o[i].material.colour);
```

Each `buffer_reference` block is a type whose values are addresses. `Objects(p.objects)` makes the pushed `uint64_t`
one, and `objects.o[i].material.colour` follows two addresses, the table's and then the material's.
`buffer_reference_align` is what the shader may assume of every such address (Step 9 comes back to it); `readonly` and
`writeonly` say the shader only reads, or only writes, through it. The extension `GL_EXT_buffer_reference` gives these
blocks, and `GL_EXT_shader_explicit_arithmetic_types_int64` the type `uint64_t`.

`std430` is GLSL's rule for where each member of a buffer block sits; [Lesson 88](lesson:88#step-7), Step 7, teaches
it whole. One fact of it is needed here. A member starts at a multiple of its alignment, 4 bytes for a `uint` or a
`float`, 8 for an address, 16 for a `vec3` or a `vec4`. The elements of an array step by the element's size rounded up
to that alignment. So an `Object` is 16 bytes.

The program's messenger prints each report of validation layer 1.4.357 at once and returns `VK_FALSE`, which lets the
call go on to the driver; "the layer: nothing" means it printed none:

@terminal renders/make.out 1-5

@figure chain

Every colour matched the material its object points at. These three addresses were {os|multiples of 16 (32, 48 and 112
past a multiple of 256)|multiples of 16 (and of 256: each
"% 256" is 0)}, and none was 0 ("none 0: yes"). Then a push-constant block of one `uint` and one address,
`{ uint value; Out out_; }`, its `Out` a block like the one above: GLSL's rules put the 8-byte [[reference]] at
offset 8, after 4 bytes of padding. Written at 8, and then at 4, straight after the `uint`, as a C struct with
`#pragma pack` would put it:

@terminal renders/make.out 6-10

At offset 4 the address filled bytes 4 to 11, and the shader read bytes 8 to 15: the address's upper half as its lower
half, and 4 zero bytes as its upper half. It wrote through that, and the program crashed with an access violation
(exception 0xC0000005: a read or write of memory the process does not own), with no message from the layer first. The
course's GPU is the CPU, so a wrong address is a wrong pointer in the process itself, and the process crashes. On a GPU
with memory of its own it may be a lost device, or a write into something else: not measured here.

## Step 3 · Measured: a vec3 array, two layouts {background}

Four points of 3 floats, 12 bytes a point, as a C++ `struct { float x, y, z; }` lays them out, read through a
[[reference]] to `vec3 p[]` declared `std430`, then declared `scalar` (`GL_EXT_scalar_block_layout`, with the
`scalarBlockLayout` feature):

@terminal renders/make.out 11-22

@figure stride

In `std430` an array of `vec3` has a stride of 16 bytes: point 1 began at the 5th float, and every point after the
first read wrong. With `scalar` a `vec3` takes 12 bytes, as on the CPU, and all four are right. Nothing reported the
first: the layer cannot know what the bytes at an address were meant to be. So the [[layout]] the shader declares and
the one the CPU writes must agree: a `vec4` where the CPU writes 16 bytes, or `scalar` where it writes 12.

## Step 4 · Measured: what the validation layer checks {background}

Each way of making an address wrong, each in a new device, and then an address kept after its buffer was destroyed.
The layer and messenger are Step 2's, so each call went on to the driver:

@terminal renders/make.out 23-36

| Rule | Its VUID | What keeps it in your apps |
|---|---|---|
| the buffer has the address usage | `VUID-VkBufferDeviceAddressInfo-buffer-02601` | the usage you give `BufferBuilder`; `Buffer::DeviceAddress` refuses a buffer without it before it asks |
| its memory has the address flag | `VUID-vkBindBufferMemory-bufferDeviceAddress-03339` | your framework's allocator, which sets the flag when the app requires `bufferDeviceAddress` ([Lesson 37](lesson:37#step-15), Step 15; [Lesson 11](lesson:11#step-12), Step 12) |
| the device has the feature | `VUID-vkGetBufferDeviceAddress-bufferDeviceAddress-03324`, and `VUID-VkMemoryAllocateInfo-flags-03331` for the memory's flag | the app's `DeviceFeatureSet` |

The first rule in the words of SDK 1.4.357 (`renders/words.out`): "buffer must have been created with the
VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT usage flag set". Each time, the call, let go on, still returned an address.
The last case is the one nothing checks: the buffer destroyed and its memory freed, the address kept and written
through. {os|Here the dispatch ran and returned, and the layer said nothing: the write went to memory the program no longer
owned, and nothing showed it.|Here the program crashed with a segmentation fault, and the layer said nothing first: the write went to memory the
program no longer owned. In the Windows recording the same dispatch ran and returned, and nothing showed the mistake.}

## Step 5 · What the two apps draw {background}

**App A, an orrery.** Five bodies in a chain, each orbiting the one before it: a sun at the middle of the target, a
planet 150 pixels out, its moon, the moon's moon, and a last small one. Body k's centre is body k − 1's plus its orbit
at the angle `phase + speed × t`, t the frame's index, so a body's place depends on every body before it. The chain is
a linked list in one buffer, the pool: 8 nodes of 32 bytes, each holding its body's numbers and, in its first 8 bytes,
the address of the next body's node. The bodies sit in the pool out of order (the sun in slot 5, the planet in slot 2,
and on), so the only way along the chain is to follow the addresses:

@figure pool

The vertex shaders are pushed one address, the sun's node, and walk from there: one [[instance]] a body. Each of the
four that orbit has a trail of where it was in the 720 frames before, fading into the sky. The fragment shader reads
the body's colour through its node's address. Each body is a disc of 48 triangles, drawn with four samples a pixel.
`RunApps` captures frame 59. The bodies' centres there, worked out on the CPU (`renders/modela.py`), and the colour the
capture has at each; the last line is the box the trails' check reads:

@terminal renders/models.out 1-7

**App B, particle soup.** 64 strands of 64 particles. Each strand's head swims a looping path round the bowl, worked
out from the time; every other particle goes half way, each frame, from where it was towards where the particle ahead
of it was. All of it is in one buffer: two arrays of positions and one array of colours. Each frame a compute shader
reads the positions of the frame before through one address and writes the new ones through another. The vertex shader
then reads the new positions and the colours through two more. Each particle is a round point, a head 9 pixels across
and the rest 4. `RunApps` captures frame 149, the positions of time 150. The whole picture, worked out on the CPU
(`renders/modelb.py`), against the capture:

@terminal renders/models.out 8-12

@details Deeper: the one pixel that differs
(128, 426) is at the rim of particle 223 (strand 3, j = 31): its middle is 0.0005 of a pixel inside the point in the
model's arithmetic, and the GPU left it out. The likely reason, which no run here shows: the GPU snaps a point's place
to its own grid. The grid has 2 to the power `subPixelPrecisionBits` steps a pixel, 256 on the course's GPU (the last
line). So a middle that close to the rim may fall either way. Every pixel a check reads is more than a pixel from the
rim of the points that decide its colour, so no check depends on such a choice.
@end

## Step 6 · Measured: how a mistake shows {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the course's [[reference]] framework,
on Windows 11 with lavapipe and validation layer 1.4.357. The mistakes are `renders/variants/*.patch`. What each run
printed, less the Why and Hint paragraphs, is in `renders/appvariants.out`. Each rule the layer named, with how many
times, is in `renders/vuids.out`. The framework's messenger logs each report and lets the call go on (`VK_FALSE`), so
every run the layer reported on ran to its end and captured its frame. Stage 4 then failed it on the count ("The
validation layer reported 5 error(s)", run a08). The layer reports one message 10 times at most, so a count of 10 may
be capped. Two runs crashed: a02 and a10, exit code -1073741819, which is 0xC0000005, an access violation, as in Step
2; the layer said nothing first. Each build step's By-hand answers name these runs.

Six runs of the mistakes pass every stage: b09, b13, a23, a24, b16 and b17. Each is a mistake all the same; Steps 9,
15 and 17 say why each passes here, and that it is checked only by reading.

@details Deeper: all 41 runs
| Run | Lesson | The change | Where `RunApps` stops | What fails, or what the layer says |
|---|---|---|---|---|
| a01 | 75 | the walk takes the next node of the pool, the address plus 32, not the one `next` holds | stage 5, 3 of 8 | the four orbiting bodies, the trails |
| a02 | 75 | each `next` written as the next body's slot number, not its address | stage 4 | the program crashed: exit code -1073741819 |
| a03 | 75 | the head pushed as the pool's own address, slot 0, not slot 5 | stage 5, 1 of 8 | all but the sky |
| a04 | 75 | the colour handed down from the vertex shaders: the fragment shader reads no address | stage 3 | "The fragment shader makes the body's address a [[reference]] again" |
| a05 | 75 | the fragment shader's [[reference]] declared `const` | stage 3 | glslang: "variables with [[reference]] type can't have qualifier 'const'" |
| a06 | 75 | each colour stored as `0xRRGGBB` as it is | stage 5, 2 of 8 | the five bodies, the rim: red and blue swapped |
| a07 | 75 | the pool made without `SHADER_DEVICE_ADDRESS` usage | stage 4 | `Setup` failed at step 2, chain |
| a08 | 75 | the device made without `bufferDeviceAddress` | stage 4 | `VUID-vkGetBufferDeviceAddress-bufferDeviceAddress-03324`, then `VUID-VkShaderModuleCreateInfo-pCode-08740` at each shader module |
| a09 | 75 | the device made without `shaderInt64` | stage 4 | `VUID-VkShaderModuleCreateInfo-pCode-08740` at each shader module |
| a10 | 75 | the C++ `Push` with the size first and the head after it | stage 4 | the program crashed: exit code -1073741819 |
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
| a23 | 75 | the nodes at the buffer's own address, not rounded up to a multiple of 16 | passes, 8 of 8 | none: Step 9 |
| a24 | 75 | the nodes written at the buffer's byte 0, the addresses counted from the rounded one | passes, 8 of 8 | none: Step 9 |
| b01 | 75 | the colours' address the soup's own, without the 65536 | stage 5, 2 of 7 | the five checks that read a particle: the points white |
| b02 | 75 | the colours written as 3 floats each, 12 bytes, read as `vec4`s | stage 5, 2 of 7 | the five checks that read a particle |
| b03 | 75 | the compute shader's push block holds two `Positions` [[references]]: no cast | stage 3 | "The positions' addresses are numbers, made [[references]]" |
| b04 | 75 | the time pushed as the frame's index, not the index plus 1 | stage 5, 2 of 7 | 9 pixels, round, the colour, follows, this frame's |
| b05 | 75 | the soup made without `SHADER_DEVICE_ADDRESS` usage | stage 4 | `Setup` failed at step 2, soup |
| b06 | 37 | the frame writes the array it reads: both addresses `SlotFor(f)` | stage 5, 5 of 7 | the colour, follows |
| b07 | 37 | a ring of 1 | stage 5, 4 of 7 | round, the colour, follows |
| b08 | 37 | the points drawn from the array the frame read | stage 5, 2 of 7 | 9 pixels, round, the colour, follows, this frame's |
| b09 | 26 | no barrier between the compute shader's writes and the vertex shader's reads | passes, 7 of 7 | none: Step 17 |
| b10 | 23 | `gl_PointSize` never written | stage 4 | `VUID-VkGraphicsPipelineCreateInfo-topology-08773` |
| b11 | 23 | every point size 4, the heads too | stage 5, 5 of 7 | 9 pixels, this frame's |
| b12 | 23 | no `discard`: every point a whole square | stage 5, 6 of 7 | round |
| b13 | 23 | the device made without `largePoints` | passes, 7 of 7 | none: Step 17 |
| b14 | | the target loaded, not cleared, when the rendering begins | stage 5, 5 of 7 | the bowl, round |
| b15 | | a strand's angle from s / 64 in integers, 0 for every strand | stage 5, 2 of 7 | the head's place, 9 pixels, the colour, follows, this frame's |
| b16 | 75 | the soup at the buffer's own address, not rounded up to a multiple of 16 | passes, 7 of 7 | none: Step 15 |
| b17 | 75 | the soup written from the buffer's byte 0, the addresses counted from the rounded one | passes, 7 of 7 | none: Step 15 |

The lessons are those each mistake belongs to: this one (75), and the older ones the apps use (21 and 45 in App A, 23
and 37 in App B). Run b09 belongs to [Lesson 26](lesson:26#step-25)'s barrier inside a frame. Runs a22, b14 and b15
belong to no lesson's topic. They are aimed at the checks of the sky, the bowl and a head's place, so that every check
is measured to fail for a mistake made at it. In App A "the rim" is "Edges are smoothed" and "the trails" is "The
trails show where the bodies were". In App B "the head's place", "9 pixels", "round", "the colour", "follows" and
"this frame's" are, in order, the six checks after the bowl's. Runs b06 and b07 were each run twice
(`b06-in-place-again`, `b07-ring-of-one-again`), with the same result both times.

Run a17's black is this GPU's: a target nothing wrote has contents Vulkan leaves undefined. Run b14's corner (203, 86)
was the head's colour because the target, never cleared, kept what earlier frames drew there; another GPU need not
keep it.
@end

# Part 2 · Where the code goes

## Step 7 · Two apps, six files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/75a/Source/` (new) | `main.cpp`, `Orrery.hpp`, `Orrery.cpp`, `Shaders/orrery.vert`, `Shaders/trail.vert`, `Shaders/orrery.frag` | 8 to 13 |
| `Apps/75b/Source/` (new) | `main.cpp`, `Soup.hpp`, `Soup.cpp`, `Shaders/soup.comp`, `Shaders/soup.vert`, `Shaders/soup.frag` | 14 to 17 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its options, its checks), and
`expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses,
`ExecuteIteration` records and submits one frame, and `main.cpp` runs the class. App A also uses
[Lesson 21](lesson:21#step-20) (a pipeline's push-constant range) and [Lesson 45](lesson:45) (four samples a pixel,
resolved). App B uses [Lesson 23](lesson:23) (points) and [Lesson 37](lesson:37#step-8) (a ring of two).

`RunApps.bat 75` runs both apps, App A then App B, each through the five stages of [Lesson 56](lesson:56#step-6), Step
6; `RunApps.bat 75a` runs App A alone. Stage 3 checks the shader the spec's `shader` line names: App A's `orrery.frag`,
App B's `soup.comp`. Run `RunApps.bat 75a` before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, a device for addresses, and the sky {quick sim=8}

App A's first form runs and clears the target to the sky, `0A0E1F`, and draws nothing. The colour, as the code will
give it:

```
Colour sky = Colour::FromHex(0x0A0E1F);        // sky: r 0.039, g 0.055, b 0.122: each byte over 255
VkClearColorValue clear = sky.AsClearColor();  // clear.float32: 0.039, 0.055, 0.122, 1: stored as 10, 14, 31
```

**The contract.** `Setup` makes, in one named step `"device"`, a device with the features `bufferDeviceAddress` and
`shaderInt64`, both required. Each frame is one rendering that clears the target to `0A0E1F`, leaves it in
`FinalLayout()`, and submits once.

Every address needs `bufferDeviceAddress`, a member of `VkPhysicalDeviceVulkan12Features` (Step 4). The shaders hold an
address as a `uint64_t`, a 64-bit integer, which needs `shaderInt64`, a member of `VkPhysicalDeviceFeatures`. A
`DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) asks for each with `Require`, given the member; your
framework then chooses only a GPU that has them. The frame is one rendering, as Lesson 64's App A draws
([Lesson 64](lesson:64#step-9), Step 9):

- the target from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL` with `TransitionImage` ([Lesson 26](lesson:26#step-14),
  Step 14);
- `vkCmdBeginRendering` with its `View()` cleared when the rendering begins and stored when it ends, over its `Area()`;
- `vkCmdEndRendering`;
- the target to `FinalLayout()`.

Step 13 changes where it draws, not this shape. `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps
in order and stops at the first that fails.

@byhand
Q: The device made without `bufferDeviceAddress`. Where does `RunApps` stop, once the later steps ask for an address?
A: Stage 4 (run a08). The layer reports "vkGetBufferDeviceAddress(): The bufferDeviceAddress feature must be enabled." (`VUID-vkGetBufferDeviceAddress-bufferDeviceAddress-03324`), then `VUID-VkShaderModuleCreateInfo-pCode-08740` at each of the 4 shader modules the two pipelines make: their SPIR-V declares the `PhysicalStorageBufferAddresses` capability. The app runs to its end and fails on the count, 5.
Q: Without `shaderInt64`?
A: Stage 4 (run a09): at each of the 4 modules, "SPIR-V Capability Int64 was declared, but one of the following requirements is required (VkPhysicalDeviceFeatures::shaderInt64)." (`VUID-VkShaderModuleCreateInfo-pCode-08740`).

**Also required.** The class `Apps::Orrery` in `Source/Orrery.hpp` and `Source/Orrery.cpp`; `main.cpp` only runs it
(the README's names). One `Submit` a frame (`Framework/App.hpp`: "ExecuteIteration must Submit exactly once"). Both
checked only by reading.

**Write** `main.cpp`, `Orrery.hpp` and `Orrery.cpp`.

@details Need a reminder? A pointer to a member
`&VkPhysicalDeviceFeatures::shaderInt64` names a member of the structure, not of any one object. `Require` takes it and
finds that member in the structure it chains for the device. `std::move(features)` hands the set over: a
`DeviceFeatureSet` owns its structures and cannot be copied.
@end

@mine

@seen Stopped at stage 3: the spec names `Shaders/orrery.frag`, which Step 10 writes.

## Step 9 · The chain: a pool of nodes that point into it {think sim=9}

`Setup`'s second step, `"chain"`, makes the pool: one host-visible buffer for 8 nodes of 32 bytes, with the five bodies
written into their slots, and keeps the head, the address of the sun's node. A node, as the shaders will read it
(`std430`):

| Bytes | Member | What it holds |
|---|---|---|
| 0 to 7 | `next` | the next body's node's address, a `VkDeviceAddress`; 0 for the last body |
| 8 to 23 | `orbit`, `size`, `phase`, `speed` | four `float`s: the README's numbers |
| 24 to 27 | `colour` | a `uint32_t`: the bytes red, green, blue, 255, red the lowest |
| 28 to 31 | `unused` | a `uint32_t` |

A C++ struct of a `VkDeviceAddress`, four `float`s and two `uint32_t`s has these bytes, with no padding. One pool, by
numbers, for a buffer at 4100 (another GPU's address; in the runs here every one was a multiple of 16):

```
VkDeviceAddress first = 4100;                  // the buffer's address, say: 4 past a multiple of 16
VkDeviceAddress pool = (first + 15) / 16 * 16; // 4112: the first multiple of 16 from first on
VkDeviceSize at = pool - first;                // 12: the nodes are written 12 bytes into the buffer
VkDeviceAddress sun = pool + 5 * 32;           // 4272: slot 5, the head
VkDeviceAddress planet = pool + 2 * 32;        // 4176: slot 2, what the sun's next holds
VkDeviceAddress moon = pool + 7 * 32;          // 4336: slot 7, what the planet's next holds
uint32_t colour = 0xFF4AC9FF;                  // the sun's FFC94A as its node holds it: bytes FF C9 4A FF
```

**The contract.** `"chain"` makes a buffer of 8 × 32 + 15 bytes, usages `STORAGE_BUFFER` and `SHADER_DEVICE_ADDRESS`,
host-visible. It writes the README's five bodies into their slots of the pool, at the buffer's first multiple of 16,
each `next` the address of the next body's node and the last 0. It keeps the head. A failure comes back as its error.

The list points into its own buffer, and a buffer has an address only once it exists: build it with `BufferBuilder`
([Lesson 15](lesson:15#step-10), Step 10), ask `DeviceAddress()`, and only then fill the nodes. `Write`
([Lesson 15](lesson:15#step-15), Step 15) takes the bytes and an offset in the buffer: the pool's address less the
buffer's.

@figure pad

Why the rounding. The shaders' [[references]] declare `buffer_reference_align = 16`. The SDK's compiler (glslang
16.4.0) marks the load of `phase` (byte 16 of a node) `Aligned 16` and the loads of `next` and `orbit` `Aligned 8`
(`renders/aligned.out`). Each mark tells the driver that the address is a multiple of that. The specification
makes that the app's job: "If the `PhysicalStorageBuffer64` addressing model is enabled the pointer value of a memory
access instruction must be at least as aligned as specified by the `Aligned` memory access operand"
(`VUID-RuntimeSpirv-PhysicalStorageBuffer64-06315`). Vulkan does not promise that a buffer's own address is a
multiple of 16 (the README); every one the runs here printed was (`renders/make.out`, `renders/offset.out`), but
another GPU need not. So the app makes its own multiple of 16, at most 15 bytes in.

@byhand
Q: The buffer's address is 4096. Where does the pool start?
A: At 4096, 0 bytes in: 4096 is a multiple of 16 already. In every run here the buffer's own address was one too, so the rounding skipped 0 bytes.
Q: With the pool at 4112, what does the moon's `next` hold (the moon's moon is in slot 0), and the last body's (slot 3)?
A: 4112, and 0: the last body ends the chain. The `next` of the moon's moon holds 4208.
Q: The planet's `4FA3FF`, as its node holds it?
A: `0xFFFFA34F`: 4F, the red, is the lowest byte, then A3, FF and 255.
Q: Each colour written as `0xRRGGBB` as it is?
A: The lowest byte, read as red, is the blue: every body's red and blue change places, 2 of 8 (run a06).
Q: Each `next` written as the next body's slot number, not its address?
A: The shaders follow the number 2 as an address: the app crashes, exit code -1073741819, with no message from the layer first (run a02).
Q: The head pushed as the pool's own address, slot 0?
A: The walk begins at the moon's moon: only the sky's check passes, 1 of 8 (run a03).
Q: The pool made without the address usage?
A: `Setup` stops at its step 2, chain: "this buffer was made without VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, so it has no device address" (run a07).

**Also required.** A `static_assert` that the C++ `Node` is 32 bytes: a member in another place would compile and read
wrong, unreported (Step 3). The pool rounded up and the nodes written there. In the runs here every buffer started on
a multiple of 16, so runs a23 (not rounded) and a24 (written at byte 0) pass 8 of 8 (the Deeper box below). Checked
only by reading. One log line at Info, where the chain starts (`LogInfo()` and `LogCategory()`, `Core/Log.hpp`).

@details Deeper: the address forced off a multiple of 16
The address the app is told was forced 4 bytes past a multiple of 16 (`renders/offset.out`). Then the finished app
passes 8 of 8, a24 crashes, and a23 still passes: the course's GPU read the nodes right there. The layer's GPU-assisted
validation, which `RunApps` does not switch on, sees a23. It prints "The OpLoad at buffer device address 0x...c is not
aligned to the instruction Aligned operand of 8" 10 times, the most it reports of one message (`renders/gpuav.out`).
Step 15's soup does the same with runs b16 and b17.
@end

**Write** the step `"chain"`: the struct `Node` in `Orrery.hpp`, `MakeChain`, and the members `pool_` and `head_`.

@details Need a reminder? An array's bytes
`std::span<T>` is a view of contiguous `T`s, an array's or a vector's, that copies none of them. `std::byte` is one
byte of raw memory, with no arithmetic of its own; any object's memory may be looked at as `std::byte`s.
@end

@nudge
The array of nodes holds addresses. What must exist, and what must you ask it, before you can fill the array?

@nudge
Node k of the pool is at the pool's address plus what? And where is the pool, counted from the buffer's start?

@mine

@seen Still stage 3. Once Step 10 lets the app run, its log has "the chain starts at slot 5, 160 bytes into the pool".

## Step 10 · The shaders: a walk, and a colour by address {think sim=10}

`orrery.vert` and `orrery.frag`, in `Source/Shaders/`. The vertex shader draws body k for [[instance]] k. It casts the
pushed head to a `Node` [[reference]], follows `next` k times, adding each body's orbit to the centre on the way, and
puts vertex v on the body's disc. The fragment shader is handed the body's node as a number and reads the colour
through it. The walk to the planet at time 59, a corner of the sun's disc, and the hand-off, worked on the CPU:

```
float angle = 0.4f + 0.011f * 59;              // 1.049: the planet's angle at time 59
float x = 256 + 150 * std::cos(angle);         // 330.77: the sun's centre plus the planet's orbit
float y = 256 + 150 * std::sin(angle);         // 386.04
uint32_t v = 7;                                // a vertex of the sun's disc
uint32_t triangle = v / 3;                     // 2
uint32_t corner = v % 3;                       // 1: on the rim, at the angle 2 pi x 2 / 48, 15 degrees
uint64_t node = 4272;                          // the sun's node, as a number
uint32_t low = uint32_t(node);                 // 4272: what unpackUint2x32 puts in .x
uint32_t high = uint32_t(node >> 32);          // 0: and in .y; packUint2x32 joins the two again
```

@figure handoff

**The contract.** `orrery.vert`: [[instance]] k walks from the pushed head to body k, stopping at a `next` of 0 or after
8 nodes. Vertex v is corner v % 3 of triangle v / 3 of the body's disc. An [[instance]] past the chain's end is put
outside the clip volume. It hands on the node's address as a `flat uvec2` and a fade of 0. `orrery.frag` makes that a
`Node` again and writes its colour mixed with the sky by the fade.

The GLSL is Step 2's. `Node` is a block declared as its `Material` is (`buffer_reference`, `std430`,
`buffer_reference_align = 16`, `readonly`), its members Step 9's bytes, in order. A cast written like a constructor,
`Node(number)`, makes a `uint64_t` a [[reference]], as `Objects(p.objects)` did there: SPIR-V's `OpConvertUToPtr`, the
moment a number becomes something to follow. `uint64_t(node)` is the way back (`OpConvertPtrToU`). Corner 0 of a
triangle is the centre. Corners 1 and 2 are on the rim, at the angles 2π × (v / 3) / 48 and 2π × (v / 3 + 1) / 48,
`size` pixels out. A pixel becomes clip space as pixel / size × 2 − 1. An integer output must be `flat`: there is
nothing between two addresses to interpolate.

@byhand
Q: The moon, the moon's moon and the last body at time 59?
A: (372.28, 345.54), (387.27, 326.79) and (377.15, 331.10): each adds its orbit at its angle to the one before. `renders/models.out` has the same centres, and the colour the capture has at each.
Q: Vertex 7 of the sun, in pixels and in clip space?
A: (288.84, 264.80), and (0.128, 0.034).
Q: Vertex 0 of any [[instance]]?
A: Triangle 0, corner 0: the body's centre.
Q: An address of 2^32 + 4272, handed on?
A: `uvec2(4272, 1)`: the low half in `.x`.
Q: The walk takes the next node of the pool, the address plus 32, instead of `next`?
A: The four orbiting bodies and the trails are not where the checks look: 3 of 8 (run a01).
Q: The colour handed down from the vertex shader, and no address read in `orrery.frag`?
A: Stage 3 stops: "The fragment shader makes the body's address a [[reference]] again" looks for `OpConvertUToPtr` (run a04).
Q: The [[reference]] in `orrery.frag` declared `const`? Its input `body` not `flat`?
A: glslang refuses each, and stage 3 stops: "variables with [[reference]] type can't have qualifier 'const'" (run a05); "must be qualified as flat in" (run a21).

**Also required.** Both shaders: version 450; both [[extensions]], required; the push-constant block `Push` of the
README (`head` a `uint64_t` at 0, `size` a `vec2` at 8, `time` a `float` at 16, `trail` a `uint` at 20). The walk's
bound of 8 keeps a chain made into a circle by mistake from running for ever: no run made one. An [[instance]] past the
chain's end is put outside the clip volume: every draw asks for one [[instance]] a body, so no run reaches it. Stage 3
reads only `orrery.frag`, so no check reads the vertex shader's cast. These three checked only by reading.

**Write** `orrery.vert` and `orrery.frag`.

@nudge
`next` is a member of type `Node`, inside `Node`'s own block. How can a type be used before its block is complete? A
line can name a `buffer_reference` type on its own.

@nudge
How do you compare a [[reference]] with 0? And `gl_InstanceIndex` and `gl_VertexIndex` are `int`s: what do you make them
for the arithmetic?

@mine

@seen The app runs: stage 3 finds the cast in `orrery.frag`. Nothing draws with the shaders yet, so the picture is the
sky alone: 1 of 8, the sky's check.

## Step 11 · The bodies drawn: a pipeline with a push-constant range {think sim=11}

`Setup`'s third step, `"pipelines"`, builds the bodies' pipeline from the two shaders, with one push-constant range and
no descriptor set layout. Each frame's rendering binds it, sets the viewport, pushes 24 bytes and draws:

```
uint32_t vertices = 3 * 48;                    // 144: a disc of 48 triangles, 3 corners each
uint32_t bodies = 5;                           // 5 instances: instance k is the k-th body of the chain
uint32_t pushed = 8 + 8 + 4 + 4;               // 24: the head, the size, the time, the trail
```

**The contract.** `"pipelines"` builds the pipeline: `orrery.vert` and `orrery.frag`, the target's format, culling off,
one push-constant range (the vertex stage, offset 0, 24 bytes). Each frame binds it, sets viewport and scissor, pushes
the head, the target's size, the frame's `Index()` as the time and the trail's length, and draws 144 vertices, 5
[[instances]].

A push constant is a small block of data handed to a draw directly, with no buffer ([Lesson 04](lesson:4#step-1), Step
1). A pipeline may be pushed only the bytes its [[layout]] has a range for, for the stages the range names:
`AddPushConstantRange` ([Lesson 21](lesson:21#step-20), Step 20) adds one. A C++ `Push` of a `VkDeviceAddress`, two
`float`s, a `float` and a `uint32_t`, in that order, has the shader block's offsets. `SetViewportAndScissor`
([Lesson 37](lesson:37#step-12), Step 12) covers the target. The builder's default culls back faces, counter-clockwise
being the front (`GraphicsPipelineDesc`), and a disc's corners go the way the angles grow: every disc would be culled.

@byhand
Q: The C++ `Push` with the size first and the head after it?
A: The shaders follow the size's bytes as an address: the app crashes, exit code -1073741819 (run a10), as Step 2's did.
Q: The time pushed as 0 every frame?
A: Every body is where it was at time 0, the planet at (394.2, 314.4): 4 of 8 (run a11).
Q: No push-constant range? The range, and the push, for the fragment stage? A range of 8 bytes?
A: Stage 4 each: `VUID-VkGraphicsPipelineCreateInfo-layout-07987` at the pipeline and `VUID-vkCmdPushConstants-offset-01795` at the pushes (run a12); 07987 (run a13); `VUID-VkGraphicsPipelineCreateInfo-layout-10069` and 01795 (run a14).
Q: The builder's default culling?
A: The discs are not drawn: only the sky and the trails pass, 2 of 8 (run a20).

**Also required.** A `static_assert` that `Push` is 24 bytes. No descriptor set layout: one added and never bound
changes no pixel. [[Instances]] are drawn in order, so each body lands over the one before. The viewport and scissor
set each frame: no run left them out. All four checked only by reading.

**Write** the step `"pipelines"`, the struct `Push`, the members `trail_` (720) and `bodies_`, and the draw.

@nudge
The time is the frame's `Index()`, a `uint64_t`, and the size is `TargetWidth()` and `TargetHeight()`, `uint32_t`s.
What does each need to be in `Push`?

@nudge
`vkCmdPushConstants` takes a [[layout]], stages, an offset, a size and a pointer. Whose [[layout]]?

@mine

@seen The five bodies, each where the chain puts it at time 59: 6 of 8. The trails are Step 12's; the rim, at one
sample a pixel, is all sun or all sky until Step 13.

## Step 12 · The trails: the same walk at earlier times {think sim=12}

A third shader, `trail.vert`, and a second pipeline that draws it: for each orbiting body a line strip of `--trail`
points, point j where the body was j frames ago, fading into the sky. The trails are drawn before the bodies, so the
bodies cover them. Vertex 100 of the planet's trail, at frame 59:

```
float time = 59 - 100.0f;                      // -41: vertex 100 of a trail, at frame 59
float angle = 0.4f + 0.011f * time;            // -0.051: the planet's angle then
float x = 256 + 150 * std::cos(angle);         // 405.80: where the planet was 100 frames before
float y = 256 + 150 * std::sin(angle);         // 248.35
float fade = 100 / 720.0f;                     // 0.139: of the way from the planet's colour to the sky's
```

**The contract.** `trail.vert`: vertex j of [[instance]] k walks Step 10's chain to body k at the pushed time less j,
and hands on body k's node and the fade j / trail. The trails' pipeline: `trail.vert` and `orrery.frag`, a line
strip, the same range; each frame draws `trail_` vertices and 4 [[instances]] from [[instance]] 1, before the bodies.

`gl_InstanceIndex` counts from the draw's first [[instance]], so the planet's strip is [[instance]] 1; the sun never
[[moves]] and has no trail. `AddOption` (`Framework/App.hpp`), in the constructor, ties `--trail` to `trail_`: the
framework writes the parsed value before `Setup`, and 720 is the default.

@byhand
Q: Vertex 0 and vertex 719 of a trail, at frame 59?
A: Vertex 0 is at time 59, the body's own place, fade 0. Vertex 719 is at time −660, fade 0.9986: almost the sky.
Q: Every point of a trail at the frame's own time?
A: Each trail is one point under its body, and the box "The trails show where the bodies were" reads is the sky: mean 0.0719 (run a19).
Q: The [[instances]] from 0?
A: The sun's trail, a point, is drawn and the last body's is not: 0.0995, just under 0.10 (run a18).

**Also required.** The push made again after the trails' pipeline is bound, with its own [[layout]]. No check reads a
pixel where a trail crosses a body. Both checked only by reading.

**Write** `trail.vert`, the trails' pipeline in `MakePipelines`, the option `--trail`, the member `trails_`, and the
trails' draw.

@nudge
What is the only difference between this walk and Step 10's?

@nudge
`vkCmdDraw` takes a vertex count, an [[instance]] count, a first vertex and a first [[instance]]. Which is the planet?

@mine

@seen The trails loop round the bodies: 7 of 8. Only the rim is left.

## Step 13 · Four samples a pixel, resolved {think sim=13}

At one sample a pixel, a pixel on a disc's rim is all body or all sky: a staircase. At four, each sample is covered or
not on its own, and the resolve averages them ([Lesson 45](lesson:45#step-1), Steps 1 and 5). Pixel (222, 250), on
the sun's rim, with its four samples where Vulkan's standard pattern puts them (the course's GPU uses it; vulkaninfo's
`standardSampleLocations` is true, `renders/models.out`):

```
float r = (2 * 255 + 2 * 10) / 4.0f;           // 132.5: two of the pixel's samples in the sun, two in the sky
float g = (2 * 201 + 2 * 14) / 4.0f;           // 107.5
float b = (2 * 74 + 2 * 31) / 4.0f;            // 52.5: the average; the spec reads (132, 108, 53)
```

**The contract.** `"samples"`, between the chain and the pipelines: `ChooseSampleCount` for the target's format, asking
for 4, and `NotSupported` for anything else; an image of the target's size and format, 4 samples, colour-attachment and
transient usage. Both pipelines made for 4 samples; each frame draws into the samples image, cleared to the sky, and
resolves it by average into the target.

`ChooseSampleCount` ([Lesson 45](lesson:45#step-13), Step 13) gives the highest count, at most the one asked for, that
every format given can be drawn with. The target itself has one sample a pixel, so the samples need an image of their
own, which nothing reads after the resolve: transient. `MakeResolvingColorAttachment` ([Lesson 45](lesson:45#step-15),
Step 15) gives the attachment that draws into the samples and resolves into the target's `View()` when the rendering
ends. Both images start each frame in `UNDEFINED` and [[move]] to `COLOR_ATTACHMENT_OPTIMAL`.

@byhand
Q: Drawn straight into the target, one sample a pixel?
A: The middle of (222, 250) is outside the sun: the pixel is the sky, (10, 14, 31), and "Edges are smoothed" fails, 7 of 8 (run a15).
Q: The pipelines made for 1 sample, the image of 4?
A: Stage 4: `VUID-vkCmdDraw-multisampledRenderToSingleSampled-07285` at the draws (run a16).
Q: The resolve mode `NONE`?
A: Nothing writes the target, and here it was black: 0 of 8 (run a17).
Q: The samples loaded, not cleared, when the rendering begins?
A: 5 of 8: the sky, the trails and the rim fail (run a22).

**Also required.** `NotSupported` for a count other than 4: the course's GPU gives 4, so no run reaches it. The samples
image's usages, colour-attachment and transient, and its `TransitionImage` from `UNDEFINED` to
`COLOR_ATTACHMENT_OPTIMAL` each frame: no run changed them. All three checked only by reading.

**Write** `MakeSamples`, the members `samples_` and `samplesImage_`, `SetSampleCount` in both builders, and the frame's
new attachment.

@nudge
`ChooseSampleCount` takes a span of formats. What do you give it for one format?

@nudge
The rendering now draws into one image and resolves into another. Which one does the framework capture?

@mine

@seen Every check passes: the orrery of frame 59, smooth-rimmed, with the trails of the last 720 frames.

## Step 14 · App B: the app, a device for points and addresses, and the bowl {quick sim=14}

App B's first form, as App A's began (Step 8), is the class `Apps::Soup`, `main`, a `"device"` step and a frame that
clears the target, to the bowl's colour:

```
Colour bowl = Colour::FromHex(0x10242A);       // bowl: r 0.063, g 0.141, b 0.165: stored as 16, 36, 42
```

**The contract.** `Setup` makes, in one step `"device"`, a device whose queue family can also dispatch compute work
(`ComputeOperations()`, for Step 16's shader), with `bufferDeviceAddress` and `shaderInt64` required. Each frame is
one rendering that clears the target to `10242A`, leaves it in `FinalLayout()`, and submits once.

@byhand
Q: Which check reads the bowl, and where?
A: "The bowl is cleared" reads (16, 36, 42) at (256, 256), the middle of the bowl, where no particle goes.

**Also required.** The class in `Source/Soup.hpp` and `Source/Soup.cpp`; `main.cpp` only runs it. Checked only by
reading.

**Write** `main.cpp`, `Soup.hpp` and `Soup.cpp`.

@mine

@seen Stopped at stage 3: the spec names `Shaders/soup.comp`, which Step 16 writes.

## Step 15 · The soup: one buffer, three arrays, three addresses {think sim=15}

`Setup`'s second step, `"soup"`: one host-visible buffer holding two arrays of positions and one of colours, back to
back, from its first multiple of 16, as Step 9's pool. An address is a place, so an address plus an offset is another:
one buffer gives three addresses. Counted on the CPU, with particle 148's colour:

```
VkDeviceSize positionBytes = 4096 * 8;         // 32768: 4096 vec2s of 8 bytes
VkDeviceSize colourOffset = 2 * positionBytes; // 65536: after positions 0 and positions 1
VkDeviceSize soupBytes = colourOffset + 4096 * 16;   // 131072: and 4096 vec4s of 16 bytes
VkDeviceAddress first = 4100;                  // the buffer's address, say
VkDeviceAddress base = (first + 15) / 16 * 16; // 4112: the soup's address, and positions 0's
VkDeviceAddress positions1 = base + positionBytes;   // 36880
VkDeviceAddress colours = base + colourOffset; // 69648
Colour yellow = Colour::FromHex(0xF9F871);     // strand 2's colour: particle 148 is 64 x 2 + 20
float dim = 1 - 0.75f * 20 / 63;               // 0.762: particle 20 of its strand
float r = yellow.r * dim;                      // 0.744: stored as 190
```

@figure soup

**The contract.** `"soup"` makes a buffer of 131072 + 15 bytes, usages `STORAGE_BUFFER` and `SHADER_DEVICE_ADDRESS`,
host-visible. It writes the positions of time 0 (each strand's particles all at its head) at the soup's offset and the
colours at that offset plus 65536, and keeps the three addresses. A failure comes back as its error.

`std430` gives an array of `vec2` a stride of 8 and an array of `vec4` 16, as C++ `float`s written 2 and 4 at a time
lay them out (Step 3: here the two agree). The head's place at time 0 is the README's formula; the colours are
`Colour::FromHex` values, each byte over 255, times 1 − 0.75 j / 63. The GPU writes positions 1, in frame 0.

@byhand
Q: Particle 148's green and blue, as the target stores them?
A: 189 and 86: (190, 189, 86) is what "Each particle's colour comes through the colours' address" reads at (144, 396).
Q: The colours written as 3 floats each, 12 bytes, and read as `vec4`s?
A: Colour 1 is read from floats 4 to 7: colour 1's green and blue, and colour 2's red and green. Every colour but the first is wrong: 2 of 7 (run b02).
Q: The colours' address the soup's own, without the 65536?
A: The shader reads positions as colours, numbers far above 1: every particle the checks read is white, 2 of 7 (run b01).
Q: The soup made without the address usage?
A: `Setup` stops at its step 2, soup (run b05).

**Also required.** The soup rounded up to a multiple of 16 and written there, Step 9's rule: runs b16 (not rounded)
and b17 (written from byte 0) pass here, 7 of 7; checked only by reading. Forced 4 bytes off, as in Step 9's Deeper
box, the app passes, b17 fails 2 of 7, and b16 still passes. But GPU-assisted validation reports b16's stores and loads
not aligned to the `Aligned 8` they carry (`renders/offset.out`, `renders/gpuav.out`). One log line at Info, the soup's
[[layout]].

**Write** `MakeSoup` and the members `soup_`, `positions_` and `colours_`.

@nudge
The writes' offset depends on the soup's address. Which do you ask for first?

@nudge
`Colour::FromHex` gives floats from 0 to 1. What multiplies each of red, green and blue for particle j, and what is
alpha?

@mine

@seen Still stage 3.

## Step 16 · The particles moved: a compute shader, two addresses, a ring {think sim=16}

`soup.comp`: one invocation a particle, reading the positions of the frame before through one pushed address and
writing the new ones through another. In the app, a step `"move"` and, each frame, a dispatch over the 4096 particles,
with the ring choosing which array is read and which written. At frame 149, with strand 16's head:

```
FrameRing ring{2};                             // positions 0 and positions 1
uint32_t read = ring.SlotFor(149);             // 1: frame 149 reads positions 1, which frame 148 wrote
uint32_t written = ring.SlotFor(149 + 1);      // 0: and writes positions 0, the positions of time 150
DispatchSize groups = DispatchFor({4096, 1, 1}, {64, 1, 1});   // 64, 1, 1: one invocation a particle
float a = 6.2831853f * 16 / 64;                // 1.571: strand 16's a
float x = 256 + 170 * std::cos(a + 0.021f * 150) + 50 * std::cos(3 * a - 0.053f * 150);   // 207.66
float y = 256 + 170 * std::sin(a + 0.021f * 150) + 50 * std::sin(3 * a - 0.053f * 150);   // 90.80
```

@figure ring

**The contract.** `soup.comp`: invocation i casts the two pushed numbers to [[references]] to an array of `vec2`. A head
(i % 64 is 0) goes to its strand's path at the pushed time, any other particle `mix` of its old place and particle
i − 1's old place, by the follow. `"move"` refuses a follow not above 0 and at most 1 (`InvalidArgument`) and builds the
pipeline with a compute range of 24 bytes. Frame f pushes the address of `SlotFor(f)`, that of `SlotFor(f + 1)`, f + 1
and the follow, and dispatches.

Why two arrays: particle i reads particle i − 1. If a frame wrote the array it reads, particle i might read i − 1's new
place or its old one, as the invocations happen to run, and Vulkan promises no order. That is Lesson 37's ring:
`FrameRing` of 2 ([Lesson 37](lesson:37#step-8), Step 8). With addresses the ring picks a number to push, not a set to
bind. `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) rounds the problem up into groups of the local size.

@byhand
Q: Frame 0: which array does it read, who wrote it, and which does it write?
A: Positions 0, which `"soup"` wrote (Step 15); it writes positions 1, the positions of time 1.
Q: Strand 16's head at time 0? At time 149?
A: (256, 376) at time 0; (203.91, 88.16) at time 149.
Q: The time pushed as the frame's index, not the index plus 1?
A: Every head is a frame behind, at time 149: 2 of 7 (run b04).
Q: The frame writing the array it reads? A ring of 1?
A: 5 of 7 (run b06); 4 of 7 (run b07). Each gave the same pixels in a second run: two runs found no difference, which says nothing of another GPU.
Q: The push block holding two `Positions` [[references]], so no cast?
A: The shader is right, but stage 3 stops: "The positions' addresses are numbers, made [[references]]" finds no `OpConvertUToPtr` (run b03).
Q: `--follow 2`, or `--follow 0`?
A: `Setup` stops at its step 3, move: "InvalidArgument: --follow must be above 0 and at most 1" (`renders/options.out`).

**Also required.** The C++ `Move`, 24 bytes (`read` at 0, `written` at 8, `time` at 16, `follow` at 20), with its
`static_assert`, and the range for the compute stage. No run here changed either. App A's a10 and a12 to a14 show what
such mistakes do. An invocation past the last particle returns: 4096 is a multiple of 64, so no run reaches it. Both
checked only by reading.

**Write** `soup.comp`, `MakeMove`, `Move`, the option `--follow`, and the frame's dispatch.

@nudge
Which slot does frame f + 1 read? So which must frame f write?

@nudge
`mix(a, b, t)` is a + (b − a) t. Which of the two is particle i − 1's place, and which array is it read from?

@mine

@seen The shader [[moves]] the soup every frame, but nothing draws it: the bowl alone. 2 of 7 pass: the bowl's, and
the round head's, whose corner is the bowl too.

## Step 17 · The points: two addresses into one buffer {think sim=17}

`soup.vert` and `soup.frag`, and their pipeline, `"draw"`, the last step of `Setup`. Each frame, after the dispatch, a
barrier, then one draw of 4096 points, pushed the positions the frame wrote and the colours. Which particle a vertex
draws, and a corner of a point:

```
uint32_t v = 0;                                // the first vertex drawn
uint32_t j = 63 - v / 64;                      // 63: the last particle of a strand
uint32_t i = (v % 64) * 64 + j;                // 63: strand 0's last
v = 4095;                                      // the last vertex drawn
j = 63 - v / 64;                               // 0: a head
i = (v % 64) * 64 + j;                         // 4032: strand 63's head
float corner = std::hypot(0.05f - 0.5f, 0.05f - 0.5f);   // 0.636: gl_PointCoord (0.05, 0.05), a corner: discarded
```

**The contract.** `soup.vert`: vertex v draws particle (v % 64) × 64 + 63 − v / 64 at its place in the pushed array. A
head is 9 pixels across and the rest 4, each in its colour from the colours' address. `soup.frag` discards outside the
disc. `"draw"` builds a point-list pipeline with a vertex range of 24 bytes, and the device requires `largePoints`;
each frame records the barrier after the dispatch and draws 4096 vertices.

A point list draws each vertex as a square `gl_PointSize` pixels across, a pixel covered when its middle is inside
([Lesson 23](lesson:23#step-1), Step 1). The vertex shader must write the size, and a size other than 1 needs the
`largePoints` feature. `gl_PointCoord` is where in its square a fragment is, 0 to 1 each way
([Lesson 23](lesson:23#step-2), Step 2): discarding where it is more than 0.5 from (0.5, 0.5) leaves a disc. The compute
shader writes the positions and the vertex shader reads them: `RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25),
Step 25) from the compute stage's storage writes to the vertex stage's storage reads.

@byhand
Q: Vertex 64?
A: j = 62, strand 0: particle 62. The 64 heads are vertices 4032 to 4095, the last drawn, so no body covers a head.
Q: Every point 4 pixels across, the heads too?
A: "A head is 9 pixels across" reads (328, 377), whose middle is 3.35 pixels from strand 45's head at (331.85, 377.58): inside a point 9 across, outside one 4 across. 5 of 7 (run b11).
Q: `gl_PointSize` never written?
A: Stage 4: `VUID-VkGraphicsPipelineCreateInfo-topology-08773` (run b10).
Q: No `discard`?
A: (203, 86), inside the square of strand 16's head but outside its disc, is the head's colour: 6 of 7 (run b12).
Q: The points drawn from the array the frame read?
A: A frame late: 2 of 7 (run b08).

**Also required.** The heads drawn last: no run drew another order. The barrier: left out, the layer said nothing,
synchronization validation on, and every check passed (run b09); without it Vulkan lets the vertex shader read before
the compute shader has written. `largePoints`: without it every check passes and the layer says nothing (run b13). This
GPU draws points 9 across anyway, as [Lesson 23](lesson:23#step-7), Step 7 found for a point of size 4. All three
checked only by reading.

@details Deeper: why run b09 passed
Synchronization validation was on, with the setting `syncval_shader_accesses_heuristic` that the framework turns on
([Lesson 37](lesson:37#step-14), Step 14), without which layer 1.4.357 judges no shader's reads and writes at all. Why
the picture was right, this run does not show; a likely reason is that the course's GPU finished the dispatch before
the draw read the positions. Why the layer was silent, it does not show either. A likely reason is that synchronization
validation follows the accesses it can tie to a buffer (one bound in a descriptor, or named by a command), and these
positions are reached by address. No run here made the same mistake with the positions read through a descriptor.
@end

**Write** `soup.vert`, `soup.frag`, `MakeDraw`, `Draw`, `largePoints` in the device step, the barrier and the draw.

@nudge
`gl_VertexIndex` is an `int`. Which particle does the first vertex draw, and which the last?

@nudge
The barrier goes between two commands of the frame. Which two?

@mine

@seen Every check passes: the soup at time 150, 64 coloured strands swimming round the bowl, their heads drawn last.

# Run it

## Step 18 · Run it {quick}

```
RunApps.bat 75
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run on the course's
machine with the course's [[reference]] framework in place of yours. In a window, `RunApps.bat 75a window` and
`RunApps.bat 75b window`; both finished apps ran so on that machine, each capture checked against its spec
(`renders/window.out`):

@terminal renders/window.out 1-15

The runs here cannot show what a wrong address does on a GPU with memory of its own ({os|the crashes of Steps 2 and 6|the crashes of Steps 2, 4 and 6}). It
can be a lost device, a wrong picture, or by luck the right one. Nor can they show whether your GPU reads the nodes and
the soup right when they are not on a multiple of 16 (Steps 9 and 15). Run both apps on your GPU too.

Then play: App A takes `--frames 400`, or `--trail 2000` for longer loops; App B `--follow 0.2` for long strands, or
`--frames 600`. Each ran here with no validation error (`renders/options.out`). The checks were worked out for the
defaults only.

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
