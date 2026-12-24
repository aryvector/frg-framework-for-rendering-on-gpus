lesson: 88
title: The GPU scene representation
emoji: 🗄
kind: Engine
time: about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then three steps, each tested.
shape: 4

# Warm-up

One fixit from Lesson 87, about ten minutes. A colleague sizes transform feedback buffers, and a strip of 5 vertices
keeps only one of its triangles. Before you open a hint, say how many vertices a capture of that strip writes.

@fixit 87a

# Before you start

@outcome
One record an object, in a buffer, found by the object's number: the GPU scene. The CPU writes the records in C++ and a
shader reads them in GLSL, and the two languages do not place a struct's members the same way. Measured first, on the
course's GPU: where a shader puts each member, under std430 and std140, and what it reads of records C++ wrote without
the padding the shader expects. Then `GpuScene.cpp`: the [[layout]] a shader uses, how many records a buffer holds for
it, and every way a C++ struct disagrees. 16 tests, two of which need a GPU.

**Time:** about two hours. Ten minutes of warm-up, thirty-five of reading with measurements, then three steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One record an object {background}

**What it is for.** From Lesson 85 on, the GPU decides what is drawn, so it needs every object's data without the CPU
handing it over draw by draw. The data goes in a buffer, one record an object, found by the object's number: in a draw,
the first [[instance]] its command carries, which the vertex shader reads as `gl_InstanceIndex`
([Lesson 82](lesson:82#step-1), Step 1). Culling reads a record's bounds, the vertex shader its transform, a later pass
its material.

**Where it sits.** The CPU writes the records as a C++ struct. A shader reads them as a GLSL struct: an array of them in
a storage buffer's block. Each language places the members by its own rules, and nothing checks that the two agree.

Two words for where a member sits. A member's **offset** is how many bytes after the start of its struct it begins.
The **stride** of an array is how many bytes apart its elements start: element 2 of an array with a stride of 96
starts at byte 192.

**One record, by numbers.** FRG's record is `ObjectRecord`, given in `GpuScene.hpp` with the GLSL declaration it
matches:

| Member | In GLSL | Offset | In C++ |
|---|---|---|---|
| `transform` | `mat4` | 0 | `float[16]` |
| `boundsCentre` | `vec3` | 64 | `float[3]` |
| `boundsRadius` | `float` | 76 | `float` |
| `firstVertex` | `uint` | 80 | `uint32_t` |
| `vertexCount` | `uint` | 84 | `uint32_t` |
| `material` | `uint` | 88 | `uint32_t` |
| `pad0` | (none) | 92 | `uint32_t` |

The shader's stride is 96. The C++ struct is 96 bytes too, because of `pad0`, and the header checks that with a
`static_assert`, a condition the compiler checks while it builds. No later FRG lesson reads `ObjectRecord`: it is the
model of such a record.

## Step 2 · Measured: where the shader puts each member {background}

[Lesson 56](lesson:56#step-9), Step 9, gave the rules a storage buffer's block uses, std430:

- a `float` or a `uint` takes 4 bytes;
- a `vec2` takes 8 and starts on a multiple of 8;
- a `vec4` takes 16 and starts on a multiple of 16;
- a `vec3` takes 12 but starts on a multiple of 16.

Here they are measured, member by member.

A shader writes a marker, 1000 plus the member's number, into each member of element 1 of an array of a struct, and
the program finds each marker in the buffer. Element 1's first byte is the stride; each marker's byte, less that, is
the member's offset. The program is `renders/measure88.cpp`, built and run by `renders/make.py` on the course's GPU,
lavapipe (a software GPU), with the SDK's validation layer (1.4.357) on. Its own messenger lets each call go on,
and "the layer: nothing" means the layer reported no error:

@terminal renders/make.out 1-22

@figure vec3

Where C++ puts a `float[3]` on any multiple of 4, the shader started a `vec3` on a multiple of 16: after a `float`, at
16, not 4; after another `vec3`, at 16, not 12. A `float` after a `vec3` filled its fourth slot, at 12, as in C++. And
each struct was rounded up to its largest [[alignment]]: the scene record's members end at 92, and element 1 started at
96.

## Step 3 · Measured: std140 {background}

A block can declare a second set of rules, `std140`. The same structs in a block declared `std140` (cases 9 and 10
are Step 4's):

@terminal renders/make.out 23-38

Every member sat where std430 put it. Two structs differed, both of three scalars (cases 1 and 6): element 1 was at
16, not 12. `std140` rounds a struct's alignment up to 16, a `vec4`'s; `std430` leaves it at its largest member's. A
struct with a `vec3` or a `mat4` in it is 16-aligned anyway, and was the same under both.

The two types not yet measured, a `vec2` and a `vec4`, each after a `float`, under both rules:

@terminal renders/make.out 54-64

A `vec2` started at 8, a multiple of its own size, and a `vec4` at 16; C++ puts a `float[2]` or a `float[4]` after a
`float` at 4. Both structs were the same under both rules: the one with a `vec2` ends at 16, already a multiple of 16,
and the one with a `vec4` is 16-aligned anyway.

## Step 4 · Measured: records written by C++ {background}

Four records written from C++, read by a shader that takes each one's translation, radius and material, and `length()`
of the array, GLSL's count of an unsized array's elements. First with the padding that makes the C++ struct 96 bytes,
then without it, 92:

@terminal renders/make.out 39-53

@figure record

With the padding, every record was read right. Without it, object 0 was right and object 1 was read from 4 bytes on.
Its material came back as 1065353216 (0x3F800000): the 32 bits of the `float` 1.0, the first value of the next
record's transform, read as a whole number. Object 2 was 8 bytes on. And `length()` was 3: 368 bytes hold three records
of 96, so the shader's fourth element was never read. The layer reported no error in either run: nothing checks this
while the program runs. In this scene a material of 1065353216 can only be a `float`'s bits.

## Step 5 · What the framework decides {background}

@figure decides

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/GpuDriven/GpuScene.cpp` (new) | the [[layout]]; the records in a buffer; the comparison | 7 to 9 |

The file starts as `frg/src/README.md` shows: the module's `Pch.hpp` (it already has `<string>` and `<vector>`), then
its own header, `GpuDriven/GpuScene.hpp`. Its functions go inside the module's namespace, `FRG::GpuDriven`. They use
nothing from another module, so the file needs no `using namespace` line.

`GpuScene.hpp` is given, with `GlslType`, `BlockRules`, `StructMember`, `StructLayout`, `ArrayStride` and
`ObjectRecord`. Run `TestEngine.bat 88` from the `frg` folder before writing anything. All 16 tests wait:

@terminal sim/step-0.txt 4-39

# Part 3 · Build it

## Step 7 · The layout {think sim=7} `StructLayout LayoutStruct(const std::vector<GlslType>& members, BlockRules rules = BlockRules::Std430);`

`LayoutStruct` is Step 2's measurement as a calculation. It takes the members' types, in order, and the block's rules,
and gives a `StructLayout`: one `StructMember` a member, in order, each with its `offset`, `size` and `alignment`; and
the struct's own `alignment` and `size`. The size is the stride. `GlslType` has the seven types below; `BlockRules` is
`Std430` or `Std140`.

Each type's two numbers are facts of GLSL, measured in Steps 2 and 3:

| Type | Size | Alignment | Measured in |
|---|---|---|---|
| `GlslType::Float`, `GlslType::Int`, `GlslType::Uint` | 4 | 4 | case 1 |
| `Vec2` | 8 | 8 | case 11 |
| `Vec3` | 12 | 16 | cases 2 to 4 |
| `Vec4` | 16 | 16 | case 12 |
| `Mat4` | 64 | 16 | case 5 |

One new phrase: a number **rounded up** to a multiple of another is the smallest multiple at or above it. 76 rounded up
to 16 is 80; 64 rounded up to 16 stays 64.

```
StructLayout a = LayoutStruct({GlslType::Float, GlslType::Vec3});
                                         // a: members at 0 and 16; alignment 16; size 32
StructMember v = a.members[1];           // v: offset 16, size 12, alignment 16: the vec3
StructLayout b = LayoutStruct({GlslType::Uint, GlslType::Uint, GlslType::Uint});
                                         // b: members at 0, 4 and 8; alignment 4; size 12
StructLayout c = LayoutStruct({GlslType::Uint, GlslType::Uint, GlslType::Uint}, BlockRules::Std140);
                                         // c: members at 0, 4 and 8; alignment 16; size 16
```

**The contract.** Each member sits at the first multiple of its alignment at or after the end of the one before, the
first at 0. The struct's alignment is its largest member's, but at least 4 (std430) or 16 (std140); its size is where
its members end, rounded up to that alignment. Nothing can fail.

@details Need a reminder? Whole-number division
Dividing one whole number by another in C++ drops the remainder: `76 / 16` is 4, and `4 * 16` is 64. So `x / a * a` is
the largest multiple of `a` at or below `x`.
@end

Further cases, each a test's:

| Members | Rules | Offsets | Alignment | Size | Why |
|---|---|---|---|---|---|
| `Vec3, Float` | std430 | 0, 12 | 16 | 16 | the `float` fills the `vec3`'s fourth slot (case 3) |
| `Vec3, Vec3` | std430 | 0, 16 | 16 | 32 | the second `vec3` starts on a multiple of 16 (case 4) |
| `Float, Vec2` | std430 | 0, 8 | 8 | 16 | 12 rounded up to 8 (case 11) |
| `Float, Vec2` | std140 | 0, 8 | 16 | 16 | 12 rounded up to 16 (case 11) |
| `Float, Mat4` | std430 | 0, 16 | 16 | 80 | the `mat4` ends at 80, a multiple of 16 (case 5) |
| `Float, Vec4` | std430 and std140 | 0, 16 | 16 | 32 | a `vec4` starts on a multiple of 16 (case 12) |
| none | std430 | none | 4 | 0 | the starting value; 0 rounded up stays 0 |
| none | std140 | none | 16 | 0 | the same, from 16 |

GLSL does not allow a struct with no member, so no shader measured the last two rows. The header asks for them, so
that Step 8 has a size of 0 to guard against.

@byhand
Q: The scene record, `Mat4, Vec3, Float, Uint, Uint, Uint`, under std430. Where does each member go, where does the last one end, and what is the size?
A: 0, 64, 76, 80, 84 and 88: each running offset is already a multiple of its member's alignment. The last ends at 92, and 92 rounded up to the struct's alignment, 16, is 96: case 7's element 1.
Q: The same record under std140?
A: The same: 0, 64, 76, 80, 84 and 88, and a size of 96. The `mat4` and the `vec3` already make its alignment 16, std140's starting value. Case 7 under std140 put element 1 at 96 too.
Q: `Mat4, Float, Uint, Uint, Vec3`. Where does the `vec3` go?
A: At 80. The four before it end at 76, and 76 rounded up to 16 is 80. The size is 96: the `vec3` ends at 92.
Q: A version that aligns a `vec3` to 4. Where does `a`'s `vec3` go, and what is `a.size`?
A: At 4, and 16: C++'s answer, not the shader's. 4 of the 16 tests fail, the GPU test of each member's place among them (`renders/mutations.out`, "7 [[layout]]: vec3 aligned to 4").
Q: A version that never rounds the size up. What is the scene record's size?
A: 92, where its members end: Step 4's mistake, made by the calculator. 10 of the 16 tests fail ("7 [[layout]]: size not rounded").
Q: A version that starts std430's alignment at 1, not 4. Which result in this step changes?
A: Only the empty struct's alignment, 1: any member raises it to at least 4. Only the empty-struct test fails ("7 [[layout]]: std430 starts at 1").

**Write** `LayoutStruct`, the first function of `GpuScene.cpp`.

@nudge
The running offset is 76 and the next member is a `vec3`. Where does the `vec3` go, and where is the offset after it?

@nudge
Where does the struct's alignment start under each rule, and which members can raise it?

@nudge
The scene record's members end at 92. What turns 92 into 96?

@mine

@seen Nine pass now: the eight of the [[layout]], and the GPU test of each member's place, which needs only
`LayoutStruct`. The other seven wait for Steps 8 and 9.

## Step 8 · The records in a buffer {quick sim=8} `uint64_t RecordsInBuffer(uint64_t bufferBytes, const StructLayout& layout) noexcept;`

`RecordsInBuffer` says how many records of a [[layout]] a buffer of `bufferBytes` bytes holds: what the shader's
`length()` returns for an unsized array of them that starts at the buffer's first byte. `ArrayStride`, given in the
header, returns the [[layout]]'s size, the stride.

```
StructLayout r = LayoutStruct({GlslType::Mat4, GlslType::Vec3, GlslType::Float,
                               GlslType::Uint, GlslType::Uint, GlslType::Uint});   // r.size: 96
uint64_t padded = RecordsInBuffer(384u, r);     // padded: 4: four records of 96
uint64_t unpadded = RecordsInBuffer(368u, r);   // unpadded: 3: four C++ records of 92, as in Step 4
uint64_t none = RecordsInBuffer(1000u, LayoutStruct({}));   // none: 0: a size of 0 holds no record
```

**The contract.** As many whole records of the [[layout]]'s size as fit in the buffer; none for a size of 0, with no
division by 0. No input makes it fail.

@byhand
Q: A buffer of 95 bytes, for the scene record?
A: 0: not one whole record.
Q: A version that divides by where the last member ends, 92. What is `unpadded`?
A: 4, where the shader read 3. "Records in a buffer are its bytes over the stride, whole records only" and the GPU test of the records fail ("8 records: by the members' end").
Q: A version with no size-0 check. What happens at `none`?
A: A division by 0, which C++ leaves undefined. Here the empty-struct test crashes: `TestEngine` marks it CRASHED, {os|"Divide by zero error"|"SIGFPE - Floating point error signal" (Linux's name for it, though no floating point is involved)}, and the other 15 pass (`renders/keep_zero_guard.txt`). The size-0 check makes it never happen.

**Also required.** `noexcept`, a promise that the function throws nothing, on the definition, as the header declares
it. cl refuses a definition without it (MSVC
19.51): `error C2382: 'FRG::GpuDriven::RecordsInBuffer': redefinition; different exception specifications`.

**Write** `RecordsInBuffer`.

@mine

@seen Twelve pass now. The four that need `CompareLayout` wait for Step 9.

## Step 9 · The comparison {think sim=9} `std::vector<std::string> CompareLayout(const StructLayout& glsl, const std::vector<uint32_t>& cppOffsets, uint32_t cppSize);`

`CompareLayout` compares a C++ struct with the [[layout]] a shader uses for it, and says every way they disagree, one
sentence a problem. The C++ side comes as numbers C++ itself gives: `offsetof` for each member, in the same order, and
`sizeof` for the whole.

@details Need a reminder? offsetof, sizeof and std::to_string
`offsetof(S, m)` (`<cstddef>`) is how many bytes after the start of a struct `S` its member `m` begins, and `sizeof(S)`
is the struct's size: `offsetof(ObjectRecord, material)` is 88, `sizeof(ObjectRecord)` 96. `std::to_string(96)`
(`<string>`) is the text `"96"`.
@end

```
StructLayout r = LayoutStruct({GlslType::Mat4, GlslType::Vec3, GlslType::Float,
                               GlslType::Uint, GlslType::Uint, GlslType::Uint});
std::vector<uint32_t> at = {0u, 64u, 76u, 80u, 84u, 88u};    // offsetof each of ObjectRecord's six members
std::vector<std::string> same = CompareLayout(r, at, 96u);    // same: empty: sizeof(ObjectRecord) is 96
std::vector<std::string> unpadded = CompareLayout(r, at, 92u);
// unpadded: one problem, "C++ steps by 92 bytes, the shader by 96: element 0 is read right,
//           element 1 from 4 bytes off, and each later one 4 bytes further"
```

**The contract.** The problems, in this order: the member counts, if they differ; each member both have whose offsets
differ; then the sizes, if they differ, said as what they do to the elements after the first. Empty when they agree.
The sentences are the header's "What to check", word for word.

Further cases, each a test's:

| The shader's [[layout]] | `cppOffsets`, `cppSize` | The problems |
|---|---|---|
| two `Vec3`: 0, 16; size 32 | 0, 12; 24 | `member 1: C++ puts it at 12, the shader at 16`, then `C++ steps by 24 bytes, the shader by 32: element 1 from 8 bytes off, and each later one 8 bytes further` |
| three `Uint`: 0, 4, 8; size 12 | 0, 4; 12 | `C++ has 2 members, the shader 3` |
| three `Uint`: 0, 4, 8; size 12 | 0, 4, 8; 16 | `C++ steps by 16 bytes, the shader by 12: element 0 is read right, element 1 from 4 bytes off, and each later one 4 bytes further` |

@byhand
Q: Why has the first row's size sentence no "element 0 is read right, "?
A: Element 0 is not read right: its member 1 is read from 16, where C++ wrote it at 12. The words come only when nothing was reported before the size. A version that writes them always fails "An offset mismatch names the member and both offsets" ("9 compare: element 0 always right").
Q: Three `Uint` against C++ offsets 0 and 4, and a size of 8. What is the list?
A: Two problems: `C++ has 2 members, the shader 3`, then `C++ steps by 8 bytes, the shader by 12: element 1 from 4 bytes off, and each later one 4 bytes further`. The members both have, 0 and 4, agree.
Q: In the third row, a version that takes the difference as the shader's size less C++'s. What number does the sentence give?
A: 4294967292. Both sizes are `uint32_t`, which holds no negative number: 12 less 16 wraps round to 2 to the power 32, less 4. "A size mismatch says which elements it shifts, and by how much" fails ("9 compare: difference one way").
Q: A version that compares the sizes only when nothing else was reported. What does the first row give?
A: Only the member's problem. The offset test expects two, and fails ("9 compare: size only when alone").

**Also required.** Compare only as many members as both lists have: in the second row C++ gives two offsets for three
members, and a third would be read past the end of its list.

**Write** `CompareLayout`.

@nudge
Which of the three questions needs a loop, and where must the loop stop when the two lists differ in length?

@nudge
When you reach the sizes, how can you tell whether anything before them was reported?

@nudge
Both sizes are `uint32_t`. Which one do you take from which?

@mine

@seen All 16.

# Run the tests

## Step 10 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 88
TestEngine.bat 88 upto
```

@tests
Scalars pack tightly, 4 bytes each | scalars
A vec3 is 12 bytes aligned to 16: after a float it starts at 16 | vec3
A scalar after a vec3 fills its fourth slot | fourth slot
A vec3 after a vec3 starts at 16 | two vec3s
A mat4 is 64 bytes aligned to 16 | mat4
A vec2 is aligned to 8 and a vec4 to 16: after a float, at 8 and at 16 | vec2, vec4
A struct rounds up to its largest alignment: the scene record is 96 | 96
Under std430 three scalars are 12 bytes; under std140, 16 | std140
Records in a buffer are its bytes over the stride, whole records only | records
A size mismatch says which elements it shifts, and by how much | size
An offset mismatch names the member and both offsets | offset
A member count mismatch is reported, and the members both have are compared | count
The engine's ObjectRecord matches its GLSL declaration | ObjectRecord
On the GPU: each member is where the [[layout]] says, std430 and std140 | on the GPU
On the GPU: ObjectRecords are read right, and unpadded ones from 4 bytes further each | records on the GPU
An empty struct is 0 bytes, aligned to 4 or 16, and a buffer holds none of it | empty, and no division by 0

**Done when** all 16 pass, and `TestEngine.bat 88 upto` passes too. The two "On the GPU" tests need a GPU; without
one they are skipped, and say so.

@details Deeper: how the tests themselves were tested
27 wrong versions of the [[reference]] engine's code for this lesson, each one mistake against a rule of
Steps 7 to 9, were run through `TestEngine.bat 88` (`renders/mutations.py`, `renders/mutations.out`).
All 27 fail at least one test. In 26 a check fails, and in the 27th, Step 8 without its size-0 check, the
empty-struct test crashes:

@terminal renders/keep_zero_guard.txt 22-34 linux 7-19
@end

@box At work
GPU-driven renderers keep the scene in a few such buffers, read by the first [[instance]] or an index in a command. A
pass that needs one field still reads whole cache lines (the fixed-size blocks memory is read in), mostly filled with
other fields. So records are often split by who reads them: the bounds in one tight array for culling, transforms and
materials in others for what survives. None of this is measured here. Each such struct is worth checking against
what the shader declares, as `ObjectRecord` is here: its size by a `static_assert`, its offsets by a test through
`CompareLayout`.
@end

# Where this shows up next

- [Lesson 89](lesson:89), the meshlet pipeline builder, opens with this lesson's fixit: a colleague's particles,
  written by C++ and read by a shader.
- [Lesson 90](lesson:90), mesh and task shaders, lays out its std140 block of scene values by Step 3's rules.
- [Lesson 120](lesson:120), ray generation and miss, uses Step 2's scalar in a `vec3`'s fourth slot, and
  [Lesson 121](lesson:121), closest hit and any hit, its second `vec3` at 16.
- No later lesson reads `ObjectRecord`, `LayoutStruct`, `RecordsInBuffer` or `CompareLayout`: they are this lesson's.
