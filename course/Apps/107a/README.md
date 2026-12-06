# App 107a: the draws inspected

Lesson 107, debugging work the CPU never issued. A field of 64 shapes, and a window over its middle: a compute pass
culls the shapes to the window and writes the draw commands itself, one instanced command a kind of shape, and one
`vkCmdDrawIndirect` draws whatever it wrote. The CPU never sees those commands, so the app inspects them where they
are: a second compute pass checks every command against three rules and writes its verdicts into a small image, the
**report**, which is drawn under the field. The check is first proven on a **test card**, eight commands known to be
wrong in known ways; and the app has an option, `--mistake`, that makes the generator write a bad count, which the
live report must find. The draws are also read back on the CPU a frame later and given to Lesson 93's
`ValidateGeneratedDraws`, which says what is wrong in words. It uses two older lessons:
[93](../../lessons/93-indirect-command-generation.html) (one instanced command a mesh, made in three phases: count,
prefix sum, place; and the engine's check of such draws) and
[85](../../lessons/85-compute-frustum-culling.html) (an object kept when its bounds, a circle, touch the region).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Inspector>(argc, argv)`.
- `Source/Inspector.hpp` and `Source/Inspector.cpp`: the class `Apps::Inspector`, derived from
  `FRG::Framework::App`: its option, its Setup and its frames.
- `Source/Shaders/check.comp`: the check, a compute shader: one pixel of the report an invocation.
- `Source/Shaders/generate.comp`: the generator, a compute shader: culls, and writes the commands and the list.
- `Source/Shaders/shape.vert` and `Source/Shaders/shape.frag`: the shapes.

## The picture

The target is the framework's, 512 x 512 by default, cleared to night, rgb(11, 22, 34) (`0x0B1622`). Colours are stored
as they are given: the target is `UNORM`.

- The **field** is 384 x 384 pixels, drawn from (64, 0) of the target with a viewport and a scissor of its own. A
  point (x, y) of the field, in its pixels, y down, is at clip position (x / 192 - 1, y / 192 - 1).
- The **window** is the field's square from (88, 88) to (296, 296): on the target, 208 x 208 pixels from (152, 88),
  painted water, rgb(22, 50, 79) (`0x16324F`), before the shapes.
- The **objects**: 64, on an 8 x 8 grid. Object i is in column i % 8, row i / 8; its centre is at (24 + 48 column,
  24 + 48 row) of the field; its bounds are a circle of radius 21. Its mesh: 2, a pentagon, when it is on the grid's
  outer ring (column or row 0 or 7); otherwise mesh k of `{0, 1, 3, 4}` with k = (column + 2 row) % 4.
- The **meshes**, in one vertex buffer, the pool, one after another: mesh m is a regular polygon of 3, 4, 5, 6 and 8
  sides for m = 0 to 4, a fan of triangles about (0, 0): for each side k, the three vertices (0, 0), corner k, corner
  k + 1, where corner k is (sin a, -cos a) with a = 2 pi k / sides, so the first corner is straight up. Their vertex
  counts are 9, 12, 15, 18 and 24, their first vertices 0, 9, 21, 36 and 54. A vertex is a position (`vec2`, location
  0) and its mesh's colour (`vec3`, location 1): `0xFF6B6B`, `0xFFC94A`, `0xA3E635`, `0x4FA3FF`, `0xC792EA`.
  `Common::Vertex2DColour` is that vertex.
- A shape is its mesh scaled by the object's radius, turned by 0.05 x the frame's index radians (objects with an odd
  number turn the other way), at the object's centre.
- The two **reports**, under the field, each an 8 x 4 image shown with every pixel a tile of 24 x 24: the test card's
  from (40, 400), the live one from (280, 400).
- The **problems read back**: eight tiles of 24 x 24 down the left edge, tile k from (20, 72 + 32 k); tile k is lit,
  rgb(255, 201, 74) (`0xFFC94A`), when Lesson 93's check listed more than k problems for the frame before, and
  otherwise rgb(31, 42, 56) (`0x1F2A38`).

## The draws: one buffer, three readers

The generator writes one buffer, **draws**, 400 bytes, storage and indirect usage, host-visible (the app reads it
back). It is laid out as this block (`std430`), which all three shaders that read or write it declare at set 0:

```glsl
buffer Draws {
    uint commandCount; uint listSize; uint objectCount; uint pad;
    uvec4 cmd[8];        // vertexCount, instanceCount, firstVertex, firstInstance: a VkDrawIndirectCommand each
    uint instances[];    // the instance list: listSize object numbers, then the room after the list
};
```

The header is 16 bytes, the eight commands 128 (the draw reads five of them, from byte 16, 16 bytes apart), and the
list has room for 64 numbers. The app fills the buffer once, when it makes it: everything 0, and every slot of the list
`0xFFFFFFFF`, which names no object. The **objects** are a second buffer, `{ vec2 centre; float radius; uint mesh; }`
each, 16 bytes.

**The generator**, `generate.comp`: one group of 64 invocations, invocation i object i. Set 0: binding 0 the objects,
binding 1 the draws. It is pushed 20 bytes: the window's two corners in the field's pixels (`vec2 lo`, `vec2 hi`) and
`uint mistake`.

1. Lesson 85's test: the object is visible when the distance from its centre to the window's nearest point (the centre
   clamped between the window's corners) is at most its radius.
2. Count: each visible object adds 1 to its mesh's count (five counts, in shared memory, set to 0 first).
3. Prefix sum, by one invocation: mesh m's first instance is the sum of the counts of the meshes before it. It writes
   all five commands, a mesh with no visible object too (an instance count of 0): vertex count and first vertex from
   the pool, the count, the first instance; and the header: `commandCount` 5, `listSize` the sum of the counts,
   `objectCount` 64.
4. Place: each visible object takes the next slot of its mesh's range and writes its number there.

`barrier()` stands between the phases. With `mistake` 1 (`--mistake count`), command 1 is written with one instance
more than was counted, and nothing else changes; with 2 (`--mistake late`), each first instance, and the slot each
mesh's objects are placed from, is the sum of the counts up to and with its own mesh.

**The shapes**, `shape.vert`: the same set 0. Instance `gl_InstanceIndex` is object `instances[gl_InstanceIndex]`. It
is pushed one `float`, the turn. One `vkCmdDrawIndirect` draws the five commands.

## The device, and the order of a frame

The device is asked for a queue family that can dispatch (`ComputeOperations()`), and requires `multiDrawIndirect`
(five commands in one call) and `drawIndirectFirstInstance` (commands that start anywhere in the list). A frame, in
order: the generator's dispatch; a barrier from its writes to its three readers, the check (the compute stage), the
draw's commands (`DRAW_INDIRECT`) and the vertex shader, and a host-read barrier for the CPU's read a frame later; the
check, over the test card and over the draws; the rendering (night, the water, the tiles, the shapes); the two
reports blitted under the field; the target left in `frame.Target().FinalLayout()`; one `Submit`.

## The check, and its report

`check.comp`: `local_size` 8 x 8, one invocation for each pixel of an 8 x 4 `rgba8` image, those outside it returning.
Set 0: binding 0 the report (a storage image), binding 1 the draws it checks, declared as above. The column is the
command; row 0 is the verdict, rows 1 to 3 one rule each:

| Row | Rule | Colour when broken |
|---|---|---|
| 1 | the instance range, firstInstance up to firstInstance + instanceCount, lies inside the list: its end at most the list's size; an empty draw always does | (0.9, 0, 0) |
| 2 | no instance is drawn by two commands, any two of the `commandCount`, not only neighbours; two ranges that only touch, one ending where the next starts, share none; an empty draw shares no slot, wherever it starts | (0.9, 0.8, 0) |
| 3 | every number in the range is below the object count, read only inside the list | (0.8, 0, 0.8) |

Everything fine is (0, 0.8, 0). Row 0 is (0, 0.8, 0) when all three hold, and (0.9, 0, 0) otherwise. Every pixel of
the report is written.

The check runs twice a frame, with two sets and two reports:

- over the **test card**, a buffer of 240 bytes the app fills once: `commandCount` 8, `listSize` 20, `objectCount` 64;
  the eight commands, each a vertex count of 6 and a first vertex of 0, with these instance counts and first
  instances; and a list of 20 numbers in room for 24:

  | Command | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
  |---|---|---|---|---|---|---|---|---|
  | instanceCount | 4 | 3 | 5 | 0 | 4 | 0 | 3 | 2 |
  | firstInstance | 0 | 4 | 15 | 25 | 18 | 10 | 9 | 5 |

  the list: 3, 17, 22, 40, 5, 9, 11, 30, 31, 2, 70, 44, 50, 51, 52, 60, 61, 62, 63, 12, then four times `0xFFFFFFFF`.

  What the check must say of it is known: five commands fail (1 and 7 share slots 5 and 6; 2 and 4 share 18 and 19; 4
  runs past the list; 6 names object 70), and four are traps for a checker too eager (0 ends exactly where
  command 1 starts; 2 ends exactly at the list's end; 3 is empty, starting past it; 5 is empty, starting inside command
  6's range).
- over the **draws** the generator has just written, after a barrier that lets the check read them.

## The read-back

At the start of every frame but the first, the app reads the draws buffer as the frame before left it: the first
`commandCount` commands and the first `listSize` numbers of the list. It gives them to
`FRG::GpuDriven::ValidateGeneratedDraws` with the visible objects worked out on the CPU by the same test, each
object's mesh, and the pool's five ranges; logs how many problems it lists and each of them, when they change; and
lights a tile for each, up to eight.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--mistake NAME` | a mistake the generator makes: `none`; `count` (command 1 written with one instance too many); `late` (every range one count late) | `none` |

## The checks (`expected.spec`)

`RunApps` runs the app with `--frames 2 --mistake count`: finding that mistake is the assignment. The picture is frame
1.

Stage 3, the check's shader: **The report is written with imageStore**.

Stage 5, the picture:

- twelve checks of the test card's report, one for each defect and each trap, each named by what it shows;
- four of the live report: the bad count found on the command it runs into, command 3; a red verdict for command 1;
  the empty command between them, 2, not flagged; the last range ending at the list's end;
- two of the problems read back: Lesson 93's check lists a second problem, and no third;
- three of the culling: an object across the window's edge is drawn, one past its corner is not, one far outside is
  not;
- two of the generation: a hexagon is drawn as a hexagon, a triangle as a triangle.

Which object is drawn twice by the bad count, once in the wrong shape, is not checked: it is the first of the
hexagons' range, and Vulkan does not say in which order a group's invocations place their objects (Lesson 93). On the
course's GPU it was object 12.

## Running it, every way

```
RunApps.bat 107a
```

`RunApps` runs the app with the bad count. Run it the other ways by hand, from the course's folder, and read the
report, the tiles and the log, `Apps/107a/Output/Inspector.log`:

```
Apps\107a\Build\app.exe --frames 2
Apps\107a\Build\app.exe --frames 2 --mistake late
```

What each gave on the course's GPU:

| `--mistake` | The picture | The live report | Read back |
|---|---|---|---|
| `none` | 32 shapes, each once | every tile green | nothing |
| `count` | one hexagon drawn twice, once as a square | commands 1 and 3: overlap yellow, verdict red | 2 problems: "instance 16: object 12 is mesh 3's, in command 1's range", "instance 16: in command 1's range and command 3's" |
| `late` | the same as `none`, pixel for pixel in the field | command 4: range red, verdict red | 11 problems, the first "command 4: instances 32 to 39, past the list's 32" |

`late` is the one no picture shows: every draw reads exactly the slots its objects were written to, eight slots
further on than they should be. Only the commands say it.
