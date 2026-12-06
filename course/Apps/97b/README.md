# App 97b: a copper ball, its normal stored four ways

Lesson 97, bandwidth compared with a G-buffer. A hammered copper ball is drawn once, and its first pass stores each
pixel's normal four ways at the same time: x, y, z in 16-bit floats (8 bytes), x, y, z in 8 bits (4 bytes), octahedral
in two 8-bit numbers (2 bytes) and octahedral in two 16-bit numbers (4 bytes). The second pass lights the ball from
each, in four panels, and under each draws two bars: the bytes the normal takes, and the worst angle the packing turns
a normal by, which the app measures on the CPU. It also uses two older lessons:
[49](../../lessons/49-formats-and-their-rules.html) (what a format's bits hold: 0 to 1 in a UNORM, rounded to the
nearest; a 16-bit float's sign, exponent and mantissa) and [33](../../lessons/33-tangent-space.html) (the dents'
normals are given in tangent space, and turned into the world by a frame worked out from derivatives).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Copper>(argc, argv)`.
- `Source/Copper.hpp` and `Source/Copper.cpp`: the class `Apps::Copper`, derived from `FRG::Framework::App`: its three
  options, its Setup (the ball, the five targets, the two pipelines, the measurement) and its frame.
- `Source/Shaders/ball.vert` and `pack.frag`: the first pass.
- `Source/Shaders/screen.vert` and `show.frag`: the second pass.

## What it draws

The framework's target, 512 x 512 by default, in four panels of 256 x 256, each the same ball lit from one target:

| Panel | Way | Its target's format | Bytes |
|---|---|---|---|
| 0, top left | x, y, z in 16-bit floats | `R16G16B16A16_SFLOAT` | 8 |
| 1, top right | x, y, z in 8 bits | `R8G8B8A8_UNORM` | 4 |
| 2, bottom left | octahedral in 8 bits | `R8G8_UNORM` | 2 |
| 3, bottom right | octahedral in 16 bits | `R16G16_UNORM` | 4 |

A pixel (x, y) is in panel `x / 256 + 2 * (y / 256)` and shows the targets' texel (x mod 256, y mod 256). Where the
ball is not, the night, (0.020, 0.030, 0.050). The rendering of the second pass first clears the target to the night.
In each panel, where the texel's x is 8 to 247: at y 228 to 235 the **bytes bar**, (0.98, 0.80, 0.30) where
`x - 8 < 16 * bytes` (16 pixels a byte); at y 240 to 247 the **angle bar**, (0.95, 0.35, 0.30) where
`x - 8 < 200 * worst` (200 pixels a degree); the rest of both, the track, (0.10, 0.10, 0.14).

## The ball

- `Common::MakeSphere(1, 64, 32)`, then every vertex's position and normal turned by `glm::rotate` of 0.6 radians
  about the line from the origin to the camera (so the rows of dents run aslant on the screen). Its vertices
  (`Common::Vertex3D`: position, normal, uv) in a vertex buffer, its indices in an index buffer (`Resources::HostBuffer`),
  drawn with one `vkCmdDrawIndexed`. No depth test: the ball is convex, and its back faces are culled.
- The camera: `Common::Perspective` of 35 degrees (it takes radians), aspect 1, near 1, far 10, times
  `Common::LookAt` from (3.6, 1.1, 0.9) to the origin. It stands to one side of the world's z axis, so that it sees
  normals with z above 0 and below.

## The targets

Five, each `FrameGraph::ResolveExtent` of a `TargetSize` relative to the output, scale 0.5 (256 x 256), one sample a
pixel, usage `FrameGraph::RequiredUsage` of `ColourWrite` and `Sampled`: the albedo, `R8G8B8A8_UNORM`, and the four of
the table above.

## The first pass

One rendering into the five targets together, each cleared to 0 and stored, a viewport and scissor of 256 x 256, then
the five to `SHADER_READ_ONLY_OPTIMAL`. Both shaders share a push block: a `mat4`, the camera's view and projection,
and a `float`, the dents around the ball (`--dimples`): 68 bytes.

- `ball.vert`: in, the position (location 0), the normal (1) and the uv (2), as `Vertex3D::Layout()` gives them; out,
  at locations 0, 1 and 2: `v_world`, `v_normal`, `v_uv`; `gl_Position` is the matrix times the position.
- `pack.frag`, out:
  - location 0, a `vec4`: the copper, (0.95, 0.64, 0.54), and alpha 1 ("something is here");
  - location 1, a `vec4`: the normal's x, y, z as they are, w 1;
  - location 2, a `vec4`: x, y, z, each moved from -1..1 to 0..1 (times 0.5 plus 0.5), w 1;
  - location 3 and location 4, a `vec2` each: the normal octahedral-encoded, each of the two numbers moved from -1..1
    to 0..1.
- The normal is the dent's, in the world: the frame of Lesson 33 (T, B and N from `dFdx` and `dFdy` of `v_world` and
  `v_uv`, B's sign worked out), turning the tangent-space normal `Hammered(v_uv)`, which is given:

```glsl
// The normal at uv in tangent space: x where u grows, y where v grows, z out of the surface. Each cell of uv holds
// one dent, a shallow bowl: flat in its middle, steepest part-way out, flat again at its rim. No dents near the poles.
vec3 Hammered(vec2 uv)
{
    const vec2  inCell = fract(uv * vec2(scene.dimples, 0.5 * scene.dimples)) - 0.5;
    const float r      = length(inCell) / 0.42;   // 0 in the dent's middle, 1 at its rim
    if (r >= 1.0 || r == 0.0)
        return vec3(0.0, 0.0, 1.0);
    const float fade  = smoothstep(0.10, 0.25, uv.y) * smoothstep(0.90, 0.75, uv.y);
    const float slope = 1.6 * fade * r * (1.0 - r * r);
    return normalize(vec3(-slope * inCell / length(inCell), 1.0));
}
```

  (`scene` is the push block's name here, and `dimples` its float.)
- Octahedral encoding of a unit vector n: divide n by |x| + |y| + |z|; if z is below 0, x becomes (1 - |y|) with x's
  sign and y becomes (1 - |x|) with y's sign (a sign of 0 counts as +); the two numbers are x and y, from -1 to 1.
  Decoding: z = 1 - |x| - |y|; if z is below 0, the same fold of x and y; then made unit length.

## The second pass

One rendering into the frame's target (cleared to the night, stored), one draw of 3 vertices with `screen.vert`
(corner k at clip position (-1, -1), (3, -1), (-1, 3)) over the whole target.

- `show.frag`: set 0, bindings 0 to 4, each a `sampler2D` (a nearest sampler; `SHADER_READ_ONLY_OPTIMAL`): the albedo,
  then the four ways' targets in the panels' order. Its push block, 36 bytes: `uint bytes[4]`, `float worst[4]`,
  `float shine`.
- For a pixel: its panel and texel as above; the albedo with `texelFetch`; an alpha below 0.5 is the night. Else the
  normal from the panel's own target: panel 0, x, y, z, made unit length; panel 1, x, y, z each times 2 less 1, made
  unit length; panels 2 and 3, the two numbers each times 2 less 1, octahedral-decoded. The colour is
  `Shade(albedo, normal)`; then the bars over it.

```glsl
const vec3 kLight  = normalize(vec3(0.80, 0.90, 0.70));   // towards the light
const vec3 kViewer = normalize(vec3(3.6, 1.1, 0.9));      // towards the camera
const vec3 kHalf   = normalize(kLight + kViewer);

vec3 Shade(vec3 albedo, vec3 n)
{
    const float diffuse = max(dot(n, kLight), 0.0);
    const float glint   = pow(max(dot(n, kHalf), 0.0), bars.shine);
    return albedo * (0.06 + 0.70 * diffuse) + vec3(1.00, 0.78, 0.62) * 0.9 * glint;
}
```

## The measurement

In `Setup`, on the CPU, in doubles, for each of the four ways: the worst angle, over `--directions` directions, between
a direction and what a shader would read back after that way stored it.

- Direction i of N: z = 1 - (2i + 1) / N, r = sqrt(1 - z²), and (r cos(g i), r sin(g i), z) with g = π (3 - sqrt(5)),
  `Common::kPi` for π.
- What is read back: x, y, z in 16-bit floats: each through `Formats::FloatToSmallFloat` and `SmallFloatToFloat`
  (5 bits of exponent, 10 of mantissa, a sign), then made unit length. x, y, z in 8 bits: each moved to 0..1, through
  `Formats::FloatToUnorm` and `UnormToFloat` with 8 bits, moved back, then made unit length. Octahedral: encoded (on the
  CPU, as `pack.frag` does it), each of the two numbers through the same pair with 8 or 16 bits, then decoded (as
  `show.frag` does it).
- The angle between two unit vectors a and b, in degrees: `atan2` of the length of their cross product and their dot
  product.
- `bytes` of a way: `Formats::FindFormat(format)->blockBytes`. Log, at Info, for each way:
  `NAME: B bytes, worst A degrees of N directions`, A with four decimals, NAME as the table's "Way".

## Options

| Option | Meaning | Default |
|---|---|---|
| `--dimples N` | dents around the ball (half as many from pole to pole); below 2 is refused | 28 |
| `--shine X` | how sharp the copper's glint is: the sharper, the more a turned normal shows | 300 |
| `--directions N` | directions the measurement tries; 0 is refused | 100000 |

The checks read the picture of the defaults.

## The checks (`expected.spec`)

Stage 3, `pack.frag`:

- The frame takes the change across
- The frame takes the change down

Stage 5, the picture:

- Where the ball is not, the night
- T points where u grows
- B points where v grows: the wall that faces the light
- B points where v grows: the wall in shadow
- A UNORM target holds 0 to 1: the normal is moved there, and back
- Octahedral in 8 bits: two numbers give the normal back
- Octahedral, the lower half: folded out, and folded back
- The fold swaps x and y
- Octahedral in 16 bits: the same ball
- Octahedral in 16 bits: the lower half too
- The first target's bar: 8 bytes
- The third target's bar stops at 2 bytes
- The fourth target's bar: 4 bytes
- x, y, z in 8 bits: the worst angle is 0.38 degrees
- x, y, z in 8 bits: the bar stops at 0.38 degrees
- Octahedral in 8 bits: the bar stops at 0.93 degrees
- Octahedral in 16 bits: an angle too small for acos
- 16-bit floats: the bar stops at 0.02 degrees

Stage 4 is a check too: the run must end with code 0 and the validation layer must report nothing.

## Running it

```
RunApps.bat 97b
```
