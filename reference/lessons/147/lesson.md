lesson: 147
title: Reprojection and its failures
emoji: 🎞️
kind: Shader
time: about four hours: ten minutes of warm-up, fifty of reading with measurements, then eleven steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 146, about ten minutes. A colleague's lights are chosen exactly as often as their power says, and
the estimate still comes out a quarter short. Before you open a hint, say what chance light 2 of four, powers 1 to 4,
is chosen with.

@fixit 146a

# Before you start

@outcome
Reusing last frame's work starts with one question for every pixel: where was this [[surface]] last frame, and did last
frame see it? **Reprojection** answers it: find where last frame's camera saw the point, fetch what last frame kept
there, and check its depth. Measured first, on the course's GPU, with a program in plain Vulkan: a checkered floor and
a box, the camera [[moved]] 0.6 to the right, and every pixel classed by whether last frame saw it. Then two apps of
yours on your framework, checked by `RunApps`. App A shows where each pixel was last frame. App B averages noisy
samples over 24 frames, with and without a test of depth.

**Time:** about four hours: ten minutes of warm-up, fifty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two frames, one history {background}

A path tracer that reuses its samples across frames, as Lesson 138's running average did and Lesson 148's
reservoirs will, keeps for each pixel what last frame found there: its **history**. It has to know which of last
frame's pixels belongs to which of this frame's. When the camera stands still, the same pixel. When it [[moves]], the
[[surface]] a pixel sees now was somewhere else in last frame's image, or nowhere.

Here the camera looks from (-0.3, 1.6, 2.2) in frame 0 and from (0.3, 1.6, 2.2) in frame 1. Both frames look the same
way: along the line from (0, 1.6, 2.2), halfway between the two eyes, to (0, 0.2, 0). So the camera slides sideways,
and its forward, right and up directions stay the same. The floor and the box on it are checkered so a wrong fetch
shows. Two passes of one shader, Part 1's (`renders/shaders/shader.comp`), which traces each pixel's ray with a ray
query into the floor and the box:

@figure passes

## Step 2 · Three classes {background}

For each pixel of frame 1, the shader traces its camera ray to the [[surface]] `p`, then:

@figure tests

- **Project** is the camera ray run backwards: `p - eye` measured along frame 0's forward, right and up directions,
  divided by the distance ahead and the field of [[view]], gives the pixel coordinate. Pixel centres are whole numbers
  there, so the nearest pixel is the coordinate plus a half, rounded down.
- **Off-screen**: the nearest pixel is outside 0 to 127: frame 0 never looked there.
- **Disoccluded**: frame 0 recorded, at that pixel, the distance to what it saw. If that is not `p`'s distance from
  frame 0's eye, within 1%, frame 0 saw something else there: the box, in front.
- **Valid**: otherwise. The history's colour is this [[surface]]'s.

Why a tolerance at all: frame 0 holds the distance along the ray through its pixel's centre, and `p` lands anywhere
within half a pixel of that centre. The two distances are of two points of one [[surface]], up to half a pixel apart.
Worked out in double on the CPU, with no 32-bit float anywhere, for the floor alone (`renders/tolerance.py`):

@terminal renders/tolerance.out 1-5

The two distances differ by a median of 0.0008 and at most 0.014, 0.13% of the distance, and only 6 pixels
agree to 0.000001. The 0.0008 comes from the pixel's half-width, not float rounding. Why 1% of the distance
rather than a fixed amount: what frame 0 saw lies 1.90 to 13.05 away (Step 3). The ground one pixel covers grows with
the distance, so a tolerance that grows with it fits near and far alike. This scene's distances span too little to
show the difference (Step 4's second Deeper box); a scene whose distances span far more would, and this lesson does not
measure one.

## Step 3 · Measured: the classes, against exact visibility {background}

A program in plain Vulkan ran Part 1's shader, both passes, with the validation layer, 1.4.357, on the course's GPU,
lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318). Then it classed each pixel of frame 1 again on the CPU in double,
the floor and the box intersected exactly. A pixel is disoccluded when the box is between frame 0's eye and the point
(`renders/measure147.cpp`). Everything it printed is in `renders/make.out`, whose last line names the GPU,
its driver and the layer's version:

@terminal renders/make.out 1-11

@image 147-given.png,147-nodepth.png Left: as written. Right: no depth test. In each, the classes on the left, valid grey, disoccluded black, off-screen white; 4 x the history's error on the right.

The GPU classed 12,482 pixels valid, 365 disoccluded and 3,537 off-screen; the CPU, with exact visibility, 12,496, 351
and 3,537. They agreed on 16,368 of 16,384.

@details Deeper: the 16 pixels, and the history's error
The GPU compares the depth frame 0 stored at a whole pixel, the CPU the exact line of sight to the point itself, and
the 16 where they differ are where those two disagree. In 15 the GPU said disoccluded and the CPU valid: the nearest
pixel of frame 0 saw another [[surface]] than the point itself. In 1 it was the other way round: the nearest pixel saw
this [[surface]], within 1%, while the exact line of sight to the point is blocked by the box. The picture's right half
holds 4 x the history's error, clamped to 1, and its mean is 0.0265: the history fetched is close to this frame's
colour, not equal to it everywhere. Which pixels carry the error was not measured; a likely place is where the nearest
pixel falls across a checker edge. The validation layer reported no error in any
run. The program's messenger listens for errors only and returns `VK_FALSE`, so every call goes on to the driver.
@end

## Step 4 · Measured: four mistakes, and two changes that show nothing {background}

@terminal renders/make.out 12-40

| The change | The GPU's classes | What it shows |
|---|---|---|
| no depth test | 12,847 valid, 0 disoccluded | the hidden floor grey, 4 x its error 0.29: a ghost of the box |
| projected with frame 1's eye | 1,966 valid, 14,418 disoccluded | nearly everything black |
| an absolute depth tolerance, 0.000001 | {os|8|7} valid | the floor black |
| the old position truncated, not rounded | {os|10,564 valid, 2,347 disoccluded|10,349 valid, 2,562 disoccluded}, 3,473 off-screen | the floor speckled black |

@figure rounding

- **No depth test**: the floor the box hid in frame 0 takes the box's colour from the history. 4 x the error there,
  0.29, is the box pasted onto the floor.
- **Frame 1's eye**: the point projects to its own pixel of frame 1. Frame 0's depth there, seen from another eye, is
  not its distance from frame 0's eye, so almost every pixel is disoccluded.
- **An absolute tolerance**: the distance frame 0 holds is its pixel centre's, up to half a pixel from the point
  (Step 2), so almost no pixel agrees to 0.000001.
- **Truncated**: `int(old)` drops the fraction, so it gives the nearest pixel only when the fraction is below a half;
  where the neighbour it fetches saw something else, the floor is speckled black.

@details Deeper: the truncated run, pixel by pixel
The shader run again with each pixel marked where the pixel fetched was not the nearest (the second block above):
{os|7,826|8,065} pixels. 6,465 were a column off, where the fraction across was a half or more. {os|3,041|3,223} were a row off, which looks
odd, since the camera only slid sideways and every point stays on its own row. In exact arithmetic its row in frame 0
is a whole number. In floating point it came out a hair below it often enough, which `int()` drops to the row above.
Of the {os|7,826, 5,620|8,065, 5,649} still passed the 1% test, the neighbour's distance being close enough, and {os|2,206|2,416} did not:
the speckles. And 64 points just past an edge of frame 0, off the image when rounded, landed on it. The run counts
only the 64; the two reasons are arithmetic. Between -1 and -0.5, `int()` rounds towards 0, not down, and gives
pixel 0. Between 127.5 and 128, the half is not added, and it gives pixel 127. That is why off-screen fell from 3,537
to 3,473.
@end

@details Deeper: two changes that show nothing here
Two changes that make no difference here:

@terminal renders/make.out 41-58

- **An absolute tolerance of 0.03**, 1% of a distance of 3: the same counts as 1%.
- **No barrier between the passes**, with the validation layer's synchronization validation turned on, and the same
  run with the barrier for comparison: the same counts, means and windows, and the layer said nothing in either. Layer
  1.4.357 judges a shader's own reads and writes only with its setting
  `syncval_shader_accesses_heuristic` on, which your framework turns on and this program does not. The same program
  with the setting on (`renders/make-heuristic.out`):

@terminal renders/make-heuristic.out 47-60

  The layer now reported a `WRITE_AFTER_WRITE` hazard on the history in both runs, with the barrier too (its words
  are in `renders/words-heuristic.out`). The setting counts every store a shader contains as made. Part 1's one shader
  contains pass 0's store to the history, even when pass 1 runs it and skips that branch. The barrier only lets pass 1
  read. So Part 1 cannot show the barrier either way. App A splits the two passes into two shaders, each storing
  only what it stores, and there the barrier left out is caught (Step 9, run a15). A missing barrier is a bug whatever
  a tool says: Vulkan does not promise that pass 1 sees pass 0's writes without it, and another GPU may run the two
  dispatches overlapped.
@end

## Step 5 · Two apps: where it was, and the ghosts {background}

Steps 1 to 4 measured one pair of frames with a program in plain Vulkan. Now two apps of yours, on your framework,
take the idea to the way a renderer does it:

- a **motion vector** a pixel instead of a second ray;
- render targets that last from one frame to the next;
- a history averaged, not only fetched.

Neither app traces a ray. Each ball, the floor and the wall are worked out in the shader, so the device needs no
extension and no feature. It needs only a queue family for graphics, which the blit onto the target needs, and for
compute.

**App A, where was it last frame?** A camera slides past three balls on a checkered floor before a checkered wall,
0.3 to the right and 0.075 up each frame, always looking at the same point. Pass 1 draws each frame into **render
targets** half the output's size, as [Lesson 94](lesson:94#step-7) (Step 7 there) sizes them: the colour, the depth
along the [[view]], and the motion vector. A **motion vector** is where last frame's camera put the point a pixel sees
now, less the pixel itself. It needs no second ray, since last frame's camera matrix takes the point to last frame's
picture (Step 11 works it out). Pass 2 follows each motion vector back into last frame's targets and classes the pixel,
as Step 2 did. The output is a poster of the four targets' worth, two by two: the frame, its motion vectors, last
frame's colour brought back along them, and the classes, valid dark green, disoccluded magenta, off-screen amber.

@figure frame_a

**App B, ghosts, and the depth test.** The same balls on a plain floor before a plain wall, lit by a soft sun and by
the sky, one random sample a pixel each frame: as noisy as one sample is. The camera slides 0.05 a frame for 24 frames,
and three panels average the same samples three ways. On the left, [Lesson 138](lesson:138#step-3)'s accumulation (Step
3 there): its key holds the camera's matrix, the camera [[moved]], so every frame it starts over and keeps one sample's
noise. In the middle, reprojected with no test: smooth, but where the camera now sees floor a ball hid, the average
found there is the ball's, and a **ghost** of each ball trails beside it. On the right, reprojected with the depth test:
where last frame saw something else, the history is thrown away and the average starts again; no ghost. App B stores
its depth as a depth [[buffer]] does, which is no distance ([Lesson 43](lesson:43#step-1), Step 1): Step 18 turns it
back into one before it compares two.

@figure panels

@image 147-reference-a.png,147-reference-b.png The two finished apps, as `RunApps` captures them: App A, 512 by 512, and App B, 768 by 256.

## Step 6 · Measured: what each mistake looks like {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the course's [[reference]]
framework and the validation layer 1.4.357 on lavapipe. Each mistake is a patch in `renders/variants/`; what each run
printed is in `renders/appvariants.out`, with every check's value, passing or not. Each run's messenger is the
framework's own, which logs what the layer reports and lets the call go on. Neither app's spec names a shader, so stage
3 has nothing to look for, and a mistake shows in one of two ways:

- **Stage 4** stops: the layer reported something, the app ran on to its end (or crashed), and the run fails on the
  count of errors.
- **Stage 5** fails some of the checks of the picture (9 for App A, 7 for App B), and names them.

One run, a01, App A with no depth test:

@terminal renders/appvariants.out 17-35

The same run as `RunApps` captured it, and App B with no depth test in the right panel (run b02):

@image 147-a01-no-depth-test.png,147-b02-right-not-tested.png Left: App A with no depth test (run a01): the red ball twice in the history. Right: App B with no depth test in the right panel (run b02): the ghosts there too.

Four mistakes pass every check, each for a reason said where its code is written. The By-hand answers name the runs;
the table has all of them.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to: this lesson's (147), or an older one the apps use (24 and 94 in App A,
138 and 43 in App B). A run named a.. changes App A, b.. App B.

| Run | Lesson | The change | Where `RunApps` stops | What it shows |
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
| a14 | 94 | the targets made for `Sampled`, not `Storage` | stage 4 | `VUID-VkWriteDescriptorSet-descriptorType-00339`, then exit code -1073741819, an access violation |
| a15 | 94 | no barrier between pass 1 and pass 2 | stage 4 | `READ_AFTER_WRITE hazard detected` (layer 1.4.357) |
| a16 | 94 | last frame's bindings written with this frame's pair | stage 5, 7 of 9 | the near floor disoccluded, 0.583 |
| a17 | 94 | the same set every frame: the pairs never swap | stage 5, 7 of 9 | the near floor disoccluded, 0.583 |
| a18 | 94 | the targets [[moved]] from `UNDEFINED` every frame | passes, 9 of 9 | every value the same |
| a19 | 94 | no barrier at the start of a frame | passes, 9 of 9 | every value the same |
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
@end

# Part 2 · Where the code goes

## Step 7 · Two apps, five files and four {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/147a/Source/` (new) | `main.cpp`, `Hindsight.hpp`, `Hindsight.cpp`, `Shaders/scene.comp`, `Shaders/reproject.comp` | 8 to 13 |
| `Apps/147b/Source/` (new) | `main.cpp`, `Ghosts.hpp`, `Ghosts.cpp`, `Shaders/accumulate.comp` | 14 to 18 |

Given: each app's `README.md`, the whole assignment (what it draws, its scene and camera, its numbers, its option or
options, its checks), and `expected.spec` (the checks). Each README gives the shaders' uniform block, `Camera`, which
the app fills each frame and the shaders read: its members, their order and its 224 bytes are the contract between
them.

Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses, `ExecuteIteration` records and
submits one frame, and `main.cpp` is the one line that runs it. Each app also uses older lessons, where it needs them:

- App A uses [Lesson 24](lesson:24) (a clip position divided by its w, then the viewport transform, to a position in
  pixels: the motion vector). It uses [Lesson 94](lesson:94) (render targets: their size from the output's, their
  usage from every way they are used, and a hand-over between the pass that writes them and the pass that reads them).
- App B uses [Lesson 138](lesson:138) (the running average, each frame's share 1 / (frames + 1), and its key, which
  starts the average over when the camera [[moves]]). It uses [Lesson 43](lesson:43) (a depth [[buffer]]'s z is
  not a distance: it goes back to one before two depths are compared).

`RunApps.bat 147` runs App A, then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 147a` runs only App A. Run `RunApps.bat 147a` before writing
anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 8 · App A: the app, its option, and a device {quick sim=8}

App A's first form runs. It has the class with one option of its own, a device that can dispatch, and a frame that
clears the whole target to a dark grey until Step 9 draws:

```
VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};                         // 26 of 255 in each channel, once captured
VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
```

**The contract.** The constructor declares the option `step` (how far the camera slides each frame, 0.3). `Setup` runs
one step, `"device"`. Each frame clears `whole` of the target to `grey`, leaves it in `FinalLayout()`, and submits once.

The framework owns the command line, the log, the device, the target and the frame loop. `main.cpp` hands the class to
`FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
([Lesson 37](lesson:37#step-21), Step 21). `AddOption` names an option and the variable it is read into; the parsing
happens after the constructor and before `Setup` ([Lesson 37](lesson:37#step-17), Step 17). `RunSteps` runs each
named step and logs the one that fails ([Lesson 37](lesson:37#step-11), Step 11).

The device: a `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) with `ComputeOperations()`, a queue family
that can dispatch, given to `CreateDevice`. The scene is worked out in the shaders, so no extension and no feature.
Graphics, asked for by default, stays: Step 9's blit, `vkCmdBlitImage`, must be recorded from a pool whose queue family
supports graphics. A device that cannot be made comes back from `Setup` as an error, which the framework logs before it
ends the run with code 1.

The target is in `UNDEFINED` at the start of every frame. It is transitioned ([Lesson 26](lesson:26#step-14), Step 14)
to `TRANSFER_DST_OPTIMAL`, the layout a clear writes in ("imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR,
VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL", `VUID-vkCmdClearColorImage-imageLayout-01394`). After
the clear it goes to `FinalLayout()`, the layout the framework captures it from.

**Also required.** The class `Apps::Hindsight`, final, in `Source/Hindsight.hpp` and `Source/Hindsight.cpp`,
`main.cpp` only running it (the README's names; `RunApps` builds every `.cpp` of `Source/`). The checks run with the
option's default: every motion vector and every crescent of disocclusion they read is this step's. No run here left a
transition out or submitted twice, so those are checked only by reading.

**Write** `main.cpp`, `Hindsight.hpp` and `Hindsight.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into the function that keeps it.
@end

@mine

@seen Every stage runs: the spec names no shader, so stage 3 has nothing to look for, and the grey frame is checked. 0 of 9.

## Step 9 · The targets, the camera, and two passes {think sim=9}

`Setup` gains three steps, `"targets"`, `"camera"` and `"pipelines"`, and each frame runs two passes,
`Shaders/scene.comp` and `Shaders/reproject.comp`, both new, in a first form. The numbers of the default 512 by 512
output, and pixel (90, 160) of the targets in frame 2, the third frame, which the checks read (`kStart`, `kSlide` and
`kLookAt` are the README's camera):

```
FrameGraph::TargetSize half{FrameGraph::TargetSize::Mode::RelativeToOutput, 0u, 0u, 0.5f};   // half the output's size
VkExtent2D extent = FrameGraph::ResolveExtent(half, {512u, 512u});   // 256 x 256: a quarter of the poster
VkImageUsageFlags target = FrameGraph::RequiredUsage({FrameGraph::TargetUse::Storage});    // STORAGE
VkImageUsageFlags poster = FrameGraph::RequiredUsage({FrameGraph::TargetUse::Storage, FrameGraph::TargetUse::CopySource});
Pipelines::DispatchSize groups = Pipelines::DispatchFor({256u, 256u, 1u}, {8u, 8u, 1u});  // 32 x 32 x 1
uint32_t writes = 5u % 2u;                                           // 1: frame 5 writes pair 1, reads pair 0
glm::vec3 eye = kStart + 2.f * 0.3f * kSlide;                        // frame 2: (-0.6, 1.85, 4.2)
glm::mat4 vp = Common::Perspective(glm::radians(50.f), 1.f, 0.1f, 100.f) * Common::LookAt(eye, kLookAt);
glm::vec2 ndc = (glm::vec2{90.f, 160.f} + 0.5f) / 256.f * 2.f - 1.f;  // (-0.293, 0.254): pixel (90, 160)'s centre
glm::vec4 far = glm::inverse(vp) * glm::vec4(ndc, 1.f, 1.f);         // a point on the far plane, before the divide
glm::vec3 d = glm::normalize(glm::vec3(far) / far.w - eye);          // (-0.006, -0.409, -0.912): ahead and down
glm::vec3 shown = 0.5f + 0.5f * d;                                   // bytes 127, 75, 11
```

`poster` is `STORAGE | TRANSFER_SRC`. `vp` is frame 2's [[view]]-projection matrix: the README's projection of 50
degrees, aspect 1, near 0.1 and far 100, times the view from the eye towards `kLookAt`.

**The contract.** `"targets"` makes, at `extent`, two pairs of a colour target (`R8G8B8A8_UNORM`) and a depth target
(`R32_SFLOAT`), and one motion target (`R32G32B32A32_SFLOAT`), each with the usage `target`. It makes the poster,
the output's size, `R8G8B8A8_UNORM`, with the usage `poster`. A list `ValidateUses` objects to ends the step with
`InvalidArgument`. It logs `targets 256 x 256, the output 512 x 512`. `"camera"` makes a host buffer of one `Camera`.
`"pipelines"` makes one set layout of seven bindings, two sets, `groups` checked by `ValidateDispatch` (`NotSupported`
with its first problem), a log line `32 x 32 groups of 8 x 8, 0.3 a frame`, and the two compute pipelines. Each frame:
the camera written and flushed; on frame 0 the five targets to `GENERAL`; a barrier; the poster to `GENERAL`. Then
pass 1, the hand-over, pass 2, with set `frame % 2`; the poster blitted onto the target. For now `scene.comp`
stores `shown` in the colour target, and `reproject.comp` puts the colour target in the poster's top-left panel, black
in the others.

- **Half the output's size.** The poster shows four images two by two. `ResolveExtent` ([Lesson 94](lesson:94#step-7),
  Step 7) of a size relative to the output, scale 0.5, gives it, and follows the output if it changes.
- **Usage from the uses.** `RequiredUsage` ([Lesson 94](lesson:94#step-8), Step 8) turns a list of uses into usage
  bits: the shaders read and write every target as a storage image, and the poster is also blitted. `ValidateUses`
  (the same step) reports a list that cannot be one image's.
- **Two pairs.** This frame's colour and depth are next frame's history, and a frame cannot write over the history it
  reads. Frame f writes pair f % 2 and reads the other. Set k binds the camera at 0, pair k's colour and depth at 1 and
  2, and the motion at 3. At 4 and 5 it binds pair 1 - k's colour and depth, and at 6 the poster. Each image has
  memory of its own ([Lesson 94](lesson:94#step-4), Step 4). They go to `GENERAL` once, on frame 0: a move from
  `UNDEFINED` on a later frame would let the driver throw their contents away.
- **The camera in a uniform buffer.** A uniform buffer is a buffer the shaders read as one block of constants
  ([Lesson 90](lesson:90#step-14), Step 14). The README's `Camera` holds three `glm::mat4`s, a `glm::vec4` and the
  `uint32_t` `hasHistory`, padded with three unused `uint32_t`s. That is 224 bytes: more than the 128 bytes of push
  constants Vulkan 1.3 promises on every GPU (Vulkan 1.4 promises 256).
  A `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) of one `Camera`, written and flushed
  ([Lesson 16](lesson:16#step-13), Step 13) at the start of each frame. The framework waits for each frame's fence, so
  last frame's work is done by then. Frame f's eye is `kStart + f x step_ x kSlide`.
- **The hand-over.** Pass 2 reads what pass 1 wrote, at other pixels than its own: `RecordMemoryBarrier`
  ([Lesson 26](lesson:26#step-25), Step 25) from the compute shader's storage writes to its storage reads, between the
  two. One more at the start of each frame, from last frame's writes to this frame's reads and writes.
- **The ray, backwards.** `ndc` is the pixel's centre in normalised device coordinates: Lesson 24's viewport transform
  run backwards ([Lesson 24](lesson:24#step-5), Step 5). The inverse matrix takes it, at depth 1, to the far plane;
  after the divide by w the ray goes from the eye through that point. For now its direction is the colour.

The tools, all built before:

- `ImageBuilder()` ([Lesson 26](lesson:26#step-16), Steps 16 and 19);
- `DescriptorSetLayoutBuilder()` ([Lesson 30](lesson:30#step-11), Steps 11 and 14), `DescriptorAllocatorBuilder()`
  (Step 17 there) and its `Allocate` (Step 18 there);
- `DescriptorWriter()` ([Lesson 31](lesson:31#step-11), Steps 11 and 13) with `WriteBuffer`, `WriteImage` and
  `Update`;
- `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9), `ValidateDispatch` (Step 11 there) against the limits
  `QueryComputeLimits()` of `Device().PhysicalHandle()` returns (Step 10 there), and `ComputePipelineBuilder()` (Step
  13 there), with the shader at `ShaderPath()` ([Lesson 37](lesson:37#step-13), Step 13).

@byhand
Q: Frame 6: which pair does it write, and which does it read?
A: It writes pair 0, 6 % 2, and reads pair 1, which frame 5 wrote: set 0, whose bindings 4 and 5 are pair 1.
Q: The targets made the output's size, scale 1?
A: The frame fills the whole poster: pass 2 writes it over all four panels' places, and every check fails, 0 of 9 (run a12).
Q: The poster made without the `CopySource` use?
A: Stage 4. The layer, 1.4.357, reports the barrier that takes the poster to `TRANSFER_SRC_OPTIMAL` and then the blit, "srcImage must have been created with the VK_IMAGE_USAGE_TRANSFER_SRC_BIT usage flag set" (`VUID-vkCmdBlitImage-srcImage-00219`). It reports both each frame: 6 errors in 3 frames (run a13). A missing use is reported where the image is used, not where it was made.
Q: The targets made for `Sampled`, not `Storage`?
A: Stage 4. The layer, 1.4.357, reports the set's storage-image writes (`VUID-VkWriteDescriptorSet-descriptorType-00339`), and the run ends with exit code -1073741819 (0xC0000005, an access violation) (run a14).
Q: No barrier between pass 1 and pass 2?
A: Stage 4: `READ_AFTER_WRITE hazard detected` on the colour and motion targets, two a frame (run a15, layer 1.4.357). Your framework turns on the layer's check of shader accesses, and App A's two shaders each store only what they store (Step 4).
Q: Set k written with this frame's pair at 4 and 5 too, or set 0 used every frame?
A: Either way there is no history to find: the near floor disoccluded, 0.583, 7 of 9 (runs a16 and a17), once Step 13 tests.
Q: The targets [[moved]] from `UNDEFINED` every frame?
A: 9 of 9, every value the same (run a18): Vulkan may then throw the contents away, and this GPU kept them. Checked only by reading.
Q: No barrier at the start of a frame?
A: 9 of 9, and the layer reported nothing (run a19): the framework waits for each frame's fence before the next frame begins. Checked only by reading.
Q: The ray through the pixel's corner, `pixel / size x 2 - 1`?
A: Every ray half a pixel off: from Step 11 the motion colours come out 4 or 5 steps off, 4 of 9, the classes 0.274 (run a11).

**Also required.** The formats as the README gives them: the shaders declare `rgba8`, `r32f`, `rgba32f` and `rgba8`.
A `static_assert` holds `Camera` to 224 bytes, and both shaders declare the `Camera` block as the README gives it, under
std140's rules for where each member sits ([Lesson 88](lesson:88#step-3), Step 3). `scene.comp`: version 450, local
size 8 by 8, `colour` (`writeonly`) at 1, `depth` at 2, `motion` at 3; an
invocation outside the targets returns. `reproject.comp`: `colour` at 1, `motion` at 3, `previousColour` at 4 and
`previousDepth` at 5, all `readonly`, the poster at 6, `writeonly`. Each colour goes into the poster clamped to 0 to 1,
alpha 1, and only inside it.

**Write** the steps `"targets"`, `"camera"` and `"pipelines"`, private `MakeTargets()`, `MakeCamera()` and
`MakePipelines()`, the struct `Camera`, the members, `kGroup` and the camera's constants in the unnamed namespace, the
frame, `Shaders/scene.comp` and `Shaders/reproject.comp`.

@details Need a reminder? static_assert
`static_assert(condition, "message");` is checked by the compiler: when the condition is false, the build stops and
prints the message. It costs nothing when the program runs, so it suits facts about sizes, such as `sizeof` of a struct.
@end

@nudge
Set k is for the frames that write pair k. Which pair do its bindings 4 and 5 hold?

@nudge
The ray goes through the pixel's centre. What do you add to the pixel before you divide by the size?

@mine

@seen The top-left panel shows the camera's rays as colours, red growing to the right and green to the top; the other three panels are black. 1 of 9: "And its history is not used" passes by accident, the bottom-left panel being black everywhere.

## Step 10 · The scene {think sim=10}

`Shaders/scene.comp` again: in place of the ray's colour, the [[surface]] the ray meets, lit by the sun, and its depth
along the [[view]] into the depth target. Nothing in the app changes. Pixel (90, 160) of frame 2 again (`Eye(f, step)`
and `Ray(f, step, x, y)` are Step 9's eye and ray of frame f, `HitBall` the README's ball test, in C++, and `kSun` its
direction towards the sun):

```
glm::vec3 eye = Eye(2, 0.3f), d = Ray(2, 0.3f, 90, 160);           // Step 9's eye and ray: pixel (90, 160), frame 2
float toFloor = -eye.y / d.y;                                        // 4.519: the floor, y = 0, is ahead
float toBall = HitBall(eye, d, 0);                                   // 2.790: the red ball, nearer: the surface
glm::vec3 p = eye + toBall * d;                                      // (-0.615, 0.708, 1.654)
glm::vec3 n = glm::normalize(p - glm::vec3{-0.6f, 0.5f, 1.2f});     // (-0.031, 0.415, 0.909): away from its centre
float lit = std::max(glm::dot(n, kSun), 0.f);                        // 0.728: no ball between p and the sun
glm::vec3 colour = glm::vec3{0.85f, 0.2f, 0.15f} * (0.3f + 0.7f * lit);   // (0.688, 0.162, 0.122): bytes 176, 41, 31
float depth = (ViewProjection(2, 0.3f) * glm::vec4(p, 1.f)).w;      // 2.746: into the depth target
```

A ray `o + t d` meets the floor, y = 0, at `t = -o.y / d.y` when it goes down, and the wall, z = -3, at
`t = (-3 - o.z) / d.z` when it goes towards it. A ball of centre c and radius r it meets where
`t^2 + 2 t b + c' = 0`, with `b = (o - c) . d` and `c' = |o - c|^2 - r^2`: no hit when `b^2 - c'` is below 0, else the
nearer root, `-b - sqrt(b^2 - c')`. The nearest positive t of the five is the [[surface]]. Its depth is the w of this
frame's clip position, `ViewProjection x (p, 1)`: its depth along the camera's forward direction
([Lesson 43](lesson:43#step-1), Step 1: the depth that becomes w). Step 13 compares such depths.

**The contract.** `scene.comp` stores in `colour`, at each pixel of the targets, the nearest [[surface]]'s albedo
times `0.3 + 0.7 lit`. `lit` is `max(n . kSun, 0)`, or 0 where a ball stands between the point, lifted 0.001 along its
normal, and the sun. In `depth` it stores the w of its clip position. The floor and the wall are in squares half a unit
wide, coloured by the parity of `floor(2 a) + floor(2 b)`, the README's first colour where it is even.

One more pixel:

| Pixel of frame 2 | What its ray meets | Its colour | Why |
|---|---|---|---|
| (134, 143) | the floor at (0.207, 0, -0.583), an even square | (0.255, 0.255, 0.240): bytes 65, 65, 61 | the green ball stands between it and the sun: `lit` 0, and 0.3 of (0.85, 0.85, 0.8) is left |

@byhand
Q: Pixel (224, 20) meets the wall at (2.957, 2.348, -3). Which colour is its square?
A: floor(5.914) + floor(4.696) = 5 + 4 = 9, odd: the second, (0.3, 0.4, 0.65). The wall's normal is +z, `lit` 0.449, so the pixel is (0.184, 0.246, 0.400).
Q: `% 2` in place of `& 1`?
A: GLSL leaves `%` undefined when an operand is negative, and these sums go negative left of x = 0 and behind z = 0. (In C++, `-3 % 2` is -1 and `-3 & 1` is 1: neither is 0, so both would say odd.) No run here measured `%` in this shader: checked only by reading.
Q: Which of the five distances can be negative, and what must happen to one that is?
A: A ball behind the eye, or one the ray misses (`HitBall` gives -1): only a t above 0 counts, so the test is `0 < t < best`.

**Also required.** The scene and the light as the README gives them: the checks read the picture where these numbers
put things. The shadow ray from the point lifted 0.001 along its normal, as the README gives it; no run here left the
lift out, so it is checked only by reading.

**Write** in `scene.comp`: `kSun`, `kWallZ`, `kBalls` and `kBallColours` as the README gives them; `Even`, `HitBall`,
`Hit` (the distance, with the normal and the albedo as `out` parameters) and `Shade`. In `main`, in place of the ray's
colour, write the [[surface]]'s colour and its depth.

@details Need a reminder? out parameters in GLSL
A GLSL parameter marked `out` is written by the function and copied back into the caller's variable when it returns,
so `float Hit(vec3 o, vec3 d, out vec3 n)` gives back a distance and a normal. One marked `inout` is copied in as well.
@end

@nudge
Five things can meet the ray. Which of their distances is the [[surface]], and which never count?

@nudge
A point in a ball's shadow: which part of `0.3 + 0.7 lit` is left?

@mine

@seen The scene in the top-left panel: the checkered floor and wall, the red ball in front, the gold one behind it, the green one to the right, each with its shadow. Still 1 of 9: the checks read the other three panels.

## Step 11 · Motion vectors {think sim=11}

The motion vector of every pixel, and last frame's camera to work it out with. The app keeps each frame's
[[view]]-projection matrix and gives it to the next frame as `previousViewProjection`; frame 0 has no last frame and
gives its own, so its motion vectors are 0. `scene.comp` stores each pixel's motion vector; `reproject.comp` draws them
in the top-right panel.

**The maths, whole.**

- **Last frame's clip position.** `previous = previousViewProjection x (p, 1)`: where last frame's camera put p,
  before the divide.
- **Lesson 24's two fixed steps.** Divided by its w, it is in normalised device coordinates, -1 to 1 across
  ([Lesson 24](lesson:24#step-1), Step 1). The viewport transform makes pixels, `x_f = (width / 2) x_d + width / 2`,
  and the same for y with the height ([Lesson 24](lesson:24#step-5), Step 5). No flip of y: `Common::Perspective` has
  one, and the framebuffer's y runs down as the image's rows do.
- **Less the pixel's centre.** There pixel (x, y) covers x to x + 1, its centre at x + 0.5. The motion vector is last
  frame's position less `pixel + 0.5`, 0 for a point that did not move on the screen.
- **Its depth there, kept.** `previous.w` is p's depth along last frame's [[view]]: the motion target keeps it as its
  z, for Step 13.
- **Drawn as colours.** Red `0.5 + motion.x / 32`, green `0.5 + motion.y / 32`, blue 0.5: grey where nothing [[moved]],
  and up to 16 pixels either way before a colour stops at 0 or 1.

@figure motion

Pixel (90, 160) of frame 2, the red ball (`Point` is Step 10's [[surface]], in C++; `ViewProjection(f, step)` Step 9's
matrix of frame f):

```
glm::vec3 p = Point(2, 0.3f, 90, 160);                               // Step 10's point on the red ball
glm::vec4 previous = ViewProjection(1, 0.3f) * glm::vec4(p, 1.f);   // (-0.547, 0.639, 2.650, 2.747): frame 1's clip position
glm::vec2 ndc = glm::vec2(previous) / previous.w;                    // (-0.199, 0.233): the divide by w
glm::vec2 at = (ndc * 0.5f + 0.5f) * 256.f;                          // (102.53, 157.77): the viewport transform, in pixels
glm::vec2 motion = at - (glm::vec2{90.f, 160.f} + 0.5f);             // (12.03, -2.73): 12 right, 2.7 up
glm::vec3 shown{0.5f + motion.x / 32.f, 0.5f + motion.y / 32.f, 0.5f};  // bytes 223, 106, 128
```

The spec's pixel (346, 160), in the motion panel, asks for exactly these bytes, within 2.

@question 128 0
**The middle.** A point at x_d = 0, the targets 256 wide: its x in pixels?
@hint
(x_d / 2 + 1/2) x 256.
@worked
0.5 x 256 = 128.
@end

@question 12.68 0.01
**The near floor.** Pixel (194, 240): frame 1 put its point at x 207.18. Its motion across?
@hint
Less the pixel's centre.
@worked
207.18 - 194.5 = 12.68.
@end

@question 229 0
**Its red byte.** 0.5 + 12.68 / 32, as an 8-bit byte?
@hint
Times 255, rounded to the nearest.
@worked
0.896 x 255 = 228.5, which rounds to 229: the spec's pixel (450, 240) asks for 229.
@end

@question 16 0
**The colour's reach.** How many pixels of motion take red to 1?
@hint
0.5 + m / 32 = 1.
@worked
m = 16.
@end

@question -5.45 0.01
**Off the left.** Pixel (4, 4)'s point has x_d -1.0426 in frame 1. Its x in pixels?
@hint
The same viewport transform; nothing stops it going below 0.
@worked
(-1.0426 x 0.5 + 0.5) x 256 = -5.45: left of frame 1's picture, which Step 12 calls off-screen.
@end

**Write** in `Hindsight`: `previousViewProjection_`, a `glm::mat4` starting as the identity, given as the camera's
`previousViewProjection` on every frame but frame 0, which gives its own; it takes this frame's matrix after the frame
is recorded. In `scene.comp`: the motion target's texel, (motion x, motion y, `previous.w`, 0). In `reproject.comp`:
the top-right panel, `(0.5 + m.xy / 32, 0.5)`, `m` the motion target at the pixel. Its edge cases: x and y both divided
by w before the viewport transform; no flip of y of your own; less the pixel's centre, not its corner.

@byhand
Q: Last frame's clip position not divided by its w?
A: Every motion vector wrong, most at a limit of the colour, and the near floor off-screen once Step 12 tests: 3 of 9 (run a07).
Q: y turned over in the viewport transform, `(1 - y_d) / 2 x height`?
A: The motion's green comes out 0 or 255: 3 of 9 (run a08). The projection already turns y over.
Q: This frame's matrix given as last frame's, every frame?
A: Every motion vector 0, grey: 2 of 9 (run a09). Once Steps 12 and 13 test, everything that [[moved]] is disoccluded, nothing is off-screen, and the left edge reads magenta, 0.583.
Q: Less the pixel's corner, `pixel`, not its centre?
A: Half a pixel is 0.5 / 32 of the colour, 4 steps of 255, which the checks' tolerance of 2 catches: each motion colour 4 steps off, the classes 0.273, 4 of 9 (run a10).
Q: The motion target's z this frame's w, not `previous.w`?
A: Once Step 13 tests, the near floor is disoccluded, 0.556, and the classes 0.480: 7 of 9 (run a03).

@nudge
The divide by w and the viewport transform: which comes first?

@nudge
A point that did not move on the screen must give 0. Which point of its pixel do you subtract?

@mine

@seen The motion vectors in the top-right panel: the near floor pink, the wall teal, each ball a disc of its own motion, the red ball pinkest: what is nearer [[moved]] further. 5 of 9: the three motion checks pass, "The targets are half the output's size", which reads the motion panel's corner, and "And its history is not used", the history still black.

## Step 12 · Back into last frame {think sim=12}

`reproject.comp` again, and one line of the app: the camera's `hasHistory`, 0 on frame 0 and 1 after. For each pixel,
the pixel of last frame its motion vector leads to. Off-screen, amber, where there is none; for now every other pixel
is valid, dark green, with last frame's colour there drawn as its history. The bottom-left panel shows the history,
black where there is none; the bottom-right the classes.

**The maths, whole.**

- **Rounded down, not towards 0.** Pixel 7 covers 7.0 to 8.0, so last frame's pixel is `floor(pixel + 0.5 + motion)`.
  A conversion to `int` rounds towards 0: the same at or above 0, and wrong just left of the picture. (Part 1
  numbered pixel centres 0, 1, 2 and added a half before rounding down; here the centres are at x + 0.5, and the
  position rounded down is the same pixel.)
- **Off-screen first.** With no last frame, or a pixel outside 0 to the targets' size either way, last frame never saw
  it. The test comes before any read: a read outside an image is undefined without the robustness features
  ([Lesson 94](lesson:94#step-2), Step 2).
- **A stand-in.** For now every pixel on screen is valid, its history last frame's colour there. Step 13 adds the depth
  test; until then the floor beside each ball shows the ball a second time: Part 1's ghost (Step 4).

@figure tests_a

Pixel (9, 0) of frame 2, at the top of the wall (`Motion(f, x, y)` is the motion target's texel, as Step 11 stores it):

```
glm::vec4 m = Motion(2, 9, 0);                       // (-9.744, 1.985, 6.194, 0): Step 11's, at pixel (9, 0), the wall
glm::vec2 at = glm::vec2{9.f, 0.f} + 0.5f + glm::vec2(m);   // (-0.244, 2.485): just left of frame 1's picture
glm::ivec2 from = glm::ivec2(glm::floor(at));        // (-1, 2): left of pixel 0, off-screen
glm::ivec2 truncated = glm::ivec2(at);               // (0, 2): rounded towards 0, onto the picture
```

@question -1 0
**Rounded down.** floor(-0.244)?
@hint
The whole number at or below it.
@worked
-1: pixel -1, off the picture.
@end

@question 0 0
**Towards 0.** A conversion of -0.244 to `int`?
@hint
The fraction is dropped.
@worked
0: pixel 0, on the picture.
@end

@question -8 0
**Further left.** Pixel (2, 60)'s position is (-7.614, 63.393). Last frame's pixel across?
@hint
Rounded down.
@worked
floor(-7.614) = -8: off-screen. A conversion to `int` would give -7, off-screen too.
@end

@question 255 0
**The right edge.** A position of 255.7 across, the targets 256 wide. Last frame's pixel across?
@hint
Pixel 255 covers 255.0 to 256.0.
@worked
255: the last column, on the picture. 256.0 would be pixel 256, off it.
@end

**Write** in `reproject.comp`: `kValid` and `kOffScreen` as the README gives them; `from`; the class, off-screen to
start with, and the history, black; for now valid with last frame's colour where `from` is on screen. The history goes
at `pixel + (0, height)` and the class at `pixel + size`. In `Hindsight`: `hasHistory`. Its edge cases:

- off-screen when `hasHistory` is 0;
- `from` rounded down;
- on screen means at least 0 and below the size, both ways;
- nothing read before that test;
- the history black unless the pixel is valid.

@byhand
Q: A conversion to `int` in place of `floor`?
A: All nine pass (run a04). It differs from `floor` only for positions between -1 and 0: 172 pixels of frame 2, at the left edge, which it brings onto the picture as valid. The classes move from 0.269 to 0.268, inside their range (`renders/counts.out`: 62,362 valid where the app has 62,190). Checked only by reading; fixit 147a is about this very mistake.
Q: Last frame's position from the pixel's corner, `pixel + motion`?
A: Half a pixel off: a neighbour is fetched for many pixels, and 917 more of them come out disoccluded once Step 13 tests, 2,339 where the app has 1,422 (`renders/counts.out`). Only "The classes in proportion" catches it, 0.274: 8 of 9 (run a06).
Q: No off-screen test?
A: The left edge is read outside the targets, and what this GPU returned there matched no depth: magenta where it should be amber, 0.583, 8 of 9 (run a05). Vulkan does not define what such a read returns without the robustness features.

@nudge
Where is pixel -1? Which rounding puts a position of -0.244 there?

@nudge
What must be true of `from`, both ways, before you read last frame's targets there?

@mine

@seen The bottom-left panel shows last frame's colour brought back: the same picture, black down the left edge, where last frame's picture did not reach, and the red ball doubled at its right edge. The classes are dark green, with amber down the left edge and at the bottom right. 6 of 9: "The floor finds its history" and "What last frame never saw is off-screen" pass, and "And its history is not used" fails now, the history showing the red ball a second time beside itself.

## Step 13 · The depth test {think sim=13}

`reproject.comp` again: the stand-in that called every pixel on screen valid becomes the depth test. A pixel whose last
frame's depth at `from` is not p's depth in last frame's [[view]], to within 1% of it, is disoccluded: magenta, and no
history, since last frame saw something else there.

**The maths, whole.**

- **Two depths along one [[view]].** Last frame stored, at each pixel, the depth of what it saw along its own [[view]].
  The motion target's z holds p's depth along that same [[view]]. If last frame saw p there, the two are one depth,
  give or take; if something stood in front, the stored one is smaller.
- **Within 1% of it.** Last frame stored the depth at its pixel's centre, and p lands anywhere in that pixel: equal
  means within a tolerance that grows with the depth (Part 1, Step 2). `|seen - m.z| > 0.01 m.z` is disoccluded.
- **No history then.** Last frame's colour there is another [[surface]]'s.

Pixel (134, 143) of frame 2, the floor right of the red ball, where the spec's first check reads (`Depth(f, at)` is
frame f's depth target at `at`):

```
glm::vec4 m = Motion(2, 134, 143);                   // (-2.261, 0.555, 5.211, 0): pixel (134, 143), the floor
glm::ivec2 from = glm::ivec2(glm::floor(glm::vec2{134.f, 143.f} + 0.5f + glm::vec2(m)));   // (132, 144)
float seen = Depth(1, from);                         // 2.978: frame 1 saw the red ball there
bool disoccluded = std::abs(seen - m.z) > 0.01f * m.z;   // yes: 2.233 apart, more than 0.052
```

Worked so for every pixel of frame 2 on the CPU, the classes come out 62,190 valid, 1,422 disoccluded and 1,924
off-screen: the GPU's own counts (`renders/counts.out`).

@question 0.052 0.001
**The tolerance.** 1% of m.z, 5.211?
@hint
A hundredth.
@worked
0.052.
@end

@question 2.233 0.001
**How far apart.** |2.978 - 5.211|?
@hint
The ball is nearer than the floor.
@worked
2.233: far more than 0.052, so disoccluded.
@end

@question 0.0045 0.0002
**The valid floor.** Pixel (54, 224): m.z 2.8601, and frame 1's depth at `from` 2.8556. How far apart?
@hint
Subtract.
@worked
0.0045, under 1% of 2.8601, 0.0286: valid.
@end

**Write** in `reproject.comp`: `kDisoccluded` as the README gives it, and the test in place of the stand-in. Its edge
cases: `seen` is last frame's depth at `from`; the tolerance is 1% of `m.z`, not a fixed amount; the history is taken
only in the valid branch.

@byhand
Q: No depth test: every pixel on screen valid?
A: The floor the red ball hid in frame 1 comes out valid, 0.250. Its history pastes the ball a second time beside itself, 0.377 where it should be black: 6 of 9 (run a01, pictured in Step 6).
Q: The depths compared to an absolute 0.000001?
A: The near floor disoccluded, 0.583: 7 of 9 (run a02). Pixel (54, 224)'s two depths are 0.0045 apart.

@nudge
Which depth is p's depth in last frame's [[view]]: this frame's, or the motion target's z?

@nudge
1% of which of the two depths?

@mine

@seen Magenta crescents beside each ball, where the floor or the wall came into [[view]], and the history black in them. App A passes all five stages, 9 of 9.

## Step 14 · App B: the app, its options, and a device {quick sim=14}

App B's first form: Step 8's three files again, the class renamed `Ghosts`, a second option, and Step 8's grey until
Step 15 draws. Its camera is App A's, a sixth of the step:

```
float step = 0.05f;                                  // --step's default: a sixth of App A's 0.3
glm::vec3 eye = kStart + 23.f * step * kSlide;       // (-0.05, 1.9875, 4.2): frame 23, the last, which the checks read
```

**The contract.** The constructor declares `step` (0.05) and `seed` (mixed into every pixel's random numbers, 147).
`Setup` runs Step 8's `"device"`. Each frame clears the whole target to Step 8's grey, leaves it in `FinalLayout()`,
and submits once.

App B's picture is made of random samples: the seed decides which, so a run can be repeated exactly, or with other
numbers.

**Also required.** The class `Apps::Ghosts`, final, in `Source/Ghosts.hpp` and `Source/Ghosts.cpp`, `main.cpp` only
running it. The checks run with the defaults: the ghosts they read are this step's.

**Write** `main.cpp`, `Ghosts.hpp` and `Ghosts.cpp`.

@mine

@seen Every stage runs, and the grey frame is checked: 3 of 7. An even grey has no spread at all, and three checks ask for little spread.

## Step 15 · The images, the camera, and one sample {think sim=15}

`Setup` gains `"images"`, `"camera"` and `"pipeline"`. Each frame dispatches `Shaders/accumulate.comp`, new: App A's
scene on a plain floor and wall, one random sample of each pixel's light, shown for now in all three panels. It keeps
this frame's depth for the next. Pixel (25, 230) of frame 23, the floor (`Hash`, `RandomUnit` and
`Blocked` are the README's functions, in C++, and `kFloor` its floor's colour):

```
glm::vec3 p = Point(23, 0.05f, 25, 230);                         // (-1.104, 0, 1.817): pixel (25, 230) of frame 23, the floor
glm::vec3 n{0.f, 1.f, 0.f}, o = p + 0.001f * n;                  // its normal, and the point lifted off it
uint32_t state = Hash((230u * 256u + 25u) ^ Hash(23u * 0x9e3779b9u + 147u));   // 363152517
glm::vec3 sun = glm::normalize(kSun + 0.12f * RandomUnit(state)); // (0.305, 0.825, 0.475): inside the sun's disc
glm::vec3 sky = glm::normalize(n + RandomUnit(state));            // (-0.038, 0.937, -0.347): back, towards the wall
bool sunBlocked = Blocked(o, sun), skyBlocked = Blocked(o, sky);  // false and true: the wall rises for ever
glm::vec3 s = kFloor * (0.7f * std::max(glm::dot(n, sun), 0.f));  // (0.462, 0.445, 0.404): the sun's light alone
glm::vec4 clip = ViewProjection(23, 0.05f) * glm::vec4(p, 1.f);   // w 2.898: p's depth along the view
float stored = clip.z / clip.w;                                   // 0.966: what the depth image keeps
```

- **One invocation, three panels.** Each invocation is one pixel of one panel and writes that pixel in all three: the
  same sample `s` in each, so the panels differ only in what they do with last frame.
- **Averages that last, with their count.** Each panel's average so far and its frames live in one `rgba32f` texel:
  rgb the average, a the frames. 32-bit floats, since an average of many frames in 8 bits stops getting better
  ([Lesson 138](lesson:138#step-5), Step 5). Two pairs, as App A's targets: frame f writes pair f % 2.
- **One sample of the light.** A direction to the sun's disc and one to the sky, the normal plus a random unit vector,
  which is cosine-weighted about the normal. Each brings its light, `0.7 max(n . sun, 0)` and `0.45`, unless a ball or
  the wall is in the way: 0 or all of it, so a pixel is light one frame and dark the next. That is the noise the
  averages take away.
- **Random numbers of every pixel and frame.** The state is `Hash` of the pixel's index, y times the panel's width plus
  x, exclusive-or'd with a hash of the frame and the seed. Each number is the state hashed again, its top 24 bits over
  2^24.
- **This frame's depth, kept.** Step 18 asks what last frame saw at a pixel: it needs last frame's depth. App B stores
  it as a depth [[buffer]] would, z / w of the clip position, from 0 at the near plane to 1 at the far one
  ([Lesson 43](lesson:43#step-1), Step 1).

**The contract.** `"images"` returns `InvalidArgument` unless the target's width is three times its height. Then it
makes two pairs of a depth image (one panel, `R32_SFLOAT`) and an average image (three panels, `R32G32B32A32_SFLOAT`),
both storage only, and the picture (three panels, `R8G8B8A8_UNORM`, storage and transfer source). `"camera"` is App
A's. `"pipeline"` makes a set layout of six bindings (0 the camera; 1 and 2 this frame's and last frame's depth; 3 and
4 their averages; 5 the picture). It makes two sets, groups of 8 by 8 over one panel checked by
`ValidateDispatch`, a log line `32 x 32 groups of 8 x 8, 0.05 a frame`, and the pipeline. Each frame: the camera, with
the frame's index and the seed; on frame 0 the four images to `GENERAL`; App A's barrier; the picture to `GENERAL`.
Then one dispatch with set `frame % 2`; the blit as App A's. `accumulate.comp` stores `stored` in `depth` and,
for now, `(s, 1)` in each panel.

@byhand
Q: The four numbers this pixel draws?
A: 0.469 and 0.542, for the sun's unit vector; then 0.175 and 0.265, for the sky's. The README's order: the sun's first.
Q: The depth store left until Step 18, where the right panel first reads it?
A: {os|Steps 15 to 17 then stop at stage 4: the layer, 1.4.357, reports a `WRITE_AFTER_WRITE` hazard: the compute shader writes an image view that a layout transition wrote before (`renders/no-store.out`). The message names the view by its handle only, so which image it is was not measured.|Here nothing shows it: Steps 15 to 17 reach stage 5 with 3, 3 and 6 of 7, the counts they have with the store (`renders/no-store.out`). In the Windows recording they stop at stage 4: the layer there, 1.4.357, reports a `WRITE_AFTER_WRITE` hazard, the compute shader writing an image view that a layout transition wrote before.} In the same run Step 18, where the store comes back, passes all five stages.
Q: Why do the depth images hold one panel and the averages three?
A: Every panel sees the same scene through the same camera, so one depth serves all three; each panel's average is its own.

**Also required.** The width three times the height: three square panels, which the checks read at 768 by 256. The
`Camera` block as the README gives it, 224 bytes, held by a `static_assert`. The sample, the random numbers and their
order as the README gives them: the checks' ranges were measured with these samples.

**Write** the steps, `MakeImages()`, `MakeCamera()` and `MakePipeline()`, `Camera`, the members and constants, and
the frame. Write `Shaders/accumulate.comp` too: the README's constants, `Hash`, `Random` and `RandomUnit`, App A's
`HitBall` and `Hit` with the plain colours, `Blocked` and `Sample`. Its `Show` of a panel stores into the averages and
into the picture, each channel at most 1.

@details Need a reminder? inout in GLSL
A parameter marked `inout` is copied in when the function is called and copied back when it returns:
`float Random(inout uint state)` hashes the caller's own state, so each call gives the next number.
@end

@nudge
The averages and the depth: which is one panel wide, and which three?

@nudge
Which depth does App B keep: App A's w, or z over w?

@mine

@seen The scene three times, each panel one sample a pixel: grainy floor and wall, darker grain near the balls. 3 of 7: "The averages follow the motion vectors" and "The depth test throws the ghost away" pass by accident, one sample's means landing in their ranges, and "Lesson 138's average starts over when the camera [[moves]]" passes, every panel being one sample. The three spreads that passed on grey fail: one sample spreads by 0.169 to 0.171.

## Step 16 · The left panel: Lesson 138's accumulation {quick sim=16}

The left panel averages its samples the way Lesson 138's accumulation does. The app keeps an `AccumulationState`, asks
`NextAccumulationFrame` each frame with a key that holds this frame's matrix, and gives the shader the weight:

```
PathTracing::AccumulationState still{};
PathTracing::AccumulationKey key{.extent = {256u, 256u}, .maxBounces = 1u};   // one panel, 1 bounce: Ghosts' key, but for the matrix
std::memcpy(key.viewProjection.data(), glm::value_ptr(ViewProjection(0, 0.05f)), sizeof(key.viewProjection));
float first = PathTracing::NextAccumulationFrame(still, key, 1u).weight;   // 1: nothing averaged yet
float again = PathTracing::NextAccumulationFrame(still, key, 1u).weight;   // 0.5: the same key, the second frame
std::memcpy(key.viewProjection.data(), glm::value_ptr(ViewProjection(1, 0.05f)), sizeof(key.viewProjection));
float moved = PathTracing::NextAccumulationFrame(still, key, 1u).weight;   // 1: the camera slid 0.05, start over
```

**The contract.** Each frame the app makes the key (this frame's matrix, one panel's extent, 1 bounce), asks
`NextAccumulationFrame` of it with 1 sample, and gives the weight to the shader as `stillWeight`. The left panel is
`s` when `stillWeight` is 1 or more, else `kept + (s - kept) x stillWeight`, `kept` last frame's left average at the
same pixel; its frames 0.

`NextAccumulationFrame` ([Lesson 138](lesson:138#step-8), Step 8) compares this frame's key with the one the average was
made under. If any field differs, the average is of another picture: start over, weight 1. Otherwise the weight is
this frame's samples over all so far. The update is [Lesson 138](lesson:138#step-9), Step 9's `Accumulate`. The camera
[[moves]] every frame here, so the left panel starts over every frame and keeps one sample's noise. With `--step 0` the
key stays the same, and the finished app's three panels come out the same, pixel for pixel (`renders/counts.out`).

@byhand
Q: The matrix left out of the key?
A: The left panel never starts over: smooth, 0.035, each pixel an average of what 24 different cameras saw there. "Lesson 138's average starts over when the camera moves" fails: 6 of 7 (run b08).
Q: `--step 0`: the weight of frame 23, the 24th?
A: 1/24, 0.042: the key never changes, and every frame counts alike.

**Also required.** A weight of 1 takes the sample as it is, without reading last frame's average, which on the first
frame is nothing.

**Write** the key and `stillWeight` in `Ghosts`, and the left panel in `accumulate.comp`.

@details Need a reminder? glm::value_ptr and std::memcpy
`glm::value_ptr(m)` is a pointer to a matrix's 16 floats, column by column, as the key's array holds them.
`std::memcpy(to, from, bytes)` copies that many bytes from one place to another.
@end

@mine

@seen The same three grainy panels. 3 of 7: the camera moved every frame, so Lesson 138's accumulation started over every frame, and the left panel is still one sample.

## Step 17 · The middle panel: reprojected, with no test {think sim=17}

The middle and right panels follow each pixel back into last frame's averages, App A's way, and add this frame's sample
to what they find there. The app gives the shader `previousViewProjection` and `hasHistory`, as App A's does. For now
both panels do the same; Step 18 gives the right one the depth test.

**The maths, whole.**

- **Last frame's pixel, in one line.** `floor((previous.xy / previous.w x 0.5 + 0.5) x size)`: App A's motion vector
  and pixel together, since nothing else needs the vector here. On screen: a last frame, and that pixel inside one
  panel.
- **The running average, with its count.** With history h, rgb the average and a its frames:
  `(h.rgb + (s - h.rgb) / (h.a + 1), h.a + 1)`. Each new sample gets 1 / (frames so far + 1), so after n frames every
  sample counts 1 / n. It is [Lesson 138](lesson:138#step-1), Step 1's running average, its count kept per pixel
  because each pixel's history is its own. Off screen, or no last frame: `(s, 1)`.
- **Each panel reads its own.** The middle panel's last average is at `from + (size.x, 0)` in last frame's averages,
  the right panel's at `from + (2 size.x, 0)`.
- **A ghost, by design.** Where the camera now sees floor a ball hid, last frame's pixel held the ball's average and
  its many frames; the floor's samples go in one share at a time. The middle panel keeps that on purpose.

Pixel (25, 230) of frame 23 again, with its sample from Step 15 (`Accumulate` is the README's running average, in
C++):

```
glm::vec3 p = Point(23, 0.05f, 25, 230), s{0.462f, 0.445f, 0.404f};    // Step 15's point and sample
glm::vec4 previous = ViewProjection(22, 0.05f) * glm::vec4(p, 1.f);   // w 2.880: frame 22's clip position of p
glm::ivec2 from = glm::ivec2(glm::floor((glm::vec2(previous) / previous.w * 0.5f + 0.5f) * 256.f));   // (26, 231)
glm::vec4 h{0.50f, 0.48f, 0.44f, 22.f};                               // say frame 22's middle average there: 22 frames
glm::vec4 next = Accumulate(h, s);                                    // (0.498, 0.478, 0.438, 23): the sample's share 1/23
```

@question 23 0
**The count.** h holds 22 frames. How many does `next` hold?
@hint
One more.
@worked
23.
@end

@question 0.0435 0.0001
**The share.** The new sample's share of `next`?
@hint
1 / (frames so far + 1).
@worked
1 / 23 = 0.0435.
@end

@question 0.667 0.001
**A ghost.** A pixel held 20 frames of the ball, then gets 10 frames of floor. What share of the ball is left?
@hint
After the 10 floor frames the average is of 30 frames.
@worked
20 / 30 = 0.667: two thirds of it still the ball.
@end

@question 0.125 0.001
**A fixed half.** With each frame's share a fixed 1/2 instead, the share of the ball left after 3 frames of floor?
@hint
Each frame keeps half of what was there.
@worked
1/2 x 1/2 x 1/2 = 0.125.
@end

**Write** in `Ghosts`: `previousViewProjection_` and `hasHistory`, as App A's. In `accumulate.comp`: `Accumulate`, and
the middle and right panels. Its edge cases: `from` rounded down; on screen only with a last frame and `from` inside
one panel, both ways; each panel reads its own last average; off screen the sample with frames 1.

@byhand
Q: Last frame's average read at the same pixel, not at `from`?
A: The average is then of whatever stood at that pixel in earlier frames, and the red ball smears into the floor beside it: 0.391, 6 of 7 (run b03).
Q: No on-screen test?
A: 7 of 7, every value the same (run b04): no check reads the edges, where it goes wrong. From the code, not measured: a position just left of the middle panel reads the left panel's last column, whose frames the shader stores as 0. So the sample comes out alone, as it should, by luck. One just right of the middle panel reads the right panel's first column, a real average of another place. A row above or below the images, the right panel's read past its right edge, and the depth read off any edge fall outside an image, which Vulkan does not define. Checked only by reading.
Q: Each frame's share a fixed 1/2?
A: The noise stops at Lesson 138's `MovingAverageNoiseFloor`, 0.171 x sqrt(1/2 / 3/2) = 0.099 ([Lesson 138](lesson:138#step-10), Step 10): 0.104 measured. It forgets the ghost within a few frames too, so the middle panel's ghost check fails: 3 of 7 (run b06).
Q: Each frame's share 1 / frames so far?
A: The second frame's share is 1 / 1: each new sample replaces the average, and the panel keeps one sample's noise, 0.171: 3 of 7 (run b07).

@nudge
Where in last frame's averages does each panel's own history sit?

@nudge
The history's frames ride in its fourth channel. What goes there after this frame?

@mine

@seen The middle and right panels smooth, a red ghost trailing right of the red ball in both, and a green one right of the green ball. 6 of 7: "With no test, the red ball leaves a ghost" and the three spreads pass; "The depth test throws the ghost away" fails now, the right panel having the ghost too.

## Step 18 · The right panel: the depth test, on a depth buffer's depth {think sim=18}

The right panel throws history away where last frame saw something else. Last frame's depth, stored since Step 15 as
z / w, is read at `from`, turned back into a depth along the [[view]] and compared, within 1%, with `previous.w`, p's
depth in last frame's [[view]]. The same [[surface]]: the running average; otherwise the average starts again from the
sample.

**The maths, whole.**

- **What a depth [[buffer]] holds.** z / w, `f / (f - n) - f n / ((f - n) d)` for a depth d
  ([Lesson 43](lesson:43#step-1),
  Step 1): from 0 at the near plane to 1 at the far one. It is no distance: everything from about 10 units on shares
  its last hundredth.
- **Back to a depth first.** Solved for d, `d = n f / (f - z (f - n))`, with the near and far planes of the app's
  projection, n 0.1 and f 100. Then App A's test.
- **Compared as stored, the ghost gets through.** Round numbers: a ball 4 away and the floor behind it 5.5 away are 27%
  apart as depths, and their z's 0.0068 apart, under 1% of 0.98.
- **Thrown away means one frame.** Where the test fails the right panel's average is the sample alone, frames 1: the
  pixel starts again, noisier for a few frames, and the ghost is gone.

@figure zdepth

Pixel (120, 150) of frame 23, floor that the red ball hid in frame 22 (`StoredDepth(f, at)` is frame f's depth image
at `at`):

```
glm::vec3 p = Point(23, 0.05f, 120, 150);                            // frame 23's pixel (120, 150): the floor, right of the red ball
glm::vec4 previous = ViewProjection(22, 0.05f) * glm::vec4(p, 1.f);  // w 4.829: p's depth in frame 22's view
glm::ivec2 from = glm::ivec2(glm::floor((glm::vec2(previous) / previous.w * 0.5f + 0.5f) * 256.f));   // (120, 150)
float z = StoredDepth(22, from);                                     // 0.97053: frame 22 saw the red ball there
float seen = 0.1f * 100.f / (100.f - z * (100.f - 0.1f));            // 3.285: the ball's depth, turned back
bool same = std::abs(seen - previous.w) <= 0.01f * previous.w;       // no: 1.544 apart, more than 0.048
float pz = previous.z / previous.w;                                  // 0.98027: p's own z / w in frame 22
bool sameAsStored = std::abs(z - pz) <= 0.01f * pz;                  // yes: 0.00974 apart, under 0.00980
```

@question 4 0.001
**Turned back.** The depth whose z is 0.97598?
@hint
0.1 x 100 / (100 - z x 99.9).
@worked
10 / (100 - 97.50) = 10 / 2.50 = 4.0.
@end

@question 0.0068 0.0001
**Two z's.** The floor's z at 5.5 is 0.98280, the ball's at 4 is 0.97598. How far apart?
@hint
Subtract.
@worked
0.0068.
@end

@question 0.0098 0.0001
**1% of z.** 1% of 0.98280?
@hint
A hundredth.
@worked
0.0098: the two z's are closer than that, so compared as stored they pass.
@end

@question 27 0.5
**As depths.** 4 and 5.5: how far apart, as a percentage of 5.5?
@hint
(5.5 - 4) / 5.5.
@worked
27%: far more than 1%.
@end

**Write** in `accumulate.comp`: `kNear` and `kFar`, `ViewDepth` of a stored z, `sameSurface`, and the right panel. Its
edge cases: nothing read off screen; the stored z turned back before the comparison; compared with `previous.w`, not
`previous.z / previous.w`; thrown away means the sample with frames 1.

@byhand
Q: The z's compared as stored, 1% apart?
A: At pixel (120, 150) they pass, 0.00974 apart: the ghost stays. Of the 235 pixels of frame 23 whose history the test throws away (worked on the CPU), 176 pass as stored. The right panel keeps the ghost, 0.475: 6 of 7 (run b09).
Q: The stored z turned back as if it ran evenly from near to far, `n + z (f - n)`?
A: The ball's 0.97053 becomes 97.0, nothing like any depth here: no depth matches, every frame starts over, and the right panel keeps one sample's noise, 0.171: 5 of 7 (run b10).
Q: As if it were reversed depth, `n f / (n + z (f - n))`?
A: 0.103: the same, 5 of 7 (run b11).
Q: The right panel not tested?
A: The ghost there too, 0.444: 6 of 7 (run b02, pictured in Step 6).
Q: The middle panel tested too?
A: No ghost anywhere, 0.574: 6 of 7 (run b01).
Q: History thrown away, but its frames still counted?
A: Every later sample gets a small share, and the first sample's noise stays where the floor came into [[view]]: 0.102, 6 of 7 (run b05).

@nudge
The turned-back depth is a distance along the [[view]]. Which of `previous`'s parts is the same kind of number?

@nudge
Thrown away: what goes into the average's fourth channel?

@mine

@seen The right panel's ghosts are gone: the floor beside each ball a little grainier, where it started again. App B passes all five stages, 7 of 7.

# Run it

## Step 19 · Run it {quick}

```
RunApps.bat 147
```

**Done when** all five stages pass for both apps: App A 9 of 9, App B 7 of 7. Each step's What you see now comes from
`RunApps` run here with the course's [[reference]] framework in place of yours, on the course's GPU, lavapipe
(`sim/final_a.txt` and `sim/final_b.txt`). No run here used a hardware GPU.

@box At work
A renderer that reuses last frame's work reprojects the same way, with a motion vector a pixel from the rasteriser
in place of a second ray. It can reject history by depth, as here, by normal, and by colour: a history far outside the
colours around the pixel this frame is clamped or dropped. Objects that move bring their own motion vectors, last
frame's transform beside this frame's, which App A's camera-only vectors leave out. A disoccluded pixel has no history:
it starts again from one frame's samples, and there the denoiser of Lesson 151 has the least to work with.
@end

# Where this shows up next

- [Lesson 148](lesson:148) is temporal and spatial reuse.
