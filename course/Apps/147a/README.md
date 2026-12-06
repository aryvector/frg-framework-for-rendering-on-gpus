# App 147a: where was it last frame?

Lesson 147, reprojection. A camera slides past three balls on a checkered floor, in front of a checkered wall. For
every pixel the app asks one question: where was this surface last frame, and did last frame see it? Pass 1 draws the
frame into **render targets** half the output's size, as [Lesson 94](../../lessons/94-render-target-management.html)
sizes and makes them: the colour, the depth, and the **motion vector**, where last frame's camera put the same point,
worked out with [Lesson 24](../../lessons/24-clipping-depth-clamp-and-the-viewport.html)'s divide by w and viewport
transform. Pass 2 follows each motion vector back into last frame's targets and puts the pixel in one of three
**classes**: **valid** (last frame saw this point there), **disoccluded** (last frame saw something nearer there: the
point was hidden) or **off-screen** (last frame's picture did not reach there). The output is a poster of four panels:

| Top left: the frame | Top right: its motion vectors |
|---|---|
| **Bottom left: last frame's colour, reprojected** (black where there is none) | **Bottom right: the classes**: valid dark green, disoccluded magenta, off-screen amber |

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Hindsight>(argc, argv)`.
- `Source/Hindsight.hpp` and `Source/Hindsight.cpp`: the class `Apps::Hindsight`, derived from `FRG::Framework::App`:
  its option, its Setup (the device, the targets, the camera's buffer, the pipelines) and its frame.
- `Source/Shaders/scene.comp`: pass 1, the scene: colour, depth and motion vector of each pixel.
- `Source/Shaders/reproject.comp`: pass 2, the classes, and the poster.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's.

## The scene and the camera

- A floor, the plane y = 0, in squares half a unit wide, (0.85, 0.85, 0.8) and (0.4, 0.4, 0.45); a wall, the plane
  z = -3, facing +z, in squares half a unit wide in x and y, (0.55, 0.65, 0.85) and (0.3, 0.4, 0.65). A square is
  the first colour where floor(2 a) + floor(2 b) is even, with `& 1` (GLSL leaves `%` undefined for negative numbers).
- Three balls, centre and radius: red (0.85, 0.2, 0.15) at (-0.6, 0.5, 1.2), 0.5; green (0.25, 0.75, 0.3) at
  (0.8, 0.6, -0.4), 0.6; gold (0.9, 0.7, 0.2) at (-0.9, 0.45, -1.8), 0.45.
- Every camera ray meets the floor or the wall (or a ball first): no ray leaves the scene.
- Light: a sun towards `normalize(0.4, 0.8, 0.45)`; a point's colour is its albedo times 0.3 + 0.7 max(n . sun, 0),
  the second term 0 where a ball stands between the point (moved 0.001 along its normal) and the sun.
- The camera: frame f's eye is (-1.2, 1.7, 4.2) + f x step x (1, 0.25, 0), looking at (0, 0.5, 0) with up (0, 1, 0);
  `Common::Perspective` with a vertical field of view of 50 degrees, the targets' aspect, near 0.1 and far 100, times
  `Common::LookAt`. The view-projection matrix, its inverse, last frame's view-projection matrix and the eye go to the
  shaders in a uniform buffer (below); on the first frame there is no last frame, and last frame's matrix is this
  frame's.

## The targets, the camera's buffer, and the frame

- **The targets' size**: `FrameGraph::ResolveExtent` of a `TargetSize` relative to the output, scale 0.5: 256 x 256
  for the default 512 x 512.
- **The targets' usage**: `FrameGraph::RequiredUsage` of each image's uses, after `ValidateUses` (a problem ends Setup
  with `InvalidArgument`): the colour, depth and motion targets are only `Storage`; the poster is `Storage` and
  `CopySource`.
- Two **pairs** of colour and depth targets, pair 0 and pair 1: a frame writes pair `frame % 2` and reads the other,
  which last frame wrote. Colour `R8G8B8A8_UNORM`, depth `R32_SFLOAT` (the depth along the view, the w of the clip
  position). One motion target, `R32G32B32A32_SFLOAT`: x and y the motion vector in pixels, z the point's depth in last
  frame's view. The **poster**, `R8G8B8A8_UNORM`, the output's size.
- Logged: `targets 256 x 256, the output 512 x 512`.
- **The camera's buffer**: `Resources::HostBuffer` of one `Hindsight::Camera`, uniform-buffer usage, written and
  flushed at the start of every frame (one frame in flight: the last frame's work is done by then).
- One set layout for both passes, compute stage: 0 the camera (uniform buffer); 1 colour, 2 depth (this frame's pair);
  3 motion; 4 colour, 5 depth (last frame's pair); 6 the poster (storage images, `GENERAL`). Two sets, one for each
  pair. Two compute pipelines with that layout, `Shaders/scene.comp` and `Shaders/reproject.comp`; their groups,
  `Pipelines::DispatchFor` of the targets' size in groups of 8 x 8, checked by `ValidateDispatch` (a problem ends Setup
  with `NotSupported`). Logged: `32 x 32 groups of 8 x 8, 0.3 a frame`.
- **The frame**: on the first frame only, the colour, depth and motion targets from `UNDEFINED` to `GENERAL` (they keep
  what they hold from then on); a memory barrier from the compute shader's storage writes to its storage reads and
  writes (last frame's work before this frame's); the poster from `UNDEFINED` to `GENERAL`; pass 1 (`scene.comp`) with
  the set of this frame's pair; a memory barrier from the compute shader's storage writes to its storage reads (the
  hand-over); pass 2 (`reproject.comp`) with the same set; the poster to `TRANSFER_SRC_OPTIMAL`; the target from
  `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the poster blitted onto it pixel for pixel; the target to its final layout; one
  `Submit`. Then this frame's view-projection matrix is kept as next frame's "last frame".

## The shaders

Both start with `#version 450`, groups of 8 x 8, and the uniform block, std140, matching `Hindsight::Camera`
(224 bytes):

```glsl
layout(set = 0, binding = 0, std140) uniform Camera
{
    mat4 viewProjection;           // this frame's camera: world to clip
    mat4 inverseViewProjection;    // clip to world
    mat4 previousViewProjection;   // last frame's camera: world to clip
    vec4 eye;                      // this frame's eye; w unused
    uint hasHistory;               // 0 on the first frame
} camera;
```

The images: `rgba8` colour (1 and 4), `r32f` depth (2 and 5), `rgba32f` motion (3), `rgba8` poster (6).

**`scene.comp`**, one invocation a pixel of the targets (an invocation outside them returns):

- The ray through the pixel's centre: `ndc = (pixel + 0.5) / size x 2 - 1`; the point `inverseViewProjection x
  (ndc, 1, 1)`, divided by its w; the direction from the eye to it, normalised.
- The nearest surface along it, its colour (above) into `colour`, and its depth along the view, the w of
  `viewProjection x (p, 1)`, into `depth`.
- The **motion vector**: last frame's clip position `previousViewProjection x (p, 1)`; divided by its w; the viewport
  transform, `(x_d x 0.5 + 0.5) x width` and the same for y with the height (Lesson 24, Step 5: a viewport at (0, 0),
  y running down); less the pixel's centre, `pixel + 0.5`. Into `motion`: (motion x, motion y, the w of last frame's
  clip position, 0).

**`reproject.comp`**, one invocation a pixel of the targets:

- Last frame's pixel: `floor(pixel + 0.5 + motion)`, rounded **down** (pixel 7 covers 7.0 to 8.0).
- **Off-screen** when there is no last frame (`hasHistory` 0) or that pixel is outside the targets; else
  **disoccluded** when last frame's depth there differs from the motion target's z by more than 1% of the z; else
  **valid**, and last frame's colour there is the history.
- The poster, each colour clamped to 0 to 1, a write only where it is inside the poster: the frame at `pixel`; the
  motion vector as `(0.5 + motion / 32, 0.5)` at `pixel + (width, 0)`; the history (black unless valid) at
  `pixel + (0, height)`; the class at `pixel + (width, height)`: valid (0.15, 0.4, 0.2), disoccluded (0.95, 0.15, 0.65),
  off-screen (1.0, 0.8, 0.2).

## Options

| Option | Meaning | Default |
|---|---|---|
| `--step D` | how far the camera slides each frame | 0.3 |

The checks run 3 frames (`--frames 3`, the spec's `args` line) and read the third. Try `--step 0`: the camera stands
still, every pixel of the third frame is valid, and the motion vectors' panel is grey. Try `--step 0.6`: the magenta
crescents widen, 2,588 disoccluded pixels where 0.3 gives 1,422.

## The checks (`expected.spec`)

No stage 3 checks: the spec names no shader. Stage 5, the picture:

- The floor the red ball hid last frame is disoccluded
- And its history is not used
- The floor finds its history
- What last frame never saw is off-screen
- The classes in proportion
- The red ball's motion vector
- The near floor's motion: across and up
- The wall's motion: the other way
- The targets are half the output's size

Some mistakes pass every check, and are wrong all the same: Lesson 147, Step 6 has the runs.

## Running it

```
RunApps.bat 147a
```
