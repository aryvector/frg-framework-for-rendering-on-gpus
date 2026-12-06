# App 112a: a harbour checked

Lesson 112, verifying GPU-driven results. A lighthouse's lamp is a camera; its beam is the camera's view volume. A
compute shader culls 200 boats against the beam's six planes and writes the survivors' numbers into a list, as a GPU
renderer's culling does. A frame later the CPU reads the list back, counts how many times each boat is in it, and
compares that with a reference of its own: the same test worked out in `double`, with a band where the GPU's `float`
arithmetic may decide either way. The map, seen from above, shows every boat in the colour of its verdict. The app also
uses two older lessons: [53](../../lessons/53-testing-checking-results.html) (an exact answer for counts, and a bound
worked out from the arithmetic for float sums) and [85](../../lessons/85-compute-frustum-culling.html) (six planes from
the camera's matrix, a sphere against each, and a slot for each survivor from an atomic count).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Harbour>(argc, argv)`.
- `Source/Harbour.hpp` and `Source/Harbour.cpp`: the class `Apps::Harbour`, derived from `FRG::Framework::App`: its
  option, its Setup, the check and its frames.
- `Source/Shaders/cull.comp`: the culling, one invocation a boat.
- `Source/Shaders/sea.vert` and `Source/Shaders/sea.frag`: the sea, lit inside the beam, and the lamp.
- `Source/Shaders/boat.vert` and `Source/Shaders/boat.frag`: each boat a disc in the colour of its verdict.

## The scene

- The **world**: the sea is the plane y = 0; x runs east, z south. The **map** shows x and z from -40 to 40 on the
  whole 512 x 512 target, 6.4 pixels a unit: a point (x, z) is pixel ((x + 40) x 6.4, (z + 40) x 6.4), north up.
- The **beam**: the lamp at (0, 4, 34) looks north, along -z: `Common::Perspective(glm::radians(50.f), 1.6f, 1.f,
  64.f) * Common::LookAt(lamp, lamp + (0, 0, -1))`. Its six planes are rows of that matrix (Lesson 85, Step 5): row 3 +
  row 0, row 3 - row 0, row 3 + row 1, row 3 - row 1, row 2, row 3 - row 2 (left, right, top, bottom, near, far), each
  divided by the length of its first three numbers. The CPU works them out once, in `float`, and pushes them to the
  shaders with the faults flag: six `vec4` and a `uint`, 100 bytes.
- The **boats**, 200 of them, each a centre and a radius (a `vec3` and a `float`, 16 bytes, std430). Boats 0 to 9 are
  placed by hand:

| Boat | Centre | Radius | Why it is there |
|---|---|---|---|
| 0 | (-27, 0, 0) | worked out: minus the left plane's sum at the centre, in `double`, rounded to `float` | its sphere touches the left plane |
| 1 | (0, 4, 33.4) | 0.3 | a moth at the lamp, nearer than the near plane |
| 2 | (6, 30, 4) | 1.5 | a kite above the beam |
| 3 | (34, 0, -10) | 1 | its centre outside the right plane, its sphere across it |
| 4 | (0, 0, -32) | 1 | beyond the far plane |
| 5 | (0, 0, 38) | 1 | behind the lamp |
| 6 | (-19.1, 0, 10) | 1 | its sphere reaches 0.043 inside the left plane (its centre is 0.96 outside); `--faults planted` leaves it out |
| 7 | (-36, 0, 20) | 1 | far outside the left plane; `--faults planted` keeps it |
| 8 | (0, 0, 0) | 1.2 | in the middle of the beam; `--faults planted` keeps it twice |
| 9 | (-6, 0, -8) | 1 | in the beam |

  Boats 10 to 199 come from `Common::CpuRandom random(112u)`, in this order for each: x =
  `random.Range(-38.f, 38.f)`, z = `random.Range(-38.f, 38.f)`, y = 0, radius = `random.Range(0.5f, 1.3f)`.

## The culling (`cull.comp`)

- Local size 64; `(200 + 63) / 64` groups, one invocation a boat; an invocation past boat 199 returns at once.
- Set 0, binding 0: the boats, a `readonly` std430 buffer. Binding 2: the list, std430: `uint count`, three `uint` of
  padding, then `uint ids[]`, 400 slots. Push constants: the six planes and the faults flag.
- A boat is culled when, for any plane, the sum `q.x * c.x + q.y * c.y + q.z * c.z + q.w` is below minus its radius:
  its sphere is wholly outside that plane. Written as three products and their sum, the operations the check's bound
  is worked out from.
- A kept boat takes its slot with `atomicAdd(count, 1u)` and writes its number there, if the slot is below 400.
- With the flag 1 (`--faults planted`): boat 6 is not kept, boat 7 is kept, and boat 8 takes a slot once more.
- Each frame, before the dispatch, `vkCmdFillBuffer` sets the count to 0, with a barrier from the fill (`ALL_TRANSFER`,
  transfer write) to the shader's reads and writes; after the dispatch, `Resources::RecordHostReadBarrier` from the
  shader's writes, for the CPU's read a frame on.

## The check (on the CPU, from the second frame on)

At the start of each frame after the first, the list the frame before left: `Invalidate`, then the count and the
first `min(count, 400)` slots.

- **Times**: for each boat, how many slots hold its number. A number of 200 or more names no boat: counted apart.
- **The reference**: for each boat and each plane, in `double`, the five terms `q.x c.x`, `q.y c.y`, `q.z c.z`, `q.w`
  and the radius; the margin is their sum, and the bound is 10 u times the sum of their sizes, u = 2^-24. A margin below
  minus the bound on any plane: **Cull**. A margin above the bound on every plane: **Keep**. Otherwise **Either**.
- **The verdict**, a `uint` a boat, written to the verdicts buffer (binding 1) and flushed:

| Verdict | When | Colour |
|---|---|---|
| 0 unchecked | the first frame, before any list is read | `64748B` |
| 1 kept | Keep, times 1 | `4ADE80` |
| 2 culled | Cull, times 0 | `475569` |
| 3 either | Either, times 0 or 1 | `F59E0B` |
| 4 missing | Keep, times 0 | `EF4444` |
| 5 kept though culled | Cull, times 1 | `FDE047` |
| 6 kept more than once | times 2 or more, whatever the reference | `D946EF` |

- The app logs, when it changes, one line: what the GPU kept, the reference's three counts, and each fault by boat.

## The map

- The target from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL`; dynamic rendering, cleared to `0A1628`; the whole target
  as viewport and scissor.
- The sea: one triangle over the target. A ground point (x, 0, z) inside all six planes is the beam, `1D3B5C`; else the
  night, `0A1628`. Within 0.8 of (0, 34), the lamp, `FFE08A`.
- The boats: one draw of 6 vertices and 200 instances; instance k is boat 199 - k, so boat 0 is drawn last. Each a square
  of half-size max(radius, 0.5) round its (x, z); the fragment shader keeps the disc inside it, the verdict's colour,
  darker (times 0.55) past 0.75 of the radius.
- Then the target to `FinalLayout()`, and one `Submit`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--faults none` or `--faults planted` | the culling's faults, made on purpose: boat 6 left out, boat 7 kept, boat 8 kept twice | none |

The checks run with `--frames 3 --faults planted` (the spec's `args` line): frame 2 is captured, and it shows the
check of frame 1's list. Without the faults every boat is green, grey or amber. Try `--window` on a machine with a
display: this course's machine has none, so no window has been opened here.

## The checks (`expected.spec`)

Stage 3, the culling shader: **Each survivor takes its slot from the count**.

Stage 5, the picture:

- The boat left out is found missing
- The boat kept though culled is found
- The boat kept twice is found
- A boat in the beam, kept once, is fine
- The boat that touches the beam's edge may go either way
- A boat whose sphere crosses the edge is kept
- The moth at the lamp is culled by the near plane
- The kite above the beam is culled by the top plane
- The boat beyond the far plane is culled

Stage 4 is where a barrier left out shows: RunApps runs the app with validation and synchronization validation on, and
stops on any validation error or hazard.

## Running it

```
RunApps.bat 112a
```
