lesson: 114
title: Acceleration structure basics
emoji: 🎯
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 113, about ten minutes. A colleague's test of an alignment rule passes on a check that has lost
that rule. Before you open a hint, say how many rules the colleague's copy breaks.

@fixit 113a

# Before you start

@outcome
The inputs of the course's first ray tracing builds, filled in as the specification defines them: an indexed triangle
mesh described for a bottom-level acceleration structure, [[instance]] records for a top-level one, and the scratch
address each build needs. Measured first, on the course's GPU: an arrow-shaped mesh, three [[instances]] of it and one ray
per pixel, built right, then with five kinds of mistake in six cases, the last of them once more with the call
stopped. Then `AccelerationInputs.cpp`, and one function in the
header.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then three steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two levels {background}

A ray is tested against triangles through an **acceleration structure**, a tree the GPU builds over them so that a ray
visits only the few it might hit. There are two levels. A **bottom-level** structure, a BLAS, holds geometry: here one
mesh, an arrow. A **top-level** structure, a TLAS, holds **[[instances]]**: each one a BLAS's address, a transform that
places it, and a **custom index** the ray reports when it hits that [[instance]]. One BLAS can appear many times.

@figure levels

The builds read their inputs from structures with many fields, and most wrong values are not errors: they build
something, not what was meant. This lesson's functions fill those fields. A shader then asks what a ray hits with a
**ray query**, from a compute shader. That takes three device extensions, and the course's GPU offers all three:
`VK_KHR_acceleration_structure`, `VK_KHR_ray_query`, and `VK_KHR_deferred_host_operations`, which the first one
requires.

@figure mesh

## Step 2 · Measured: the arrow, three instances {background}

The arrow in a BLAS; three [[instances]] of it, custom indices 0, 1 and 2, each a turn about z then a move: 0 degrees to
(-0.45, 0.45), 90 degrees to (0.45, 0.40), 225 degrees to (0, -0.45). One ray per pixel of a 64 by 64 picture, straight
down the z axis, each pixel coloured by the [[instance]] it hits, red 0, green 1, blue 2 (the maintainer's measurement,
`renders/measure114.cpp` run by `renders/make.sh`; everything it printed is below). The course's GPU is lavapipe
(llvmpipe), Mesa's software GPU, reporting Vulkan 1.4.318: every measurement of this lesson is from it, and none was
tried on a hardware GPU. The measurement listens to the validation layer,
version 1.4.357, for errors only, and in cases 1 to 7 lets every call go on to the driver, even one the layer reports,
so each of them shows what the driver made of it:

@terminal renders/make.out 1-8

@image 114-right.png The trace as the inputs are filled here, four times as large: each arrow where its transform puts it, the second pointing up.

The device asked for 320 bytes for the BLAS and 544 for the TLAS, and 41,368 and 41,440 bytes of scratch: memory each
build works in and leaves. The scratch address must be a multiple of 8 on this GPU. Each [[instance]] is where its
transform places it, and nothing is at the centre.

## Step 3 · Measured: the transform copied as it lies {background}

A transform is usually kept as a 4 by 4 matrix, column by column, as GLSL and most maths libraries keep it. The
[[instance]] record wants a 3 by 4 "row-major affine transformation matrix" (the specification's words). Copying the first
twelve floats across:

@terminal renders/make.out 9-14

@image 114-copied.png The same scene with each transform's first twelve floats copied: all three arrows at the centre, the second and third turned the wrong way.

@figure matrix

Copied, the rotation is transposed, so each turned [[instance]] turns the other way (the first, turned 0 degrees, keeps
its direction), and the translation, which column by column is floats 12 to 14, is never read: all three arrows at the
centre, overlapping, 273 pixels hit where 375 were. The validation layer (1.4.357) reported no error: every float was a
valid float.

## Step 4 · Measured: the counts one step off {background}

The specification as of 1.3.275, the oldest revision the course checks against: `maxVertex` "is the highest index of a vertex that will be addressed
by a build command using this structure", and `primitiveCount`, for triangles, "is the number of triangles to be
built". (Later versions define `maxVertex` as "the number of vertices in vertexData minus one", as 1.4.357's
specification does; for a mesh that uses its last vertex the two are the same number.) With the
arrow's 7 vertices, the largest index 6, and 9 indices: 6 and 3. Each changed:

@terminal renders/make.out 15-33

The index count as `primitiveCount` builds three times the triangles, from 27 indices where the mesh has 9: here the
index buffer was padded with zeros, so each of the six extra triangles was vertex 0 three times over, a triangle with
no area that no ray can hit, and nothing showed but the sizes the device asked for: 936 bytes where 320 were enough,
and 42,040 bytes of scratch where 41,368 were. Past
the end of a real index buffer, what is read is not defined. `maxVertex` 7 says vertex 7 will be addressed, and the
buffer has no vertex 7; 5 says no index above 5, and the mesh has a 6: both contradict the definition above. Neither
changed the picture here, and the layer reported no error. The definition is not a valid usage rule, and 1.3.275's registry
has none on `maxVertex` for a build like this one. The registry of 1.4.357, the SDK the course now uses, has two for an indexed build: the vertices a build
reads must number no more than `maxVertex` plus one (`VUID-VkAccelerationStructureBuildRangeInfoKHR-vertexData-10418`),
and `maxVertex` "must be greater than or equal to firstVertex plus the maximum index value found in" the index data
(`VUID-VkAccelerationStructureBuildRangeInfoKHR-maxVertex-10774`). 5 breaks both: the build reads 7 vertices, more than 5 plus one, and 5 is below the largest index, 6. The layer (1.4.357)
reported no error for either here. 7 breaks neither, only the definition. Only a test of the counts catches both.

## Step 5 · Measured: an index too large, and the scratch misaligned {background}

@terminal renders/make.out 34-54

@figure fields

The custom index is a 24-bit field: 16,777,216 is 2^24, and the field kept its low 24 bits, all zeros. The third arrow
reported itself as the first, 247 red pixels, and nothing said so. The scratch address 4 bytes past a multiple of 8 is
the one mistake here the layer (1.4.357) reports, once for each build: "For each element of pInfos, its
scratchData.deviceAddress member must be a multiple of
VkPhysicalDeviceAccelerationStructurePropertiesKHR::minAccelerationStructureScratchOffsetAlignment"
(`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03710`). In case 7 the measurement let the builds go on, and the
picture is still right on this software GPU; it was not tried on a hardware one. Case 8 is the same mistake with the
messenger returning `VK_TRUE`, as the tests' messenger does, so the layer stops each call it reports: the same two
reports, one for each build, and neither build ran. The trace then read structures that were never built: what a ray
finds there is not defined; here, nothing, not one pixel of the 4,096. The specification allows that alignment to be as large as 256, so a scratch address that happens to
work here may not elsewhere.

## Step 6 · What the framework decides {background}

- **The geometry**: the mesh's format, addresses, stride and index type copied; `maxVertex` the vertex count minus one,
  0 for a mesh with none; `primitiveCount` the index count over three; opaque when the mesh says so.
- **Its check**: every rule broken, one sentence each, in a fixed order: no vertices, an index count that is not a
  multiple of three, a stride shorter than a 12-byte position, a zero vertex address, a zero index address, an index
  type other than 16 or 32 bits. The first two are about the description's own counts, `vertexCount` and `indexCount`,
  which Vulkan's triangles data does not have. The two zero addresses are the specification's rules: each "must be a
  valid VkDeviceAddress" (`VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03804` for the vertices,
  `VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03806` for the indices of an indexed mesh). The stride and the
  index-type rules are the framework's own, not the specification's. The stride: the specification (1.3.275 and
  1.4.357 alike) asks that it be "a multiple of the size in bytes of the smallest component of vertexFormat" (`VUID-VkAccelerationStructureGeometryTrianglesDataKHR-vertexStride-03735`),
  so a stride of 8 is valid Vulkan, its vertices overlapping, and the framework refuses it; a stride of 14 breaks that
  rule, and the framework does not check it: measured, `ValidateTriangles` reports nothing for 14 (nor for 12 or 16). The index
  type: the specification also allows `VK_INDEX_TYPE_NONE_KHR`, triangles without indices
  (`VUID-VkAccelerationStructureGeometryTrianglesDataKHR-indexType-03798`), which this indexed mesh is not.
- **The [[instances]]**: the transform converted, never copied; a value too large for its field refused, not cut: a
  custom index or offset of 2^24 or more, and flags above 0xFF. And a BLAS address of 0 refused: the specification
  allows it, as an inactive [[instance]] that no ray hits, but here a 0 is far more often a BLAS never built than a
  choice.
- **The scratch**: `AlignUp`, a multiple of the alignment at or above the address. It is `constexpr`, so its body is
  in the header.

# Part 2 · Where the code goes

## Step 7 · One file, and one function in the header {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/RayTracing/AccelerationInputs.cpp` (new) | the geometry and its check; the transform and the [[instance]] | 8, 9 |
| `frg/include/RayTracing/AccelerationInputs.hpp` (given) | `AlignUp`, at `YOUR IMPLEMENTATION GOES HERE` | 10 |

`AccelerationInputs.hpp` is given, with `TriangleMeshDesc`, `BlasGeometry`, `AsInstanceDesc` and the sentences
`ValidateTriangles` gives. Everything in it is in the RayTracing module's namespace, `FRG::RayTracing`, so the `.cpp`
puts its definitions inside `namespace FRG::RayTracing`, after its `#include` lines (`frg/src/README.md` shows the
shape). It uses nothing from another module, so it needs no `using namespace` line. Run `TestEngine.bat 114` (Linux: `./TestEngine.sh 114`) before writing anything. All 16
tests wait:

@terminal sim/step-0.txt 3-52

# Part 3 · Build it

## Step 8 · The geometry {think} `BlasGeometry DescribeTriangles(const TriangleMeshDesc& mesh);   std::vector<std::string> ValidateTriangles(const TriangleMeshDesc& mesh);`

@job
`DescribeTriangles` turns a `TriangleMeshDesc`, a mesh already in device memory, into the `BlasGeometry` one
bottom-level build reads: the geometry, which says "triangles" and where the vertices and the indices are, and the build
range, which says how many triangles to build. `ValidateTriangles` checks the six rules the framework keeps for an
indexed triangle mesh and says each one broken, one sentence each, and returns an empty list for a mesh that breaks none. Both go in the
new `AccelerationInputs.cpp`. Neither calls Vulkan, and neither can fail.

@idea
1. **Say what each structure is.** A driver is handed bytes, and learns what they are from their `sType`: the geometry
   says it is a geometry structure, holding triangles (`geometryType`), and the triangles data
   inside it carries an `sType` of its own. Leave one out, and the driver does not know what it was given.
2. **Start the triangles data from zero.** The fields this function does not set must be zero: `pNext`, and above all
   `transformData`, an address the build would read a transform from, [[moving]] every triangle by it. `BlasGeometry`
   already starts all zero (the header gives its members `{}`); zeroing the triangles data again, before setting its
   fields, keeps that true whatever the structure around it holds.
3. **Copy what means the same.** The mesh's vertex format, vertex address, stride, index type and index address mean
   exactly what Vulkan's fields of those names mean, so they are copied as they are. The addresses go in the
   `deviceAddress` member of each address union.
4. **The two counts, each one step from the number in your hand.** `maxVertex` is the highest vertex index, so the
   vertex count less one; and a mesh with no vertices gives 0, because 0 less one in unsigned arithmetic is
   4,294,967,295, a promise of four billion vertices. `primitiveCount` counts triangles, so the index count over three.
   Step 4 measured both mistakes, and neither drew an error from the validation layer. The figure has both, for the arrow. The rest
   of the range stays 0: the build starts at the start of the data the addresses point at.
5. **Opaque when the mesh says so.** Opaque geometry lets a ray skip any-hit shaders; left unmarked, every hit on it runs
   one when its hit group has one ([Lesson 121](lesson:121)), which is correct and slower.
6. **The check: six separate questions.** `ValidateTriangles` asks them in the header's order, and each one that finds a fault
   adds its own sentence, with its number in it, written by `std::to_string`. It never stops at the first, so a
   mesh with three faults hears about all three at once, and they are fixed at once.
7. **The stride question knows one size.** A vertex of `VK_FORMAT_R32G32B32_SFLOAT` is 12 bytes, so for that format a
   stride shorter than 12 makes vertices overlap; 12 itself is right. For any other format the size is not known here,
   and the stride is not judged. This is the framework's own rule, not Vulkan's (Step 6): Vulkan's rule allows a stride of
   8 and forbids one of 14, which this check lets through (`renders/stride14.out`).

@figure mesh

@plan
1. In `AccelerationInputs.cpp`, `DescribeTriangles`: make a `BlasGeometry`.
2. Set its geometry's structure type to `VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR`, its geometry type to
   `VK_GEOMETRY_TYPE_TRIANGLES_KHR`, and its flags to `VK_GEOMETRY_OPAQUE_BIT_KHR` when the mesh is opaque, `0u` when
   it is not.
3. Take the triangles data inside the geometry's union, value-initialise it, and set its structure type to
   `VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR`.
4. Copy into it the mesh's vertex format, vertex address, vertex stride, index type and index address.
5. Set its `maxVertex` to the mesh's vertex count less one, or to `0u` when the mesh has no vertices.
6. Set the range's `primitiveCount` to the mesh's index count divided by three. Leave the rest of the range as it is,
   zero. Return the geometry.
7. `ValidateTriangles`: start an empty list of sentences. Ask, in this order, and ask every one: has the mesh no
   vertices? Is its index count not a multiple of three? Is its format `VK_FORMAT_R32G32B32_SFLOAT` and its stride below
   `12u`? Is its vertex address zero? Is its index address zero? Is its index type neither `VK_INDEX_TYPE_UINT16` nor
   `VK_INDEX_TYPE_UINT32`?
8. For each "yes", add that rule's sentence, as the rules below word it, with the index count or the stride written
   into it. Return the list.

@rules
the geometry's `sType` is `VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR` and its `geometryType` `VK_GEOMETRY_TYPE_TRIANGLES_KHR`; the triangles data's `sType` is `VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR` | the specification requires each `sType` (`VUID-VkAccelerationStructureGeometryKHR-sType-sType`, `VUID-VkAccelerationStructureGeometryTrianglesDataKHR-sType-sType`): the driver tells structures apart by it. The test reads all three. Either `sType` left out fails that test, and then crashes the GPU test (`renders/mutations.out`, "geometry: no sType", "triangles: no sType"; each run's whole output in `renders/kept_geometry_no_stype.out` and `renders/kept_triangles_no_stype.out`). The validation layer, version 1.4.357, reports the missing `sType` when the GPU test asks `vkGetAccelerationStructureBuildSizesKHR` for the sizes; the tests stop every call the layer reports, so the sizes stay 0; the test's next request is a buffer of 0 bytes, which fails the framework's assertion, and that aborts the run (SIGABRT).
the triangles data's `pNext` and `transformData` are zero | a stray transform address would be read as a transform. The test checks that both are zero, and a transform address set to the vertex address is caught ("triangles: stray transform address"). That you zero the triangles data again yourself is checked only by reading it: `BlasGeometry` already starts all zero, so no test can tell.
the vertex format, the vertex address, the stride, the index type and the index address are copied from the mesh | the test gives each a value other than its default (a four-float format, a stride of 16, 16-bit indices) and reads each back. A fixed format, stride or index type is caught ("triangles: format fixed", "triangles: stride fixed", "triangles: index type fixed"), and so are the two addresses swapped, by the GPU test too ("triangles: addresses swapped").
`maxVertex` is the vertex count less one, and 0 when the vertex count is 0 | the header's "What must hold": the highest index a build addresses (1.3.275), and the number of vertices minus one (later versions). The test expects 3 for four vertices and 0 for none, and the GPU test requires 6 for the arrow before it builds. The count itself is caught ("maxVertex: the count"), and so is a count of 0 wrapped to 4,294,967,295 ("maxVertex: no vertices wraps").
`primitiveCount` is the index count over three | the specification (Step 4): "the number of triangles to be built". The test expects 2 for six indices and 3 for nine; the index count itself is caught, by that test and the GPU test ("primitiveCount: the index count").
`flags` is `VK_GEOMETRY_OPAQUE_BIT_KHR` exactly when the mesh is opaque, and 0 otherwise | the header: "An opaque mesh has VK_GEOMETRY_OPAQUE_BIT_KHR". This lesson's trace is a ray query that treats every hit as opaque, so only the opaque test reads this flag; it tries both ways, and catches the flag never set and always set ("opaque: never", "opaque: always").
the range's `primitiveOffset`, `firstVertex` and `transformOffset` stay 0 | the header: "The range's offsets and firstVertex are 0". The test checks all three; a `firstVertex` of 1 is caught ("range: firstVertex 1").
`ValidateTriangles` asks six questions, in this order, and adds the sentence of each one broken: no vertices, "the mesh has no vertices"; an index count that is not a multiple of three, "the index count 7 is not a multiple of three"; a stride shorter than 12 for `VK_FORMAT_R32G32B32_SFLOAT`, "the stride 8 is shorter than one vertex, 12 bytes"; a vertex address of 0, "the vertex address is zero"; an index address of 0, "the index address is zero"; an index type other than 16 or 32 bits, "the index type is neither VK_INDEX_TYPE_UINT16 nor VK_INDEX_TYPE_UINT32" | the header gives the six sentences in this order, and the test compares whole lists: each fault alone gives exactly its sentence, with the number in it, and a right mesh gives none. A rule left out is caught ("validate: no-vertex rule lost", "validate: vertex address unchecked", "validate: index type unchecked"), and so are one sentence for both addresses ("validate: one address message") and a check that lets through an index count two over a multiple of three, such as 5 ("validate: remainder 1 only").
every question is asked, whatever the ones before found | the header: "Every way" the mesh "cannot describe indexed triangles". The test gives one mesh with all six faults and expects all six sentences, in the order above; skipping a question once an earlier one has found a fault is caught ("validate: first problem only").
the stride is compared with 12 only for `VK_FORMAT_R32G32B32_SFLOAT`, and only "shorter than": 12 itself is right | the header: "other formats' strides are not checked". The test gives an `R32G32_SFLOAT` mesh a stride of 8 and expects nothing. Checking every format is caught ("validate: stride for every format"), and so is refusing 12 ("validate: stride <=").
16-bit and 32-bit indices are both accepted; any other index type is refused | the header's last sentence, and its note that this mesh is indexed. The test expects nothing for `VK_INDEX_TYPE_UINT16`, and the sentence for `VK_INDEX_TYPE_NONE_KHR` and for `VK_INDEX_TYPE_UINT8_EXT`. Refusing 16-bit indices is caught ("validate: 16-bit refused"). The specification allows `NONE_KHR`, triangles without indices (`VUID-VkAccelerationStructureGeometryTrianglesDataKHR-indexType-03798`), which this indexed mesh is not.

@checks

@hint
The triangles data is `g.geometry.geometry.triangles`: the middle `geometry` is a union that holds `triangles`,
`instances` or `aabbs`. Each address goes in the `deviceAddress` member of its address union. `flags` is a
`VkGeometryFlagsKHR`, and `VK_GEOMETRY_OPAQUE_BIT_KHR` an enumerator: g++ with `-Wextra` warns about a `?:` that mixes
the enumerator with `0u` (g++ 13.3.0, `renders/warnings.out`), so convert both sides to `VkGeometryFlagsKHR`. `std::to_string` writes the
numbers in the sentences.

@pseudo
DescribeTriangles(mesh):
    g = a BlasGeometry, all zero
    g.geometry: sType GEOMETRY_KHR, geometryType TRIANGLES_KHR,
                flags = OPAQUE if mesh.opaque, else 0
    t = g.geometry.geometry.triangles, value-initialised again,
        sType GEOMETRY_TRIANGLES_DATA_KHR
    t.vertexFormat = mesh.vertexFormat
    t.vertexData.deviceAddress = mesh.vertexAddress
    t.vertexStride = mesh.vertexStride
    t.maxVertex = 0 if vertexCount is 0, else vertexCount - 1
    t.indexType = mesh.indexType
    t.indexData.deviceAddress = mesh.indexAddress
    g.range.primitiveCount = indexCount / 3      (the rest stays 0)
    return g

ValidateTriangles(mesh):
    problems = an empty list;  then each of these, when true,
    adds its sentence (N is the number, through std::to_string):
        vertexCount == 0:
            "the mesh has no vertices"
        indexCount % 3 != 0:
            "the index count N is not a multiple of three"
        format R32G32B32_SFLOAT and stride < 12:
            "the stride N is shorter than one vertex, 12 bytes"
        vertexAddress == 0:
            "the vertex address is zero"
        indexAddress == 0:
            "the index address is zero"
        indexType neither UINT16 nor UINT32:  (one string, unbroken)
            "the index type is neither VK_INDEX_TYPE_UINT16 nor
             VK_INDEX_TYPE_UINT32"
    return problems

@mine

@seen

## Step 9 · The instances {think} `VkTransformMatrixKHR ToTransformMatrix(const std::array<float, 16>& columnMajor);   std::optional<VkAccelerationStructureInstanceKHR> MakeInstance(const AsInstanceDesc& desc);`

@job
`ToTransformMatrix` turns a 4 by 4 matrix stored column by column, as GLSL and most maths libraries keep it, into the
3 by 4 row-major `VkTransformMatrixKHR` an [[instance]] record holds. `MakeInstance` packs an `AsInstanceDesc` into one
`VkAccelerationStructureInstanceKHR`, the record a top-level build reads for each [[instance]], or returns nothing
(`std::nullopt`) when a value does not fit its field or there is no BLAS to point at. Same file; no Vulkan call.

@idea
1. **Where element (r, c) lives.** Stored column by column, the element in row r and column c sits at float c times 4
   plus r: the four floats of column 0 first, then column 1's. The record wants rows. So the conversion is that index
   formula, worked for each of the 3 rows and 4 columns, not a copy: copied as it lies (Step 3), the rotation came out
   transposed, the second and third [[instances]] turned the other way. The first figure has both orders.
2. **The translation is the fourth column.** Column by column, the move is floats 12 to 14, and the formula at column 3
   reaches them. A copy of the first twelve floats never reads them, which is why Step 3's arrows all sat at the centre.
3. **The fourth row has no place.** An affine matrix's fourth row is (0, 0, 0, 1), and the 3 by 4 matrix does not keep
   it: rows 0 to 2 are all there is to fill.
4. **Check every value before packing any.** The record packs its fields as C bitfields (the second figure): the custom
   index and the binding-table offset are 24 bits each, the mask and the flags 8 bits each. C++ keeps the low bits of a
   value too large for its field, without a word: in Step 5, 16,777,216 (2^24) became 0, and the third arrow reported
   itself as the first. So `MakeInstance` checks the custom index, the offset and the flags first, and refusing, with
   `std::nullopt`, is the only way the caller hears. The mask needs no check: `AsInstanceDesc` holds it as a `uint8_t`,
   and every value of that fits in 8 bits.
5. **No BLAS, no [[instance]].** The specification calls an [[instance]] whose BLAS reference is 0 inactive: no ray hits
   it. Allowed, it would make an object vanish without a word when its BLAS was never built or its address never asked
   for, so the framework refuses it (Step 6); a renderer that wants inactive [[instances]] would need a way
   of its own to say so; the framework has none.
6. **Then pack.** A value-initialised record; its transform from `ToTransformMatrix`, the first function of this step,
   which gives the 3 by 4 rows; the custom index, mask, offset and flags as they are; and the BLAS's device address as
   the record's reference.

@figure matrix

@figure fields

@plan
1. `ToTransformMatrix`: start a zeroed `VkTransformMatrixKHR`.
2. For each row from `0` to `2`, and each column from `0` to `3`: set the matrix's element at that row and column to
   the float of the column-major array at the column times four, plus the row. Return the matrix.
3. `MakeInstance`: return `std::nullopt` when the description's BLAS address is zero, when its custom index or its
   binding-table offset is `16777216u` (2^24) or more, or when its flags are above `0xFF`.
4. Otherwise value-initialise a `VkAccelerationStructureInstanceKHR`, and set its transform to what `ToTransformMatrix()`
   gives for the description's transform.
5. Copy the description's custom index, mask, binding-table offset and flags into `instanceCustomIndex`, `mask`,
   `instanceShaderBindingTableRecordOffset` and `flags`.
6. Set `accelerationStructureReference` to the description's BLAS address. Return the record.

@rules
`matrix[r][c]` is `columnMajor[c * 4 + r]`, for rows 0 to 2 and columns 0 to 3 | the header's own formula, for the 3 by 4 "row-major affine transformation matrix" the specification asks for. The test turns 90 degrees about z and [[moves]] to (5, 6, 7), and compares all twelve elements with the rows (0, -1, 0, 5), (1, 0, 0, 6), (0, 0, 1, 7). The first twelve floats copied in order are caught, by the transform tests, the [[instance]] test and the GPU test ("transform: twelve copied").
the translation lands in the last column: `matrix[r][3]` is `columnMajor[12 + r]` | the same formula at c = 3. The test checks 5, 6 and 7 there on their own; a loop that stops before column 3 is caught ("transform: translation lost").
`MakeInstance` returns nothing when the BLAS address is 0 | the header: refused, because a 0 here "is far more often a BLAS never built than a choice". The test gives a custom index and no BLAS, and expects nothing; accepting it is caught ("instance: no BLAS accepted").
it returns nothing when the custom index or the binding-table offset is 2^24 (16,777,216) or more | the header: both are 24-bit fields, and a bitfield keeps only the low bits (Step 5). The test refuses 2^24 for each of the two, keeps 2^24 - 1 for each, and reads the custom index back whole. Refusing only above 2^24 is caught ("instance: index > 2^24"), and so is an offset never checked ("instance: offset unchecked").
it returns nothing when the flags are above `0xFF` | the header: the flags field is 8 bits, and a flag past them would be dropped the same way. The test refuses `0x100` and keeps `0xFF`; flags never checked are caught ("instance: flags unchecked").
otherwise the record is value-initialised, then: `transform` is `ToTransformMatrix` of the description's; `instanceCustomIndex`, `mask`, `instanceShaderBindingTableRecordOffset` and `flags` are the description's; `accelerationStructureReference` is the BLAS's address | the header's description of the record. The test reads back 42, `0x0F`, 3, the cull-disable flag and `0xABC00`, and two elements of the transform, to see it was converted, not copied. The GPU test requires the reference to be the BLAS it built, and fails a pixel if a custom index or a transform is wrong. Each field left unset is caught ("instance: transform raw", "instance: mask lost", "instance: offset lost", "instance: flags lost", "instance: index lost", "instance: no reference").

@checks

@hint
`VkTransformMatrixKHR` holds `float matrix[3][4]`, row first. The record's packed fields are C bitfields:
`instanceCustomIndex` and `instanceShaderBindingTableRecordOffset` 24 bits each, `mask` and `flags` 8 bits each; storing
a `uint32_t` in one compiles without complaint at the usual warning levels, whatever its value
(g++ 13.3.0 with `-Wall -Wextra`, and MinGW's g++ 13 the same: `renders/warnings.out`; `-Wconversion` does warn; MSVC was not checked). The empty `std::optional` is `std::nullopt`.

@pseudo
ToTransformMatrix(columnMajor):
    t = a zeroed VkTransformMatrixKHR
    for each row r from 0 to 2, each column c from 0 to 3:
        t.matrix[r][c] = columnMajor[c * 4 + r]
    return t

MakeInstance(desc):
    if blas == 0, customIndex >= 2^24, sbtOffset >= 2^24,
       or flags > 0xFF:
        return nothing
    i = a zeroed VkAccelerationStructureInstanceKHR
    i.transform = ToTransformMatrix(desc.transform)
    i.instanceCustomIndex = customIndex;  i.mask = mask
    i.instanceShaderBindingTableRecordOffset = sbtOffset
    i.flags = flags;  i.accelerationStructureReference = blas
    return i

@mine

@seen

## Step 10 · AlignUp {quick} `constexpr VkDeviceSize AlignUp(VkDeviceSize value, VkDeviceSize alignment) noexcept;`

@job
`AlignUp` rounds a value up to the next multiple of an alignment, and leaves a value that is already a multiple as it
is. It is how a build's scratch address is made a multiple of the device's
`minAccelerationStructureScratchOffsetAlignment` (Step 5). It goes in the header, `AccelerationInputs.hpp`, below
`YOUR IMPLEMENTATION GOES HERE` and inside the namespace, not in the `.cpp`.

@idea
1. **The alignment is a power of two.** The specification says of this limit, "The value must be a power of two." A
   power of two less one is a mask of the bits below it (8 less one is binary 111), and a multiple of the alignment is
   a number with those low bits all zero.
2. **Add the alignment less one.** That carries any value that is not a multiple past the next multiple, and does not
   carry a multiple that far. At an alignment of 128: 1 plus 127 is 128, and 128 plus 127 is 255, still short of 256.
3. **Clear the low bits.** That rounds down to the multiple just reached: 128 stays 128, 255 becomes 128. The mask has
   to be as wide as the value, 64 bits: addresses are 64-bit numbers, and a mask made in 32 bits clears the top half of
   any address above 4 GiB.
4. **In the header, as declared.** `constexpr` lets the compiler work the value out where it is used, so the body has to
   be visible there, as a template's is; and C++ requires the definition to match the declaration, `constexpr` and
   `noexcept` included.
5. **Why the caller adds an alignment of room.** Rounded up, the start [[moves]] by up to the alignment less one, so a
   scratch buffer of exactly `buildScratchSize` bytes would be written past its end. The GPU test makes its scratch
   buffer `buildScratchSize` plus the alignment, which is why `AlignUp` must round within one alignment, never further.
   [Lesson 118](lesson:118)'s `Build` does the same.

@plan
1. In `AccelerationInputs.hpp`, below the comment that says your implementation goes here, and before the namespace
   closes, define `AlignUp`
   with the declaration's return type, name and parameters, marked `constexpr` and `noexcept` as the declaration is.
2. Add the alignment less one to the value.
3. Clear in that sum every bit that is set in the alignment less one, with a mask as wide as `VkDeviceSize`. Return what
   is left.

@rules
round up, never down | the header: the value "rounded up to a multiple of" the alignment. Step 5: the address must be a multiple of the alignment inside the scratch memory; rounded down, it would start before it. The test expects 1 to give 128 and 129 to give 256 at an alignment of 128; rounding down is caught ("header: AlignUp rounds down").
a multiple stays as it is: add the alignment less one, not the alignment | the header: "A multiple stays as it is". The tests check that 0 and 128 at an alignment of 128, 1000 at 8, 512 at 256 and 5 at 1 come back unchanged. Adding the whole alignment is caught, by those tests and by the GPU test ("header: AlignUp one too far").
the mask is as wide as the value, 64 bits | addresses are 64-bit numbers. The test aligns `0x10000000001` to `0x100` and expects `0x10000000100`; a mask made in 32 bits is caught, by that test and the GPU test ("header: AlignUp 32-bit mask").
defined in the header, `constexpr` and `noexcept`, as declared | C++ requires every declaration of a `constexpr` function to say `constexpr`, and a matching exception specification; and the body of a `constexpr` function must be visible where it is used. A definition without `constexpr` does not compile ("header: AlignUp not constexpr (does not build)").

@checks The GPU test runs on the course's GPU, and is expected to pass here; on a GPU without ray queries it is skipped, and says why. Before each build it requires the counts and addresses, the aligned scratch address and the BLAS reference to be right, so a wrong one fails there and never reaches the driver; a transform or a custom index packed wrongly shows as a pixel of the wrong [[instance]].

@hint
`VkDeviceSize` is a 64-bit unsigned integer, so `alignment - 1u` and `~` of it are 64 bits wide already, as long as
nothing converts them to a narrower type on the way. `&` clears the bits that are 0 in the mask.

@pseudo
AlignUp(value, alignment):        (in the header, below the marker)
    return (value + alignment - 1) with its low bits cleared:
           & ~(alignment - 1)

@mine

@seen

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 114)
TestEngine.bat 114
REM this lesson and every one before it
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
An [[instance]] packs its fields and points at its BLAS | the index, mask, offset, flags, transform and reference
A custom index or offset that does not fit in 24 bits is refused | 2^24 refused, 2^24 - 1 kept, for both fields
Flags that do not fit in 8 bits are refused | 0x100 refused, 0xFF kept
An [[instance]] without a BLAS is refused | a BLAS address of 0 gives nothing
Scratch is aligned up, not down, and exact multiples stay | AlignUp on values below, at and above a multiple
AlignUp gives the same answer wherever it is evaluated | 64-bit addresses kept whole, multiples unchanged
On the GPU: the arrow placed three times, each copy where its transform puts it | the inputs checked, built, and traced: six pixels where they must be

**Done when** all 16 pass, and `TestEngine.bat 114 upto` passes too. One needs a GPU with ray queries; elsewhere it is
skipped, and says why.

Of 38 small changes to the reference implementation's code for this lesson, all 38 were caught (the maintainer's
`renders/mutations.py` and `renders/mutations.out`): 35 by a failing test; two, either `sType` left out, by a failing
test and then a crash of the run in the GPU test, as Step 8's first rule says; and one, `AlignUp` defined without
`constexpr`, by the compiler, which refuses it. Four of the 38 change `AlignUp` in the header.

@box At work
A renderer builds a BLAS once for each mesh and a TLAS every frame from the visible objects, with the custom index
naming the object, so the ray's hit leads back to its material. The transforms come from the same column-major
matrices the rasterised passes use, through one conversion like this one, written once and tested, since a transposed
matrix looks like a scene that is merely arranged differently.
@end

# Where this shows up next

- [Lesson 115](lesson:115), BLAS and TLAS: its App A uses `DescribeTriangles`, `ValidateTriangles`, `AlignUp`, and
  `MakeInstance` with transforms kept column by column; its App B uses the custom index that `MakeInstance` packs and
  checks.
- [Lesson 118](lesson:118) builds a BLAS from `DescribeTriangles`' geometry and a TLAS from `MakeInstance`'s records,
  in one call each, with your `AlignUp` for the scratch address.
