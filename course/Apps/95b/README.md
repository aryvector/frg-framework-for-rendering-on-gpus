# App 95b: a wall of toys, and one picked

Lesson 95, the visibility buffer. Twelve toys hang on a wall, dice and mirror balls in turn. The first pass writes
one number a pixel: which triangle of which toy covers it. The second pass colours every pixel from that number
alone. Then the app does what such a buffer makes cheap: it reads the numbers back, looks up the one under a picked
pixel, and the next frame shows what was picked: the triangle in white, its toy tinted and rimmed with gold, and the
number itself in a row of tiles. It also uses two older lessons:
[26](../../lessons/26-images-and-layouts.html) (`ReadBack`: an image's texels copied to where the CPU can read them,
from the layout the image is in, row after row from the top) and
[83](../../lessons/83-draw-indirect-and-multi-draw.html) (every toy drawn by one call from a buffer of commands, each
command naming its mesh in a shared pool and, in `firstInstance`, its toy).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Picker>(argc, argv)`.
- `Source/Picker.hpp` and `Source/Picker.cpp`: the class `Apps::Picker`, derived from `FRG::Framework::App`: its two
  options, its Setup (the ids and their set, the toys, the pool and the commands, the two pipelines), its frame, and
  the read-back after it.
- `Source/Shaders/toy.vert` and `Source/Shaders/ids.frag`: the first pass.
- `Source/Shaders/fullscreen.vert` and `Source/Shaders/show.frag`: the second pass. Stage 3 checks `show.frag`, by
  this path.

## What it draws

The framework's target, 512 x 512 by default. Where no toy is, the wall: (0.075, 0.085, 0.130). `RunApps` runs the
app for two frames (`--frames 2`) and checks the second: the first frame's ids are read back after it, and the second
frame shows what they said.

## The toys

Twelve, numbered 0 to 11. The code below is given: copy it into `Picker.cpp` (it needs `Common/Maths.hpp` and
`<glm/gtc/matrix_transform.hpp>`). `IsDie` says which mesh a toy is, `ToyModel` where it hangs and how it is turned.

```cpp
/// Whether toy @p toy is a die (a cube) or a mirror ball (a sphere): they alternate, like a chessboard's squares.
constexpr bool IsDie(uint32_t toy) { return (toy % 4u + toy / 4u) % 2u == 0u; }

/// Where toy @p toy stands: four in a row, three rows, the first at the top left; each turned its own way.
glm::mat4 ToyModel(uint32_t toy)
{
    const glm::vec3 place{-3.3f + 2.2f * static_cast<float>(toy % 4u), 2.3f - 2.1f * static_cast<float>(toy / 4u), 0.f};
    const glm::mat4 model = glm::translate(glm::mat4{1.f}, place);
    return glm::rotate(model, glm::radians(20.f + 27.f * static_cast<float>(toy)), glm::normalize(glm::vec3{1.f, 0.6f, 0.3f}));
}
```

- The **pool**: one vertex buffer and one index buffer for both meshes. The die, `Common::MakeCube(1.3f)`, 24
  vertices and 36 indices, then the ball, `Common::MakeSphere(0.85f, 16u, 8u)`, 153 vertices and 672 indices, each
  mesh's indices as the mesh has them (`Resources::HostBuffer`; vertices as `Common::Vertex3D`, 32 bytes; indices
  `uint32_t`).
- The **matrices**: `ToyModel` of each toy, twelve `glm::mat4` in a storage buffer.
- The camera: `Common::Perspective` of 40 degrees, the target's aspect, near 0.5, far 40, times `Common::LookAt` from
  (1.6, 0.9, 12.6) to (0, -0.25, 0). `Common::Perspective` takes its angle in radians: `glm::radians` turns degrees into them.

## The first pass

Into the **ids**: one target of the target's size, `R32_UINT`, cleared to 0 and stored. No depth target: no toy hides
another and each is convex, so with back faces culled (front faces counter-clockwise) a pixel is covered once at most.

- The **commands**: twelve `VkDrawIndexedIndirectCommand`, one a toy, in toy order, in a buffer with
  `VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT`. A die: 36 indices from index 0, `vertexOffset` 0. A ball: 672 indices from
  index 36, `vertexOffset` 24. Each: 1 instance, and `firstInstance` the toy's number.
- The call: one `vkCmdDrawIndexedIndirect` of the twelve commands, from offset 0, 20 bytes apart; the index buffer
  bound as `VK_INDEX_TYPE_UINT32`.
- Before the buffer is made, the call is checked as it will be recorded: `Commands::ValidateIndirectDraw` with the
  buffer's size and usage, offset 0, 12 draws, the stride and the command's size, and the GPU's limits
  (`Commands::QueryIndirectLimits`), each of its two features kept only if this device was made with it
  (`Features().IsEnabled`). A problem fails `Setup` with `NotSupported`, and so does a device made without
  `drawIndirectFirstInstance`: the commands' `firstInstance` is not 0. Log, at Info:
  `12 draws in one call, 240 bytes of commands` (counted, not written).
- `toy.vert`: in, a `vec3` at location 0, the vertex's position (the binding is 32 bytes a vertex; the normal and the
  texture coordinate are not read). Set 0, binding 0: the matrices, a `readonly` std430 storage buffer of `mat4`. A
  push block of one `mat4`, the camera's view and projection. The toy is `gl_InstanceIndex`; `gl_Position` is the
  camera's matrix times the toy's matrix times the position; out, at location 0, `flat`, a `uint`: the toy.
- `ids.frag`: in, the toy; out, a `uint` at location 0: the toy in the upper 16 bits, `gl_PrimitiveID` in the lower
  16, plus 1. 0 stays "nothing here".
- The device: `GraphicsOperations`, and the features `multiDrawIndirect`, `drawIndirectFirstInstance` and
  `geometryShader`, which `gl_PrimitiveID` in a fragment shader needs.
- After the pass, the hand-over: the ids from `COLOR_ATTACHMENT_OPTIMAL` to `SHADER_READ_ONLY_OPTIMAL`.

## The second pass

One rendering into the frame's target (nothing loaded, stored), one draw of 3 vertices with `fullscreen.vert`
(vertex k at clip position (-1, -1), (3, -1), (-1, 3): one triangle over the screen), no culling. `show.frag` reads:

```glsl
layout(set = 0, binding = 0) uniform usampler2D ids;
layout(push_constant) uniform Pick { uint picked; } pick;   // the id read back at the picked pixel; 0: nothing
```

For each pixel, with `id` the ids' texel at the pixel (`texelFetch`, a nearest sampler):

1. An id of 0 is the wall. Otherwise the id less 1 is the toy, in its upper 16 bits, and the triangle, in its lower
   16, and the colour is `ToyColour(toy) * Tone(triangle)`.
2. If the pixel's toy is the picked id's toy, the colour is mixed towards white, (1, 1, 1), by 0.45.
3. If the pixel's id is the picked id, the colour is white.
4. The **rim**, only when something was picked: the texels 3 to the right, 3 to the left, 3 below and 3 above, each
   of those places clamped into the target. If one of them belongs to the picked toy and the pixel does not, or the
   other way round, the colour is gold, (1.000, 0.820, 0.200).
5. The **tiles**, over everything: 15 places, 18 pixels apart, each a tile 14 x 14, the first with its top left
   corner at (16, 484). Place 0 says whether something was picked; places 2 to 5 are the picked toy's number, 4 bits,
   the highest first; places 7 to 14 the picked triangle's, 8 bits, the highest first; places 1 and 6 are gaps and
   draw nothing. A tile is gold when its bit is 1 (place 0: when the picked id is not 0), and (0.160, 0.170, 0.220)
   when not. With nothing picked, all thirteen tiles are dark.

```glsl
// A colour for each toy.
vec3 ToyColour(uint toy)
{
    return 0.55 + 0.45 * cos(6.2831853 * (float(toy) / 12.0 + vec3(0.0, 0.33, 0.67)));
}

// A tone for each triangle, from 0.55 to 1, so that the triangles can be told apart.
float Tone(uint triangle)
{
    const uint h = (triangle + 1u) * 2654435761u;
    return 0.55 + 0.45 * float((h >> 16) & 255u) / 255.0;
}
```

## The pick

- After each frame's `Submit`, the ids are read back with `Resources::ReadBack` (the framework's `SetupPool()`; the
  ids are in `SHADER_READ_ONLY_OPTIMAL`; the target's extent; 4 bytes a texel), and the four bytes of the texel at
  (`--pick_x`, `--pick_y`) become the picked id, which the next frame's second pass is pushed. Before the first
  frame it is 0. So the ids need one more usage: transfer source.
- The texels come back row after row from the top, each row the target's width.
- Log, at Info, each frame: `frame F: pixel (X, Y) holds I: toy T, triangle N`, or `frame F: pixel (X, Y) holds 0:
  nothing`.
- A picked pixel outside the target fails `Setup` with `InvalidArgument`.
- The framework hands an app no mouse, so the "click" is the two options, in a window too.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--pick_x N` | the picked pixel's column, from the left | 306 |
| `--pick_y N` | the picked pixel's row, from the top | 258 |

The checks read the picture of the defaults: pixel (306, 258) is in triangle 96 of toy 6, a mirror ball.

## The checks (`expected.spec`)

Stage 3, `show.frag`:

- The second pass reads the ids with texelFetch
- An id is fetched, never sampled

Stage 5, the picture:

- Where no toy is, the wall
- A toy that was not picked keeps its colour
- A die shows its front faces
- An id is the toy and the triangle, plus 1
- Every command is drawn, each toy in its own place
- A ball is drawn from the ball's own vertices
- The picked triangle is white
- The picked toy is tinted
- The picked toy has a rim of gold
- The first tile says something was picked
- The toy's tiles read 6: the tile worth 4 is lit
- The triangle's tiles read 96: the tile worth 64 is lit
- The triangle's tiles read 96: the tile worth 1 is dark

Stage 4 is a check too: the run must end with code 0 and the validation layer must report nothing. That is where
these stop: no hand-over between the passes; the ids' sampler left linear; a device without `geometryShader`; the ids
made without transfer-source usage, or `ReadBack` told another layout than the one they are in, or called before the
frame is submitted; a stride that is not the command's size, a device without one of the two indirect features, or
the commands in a buffer without `INDIRECT_BUFFER` usage.

One thing no check can see here; write it as above, and check it by reading. The rim's four places clamped into the
target: the picked toy is nowhere near the picture's edge, and with no clamp the picture is the same.

## Running it

```
RunApps.bat 95b
```
