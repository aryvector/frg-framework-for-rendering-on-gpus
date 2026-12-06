# App 111b: a toy box

Lesson 111, GPU batching. A floor of 256 toys in three materials, clay, glaze and gilt, and four shapes, seen from
above at the front. Each frame one compute shader culls the toys to the camera; a second sorts the kept ones by
material, then shape, each finding its own slot by counting the kept toys before it, and writes one draw command for
each pair of material and shape: its run of the sorted list. Each material is then one pipeline bound and one
multi-draw of its four commands: three binds, three draws, whatever the camera sees. Bars along the bottom show each
command's count. It also uses two older lessons: [85](../../lessons/85-compute-frustum-culling.html) (each toy's
bounding sphere tested against the planes of the camera's volume, on the GPU) and
[83](../../lessons/83-draw-indirect-and-multi-draw.html) (a pool of meshes, indexed commands read from a buffer, many
of them in one multi-draw, each naming its first instance).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Toybox>(argc, argv)`.
- `Source/Toybox.hpp` and `Source/Toybox.cpp`: the class `Apps::Toybox`, derived from `FRG::Framework::App`: its
  option, its Setup, its frames and its Cleanup.
- `Source/Shaders/cull.comp`: the culling, one invocation a toy.
- `Source/Shaders/batch.comp`: the sort and the commands, one invocation a toy.
- `Source/Shaders/toy.vert`, and one fragment shader for each material: `clay.frag`, `glaze.frag`, `gilt.frag`.
- `Source/Shaders/ground.vert` and `Source/Shaders/colour.frag`: the floor (`colour.frag` also colours the bars).
- `Source/Shaders/bars.vert`: the bars.

## The device, and what a frame draws into

- The device: a queue family that can draw and dispatch, and two features, both required: `multiDrawIndirect` (a
  draw count above 1) and `drawIndirectFirstInstance` (a command's `firstInstance` other than 0). Setup also asks
  `Commands::ValidateIndirectDraw` about each of the three draws, with the GPU's limits and the features the device was
  made with, and refuses the run (`NotSupported`) with its first problem, or when `drawIndirectFirstInstance` is off.
- The **target**: the framework's, `512 x 512`; another size is refused (`InvalidArgument`). Every frame it starts in
  `UNDEFINED`, and the app leaves it in `frame.Target().FinalLayout()`. Cleared to `10141C`, stored as it is.
- The **scene's viewport** and scissor: the 512 x 448 pixels from (0, 0), depth 0 to 1. The 64 rows under it are the
  bars'.
- The **depth buffer**: `D32_SFLOAT`, 512 x 512, cleared to 1, test `LESS`, written.
- The **camera**: the eye at (0, 9, 16), looking at (0, 0, 1); `Common::Perspective` of 50 degrees (it takes radians:
  `glm::radians(50.f)`), aspect 512 / 448,
  near 1, far 60, times `Common::LookAt`. Pushed to the vertex shaders as one `mat4`.
- The **floor**: one quad, 6 vertices, no vertex buffer, from (-12.5, 0, -12.5) to (12.5, 0, 12.5); its colour (0.07,
  0.11, 0.09) at the back, z = -12.5, to (0.20, 0.31, 0.20) at the front. Drawn first.

## The scene (given)

- The **pool**: four shapes in one vertex buffer of `Common::Vertex3D` and one index buffer of `uint32_t`, in this
  order, each inside a sphere of radius 1: 0 a ball, `Common::MakeSphere(1.f, 16u, 8u)`; 1 a crate,
  `Common::MakeCube(2.f / std::sqrt(3.f))`; 2 a gem, `Common::MakeSphere(1.f, 6u, 3u)`; 3 a spike,
  `Common::MakeSphere(1.f, 4u, 2u)`. Each shape's place, `uint indexCount`, `uint firstIndex`, `int vertexOffset`,
  `uint unused`, 16 bytes, in a storage buffer of four.
- The **toys**: a storage buffer of 256 entries of 32 bytes, `vec3 centre`, `float radius`, `uint material`,
  `uint shape`, `float tint`, `uint unused`. Copy this as it is: the checks depend on it. `Toy` is your structure of
  those six members, `kToys` is 256, `kMaterials` 3 and `kShapes` 4.

```cpp
// The toys (given in the README): two by hand, then a 16 x 16 grid from the seed, 1.6 apart, with no toy in cells 146 and
// 199, where the two by hand stand. Toy 0 is a gilt ball across the left edge of the picture, its centre outside the
// left plane by half its radius; toy 1 a glaze spike at the front.
std::vector<Toybox::Toy> ToysFor(uint32_t seed)
{
    std::vector<Toybox::Toy> toys;
    toys.push_back({{-8.887f, 0.7f, 2.4f}, 0.7f, 2u, 0u, 1.f, 0u});
    toys.push_back({{-0.8f, 0.6f, 7.2f}, 0.6f, 1u, 3u, 1.f, 0u});
    Common::CpuRandom random(seed);
    for (uint32_t cell = 0u; cell < 256u; ++cell)
    {
        const float    x        = (static_cast<float>(cell % 16u) - 7.5f) * 1.6f + random.Range(-0.35f, 0.35f);
        const float    z        = (static_cast<float>(cell / 16u) - 7.5f) * 1.6f + random.Range(-0.35f, 0.35f);
        const float    radius   = random.Range(0.4f, 0.65f);
        const uint32_t material = random.Below(kMaterials);
        const uint32_t shape    = random.Below(kShapes);
        const float    tint     = random.Range(0.85f, 1.f);
        if (cell != 146u && cell != 199u)
            toys.push_back({{x, radius, z}, radius, material, shape, tint, 0u});
    }
    return toys;
}
```

- A **vertex** of toy t: `centre + radius * (turn * position)`, through the camera's matrix, with `turn` a turn of
  `1.3 * t` radians about y; its normal is `turn * normal`. Back faces culled, front faces counter-clockwise.
- A **pixel** of a toy, with `d = max(dot(normalize(normal), sun), 0)` and `sun = normalize(vec3(0.4, 0.8, 0.45))`:
  clay `(0.80, 0.42, 0.28) * tint * (0.25 + 0.75 d)`; glaze `(0.28, 0.62, 0.88) * tint * (0.35 + 0.65 band)`, with
  `band = floor(3 d + 0.5) / 3`; gilt `min((0.95, 0.74, 0.26) * tint * (0.2 + 0.8 d²) + 0.3 d²⁴, 1)`.

## The culling and the batching

- `Source/Shaders/cull.comp`: local size 64, one invocation a toy, 4 groups (`Pipelines::DispatchFor`). Pushed: the
  six planes, `vec4 planes[6]`. With the camera's matrix M and its rows r0 to r3, they are r3 + r0, r3 - r0, r3 + r1,
  r3 - r1, r2 and r3 - r2, each divided by the length of its xyz: left, right, top, bottom, near and far, each normal
  pointing in. A toy is **culled** when, for any plane, `dot(plane.xyz, centre) + plane.w` is less than minus its
  radius. It writes its flag, 1 kept or 0 culled, into a buffer of 256 `uint`s.
- `Source/Shaders/batch.comp`: local size 64, 4 groups, after a barrier from the culling's writes to its reads. A toy's
  **key** is `material * 4 + shape`: the material first. A kept toy's **rank** is the number of kept toys k whose key
  is smaller, or the same with k below its number; it writes its number into slot `rank` of the sorted list, 256
  `uint`s. No atomics: each toy writes only its own slot. Invocation c below 12 also writes **command c**, a
  `VkDrawIndexedIndirectCommand` of 20 bytes: shape c % 4's `indexCount`, `firstIndex` and `vertexOffset`; as
  `instanceCount`, the kept toys of key c; as `firstInstance`, the kept toys of a smaller key.
- Set 0, the same for every shader: binding 0 the toys, 1 the shapes, 2 the flags, 3 the sorted list, 4 the twelve
  commands (a host-visible buffer, also an indirect buffer).
- Each frame: the culling; a barrier; the batching; a barrier from the compute shader's writes to the indirect reads
  and the vertex shader's reads, and one to the host; the target and the depth buffer to their attachment layouts; one
  rendering: the floor; then for each material m, its pipeline bound, the set and the camera, and one
  `vkCmdDrawIndexedIndirect` of 4 commands from offset `m * 4 * 20`, stride 20; then the bars; the target to its final
  layout; one `Submit`.
- A toy's vertex shader takes its toy from `sorted[gl_InstanceIndex]`: `gl_InstanceIndex` counts on from the command's
  `firstInstance`.
- The **bars**, drawn last, through the whole target's viewport: command c a bar from x = 16 + 41c, 33 pixels wide,
  standing on row 506, 2 pixels tall for each toy it draws, in its material's colour; its vertex shader reads the
  commands.
- At the end (`Cleanup`), the app reads the commands and logs `kept K of 256 toys; the commands' counts: clay a b c d,
  glaze ..., gilt ...`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--seed N` | which toys: the grid's materials, shapes and sizes come from this | 111 |

The checks run with the default seed: 190 of the 256 toys are kept. Try `--seed 7`.

## The checks (`expected.spec`)

Stage 3, the batching shader: **Each kept toy finds its own slot, with no atomics**.

Stage 5, the picture:

- A toy across the left edge is kept
- The glaze batch's fourth command, the spikes, is drawn
- A clay gem is drawn as clay, at its own place
- A glaze ball is drawn as glaze, at its own place
- A gilt spike is drawn as gilt, at its own place
- The gilt balls' bar counts all 21
- The gilt balls' bar counts no more than 21

Stage 4 is where a barrier left out, or a feature not asked for, shows: `RunApps` runs the app with validation and
synchronization validation on, and stops on any error, and the app itself refuses to run without the two features.
Lesson 111's page lists every mistake measured, and the ones no check can see.

## Running it

```
RunApps.bat 111b
```
