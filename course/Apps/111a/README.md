# App 111a: embers

Lesson 111, GPU sorting. A slow vortex of 256 see-through embers turns round its axis beside a stone pillar, at night.
See-through colours must be put over each other from the farthest to the nearest, and the vortex turns, so the order
changes every frame: every frame one compute shader moves each ember, makes its depth into a sort key, and sorts the
256 keys on the GPU; the embers are then drawn in the sorted order, and a strip along the bottom shows the sorted keys.
It also uses two older lessons: [44](../../lessons/44-transparency-and-sort-order.html) (over, premultiplied colour,
and the see-through group drawn after the opaque one, depth tested and not written) and
[64](../../lessons/64-wave-level-algorithms.html) (the wave sort: a stable split by one bit a pass, counted with a
ballot, sixteen passes for sixteen bits).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Embers>(argc, argv)`.
- `Source/Embers.hpp` and `Source/Embers.cpp`: the class `Apps::Embers`, derived from `FRG::Framework::App`: its
  option, its Setup and its frames.
- `Source/Shaders/sort.comp`: the sort, one group of 256, one invocation an ember.
- `Source/Shaders/stone.vert` and `Source/Shaders/colour.frag`: the pillar (`colour.frag` also colours the strip).
- `Source/Shaders/spark.vert` and `Source/Shaders/spark.frag`: the embers.
- `Source/Shaders/strip.vert`: the strip.

## The device, and what a frame draws into

- The device: a queue family that can draw and dispatch. Setup refuses a GPU whose subgroups cannot take a ballot
  (`NotSupported`), and logs `subgroups of S: N in the group of 256`.
- The **target**: the framework's, `512 x 512`; another size is refused (`InvalidArgument`). Every frame it starts in
  `UNDEFINED`, and the app leaves it in `frame.Target().FinalLayout()`. Cleared to `0B0E1A`, stored as it is.
- The **scene's viewport** and scissor: the 512 x 480 pixels from (0, 0), depth 0 to 1. The strip is drawn through the
  whole target's viewport, over the rows under the scene.
- The **depth buffer**: `D32_SFLOAT`, 512 x 512, cleared to 1.
- The **camera**: the eye at (0, 2.2, 9), looking at (0, 1, 0): `Common::LookAt`, and `Common::Perspective` of 45
  degrees (it takes radians: `glm::radians(45.f)`), aspect 512 / 480, near 1, far 30.

## The scene (given)

- The **pillar**: `Common::MakeCube(1.f)`, its 36 indices drawn once, each vertex `centre + size * position` with the
  centre (2.3, 0.9, 1.8) and the size (0.5, 3.6, 0.5). Its colour is (140, 128, 112) / 255 times
  `0.3 + 0.7 * max(dot(normal, light), 0)`, with `light = normalize(vec3(0.4, 0.5, 0.75))`, worked out once a vertex.
  Back faces culled, front faces counter-clockwise; depth tested (`LESS`) and written. Opaque, drawn first.
- The **embers**: a storage buffer of 256 entries of 32 bytes: `float radius`, `float angle`, `float height`,
  `float spin`, `vec3 colour` (as stored, straight), `float size`. At frame f ember e is at
  `(radius cos a, height, radius sin a)`, with `a = angle + spin * f`. Copy this as it is: the checks depend on it.
  `Ember` is your structure of those six members, `kEmbers` is 256, `kEye` is the eye and `kPillar` the pillar's
  centre.

```cpp
// The vortex (given in the README): six embers by hand, then a funnel of 250 from the seed. Ember 0 is near and ember 1
// far behind it, both still, left of the funnel; embers 2 and 3 turn together under the funnel, 3 further out, and pass
// behind the axis at frame 59; ember 4 hangs in front of the pillar and ember 5 behind it.
std::vector<Embers::Ember> MakeVortex(uint32_t seed)
{
    constexpr std::array<uint32_t, 6> palette{0xFF7A2Eu, 0xFFC24Au, 0xF2463Cu, 0x5AB4FFu, 0xB46CFFu, 0x7CF0A0u};
    std::vector<Embers::Ember> embers;
    const auto still = [&](glm::vec3 p, uint32_t colour, float size) {
        embers.push_back({glm::length(glm::vec2(p.x, p.z)), std::atan2(p.z, p.x), p.y, 0.f,
                          Common::Colour::FromHex(colour).AsVec3(), size});
    };
    const glm::vec3 near{-2.8f, 3.f, 1.f};
    still(near, 0x3C8CFFu, 0.3f);
    still(kEye + 1.25f * (near - kEye), 0xFF5030u, 0.7f);
    const float turned = -0.5f * Common::kPi - 59.f * 0.05f;   // at frame 59: -90 degrees, behind the axis
    embers.push_back({0.8f, turned, -1.6f, 0.05f, Common::Colour::FromHex(0x40E070u).AsVec3(), 0.3f});
    embers.push_back({1.8f, turned, -1.6f, 0.05f, Common::Colour::FromHex(0xE040C0u).AsVec3(), 0.45f});
    still({2.3f, 1.9f, 2.6f}, 0xFFD040u, 0.22f);
    still(kEye + 1.6f * (kPillar + glm::vec3{0.f, 0.1f, 0.f} - kEye), 0xF0F4FFu, 0.3f);
    Common::CpuRandom random(seed);
    while (embers.size() < kEmbers)
    {
        const float    height = random.Range(-0.4f, 3.4f);
        const float    radius = 0.5f + 0.45f * (height + 0.4f) + random.Range(-0.3f, 0.3f);
        const float    angle  = random.Range(0.f, 2.f * Common::kPi);
        const float    spin   = random.Range(0.02f, 0.04f);
        const float    size   = random.Range(0.08f, 0.2f);
        const uint32_t colour = palette[random.Below(6u)];
        embers.push_back({radius, angle, height, spin, Common::Colour::FromHex(colour).AsVec3(), size});
    }
    return embers;
}
```

## The sort (`Source/Shaders/sort.comp`)

- Local size 256, one group: one invocation an ember. Set 0: binding 0 the embers (`readonly`); binding 1 `now`,
  256 `vec4`s, where each ember is this frame and its size in w; binding 2 `sorted`, 256 `uvec2`s, each a key and
  the ember it belongs to. Pushed, 32 bytes: `vec4 depthRow`, row 2 of the view matrix, and `uint frame`, the
  frame's index.
- The invocation's **place** is `gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID` (Lesson 62). It moves its
  ember to frame f, writes `now`, and makes its **key** from its depth `d = -dot(depthRow, vec4(p, 1))`, the distance
  in front of the eye: `t = clamp((d - 4) / (14 - 4), 0, 1)`, key `65535 - uint(round(t * 65535))`. Far is small:
  the sort puts small keys first, so the list runs far to near.
- **Sixteen passes** of Lesson 64's wave sort, bit 0 first, the keys and their embers in shared memory. In each pass, a
  key's bit is a 0 or a 1; `subgroupBallot` of "the bit is 0", `subgroupBallotExclusiveBitCount` for the zeros
  before it in its subgroup, and the elected invocation writes `subgroupBallotBitCount` for its subgroup into shared
  memory; after a `barrier()`, each invocation adds up the subgroups before its own and all of them. A zero goes to
  the zeros before it; a one goes after every zero, to the ones before it. A second `barrier()` before the next pass.
- At the end, `sorted[place]` is the key and the ember at that place.

## The draws

- Each frame: the sort's pipeline, the set, the push, one dispatch of one group; then a barrier from the compute
  shader's writes to the vertex shader's reads; the target from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL` and the depth
  buffer to `DEPTH_ATTACHMENT_OPTIMAL`; one rendering, both cleared; the pillar; the embers; the strip; the target to
  its final layout; one `Submit`.
- The **embers**: one draw of 6 vertices and 256 instances, no vertex buffer. Instance k is the ember in slot k of
  `sorted`. Its quad faces the camera: the ember's place through the view matrix, then each corner moved by
  `(±1, ±1) * size` in view space, then the projection. Pushed, 128 bytes: the view matrix, then the projection.
- An ember's **pixel**: `r` the corner's distance from the middle (0 at the middle, 1 at the middle of each edge, up to
  1.41 in the corners); discarded past 1;
  alpha `0.55 * (1 - smoothstep(0.75, 1.0, r))`; written **premultiplied**, `vec4(colour * alpha, alpha)`. The
  blend is `PremultipliedAlpha` (`ONE` and `ONE_MINUS_SRC_ALPHA`); depth tested (`LESS`), not written; no culling.
- The **strip**: one draw of 6 vertices and 256 instances: slot k a quad from x = 2k, 2 pixels wide, rows 488 to 503,
  grey `(key >> 8) / 255`; no depth test.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--seed N` | which vortex: the 250 embers of the funnel come from this seed | 111 |

The checks run with the default seed and `--frames 60` (the spec's `args` line): the picture is frame 59. Try
`--frames 200`, or `--seed 7`.

## The checks (`expected.spec`)

Stage 3, the sort shader:

- Each pass counts its zeros with a ballot
- A key's place among its subgroup's zeros is a count of the ballot's bits
- The passes wait for each other

Stage 5, the picture of frame 59:

- The near ember is put over the far one
- The order is sorted again every frame
- An ember alone is put over the sky by premultiplied over
- An ember in front of the pillar is put over the stone
- The pillar hides the ember behind it
- The strip is sorted far to near

Stage 4 is where a barrier left out shows, when the validation layer sees it: `RunApps` runs the app with validation
and synchronization validation on, and stops on any error. Lesson 111's page lists every mistake measured, and the
ones no check can see.

## Running it

```
RunApps.bat 111a
```
