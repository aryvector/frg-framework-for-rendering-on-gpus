# App 120b: a pinhole and a fisheye

Lesson 120, ray generation and miss. A ring of eight coloured pillars on a chequered floor, seen from its middle
through two lenses side by side. The ray generation shader is the camera, and the two halves of the picture are two
cameras: on the left a **pinhole**, which keeps straight lines straight and sees 70 degrees across; on the right a
**fisheye**, a circle that sees 200 degrees across, more than half of everything around, and bends every straight line
that does not pass through its centre. A miss shader paints the sky; a closest-hit shader colours the floor's squares
and the pillars. It also uses two older lessons: [30](../../lessons/30-descriptors.html) (the camera, where it stands,
where it looks and how wide each lens sees, is a uniform block the ray generation shader reads through the set: a set
layout that names it for the right stage and as the right type, and a pool that holds it) and
[115](../../lessons/115-blas-and-tlas.html) (each pillar's colour is its instance's custom index, and the pillars are
stored in the top level in another order).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Lens>(argc, argv)`.
- `Source/Lens.hpp` and `Source/Lens.cpp`: the class `Apps::Lens`, derived from `FRG::Framework::App`: its options,
  its Setup and its frames.
- `Source/Shaders/lens.rgen`: the ray generation shader, the two lenses.
- `Source/Shaders/sky.rmiss`: miss index 0, the sky.
- `Source/Shaders/scene.rchit`: the closest-hit shader of the floor and the pillars.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, the app loads the
shaders by these paths, and stage 3 checks `Shaders/lens.rgen`.

## The camera block

- The options give the camera: `--pinhole_fov` (degrees across, more than 0 and less than 180), `--fisheye_fov`
  (degrees across the circle, more than 0 and at most 360) and `--yaw` (degrees the camera is turned to the right).
  A value out of range ends Setup with `InvalidArgument`: "--pinhole_fov must be more than 0 and less than 180", or
  "--fisheye_fov must be more than 0 and at most 360".
- The block, 64 bytes, as std140 lays it out: each `vec3` on a multiple of 16 bytes, and the `float` after it in its
  last 4. With a the yaw in radians: `eye` (0, 1.5, 0); `pinholeTan` the tangent of half the pinhole's angle;
  `forward` (sin a, 0, -cos a); `fisheyeHalf` half the fisheye's angle, in radians; `right` (cos a, 0, sin a); `up`
  (0, 1, 0). Written once, in Setup, into a `Resources::HostBuffer` with uniform buffer usage. Logged:
  `the camera: a pinhole of 70 degrees, a fisheye of 200, turned 0; its block 64 bytes`.

## The scene

- The device: as App A's.
- Two bottom levels, each built by `RayTracing::BuildBottomLevel` (Lesson 118) from one mesh in two
  `Resources::HostBuffer`s (usages build input, read only, and shader device address): the floor,
  `Common::MakePlane(1, 1)`; a pillar, `Common::MakeCube(1)`.
- One top level, `RayTracing::BuildTopLevel`, of nine instances, stored in this order, all with mask 0xFF: first the
  floor, scaled by 400, custom index 0; then pillar k, for k from 0 to 7, the cube scaled by (0.6, 3, 0.6) and moved to
  (5 sin(45k°), 1.5, -5 cos(45k°)), with custom index 8 - k. Pillar 0 stands straight ahead of an unturned camera,
  pillar 2 to its right. Logged: `the floor and 8 pillars: a top level of N bytes`.

## The pipeline and the binding table

- The picture, the blit and the frame: as App A's.
- The set: binding 0, the picture, a storage image in `GENERAL`; binding 1, the top level; binding 2, the camera
  block, a uniform buffer; all three for the ray generation stage. The pool holds one of each.
- The pipeline, with `RtPipelineBuilder`: the groups 0 a general group of `lens.rgen`, 1 a general group of
  `sky.rmiss`, 2 a triangle hit group of `scene.rchit`; recursion depth 1; the set's layout.
- The binding table, laid out by hand as App A's: three regions of one record each, groups 0, 1 and 2.

## The shaders

They start with these declarations and constants, which the checks depend on:

```glsl
// lens.rgen
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(set = 0, binding = 2) uniform Camera
{
    vec3  eye;
    float pinholeTan;    // the tangent of half the pinhole's angle of view, across
    vec3  forward;
    float fisheyeHalf;   // half the fisheye's angle of view, in radians, centre to rim
    vec3  right;
    vec3  up;
} camera;
layout(location = 0) rayPayloadEXT vec3 colour;

// sky.rmiss
layout(location = 0) rayPayloadInEXT vec3 colour;
const vec3 kHorizon = vec3(0.80, 0.86, 0.92);
const vec3 kZenith  = vec3(0.20, 0.38, 0.70);

// scene.rchit
layout(location = 0) rayPayloadInEXT vec3 colour;
const vec3 kPillar[8] = vec3[8](vec3(0.90, 0.20, 0.20), vec3(0.95, 0.55, 0.15), vec3(0.95, 0.85, 0.20),
                                vec3(0.35, 0.80, 0.25), vec3(0.15, 0.70, 0.70), vec3(0.20, 0.40, 0.90),
                                vec3(0.55, 0.30, 0.85), vec3(0.90, 0.35, 0.65));   // custom index 1 to 8
const vec3 kLightSquare = vec3(0.85, 0.85, 0.80);
const vec3 kDarkSquare  = vec3(0.25, 0.27, 0.30);
const vec3 kHorizon     = vec3(0.80, 0.86, 0.92);
```

- `lens.rgen`: the launch's left half, `half = width / 2` columns, is the pinhole's view; the right half the
  fisheye's. For launch (x, y), with `x'` its column within its view (x, or x - half):
  `q.x = ((x' + 0.5) / half x 2 - 1) x half / height` and `q.y = (y + 0.5) / height x 2 - 1`, y running down.
  - The pinhole: `direction = normalize(forward + q.x pinholeTan right - q.y pinholeTan up)`.
  - The fisheye, equidistant: `r = length(q)`. Where r is more than 1, store black, (0, 0, 0, 1), and trace nothing.
    Otherwise `theta = r fisheyeHalf`, `around = q / r` (0 where r is 0), and
    `direction = cos(theta) forward + sin(theta) (around.x right - around.y up)`.
  - Set `colour` to 0; trace from `camera.eye`, flags `gl_RayFlagsOpaqueEXT`, cull mask 0xFF, record offset 0,
    record stride 1, miss index 0, least distance 0.001, greatest 1000, payload location 0; store `colour`, alpha 1.
- `sky.rmiss`: `mix(kHorizon, kZenith, clamp(normalize(gl_WorldRayDirectionEXT).y, 0, 1))`.
- `scene.rchit`: custom index 0, the floor: with the point hit `p = gl_WorldRayOriginEXT + gl_WorldRayDirectionEXT
  gl_HitTEXT`, `kLightSquare` where `floor(p.x) + floor(p.z)` (as integers) is even, `kDarkSquare` where it is odd.
  Custom index 1 to 8, a pillar: `kPillar[index - 1]`. Then the colour fades into the horizon with the distance
  `d = gl_HitTEXT length(gl_WorldRayDirectionEXT)`: `mix(base, kHorizon, clamp(d / 30, 0, 1))`.

The colours are stored as they are: this app does not encode them (App A does).

## Options

| Option | Meaning | Default |
|---|---|---|
| `--pinhole_fov F` | degrees the pinhole sees across, more than 0 and less than 180 | 70 |
| `--fisheye_fov F` | degrees the fisheye sees across its circle, more than 0 and at most 360 | 200 |
| `--yaw A` | degrees the camera is turned to the right | 0 |

Try `--fisheye_fov 360 --width 768 --height 384`: all eight pillars at once, the one behind the camera spread around
the circle's rim. The checks run at 768 x 384, with `--yaw 20` (the spec's `args` line).

## The checks (`expected.spec`)

Stage 3, `Shaders/lens.rgen`: **The fisheye's ray leans out by the sine of its angle**, and **and keeps the cosine of it
forward**.

Stage 5, the picture, at 768 x 384, turned 20 degrees:

- The pinhole sees the pillar ahead, 20 degrees to the left
- The pinhole sees the next pillar, 25 degrees to the right, in its own colour
- The floor near the camera's feet
- The fisheye sees 70 degrees to the right, where the pinhole cannot
- and 65 degrees to the left
- Below the fisheye's centre, the floor
- Outside the fisheye's circle, no ray
