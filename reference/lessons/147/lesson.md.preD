lesson: 147
title: Reprojection and its failures
emoji: 🎞️
kind: Shader
time: about four hours: ten minutes of warm-up, fifty of reading with measurements, then eleven steps over two apps, each run.

# Warm-up

One fixit from Lesson 146, about ten minutes. A colleague's lights are chosen exactly as often as their power says, and
the estimate still comes out a quarter short. Before you open a hint, say what chance light 2 of four, powers 1 to 4,
is chosen with.

@fixit 146a

# Before you start

@outcome
Reusing last frame's work starts with one question for every pixel: where was this [[surface]] last frame, and did last
frame see it? **Reprojection** answers it: find where last frame's camera saw the point, fetch what the **history**
holds there, and check its depth. Measured first, on the course's GPU, with a program in plain Vulkan: a checkered
floor and a box, the camera [[moved]] 0.6 to the right, every pixel classed as **valid**, **disoccluded** or
**off-screen**, on the GPU with the depth it stored and on the CPU with exact visibility: they agreed on 16,368 of
16,384 pixels. Then two apps of yours on your framework, checked by `RunApps`. App A slides a camera past three balls
and shows, for every pixel, its **motion vector**, last frame's colour brought back along it, and its class, with
render targets half the output's size. App B averages one noisy sample a pixel over 24 frames three ways, side by side:
starting over whenever the camera [[moves]], reprojected with no test, which leaves a **ghost** beside every ball, and
reprojected with the depth test, which removes it.

**Time:** about four hours: ten minutes of warm-up, fifty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two frames, one history {background}

A path tracer that keeps reusing its samples across frames, as Lesson 138's running average did and Lesson 148's
reservoirs will, has to know which of last frame's pixels belongs to which of this frame's. When the camera stands still,
the same pixel. When it [[moves]], the [[surface]] a pixel sees now was somewhere else in last frame's image, or nowhere.

Here the camera looks from (-0.3, 1.6, 2.2) in frame 0 and from (0.3, 1.6, 2.2) in frame 1. Both frames look the same
way: along the line from (0, 1.6, 2.2), halfway between the two eyes, to (0, 0.2, 0). So the camera slides sideways,
and its forward, right and up directions stay the same. The floor and the box on it are checkered so that a wrong fetch
shows. Two passes of one shader, Part 1's (`renders/shaders/shader.comp`), which traces each pixel's ray with a ray
query into the floor and the box:

@figure passes

## Step 2 · Three classes {background}

For each pixel of frame 1, the shader traces its camera ray to the [[surface]] `p`, then:

@figure tests

- **Project** is the camera ray run backwards: `p - eye` measured along frame 0's forward, right and up directions,
  divided by the distance ahead and the field of [[view]], gives the pixel coordinate. Pixel centres are whole numbers there,
  so the nearest pixel is the coordinate plus a half, rounded down.
- **Off-screen**: the nearest pixel is outside 0 to 127: frame 0 never looked there.
- **Disoccluded**: frame 0 recorded, at that pixel, the distance to what it saw. If that is not `p`'s distance from frame
  0's eye, within 1%, frame 0 saw something else there: the box, in front.
- **Valid**: otherwise. The history's colour is this [[surface]]'s.

Why a tolerance at all: frame 0 holds the distance along the ray through its pixel's centre, and `p` lands anywhere
within half a pixel of that centre. The two distances are of two points of one [[surface]], up to half a pixel apart.
Worked out in double on the CPU, with no 32-bit float anywhere, for the floor alone (`renders/tolerance.py`):

@terminal renders/tolerance.out 1-5

The two distances differ by a median of 0.0008 and by at most 0.014, which is 0.13% of the distance, and only 6 pixels
agree to 0.000001. So float rounding is not the reason: the pixel is (Step 4: on the GPU an absolute 0.000001 lets 8
pixels through). Why 1% of the distance rather than a fixed amount: what frame 0 saw lies 1.90 to 13.05 away
(Step 3), and the ground one pixel covers grows with the distance, so a tolerance that grows with the distance fits
near and far alike. In this scene a fixed 0.03 gives the same counts of the three classes as 1% (Step 4), so the
measurements here do not show the difference; it would matter in a scene whose distances span far more, which this
lesson does not measure.

## Step 3 · Measured: the classes, against exact visibility {background}

Part 1's shader, both passes, run by a program in plain Vulkan with the validation layer, 1.4.357, on the course's
GPU, lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318); then each pixel of
frame 1 classed again on the CPU in double: the floor and the box intersected exactly, and a pixel disoccluded when the
box is between frame 0's eye and the point (`renders/measure147.cpp`, run by `renders/make.sh`; everything it printed
is in `renders/make.out`):

@terminal renders/make.out 1-11

@image 147-given.png,147-nodepth.png Left: as written. Right: no depth test. In each, the classes on the left, valid grey, disoccluded black, off-screen white; 4 x the history's error on the right.

The GPU classed 12,482 pixels valid, 365 disoccluded and 3,537 off-screen; the CPU, with exact visibility, 12,496, 351
and 3,537. They agreed on 16,368 of 16,384. The GPU compares the depth frame 0 stored at a whole pixel, the CPU the exact
line of sight to the point itself, and the 16 where they differ are where those two disagree. In 15 the GPU said
disoccluded and the CPU valid: the nearest pixel of frame 0 saw another [[surface]] than the point itself. In 1 it was the
other way round: the nearest pixel saw this [[surface]], within 1%, while the exact line of sight to the point is blocked by
the box. Where the history was valid its colour was this [[surface]]'s, error 0, except where the nearest pixel falls
across a checker edge: a mean of 0.0265 over the right half. The validation layer reported no error in any run. The
program's messenger listens for errors only and returns `VK_FALSE`, so every call goes on to the driver.

## Step 4 · Measured: four mistakes, and two changes that show nothing {background}

@terminal renders/make.out 12-40

| The change | The GPU's classes | What it shows |
|---|---|---|
| no depth test | 12,847 valid, 0 disoccluded | the hidden floor grey, its error 0.29: a ghost of the box |
| projected with frame 1's eye | 1,966 valid, 14,418 disoccluded | nearly everything black |
| an absolute depth tolerance, 0.000001 | 8 valid | the floor black |
| the old position truncated, not rounded | 10,564 valid, 2,347 disoccluded, 3,473 off-screen | the floor speckled black |

@figure rounding

- **No depth test**: the floor the box hid in frame 0 takes the box's colour from the history: the error there, 0.29, is
  the box pasted onto the floor.
- **Frame 1's eye**: the point projects to its own pixel of frame 1, and frame 0's depth there, seen from another eye, is
  not its distance from frame 0's eye: almost every pixel disoccluded.
- **An absolute tolerance**: the distance frame 0 holds is its pixel centre's, up to half a pixel from the point
  (Step 2); only 8 pixels in the whole half happened to agree to 0.000001.
- **Truncated**: `int(old)` drops the fraction, so it gives the nearest pixel only when the fraction is below a half.
  The shader run again with each pixel marked where the pixel fetched was not the nearest (the second block above):
  7,826 pixels. 6,465 were a column off, where the fraction across was a half or more. 3,041 were a row off, which looks
  odd, since the camera only slid sideways and every point stays on its own row: in exact arithmetic its row in frame 0
  is a whole number, and in floating point it came out a hair below it often enough, which `int()` drops to the row
  above. Of the 7,826, 5,620 still passed the 1% test, the neighbour's distance being close enough, and 2,206 did not:
  the speckles. And 64 points just past an edge of frame 0, off the image when rounded, landed on it, for two
  reasons. Between -1 and -0.5, `int()` rounds towards 0, not down, and gives pixel 0. Between 127.5 and 128, the half
  is not added, and it gives pixel 127. That is why off-screen fell from 3,537 to 3,473.

Two changes that make no difference here, measured so that you know what this machine can and cannot show you:

@terminal renders/make.out 41-58

- **An absolute tolerance of 0.03**, 1% of a distance of 3: the same counts as 1%. Step 2 says why 1% is still the
  better choice.
- **No barrier between the passes**, with the validation layer's synchronization validation turned on, and the same
  run with the barrier for comparison: the same counts, means and windows, and the layer said nothing in either. That
  silence shows nothing: layer 1.4.357 judges a shader's own reads and writes only with its setting
  `syncval_shader_accesses_heuristic` on, which your framework turns on and this program does not. The same program
  with the setting on (`renders/make-heuristic.out`, made by `HEURISTIC=1 bash make.sh`):

@terminal renders/make-heuristic.out 47-60

  The layer now reported a `WRITE_AFTER_WRITE` hazard on the history in both runs, with the barrier too (its words
  are in `renders/words-heuristic.out`). The setting
  counts every store a shader contains as made, and Part 1's one shader contains pass 0's store to the history even
  when pass 1 runs it and skips that branch; the barrier only lets pass 1 read. So Part 1 cannot show the barrier
  either way. App A splits the two passes into two shaders, each storing only what it stores, and there the barrier
  left out is caught (Step 6, run a15). A missing barrier is a bug whatever a tool says: Vulkan does not promise that
  pass 1 sees pass 0's writes without it, and another GPU may run the two dispatches overlapped.

## Step 5 · Two apps: where it was, and the ghosts {background}

Steps 1 to 4 measured one pair of frames with a program in plain Vulkan. Now two apps of yours, on your framework, take
the idea to the way a renderer does it: a **motion vector** a pixel instead of a second ray, render targets that last
from one frame to the next, and a history that is averaged, not only fetched. Neither app traces a ray: each ball,
the floor and the wall are worked out in the shader, so the device needs no extension and no feature: only a queue
family for graphics, which the blit onto the target needs, and for compute.

**App A, where was it last frame?** A camera slides past three balls on a checkered floor before a checkered wall,
0.3 to the right and 0.075 up each frame, always looking at the same point. Pass 1 draws each frame into **render
targets** half the output's size, as [Lesson 94](lesson:94#step-7) (Step 7 there) sizes them: the colour, the depth
along the [[view]], and the motion vector. Pass 2 follows each motion vector back into last frame's targets and
classes the pixel, as Step 2 did. The output is a poster of the four targets' worth, two by two: the frame, its motion
vectors, last frame's colour brought back along them, and the classes, valid dark green, disoccluded magenta,
off-screen amber.

@figure frame_a

A **motion vector** is where last frame's camera put the point a pixel sees now, less the pixel itself. It needs no
second ray: the point `p` is known, and last frame's [[view]]-projection matrix takes it to last frame's clip position;
[Lesson 24](lesson:24#step-1)'s fixed steps take that to pixels: the divide by w (Step 1 there) and the viewport
transform (Step 5 there). Those pixels are the framebuffer's own coordinates, in which pixel 7 covers 7.0 to 8.0 and its centre is
7.5; Part 1 numbered pixel centres 0, 1, 2, so there the nearest pixel was the position plus a half, rounded down, and
here the pixel is the position rounded down. It is the same pixel.

@figure motion

**App B, ghosts, and the depth test.** The same balls on a plain floor before a plain wall, lit by a soft sun and by
the sky, one random sample a pixel each frame: as noisy as one sample is. The camera slides 0.05 a frame for 24 frames,
and three panels average the same samples three ways. On the left, [Lesson 138](lesson:138#step-3)'s accumulation (Step
3 there): its key holds the camera's matrix, the camera [[moved]], so every frame it starts over and keeps one sample's
noise. In the middle, reprojected with no test: smooth, but where the camera now sees floor a ball hid, the average
found there is the ball's, and a **ghost** of each ball trails beside it. On the right, reprojected with the depth test:
where last frame saw something else, the history is thrown away and the average starts again; no ghost.

@figure panels

App B stores its depth as a depth buffer does, the z of the clip position over its w, from 0 at the near plane to 1 at
the far one. [Lesson 43](lesson:43#step-1) (Step 1 there) showed that this z is no distance: it is `a + b / d`, and
everything beyond about 10 units shares its last hundredth. Compared as stored, 1% apart, the ball and the floor behind it
look the same:

@figure zdepth

@image 147-reference-a.png,147-reference-b.png The two finished apps, as `RunApps` captures them: App A, 512 by 512, and App B, 768 by 256.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every run
is in `renders/appvariants.out`, with every check's value, passing or not). App A has nine picture checks, App B seven;
neither has shader method checks. The layer is 1.4.357, and the messenger the framework's own, which returns
`VK_FALSE`: the layer reports, the call goes on to the driver, and the run fails at its end on the count of errors.
That is what "stage 4" means below.

| Run | Topic | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| a01 | 147 | no depth test: every pixel on screen valid | stage 5, 6 of 9 | the hidden floor 0.250, valid; its history the red ball, 0.377 |
| a02 | 147 | the depths compared to an absolute 0.000001 | stage 5, 7 of 9 | the near floor disoccluded, 0.583 |
| a03 | 147 | the point's depth taken in this frame's [[view]], not last frame's | stage 5, 7 of 9 | the near floor 0.556, the classes 0.480 |
| a04 | 147 | last frame's pixel by a conversion to `int`, not `floor` | passes, 9 of 9 | 172 pixels just left of the picture brought onto it: the classes 0.268 |
| a05 | 147 | no off-screen test | stage 5, 8 of 9 | the left edge disoccluded, 0.583 |
| a06 | 147 | last frame's position from the pixel's corner, `pixel + motion` | stage 5, 8 of 9 | the classes 0.274 |
| a07 | 24 | last frame's clip position not divided by its w | stage 5, 3 of 9 | every motion vector at a limit of the colour; the near floor off-screen |
| a08 | 24 | the viewport's y turned over again | stage 5, 3 of 9 | the motion's green 0 or 255 |
| a09 | 24 | last frame's matrix not kept: this frame's given | stage 5, 2 of 9 | every motion vector 0, grey |
| a10 | 24 | the motion vector from the pixel's corner, not its centre | stage 5, 4 of 9 | each motion colour 4 steps off; the classes 0.273 |
| a11 | 24 | the camera's ray through the pixel's corner | stage 5, 4 of 9 | each motion colour 4 or 5 steps off the other way; the classes 0.274 |
| a12 | 94 | the targets the output's size: scale 1 | stage 5, 0 of 9 | one full-size frame; every panel's check fails |
| a13 | 94 | the poster without the `CopySource` use | stage 4 | the barrier to `TRANSFER_SRC_OPTIMAL` reported, then the blit: `VUID-vkCmdBlitImage-srcImage-00219` |
| a14 | 94 | the targets made for `Sampled`, not `Storage` | stage 4 | `VUID-VkWriteDescriptorSet-descriptorType-00339`, then exit code 139 |
| a15 | 94 | no barrier between pass 1 and pass 2 | stage 4 | `READ_AFTER_WRITE hazard detected` (layer 1.4.357) |
| a16 | 94 | last frame's bindings written with this frame's pair | stage 5, 7 of 9 | the near floor disoccluded, 0.583 |
| a17 | 94 | the same set every frame: the pairs never swap | stage 5, 7 of 9 | the near floor disoccluded, 0.583 |
| a18 | 94 | the targets [[moved]] from `UNDEFINED` every frame | passes, 9 of 9 | every value the same |
| a19 | 94 | no barrier at the start of a frame | passes, 9 of 9 | every value the same |

| Run | Topic | The mistake | Where `RunApps` stops | What it shows |
|---|---|---|---|---|
| b01 | 147 | the middle panel with the depth test too | stage 5, 6 of 7 | no ghost there: 0.574 |
| b02 | 147 | the right panel with no depth test | stage 5, 6 of 7 | the ghost there too: 0.444 |
| b03 | 147 | last frame's average read at the same pixel | stage 5, 6 of 7 | the red ball smeared: 0.391 |
| b04 | 147 | no off-screen test | passes, 7 of 7 | every check's value the same: no check reads the edges, where it goes wrong |
| b05 | 138 | history thrown away, but its frames still counted | stage 5, 6 of 7 | the uncovered floor's spread 0.102 |
| b06 | 138 | each frame's share a fixed 1/2 | stage 5, 3 of 7 | the floor's spread 0.104; the ghost gone too, 0.574 |
| b07 | 138 | each frame's share 1 / frames so far | stage 5, 3 of 7 | no average at all: 0.171 |
| b08 | 138 | Lesson 138's key without the camera's matrix | stage 5, 6 of 7 | the left panel smooth, 0.035 |
| b09 | 43 | the depths compared as stored, z / w, 1% apart | stage 5, 6 of 7 | the ghost in the right panel: 0.475 |
| b10 | 43 | the stored z taken as running evenly, `n + z (f - n)` | stage 5, 5 of 7 | the right panel's floor 0.171: one sample |
| b11 | 43 | the stored z turned back as if reversed, `n f / (n + z (f - n))` | stage 5, 5 of 7 | the right panel's floor 0.171: one sample |

What they show, in short:

- **The classes (a01 to a06).** With no depth test the floor the red ball hid comes out valid, and the history pastes
  the ball a second time beside itself, 0.377 where it should be black (the picture below). An absolute 0.000001, or
  the point's depth taken in this frame's [[view]] instead of last frame's, calls the near floor disoccluded. A position
  half a pixel off (a06) fetches a neighbour for many pixels, and 917 more of them come out disoccluded: 2,339 where
  the app has 1,422 (`renders/counts.out`); only the classes' proportion catches it. A conversion to `int` (a04) passes:
  it differs from `floor` only for positions between -1 and 0, here 172 pixels of the left edge's strip, which it
  brings onto the picture as valid, and the classes move from 0.269 to 0.268, inside their range. It is checked only
  by reading it; fixit 147a is about this very mistake. With no off-screen test (a05) the left edge is read outside the
  targets, and what this GPU returned there matched no depth: magenta where it should be amber. Vulkan does not define
  what such a read returns without the robustness features.
- **The motion vectors (a07 to a11).** Without the divide by w, or with y turned over again, every motion vector is
  wrong, most at a limit of the colour. With this frame's matrix given as last frame's, every motion vector is 0, and
  everything that [[moved]] is disoccluded; nothing is off-screen, and the left edge reads magenta, 0.583, too. Half a pixel, from the pixel's corner, is 4 steps of colour in
  the motion panel, which the checks' tolerance of 2 catches; a ray through the pixel's corner is the same half pixel,
  the other way.
- **The targets (a12 to a19).** Targets the output's size hold the frame at the output's size; pass 2 writes it over
  the whole poster, its other three panels fall outside it, and every check fails. A missing use is a validation
  error where the image is used, not where it was made: at the barrier that takes the poster to
  `TRANSFER_SRC_OPTIMAL` and at the blit, each frame (a13), and at the descriptor writes, which went on to the driver,
  and the app crashed, exit code 139 (a14). Without the hand-over the layer, 1.4.357, reported pass 2's reads of pass 1's
  colour and motion targets, two a frame: `READ_AFTER_WRITE hazard detected` (a15). Last frame's targets swapped for
  this frame's (a16, a17) leave no history to find. Two pass: the targets [[moved]] from `UNDEFINED` every frame (a18),
  whose contents Vulkan may then throw away and this GPU kept, and no barrier at the start of a frame (a19), which the
  layer did not report: the framework waits for each frame's fence before the next frame begins. Both are checked only
  by reading them.
- **The ghost and its fix (b01 to b05).** The depth test in the middle panel takes its ghost away; without it in the
  right panel the ghost stays (the picture below). Read at the same pixel, the averages smear every ball. With no
  off-screen test (b04) every check's value is the same: no check reads the edges, where it goes wrong. What follows
  is read from the code, not measured, since no capture of that run is kept. The averages are one image, three panels
  wide. A position just left of the middle panel reads the left panel's last column, whose count the shader stores
  as 0, so the sample comes out alone, as it should, by luck. A position just right of it reads the right panel's
  first column: a real average, of another place. Only a row above or below the image, and the right panel's read of
  the depth, fall outside an image, which Vulkan does not define. Checked only by reading it. History thrown away but
  its frames still counted
  keeps the first sample's noise where the floor came into [[view]].
- **The average (b06 to b08).** A fixed share of 1/2 stops at the noise Lesson 138's `MovingAverageNoiseFloor` gives,
  0.171 x sqrt(1/2 / 3/2) = 0.099 ([Lesson 138](lesson:138#step-10), Step 10): 0.104 measured; and it forgets the
  ghost in a few frames, so the middle panel's ghost check fails too. 1 / frames so far gives the first sample all of
  it every time. Without the camera in Lesson 138's key the left panel never starts over: smooth, 0.035, each pixel an average of what
  24 different cameras saw there.
- **The depth (b09 to b11).** Compared as stored, z / w, the ball and the floor behind it are under 1% apart, and the
  right panel keeps the ghost: 0.475. Turned back as if z ran evenly from near to far, or as if it were reversed depth,
  no depth matches, every frame starts over, and the right panel keeps one sample's noise, 0.171.

@image 147-a01-no-depth-test.png,147-b02-right-not-tested.png Left: App A with no depth test (run a01): the red ball twice in the history. Right: App B with no depth test in the right panel (run b02): the ghosts there too.

# Part 2 · Where the code goes

## Step 7 · Two apps, five files and four {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/147a/Source/` (new) | `main.cpp`, `Hindsight.hpp`, `Hindsight.cpp`, `Shaders/scene.comp`, `Shaders/reproject.comp` | 8 to 13 |
| `Apps/147b/Source/` (new) | `main.cpp`, `Ghosts.hpp`, `Ghosts.cpp`, `Shaders/accumulate.comp` | 14 to 18 |

Given: each app's `README.md` (the whole assignment: what it draws, its scene and camera, its numbers, its option or
options, its checks) and `expected.spec` (the checks). Each README gives the shaders' uniform block, `Camera`, which the
app fills each frame and the shaders read: its members, their order and its 224 bytes are the contract between them.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses, `ExecuteIteration` records and
submits one frame, and `main.cpp` is the one line that runs it. Each app also uses older lessons, where it needs them:

- App A uses [Lesson 24](lesson:24) (a clip position divided by its w, then the viewport transform, to a position in
  pixels: the motion vector) and [Lesson 94](lesson:94) (render targets: their size from the output's, their usage
  from every way they are used, and a hand-over between the pass that writes them and the pass that reads them).
- App B uses [Lesson 138](lesson:138) (the running average, each frame's share 1 / (frames + 1), and its key, which
  starts the average over when the camera [[moves]]) and [Lesson 43](lesson:43) (a depth buffer's z is not a distance: it
  goes back to one before two depths are compared).

`RunApps 147` runs both apps, App A and then App B, each through the five stages; `RunApps 147a` runs only App A. Run
`RunApps.bat 147a` (Linux: `./RunApps.sh 147a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, its option, and a device {quick}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Hindsight.hpp` and `Hindsight.cpp`. The class
`Apps::Hindsight` declares one option of its own, `--step` (how far the camera slides each frame, 0.3); makes a
device that can dispatch compute shaders; and each frame clears the whole target to one dark grey and leaves it in the
layout the framework expects. Its result: a captured frame of one colour. A device that cannot be made comes back from
`Setup` as an error, which the framework logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and
   the frame loop; an app says what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37#step-21), Step 21).
2. **One option, declared in the constructor.** `AddOption` names an option and the variable it is read into; the
   framework parses the command line after the constructor and before `Setup` ([Lesson 37](lesson:37#step-17),
   Step 17). The step is how far the camera slides between two frames, so it decides how far every motion vector
   reaches.
3. **No extension, no feature.** The scene is worked out in the shaders, not traced. `RunSteps`
   ([Lesson 37](lesson:37#step-11), Step 11) runs the step and logs it if it fails. A `DeviceFeatureSet`
   ([Lesson 06](lesson:6#step-16), Step 16) asks for graphics from the start, which Step 9's blit needs:
   `vkCmdBlitImage` must be recorded from a pool whose queue family supports graphics. `ComputeOperations()` adds
   that the family can also dispatch.
4. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame. `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) takes it to `TRANSFER_DST_OPTIMAL`; `vkCmdClearColorImage` fills it with
   a dark grey, (0.1, 0.1, 0.1), a stand-in until Step 9 draws; it goes on to its `FinalLayout()`. One command buffer,
   begun, recorded, ended and given to `Submit` once.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Hindsight.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Hindsight`.
2. `Hindsight.hpp`: the class `Hindsight`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, the two overrides `Setup` and `ExecuteIteration`, and one `float` member, `step_` of `0.3f`.
3. `Hindsight.cpp`: the constructor passes the name `"Hindsight"` and a one-line brief to
   `App`, then calls `AddOption()` with `"step"`, a line of help, and `step_`.
4. `Setup`: return `RunSteps()` of one step, `"device"`: a `DeviceFeatureSet`; `ComputeOperations()`; return
   `CreateDevice()` given that set, [[moved]] in.
5. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
6. Move the target from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with
   `TransitionImage()`, colour aspect; clear it with `vkCmdClearColorImage()` to `0.1f` in red, green and blue and
   `1.f` in alpha, over its one level and one layer.
7. Move it on to the target's `FinalLayout()`; end the command buffer; return what the frame's `Submit()` returns.

@rules
the class `Apps::Hindsight`, derived from `FRG::Framework::App`, in `Source/Hindsight.hpp` and `Source/Hindsight.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the option `step`, default 0.3 | the checks run with the default: every motion vector and every crescent of disocclusion they read is this step's.
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, then to `FinalLayout()`, and one `Submit` a frame | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`); the framework starts every frame with the target in `UNDEFINED` and reads it from `FinalLayout()` after the frame.

@checks Every stage runs: the spec names no shader, so stage 3 has nothing to look for, and the grey frame is checked. None of the nine checks passes.

@hint
Lesson 137's App A started the same way, with other options. `AddOption` takes the option's name without its
dashes, a line of help and the variable. The trap: a `DeviceFeatureSet` cannot be copied, so make it, call its setter,
then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Hindsight>(argc, argv)

Hindsight(): App("Hindsight", "Where was each pixel last frame? ...")
    AddOption("step", "How far the camera slides each frame", step_)  0.3

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet; features.ComputeOperations()
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cb, target, TRANSFER_DST, (0.1, 0.1, 0.1, 1),
                         the whole image)
    TransitionImage(cb, target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen Every stage runs, and the grey frame is checked: 0 of 9.

## Step 9 · The targets, the camera, and two passes {think}

@job
Everything a frame needs, and both shaders in a first form. `MakeTargets`: the targets' size, half the output's; their
usage, from every way they are used; two pairs of a colour and a depth target, one motion target, and the poster, the
output's size. `MakeCamera`: a host-visible uniform buffer of one `Camera`. `MakePipelines`: one set layout of seven
bindings, two sets, one for each pair, the groups, and two compute pipelines, `Shaders/scene.comp` and
`Shaders/reproject.comp`. Each frame: the camera's matrices into the buffer; on the first frame the targets to
`GENERAL`; pass 1, a barrier, pass 2; the poster blitted onto the target. `scene.comp`, new: for now each pixel's ray
direction as a colour. `reproject.comp`, new: for now the frame in the poster's top-left panel and the other three
black. A problem in the uses, or a size the GPU cannot dispatch, ends `Setup` with `InvalidArgument` or
`NotSupported`.

@idea
1. **Targets half the output's size.** The poster shows four images two by two, so each is half the output's width
   and height. `ResolveExtent` ([Lesson 94](lesson:94#step-7), Step 7) of a size relative to the output, scale 0.5,
   gives it, and follows the output if it changes: 256 by 256 for the default 512 by 512.
2. **Usage from the uses.** Every target is read and written by the shaders as a storage image: `Storage`. The poster
   is also blitted onto the output: `Storage` and `CopySource`. `RequiredUsage` ([Lesson 94](lesson:94#step-8), Step 8)
   turns each list into the usage bits; `ValidateUses` (the same step) reports a list that cannot be one image's.
3. **Two pairs, and a history that lasts.** This frame's colour and depth are next frame's history, so they must
   survive the frame, and a frame cannot write over the history it is reading. Two pairs, 0 and 1: frame f writes pair
   f % 2 and reads the other. Each image has memory of its own, and none is ever shared: next frame reads what the
   history holds ([Lesson 94](lesson:94#step-4), Step 4). They go to `GENERAL` once, on the first frame; a move from
   `UNDEFINED` on a later frame would let the driver throw their contents away.
4. **The camera in a uniform buffer.** Three matrices and the eye, 224 bytes: more than the 128 bytes of push constants
   Vulkan 1.3 promises on every GPU (Vulkan 1.4 promises 256). A `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) of one `Camera`, written and flushed
   ([Lesson 16](lesson:16#step-13), Step 13) at the start of each frame: the last frame's work is done by then, since
   the framework waits for each frame's fence.
5. **Two passes, one set layout, and the hand-over.** Pass 2 reads what pass 1 wrote, at other pixels than its own:
   `RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25) from the compute shader's storage writes to its
   storage reads between them. One more at the start of the frame, from last frame's writes to this frame's reads and
   writes. Both shaders use one set layout of seven bindings, each declaring the ones it uses.
6. **The ray, backwards.** A pixel's centre in normalised device coordinates is `(pixel + 0.5) / size x 2 - 1`: Lesson
   24's viewport transform run backwards. The inverse [[view]]-projection matrix takes that point, at depth 1, to the
   world, and after the divide by w the ray goes from the eye through it. For now its direction is the colour: the
   frame shows the camera works before Step 10 builds the scene.

@figure frame_a

@plan
1. `Hindsight.hpp`: the struct `Camera`: three `glm::mat4`s, `viewProjection`, `inverseViewProjection` and
   `previousViewProjection`; a `glm::vec4` `eye`; a `uint32_t` `hasHistory` and three unused ones. Private
   `MakeTargets()`, `MakeCamera()`, `MakePipelines()`; the members `extent_`, `colour_` and `depth_` (arrays of two
   optional images), `motion_`, `poster_`, `camera_`, `setLayout_`, `sets_`, `set_` (two sets), `scene_`,
   `reproject_` and `groups_`.
2. `Hindsight.cpp`: `kGroup` of `8u`; a `static_assert` that `Camera` is `224u` bytes; the camera's constants as the
   README gives them: `kStart`, `kSlide`, `kLookAt`, `kFovY`, `kNear` and `kFar`. `Setup`: three more steps,
   `"targets"`, `"camera"` and `"pipelines"`.
3. `MakeTargets`: a `TargetSize`, relative to the output, scale `0.5f`; `ResolveExtent()` of it and `TargetExtent()`
   into `extent_`.
4. Two lists of uses: `Storage` alone, and `Storage` with `CopySource`. For each, every problem `ValidateUses()`
   reports ends the step with `InvalidArgument`.
5. A lambda that builds an image with `ImageBuilder()`: an extent, a format, `RequiredUsage()` of a list, a name.
   For k of 0 and 1: `colour_` k, `VK_FORMAT_R8G8B8A8_UNORM`, and `depth_` k, `VK_FORMAT_R32_SFLOAT`, both
   `extent_`, `Storage` alone. `motion_`: `VK_FORMAT_R32G32B32A32_SFLOAT`, the same. Log the two sizes. `poster_`:
   `TargetExtent()`, `VK_FORMAT_R8G8B8A8_UNORM`, `Storage` with `CopySource`.
6. `MakeCamera`: `HostBuffer()` of one default `Camera`, `VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT`, named `"camera"`, into
   `camera_`.
7. `MakePipelines`: a set layout for the compute stage, binding 0 `VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER` and bindings 1
   to 6 `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`; an allocator of two sets, each one uniform buffer and six storage images.
8. For k of 0 and 1: allocate `set_` k; write binding 0 with `WriteBuffer()` of the camera's buffer, the size of
   `Camera`; 1 and 2 pair k's colour and depth, 3 the motion, 4 and 5 the other pair's colour and depth, 6 the poster,
   each `WriteImage()` of its view in `VK_IMAGE_LAYOUT_GENERAL`.
9. `DispatchFor()` of `extent_` in groups of `kGroup` by `kGroup`; if `ValidateDispatch()`, given the GPU's limits
   from `QueryComputeLimits()` (Lesson 55), lists a problem, return `NotSupported` with the first; log the groups and
   the step.
10. A lambda that builds a compute pipeline from a shader path with the set layout; `scene_` from
    `"Shaders/scene.comp"`, `reproject_` from `"Shaders/reproject.comp"`: return the two results joined by a logical and,
    which stops at the first that fails (a `Result` turns into a `bool`).
11. `ExecuteIteration`, before the command buffer: the eye, `kStart` plus the frame's index times `step_` times
    `kSlide`; the matrix, `Perspective()` of `kFovY` in radians, the targets' aspect, `kNear` and `kFar`, times
    `LookAt()` of the eye and `kLookAt`. A `Camera` with the matrix, its `inverse()` and the eye; `Write()` it into
    the buffer and `Flush()`; return either's error.
12. After beginning, in place of Step 8's clear: on frame 0 only, the five targets from `VK_IMAGE_LAYOUT_UNDEFINED` to
    `VK_IMAGE_LAYOUT_GENERAL`. `RecordMemoryBarrier()` from `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and
    `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to the same stage, `VK_ACCESS_2_SHADER_STORAGE_READ_BIT` and
    `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`. The poster from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_GENERAL`.
13. The set is `set_` of the frame's index modulo 2. `Bind()` `scene_`, `vkCmdBindDescriptorSets()` with the set,
    `vkCmdDispatch()` of `groups_`. `RecordMemoryBarrier()` from the compute shader's storage writes to its storage
    reads. The same three calls with `reproject_`.
14. The poster to `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`; the target from `VK_IMAGE_LAYOUT_UNDEFINED` to
    `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; `vkCmdBlitImage()` of the whole poster onto the whole target,
    `VK_FILTER_NEAREST`; the target to its `FinalLayout()`.
15. `Shaders/scene.comp`, new: version 450, local size 8 by 8; the `Camera` block at binding 0 as the README gives it;
    `colour`, `rgba8`, `writeonly`, at 1; `depth`, `r32f`, at 2; `motion`, `rgba32f`, at 3.
16. `main`: the pixel from `gl_GlobalInvocationID`; the size from `imageSize()` of `colour`; an invocation outside
    returns. `ndc` is the pixel plus `0.5`, over the size, times 2, less 1; `far` is `inverseViewProjection` times
    `ndc` with z `1.0` and w `1.0`; the direction `d` is `normalize()` of `far` over its w, less the eye. For now
    `imageStore()` into `colour` of `0.5` plus `0.5` times `d`, alpha `1.0`.
17. `Shaders/reproject.comp`, new: version 450, local size 8 by 8; the `Camera` block; `colour` at 1, `motion` at 3,
    `previousColour` at 4, `previousDepth` at 5, all `readonly`; `poster`, `rgba8`, `writeonly`, at 6. `Put()` of a
    place and a colour: if the place is inside `imageSize()` of the poster, `imageStore()` the colour, `clamp()`ed to
    0 to 1, alpha `1.0`.
18. `main`: the pixel, the size from `imageSize()` of `colour`, outside returns; `Put()` the colour at the pixel; for
    now `Put()` black at the pixel plus the width across, plus the height down, and plus both.

@rules
== The targets
each target `ResolveExtent` of a size relative to the output, scale 0.5 | the poster is four of them, two by two, and the checks read each panel where half the output puts it. Measured with scale 1: the poster is the frame alone, and every check fails, 0 of 9 (run a12).
the usage `RequiredUsage` of the uses: the targets `Storage`, the poster `Storage` and `CopySource` | each bit is a way the image is used: the shaders read and write all of them as storage images, and the poster is blitted. Measured without `CopySource`: the layer reported the barrier to `TRANSFER_SRC_OPTIMAL` and the blit, `VUID-vkCmdBlitImage-srcImage-00219`, each frame, and stage 4 failed (run a13). With `Sampled` in place of `Storage` for the targets: the layer reported the descriptor writes, `VUID-VkWriteDescriptorSet-descriptorType-00339`, they went on to the driver, and the app crashed, exit code 139 (run a14).
colour `R8G8B8A8_UNORM`, depth `R32_SFLOAT`, motion `R32G32B32A32_SFLOAT`, the poster `R8G8B8A8_UNORM` | the shaders declare them `rgba8`, `r32f`, `rgba32f` and `rgba8`, the README's contract.
two pairs; frame f writes pair f % 2 and reads the other: set k binds pair k at 1 and 2 and pair 1 - k at 4 and 5 | next frame's history is this frame's targets. Measured with last frame's bindings written with this frame's pair: the near floor disoccluded, 7 of 9 (run a16). With set 0 every frame, the pairs never swapping: the same, 7 of 9 (run a17).
the targets to `GENERAL` on the first frame only | a move from `UNDEFINED` lets the contents go. Measured with the move every frame: 9 of 9: this GPU kept the contents (run a18). Checked only by reading it.
== The camera and the frame
the `Camera` block: three `mat4`s, a `vec4`, a `uint` and three unused, 224 bytes, std140 | the README's contract; the `static_assert` holds the C++ struct to it. Written and flushed each frame before the command buffer is submitted: the shaders read this frame's camera.
a barrier from compute storage writes to compute storage reads between pass 1 and pass 2 | pass 2 reads what pass 1 wrote. Measured without it: the layer reported `READ_AFTER_WRITE hazard detected` on the colour and motion targets, two a frame, and stage 4 failed (run a15, layer 1.4.357).
a barrier from compute storage writes to compute storage reads and writes at the start of each frame | this frame reads last frame's writes and writes over what last frame read. Measured without it: 9 of 9, and the layer reported nothing: the framework waits for each frame's fence before the next frame begins (run a19). Checked only by reading it.
the ray through `(pixel + 0.5) / size x 2 - 1`, at depth 1, through the inverse matrix, divided by w | the pixel's centre, the viewport transform run backwards (Lesson 24, Step 5). Measured through the pixel's corner: the motion colours 4 or 5 steps off, 4 of 9 (run a11).

@checks "And its history is not used" passes by accident: the bottom-left panel is black everywhere for now.

@hint
Lesson 97's App A made targets with `ResolveExtent` and `RequiredUsage` the same way, and Lesson 137's App A made its
picture, set and blit as here. `std::span(&camera, 1)` is a span of one `Camera`, and `std::as_bytes` of it the bytes
`Write` takes. The trap: binding 4 and 5 of set k are the other pair, `1 - k`, not pair k.

@pseudo
MakeTargets: extent_ = ResolveExtent({RelativeToOutput, 0.5}, output)
    storage = {Storage}; shown = {Storage, CopySource}
    ValidateUses(each): a problem -> InvalidArgument
    make(extent, format, uses, name): ImageBuilder, RequiredUsage(uses)
    k = 0, 1: colour_[k] RGBA8; depth_[k] R32_SFLOAT     (storage)
    motion_ R32G32B32A32_SFLOAT (storage); poster_ output, RGBA8 (shown)
MakeCamera: camera_ = HostBuffer(one Camera, UNIFORM_BUFFER, "camera")
MakePipelines: layout 0 uniform buffer, 1 to 6 storage images; 2 sets
    set k: 0 camera, 1 colour_[k], 2 depth_[k], 3 motion_,
           4 colour_[1 - k], 5 depth_[1 - k], 6 poster_   (GENERAL)
    groups_ = DispatchFor(extent_, 8 x 8); ValidateDispatch
    scene_, reproject_ = compute pipelines with the layout

ExecuteIteration: eye = kStart + index * step_ * kSlide
    vp = Perspective(radians(kFovY), aspect, kNear, kFar)
         * LookAt(eye, kLookAt)
    camera = {vp, inverse(vp), eye}; Write, Flush
    begin; frame 0: five targets UNDEFINED -> GENERAL
    barrier: compute W -> compute RW; poster UNDEFINED -> GENERAL
    set = set_[index % 2]
    bind scene_, set; dispatch; barrier: compute W -> compute R
    bind reproject_, set; dispatch
    poster -> TRANSFER_SRC; blit onto the target as Lesson 137's

scene.comp main: ndc = (pixel + 0.5) / size * 2 - 1
    far = inverseViewProjection * (ndc, 1, 1); d = normalize(far / w - eye)
    for now: colour = 0.5 + 0.5 * d
reproject.comp main: Put(pixel, colour); the other three panels black

@mine

@seen The top-left panel shows the camera's rays as colours, red growing to the right and green to the top; the other three panels are black. 1 of 9.

## Step 10 · The scene {think}

@job
`Shaders/scene.comp` again: in place of the ray's colour, the [[surface]] the ray meets and its colour, and its depth
along the [[view]] into the depth target. The floor, the wall and the three balls are worked out in the shader, the
nearest of them taken; the colour is the [[surface]]'s albedo lit by a sun, with the balls' shadows. Nothing in the
app changes.

@idea
1. **Planes and spheres, by hand.** A ray `o + t d` meets the floor, y = 0, at `t = -o.y / d.y` when it goes down; the
   wall, z = -3, at `t = (-3 - o.z) / d.z` when it goes towards it; a ball of centre c and radius r where
   `t^2 + 2 t b + c' = 0`, with `b = (o - c) . d` and `c' = |o - c|^2 - r^2`: no hit when `b^2 - c'` is below 0, else
   the nearer root `-b - sqrt(b^2 - c')`. The nearest positive t of the five is the [[surface]].
2. **Checkers that show a wrong fetch.** The floor and the wall are in squares half a unit wide, the colour by the
   parity of floor(2 x) + floor(2 z) (floor(2 x) + floor(2 y) on the wall). The parity with `& 1`: GLSL leaves `%`
   undefined when an operand is negative, and these sums go negative.
3. **Light from a sun, and shadows.** The colour is the albedo times 0.3 + 0.7 max(n . sun, 0); the second term is 0
   when a ball stands between the point and the sun, which the same sphere test answers along the sun's direction, from
   the point [[moved]] 0.001 along its normal so that a ball does not shadow itself.
4. **The depth along the [[view]].** The w of this frame's clip position, `viewProjection x (p, 1)`, is p's depth
   along the camera's forward direction ([Lesson 43](lesson:43#step-1), Step 1: the depth that becomes w). Step 13
   compares such depths.

@plan
1. `Shaders/scene.comp`: the constants as the README gives them: `kSun`, `kWallZ`, `kBalls` (centre and radius),
   `kBallColours`.
2. `Even()` of two coordinates: whether `floor()` of each times 2, as integers, added, and taken bitwise-and 1, is
   `0`.
3. `HitBall()` of a ray and a ball's index: `b` and `c` as above; minus `1.0` when `b` squared less `c` is below `0.0`,
   else the nearer root.
4. `Hit()` of a ray, with the normal and the albedo as `out` parameters: the best distance starts at `1e30`; the floor
   when the direction's y is below `0.0`, the wall when its z is below `0.0` and nearer, each ball when its distance is
   above `0.0` and nearer; each sets the normal and the albedo (the floor's and the wall's by `Even()`); return the
   best.
5. `Shade()` of a point, its normal and albedo: `max()` of the normal's `dot()` with `kSun` and `0.0`, set to `0.0`
   when `HitBall()` of any ball from the point [[moved]] `0.001` along the normal, towards `kSun`, is above `0.0`; the
   albedo times `0.3` plus `0.7` times that.
6. `main`, in place of the stand-in: `Hit()` from the eye along `d`; `p` the eye plus the distance times `d`;
   `imageStore()` into `colour` of `Shade()`, alpha `1.0`; into `depth` the w of `viewProjection` times p, w `1.0`.

@rules
the scene and the light as the README gives them | the checks read the picture at the places these numbers give.
the parity with `& 1` | `%` with a negative operand is undefined in GLSL, and these sums go negative: checked only by reading it (Part 1's shader measured `% 2` on glslang, which happens to give the same).
the depth the w of this frame's clip position | Step 13 compares it with a point's w in last frame's clip position: the same kind of depth, along each frame's own [[view]].

@checks No check starts passing: the scene is in the top-left panel, and the checks read the other three.

@hint
GLSL has `floor`, `sqrt`, `dot`, `normalize` and `max`. A function can give back more than its result with `out`
parameters. The trap: the shadow ray starts a little off the [[surface]], or every ball's own [[surface]] shadows
itself.

@pseudo
Even(q) = ((int(floor(2 q.x)) + int(floor(2 q.y))) & 1) == 0
HitBall(o, d, i): oc = o - centre; b = dot(oc, d)
    c = dot(oc, oc) - r * r; b * b - c < 0: -1; else -b - sqrt(b * b - c)
Hit(o, d, out n, out albedo): best = 1e30
    d.y < 0: best = -o.y / d.y; n = (0, 1, 0); floor's colour by Even(p.xz)
    d.z < 0 and (kWallZ - o.z) / d.z < best: the wall, Even(p.xy)
    each ball: t = HitBall; 0 < t < best: best = t; n, its colour
    return best
Shade(p, n, albedo): lit = max(dot(n, kSun), 0)
    any HitBall(p + 0.001 n, kSun, i) > 0: lit = 0
    return albedo * (0.3 + 0.7 * lit)

main, after d: t = Hit(eye, d, n, albedo); p = eye + t * d
    colour = Shade(p, n, albedo); depth = (viewProjection * (p, 1)).w

@mine

@seen The scene in the top-left panel: the checkered floor and wall, the red ball in front, the gold one behind it, the green one to the right, each with its shadow. Still 1 of 9.

## Step 11 · Motion vectors {think}

@job
The motion vector of every pixel, and last frame's camera to work it out with. The app keeps each frame's
[[view]]-projection matrix and gives it to the next frame as `previousViewProjection` (on the first frame, this frame's
own). `scene.comp` takes p through last frame's matrix, the divide by w and the viewport transform to a position in
pixels, and stores that position less the pixel's centre, with the w, p's depth in last frame's [[view]], beside it.
`reproject.comp` draws the motion vectors in the top-right panel.

@idea
1. **Last frame's camera is the app's to keep.** The shaders see one frame. The app writes the matrix it used into a
   member after recording, and the next frame hands it over as last frame's; the first frame has none, and hands over
   its own, so its motion vectors are 0.
2. **Lesson 24's two steps.** `previousViewProjection x (p, 1)` is last frame's clip position. Divided by its w it is
   in normalised device coordinates, -1 to 1 across; the viewport transform makes it pixels,
   `x_f = (width / 2) x_d + width / 2` for a viewport at (0, 0), and the same for y with the height
   ([Lesson 24](lesson:24#step-12), Step 12, is the function that does both). No flip of y here: the projection has one
   (`Common::Perspective`), and the framebuffer's y runs down as the image's rows do.
3. **Less the pixel's centre.** In those coordinates pixel (x, y) covers x to x + 1, its centre at x + 0.5; the motion
   vector is last frame's position less that centre: 0 for a point that did not move on the screen.
4. **Its depth there, kept for later.** The same clip position's w is p's depth along last frame's [[view]], the depth
   last frame stored at its pixel if it saw p. The motion target keeps it in its third channel for Step 13.
5. **Drawn as colours.** Red is the motion across, green the motion down, each `0.5 + motion / 32`: grey where nothing
   [[moved]], and as far as 16 pixels either way before the colour stops at 0 or 1.

@figure motion

@plan
1. `Hindsight.hpp`: a `glm::mat4` member `previousViewProjection_`, the identity.
2. `ExecuteIteration`: the camera's `previousViewProjection` is this frame's matrix on frame 0, else
   `previousViewProjection_`. After ending the command buffer, before the submit, `previousViewProjection_` takes this
   frame's matrix.
3. `scene.comp`, at the end of `main`: `previous` is `previousViewProjection` times p; its x and y over its w, times
   `0.5`, plus `0.5`, times the size, is last frame's position; `imageStore()` into `motion` that position less the
   pixel plus `0.5`, then `previous` w, then `0.0`.
4. `reproject.comp`: `m`, `imageLoad()` of `motion` at the pixel; in place of the top-right panel's black, `Put()` of
   `0.5` plus `m` x and y over `32.0`, blue `0.5`.

@rules
last frame's matrix kept by the app and given to the next frame; on frame 0 this frame's | the motion vectors are between this frame and the last. Measured with this frame's matrix given as last frame's every frame: every motion vector 0, 2 of 9 (run a09).
last frame's clip position divided by its w before the viewport transform | Lesson 24, Step 1: a clip position becomes coordinates on the screen only after the divide. Measured without it: every motion vector at a limit of the colour, 3 of 9 (run a07).
the viewport transform `(x_d / 2 + 1 / 2) x width`, and the same for y, with no flip of your own | the projection already turns y over (`Common::Perspective`), and the framebuffer's y runs down. Measured with y turned over again: the motion's green 0 or 255, 3 of 9 (run a08).
the motion vector last frame's position less the pixel's centre, `pixel + 0.5` | a point that stayed put must give 0. Measured less the pixel's corner: each motion colour 4 steps off, 4 of 9 (run a10).
the motion target's z the w of last frame's clip position | Step 13 compares last frame's stored depth with it. Measured with this frame's w instead: the near floor disoccluded once Step 13 tests, 7 of 9 (run a03).
the panel `(0.5 + motion / 32, 0.5)` | the checks read the motion vectors in these colours.

@checks The four motion checks start passing: the three motion vectors, and "The targets are half the output's size", which reads the motion panel's corner. 5 of 9.

@hint
`previous.xy / previous.w` divides both at once. The trap: the matrix the app keeps is written after the frame's
`Camera` is filled, so this frame reads last frame's.

@pseudo
Hindsight.hpp: glm::mat4 previousViewProjection_ = identity
ExecuteIteration: camera.previousViewProjection =
                      index == 0 ? vp : previousViewProjection_
    ... after vkEndCommandBuffer: previousViewProjection_ = vp

scene.comp main, at the end:
    previous = previousViewProjection * (p, 1)
    at = (previous.xy / previous.w * 0.5 + 0.5) * size
    motion = (at - (pixel + 0.5), previous.w, 0)
reproject.comp main: m = motion[pixel]
    Put(pixel + (width, 0), (0.5 + m.xy / 32, 0.5))

@mine

@seen The motion vectors in the top-right panel: the near floor pink, the wall teal, each ball a disc of its own motion, the red ball pinkest: what is nearer [[moved]] further. 5 of 9.

## Step 12 · Back into last frame {think}

@job
`reproject.comp` again, and one line of the app: the app says whether there is a last frame (`hasHistory`, 0 on
frame 0). For each pixel, the pixel of last frame its motion vector leads to: the position, the pixel's centre plus
the motion vector, rounded down. Outside the targets, or with no last frame, the pixel is off-screen, amber; for now
every other pixel is valid, dark green, and last frame's colour there is drawn as the history. The bottom-left panel
shows the history, black where there is none; the bottom-right the classes.

@idea
1. **Rounded down, not towards 0.** Pixel 7 covers 7.0 to 8.0, so the pixel a position falls in is the position
   rounded down. A conversion to `int` rounds towards 0, the same for every position at or above 0 and wrong just left
   of the picture: -0.6 would become pixel 0, on the picture, where it should be pixel -1, off it. `floor` first.
2. **Off-screen before anything is read.** A pixel outside the targets was outside last frame's picture: last frame
   never saw it. The test comes first, and only a pixel inside is read: a read outside an image is undefined without
   the robustness features ([Lesson 94](lesson:94#step-2), Step 2, measured what this GPU returned).
3. **A stand-in for the depth test.** For now, every pixel on screen is valid, and its history is last frame's colour
   there. Step 13 adds the test; until then the floor beside each ball shows the ball a second time, a crescent of it:
   the ghost Part 1's Step 4 measured.

@figure tests_a

@plan
1. `ExecuteIteration`: the camera's `hasHistory` is `0u` on frame 0, else `1u`.
2. `reproject.comp`: the constants `kValid`, `kOffScreen` as the README gives them.
3. `main`, after `m`: `from` is `floor()` of the pixel plus `0.5` plus `m` x and y, as integers.
4. The class starts as `kOffScreen` and the history as black. If `hasHistory` is not `0u` and `from` is at least 0
   both ways and below the size both ways: for now, the class `kValid` and the history `imageLoad()` of
   `previousColour` at `from`.
5. In place of the bottom panels' black: `Put()` the history at the pixel plus the height down, and the class at the
   pixel plus the size.

@rules
last frame's pixel `floor(pixel + 0.5 + motion)`, rounded down | the pixel the position falls in. Measured with a conversion to int instead: 9 of 9, the classes 0.268: it differs only for positions between -1 and 0, 172 pixels here (run a04). Checked only by reading it; fixit 147a is about it. Measured with the pixel's corner, `pixel + motion`: 917 more pixels disoccluded, the classes 0.274, 8 of 9 (run a06).
off-screen when there is no last frame, or that pixel is outside the targets, tested before any read | last frame never saw it. Measured with no off-screen test: the left edge magenta, 8 of 9 (run a05).
the colours valid (0.15, 0.4, 0.2), off-screen (1.0, 0.8, 0.2), the history black where there is none | the checks read the classes by these colours.

@checks "The floor finds its history" and "What last frame never saw is off-screen" start passing, and "And its history is not used" fails now: with no depth test the history shows the red ball a second time beside itself. 6 of 9.

@hint
`ivec2(floor(v))` turns a rounded-down `vec2` into whole pixels; `all(greaterThanEqual(...))` and
`all(lessThan(...))` test both coordinates at once. The trap: test before you read.

@pseudo
ExecuteIteration: camera.hasHistory = index == 0 ? 0 : 1

reproject.comp main, after m:
    from = ivec2(floor(pixel + 0.5 + m.xy))
    cls = kOffScreen; kept = black
    hasHistory and from inside 0 to size:
        cls = kValid; kept = previousColour[from]       (until Step 13)
    Put(pixel + (0, height), kept); Put(pixel + size, cls)

@mine

@seen The bottom-left panel shows last frame's colour brought back: the same picture, black down the left edge, where last frame's picture did not reach, and the red ball doubled at its right edge. The classes are dark green, with amber down the left edge and at the bottom right. 6 of 9: the depth test is Step 13's.

## Step 13 · The depth test {quick}

@job
`reproject.comp` again: the stand-in that called every pixel on screen valid becomes the depth test. A pixel whose
last frame's depth, at the pixel it leads to, is not p's depth in last frame's [[view]] to within 1% of it is
disoccluded: magenta, and no history, since last frame saw something else there. The rest stay valid, as in Step 12.

@idea
1. **Two depths along one [[view]].** Last frame stored, at each pixel, the depth of what it saw along its own
   [[view]]. The motion target holds p's depth along that same [[view]]. If last frame saw p there, the two are one
   depth, give or take a rounding; if a ball stood in front, the stored one is smaller.
2. **Within 1% of it.** Last frame stored the depth at its pixel's centre, and p lands anywhere in that pixel: equal
   means within a tolerance, and one that grows with the depth (Part 1's Step 2). An absolute 0.000001 lets nearly nothing
   through.

@figure tests_a

@plan
1. `reproject.comp`: the constant `kDisoccluded` as the README gives it.
2. In place of the stand-in: `seen` is `imageLoad()` of `previousDepth` at `from`, its r. If `abs()` of `seen` less
   `m` z is above `0.01` times `m` z: the class `kDisoccluded`. Else the class `kValid` and the history
   `imageLoad()` of `previousColour` at `from`.

@rules
disoccluded when last frame's depth there and p's depth in last frame's [[view]] differ by more than 1% of the latter | last frame saw something nearer there. Measured with no test: the hidden floor valid and the red ball twice, 6 of 9 (run a01). With an absolute 0.000001: the near floor disoccluded, 7 of 9 (run a02).
no history for a disoccluded pixel | last frame's colour there is another [[surface]]'s: "And its history is not used" reads it black.

@checks "The floor the red ball hid last frame is disoccluded", "And its history is not used" and "The classes in proportion" pass: all nine pass.

@hint
GLSL's `abs`. The test is one `if`; the valid branch is Step 12's stand-in, [[moved]] into the `else`.

@pseudo
in reproject.comp, in place of Step 12's stand-in:
    seen = previousDepth[from].r
    |seen - m.z| > 0.01 * m.z: cls = kDisoccluded
    else: cls = kValid; kept = previousColour[from]

@mine

@seen Magenta crescents beside each ball, where the floor or the wall came into [[view]], and the history black in them. App A passes all five stages, 9 of 9.

## Step 14 · App B: the app, its options, and a device {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Ghosts.hpp` and `Ghosts.cpp`. The class
`Apps::Ghosts` declares two options, `--step` (how far the camera slides each frame, 0.05) and `--seed` (mixed into
every pixel's random numbers, 147); makes a device that can dispatch; and each frame clears the target to one dark
grey and leaves it in the layout the framework expects. A device that cannot be made comes back from `Setup` as an
error.

@idea
1. **The same shape as App A.** The class, `main`, options read into members before `Setup`, `RunSteps`, Step 8's
   device, and Step 8's clear, a stand-in until Step 15 draws.
2. **A seed.** App B's picture is made of random samples. The seed decides which, so that a run can be repeated
   exactly, or with other numbers.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Ghosts.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Ghosts`.
2. `Ghosts.hpp`: the class `Ghosts`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, `Setup`, `ExecuteIteration`, a `float` member `step_` of `0.05f` and a `uint32_t` member `seed_` of
   `147u`.
3. `Ghosts.cpp`: the constructor passes `"Ghosts"` and a one-line brief to `App`, and calls
   `AddOption()` of `"step"` into `step_` and of `"seed"` into `seed_`.
4. `Setup`: `RunSteps()` of one step, `"device"`: a `DeviceFeatureSet`, `ComputeOperations()`, given to
   `CreateDevice()`, [[moved]] in.
5. `ExecuteIteration`: as Step 8's: begin the command buffer; the target to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`,
   cleared to `0.1f` grey, to its `FinalLayout()`; end it; return what `Submit()` returns.

@rules
the class `Apps::Ghosts` in `Source/Ghosts.hpp` and `Source/Ghosts.cpp`; the options `step`, default 0.05, and `seed`, default 147 | the README asks for these names, and the checks run with the defaults: the ghosts they read are this step's.

@checks Three checks pass by accident: an even grey has no spread at all, and three checks ask for little spread.

@hint
Step 8 again, with a new name and a second option.

@pseudo
main(argc, argv): return Run<Apps::Ghosts>(argc, argv)
Ghosts(): App("Ghosts", "Accumulation, reprojected: ...")
    AddOption("step", "How far the camera slides each frame", step_)
    AddOption("seed", "Mixed into every pixel's random numbers", seed_)
Setup: RunSteps("Setup", { "device": features.ComputeOperations();
                           return CreateDevice(move(features)) })
ExecuteIteration: as Step 8's: the target cleared to (0.1, 0.1, 0.1, 1)

@mine

@seen Every stage runs, and the grey frame is checked: 3 of 7.

## Step 15 · The images, the camera, and one sample {think}

@job
`MakeImages`: the width checked against three square panels; two pairs of a depth image (one panel's size,
`R32_SFLOAT`) and an average image (three panels, `R32G32B32A32_SFLOAT`); the picture, the output's size.
`MakeCamera` as App A's. `MakePipeline`: one set layout of six bindings, two sets, one invocation a pixel of one panel,
and one compute pipeline, `Shaders/accumulate.comp`. Each frame: the camera into the buffer (with the frame's index
and the seed), the images to `GENERAL` on the first frame, the barrier from last frame, the dispatch, and the blit.
`accumulate.comp`, new: App A's scene on a plain floor and wall, one random sample of each pixel's light, shown for
now in all three panels as it is, and this frame's depth at each pixel, stored as a depth buffer holds it, the clip
position's z over its w, for next frame. A width that is not three times the height ends `Setup` with `InvalidArgument`.

@idea
1. **One invocation, three panels.** Each invocation is one pixel of one panel and writes all three panels' pixels:
   the same sample s goes into each, so the panels differ only in what they do with last frame.
2. **Averages that last, with their count.** Each panel's average so far, and how many frames it holds, live in one
   `rgba32f` texel: rgb the average, a the frames. 32-bit floats, since an average of many frames in 8 bits stops
   getting better ([Lesson 138](lesson:138#step-5), Step 5). Two pairs, as App A's targets: frame f writes pair f % 2
   and reads the other.
3. **One sample of the light.** A direction to the sun's disc, the sun's direction plus 0.12 of a random unit vector,
   and a direction to the sky, the normal plus a random unit vector, which is cosine-weighted about the normal. Each
   brings its light, `0.7 max(n . sun, 0)` and `0.45`, unless a ball or the wall is in the way: 0 or all of it, so a
   pixel near a ball is light one frame and dark the next. That is the noise the averages take away.
4. **Random numbers of every pixel and frame.** The "lowbias32" hash of the pixel's index, mixed with a hash of the
   frame's index and the seed; each number the state hashed again, its top 24 bits over 2^24. Another frame, other
   numbers: the average of frames is an average of different samples.
5. **The same camera, the same ray.** App A's camera with a step of 0.05 and the aspect 1, and the ray through the
   pixel's centre of Step 9.
6. **This frame's depth, kept for next frame.** Step 18's right panel asks, at each pixel, what last frame saw there:
   it needs last frame's depth. So every frame leaves its depth behind from this step on, in the depth image of the
   pair it writes, and the next frame finds it in the other. App B stores it as a depth buffer would, the z of
   `viewProjection x (p, 1)` over its w: from 0 at the near plane to 1 at the far one ([Lesson 43](lesson:43#step-1),
   Step 1). Nothing reads it until Step 18, which turns it back into a depth before it compares two. Write it now all
   the same: a `depth` the shader declares and binds but never writes stops `RunApps` at stage 4 (measured; the rule
   below has the layer's words).

@figure panels

@plan
1. `Ghosts.hpp`: the struct `Camera`: App A's three matrices and eye, then `uint32_t` `frame`, `seed` and
   `hasHistory`, and a `float` `stillWeight`. `MakeImages()`, `MakeCamera()`, `MakePipeline()`; the members `depth_`
   and `average_` (arrays of two optional images), `picture_`, `camera_`, `setLayout_`, `sets_`, `set_`,
   `accumulate_` and `groups_`.
2. `Ghosts.cpp`: `kPanels` of `3u`, `kGroup` of `8u`, a `static_assert` that `Camera` is `224u` bytes, and App A's
   camera constants. `Setup`: the steps `"images"`, `"camera"` and `"pipeline"`.
3. `MakeImages`: if the width is not `kPanels` times the height, return `InvalidArgument`. A lambda that builds an
   image of a width by the height, a format, a usage and a name. For k of 0 and 1: `depth_` k, the height wide,
   `VK_FORMAT_R32_SFLOAT`; `average_` k, `kPanels` times the height wide, `VK_FORMAT_R32G32B32A32_SFLOAT`; both
   `VK_IMAGE_USAGE_STORAGE_BIT`. `picture_`: `kPanels` times the height, `VK_FORMAT_R8G8B8A8_UNORM`,
   `VK_IMAGE_USAGE_STORAGE_BIT` and `VK_IMAGE_USAGE_TRANSFER_SRC_BIT`.
4. `MakeCamera`: as App A's.
5. `MakePipeline`: a set layout for the compute stage, binding 0 a uniform buffer and 1 to 5 storage images; an
   allocator of two sets, each one uniform buffer and five storage images; for k of 0 and 1, set k: 0 the camera's
   buffer, 1 `depth_` k, 2 `depth_` of 1 less k, 3 `average_` k, 4 `average_` of 1 less k, 5 the picture, each in
   `VK_IMAGE_LAYOUT_GENERAL`.
6. `DispatchFor()` of the height by the height in groups of 8 by 8, `ValidateDispatch()` as App A's, a log line; the
   pipeline from `"Shaders/accumulate.comp"` with the set layout.
7. `ExecuteIteration`: App A's eye and matrix, with the aspect `1.0f`; a `Camera` with the matrix, its inverse, the
   eye, the frame's index and `seed_`; `Write()` and `Flush()`.
8. After beginning, in place of the clear: on frame 0 the four images from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_GENERAL`; App A's barrier at the start of the frame; the picture to `VK_IMAGE_LAYOUT_GENERAL`;
   bind, the set of the frame's index modulo 2, dispatch; the picture to `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`; the
   blit and the target as App A's.
9. `Shaders/accumulate.comp`, new: version 450, local size 8 by 8; the `Camera` block as the README gives it; `depth`
   (`r32f`, `writeonly`) at 1, `previousDepth` (`r32f`, `readonly`) at 2, `average` (`rgba32f`, `writeonly`) at 3,
   `previousAverage` (`rgba32f`, `readonly`) at 4, `picture` (`rgba8`, `writeonly`) at 5.
10. The constants as the README gives them; `Hash()`, `Random()` and `RandomUnit()` as the README gives them;
    `HitBall()` and `Hit()` as App A's, with the plain floor's and wall's colours.
11. `Blocked()` of a point and a direction: true when the direction's z is below `0.0` and the point is in front of
    the wall by more than `0.001`; true when `HitBall()` of any ball is above `0.0`; else false.
12. `Sample()` of a point, its normal and albedo, and the state, `inout`: the point [[moved]] `0.001` along the normal; the
    sun's direction, `normalize()` of `kSun` plus `kSunSize` times `RandomUnit()`; the sky's, `normalize()` of the
    normal plus `RandomUnit()`; each light `0.0` when `Blocked()`; the albedo times their sum.
13. `Show()` of a panel, a pixel, the panel's size and a `vec4`: the place, the pixel plus the panel times the
    width across; `imageStore()` the `vec4` into `average` there, and its rgb, each at most `1.0`, alpha `1.0`, into
    `picture`.
14. `main`: the pixel, the size from `imageSize()` of `depth`, outside returns; Step 9's ray and `Hit()`; `p`; the
    state is `Hash()` of one number, the pixel's index exclusive-or `Hash()` of the frame times `0x9e3779b9u` plus
    the seed; `s` is `Sample()`. `clip` is `viewProjection` times p; `imageStore()` into `depth` its z over its w.
    For now `Show()` of `s` with frames `1.0` in all three panels.

@rules
the images: depth one panel's size, `R32_SFLOAT`; averages three panels wide, `R32G32B32A32_SFLOAT`; both storage only; two pairs, frame f writing pair f % 2 | the shader declares `r32f` and `rgba32f`, and next frame's history is this frame's images. 32-bit averages: 8 bits stop an average getting better (Lesson 138, Step 5).
the width three times the height | three square panels; the checks read them at 768 by 256.
the `Camera` block as the README gives it, 224 bytes | the README's contract; the `static_assert` holds the C++ struct to it.
the sample, the random numbers and their order as the README gives them | the checks' ranges were measured with these samples: the spreads they read are this noise's.
this frame's depth stored as z / w of its clip position, from this step on | App B keeps a depth buffer's depth, as a renderer does; the README's contract. Step 18 reads last frame's, so every frame must leave its own. Measured with the store left until Step 18: Steps 15 to 17 stop at stage 4, the validation layer (1.4.357) reporting `WRITE_AFTER_WRITE hazard detected` on binding 1, `depth`, though the shader never writes it: the layer's shader-access check counts the declared, bound image (renders/no-store.out).

@checks "The averages follow the motion vectors" and "The depth test throws the ghost away" pass by accident, one sample's means landing in their ranges, and "Lesson 138's average starts over when the camera [[moves]]" passes: every panel is one sample. The three spreads that passed on grey fail: one sample spreads by 0.169 to 0.171. No check reads the depth yet: only Step 18's right panel reads it, a frame
later.

@hint
App A's `Hindsight.cpp` has nearly all of the C++: copy its shape. The traps: the averages are three panels wide, the
depth one; and the depth stored is the clip position's z over its w, not App A's w.

@pseudo
MakeImages: width == 3 * height, else InvalidArgument
    k = 0, 1: depth_[k] height x height R32_SFLOAT, STORAGE
              average_[k] 3 height x height R32G32B32A32_SFLOAT, STORAGE
    picture_ 3 height x height RGBA8, STORAGE | TRANSFER_SRC
MakePipeline: layout 0 uniform buffer, 1 to 5 storage images; 2 sets
    set k: 0 camera, 1 depth_[k], 2 depth_[1 - k], 3 average_[k],
           4 average_[1 - k], 5 picture_                (GENERAL)
    groups_ = DispatchFor(height x height, 8 x 8); the pipeline
ExecuteIteration: camera = {vp, inverse(vp), eye, index, seed_}
    frame 0: the four images UNDEFINED -> GENERAL; barrier; dispatch
    with set_[index % 2]; the blit as App A's

accumulate.comp:
Blocked(p, d): d.z < 0 and p.z > kWallZ + 0.001, or any HitBall > 0
Sample(p, n, albedo, inout state): o = p + 0.001 n
    sun = normalize(kSun + kSunSize * RandomUnit(state))
    sky = normalize(n + RandomUnit(state))
    return albedo * ((Blocked(o, sun) ? 0 : 0.7 max(dot(n, sun), 0))
                     + (Blocked(o, sky) ? 0 : 0.45))
Show(panel, pixel, size, a): at = pixel + (panel * size.x, 0)
    average[at] = a; picture[at] = (min(a.rgb, 1), 1)
main: Step 9's ray; p; state = Hash(index ^ Hash(frame * 0x9e3779b9 + seed))
    s = Sample(p, n, albedo, state)
    clip = viewProjection * (p, 1); depth[pixel] = clip.z / clip.w
    for now: Show(0, 1 and 2, pixel, size, (s, 1))

@mine

@seen The scene three times, each panel one sample a pixel: grainy floor and wall, darker grain near the balls. The
depth is never shown: from Step 18 the right panel uses it. 3 of 7.

## Step 16 · The left panel: Lesson 138's accumulation {quick}

@job
The left panel averages its samples the way Lesson 138's accumulation does: the app keeps an `AccumulationState`, and
each frame asks `NextAccumulationFrame` with a key that holds this frame's [[view]]-projection matrix; the weight it gives
goes to the shader as `stillWeight`. The shader's left panel is last frame's left average at the same pixel [[moved]]
towards this frame's sample by that weight, or the sample alone when the weight is 1.

@idea
1. **The key says what the picture is.** [Lesson 138](lesson:138#step-8)'s `NextAccumulationFrame` (Step 8 there)
   compares this frame's key with the one the average was made under: any field different, and the average is of
   another picture: start over, weight 1. Otherwise the weight is this frame's samples over all so far.
2. **The camera is in the key.** Its [[view]]-projection matrix, 16 floats, column by column: the camera [[moved]] every
   frame here, so every frame starts over, and the left panel keeps one sample's noise. With `--step 0` the key stays
   the same, and in the finished app the three panels come out the same, pixel for pixel (`renders/counts.out`).
3. **The update, as the shader does it.** `average + (sample - average) x weight` ([Lesson 138](lesson:138#step-9),
   Step 9's `Accumulate`). A weight of 1 is the sample alone: the shader takes it as it is rather than computing it
   from last frame's average, which on the first frame is nothing at all.

@plan
1. `Ghosts.hpp`: include `PathTracing/Accumulation.hpp`; a member `still_`, an `AccumulationState`.
2. `ExecuteIteration`, after the matrix: an `AccumulationKey` whose `viewProjection` holds the matrix's 16 floats,
   copied with `std::memcpy` from `glm::value_ptr()`; its `extent` one panel, the height by the height; its
   `maxBounces` `1u`. `NextAccumulationFrame()` of `still_`, the key and `1u`; the camera's `stillWeight` is its
   `weight`.
3. `accumulate.comp`, in place of the left panel's stand-in: `kept`, the rgb of `previousAverage` at the pixel;
   `Show()` in panel 0 of `s` when `stillWeight` is at least `1.0`, else `kept` plus `s` less `kept` times
   `stillWeight`; frames `0.0`.

@rules
the key's `viewProjection` this frame's matrix | Lesson 138's rule: an average made under another camera is of another picture. Measured with the matrix left out of the key: the left panel never starts over, smooth, 0.035, 6 of 7 (run b08).
the weight 1 taken as the sample alone | a weight of 1 starts over; last frame's average is not read then, and on the first frame there is none.

@checks No check changes: the camera [[moved]] every frame, so Lesson 138's accumulation started over every frame, and the left panel is still one sample.

@hint
`glm::value_ptr(m)` is a pointer to a matrix's 16 floats, column by column, as the key's array holds them.

@pseudo
Ghosts.hpp: PathTracing::AccumulationState still_
ExecuteIteration, after vp:
    key.viewProjection = vp's 16 floats (memcpy from value_ptr(vp))
    key.extent = (height, height); key.maxBounces = 1
    camera.stillWeight = NextAccumulationFrame(still_, key, 1).weight
accumulate.comp, left panel:
    kept = previousAverage[pixel].rgb
    Show(0, pixel, size, (stillWeight >= 1 ? s
                          : kept + (s - kept) * stillWeight, 0))

@mine

@seen The same three grainy panels. 3 of 7.

## Step 17 · The middle panel: reprojected, with no test {think}

@job
The middle and right panels follow each pixel's motion vector back into last frame's averages, App A's way, and add
this frame's sample to what they find there with the running average. The app gives the shader last frame's matrix and
`hasHistory`, as App A's does. Off-screen, or with no last frame, the average starts from the sample, one frame. For
now both panels do the same; Step 18 gives the right one the depth test.

@idea
1. **Last frame's pixel, as App A found it.** `previousViewProjection x (p, 1)`, divided by its w, the viewport
   transform, rounded down: App A's motion vector and pixel in one line, since nothing else needs the vector here.
2. **The running average, with its count.** With history h, rgb the average and a its frames: `h.rgb + (s - h.rgb) /
   (h.a + 1)`, and `h.a + 1` frames. Each new sample gets 1 / (frames so far + 1) of the result, so that after n
   frames every sample counts 1 / n: [Lesson 138](lesson:138#step-1), Step 1's running average, its count kept per
   pixel instead of per picture, because each pixel's history is its own.
3. **A ghost, by design.** Where the camera now sees floor a ball hid, last frame's pixel held the ball's average and
   its many frames. The floor's samples go into it one share at a time: a pixel that held 20 frames of the ball still
   holds two thirds of it after 10 frames of floor, 20 of its 30. The middle panel keeps that on purpose: it is the
   ghost the right panel will not have.

@plan
1. `Ghosts.hpp`: App A's `previousViewProjection_`.
2. `ExecuteIteration`: the camera's `previousViewProjection` and `hasHistory` as App A's; after ending the command
   buffer, `previousViewProjection_` takes this frame's matrix.
3. `accumulate.comp`: `Accumulate()` of a history and a sample: the frames, the history's a plus `1.0`; the history's
   rgb plus the sample less it, over the frames; and the frames.
4. `main`, after `s`: `previous`, `from` (`floor()` of the position, as integers) and `onScreen` (a last frame, and
   `from` inside one panel), as App A's.
5. `none` is `s` with frames `1.0`. The middle panel: on screen, `Accumulate()` of `previousAverage` at `from` plus
   one panel's width; else `none`. For now the right panel the same, two panels' width across.

@rules
last frame's pixel `floor()` of last frame's position, inside one panel to be on screen | App A's, Lesson 24's two steps. Measured with last frame's average read at the same pixel, not where the motion vector leads: the red ball smeared, 0.391, 6 of 7 (run b03). With no on-screen test: 7 of 7, every check's value the same (run b04): at the edges, where no check reads, the middle panel then reads the panel beside it, or outside the image. Checked only by reading it.
each frame's share `1 / (frames so far + 1)`, the frames counted in the average's fourth channel | after n frames every sample counts alike (Lesson 138, Step 1). Measured with a fixed share of 1/2: the floor's spread 0.104 and the ghost gone in a few frames, 3 of 7 (run b06). With `1 / frames so far`: one sample's noise, 0.171, 3 of 7 (run b07).
off-screen, or no last frame: the sample, one frame | there is no history to add to.

@checks "With no test, the red ball leaves a ghost" and the three spreads start passing; "The depth test throws the ghost away" fails now, since the right panel has the ghost too. 6 of 7.

@hint
The history's frames ride along in its fourth channel: read it, add 1, store it. The trap: each panel reads its own
last frame, one panel's width further across for each panel.

@pseudo
Accumulate(h, s): frames = h.a + 1
    return (h.rgb + (s - h.rgb) / frames, frames)
main, after s:
    previous = previousViewProjection * (p, 1)
    from = ivec2(floor((previous.xy / previous.w * 0.5 + 0.5) * size))
    onScreen = hasHistory != 0 and from inside 0 to size
    none = (s, 1)
    Show(1, pixel, size, onScreen ?
             Accumulate(previousAverage[from + (size.x, 0)], s) : none)
    Show(2, ...) the same with from + (2 size.x, 0)      (until Step 18)

@mine

@seen The middle and right panels smooth, a red ghost trailing right of the red ball in both, and a green one right of the green ball. 6 of 7.

## Step 18 · The right panel: the depth test, on a depth buffer's depth {think}

@job
The right panel throws history away where last frame saw something else. Last frame's depth, which Step 15's code
stored as a depth buffer holds it, the clip position's z over its w, is read at the pixel the motion vector leads to,
turned back into a depth along the [[view]] and compared, within 1%, with p's depth in last frame's [[view]], the w of last
frame's clip position. The same [[surface]]: the running average; otherwise the average starts again from the sample.

@idea
1. **What a depth buffer holds.** Since Step 15, App B stores z / w, as a depth buffer would: from 0 at the near
   plane to 1 at the far one, `f / (f - n) - f n / ((f - n) d)` ([Lesson 43](lesson:43#step-1), Step 1). It is not a
   distance: everything from about 10 units on shares the last hundredth of it.
2. **Back to a depth first.** Solved for d, Lesson 43's formula is `d = n f / (f - z (f - n))`: the near and far
   planes of the app's projection, 0.1 and 100, are the shader's constants. Then the test is App A's, two depths along
   last frame's [[view]], within 1%.
3. **Compared as stored, the ghost gets through.** Take round numbers, not this scene's: a ball 4 away and the floor
   behind it 5.5 away. They are 27% apart as depths, and their z's 0.0068 apart, under 1% of 0.98: the ghost would stay. The figure has the numbers.
4. **Thrown away means one frame.** Where the test fails, the right panel's average is the sample alone, its frames 1:
   the pixel starts again, noisier for a few frames, and the ghost is gone.

@figure zdepth

@plan
1. `accumulate.comp`: `kNear` of `0.1` and `kFar` of `100.0`; `ViewDepth()` of a z: `kNear` times `kFar` over
   `kFar` less z times `kFar` less `kNear`.
2. After `onScreen`: `sameSurface` is false; on screen, `seen` is `ViewDepth()` of `previousDepth` at `from`, and
   `sameSurface` is whether `abs()` of `seen` less `previous` w is at most `0.01` times `previous` w.
3. The right panel: on screen and the same [[surface]], `Accumulate()` of `previousAverage` at `from` plus two panels'
   width; else `none`.

@rules
the stored z turned back with `n f / (f - z (f - n))`, n 0.1 and f 100, before the comparison | Lesson 43, Step 1: z is `a + b / d`, not a distance. Measured with the z's compared as stored, 1% apart: the ghost stays in the right panel, 0.475, 6 of 7 (run b09). As if z ran evenly from near to far, `n + z (f - n)`: no depth matches, one sample's noise, 5 of 7 (run b10). As if it were reversed depth, `n f / (n + z (f - n))`: the same, 5 of 7 (run b11).
the same [[surface]] when the two depths are within 1% of the w of last frame's clip position | App A's test. Measured with the right panel not tested: the ghost there too, 0.444, 6 of 7 (run b02).
history thrown away means the sample with frames 1 | the average starts again. Measured with the sample kept but last frame's frames still counted: the uncovered floor spreads by 0.102, 6 of 7 (run b05).
the middle panel never tested | it shows the ghost. Measured with the middle panel tested too: no ghost anywhere, 6 of 7 (run b01).

@checks "The depth test throws the ghost away" passes again, now for its reason: all seven pass.

@hint
One `bool`, set inside an `if (onScreen)`: there is nothing to read off screen. The trap: `previous.w`, not
`previous.z / previous.w`, is the depth to compare with once the stored z is turned back.

@pseudo
kNear = 0.1; kFar = 100
ViewDepth(z) = kNear * kFar / (kFar - z * (kFar - kNear))
after onScreen:
    sameSurface = false
    onScreen: seen = ViewDepth(previousDepth[from].r)
              sameSurface = |seen - previous.w| <= 0.01 * previous.w
    Show(2, pixel, size, onScreen and sameSurface ?
             Accumulate(previousAverage[from + (2 size.x, 0)], s) : none)

@mine

@seen The right panel's ghosts are gone: the floor beside each ball a little grainier, where it started again. App B passes all five stages, 7 of 7.

# Run it

## Step 19 · Run it {quick}

```
REM Linux: ./RunApps.sh 147
RunApps.bat 147
```

**Done when** all five stages pass for both apps: App A 9 of 9, App B 7 of 7. `RunApps` was run here on Linux, with
the course's GPU, lavapipe, through the app simulation (`sim/final_a.txt` and `sim/final_b.txt`). No window has been opened here (the machine
has no display), and the apps have not been run on Windows or on a hardware GPU.

@box At work
Real-time renderers reproject every frame, with a motion vector a pixel from the rasteriser in place of a second ray, and
reject history by depth, as here, by normal, and by colour: a history far outside the colours around the pixel this
frame is clamped or dropped. Objects that move bring their own motion vectors, last frame's transform beside this
frame's, which App A's camera-only vectors leave out. Disocclusions are where temporal methods are weakest, and where
the denoiser of Lesson 151 has the least to work with.
@end

# Where this shows up next

- [Lesson 148](lesson:148) is temporal and spatial reuse.
