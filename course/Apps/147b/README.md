# App 147b: ghosts, and the depth test

Lesson 147, reprojection. The balls of App A on a plain floor before a plain wall, lit by a soft sun and by the sky,
with one random sample a pixel each frame: noisy, as one sample of [Lesson 136](../../lessons/136-monte-carlo-estimation.html)'s
estimates is. Averaging the frames, as [Lesson 138](../../lessons/138-accumulation-buffers.html)'s accumulation does,
takes the noise away; but the camera slides, and the average is of last frame's pixels. Three panels average the same
samples three ways:

- **Left: Lesson 138's accumulation.** Its key holds the camera's matrix: the camera moved, so every frame starts over,
  and the picture keeps one sample's noise.
- **Middle: reprojected, with no test.** Each pixel follows its motion vector back into last frame's averages and adds
  this frame's sample to what it finds there. Smooth; but where the camera now sees floor that a ball hid last frame,
  the average found there is the ball's, and the floor's samples go into it a frame at a time: a **ghost** of each ball
  trails beside it.
- **Right: reprojected, with the depth test.** Last frame's depth at that pixel, a depth buffer's z / w turned back
  into a depth along the view as [Lesson 43](../../lessons/43-depth-precision.html) gives it, must be the point's depth
  in last frame's view to within 1%; where it is not, the history is thrown away and the average starts again from this
  frame's sample. No ghost; a little noise where the floor came into view, which falls frame by frame.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Ghosts>(argc, argv)`.
- `Source/Ghosts.hpp` and `Source/Ghosts.cpp`: the class `Apps::Ghosts`, derived from `FRG::Framework::App`: its
  options, its Setup (the device, the images, the camera's buffer, the pipeline) and its frame.
- `Source/Shaders/accumulate.comp`: the scene, one sample, and the three averages.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's.

## The scene and the camera

- App A's three balls, at the same places and of the same colours; a floor, y = 0, of (0.8, 0.77, 0.7); a wall,
  z = -3, facing +z, of (0.55, 0.65, 0.85), rising for ever. Every camera ray meets the floor or the wall (or a ball
  first).
- One sample of a point p with normal n and albedo a, from the point moved 0.001 along n: a direction to the sun,
  `normalize(normalize(0.4, 0.8, 0.45) + 0.12 u1)`, and a direction to the sky, `normalize(n + u2)` (cosine-weighted
  about n), u1 and u2 random unit vectors. The sample is `a x (0.7 max(n . sun, 0) + 0.45)`, each term 0 when that
  direction is blocked: by a ball, or by the wall (a direction with z below 0 from a point in front of it).
- **Random numbers**: the pixel's state is `Hash((y x w + x) ^ Hash(frame x 0x9e3779b9 + seed))`, w the panel's width, `Hash` the
  "lowbias32" mix (`x ^= x >> 16; x *= 0x7feb352d; x ^= x >> 15; x *= 0x846ca68b; x ^= x >> 16`); each number is the
  state hashed again (passed `inout`), its top 24 bits over 2^24. A random unit vector: z = 2 r1 - 1, phi = 2 pi r2,
  `(sqrt(1 - z^2) cos(phi), sqrt(1 - z^2) sin(phi), z)`; the sun's vector first, then the sky's.
- The camera: App A's, with a step of 0.05 and the aspect 1: frame f's eye is (-1.2, 1.7, 4.2) + f x step x (1, 0.25,
  0), looking at (0, 0.5, 0), `Common::Perspective` of 50 degrees, near 0.1, far 100.

## The images, the camera's buffer, and the frame

- The width must be three times the height (three square panels), else Setup ends with `InvalidArgument`.
- Two **pairs** of a depth image and an average image: a frame writes pair `frame % 2` and reads the other. Depth: one
  panel's size, `R32_SFLOAT`, the z / w a depth buffer would hold. Averages: the three panels side by side,
  `R32G32B32A32_SFLOAT`: rgb the average so far, a the frames in it. Both storage usage only. The **picture**:
  `R8G8B8A8_UNORM`, the output's size, storage and transfer source, blitted onto the target.
- **The camera's buffer**: `Resources::HostBuffer` of one `Ghosts::Camera`, uniform-buffer usage, written and flushed
  at the start of every frame.
- **Lesson 138's accumulation**, for the left panel: an `AccumulationState`, and each frame an `AccumulationKey` with
  this frame's view-projection matrix (its 16 floats, column by column), the extent of one panel and 1 bounce;
  `NextAccumulationFrame` of it with 1 sample a frame gives the left panel's weight, `stillWeight`.
- One set layout, compute stage: 0 the camera (uniform buffer); 1 depth (this frame), 2 depth (last frame), 3 averages
  (this frame), 4 averages (last frame), 5 the picture (storage images, `GENERAL`). Two sets, one for each pair. One
  compute pipeline, `Shaders/accumulate.comp`; one invocation a pixel of one panel, `Pipelines::DispatchFor` of the
  height by the height in groups of 8 x 8, checked by `ValidateDispatch` (`NotSupported`). Logged: `32 x 32 groups of
  8 x 8, 0.05 a frame`.
- **The frame**: on the first frame only, the depth and average images from `UNDEFINED` to `GENERAL`; a memory barrier
  from the compute shader's storage writes to its storage reads and writes; the picture from `UNDEFINED` to `GENERAL`;
  the dispatch with this frame's set; the picture to `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to
  `TRANSFER_DST_OPTIMAL`; the blit; the target to its final layout; one `Submit`. This frame's matrix is kept as next
  frame's "last frame".

## The shader

`#version 450`, groups of 8 x 8, and the uniform block, std140, matching `Ghosts::Camera` (224 bytes):

```glsl
layout(set = 0, binding = 0, std140) uniform Camera
{
    mat4  viewProjection;           // this frame's camera: world to clip
    mat4  inverseViewProjection;    // clip to world
    mat4  previousViewProjection;   // last frame's camera: world to clip
    vec4  eye;                      // this frame's eye; w unused
    uint  frame;                    // mixed into every pixel's random numbers
    uint  seed;                     // likewise
    uint  hasHistory;               // 0 on the first frame
    float stillWeight;              // the left panel's weight; 1 starts it over
} camera;
```

The images: `r32f` depth (1 and 2), `rgba32f` averages (3 and 4), `rgba8` picture (5). For each pixel of one panel:

- App A's ray through the pixel's centre, the surface p it meets, and this frame's sample s.
- **Depth**: `viewProjection x (p, 1)`, its z over its w, into this frame's depth.
- **Last frame's pixel**: `previousViewProjection x (p, 1)`, divided by its w, the viewport transform, rounded down.
  **On screen** when there is a last frame and that pixel is inside one panel.
- **The same surface**: on screen, and last frame's depth there, turned into a depth along the view,
  `n f / (f - z (f - n))` with n = 0.1 and f = 100 (Lesson 43, Step 1, solved for d), within 1% of the w of last
  frame's clip position.
- **The running average**: with history h (rgb, frames), `(h.rgb + (s - h.rgb) / (h.a + 1), h.a + 1)`
  (Lesson 138, Step 1).
- **Left**: `s` when `stillWeight` is 1 or more; else last frame's left average at the same pixel, `kept + (s - kept)
  x stillWeight`. **Middle**: on screen, the running average of last frame's middle panel at last frame's pixel; else
  (s, 1). **Right**: the same with the right panel, only when also the same surface; else (s, 1).
- Each panel's result into this frame's averages at the pixel plus the panel times the panel's width, and into the
  picture, each channel at most 1.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--step D` | how far the camera slides each frame | 0.05 |
| `--seed N` | mixed into every pixel's random numbers | 147 |

The checks run at 768 x 256 for 24 frames (`--width 768 --height 256 --frames 24`, the spec's `args` line) and read
the last. Try `--step 0`: the camera stands still, Lesson 138's key stays the same, and the three panels come out alike.

## The checks (`expected.spec`)

No stage 3 checks: the spec names no shader. Stage 5, the picture:

- With no test, the red ball leaves a ghost
- The averages follow the motion vectors
- The depth test throws the ghost away
- History thrown away starts again at one frame
- The right panel keeps the floor's history
- Each frame's share is 1 / (frames + 1)
- Lesson 138's average starts over when the camera moves

Some mistakes pass every check, and are wrong all the same: Lesson 147, Step 6 has the runs.

## Running it

```
RunApps.bat 147b
```
