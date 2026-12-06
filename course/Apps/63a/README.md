# App 63a: a ballot mosaic

Lesson 63, ballot, shuffle, clustered. Three circles, red, green and blue, laid as a mosaic of tiles. Each tile is one
workgroup of 64 invocations, each invocation a point of the tile; a ballot in each subgroup counts the points inside
each circle, shared memory adds up the tile's subgroups, and the tile takes the counts as its colour. Where the circles
overlap the colours add: yellow, cyan, magenta, and white where all three meet. It also uses two older lessons:
[57](../../lessons/57-workgroups-and-shared-memory.html) (shared memory and a barrier: what a subgroup cannot reach, its
group can) and [32](../../lessons/32-push-descriptors-dynamic-offsets-and-descriptor-copies.html) (a push descriptor for
the image, and the circles pushed into each frame's command buffer as push constants, with no buffer and no set).

## Your files

In `Apps/63a/Source/`: `main.cpp`, which only runs the class (`return FRG::Framework::Run<Apps::Mosaic>(argc, argv);`);
`Mosaic.hpp` and `Mosaic.cpp`, the class `Apps::Mosaic`, derived from `FRG::Framework::App`; and
`Shaders/mosaic.comp`, the compute shader. RunApps builds every `.cpp` in `Source/`, so other names would build too;
these are the lesson's, and stage 3 looks for the shader by this path.

## What it draws

- The **mosaic**: an image of the app's own, the target's size (512 x 512 by default), `R8G8B8A8_UNORM`, usage storage
  and transfer source. It is written by the compute shader and blitted over the whole target with `VK_FILTER_NEAREST`.
  Why not write the target directly: with `--window` the target is a swapchain image, `B8G8R8A8_UNORM`, made without
  storage usage, so no shader may store to it; the blit converts the format.
- The **tiles**: 16 x 16 pixels, 32 x 32 of them. A tile is one workgroup of 8 x 8 invocations; invocation (x, y) of
  the whole dispatch owns the block of 2 x 2 pixels whose top-left pixel is (2x, 2y), and its **point** is the middle of
  that block, (2x + 1, 2y + 1) in pixels.
- The **circles**: three, each of radius `--radius` (150), their centres `--spread` (80) pixels from the middle of the
  target, 120 degrees apart, turned `--spin` (20) degrees a frame: circle k of frame f is at the angle
  `spin x f + 120 x k` degrees, clockwise from straight up, so its centre is
  `(width / 2 + spread x sin(angle), height / 2 - spread x cos(angle))`, each rounded to a whole pixel. A point hits a
  circle when its squared distance from the centre is at most the radius squared.
- A tile's **colour**: red, green and blue are the numbers of its 64 points inside circle 0, 1 and 2, each over 64.
  Every pixel of the tile whose x or y is a multiple of 16 (its first column and row) is the **grout** instead,
  (0.16, 0.16, 0.19).

## The shader and the app

- `Source/Shaders/mosaic.comp`: local size 8 x 8. Set 0, binding 0: the mosaic, `rgba8`, `writeonly image2D`. A push
  block of three `Circle { vec2 centre; float radius; }`. Each invocation tests its point against the three circles;
  three ballots (`subgroupBallot`), each counted with `subgroupBallotBitCount`, give its subgroup's three counts; one
  invocation of each subgroup (`subgroupElect`) writes them into a shared array at its `gl_SubgroupID`; after one
  `barrier()`, every invocation adds up the entries of all `gl_NumSubgroups` subgroups and stores its block. An
  invocation whose block is outside the image still takes the ballots and the barrier, and returns only after them.
- The push constants: the C++ struct of the same layout, `glm::vec2 centre; float radius; float padding;` for each
  circle, 48 bytes for the three (the shader's array steps 16 bytes a circle). Worked out for each frame from
  `frame.Index()` and pushed with `vkCmdPushConstants` into that frame's command buffer.
- The image reaches the shader by a **push descriptor**: a set layout made with
  `VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR`, and `Descriptors::PushDescriptors` in each frame; the device
  is made with `VK_KHR_push_descriptor`. No pool, no set.
- Setup refuses a GPU whose subgroups cannot take a ballot (`NotSupported`), and logs the subgroup size.
- The groups: `Pipelines::DispatchFor` of the target's size for 16 x 16 pixels a group: 32 x 32.
- One frame: the mosaic from `UNDEFINED` to `GENERAL`; the pipeline bound; the push descriptor and the push constants;
  the dispatch; the mosaic to `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the blit;
  the target to its final layout; one `Submit`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--radius R` | each circle's radius, in pixels | 150 |
| `--spread S` | how far each circle's centre is from the middle, in pixels | 80 |
| `--spin D` | degrees the three circles turn each frame | 20 |

Try `--frames 18` (the last frame turned 340 degrees), or `--radius 100 --spread 110` for circles that barely meet. The
checks run with the defaults and `--frames 4` (the spec's `args` line): the captured frame is frame 3, turned 60
degrees.

## The checks (`expected.spec`)

Stage 3, the shader:

- The hits are counted with a ballot
- The ballot's bits are counted
- The subgroups' counts are shared with a barrier

Stage 5, the picture of frame 3:

- A tile inside all three circles is white
- Each frame pushes its own circles: the red one has turned
- The second circle reaches the shader whole
- The third circle reaches the shader whole
- Two circles counted in one tile
- One hit in a tile is counted

Stage 4 is where a push done wrong, or an image in the wrong layout, shows: RunApps runs the app with validation and
synchronization validation on, and stops on any validation error or hazard.
Measured on the course's GPU, and seen by no check: the barrier inside the `if (subgroupElect())`, where only one
invocation of each subgroup reaches it (undefined behaviour, which this GPU happens to run right), and all 64 entries of
the shared array added up (the entries never written added nothing here; shared memory promises nothing about them),
and the groups counted for 8 x 8 pixels, 64 x 64 of them (the groups past the image store nothing: the same picture at
four times the groups). And an invocation that returns before the barrier: none is outside the image at the default
size, so nothing can see it. Write all four as above, and check them by reading.

## Running it

```
RunApps.bat 63a
```
