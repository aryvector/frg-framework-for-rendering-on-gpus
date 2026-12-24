lesson: 114
title: Acceleration structure basics
emoji: 🎯
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.
shape: 4

# Warm-up

One fixit from Lesson 113, about ten minutes. A colleague's test of an alignment rule passes on a check that has lost
that rule. Before you open a hint, say how many rules the colleague's copy breaks.

@fixit 113a

# Before you start

@outcome
The inputs of the course's first ray tracing builds, filled in as the specification defines them. They are an indexed
triangle mesh described for a bottom-level acceleration structure, [[instance]] records for a top-level one, and the
scratch address each build needs. Measured first, on the course's GPU: an arrow-shaped mesh, three [[instances]] of it
and one ray per pixel. Built right, then with five kinds of mistake in six cases, the last of them once more with the
call stopped. Then `AccelerationInputs.cpp`, and one function in the header. 16 tests, one of which needs a GPU.

**Time:** about two hours. Ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two levels {background}

**What it is for.** A ray traced through a scene must find the first triangle in its path. Testing every triangle for
every ray is far too slow, so the GPU first builds a tree over the triangles, an **acceleration structure**, and a ray
then visits only the few triangles near its path.

**Where it sits.** An acceleration structure has two levels. A **bottom-level** structure, a BLAS, holds geometry: here
one mesh, an arrow. A **top-level** structure, a TLAS, holds **[[instances]]**. An [[instance]] is a record of three
things: a BLAS's address, a transform that places it, and a **custom index**, a number the ray reports when it hits
that [[instance]]. One BLAS can appear many times.

@figure levels

A shader asks what a ray hits with a **ray query**, from a compute shader. That takes three device extensions, and the
course's GPU offers all three: `VK_KHR_acceleration_structure`, `VK_KHR_ray_query`, and
`VK_KHR_deferred_host_operations`, which the first one requires.

**One mesh, by numbers.** The arrow has 7 vertices and 9 indices, three to a triangle: 3 triangles.

@figure mesh

A build reads the mesh, and the [[instances]], from structures with many fields. Most wrong values in them are not
errors: the build makes something other than what was meant. This lesson's functions fill those fields.

## Step 2 · Measured: the arrow, three instances {background}

The arrow in a BLAS; three [[instances]] of it, custom indices 0, 1 and 2. Each gets a turn about z then a move: 0
degrees to (-0.45, 0.45), 90 degrees to (0.45, 0.40), 225 degrees to (0, -0.45). One ray per pixel of a 64 by 64
picture, straight down the z [[axis]]. Each pixel coloured by the [[instance]] it hits: red 0, green 1, blue 2. The
program is `renders/measure114.cpp`, run by `renders/make.py`, on lavapipe, a software GPU, with the Vulkan SDK's
validation layer, 1.4.357. In cases 1 to 7 it lets every call go on to the driver, even one the layer reports:

@terminal renders/make.out 1-8

@image 114-right.png The trace as the inputs are filled here, four times as large: each arrow where its transform puts it, the second pointing up.

Before a build, the program asks the device how much memory it needs. The answers: 320 bytes for the BLAS, 544 for
the TLAS, and {os|41,368 and 41,440|472 and 556} bytes of **scratch**, memory a build works in and then leaves. The scratch address must
be a multiple of 8 on this GPU (the first line). Nothing is at the centre.

## Step 3 · Measured: the transform copied as it lies {background}

A transform is usually kept as a 4 by 4 matrix, column by column, as GLSL and most maths libraries keep it. The
[[instance]] record wants a 3 by 4 "row-major affine transformation matrix" (the specification's words): row by row,
and only three rows. Copying the first twelve floats across:

@terminal renders/make.out 9-14

@image 114-copied.png The same scene with each transform's first twelve floats copied: all three arrows at the centre, the second and third turned the wrong way.

@figure matrix

Copied, the rotation is transposed, so each turned [[instance]] turns the other way (the first, turned 0 degrees, keeps
its direction). The translation, which column by column is floats 12 to 14, is never read: all three arrows sit at the
centre, overlapping, 273 pixels hit where 375 were. The layer reported no error: every float was a valid float.

## Step 4 · Measured: the counts one step off {background}

The specification (1.4.357) defines the triangles' `maxVertex` as "the number of vertices in vertexData minus one".
It defines the build range's `primitiveCount`, for triangles, as "the number of triangles to be built, where each
triangle is treated as 3 vertices". For the arrow, 7 vertices and 9 indices: 6 and 3. Each changed:

@terminal renders/make.out 15-33

The index count as `primitiveCount` builds three times the triangles, from 27 indices where the mesh has 9. Here the
index buffer was padded with zeros, so each of the six extra triangles was vertex 0 three times over, a triangle with
no area that no ray can hit. Nothing showed but the sizes the device asked for: 936 bytes where 320 were enough, and
{os|42,040|1,192} bytes of scratch where {os|41,368|472} were. Past the end of a real index buffer, what is read is not defined.

`maxVertex` 7 and 5 changed neither the picture nor the layer's output, which stayed empty. Only a test of the counts
catches them.

@details Deeper: the rules 1.4.357 has on maxVertex
Two valid usage rules of 1.4.357 bound `maxVertex` for an indexed build. The vertices a build reads must number no
more than `maxVertex` plus one (`VUID-VkAccelerationStructureBuildRangeInfoKHR-vertexData-10418`). And `maxVertex`
"must be greater than or equal to firstVertex plus the maximum index value found in" the index data
(`VUID-VkAccelerationStructureBuildRangeInfoKHR-maxVertex-10774`). 5 breaks both: the build reads 7 vertices, and the
largest index is 6. 7 breaks neither, only the definition. The layer reported neither case here. The specification's
words quoted on this page are in `renders/spec-quotes.txt`.
@end

## Step 5 · Measured: an index too large, and the scratch misaligned {background}

@terminal renders/make.out 34-54

@figure fields

The custom index is a field 24 bits wide: 16,777,216 is 2^24, and the field kept its low 24 bits, all zeros. The third
arrow reported itself as the first, 247 red pixels, and nothing said so.

The misaligned scratch address is the one mistake here the layer (1.4.357) reports, once for each build: "For each
element of pInfos, its scratchData.deviceAddress member must be a multiple of
VkPhysicalDeviceAccelerationStructurePropertiesKHR::minAccelerationStructureScratchOffsetAlignment"
(`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03710`). Let through, in case 7, the builds still gave the right
picture on this GPU. In case 8 the messenger returns `VK_TRUE`, as the tests' does, so the layer stops both builds,
and the rays find nothing in structures never built. The specification allows that alignment to be up to 256, so a
misaligned address that works on one GPU may fail on another.

## Step 6 · What the framework decides {background}

What Steps 3 to 5 measured, the framework prevents:

- Step 8 works out the counts and reports every fault of a mesh.
- Step 9 converts the transform and refuses a value too large for its field.
- Step 10 rounds the scratch address up.

# Part 2 · Where the code goes

## Step 7 · One file, and one function in the header {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/RayTracing/AccelerationInputs.cpp` (new) | the geometry and its check; the transform and the [[instance]] | 8, 9 |
| `frg/include/RayTracing/AccelerationInputs.hpp` (given) | `AlignUp`, at `YOUR IMPLEMENTATION GOES HERE` | 10 |

`AccelerationInputs.hpp` is given, with `TriangleMeshDesc`, `BlasGeometry`, `AsInstanceDesc` and the sentences
`ValidateTriangles` gives. All of it is in `namespace FRG::RayTracing`, where the new file's functions go too. The file
starts as every `.cpp` of FRG does: the module's `Pch.hpp`, then its own header (`frg/src/README.md` shows the shape).
Run `TestEngine.bat 114` from the `frg` folder before writing anything. All 16 tests wait:

@terminal sim/step-0.txt 4-53

# Part 3 · Build it

## Step 8 · The geometry {think sim=8} `BlasGeometry DescribeTriangles(const TriangleMeshDesc& mesh);   std::vector<std::string> ValidateTriangles(const TriangleMeshDesc& mesh);`

`DescribeTriangles` turns a `TriangleMeshDesc`, a mesh already in GPU memory, into the `BlasGeometry` one
bottom-level build reads: `geometry`, which says "triangles" and where their data is, and `range`, which says how many
to build. `ValidateTriangles` says, one sentence each, what in a mesh cannot be built.

The mesh names its vertices and indices by **device address**: a 64-bit number that names a buffer's first byte
as the GPU sees it ([Lesson 75](lesson:75#step-1), Step 1). Each Vulkan structure here begins with an `sType`, the
number that says which structure it is, so the driver knows how to read the rest ([Lesson 06](lesson:6#step-5),
Step 5). And `g.geometry.geometry` is a **union**: one place in memory that holds one of `triangles`, `aabbs` or
`instances`, whichever `geometryType` names. A mesh marked **opaque** is one whose every hit counts, with no shader
asked first whether to ignore it (a Deeper box below says more). The arrow, at two made-up addresses:

```
TriangleMeshDesc m;   // vertexFormat VK_FORMAT_R32G32B32_SFLOAT, indexType VK_INDEX_TYPE_UINT32, opaque; the rest 0
m.vertexAddress = 0x10000u; m.vertexCount = 7u; m.vertexStride = 12u;   // the arrow's 7 vertices, 12 bytes apart
m.indexAddress = 0x20000u; m.indexCount = 9u;                           // and its 9 indices
BlasGeometry g = DescribeTriangles(m);
// g.geometry: sType VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR,
//     geometryType VK_GEOMETRY_TYPE_TRIANGLES_KHR, flags VK_GEOMETRY_OPAQUE_BIT_KHR
// g.geometry.geometry.triangles: sType VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR,
//     vertexFormat VK_FORMAT_R32G32B32_SFLOAT, vertexData 0x10000, vertexStride 12, maxVertex 6,
//     indexType VK_INDEX_TYPE_UINT32, indexData 0x20000; pNext and transformData 0
// g.range: primitiveCount 3; primitiveOffset, firstVertex and transformOffset 0
std::vector<std::string> p = ValidateTriangles(m);   // p: empty, nothing wrong
m.vertexStride = 8u; m.indexCount = 7u;              // m: a stride of 8, 7 indices
p = ValidateTriangles(m);   // p: "the index count 7 is not a multiple of three",
                            //    "the stride 8 is shorter than one vertex, 12 bytes"
```

**The contract.** `DescribeTriangles` fills the fields the trace shows: `maxVertex` the vertex count less one (0 for
none), `primitiveCount` the index count over three, the opaque flag only for an opaque mesh, every other field 0.
`ValidateTriangles` asks the header's six questions, in its order, adding its sentence, with its number, per fault.

Further cases, each a test's, on the tests' quad (4 vertices, 6 indices, a stride of 12, both addresses set):

| The quad changed | What comes out |
|---|---|
| no change | `primitiveCount` 2, `maxVertex` 3; no sentence |
| `vertexCount` 0 | `maxVertex` 0, not the 4,294,967,295 that 0 - 1 gives; "the mesh has no vertices" |
| `opaque` false | `flags` 0 |
| `vertexAddress` 0, or `indexAddress` 0 | "the vertex address is zero", or "the index address is zero" |
| `indexType` `VK_INDEX_TYPE_NONE_KHR` or `VK_INDEX_TYPE_UINT8_EXT` | "the index type is neither VK_INDEX_TYPE_UINT16 nor VK_INDEX_TYPE_UINT32" |
| `indexType` `VK_INDEX_TYPE_UINT16` | no sentence: 16-bit indices are as good as 32-bit ones |
| `vertexFormat` `VK_FORMAT_R32G32_SFLOAT`, stride 8 | no sentence: the 12-byte question is asked only of `VK_FORMAT_R32G32B32_SFLOAT`, whose vertex is three 4-byte floats |
| `vertexFormat` `VK_FORMAT_R32G32B32A32_SFLOAT`, stride 16, `VK_INDEX_TYPE_UINT16` | each copied into the triangles data as it is |
| no vertices, 5 indices, stride 4, `VK_INDEX_TYPE_UINT8_EXT`, both addresses 0 | all six sentences, in the header's order |

@byhand
Q: The vertex count itself as `maxVertex`. What does the arrow get, and what did Step 4 measure for it?
A: 7, where 6 is right. On the GPU the picture did not change and the layer said nothing (Step 4, case 4). The tests do see it: "maxVertex is the vertex count minus one" fails, and so does the GPU test, which requires 6 before it builds (`renders/mutations.out`, "maxVertex: the count").
Q: `vertexCount - 1u`, with no question asked first. The second row?
A: 4,294,967,295: 0 - 1 in unsigned arithmetic wraps to the largest `uint32_t`, a promise of four billion vertices. "maxVertex is the vertex count minus one" fails ("maxVertex: no vertices wraps").
Q: A `ValidateTriangles` that returns as soon as it finds a fault. The last row?
A: Only "the mesh has no vertices", where six sentences are right. The test "Every problem is said, in the header's order" expects all six: a mesh with several faults should hear of them all in one run.
Q: A stride of 14 for `VK_FORMAT_R32G32B32_SFLOAT`?
A: No sentence: 14 is not shorter than 12 (`renders/stride14.out`). Vulkan forbids it: the stride "must be a multiple of the size in bytes of the smallest component of vertexFormat" (`VUID-VkAccelerationStructureGeometryTrianglesDataKHR-vertexStride-03735`), and 14 is no multiple of a 4-byte float. The 12-byte question is the framework's own: it refuses 8, which Vulkan allows (the vertices overlap), and lets 14 through.
Q: The triangles data's `sType` left out. What does `TestEngine.bat 114` show?
A: "The geometry says what it is and where its data lives" fails, and the GPU test crashes. The layer (1.4.357) reports the missing `sType` when the test asks `vkGetAccelerationStructureBuildSizesKHR` for the sizes, and the tests' messenger stops that call, so the sizes stay 0. The test then asks for a buffer of 0 bytes and fails the framework's check "Assertion failed: bytes > 0 — a buffer of 0 bytes". That aborts the test, which TestEngine reports as CRASHED with `SIGABRT - Abort (abnormal termination) signal`; the run goes on and ends "14 of 16 passing." The whole run is `renders/kept_triangles_no_stype.out`; the geometry's own `sType` left out does the same (`renders/kept_geometry_no_stype.out`).

**Also required.** The triangles data's `pNext` and `transformData` stay 0. The specification makes `transformData`
the address of an optional transform for the mesh's vertices (`renders/spec-quotes.txt`): an address there would be
read as one, and every triangle [[moved]] by it (checked only by reading). The range's `primitiveOffset`,
`firstVertex` and `transformOffset` stay 0, so the build starts at the start of each buffer. The test reads all five.

@details Need a reminder? std::to_string
`std::to_string(42u)` (`<string>`) gives the text `"42"`. `+` joins a `std::string` with another, or with a quoted
text: `"row " + std::to_string(3u)` is `"row 3"`.
@end

@details Deeper: the opaque flag, and the specification's own rules
Opaque geometry lets a ray skip any-hit shaders; left unmarked, every hit on it runs one when its hit group has one
([Lesson 121](lesson:121)), which is correct and slower. This lesson's ray query treats every hit as opaque, so only
the opaque test reads the flag. Of the six questions, the two zero addresses are the specification's rules: each
"must be a valid VkDeviceAddress" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03804` for the vertices,
`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03806` for the indices of an indexed mesh). The specification also
allows `VK_INDEX_TYPE_NONE_KHR`, triangles without indices
(`VUID-VkAccelerationStructureGeometryTrianglesDataKHR-indexType-03798`), which this indexed mesh is not. The first two
questions are about the description's own counts, `vertexCount` and `indexCount`, which Vulkan's triangles data does
not have.
@end

**Write** `DescribeTriangles` and `ValidateTriangles`, the first two functions of `AccelerationInputs.cpp`.

@nudge
Which fields of the triangles data mean exactly what the mesh's fields of the same names mean? Which two are worked
out, not copied?

@nudge
A mesh with three faults: at which point may `ValidateTriangles` return?

@mine

@seen Seven pass now, the tests of `DescribeTriangles` and `ValidateTriangles`. The other nine wait for Steps 9 and
10.

## Step 9 · The instances {think sim=9} `VkTransformMatrixKHR ToTransformMatrix(const std::array<float, 16>& columnMajor);   std::optional<VkAccelerationStructureInstanceKHR> MakeInstance(const AsInstanceDesc& desc);`

`ToTransformMatrix` turns a 4 by 4 matrix stored column by column into the 3 by 4 row-major `VkTransformMatrixKHR` an
[[instance]] record holds. `MakeInstance` packs an `AsInstanceDesc` into one `VkAccelerationStructureInstanceKHR`, the
record a top-level build reads for each [[instance]], or gives nothing when a value does not fit its field or there
is no BLAS to point at.

Stored column by column, element (r, c), in row r and column c, is float c × 4 + r: the four floats of column 0 come
first. The record's `matrix[r][c]` is row r, column c, for rows 0 to 2 only: an affine matrix's fourth row is always
(0, 0, 0, 1). Step 3's figure has both orders.

Beside Step 1's three things, the record holds three more. The **mask** says which rays may hit the [[instance]]: a
ray carries a cull mask and hits only an [[instance]] whose mask shares a bit with it ([Lesson 115](lesson:115#step-3),
Step 3). The **binding-table offset** picks the shaders a ray tracing pipeline runs for a hit on the [[instance]]
(Lessons 123 and 124). The **flags** switch behaviour per [[instance]]: the tests' one,
`VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR`, "disables face culling for this instance".

A **bitfield** is a struct member given its own width in bits. The record's custom index and its binding-table offset
are 24 bits each, its mask and flags 8 bits each (Step 5's figure). A value too large for a bitfield is stored
without a word, as its low bits: 16,777,218 (2^24 + 2) in a 24-bit field becomes 2. The turn of 90 degrees about z
from the tests:

```
std::array<float, 16> turn = {0, 1, 0, 0,  -1, 0, 0, 0,  0, 0, 1, 0,  5, 6, 7, 1};
// column by column: a turn of 90 degrees about z, then a move to (5, 6, 7)
VkTransformMatrixKHR t = ToTransformMatrix(turn);   // t.matrix: rows (0, -1, 0, 5), (1, 0, 0, 6), (0, 0, 1, 7)
AsInstanceDesc d;                                   // d: mask 0xFF, everything else 0
d.transform = turn; d.customIndex = 42u; d.blas = 0xABC00u;   // d: the turn, custom index 42, a BLAS at 0xABC00
std::optional<VkAccelerationStructureInstanceKHR> i = MakeInstance(d);
// i holds a record: transform t, instanceCustomIndex 42, mask 0xFF, offset 0, flags 0,
//     accelerationStructureReference 0xABC00
d.customIndex = 1u << 24;   // d: custom index 16,777,216, one past the largest 24-bit value
i = MakeInstance(d);        // i: empty
```

**The contract.** `ToTransformMatrix` gives `matrix[r][c]` = `columnMajor[c * 4 + r]` for rows 0 to 2 and columns 0
to 3. `MakeInstance` gives nothing for a BLAS address of 0, a custom index or offset of 2^24 or more, or flags above
`0xFF`. Otherwise, a value-initialised record with the converted transform, the custom index, mask, offset and flags
as given, and the BLAS address as `accelerationStructureReference`.

Further cases, each a test's, `d` with a BLAS at `0x1000`:

| `d` | `MakeInstance(d)` |
|---|---|
| custom index 16,777,215 (2^24 - 1) | a record holding 16,777,215 |
| offset 16,777,216; then 16,777,215 | nothing; then a record holding 16,777,215 |
| flags `0x100`; then `0xFF` | nothing; then a record holding `0xFF` |
| BLAS address 0 | nothing |
| mask `0x0F`, offset 3, flags `VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR` | a record holding each |

@details Deeper: the offset, and a BLAS address of 0
The specification calls the offset "a 24-bit offset used in calculating the hit shader binding table index". A ray
query, as here, has no shader binding table, so nothing reads the offset (checked only by reading). The specification
allows a BLAS address of 0: such an [[instance]] is inactive, and "An inactive object is considered invisible to all
rays" (`renders/spec-quotes.txt`). The framework refuses it, because a 0 here is far more often a BLAS never built
than a choice, and the object would vanish without a word.
@end

@byhand
Q: The trace's `turn`, its first twelve floats copied in order. Row 0?
A: (0, 1, 0, 0), where (0, -1, 0, 5) is right: column 0 of the rotation, so the turn goes the other way, and the move, floats 12 to 14, is never read. Step 3's arrows at the centre. "The transform keeps its translation", "The transform turns the right way", the [[instance]] test and the GPU test fail (`renders/mutations.out`, "transform: twelve copied").
Q: The check `customIndex > (1u << 24)`. What does the trace's last call give?
A: A record whose `instanceCustomIndex` holds 0: 16,777,216 passes the check, and the field keeps its low 24 bits, as Step 5's third arrow did. "A custom index or offset that does not fit in 24 bits is refused" fails ("instance: index > 2^24").
Q: No check of the flags. The third row's `0x100`?
A: A record whose `flags` hold 0: the flag above the 8 bits is dropped. "Flags that do not fit in 8 bits are refused" fails ("instance: flags unchecked").
Q: Does cl warn when a `uint32_t` is stored in one of these bitfields?
A: No: cl (MSVC 19.51) prints nothing at /W3, TestEngine.bat's level, nor at /W4 (`renders/clwarnings.out`). Only `MakeInstance`'s checks stop a value too large.
Q: Why does the mask need no check?
A: `AsInstanceDesc` holds it as a `uint8_t`, and every value of that fits in 8 bits.

@details Need a reminder? std::optional
`std::optional<T>` (`<optional>`) is either empty or holds one `T`. `std::nullopt` stands for an empty one, so returning
it gives nothing; returning a `T` gives one that holds it. `if (x)` asks whether it holds one, and `x->field` reads the
`T`'s field.
@end

**Write** `ToTransformMatrix` and `MakeInstance`.

@nudge
Stored column by column, which float holds row r, column c? Where is the move?

@nudge
Which values cannot fit their fields, and what must `MakeInstance` do before it stores any field?

@mine

@seen Thirteen pass now. Three wait for `AlignUp`: its own two tests, and the GPU test.

## Step 10 · AlignUp {quick sim=10} `constexpr VkDeviceSize AlignUp(VkDeviceSize value, VkDeviceSize alignment) noexcept;`

`AlignUp` rounds a value up to the next multiple of an alignment, and leaves a multiple unchanged. It is how a build's
scratch address becomes a multiple of `minAccelerationStructureScratchOffsetAlignment`, 8 on this GPU (Step 5). The
alignment is a power of two: the specification says of this limit, "The value must be a power of two."

```
VkDeviceSize a = AlignUp(1u, 128u);     // a: 128, the next multiple of 128
VkDeviceSize b = AlignUp(128u, 128u);   // b: 128: a multiple stays
VkDeviceSize c = AlignUp(129u, 128u);   // c: 256
```

**The contract.** `AlignUp(value, alignment)` is the smallest multiple of `alignment` at or above `value`, for an
`alignment` that is a power of two, worked in 64 bits throughout.

| The call | What comes out |
|---|---|
| `AlignUp(0u, 128u)` | 0 |
| `AlignUp(1000u, 8u)`, `AlignUp(1001u, 8u)` | 1000, 1008 |
| `AlignUp(5u, 1u)` | 5 |
| `AlignUp(300u, 256u)` | 512 |
| `AlignUp(0x10000000001ull, 0x100u)` | `0x10000000100`: an address above 4 GiB, kept whole |

@byhand
Q: A version that adds the alignment, not the alignment less one. `b`?
A: 256, where 128 is right: a multiple [[moves]] on to the next. "Scratch is aligned up, not down, and exact multiples stay", "AlignUp gives the same answer wherever it is evaluated" and the GPU test fail ("header: AlignUp one too far", `renders/mutations.out`).
Q: A mask made in 32 bits, `~uint32_t(alignment - 1u)`. The last row?
A: `0x100`: the 32-bit mask, widened to 64 bits, has zeros in its top 32 bits, so the address loses them. "AlignUp gives the same answer wherever it is evaluated" fails, and so does the GPU test ("header: AlignUp 32-bit mask").
Q: The definition without `constexpr`, or without `noexcept`?
A: cl (MSVC 19.51) refuses each: `error C2475: 'FRG::RayTracing::AlignUp': redefinition; 'constexpr' specifier mismatch`, and `error C2382: 'FRG::RayTracing::AlignUp': redefinition; different exception specifications`. {os|Nothing of the lesson builds until it is fixed|GCC refuses the first too, and nothing of the lesson builds until it is fixed. The second it builds, with a warning (clang refuses it)} ("header: AlignUp not constexpr (does not build)").

**Also required.** `AlignUp` goes in the header, below `YOUR IMPLEMENTATION GOES HERE` and inside the namespace, not
in the `.cpp`: a `constexpr` function's body must be visible wherever it is used, as a template's is. The definition
says `constexpr` and `noexcept`, as the declaration does.

@details Need a reminder? & and ~
`a & b` keeps the bits that are set in both: `0b1101 & 0b0110` is `0b0100`. `~m` flips every bit of `m`, across the
whole width of its type: `~` of the 8-bit `0b0000'1111` is `0b1111'0000`.
@end

@details Deeper: why the scratch buffer is one alignment larger
Rounded up, the start [[moves]] by up to the alignment less one, so a scratch buffer of exactly the size the device
asked for would be written past its end. The GPU test makes its scratch buffer that size plus the alignment, and
requires the aligned address to be less than one alignment past the buffer's start; [Lesson 118](lesson:118)'s `Build`
does the same.
@end

**Write** `AlignUp`.

@mine

@seen All 16 pass, the GPU test among them: the arrow built and traced on this GPU, each [[instance]] where its
transform puts it. The lines under the count are the framework's log from that test.

# Run the tests

## Step 11 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 114
TestEngine.bat 114 upto
```

@tests
maxVertex is the vertex count minus one | 3 for four vertices, and 0, not a wrapped 0 - 1, for none
primitiveCount counts triangles, not indices | indexCount / 3: 2 for six indices, 3 for nine
The geometry says what it is and where its data lives | every field copied from the mesh, the rest left zero
An opaque mesh is marked opaque | the opaque flag exactly when the mesh says so
Meshes that cannot be triangles are reported | each rule alone gives its own sentence
Every problem is said, in the header's order | six faults at once give six sentences, in order
A stride is checked only for the format whose size is known | a stride of 8 for two floats, and 16-bit indices, are fine
The transform keeps its translation | the fourth column is the move, floats 12 to 14
The transform turns the right way | every element (r, c) from float c * 4 + r
An [[instance]] packs its fields and points at its BLAS | the index, mask, offset, flags, transform and [[reference]]
A custom index or offset that does not fit in 24 bits is refused | 2^24 refused, 2^24 - 1 kept, for both fields
Flags that do not fit in 8 bits are refused | 0x100 refused, 0xFF kept
An [[instance]] without a BLAS is refused | a BLAS address of 0 gives nothing
Scratch is aligned up, not down, and exact multiples stay | AlignUp on values below, at and above a multiple
AlignUp gives the same answer wherever it is evaluated | 64-bit addresses kept whole, multiples unchanged
On the GPU: the arrow placed three times, each copy where its transform puts it | the inputs checked, built, and traced: six pixels where they must be

**Done when** all 16 pass, and `TestEngine.bat 114 upto` passes too. The GPU test needs a GPU with ray queries; on one
without, it is skipped, and says why (not run here: lavapipe offers ray queries).

@details Deeper: how the tests themselves were tested
38 wrong versions of the [[reference]] engine's code for this lesson, each one mistake against a rule of Steps 8 to
10, were run through `TestEngine.bat 114` (`renders/mutations.py`, `renders/mutations.out`). 37 fail at least one
test; two of them, either `sType` left out, also crash the GPU test, as Step 8's By hand says. The 38th, `AlignUp`
defined without `constexpr`, does not build. Four of the 38 change `AlignUp` in the header. The output's first line,
"unchanged", 16 of 16, is the control: the engine with no mistake.
@end

@box At work
A renderer builds a BLAS once for each mesh and a TLAS every frame from the visible objects, with the custom index
naming the object, so the ray's hit leads back to its material. The transforms come from the same column-major
matrices the rasterised passes use, through one conversion like this one, written once and tested, since a transposed
matrix looks like a scene merely arranged differently.
@end

# Where this shows up next

- [Lesson 115](lesson:115), BLAS and TLAS: its App A uses `DescribeTriangles`, `ValidateTriangles`, `AlignUp`, and
  `MakeInstance` with transforms kept column by column; its App B uses the custom index that `MakeInstance` packs and
  checks.
- [Lesson 118](lesson:118) builds a BLAS from `DescribeTriangles`' geometry and a TLAS from `MakeInstance`'s records,
  in one call each, with your `AlignUp` for the scratch address.
