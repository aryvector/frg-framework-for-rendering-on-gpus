# App 64a: falling sparks

Lesson 64, wave-level algorithms. A fountain throws sparks that rise, slow, fall and burn out. Every frame a compute
shader moves each spark of the live list, decides whether it lives on, and packs the survivors and the frame's new
sparks into a second list with no gaps: a stream compaction, done a subgroup at a time, with one ballot and one atomic
add in each subgroup. The sparks are then drawn as points from the list the frame wrote, and the list's slots as a strip
of pixels along the bottom. It also uses two older lessons: [23](../../lessons/23-lines-points-and-polygon-mode.html)
(points: a point list, `gl_PointSize`, the `largePoints` feature, and `gl_PointCoord` to make each point a disc) and
[37](../../lessons/37-frame-pacing.html) (a ring: `FrameRing` picks which of two lists a frame reads and which it
writes).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Sparks>(argc, argv)`.
- `Source/Sparks.hpp` and `Source/Sparks.cpp`: the class `Apps::Sparks`, derived from `FRG::Framework::App`: its
  option, its Setup and its frames.
- `Source/Shaders/sparks.comp`, `Source/Shaders/sparks.vert` and `Source/Shaders/sparks.frag`: the compaction, and the
  points' two shaders. Stage 3 looks for `sparks.comp` by this path.

## What it draws

- The **sky**: the target (512 x 512 by default) cleared to `0B0E1A` by the rendering that draws the points.
- The **sparks**: each a point 5 pixels across at the middle of its pixel, round (the four corners of its 5 x 5 square
  left out: a fragment whose `gl_PointCoord` is more than 0.5 from (0.5, 0.5) is discarded), its colour by its age:
  entry `min(age x 8 / life, 7)` of eight colours, as 8-bit values, from hot to cold:
  `(255, 236, 190)`, `(255, 200, 110)`, `(250, 160, 60)`, `(230, 116, 32)`, `(190, 76, 20)`, `(140, 46, 14)`,
  `(96, 26, 10)`, `(60, 14, 8)`. The points are **added** onto the target (blend mode `Additive`, saturating at 255),
  so where sparks overlap they glow, and the order they are drawn in does not change the picture.
- The **strip**: the bottom rows of the target, `width` pixels a row, as many rows as 4096 slots need (8 at 512): slot t
  of the written list is the pixel `(t % width, height - rows + t / width)`, drawn white when a spark is there and t is
  below the list's count, red when a spark is there at or past the count, and not drawn when no spark was written there.

## The sparks

All in whole numbers, so that every GPU moves them the same way: positions in sixteenths of a pixel, velocities in
sixteenths of a pixel a frame.

- Each frame, frame f, makes **32 new sparks**, numbered `32 f + k` for k from 0 to 31. Spark n's hash is
  `h = lowbias32(n ^ (seed x 0x9e3779b9))` (lowbias32: `x ^= x >> 16; x *= 0x7feb352d; x ^= x >> 15; x *= 0x846ca68b;
  x ^= x >> 16`). It starts at the fountain, pixel (256, 448), that is (4096, 7168), with velocity
  `(h % 81 - 40, -144 - (h >> 8) % 56)`, age 0, and life `64 + (h >> 16) % 48` frames.
- An **old spark**, each frame: age + 1; velocity's y + 4 (gravity); position + velocity. It lives on while its age is
  below its life and its y is below 480 x 16 (the floor). Its pixel is its position shifted right by 4 (rounding down).
- A **list** is a storage buffer: the count (a `uint`), three unused `uint`s, then 4096 sparks of 32 bytes each:
  `ivec2 position; ivec2 velocity; uint age; uint life;` and two unused `uint`s. A slot nothing wrote has life 0.

## The shaders and the app

- `Source/Shaders/sparks.comp`: local size 64. Set 0: binding 0 the list the frame reads (`readonly`), binding 1 the
  list it writes. Pushed: the frame's index and the seed. One invocation for each of the 4096 slots of the list read,
  then one for each of the 32 new sparks: 4128, in 65 groups (`Pipelines::DispatchFor`). Invocation i below the count
  read moves spark i; invocation 4096 + k makes new spark k; every other invocation keeps nothing. Then the
  **compaction**: `subgroupBallot` of "kept", taken by every invocation; a kept spark's place in its subgroup is
  `subgroupBallotExclusiveBitCount`; the subgroup's total `subgroupBallotBitCount`; the elected invocation
  (`subgroupElect`) does one `atomicAdd` of the total on the written list's count, which returns where the subgroup's
  run starts; `subgroupBroadcastFirst` gives it to every invocation of the subgroup; a kept spark is written at that
  base plus its place, if that is below 4096.
- `Source/Shaders/sparks.vert` and `Source/Shaders/sparks.frag`: a point list, no vertex input, 8192 vertices, the
  written list at set 0, binding 1, the target's size pushed as a `vec2`. Vertex i below 4096 is spark i, drawn when i
  is below the count, size 5; vertex 4096 + t is slot t of the strip, size 1. A vertex that draws nothing is put outside
  the clip volume.
- The **ring**: a `Presentation::FrameRing` of 2. Frame f reads list `SlotFor(f)` and writes list `SlotFor(f + 1)`.
  Two sets, one for each list read: set s has list s at binding 0 and the other list at binding 1. The draw binds the
  frame's set too, and reads binding 1.
- Setup refuses a GPU whose subgroups cannot take a ballot (`NotSupported`); the device is made with
  `ComputeOperations()` and the `largePoints` feature, required. Both lists are emptied (`vkCmdFillBuffer` with 0) in
  Setup.
- One frame: a barrier from the frame before's compute writes to this frame's fill and compute reads; the written list
  emptied (`vkCmdFillBuffer`, 0); a barrier from the fill to the compute shader; the compaction (pipeline, set, push,
  dispatch); a barrier from the compute shader's writes to the vertex shader's reads; the target from `UNDEFINED` to
  `COLOR_ATTACHMENT_OPTIMAL`; one rendering, cleared to the sky, drawing the 8192 points; the target to its final
  layout; one `Submit`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--seed N` | which sparks the fountain throws | 64 |

The checks run with the defaults and `--frames 120` (the spec's `args` line): the captured frame is frame 119, when the
list holds 2577 sparks. Try `--frames 300`, or another `--seed`.

## The checks (`expected.spec`)

Stage 3, the compute shader:

- The survivors are counted with a ballot
- Each survivor's place in its subgroup is a count of the ballot's bits
- Each subgroup takes its places with one atomic add

Stage 5, the picture of frame 119:

- The list starts at slot 0
- No gaps: the last slot below the count holds a spark
- Nothing past the count: 2577 sparks live
- The sparks drawn are the ones this frame wrote
- A spark is a disc 5 pixels across
- A spark is round: the corners of its square are left out

Stage 4 is where a barrier inside the frame, or a point list without `gl_PointSize`, shows: RunApps runs the app with
validation on, and stops on any validation error. Seen by no check on the course's GPU, and to be checked by reading:
the barrier from the frame before (the framework waits for each frame's fence first), and the `largePoints` feature
(this GPU draws points of size 5 without it).

## Running it

```
RunApps.bat 64a
```
