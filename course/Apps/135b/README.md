# App 135b: a Cornell box, term by term

Lesson 135, the rendering equation. A Cornell box, a white room with a red wall on the left and a green wall on the
right, two balls on its floor and a square lamp in its ceiling, drawn six times side by side. Each view shows one term
of the rendering equation, worked out at every pixel: what the surface gives off, L_e; its BRDF, f; the light that
arrives from the lamp, L_i; Lambert's cosine, cos(theta), as [Lesson 09](../../lessons/09-lighting-from-scratch.html)
taught it; the solid angle the lamp covers; and, last, what leaves the surface, L_o, the sum of all of them. The
integral over the hemisphere is taken over the lamp instead: the only light here is the lamp's, so a direction that
counts is a direction towards a point of the lamp, and 16 points of it stand for the whole. All six views are drawn at
four samples a pixel and resolved into the target in one pass, as
[Lesson 45](../../lessons/45-multisampling-and-resolve.html) taught. The views show only the light that comes straight
from the lamp: no light that bounced off a wall first, which a path tracer such as App A's would add.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Cornell>(argc, argv)`.
- `Source/Cornell.hpp` and `Source/Cornell.cpp`: the class `Apps::Cornell`, derived from `FRG::Framework::App`: its
  Setup (the device, the box, the four-sample images, the pipeline) and its frame.
- `Source/Shaders/box.vert`: each corner, from the world to the screen.
- `Source/Shaders/terms.frag`: the six terms.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's.

## The box

One vertex buffer and one index buffer (`Resources::HostBuffer`, usages vertex buffer and index buffer), of the
vertex `Cornell::Vertex`, 40 bytes: `glm::vec3 position`, `glm::vec3 normal`, `glm::vec3 albedo`, `float emission`
(attributes 0 to 3, in that order, at their offsets). Everything is built in the world: no model matrix.

- Five walls, each one rectangle of two triangles (corners c, c + u, c + u + v, c + v; indices 0, 1, 2, 0, 2, 3),
  with x and z from -1 to 1 and y from 0 to 2, open at z = 1, every normal pointing into the box:

| Wall | Corner | u | v | Normal | Albedo |
|---|---|---|---|---|---|
| floor | (-1, 0, -1) | (2, 0, 0) | (0, 0, 2) | (0, 1, 0) | white |
| ceiling | (-1, 2, -1) | (2, 0, 0) | (0, 0, 2) | (0, -1, 0) | white |
| back | (-1, 0, -1) | (2, 0, 0) | (0, 2, 0) | (0, 0, 1) | white |
| left | (-1, 0, -1) | (0, 0, 2) | (0, 2, 0) | (1, 0, 0) | red |
| right | (1, 0, -1) | (0, 0, 2) | (0, 2, 0) | (-1, 0, 0) | green |

  White (0.725, 0.71, 0.68), red (0.63, 0.065, 0.05), green (0.14, 0.45, 0.091); emission 0.
- The lamp, after the walls: corner (-0.25, 1.99, -0.25), u (0.5, 0, 0), v (0, 0, 0.5), normal (0, -1, 0), albedo 0,
  emission 1.
- Two balls, after the lamp: each `Common::MakeSphere(1, 12, 6)`, every vertex at centre + radius x its position, its
  normal as it is, emission 0. A coarse sphere on purpose, Lesson 09's: a triangle's corners have normals 15 to 41
  degrees apart, so the blended normal between them is visibly shorter than 1.

| Ball | Centre | Radius | Albedo |
|---|---|---|---|
| big | (-0.40, 0.50, -0.30) | 0.50 | (0.75, 0.75, 0.75) |
| small | (0.45, 0.33, 0.35) | 0.33 | (0.35, 0.55, 0.85) |

Logged: `the box: N vertices, M triangles`.

## The images, the pipeline, the frame

- The sample count: `Rasterizer::ChooseSampleCount` of the GPU, the target's format and `VK_FORMAT_D32_SFLOAT`, 4
  wanted (Lesson 45). Any other count fails `Setup` with `NotSupported`. Logged:
  `4 samples a pixel, resolved into the target`.
- A colour image of the target's size and format, 4 samples, colour-attachment usage; a depth image of the target's
  size, `D32_SFLOAT`, 4 samples, depth-attachment usage.
- One graphics pipeline, `box.vert` and `terms.frag`: the vertex binding 0 of 40 bytes and its four attributes; no
  culling; one colour attachment in the target's format; the depth test `LESS` with depth writes; the depth format
  `D32_SFLOAT`; 4 samples; 80 bytes of push constants for the vertex and fragment stages (`Cornell::Push`:
  `glm::mat4 viewProjection`, `uint32_t term`, three `uint32_t` of padding).
- The views: six, each a third of the target's width and half its height, 256 x 256 at the checks' size. View k is
  at column k mod 3 and row k / 3: L_e, f, L_i along the top; cos(theta), the solid angle, L_o along the bottom. Each
  has its own viewport and scissor.
- The camera, the same in every view: `Common::Perspective` of 40 degrees in radians (`glm::radians(40.f)`),
  the view's width over its height, 0.1 and 10, times `Common::LookAt` from (0, 1, 3.6) towards (0, 1, 0).
- The frame: the colour image and the target from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL`, the depth image to
  `DEPTH_ATTACHMENT_OPTIMAL`; one rendering over the whole target whose colour attachment is
  `Rasterizer::MakeResolvingColorAttachment` of the colour image into the target, cleared to (0, 0, 0, 0), and whose
  depth attachment is the depth image, cleared to 1.0, not stored; the pipeline and both buffers bound; for each view,
  its viewport, scissor and push constants (the camera, and `term` = k), and `vkCmdDrawIndexed` of every index; then
  the target to its `FinalLayout()`.
- The device: `GraphicsOperations`, nothing more.

## The shaders

`box.vert` (GLSL 450): the four attributes in; out at locations 0 to 3 the world position, the normal, the albedo and,
`flat`, the emission, each as it came in; `gl_Position` the camera's matrix times the position.

`terms.frag` (GLSL 450) has the same push block and these constants, which the checks depend on:

```glsl
const float kPi = 3.14159265358979;

// The lamp: a square 0.5 across at y = 1.99, facing down, of radiance kLamp.
const vec3  kLampCentre = vec3(0.0, 1.99, 0.0);
const float kLampHalf   = 0.25;
const vec3  kLampNormal = vec3(0.0, -1.0, 0.0);
const vec3  kLamp       = vec3(40.0, 36.0, 28.0);   // the lamp's radiance
const int   kSide       = 4;             // 4 x 4 points of the lamp, one in the middle of each cell
const float kShow       = 1.0 / 40.0;    // radiance to the screen in the views of L_e and L_i
const float kShowAngle  = 4.0;           // steradians to the screen in the view of the solid angle

// The two balls, for the shadows: centre and radius, as the app builds them.
const vec4 kBalls[2] = vec4[2](vec4(-0.40, 0.50, -0.30, 0.50), vec4(0.45, 0.33, 0.35, 0.33));
```

For each fragment, with `emitted` = the emission times `kLamp` and `f` = the albedo over pi:

- **On the lamp** (emission above 0) the views show `emitted x kShow`, then black four times, then `emitted`.
- **Elsewhere**: the normal n, made unit length again; A, the lamp's area, 0.25; then for each of the 4 x 4 points q of
  the lamp, the middle of cell (i, j), `kLampCentre + kLampHalf ((i + 0.5) / 2 - 1, 0, (j + 0.5) / 2 - 1)`:
  - the direction l from the fragment to q, made unit length, and r², the squared distance;
  - `cosTheta = max(dot(n, l), 0)`, Lambert's cosine;
  - `cosLamp = max(dot(kLampNormal, -l), 0)`, the lamp's own cosine: a lamp seen at a slant covers less;
  - `dw = cosLamp (A / 16) / r²`, the solid angle this point stands for;
  - `visible`: 1 if `dot(n, l)` is above 0 and the segment from the fragment to q enters no ball on the way (the
    entry point of the segment into a ball, at a fraction t of its length, with 0.0001 < t < 1); else 0.
  - Added up: `visible`, `cosTheta`, `dw`, and `f x kLamp x visible x cosTheta x dw`.
- The views show, in order: `emitted x kShow`; the albedo (f times pi); `kLamp x kShow x` the share of points visible;
  the mean of `cosTheta`; the sum of `dw` times `kShowAngle`; `emitted` plus the sum of `f x kLamp x visible x
  cosTheta x dw`. Alpha 1. Each is clamped to 0 to 1 when it is written: a colour attachment of 8 bits holds no more.

## Options

None of its own. The checks run at 768 x 512 (`--width 768 --height 512`, the spec's `args` line): six views of
256 x 256.

## The checks (`expected.spec`)

Stage 3 has no shader method checks here: every check of App B reads its picture.

Stage 5, the picture:

- L_e: nothing but the lamp gives off light
- L_e: the lamp gives off its radiance
- f: the red wall's BRDF, shown times pi
- Four samples a pixel, averaged: the edge is half and half
- L_i: the small ball hides the lamp
- cos(theta): the floor faces the lamp
- cos(theta): the ball's blended normal is unit length
- cos(theta): a point of the lamp below the horizon adds nothing
- The lamp's solid angle: cos(theta') A / r^2, added up
- L_o: f x L_i x cos(theta) x dw, added up over the lamp
- L_o: the lamp sends what it gives off

Stage 4 is a check too: the run must end with code 0 and the validation layer must report nothing. A pipeline drawn at
one sample a pixel into images of four, and a resolve of a colour format in any mode but the average or none, stop
there.

## Running it

```
RunApps.bat 135b
```
