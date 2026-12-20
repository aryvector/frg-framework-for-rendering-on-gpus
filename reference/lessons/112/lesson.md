lesson: 112
title: Verifying GPU-driven results
emoji: ✅
kind: Shader
time: about three hours: ten minutes of warm-up, thirty of reading with measurements, then ten steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 111, about ten minutes. A colleague's rank puts every object one slot late. Before you open a
hint, say whether an object is one of the objects that come before it.

@fixit 111a

# Before you start

@outcome
Two apps that check what the GPU decided for itself, on your framework, and `RunApps` checks both. App A is a harbour
at night. A compute shader culls 200 boats to a lighthouse's beam. A frame later the CPU reads the survivors back and
counts each boat in the list. It compares the counts with its own reference, worked out in `double`, with the band
where the GPU's `float` arithmetic may go either way. A map from above shows every boat in the colour of its verdict,
three faults planted on purpose among them. App B is a starry sky in a telescope. The GPU writes one draw command for
each kind of star. A pipeline statistics query around the one indirect call counts what the draws did, and the app
audits that against what the CPU expects. A second pass with one number wrong on purpose must be
caught. Measured first, on the course's GPU: a check that counts each object in a list, against the same check on the
CPU, with the list read in both directions, and with each of three mistakes.

**Time:** about three hours. Ten minutes of warm-up, thirty of reading with measurements, then ten steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · The right objects, each once {background}

Lesson 107 checked that the commands a culling pass wrote are well formed: ranges inside the list, no slot shared,
every [[id]] an object. A list can pass all of that and still be wrong: an object that should be drawn is not in it, an
object that should be culled is, or one object is in it twice. Each is a culling bug, and each leaves a frame that looks
almost right.

The check needs a reference: for each object, whether it is visible. It is worked out a way you trust:
Lesson 85's culling test on the CPU, as Lesson 93's measurement did. Then one invocation for each object counts its
appearances in the GPU's list and compares the count with the reference's flag. Lesson 93's `ValidateGeneratedDraws`
does the same on the CPU (Step 9, its `times`). The check can run on the GPU, where the list is, and read back only a
pixel for each object, as Steps 2 and 3 measure. Or the list can be read back and checked on the CPU a frame later, as
App A does.

- **Missing**: visible, counted 0. On screen, a hole.
- **Drawn though culled**: not visible, counted 1. The pixels may be right; the work is wasted, and the culling test
  and the reference disagree.
- **Drawn twice or more**: counted more than 1. Right until blending doubles it; the cost is doubled in any case.

@figure counts

A count does not depend on where in the list an object is. Lesson 93, Step 2: the order in which invocations take their
slots is not defined, so the same objects can come in another order on another GPU, or in another run.

## Step 2 · Measured: the check, against the CPU {background}

`frame.bin` is a test frame made for this lesson, every number in it drawn in Step 1's figure. It holds 32 objects,
22 of them visible, and a list of 23 written in its own order, with one of each fault: object 6 missing, object 0
drawn though culled, object 3 twice. One program of this lesson's, in plain Vulkan, runs the check in a
compute pass writing a 32 by 1 report. It also runs it on the CPU, and again reading the list from its end.
Everything it printed is in `renders/make.out`:

@terminal renders/make.out 1-10

The report and the CPU agree on all 32 pixels: three flagged, each for its own fault. Read from its end, the list gives
the same report: the check counts (Step 1). Measured with validation layer 1.4.357 on lavapipe (llvmpipe, a software
GPU that runs shaders on the CPU), the course's GPU. The same holds for
Step 3's lines.

## Step 3 · Measured: three mistakes {background}

The check changed one way at a time:

@terminal renders/make.out 11-20

@figure report

Compared position by position with the reference's list, the visible objects in index order, the check flags 22
objects: every visible one, since not one of them sits in the same slot in both lists. Two of the 22 have a fault;
20 were drawn exactly once, as they should be. Object 0, drawn though culled, is not flagged, since the reference's
list has no slot for it.

@figure positions

Asked whether each object was drawn, not how many times, the check passes object 3, drawn twice. Asked only about
missing objects, it passes object 3 and object 0. Only a check of the checker shows such a mistake:

- against the same rules worked out another way, as here;
- against itself with the list in another order, as case 2 of Step 2 does;
- with faults planted on purpose, as both apps do (Step 4).

The validation layer (1.4.357, its synchronization validation off) reported no VUID or UNASSIGNED message in any run,
the messages the program's messenger counts (the last line of the output above). To the layer, every list here is a
valid buffer of numbers.

## Step 4 · Two apps: a harbour checked, a telescope audited {background}

A GPU-driven frame can be wrong in two ways the picture hides. It can draw the wrong objects: one missing, one that
should have been culled, one twice. Or it can do the wrong amount of work: commands that read more vertices, or more
[[instances]], than the scene has. The two apps take one each, and each checks the GPU against the CPU.

**App A, a harbour checked.** A lighthouse's lamp is a camera, and its beam is the camera's view volume: Lesson 85's
six planes. Each is a row of the camera's matrix or a sum or difference of two
([Lesson 85](lesson:85#step-5), Step 5). A compute shader culls 200 boats against them, each boat a sphere, and every
boat it keeps takes a slot of a list from an atomic count ([Lesson 85](lesson:85#step-3), Step 3). A frame later the
CPU reads the list back and counts each boat in it, as Step 1's check does. It compares the counts with its own
reference: the same planes and boats, the same test, in `double`.

Here the reference meets Lesson 53's question of what counts as right. Which boats the GPU keeps is a count: exact. But
whether one boat is kept is decided by a `float` sum. The GPU may round each of its operations up or down, since the
culling shader declares no rounding mode (`renders/modes.out`: its only execution mode is its workgroup size). So
the reference has three answers, not two: keep, cull, and either, for a boat whose margin is inside a band worked out
from the arithmetic. Inside the band either answer is right; outside it, only one is. Step 11 works the band out.

`RunApps` runs App A with `--faults planted`: the culling leaves out boat 6, keeps boat 7 and keeps boat 8 twice. The
checks read those three boats' colours on the map, and six more placed by hand, one well inside the beam and five at
its edges.

**App B, a telescope audited.** A starry sky seen through a telescope. A compute shader keeps the stars the [[view]]
touches and writes one instanced draw command for each of four kinds of star. It uses Lesson 93's three phases, count,
prefix sum and place ([Lesson 93](lesson:93#step-1), Step 1). One `vkCmdDrawIndirect` draws them. The CPU never
sees those commands. It can see what they did: a pipeline statistics query ([Lesson 81](lesson:81#step-3), Step 3)
around the call counts the vertices input assembly read, the triangles it made, and the times the vertex shader ran.
The CPU's own answer is Lesson 93's reference, `GenerateInstancedDraws`, for the stars it keeps: each command's
vertices times its [[instances]], a triangle every three. Vertices and triangles must equal it. The vertex shader is
another kind of answer. Vulkan 1.4.357 says only that it "must be executed at least once for each vertex specified
by a drawing command". So the audit asks for at least as many runs as vertices, never exactly.

@figure audit

To show that the audit can fail, the app runs the generator a second time with one number wrong on purpose: mesh 0's
commands one triangle too long. It draws that pass small in the panel's corner, inside a second query, and audits
it against the same expected numbers. Its vertices and triangles lamps must be red. Its vertex shader lamp
stays green: more runs than vertices is still "at least", and a bound from below cannot see work added.

On the course's GPU, lavapipe (Step 2), each count was exactly what the commands ask for: an audit like App B's is a
test of one GPU against itself.

@details Deeper: how far the statistics can be trusted
The specification (Vulkan 1.4.357) says little: "These values are intended to measure relative statistics on one
implementation. Various device architectures will count these values differently", and "tile-based rendering devices may
need to replay the scene multiple times, affecting some of the counts". It also says "it is implementation-dependent
when and if results of vertex shading are reused, and thus how many times the vertex shader will be executed".
Lavapipe's counts were exact here (the lines below, and Lesson 81, Step 3); on another GPU, measure them first.
@end

@image 112a-step-11.png,112b-step-16.png App A (left): the harbour from above, the beam lit; amber where the rounding may go either way, red, yellow and magenta the three faults found. App B (right): the sky through the telescope, and under it the two audits, the sky's all green, the planted pass's caught on its vertices and triangles, its small picture in the corner.

What the two finished apps logged, each run as `RunApps` runs it (`renders/appvariants.out`):

@terminal renders/appvariants.out 10-10

@terminal renders/appvariants.out 20-21

Boat 0 is the one either way, and the GPU left it out. The three planted faults are found by boat. The 113 boats to
keep, less boat 6, plus boat 7 and boat 8's second slot, make the 114 the GPU kept. In App B, 80 stars are in
[[view]]; the sky's draws read exactly the 2820 vertices the CPU expects, and the planted pass 54 more, three for each
of the 18 four-pointed stars in [[view]].

## Step 5 · Measured: what each mistake looks like {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the reference framework and
validation layer 1.4.357. Each mistake is a patch in `renders/variants/`; all they printed is in
`renders/appvariants.out`. A mistake shows in one of three ways:

- stage 3 stops, because the compiled shader lacks an instruction the spec looks for;
- stage 4 stops, because the layer reported an error;
- stage 5 fails some checks of the picture.

The build steps' By hand answers say what each run showed: when `RunApps` stops on your app, find its
words there.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to: this lesson's (112), or an older one the apps use.

| Run | Lesson | The change | Where `RunApps` stops |
|---|---|---|---|
| a01 | 112 | the list compared slot by slot with the reference's, in boat order | stage 5, 6 of 9 |
| a02 | 112 | whether a boat is in the list, not how many times | stage 5, 8 of 9 |
| a03 | 112 | only missing boats looked for | stage 5, 7 of 9 |
| a14 | 112 | the list read back without `Invalidate` | passes, 9 of 9 |
| a15 | 112 | no barrier from the culling to the host | passes, 9 of 9 |
| a04 | 53 | the reference compared exactly: no band | stage 5, 8 of 9 |
| a05 | 53 | a guessed tolerance, 0.05, for the band | stage 5, 8 of 9 |
| a06 | 85 | the centre alone tested, the radius left out | stage 5, 8 of 9 |
| a07 | 85 | the near plane as OpenGL's, row 3 + row 2 | stage 5, 8 of 9 |
| a08 | 85 | the top plane left out | stage 5, 8 of 9 |
| a09 | 85 | the far plane left out | stage 5, 8 of 9 |
| a13 | 85 | the planes not scaled to a normal of length 1 | stage 5, 6 of 9 |
| a10 | 85 | the count never set back to 0 | stage 5, 6 of 9 |
| a11 | 85 | the slot the boat's own number, no `atomicAdd` | stage 3 |
| a12 | 85 | no barrier from the fill to the culling | stage 4 |
| b10 | 112 | the expected vertices without the [[instances]] | stage 5, 10 of 13 |
| b11 | 112 | the expected triangles as many as the vertices | stage 5, 12 of 13 |
| b12 | 112 | the vertex shader judged exactly, not at least | stage 5, 12 of 13 |
| b13 | 112 | the fault never planted | stage 5, 11 of 13 |
| b01 | 81 | the queries never reset | stage 4 |
| b02 | 81 | each query ended before its draw | stage 5, 8 of 13 |
| b03 | 81 | one query around both passes | stage 5, 7 of 13 |
| b04 | 81 | the device made without `pipelineStatisticsQuery` | stage 4 |
| b05 | 93 | every range one count late | passes, 13 of 13 |
| b06 | 93 | no prefix sum: every range from slot 0 | stage 5, 9 of 13 |
| b07 | 93 | each star placed at its own number | stage 5, 8 of 13 |
| b08 | 93 | no `barrier()` between the count and the prefix sum | stage 5, 4 of 13 |
| b09 | 93 | every star kept | stage 5, 9 of 13 |
| b14 | 93 | the barrier after the generator not reaching the indirect read | stage 4 |
| b15 | 93 | the draws buffers without indirect-buffer usage | stage 4 |
| b16 | 93 | no `barrier()` at all | stage 3 |
| b17 | 93 | plain adds for the counts and the slots | stage 3 |

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has mistakes that are
caught. Three pass. Without `Invalidate` (a14) and without the barrier to the host (a15), App A still read the list
right. This GPU's memory is coherent, which is why `Invalidate` changes nothing here; why the missing barrier changes
nothing was not measured: lavapipe runs the shaders on the CPU, and the layer reported nothing. And the ranges one
count late (b05): each command reads the very slots its own stars were placed in. So the amounts are the same and the
audit cannot see it, and the four stars the checks read were drawn. That is the audit's limit, and App A's kind of
check is the answer to it: statistics count work, not which objects did it.

Which boats a01 flags depends on the order the GPU wrote the list in, which is not defined. In the kept run its line
calls 111 boats missing, boat 6 and boats 9, 10, 15 and on (`renders/appvariants.out`, run a01). The three checked
boats came out as Step 10 says (boat 9 red, 7 grey, 8 green).
Another order would name other boats: checked only by reading.
@end

# Part 2 · Where the code goes

## Step 6 · Two apps, their files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/112a/Source/` (new) | `main.cpp`, `Harbour.hpp`, `Harbour.cpp`, `Shaders/cull.comp`, `Shaders/sea.vert`, `Shaders/sea.frag`, `Shaders/boat.vert`, `Shaders/boat.frag` | 7 to 11 |
| `Apps/112b/Source/` (new) | `main.cpp`, `Telescope.hpp`, `Telescope.cpp`, `Shaders/generate.comp`, `Shaders/sky.vert`, `Shaders/sky.frag`, `Shaders/star.vert`, `Shaders/star.frag` | 12 to 16 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its options, its checks), and
`expected.spec`, the checks. Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses,
`ExecuteIteration` records and submits one frame, and `main.cpp` is the one line that runs it. App A also uses
Lessons 53 and 85, and App B Lessons 81 and 93, each named where it is needed.

`RunApps.bat 112` runs both apps, App A and then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 112a` runs only App A. The spec of App A has `RunApps` pass the app
`--frames 3 --faults planted`, and App B `--frames 2`. Run `RunApps.bat 112a` before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · App A: the app, its option, and the night sea {quick sim=7}

App A's first form runs: the class, its one option, a device that can draw and dispatch, and each frame the night sea.
By numbers:

```
VkClearColorValue night = Common::Colour::FromHex(0x0A1628u).AsClearColor();  // 0.039, 0.086, 0.157, 1: each byte over 255
uint32_t pushed = static_cast<uint32_t>(Harbour::Faults::Planted);            // 1: what the culling is pushed for planted
```

**The contract.** `Setup` runs one step, `"device"`: a queue family that can draw and dispatch. Each frame clears the
target to the night sea, `0A1628`, leaves it in `FinalLayout()`, and submits once.

`main.cpp` hands the class to `FRG::Framework::Run`, which parses the options, calls `Setup` once and
`ExecuteIteration` once a frame ([Lesson 37](lesson:37#step-21), Step 21). The spec passes `--faults planted` from the
first run, and an option the app has not declared is refused before anything is made, with exit code 2
([Lesson 37](lesson:37#step-17), Step 17). So the constructor declares it now with `AddChoiceOption`
(`Framework/App.hpp`): a table of names and the value each stands for, a variable to write the choice into, and the
default's name. Step 8 pushes the choice to the culling as a number, so the enumeration `Faults` lists `None` and
`Planted` in that order, as `uint32_t`: `none` is 0, `planted` 1.

`RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order and stops at the first that fails. The
first is `CreateDevice` given a `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16). The set's
`GraphicsOperations()` and `ComputeOperations()` ask for a queue family that can draw and dispatch. The target starts
every frame in `UNDEFINED`: `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14) takes it to
`COLOR_ATTACHMENT_OPTIMAL` for the rendering's clear, and after it to `FinalLayout()`.

@byhand
Q: The enumeration declared `Planted` first, then `None`?
A: `--faults planted` would push 0, and Step 8's culling plants its faults only for 1: the three planted boats would be right, and their checks would fail. No run was made of it: checked only by reading.
Q: The target left in `COLOR_ATTACHMENT_OPTIMAL` after the rendering?
A: The framework reads the target from `FinalLayout()` (`Framework/App.hpp`, `TargetImage::FinalLayout`); Lesson 56 measured a target left in another layout: stage 4 stops.

**Also required.** The class `Apps::Harbour` in `Source/Harbour.hpp` and `Source/Harbour.cpp`, `main.cpp` only
running it (the README's names; stage 2 builds every `.cpp` of `Source/`). The clear stored (`STORE`): the framework
reads the target after the frame. One `Submit` a frame: a second is refused by `Submit` itself, with
`InvalidArgument` (`Framework/App.hpp`, `Frame::Submit`).

**Write** `main.cpp`, `Harbour.hpp` and `Harbour.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be [[moved]]. So make it,
call its setters, then move it into the function that keeps it.
@end

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 8 writes.

## Step 8 · The boats, the beam's planes, and the culling {think sim=8}

A new shader, `Shaders/cull.comp`, and in the app the scene it culls and the commands that run it once a frame.

**The maths, whole.** The lamp at (0, 4, 34) looks north, along -z. Its camera is `Common::Perspective` of a field
of [[view]] of 50 degrees (the function takes radians), aspect 1.6, near 1 and far 64, times `Common::LookAt` from
the lamp to the lamp plus (0, 0, -1). Lesson 85's six planes come from that matrix's rows
([Lesson 85](lesson:85#step-5), Step 5):

- row 3 plus row 0 (left) and minus it (right);
- row 3 plus row 1 (top) and minus it (bottom);
- row 2 alone (near: Vulkan's depth starts at 0);
- row 3 minus row 2 (far).

Each is divided by the length of its first three numbers, so that for a plane q and a point c the sum

- s = q.x c.x + q.y c.y + q.z c.z + q.w

is the distance of c inside the plane: negative outside. A boat is a sphere, a centre and a radius r. When s is below
-r on any plane, no part of the sphere is inside that plane, and the boat is culled; a sphere that crosses a plane is
kept. Every kept boat takes the next slot of the list: `atomicAdd(count, 1u)` returns the count before it adds
([Lesson 85](lesson:85#step-3), Step 3), and the boat writes its number there if the slot is below 400.

One invocation a boat: with a local size of 64, (200 + 63) / 64 groups. Boat 0's radius is worked out, in `double`, as
minus the left plane's sum at its centre, so that its sphere touches that plane to within one rounding: Step 11 needs
such a boat. The rest of the 200 are the README's.

The planes and the test, worked out on the CPU:

```
glm::vec3 lamp{0.f, 4.f, 34.f};                           // the lamp: the camera's eye
std::array<glm::vec4, 6> planes = BeamPlanes(lamp);       // planes[0], the left: normal (0.802, 0, -0.598), distance 20.332
std::vector<Harbour::Boat> boats = MakeBoats(planes);     // 200 boats: the README's ten, then 190 from the seed 112
float r0 = boats[0].radius;                               // 1.309: minus the left plane's sum at (-27, 0, 0)
float s6 = Sum(planes[0], boats[6].centre);               // -0.957: boat 6's centre is 0.957 outside the left plane
bool kept6 = KeptByShader(boats[6], planes);              // true: -0.957 is not below -1, minus its radius
float s4 = Sum(planes[5], boats[4].centre);               // -2.000: boat 4's centre is 2 beyond the far plane
bool kept4 = KeptByShader(boats[4], planes);              // false: -2 is below -1
std::vector<uint32_t> list = Culled(boats, planes, true); // 114 slots: the 113 the test keeps, less 6, plus 7, plus 8 again
uint32_t groups = (200u + 63u) / 64u;                     // 4 groups: 256 invocations, of which the last 56 have no boat
```

(`BeamPlanes(lamp)` is the six planes above, `MakeBoats(planes)` the README's boats, `Sum(q, c)` the shader's sum in
`float`, and `KeptByShader(b, planes)` its test on all six planes. `Culled` is the list the shader writes, with the
faults when its last argument is true, its boats in number order. On the GPU the order is the GPU's.)

@question -20.48 0.01
**Boat 7.** Boat 7 is at (-36, 0, 20). What is its sum on the left plane, (0.802, 0, -0.598, 20.332), to two places?
@hint
Three products and the distance; the y product is 0.
@worked
0.8015 x -36 - 0.5980 x 20 + 20.3318 = -28.854 - 11.960 + 20.332 = -20.48: far below -1, so the test culls it, and
only the planted fault keeps it.
@end

@question 0.061 0.001
**Across an edge.** Boat 3, radius 1, has the sum -0.939 on the right plane. How far inside that plane does its sphere
reach?
@hint
The sum is the centre's distance; the sphere reaches a radius further.
@worked
-0.939 + 1 = 0.061: the centre is outside and the sphere crosses the plane, so the boat is kept.
@end

@question -0.4 0.001
**The moth.** Boat 1 is at (0, 4, 33.4), radius 0.3. The near plane is (0, 0, -1, 33). What is its sum there?
@hint
Only z counts.
@worked
-33.4 + 33 = -0.4, below -0.3: culled by the near plane, though it is inside the other five.
@end

@question 1616 0
**The list's bytes.** The count, three words of padding and 400 slots, each a 4-byte `uint`. How many bytes?
@hint
Count the words first.
@worked
(4 + 400) x 4 = 1616.
@end

**Write** `cull.comp` as the README gives it:

- version 450, a local size of 64;
- the struct `Boat`, a `vec3` centre and a `float` radius (16 bytes in std430);
- at set 0, binding 0 the boats, `readonly`, and binding 2 the list (`uint count`, three `uint` of padding,
  `uint ids[]`);
- the push block, six `vec4` planes and a `uint` faults flag.

Its edge cases:

- an invocation past boat 199 returns at once;
- a sphere that crosses a plane is kept, only one wholly outside is culled;
- the sum written as three products and their sum, in that order;
- the slot from `atomicAdd` on the count, never the boat's number;
- a slot of 400 or more writes nothing;
- with the flag 1, boat 6 left out, boat 7 kept, and boat 8 given a second slot.

**The contract.** Two steps after `"device"`: `"scene"` works out the six planes and the boats and makes the buffers
`"boats"` and `"list"`; `"culling"` makes the set the shaders share and the culling's pipeline. Each frame, before the
rendering: the count filled with 0, a barrier, the culling dispatched in 4 groups, and a barrier to the host.

The tools, from older lessons:

- `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19);
- a set layout ([Lesson 30](lesson:30#step-11), Step 11) and an allocator ([Lesson 30](lesson:30#step-18), Step 18);
- `DescriptorWriter` ([Lesson 31](lesson:31#step-11), Step 11);
- `ComputePipelineBuilder` ([Lesson 55](lesson:55#step-13), Step 13);
- `Sync::RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25) and `Resources::RecordHostReadBarrier`
  ([Lesson 26](lesson:26#step-15), Step 15).

The barrier after the fill goes from `ALL_TRANSFER`'s transfer write, which covers a fill
([Lesson 85](lesson:85#step-4), Step 4), to the compute shader's storage read and write. The one after the
dispatch, from the compute shader's storage writes to the host, is the first link of Step 10's read-back.

@byhand
Q: The near plane as OpenGL's, row 3 + row 2?
A: Boat 1, the moth nearer than the near plane, is kept and green: 8 of 9 (run a07).
Q: The top plane left out?
A: Boat 2, the kite above the beam, is kept and green: 8 of 9 (run a08).
Q: The far plane left out?
A: Boat 4 is kept and green: 8 of 9 (run a09).
Q: The planes not divided by the lengths of their normals?
A: Each sum is no longer a distance. Boats 3 and 6 are culled, grey, and boat 4 is kept, green: 6 of 9 (run a13).
Q: The centre alone tested, the radius left out?
A: Boat 3, whose centre is 0.94 outside the right plane and whose sphere crosses it, is culled: red, called missing, 8 of 9 (run a06).
Q: The slot the boat's own number, no `atomicAdd`?
A: Stage 3's check "Each survivor takes its slot from the count" looks for the instruction: "OpAtomicIAdd does not appear in the compiled shader", and stage 3 stops (run a11).
Q: The count never set back to 0?
A: From the second frame the list holds every slot of the frame before and then the same again. Every boat kept is in it twice, and boats 3, 7 and 9 are magenta, 6 of 9 (run a10).
Q: No barrier from the fill to the culling?
A: Stage 4 stops: layer 1.4.357 reports "vkCmdDispatch(): WRITE_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT writes to VkBuffer 0xa000000000a[list], which was previously written by vkCmdFillBuffer." once a frame (run a12).
Q: No barrier to the host after the dispatch?
A: All five stages pass on lavapipe, which runs the shaders on the CPU, and the layer reported nothing (run a15); why the read still came out right was not measured. Checked only by reading.

**Also required.** In `Harbour.hpp`, `Boat` (a `glm::vec3` centre and a `float` radius, 16 bytes) and `Beam` (a
`std::array` of six `glm::vec4` and a `uint32_t` faults flag, 100 bytes), each with a `static_assert` of its size. The
list of storage and transfer-destination usage (the fill writes it), host-visible because the CPU reads it. The set
layout of three storage buffers, bindings 0 to 2, for the compute and the vertex stages. Binding 1, the verdicts, is
Step 9's, and the boats' vertex shader reads the same set. The allocator one set of three storage buffers; the
culling's push range the compute stage's, the size of `Beam`.

**Write** `cull.comp`, `Boat`, `Beam`, the boats and the planes, the steps `"scene"` and `"culling"`, and the frame's
fill, barriers and dispatch.

@details Need a reminder? A glm matrix's rows
A `glm::mat4` is kept as four columns: `m[3]` is column 3. `glm::transpose(m)` swaps rows and columns, so its `[3]` is
row 3 of `m`. Adding two such `glm::vec4` adds them number by number.
@end

@nudge
The test asks about the sphere, not the centre. What does the sum compare with?

@nudge
256 invocations run for 200 boats. What must the last 56 do before anything else?

@nudge
The shader only adds to the count. What has to happen to the count each frame before the dispatch, and what must stand
between the two?

@mine

@seen Stage 3 now passes, and the app runs: the map is still the night sea, so every check of the picture fails.

## Step 9 · The map: the sea, the beam, and every boat {think sim=9}

Four small shaders and one more step of `Setup`, `"map"`: the sea lit where the beam reaches it, and every boat as a
disc in the colour of its verdict. By numbers:

```
glm::vec2 middle6 = (glm::vec2(-19.1f, 10.f) + 40.f) * 6.4f;       // (133.76, 320): boat 6's middle, in pixel (133, 320)
glm::vec2 ndc6 = glm::vec2(-19.1f, 10.f) / 40.f;                   // (-0.4775, 0.25): where boat.vert puts its centre
float half1 = std::max(0.3f, 0.5f) * 6.4f;                         // 3.2 pixels: boat 1, radius 0.3, drawn at 0.5
uint32_t last = 200u - 1u - 199u;                                  // 0: instance 199, drawn last, is boat 0
glm::vec3 kept = Common::Colour::FromHex(0x4ADE80u).AsVec3();      // 0.290, 0.871, 0.502: boat.frag's colour for Kept
```

**The contract.** A step `"map"` after `"culling"` makes the verdicts buffer, 200 values of `Unchecked`, writes it to
binding 1 of the set, and makes two graphics pipelines, the sea and the boats. Inside each frame's rendering: the sea
over the whole target, then one draw of 6 vertices and 200 [[instances]], the boats.

The map is the world from above, north up: x and z from -40 to 40 fill the target, so (x, z) is at (x / 40, z / 40) in
normalised device coordinates. The sea is the one triangle over the whole target of [Lesson 63](lesson:63#step-16), Step
16. Its fragment shader, pushed the culling's six planes, lights a ground point (x, 0, z) inside all six. So the lit
wedge is where the test keeps a point of the sea. No check reads the sea: checked only by reading.

The boats are one instanced draw with no vertex buffer, where [[instance]] k is boat 199 - k, read from binding 0. Its
six vertices are the corners of two triangles round its (x, z). The fragment shader keeps the disc and paints
it the verdict's colour, read from binding 1 in the vertex shader and passed on `flat` (one value for the whole
triangle, not blended). Until Step 10 writes the verdicts, every boat is `Unchecked`, 0.

@byhand
Q: Boat 3 is at (34, 0, -10). Which pixel do the checks read for it?
A: (74 x 6.4, 30 x 6.4) = (473.6, 192): pixel (473, 192), the spec's.
Q: Instance k drawn as boat k, so boat 0 drawn first?
A: Worked out apart from the app (`renders/cover112.out`): of the other 199 boats, only boat 117's disc lies on a checked boat's middle, boat 4's, and both are culled, the same grey. Boat 0's middle is covered by none, so no check sees the order. Checked only by reading.
Q: Boat 1 drawn at its own radius, 0.3?
A: 1.92 pixels; its middle pixel (256, 469), 0.56 from its centre, would still be inside 0.75 of it, the verdict's own colour. No run made it: the 0.5 is the README's, so a small boat stays visible on the map.
Q: The verdicts' binding never written?
A: The boats' shader reads binding 1 from the first frame. The rule, in Vulkan-Docs 1.4.357's words: "Descriptors in each bound descriptor set, specified via vkCmdBindDescriptorSets, must be valid if they are accessed as described by descriptor validity by the VkPipeline bound to the pipeline bind point used by this command" (`VUID-vkCmdDraw-None-08114`). No run here drew with it unwritten: checked only by reading.

**Also required.** In `Harbour.hpp`, the enumeration `Verdict` as `uint32_t`: `Unchecked`, `Kept`, `Culled`,
`Either`, `Missing`, `Extra`, `Twice`, in that order, and `boat.frag`'s seven colours in the README's order. The sea's
pipeline with a push range for the fragment stage, the size of `Beam`; the boats' with the set layout; both with no
face culling and the target's format. `frame.SetViewportAndScissor` before the draws; the boats drawn after the sea, in
the same rendering.

**Write** `sea.vert`, `sea.frag`, `boat.vert`, `boat.frag`, `Verdict`, the step `"map"` and the two draws.

@nudge
The map's x runs from -40 to 40 across the whole target. What does the vertex shader divide a map position by?

@nudge
Which instance must be boat 0, for it to be drawn on top of every other?

@mine

@seen No check passes yet: every boat is unchecked, `64748B`, and the checks read the check's colours.

## Step 10 · The check: each boat counted in the list {think sim=10}

The check runs on the CPU at the start of each frame after the first. It reads back the previous frame's list and
counts each boat's appearances. Each boat gets a verdict from its count and the reference. A short list, by hand:

```
std::vector<uint32_t> list = {8u, 3u, 8u, 9u, 7u};                    // five slots, in the GPU's order; boat 6 in none
std::vector<uint32_t> times = Times(list);                            // boat 8: 2; boats 3, 9 and 7: 1; boat 6: 0
Harbour::Verdict v8 = VerdictOf(times[8], Exact(boats[8], planes));   // Twice: asked first, whatever the reference says
Harbour::Verdict v3 = VerdictOf(times[3], Exact(boats[3], planes));   // Kept: keep, and once
Harbour::Verdict v7 = VerdictOf(times[7], Exact(boats[7], planes));   // Extra: cull, and once: kept though culled
Harbour::Verdict v6 = VerdictOf(times[6], Exact(boats[6], planes));   // Missing: keep, and 0 times
Harbour::Verdict v0 = VerdictOf(0u, Exact(boats[0], planes));         // Missing: the exact reference keeps boat 0
```

(`Times(list)` counts each boat's appearances, `VerdictOf(times, should)` asks the questions in their order, and
`Exact(b, planes)` is the reference without a band. All three in C++.)

**The contract.** `Check` invalidates the list and counts each boat's appearances over its first `min(count, 400)`
slots. It gives each boat a verdict from its count and the reference, writes the 200 verdicts into their buffer and
flushes it, and logs one line when what it found changes. `ExecuteIteration` calls it first in every frame above 0,
and returns its error.

With one frame in flight, the default (`SetFramesInFlight` in `Framework/App.hpp`; the app never calls it), the
framework waits for each frame's fence before the next frame begins (`Frame`). So at the start of frame N, frame
N - 1's culling has finished, and Step 8's barrier has made its writes available to the host. `Invalidate`
([Lesson 16](lesson:16#step-13), Step 13) makes them visible where the memory is not coherent. Frame 0 has nothing to
check. The list is in the GPU's own order (Step 1), so the check counts, never compares by position. The slots start at
word 4, after the count and its padding; a number of 200 or more names no boat. The reference is Lesson 53's: written
apart from the shader, in `double` ([Lesson 53](lesson:53#step-2), Step 2). It gets the very `float` planes and
boats the GPU got, so the two can differ only in the arithmetic. The verdicts are written and flushed
([Lesson 16](lesson:16#step-13), Step 13) before the frame is submitted. So this frame's boats show the check of the
previous frame's list: `RunApps` captures frame 2, which shows the check of frame 1.

@byhand
Q: The list compared slot by slot with the reference's survivors, in number order?
A: Nearly every boat is called missing or kept though culled: boat 9, kept once as it should be, is red, boat 7 grey and boat 8 green, 6 of 9 (run a01).
Q: Asked only whether a boat is in the list, not how many times?
A: Boat 8, planted twice, is green: 8 of 9 (run a02).
Q: Only missing boats looked for?
A: Boat 7, planted kept though culled, is grey, and boat 8 green: 7 of 9 (run a03).
Q: A list whose count is 3, holding 3, 300 and 3?
A: Boat 3 is counted twice: `Twice`. 300 names no boat. It is one stray, and the line says "1 slots name no boat" (the finished app's words; no run here printed them). Checked only by reading.
Q: A count of 450?
A: Only the 400 slots are read, and the line says "the count is past the list's 400 slots" (the finished app's words; no run here printed them: checked only by reading).
Q: The list read without `Invalidate`?
A: All five stages pass (run a14; Step 5 says why). Checked only by reading.

**Also required.** In `Harbour.hpp`, the enumeration `Should`: `Keep`, `Cull`, `Either` (Step 11 gives `Either` its
use). The verdicts written with `Write` of the vector as bytes, then `Flush`, each returning its error; no run was made
without the `Flush` (Deeper, below). The line logged at Info, in the finished app's words (the README asks for what it
holds, not its words):

- "the GPU kept N; the reference: K to keep, E either way, C to cull";
- then "; the count is past the list's 400 slots" and "; S slots name no boat" when they hold;
- then each fault ("; boat i missing", "; boat i kept though culled", "; boat i kept T times") or "; no faults".

Logged only when it differs from the last. No check reads the log: checked only by reading.

**Write** `Should`, `Check`, the reference without a band, and the call at the start of the frame.

@details Deeper: why the flushed verdicts reach this frame's draw
When command buffers are submitted, "it defines a memory dependency with prior host operations, and execution of
command buffers submitted to the queue" (Vulkan-Docs 1.4.357, "Host Write Ordering Guarantees"). So host writes made
before the submit are seen by its commands, once `Flush` has made them available where the memory is not coherent
(Lesson 16). Checked only by reading: the memory of the course's GPU is coherent.
@end

@details Need a reminder? std::as_bytes and std::span
`std::span(v)` [[views]] a vector's elements as a range; `std::as_bytes` of a span [[views]] the same memory as
`std::byte`s, `sizeof` of an element times their number. A function that copies bytes into a buffer takes that, whatever
the element's type.
@end

@nudge
`MappedData()` gives you a `void*`. As what must you read it, and where does slot 0 start?

@nudge
A boat in the list twice that the reference keeps: which question must come first, so it is not called fine?

@nudge
At frame 0, what list is there to read?

@mine

@seen Eight checks pass. Boat 0 is red: the exact reference keeps it, and the GPU left it out (Step 4). Step 11 gives it its band.

## Step 11 · The band: where the rounding may decide {think sim=11}

The reference gets its third answer. For each plane it works out, beside the margin, how far the GPU's `float` sum can
be from it; a boat inside that band on some plane, and certainly outside none, is "either". By numbers:

```
double m0 = Margin(boats[0], planes[0]);     // 0.0000: boat 0's sphere touches the left plane
double b0 = Bound(boats[0], planes[0]);      // 2.58e-05: 10 u times 43.28, the sum of its five terms' sizes
Harbour::Should s0 = Reference(boats[0], planes);  // Either: inside the band on the left plane
double m6 = Margin(boats[6], planes[0]);     // 0.0432: boat 6's sphere is 0.043 inside the left plane
Harbour::Should s6 = Reference(boats[6], planes);  // Keep: above its bound on every plane; on the left, 2.54e-05
double m1 = Margin(boats[1], planes[4]);     // -0.1000: boat 1 is nearer than the near plane
Harbour::Should s1 = Reference(boats[1], planes);  // Cull: below minus its bound, 3.98e-05
```

(`Margin(b, q)` is the sum of the five terms below; `Bound(b, q)` is 10 u times the sum of their sizes; `Reference`
is this step's, in C++. Boats 0 to 9, each with its least margin and the bound there: `renders/model112a.out`, worked
out apart from the app in numpy.)

**The contract.** `Reference` returns `Cull` when the margin on any plane is below minus that plane's bound, `Keep`
when the margin on every plane is above its bound, and `Either` otherwise.

The shader's sum has five terms: the three products, the distance q.w and, compared with it, the radius. Each of its
three multiplies and three adds, and the comparison with the radius counted as a fourth add, may be off by up to 2 u of
its result, and in any order. Here u = 2^-24 ([Lesson 53](lesson:53#step-4), Step 4). So 10 u times S, the sum of the
five terms' sizes (their absolute values), bounds the whole sum's error.

@details Deeper: where 10 u comes from
The specification (Vulkan 1.4.357) makes every multiply and add "correctly rounded" (Lesson 53, Step 3 quotes its
table). A result is rounded to the nearest `float` only if the shader declares a rounding mode, and this one declares
none (`renders/modes.out`). So the GPU may round each result up or down: each is off by less than one ULP, the gap
between a `float` and the next, which is at most 2 u of the result. The specification also lets the GPU "rearrange
floating-point operations using any of the mathematical properties governing the expressions in precise arithmetic".
So the bound must hold in any order, and with the comparison turned into one more sum: the radius is a fifth term. The
three products are each off by 2 u of their own sizes, together at most 2 u S. Each of the four sums is off by 2 u of
a partial sum, never larger than S: 8 u S more. At most 10 u S, to first order (the terms in u², far smaller, are
left out), as Lesson 53, Step 4 bounds a sum. The reference's own rounding, in `double`, is 2^29 times smaller and
left out.
@end

@figure band

@byhand
Q: Compared exactly, with no band?
A: The reference keeps boat 0, this GPU's rounding culled it, and the check calls it missing, red: 8 of 9 (run a04), as Step 10's state does.
Q: A guessed tolerance of 0.05 in place of the bound?
A: Boat 6, planted missing, has its margin 0.043 inside it: either, amber, and the fault passes, 8 of 9 (run a05), as Lesson 53, Step 5's loose tolerances let bugs through.
Q: The bound 5 u, as for a GPU that rounds to the nearest?
A: For these 200 boats, the same 113 to keep, 86 to cull and 1 either way. The nearest of boats 1 to 199 is 9091 times u S from a plane (`renders/cover112.out`, worked out apart from the app). But this shader is not promised rounding to the nearest: only 10 u holds for it.
Q: A boat in the band and in the list twice?
A: `Twice`: Step 10 asks about two slots first, and two slots for one boat are wrong either way.
Q: `Either` returned at the first plane whose margin is inside the band?
A: A later plane could still cull the boat for certain. None of the 200 boats is near one plane and outside another, so no run shows it: checked only by reading.

**Also required.** u a `constexpr double`, 1 over 16777216. Each term's size with `std::fabs`.

**Write** the band in the reference.

@nudge
Which plane can make a boat `Cull` after an earlier plane said "too near to tell"?

@nudge
Is S the size of the sum, or the sum of the sizes?

@mine

@seen All nine checks pass. Boat 0 is amber; boats 6, 7 and 8 are red, yellow and magenta.

## Step 12 · App B: the app, and a device that can count {quick sim=12}

App B's first form runs: the class, a device that can draw, dispatch, draw many commands from a buffer and count what
draws do, and each frame the night. By numbers:

```
VkClearColorValue night = Common::Colour::FromHex(0x070B1Au).AsClearColor();  // 0.027, 0.043, 0.102, 1: each byte over 255
```

**The contract.** `Setup` runs one step, `"device"`: a queue family that can draw and dispatch, with
`multiDrawIndirect`, `drawIndirectFirstInstance` and `pipelineStatisticsQuery` required. Each frame clears the target
to `070B1A`, leaves it in `FinalLayout()`, and submits once.

The class and `main.cpp` are App A's (Step 7), with no option. Three features, each required, so the framework chooses
only a GPU that has all three. `multiDrawIndirect`: Step 14's one call draws four commands. `drawIndirectFirstInstance`:
every command but the first starts somewhere other than slot 0 of the list ([Lesson 82](lesson:82#step-1), Step 1 has
both). `pipelineStatisticsQuery`: "If the pipelineStatisticsQuery feature is not enabled, queryType must not be
VK_QUERY_TYPE_PIPELINE_STATISTICS" ([Lesson 81](lesson:81#step-4), Step 4). `Require` takes a pointer to a member,
`&VkPhysicalDeviceFeatures::pipelineStatisticsQuery`, and returns the set, so the calls chain.

@byhand
Q: The device made without `pipelineStatisticsQuery`?
A: Once Step 15 makes the pool, layer 1.4.357 reports "vkCreateQueryPool(): pCreateInfo->queryType is VK_QUERY_TYPE_PIPELINE_STATISTICS but pipelineStatisticsQuery feature was not enabled." (no VUID in the output: the rule is `VUID-VkQueryPoolCreateInfo-queryType-00791`, [Lesson 81](lesson:81#step-4), Step 4). The framework's messenger lets the call go on, and this GPU made the pool and counted all the same, but the error ends the run with exit code 1, so stage 4 fails (run b04).
Q: The device made without `multiDrawIndirect`?
A: Lesson 107 measured it: stage 4 stops on `VUID-vkCmdDrawIndirect-drawCount-02718` once a call draws more than one command ([Lesson 107](lesson:107#step-7), Step 7). Not run again here.
Q: The device made without `drawIndirectFirstInstance`?
A: Lesson 107 measured all five stages passing: the layer's core checks do not read commands the GPU wrote, and only its GPU-assisted validation, switched on by hand, reports them ([Lesson 107](lesson:107#step-7), Step 7). Not run again here: checked only by reading.

**Also required.** The class `Apps::Telescope` in `Source/Telescope.hpp` and `Source/Telescope.cpp`, `main.cpp` only
running it. As App A: the clear stored, the target from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL` and on to
`FinalLayout()`, one `Submit` a frame.

**Write** `main.cpp`, `Telescope.hpp` and `Telescope.cpp`.

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 13 writes.

## Step 13 · The stars and the generator {think sim=13}

A new shader, `Shaders/generate.comp`, and in the app the stars it reads, the two draws buffers it writes, and the two
dispatches a frame.

**The maths, whole.** The sky is 512 by 384 pixels, y down. The README places its 192 stars one in each cell of a
16 by 12 grid. Five are placed by hand: one of each mesh in the middle of the [[view]], and one in the corner, outside
it. The [[view]] is a circle of radius 150 about (256, 192): a star is kept when its circle touches it, the distance
between the centres at most 150 plus its radius.

The generator is one group of 256 invocations, invocation i star i. It runs Lesson 93's three phases
([Lesson 93](lesson:93#step-1), Step 1) in shared memory, the memory one group's invocations share
([Lesson 57](lesson:57#step-1), Step 1). Each phase follows a `barrier()`, the point every invocation of the
group must reach before any goes on:

- **count**: the four counts set to 0; each kept star adds 1 to its mesh's count with `atomicAdd`;
- **prefix sum**: one invocation walks the meshes in order and writes mesh m's command. The vertex count and first
  vertex come from the pool's table (24, 30, 36, 48 vertices from 0, 24, 54, 90). `instanceCount` is the mesh's
  count, and `firstInstance` the sum of the counts before it. The invocation sets mesh m's cursor there, and writes
  the list's size, the sum of all four. Every mesh gets a command, empty or not;
- **place**: each kept star takes the next slot of its mesh's range, `atomicAdd` on that mesh's cursor, and writes its
  number there.

With `plant` 1 in the push block, mesh 0's commands are 27 vertices long, not 24: the first triangle of mesh 1 drawn
on every four-pointed star.

The stars and the generator, worked out on the CPU:

```
std::vector<Telescope::Star> stars = MakeStars();      // 192 stars, one in each cell of 16 x 12; five set by hand
bool in87 = InView(stars[87]);                         // true: (240, 176) is 22.6 from the view's middle
bool in0 = InView(stars[0]);                           // false: (16, 16) is 297.6 from it, past 150 + 12
std::array<uint32_t, 4> counts = CountKept(stars);     // 18, 20, 19 and 23 stars of meshes 0 to 3: 80 in the view
Telescope::Draws sky = Generate(stars, 0u);            // (24, 18, 0, 0), (30, 20, 24, 18), (36, 19, 54, 38), (48, 23, 90, 57)
Telescope::Draws planted = Generate(stars, 1u);        // the same, but mesh 0's command 27 vertices long
size_t bytes = sizeof(Telescope::Draws);               // 848: 16 + 4 x 16 + 192 x 4
```

(`MakeStars` is the README's sky, `InView` the [[view]]'s test, `CountKept(stars)` the first phase, and
`Generate(stars, plant)` all three. Each command is written as `vertexCount`, `instanceCount`, `firstVertex`,
`firstInstance`, its stars placed in order of number; on the GPU the order within a range is the GPU's.)

@question 57 0
**A first instance.** Where does mesh 3's range start?
@hint
The sum of the counts of the meshes before it.
@worked
18 + 20 + 19 = 57.
@end

@question 80 0
**The list's size.** What `listSize` does the one invocation write?
@hint
All four counts.
@worked
57 + 23 = 80: the 80 stars in the [[view]].
@end

@question 2874 0
**The planted pass.** How many vertices do the planted pass's four commands read?
@hint
Each command reads its vertex count times its [[instances]].
@worked
27 x 18 + 30 x 20 + 36 x 19 + 48 x 23 = 486 + 600 + 684 + 1104 = 2874. That is 54 more than the sky's 2820, three for
each of the 18 four-pointed stars.
@end

@question 54 0
**Mesh 2's first vertex.** Where in the pool does the six-pointed star start?
@hint
After the 24 vertices of mesh 0 and the 30 of mesh 1.
@worked
24 + 30 = 54.
@end

**Write** `generate.comp` as the README gives it:

- version 450, a local size of 256;
- the struct `Star`, a `vec2` centre, a `float` radius and a `uint` mesh (16 bytes);
- `struct Command` of four `uint`, `vertexCount`, `instanceCount`, `firstVertex` and `firstInstance`;
- at set 0, binding 0 the stars, `readonly`, and binding 1 the draws, `writeonly` (`uint listSize`, three `uint` of
  padding, `Command commands[4]`, `uint instances[]`);
- the push block, a `vec2` centre, a `float` radius and a `uint plant`;
- two shared arrays of four, the counts and the cursors.

Its edge cases:

- the counts set to 0 before the first barrier, since shared memory starts with nothing defined in it;
- invocations 192 to 255 keep nothing but still reach every barrier;
- every `barrier()` outside any `if`;
- one invocation writes all four commands, empty ones too;
- each command's `firstInstance` the counts before it;
- with `plant` 1, mesh 0's commands 27 vertices long;
- each kept star's slot from `atomicAdd` on its mesh's cursor.

**The contract.** Two steps follow `"device"`. `"stars"` places the 192 stars and makes their buffer.
`"generator"` makes two draws buffers, the sky's and the planted pass's; two sets, each with the stars at binding 0
and one draws buffer at binding 1; and the compute pipeline. Each frame, after beginning the command buffer: the
generator bound and, for each pass d, 0 then 1, the [[view]] pushed with `plant` d, set d bound, one group dispatched.

@byhand
Q: No `barrier()` at all?
A: Stage 3's check "The three phases are kept apart" looks for the instruction: "OpControlBarrier does not appear in the compiled shader", and stage 3 stops (run b16).
Q: Only the barrier between the count and the prefix sum left out?
A: Here every command came out empty: nothing drawn, every query 0, 4 of 13 (run b08). Invocation 0 can then sum the counts before the stars have added to them: a race, so what it gives depends on how the GPU runs the group.
Q: Plain adds for the counts and the slots?
A: Stage 3's check "Each star counts and takes its slot with an atomic add": "OpAtomicIAdd does not appear in the compiled shader" (run b17).
Q: Each star placed at its own number, not at its mesh's cursor?
A: The four checked places in the middle are empty, the sky shows there, and the star in the corner is drawn: 8 of 13 (run b07).
Q: Every range from slot 0, no prefix sum?
A: Of the four stars in the middle three are not drawn, and the four-pointed one comes out white: 9 of 13 (run b06).
Q: Every range one count late?
A: All five stages pass (run b05): each command still reads the slots its own stars were written to, so the amounts are the same and the audit cannot see it. Lesson 93's `ValidateGeneratedDraws` reads ranges, and Lesson 107's App A shows such a mistake. Checked only by reading here.
Q: Every star kept, the test left out?
A: The star in the corner is drawn, and the sky's vertices and triangles lamps are red, once Step 16's panel exists: 9 of 13 (run b09).
Q: The draws buffers made without indirect usage?
A: Stage 4 stops: layer 1.4.357 reports "vkCmdDrawIndirect(): buffer (VkBuffer 0xa000000000a[sky draws]) was created with VK_BUFFER_USAGE_2_STORAGE_BUFFER_BIT but requires VK_BUFFER_USAGE_2_INDIRECT_BUFFER_BIT." at each draw, the rule `VUID-vkCmdDrawIndirect-buffer-02709` (run b15).

**Also required.** In `Telescope.hpp`, the constants 192 and 4, and these structs, each with a `static_assert` of its
size:

- `Star`, 16 bytes;
- `Draws`, four `uint32_t`, four `VkDrawIndirectCommand` and 192 `uint32_t`: 848 bytes;
- `View`, a `glm::vec2`, a `float` and a `uint32_t`: 16 bytes.

Each draws buffer host-visible, of storage usage (the
generator writes it) and indirect usage (`vkCmdDrawIndirect` reads it). The set layout of two storage buffers for the
compute and the vertex stages; the allocator two sets of two storage buffers; the push range the compute stage's, the
size of `View`.

**Write** `generate.comp`, `Star`, `Draws`, `View`, the stars, the steps `"stars"` and `"generator"`, and the two
dispatches.

@nudge
The counts live in shared memory. What do they hold when the group starts, and what must happen before the first
barrier?

@nudge
`barrier()` must be reached by every invocation of the group. Where can it not stand?

@nudge
Why must one invocation, and only one, write the commands?

@mine

@seen Stage 3 now passes, and the app runs. The sky is still night, with nothing drawn: only "The star outside the [[view]] is not drawn" passes.

## Step 14 · The sky and the stars, drawn from the commands {think sim=14}

Four small shaders and one more step of `Setup`, `"pictures"`: the pool of the four stars, the sky, and the stars drawn
from what the generator wrote. By numbers:

```
GpuDriven::MeshRange r2 = RangeOf(2);                                   // first vertex 54, 36 vertices: 12 triangles
glm::vec2 tip = glm::vec2(240.f, 176.f) + 12.f * glm::vec2(0.f, -1.f);  // (240, 164): star 87's first point, straight up
glm::vec2 clip = tip / glm::vec2(256.f, 192.f) - 1.f;                   // (-0.0625, -0.1458): where star.vert puts it
size_t at = offsetof(Telescope::Draws, commands);                       // 16: the commands start after four uint
```

(`RangeOf(m)` is mesh m's place in the pool, a `GpuDriven::MeshRange` of Lesson 93.)

**The contract.** A step `"pictures"` makes the pool and two graphics pipelines, the sky and the stars. Each frame,
after the dispatches:

- one barrier from the generator's writes to the two readers;
- inside the rendering, the sky in a viewport of 512 by 384;
- then the stars: for each pass d, its set and one `vkCmdDrawIndirect` of its draws buffer, 4 commands, the second
  pass in a viewport of 128 by 96 at (384, 400).

The pool is one vertex buffer of `Common::Vertex2DColour`, the README's four stars one after another, each a fan of
2p triangles about (0, 0), its first point straight up, since y runs down. `vkCmdDrawIndirect` reads the four
commands at their offset in the block, 16 bytes apart; [[instance]] k of a command has `gl_InstanceIndex` its
`firstInstance` plus k, so `star.vert` reads its star at `instances[gl_InstanceIndex]`. Two things read what the
generator wrote, the indirect read of the commands at the `DRAW_INDIRECT` stage and the vertex shader's read of the
list: one barrier serves both. The sky is one triangle over its viewport, as App A's sea. The planted pass's draws
are real draws, so that Step 15's second query counts what the first counts.

@byhand
Q: The barrier reaching the vertex shader only, not the indirect read?
A: Stage 4 stops: layer 1.4.357 reports "vkCmdDrawIndirect(): READ_AFTER_WRITE hazard detected. vkCmdDrawIndirect reads indirect VkBuffer 0xa000000000a[sky draws], which was previously written by vkCmdDispatch.", and the same for the planted draws (run b14).
Q: Where does star.vert put the middle of star 88, at (272, 176)?
A: (272 / 256 - 1, 176 / 192 - 1) = (0.0625, -0.0833); the checks read its pixel, (272, 176), `FDE68A` within 1.
Q: The inset's viewport set before the first pass, not between the two?
A: The sky's stars would be drawn small, in the corner, and none in the middle. No run made it: checked only by reading.

**Also required.** The pool of vertex usage. The stars' pipeline with the vertex binding and attributes from
`Common::Vertex2DColour::Layout()`, the set layout, no face culling, the target's format; the sky's with a fragment push
range of the size of `View`. The barrier from the compute shader's storage writes to `DRAW_INDIRECT` and the vertex
shader, `INDIRECT_COMMAND_READ` and storage read. The sky's viewport and scissor set before its draw, the inset's
before the second pass: both are dynamic state.

**Write** `sky.vert`, `sky.frag`, `star.vert`, `star.frag`, the step `"pictures"`, the barrier and the draws.

@details Need a reminder? offsetof
`offsetof(T, member)` is the number of bytes from the start of a `T` to that member, worked out by the compiler. Here it
says where in the block the commands start, without counting the header by hand.
@end

@nudge
Two stages read what the generator wrote. Which two, and which access does each make?

@nudge
The viewport is dynamic state. When must the inset's be set?

@mine

@seen The four stars in the middle are drawn and the star in the corner is not. The checks of the panel still fail: it is Step 16's.

## Step 15 · The queries: what the draws did {think sim=15}

A pool of two pipeline statistics queries, each pass's draw inside its own, and the values read back a frame later.
Which value is which, by numbers:

```
VkQueryPipelineStatisticFlags flags = kStatistics;    // bits 0, 1 and 2: vertices, primitives, vertex shader runs
uint32_t at = *Profiling::StatisticIndex(flags, VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT);  // 2
uint32_t two = *Profiling::StatisticIndex(VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_VERTICES_BIT |
                                          VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT,
                                          VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT);  // 1: bit 1 not asked
```

(`kStatistics` is the three bits together, the app's own constant.)

**The contract.** A step `"queries"` makes a pool of 2 statistics queries of those three statistics. Each frame, after
beginning the command buffer, the pool is reset; query d is begun just before pass d's `vkCmdDrawIndirect` and ended
just after. At the start of each frame above 0, `ReadStatistics` reads the pool, finds each available query's three
values by their bits, and logs a line when they change.

The three statistics are bits 0, 1 and 2 ([Lesson 81](lesson:81#step-3), Step 3). A query writes one value for each
statistic asked for, in the order of their bits. So each value is found with `Profiling::StatisticIndex`
([Lesson 81](lesson:81#step-7), Step 7), never by its place in the app's own list. The second line above shows a value
[[moving]] when a lower bit is not asked for. The pool is `Profiling::QueryPool::CreateStatistics`
([Lesson 81](lesson:81#step-8), Step 8). `Reset` may not stand inside a rendering, so it goes before
`vkCmdBeginRendering`. `Read` ([Lesson 81](lesson:81#step-10), Step 10) does not wait: at the start of frame N, frame N

- 1's queries have run, since the framework, with one frame in flight, waited for its fence. A query with no values is
no answer, never 0.

@byhand
Q: The queries never reset?
A: Stage 4 stops: layer 1.4.357 reports "vkCmdBeginQuery(): VkQueryPool 0x1c000000001c and query 0: query not reset. After query pool creation, each query must be reset (with vkCmdResetQueryPool or vkResetQueryPool) before it is used. Queries must also be reset between uses." and the same for query 1 (`VUID-vkCmdBeginQuery-None-00807`); the framework's messenger lets the calls go on, and the run ends with exit code 1 (run b01).
Q: Each query ended before its draw?
A: Both count nothing, 0: every lamp of Step 16 red, 8 of 13 (run b02).
Q: One query around both passes?
A: Query 0 counts both, 5694 vertices, and query 1, never begun, has no answer: 7 of 13 (run b03).
Q: Each value taken by its place in the app's list, not by `StatisticIndex`?
A: Here the three asked for are bits 0, 1 and 2, the lowest, so their places are the same: no run can show it with these three. Checked only by reading.

**Also required.** In `Telescope.hpp`, `#include <Profiling/Queries.hpp>`. Two members of
`std::optional<std::vector<uint64_t>>`, what each query measured the frame before, cleared at each read. The README
asks for what the line holds, not its words. In the finished app's words: "the sky: V vertices, T triangles, S vertex
shader invocations; planted: ..." for the queries that answered, "no statistics yet" when none did. Logged
only when it changes. No check reads the log: checked only by reading.

**Write** the step `"queries"`, `ReadStatistics`, the reset, and the queries round the draws.

@details Need a reminder? std::optional
`std::optional<T>` holds a `T` or nothing. Test it (`if (value)`) before you read it with `*value`; reading an empty one
is undefined. `reset()` empties it.
@end

@nudge
Which query does the planted pass need, and where do its `Begin` and `End` go?

@nudge
At frame 0, has any query run?

@mine

@seen The picture is Step 14's. What shows that this step works is in the app's log, `Apps/112b/Output/RunApps/Telescope.log`: the line "the sky: 2820 vertices, 940 triangles, 2820 vertex shader invocations; planted: 2874 vertices, 958 triangles, 2874 vertex shader invocations" (the finished app's, from `renders/appvariants.out`).

## Step 16 · The audit {think sim=16}

The CPU works out once what the sky's draws should do, and each frame a panel shows each query's three values against
it. By numbers:

```
GpuDriven::GeneratedDraws reference = GpuDriven::GenerateInstancedDraws(Kept(stars), MeshOfEach(stars), {RangeOf(0u), RangeOf(1u), RangeOf(2u), RangeOf(3u)},
                                                                        GpuDriven::EmptyMeshes::KeepSlot);  // 4 commands
uint64_t vertices = VerticesOf(reference.commands);    // 2820: 24 x 18 + 30 x 20 + 36 x 19 + 48 x 23
std::array<uint64_t, 3> expected{vertices, vertices / 3u, vertices};  // 2820 vertices, 940 triangles, at least 2820 runs
long bar = std::lround(150.0 * 2874.0 / 2820.0);      // 153: the planted pass's vertices bar, past the dim one's 150
```

(`Kept(stars)` is the numbers of the stars `InView` keeps, `MeshOfEach(stars)` every star's mesh, `RangeOf(m)` mesh m's
place in the pool, and `VerticesOf(commands)` the sum over the commands of `vertexCount` times `instanceCount`.)

**The contract.** In `"stars"`, after the stars: the three expected values from Lesson 93's reference, and one line
logged. Each frame, right after `vkCmdBeginRendering`, `RecordPanel` paints the panel. Each query's three
values each get a lamp and two bars, the expected and the measured. A lamp is green when the value is what the audit
asks for, red when not, grey with no answer.

The reference is `GpuDriven::GenerateInstancedDraws` ([Lesson 93](lesson:93#step-8), Step 8) with
`EmptyMeshes::KeepSlot`: four commands, as the generator writes them. Vertices and triangles must equal it, and
the vertex shader's runs be at least the vertices (Step 4). Both queries are judged against the same numbers, since
the planted pass should have drawn the same. Inside a rendering, `vkCmdClearAttachments`
paints a rectangle of the attachment one colour, with no pipeline ([Lesson 107](lesson:107#step-7), Step 7 uses it
the same way). Equal, the bright bar ends where the dim one does; one percent more, and it runs 2 pixels past.

@byhand
Q: Each command's vertices counted once, without its [[instances]]?
A: Expected 138: the sky's vertices and triangles lamps red, its bar past the end, 10 of 13 (run b10).
Q: As many triangles expected as vertices?
A: The sky's triangles lamp red: 12 of 13 (run b11).
Q: The vertex shader judged exactly, not at least?
A: The planted pass's vertex shader lamp red, 2874 against 2820: 12 of 13 (run b12).
Q: The fault never planted?
A: Both passes alike: the planted pass's vertices and triangles lamps green, 11 of 13 (run b13).
Q: Where are the sky's vertices lamp and the planted pass's triangles lamp?
A: Query q, row k: the lamp at (192 q + 8, 400 + 36 k), 20 by 24; the checks read its middle, (18, 412) and (210, 448).
Q: The panel painted after the draws?
A: It would cover the planted pass's inset in its corner. No run made it: checked only by reading.

**Also required.** The panel's colours, the README's:

- the panel `0F172A`;
- lamps `4ADE80`, `EF4444`, `475569`;
- the expected bar `334155` at (192 q + 36, 400 + 36 k), 150 by 24;
- the measured bar `38BDF8` at y + 8, none for no answer or a count of 0.

The expected values logged once: "80 stars in [[view]]; expected: 2820 vertices, 940 triangles,
at least 2820 vertex shader invocations" in the finished app.

**Write** the expected values in `"stars"`, `RecordPanel`, and its call.

@details Need a reminder? std::lround
`std::lround(x)` rounds a `double` to the nearest whole number, halves away from 0, and returns a `long`. So
`std::min` with it needs a `long` too: `154l`.
@end

@nudge
Which of the three rows is judged with "at least", and why only that one?

@nudge
The panel and the inset share the corner. Which must be painted first?

@mine

@seen All thirteen checks pass: the sky's lamps green, the planted pass's vertices and triangles red and its vertex shader green.

# Run it

## Step 17 · Run it {quick}

```
RunApps.bat 112
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here with the
course's reference framework in place of yours, on the course's GPU with validation layer 1.4.357. In a window,
`RunApps.bat 112a window` and `RunApps.bat 112b window`; both finished apps ran so here, each with its spec's options,
and each capture was checked against its spec (`renders/window.out`):

@terminal renders/window.out 3-14

No other GPU was run. On another GPU two things may differ, and neither is a mistake of yours:

- which way boat 0 goes, which the band allows either way (App A shows it amber whatever the GPU decided);
- the statistics themselves (Step 4).

Then run App A without its faults, from the course's folder, and read the picture and the log:

```
Apps\112a\Build\app.exe --frames 3
```

What it gave here (`renders/byhand.out`):

@terminal renders/byhand.out

No faults: every boat on the map is green, grey or amber.

@box At work
A GPU-driven renderer runs checks like these in its tests and debug builds:

- the culling's survivors against a reference culled on the CPU from the same scene and camera, counted, never
  compared by position, with a band for the objects the rounding may decide;
- the statistics of a frame against what its commands should cost, often against a baseline measured on the same GPU,
  since another GPU may count differently.

The test scenes hold faults on purpose, as both apps do (Step 3).
@end

# Where this shows up next

- [Lesson 113](lesson:113) is testing, from the spec to a test: tests written from the valid usage rules of one
  command, with the validation layer as a second reader. Its warm-up is a fixit of this lesson.
- [Lesson 114](lesson:114) is acceleration structure basics.
