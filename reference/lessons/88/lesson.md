lesson: 88
title: The GPU scene representation
emoji: 🗄
kind: Engine
time: about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 87, about ten minutes. A colleague sizes transform feedback buffers, and a strip of 5 vertices
keeps only one of its triangles. Before you open a hint, say how many vertices a capture of that strip writes.

@fixit 87a

# Before you start

@outcome
One record an object, in a buffer, found by the object's number: the GPU scene. The CPU writes the records in C++ and a
shader reads them in GLSL, two languages describing the same bytes, and they do not place a struct's members the same
way. Measured first, on the course's GPU: where a shader puts each member, under std430 and std140, and what it reads
of records C++ wrote without the padding the shader expects. Then `GpuScene.cpp`: the [[layout]] a shader uses, how many
records a buffer holds for it, and every way a C++ struct disagrees.

**Time:** about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then three steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One record an object {background}

From Lesson 85 on, the GPU decides what is drawn, so it needs every object's data without the CPU handing it over draw
by draw. The data goes in a buffer: one record an object, found by the object's number, the first [[instance]] each
command carries (Lesson 82). In a GPU-driven renderer, culling reads a record's bounds, the vertex shader its
transform, a later pass its material. FRG's record is `ObjectRecord`, given in `GpuScene.hpp`: a `mat4` transform, a
`vec3` centre and a `float` radius for the bounds, the first vertex and the vertex count, and the material. It is the
model of such a record: this lesson lays it out and checks it, and no later FRG lesson reads it.

The CPU writes the records as a C++ struct; the shader reads them as a GLSL struct in a storage buffer, whose block
declares its rules, `std430` or `std140`. Each language puts the members where its own rules say. Where they disagree,
nothing checks: the bytes are only bytes.

## Step 2 · Measured: where the shader puts each member {background}

A shader writes a marker, 1000 plus the member's number, into each member of element 1 of an array of a struct; the
program finds each marker in the buffer. Element 1's first byte is the array's stride; each marker's byte, less that,
is the member's offset (`renders/measure88.cpp`, run by `renders/make.sh` on lavapipe (llvmpipe, a software GPU;
Vulkan 1.4.318) with validation layer 1.4.357 on; everything it printed is in `renders/make.out`. The program's own
messenger listens for the layer's errors and lets each call go on, and "the layer: nothing" means it heard none):

@terminal renders/make.out 1-22

@figure vec3

Scalars were 4 bytes each, as in C++. A `vec3` was 12 bytes, but started on a multiple of 16: after a `float`, at 16,
where C++ puts a `float[3]` at 4. A `float` after a `vec3` filled its fourth slot, at 12. A second `vec3` started at 16,
where C++ puts it at 12. A `mat4` started at 16 and took 64 bytes. And each struct was rounded up to its largest
alignment: the scene record's members end at 92, and element 1 started at 96.

## Step 3 · Measured: std140 {background}

Now the block is declared `std140` (cases 9 and 10 are Step 4's):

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

Four records written from C++, read by a shader that takes each one's translation, radius and material, and its
array's `length()`, GLSL's count of an unsized array's elements: first with the padding that makes the C++ struct 96 bytes, then without it, 92:

@terminal renders/make.out 39-53

@figure record

With the padding, every record was read right. Without it, object 0 was right and object 1 was read from 4 bytes on:
its material came back as 1065353216, which is 0x3F800000, the bits of the `float` 1.0, the first value of the next
record's transform. Object 2 was 8 bytes on. And `length()` was 3: 368 bytes hold three records of 96, so the
shader's fourth element was never read. Validation layer 1.4.357 reported no error to the program's messenger, in either run: nothing checks
this while the program runs. A material of 1065353216, or a radius of 0, is the sign of a field read from the wrong
place.

## Step 5 · What the framework decides {background}

- **The [[layout]] a shader uses**, from the members' types and the block's rules: each member's offset, the struct's
  alignment, and its size, which is the stride of an array of it.
- **How many records a buffer holds** for that [[layout]]: what `length()` returns, whole records only.
- **Every disagreement with a C++ struct**, from `offsetof` and `sizeof`: the member count, each offset, and the
  stride, said as what it does to the records after the first.

@figure decides

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/GpuDriven/GpuScene.cpp` (new) | the [[layout]]; the records in a buffer; the comparison | 7 to 9 |

The file starts as frg/src/README.md shows: the module's `Pch.hpp` (it already has `<string>` and `<vector>`, which
the comparison's sentences and lists need), then its own header, `GpuDriven/GpuScene.hpp`. Its functions go inside the
module's namespace, `FRG::GpuDriven`. They use nothing from another module (no `Result`, no device), so the file needs
no `using namespace` line.

`GpuScene.hpp` is given, with `GlslType`, `BlockRules`, `StructMember`, `StructLayout`, `ArrayStride` and `ObjectRecord`. Run
`TestEngine.bat 88` (Linux: `./TestEngine.sh 88`) before writing anything. All 16 tests wait:

@terminal sim/step-0.txt 3-38

# Part 3 · Build it

## Step 7 · The layout {think} `StructLayout LayoutStruct(const std::vector<GlslType>& members, BlockRules rules = BlockRules::Std430);`

@job
`LayoutStruct`, in the new `frg/src/GpuDriven/GpuScene.cpp`, works out where a shader puts each member of a struct
in a buffer, for the members' types in order and the block's rules, `std430` or `std140`. It returns a
`StructLayout`: for each member its offset, size and alignment; and for the struct its alignment and its size, which
is the stride of an array of it. No Vulkan call, and nothing can fail.

@idea
1. **Two numbers for each type.** Every type has a size, how many bytes it takes, and an alignment, the number its
   offset must be a multiple of. The sizes are C++'s: 4 bytes a scalar, and 8, 12, 16 and 64 for a `vec2`, `vec3`,
   `vec4` and `mat4`. The alignments are where GLSL differs (Steps 2 and 3, and the figure below): a `vec2` is aligned
   to 8, and a `vec3`, a `vec4` and a `mat4` to 16, where C++ aligns a `float` array to 4. These are facts of GLSL, not
   something to work out, so a small table of the seven types gives them.
2. **Round up, place, move on.** The [[layout]] is one walk through the members, in order, with a running offset that
   starts at 0. For each member: move the offset up to the next multiple of the member's alignment, put the member
   there, then move the offset on by its size. That is what the shader did with every member in Step 2. Each member is
   kept, in order, as one `StructMember` (its offset, size and alignment), because the tests read each member by its
   place, and Step 9 compares member K with C++'s member K.
3. **The struct's alignment.** An array of the struct must keep every member of every element on its alignment, so
   the struct is aligned to the largest of its members' alignments. Where it starts is the one difference between the
   two rules that Step 3 measured for these types: under `std140` it starts at 16, a `vec4`'s, so three scalars step
   by 16; under `std430` it starts at 4, so they step by 12. A struct with no member keeps the starting value: 4 or 16.
   That one is the header's own choice, not a measurement: GLSL does not allow a struct with no member, so no shader
   can show it. The header still gives one a [[layout]], size 0 and the starting alignment, so that Step 8's
   `RecordsInBuffer` has a size 0 to guard against.
4. **The size, rounded up.** Where the last member ends is not where element 1 starts: Step 2's scene record ends at
   92, and element 1 started at 96. The size is the running offset at the end, [[moved]] up to the struct's alignment, and
   that is the array's stride. With no member the offset is 0, and 0 [[moved]] up to anything is still 0.

The scene record, walked through:

| Member | Size, alignment | The offset before | [[Moved]] up to | Then |
|---|---|---|---|---|
| `mat4` | 64, 16 | 0 | 0 | 64 |
| `vec3` | 12, 16 | 64 | 64 | 76 |
| `float` | 4, 4 | 76 | 76 | 80 |
| `uint` | 4, 4 | 80 | 80 | 84 |
| `uint` | 4, 4 | 84 | 84 | 88 |
| `uint` | 4, 4 | 88 | 88 | 92 |
| the struct | its alignment 16 | 92 | | 96: its size |

@figure vec3

@plan
1. In `GpuScene.cpp`, inside the module's namespace, write two small [[helpers]] in an unnamed namespace: one that gives a
   `GlslType`'s size and alignment (the table in the rules below), and one that rounds a number up to a multiple of
   another.
2. In `LayoutStruct`, start a `StructLayout` whose alignment is `16u` under `BlockRules::Std140` and `4u` under
   `BlockRules::Std430`, and a running offset of `0u`.
3. For each member type, in order: get its size and alignment; round the offset up to that alignment; add a
   `StructMember` with that offset, the size and the alignment to the [[layout]]'s members; move the offset on by the
   size; and if the member's alignment is larger than the [[layout]]'s, it becomes the [[layout]]'s.
4. After the last member, set the [[layout]]'s size to the offset rounded up to the [[layout]]'s alignment, and return
   the [[layout]].

@rules
`GlslType::Float`, `GlslType::Int` and `GlslType::Uint` are 4 bytes, aligned to 4 | the header's "What must hold": "scalars 4 and 4". Step 2: a float, a uint and an int at 0, 4 and 8, and element 1 at 12; the test checks those offsets, the size 12 and the alignment 4. Scalars of 8 bytes are caught (`renders/mutations.out`).
`GlslType::Vec3` is 12 bytes, aligned to 16 | the header: "`vec3` 12 and **16**". Step 2: after a float it started at 16; a float after it at 12; a second `vec3` after it at 16. The tests check each, and the `vec3`'s own size and alignment. A `vec3` aligned to 4, and one of 16 bytes, are each caught (`renders/mutations.out`).
`GlslType::Vec2` is 8 bytes aligned to 8, and `GlslType::Vec4` 16 aligned to 16 | the header: "`vec2` 8 and 8" and "`vec4` 16 and 16". Step 3: after a `float`, a `vec2` started at 8 and a `vec4` at 16, under both rules. The test checks each one's offset, size and alignment, and the structs' sizes, 16 and 32, under both rules. A `vec2` aligned to 4, a `vec4` aligned to 4, and a `vec4` of 12 bytes are each caught (`renders/mutations.out`).
`GlslType::Mat4` is 64 bytes, aligned to 16 | the header: "`mat4` 64 and 16". Step 2: after a `float` it started at 16, and element 1 at 80, 64 bytes on; the test checks both, and the size 64. A `mat4` aligned to 4 is caught (`renders/mutations.out`).
each member is placed at the running offset rounded up to its own alignment, and the offset then [[moves]] on by its size; the members are kept in order, one `StructMember` each | the header: "Each member sits at the running offset rounded up to its alignment, and the offset [[moves]] on by its size." Step 2: that is what the shader did with every member. The tests read every offset. Placing a member without rounding the offset up, and not keeping the members, are each caught (`renders/mutations.out`).
the struct's alignment is the largest member alignment, starting from 16 under `BlockRules::Std140` and from 4 under `BlockRules::Std430` | the header: "The struct's alignment is the largest member's, under std140 rounded up to 16 ... An empty struct has ... alignment 4 (std430) or 16 (std140)." Step 3: three scalars stepped by 12 under std430 and 16 under std140. The tests check both, and the empty struct's. Ignoring std140, using 16 always, starting std430 at 1, and never raising the alignment are each caught (`renders/mutations.out`).
the size is the end of the last member rounded up to the struct's alignment, and 0 for no members | the header: "its size is the end of its last member rounded up to that alignment. An empty struct has size 0". Step 2: the scene record's members end at 92, and element 1 started at 96. The tests check the scene record's size 96 under both rules, and the empty struct's 0. A size not rounded up is caught (`renders/mutations.out`).
the [[layout]] is the shader's | the GPU test writes a marker into each member of element 1 of two structs, each in a std430 and a std140 block, and expects every marker at the offset your [[layout]] gives and element 1 at its stride. Of the 14 mistakes in this step's mutations, 11 fail it, a `vec3` aligned to 4 among them (`renders/mutations.out`).

@checks The empty-struct test also needs Step 8's `RecordsInBuffer`: it passes there. The GPU test needs a GPU;
without one it is skipped, and says so.

@hint
Two small [[helpers]] in an unnamed namespace make the loop short: one that gives a type's size and alignment (a `switch`
on `GlslType`), and one that rounds a value up to a multiple, `(value + alignment - 1) / alignment * alignment`.
`StructMember` is `{offset, size, alignment}`, in that order.

@pseudo
SizeAndAlignment(type):                       (unnamed namespace)
    Float, Int, Uint -> 4, 4
    Vec2 -> 8, 8;  Vec3 -> 12, 16;  Vec4 -> 16, 16;  Mat4 -> 64, 16
RoundUp(value, alignment):
    (value + alignment - 1) / alignment * alignment

LayoutStruct(members, rules):
    layout.alignment = 16 if rules is Std140 else 4
    offset = 0
    for each type in members:
        size, alignment = SizeAndAlignment(type)
        offset = RoundUp(offset, alignment)
        append { offset, size, alignment } to layout.members
        offset = offset + size
        if alignment > layout.alignment: layout.alignment = alignment
    layout.size = RoundUp(offset, layout.alignment)
    return layout

@mine

@seen

## Step 8 · The records in a buffer {quick} `uint64_t RecordsInBuffer(uint64_t bufferBytes, const StructLayout& layout) noexcept;`

@job
`RecordsInBuffer` says how many records of a [[layout]] a buffer of `bufferBytes` bytes holds: what a shader's `length()`
returns for an unsized array of them that starts at the buffer's first byte. A [[layout]] of size 0 holds none.

@idea
1. **What the shader counts.** `length()` of an unsized array is how many whole elements fit between the array's first
   byte and the end of the range bound to it (here the whole buffer). Step 4 found it was 3 for 368 bytes of records 96 bytes apart, though C++ had written
   four records of 92: the 80 bytes left over are not a record. So the count is a division rounded down, which is
   what C++ does when it divides one whole number by another.
2. **The stride is the divisor.** The shader steps by the struct's stride, and `ArrayStride`, given in the header,
   returns it: the [[layout]]'s size, already rounded up by Step 7. Not where the last member ends, and not the size
   of the records C++ wrote: Step 4's 368 bytes divided by 92 would be 4, and the shader read 3.
3. **Size 0 comes first.** A [[layout]] of size 0 (a struct with no member, or a `StructLayout` made by default)
   holds none: the header says so. Dividing by it would be a division by 0, which C++ does not turn into an
   exception: what happens is undefined, and on x86-64 the processor stops the program. Measured here, on Linux (GCC 13.3, x86-64), with the check left out:
   the empty-struct test stopped the whole run with "SIGFPE - Floating point error signal", and the 4 craft tests
   after it never ran; no test of this lesson was lost (`renders/keep_zero_guard.txt`). Windows was not tried: there
   the test runner's source names the same crash "Divide by zero error". Checking the size before dividing makes it
   never happen.
4. **It cannot fail.** Once the divisor is known not to be 0, a division cannot fail, which is why the header declares
   the function `noexcept`. The definition says `noexcept` too: GCC refuses a definition whose exception
   specification differs from its declaration's (`renders/noexcept.cpp`, with GCC 13.3's and MinGW's refusals in
   `renders/noexcept.out`; MSVC was not tried).

@plan
1. In `GpuScene.cpp`, `RecordsInBuffer`, declared `noexcept` as the header declares it: if the [[layout]]'s size is
   `0u`, return `0u`.
2. Otherwise return the buffer's bytes divided by the [[layout]]'s `ArrayStride()`: whole records only, the remainder
   dropped.

@rules
the count is the buffer's bytes over the stride, rounded down | the header: "Whole records only: the remainder is not a record." Step 4: 368 bytes at 96 gave a `length()` of 3, and the shader's fourth element was never read. The test expects 4 for 384 bytes, 3 for 368 and 0 for 95. Rounding up instead is caught (`renders/mutations.out`).
the divisor is the stride, the [[layout]]'s size, not where its last member ends | the header: "what the shader's length() returns". Step 4: the shader steps by 96, whatever C++ wrote. Dividing by where the last member ends, 92, is caught (`renders/mutations.out`).
a size of 0 gives 0, before any division | the header: "A [[layout]] of size 0 holds none." No division by 0, which on Linux ends the whole run with a crash: measured here with the check left out, SIGFPE in the empty-struct test, and the 4 craft tests after it not run (`renders/keep_zero_guard.txt`; Windows not tried, where the test runner's name for it is "Divide by zero error"). The last test checks it on its own, so a crash names it; it asks for both an empty [[layout]] and a default-made `StructLayout`. Returning 1 for a size of 0 is caught, and leaving the check out crashes the run at that test, named (`renders/mutations.out`, `renders/keep_zero_guard.txt`).
the count is what the shader reads | the GPU test uploads four records, padded and not, and expects the shader's `length()` to be your count both times: 4, then 3. Rounding up, and dividing by where the last member ends, each fail it (`renders/mutations.out`).

@checks The GPU test needs a GPU; without one it is skipped, and says so.

@hint
`ArrayStride` is in the header, already written: it returns `layout.size`. Check `layout.size` before you divide.

@pseudo
if layout.size == 0: return 0
return bufferBytes / ArrayStride(layout)        (whole records only)

@mine

@seen

## Step 9 · The comparison {quick} `std::vector<std::string> CompareLayout(const StructLayout& glsl, const std::vector<uint32_t>& cppOffsets, uint32_t cppSize);`

@job
`CompareLayout` compares a C++ struct with the [[layout]] a shader uses for it: the C++ side is given as `offsetof` for
each member, in the same order, and `sizeof` for the whole. It returns every way the two disagree, one sentence a
problem, in exact words the tests compare: the member count, each member's offset, and the size, said as what it does
to the records after the first. Empty when they agree.

@idea
1. **Three questions, in order.** Do they have as many members; does each member both have sit at the same offset; do
   they step by the same size. Each question that finds a difference adds its sentence to the list, in that order,
   which is the order of the header's "What to check". Every difference is reported: an offset that differs usually
   makes the size differ too, and a reader needs both.
2. **The count** is a plain comparison: the number of offsets C++ gave against the number of members in the
   [[layout]] Step 7 made.
3. **The members both have.** Compare as many members as both lists have, and stop at the shorter: a member left out
   of C++ still leaves the ones before it to compare, and going on past either end would read outside a list.
4. **The size, said as what it does.** Two numbers do not tell a reader what goes wrong: Step 4 found object 0 read
   right, object 1 from 4 bytes off, object 2 from 8. So the sentence says the difference and what it does to the
   records after the first. The difference is a positive number whichever size is larger, and both sizes are
   unsigned: subtracting the larger from the smaller would wrap round to a number near 4 billion. So subtract the
   smaller from the larger.
5. **"element 0 is read right" only when it is true.** If a member already sits elsewhere, element 0 is read from the
   wrong bytes too (Step 2: a second `vec3` at 16, where C++ puts it at 12). The list says whether that happened: if
   it is still empty when the size is reached, nothing before was wrong, and only then does the sentence say element
   0 is read right.
6. **Numbers as text.** `std::to_string`, from the standard library's `<string>`, turns each number into its digits.

The figure is Step 4's unpadded record.

@figure record

@plan
1. In `GpuScene.cpp`, `CompareLayout`: start an empty list of problems.
2. If the number of C++ offsets differs from the number of the [[layout]]'s members, add the count sentence (the first
   rule below).
3. For each member index below both counts, in order: if C++'s offset differs from that member's offset in the
   [[layout]], add the offset sentence for that member.
4. If C++'s size differs from the [[layout]]'s size: take the difference as the larger size minus the smaller; choose the
   words `"element 0 is read right, "` if the list is still empty, and nothing if it is not; add the size sentence
   with them.
5. Return the list.

@rules
a count that differs is the problem `C++ has N members, the shader M`, N the size of `cppOffsets` and M the [[layout]]'s member count | the header's "What to check". The count test leaves a member out of C++, and compares this sentence exactly: `C++ has 2 members, the shader 3`. Never reporting the count is caught (`renders/mutations.out`).
then, for each member both have, in order, an offset that differs is the problem `member K: C++ puts it at X, the shader at Y` | the header: "For each member both have, the offsets differ". The offset test compares `member 1: C++ puts it at 12, the shader at 16` exactly, and expects it first. Never comparing offsets, the two offsets swapped, and stopping after the first member are each caught (`renders/mutations.out`).
then, a size that differs is the problem `C++ steps by A bytes, the shader by B: element 0 is read right, element 1 from D bytes off, and each later one D bytes further`, A the C++ size, B the shader's, D the difference as a positive number | the header: "the difference as a positive number of bytes". Said as what it [[moves]]: Step 4 measured object 0 right, object 1 four bytes off, object 2 eight. The size test compares the whole sentence for 92 against 96, and for C++'s 16 against the shader's 12 it expects one problem, and looks in it for `C++ steps by 16 bytes, the shader by 12` and for `element 1 from 4 bytes off`. Never comparing sizes, the shader's size written for D, and D taken as the shader's size minus C++'s (which wraps round when C++ is larger) are each caught (`renders/mutations.out`).
the words `"element 0 is read right, "`, with the comma and the space after it, are there only when no problem came before this one | the header: "only when nothing above was reported". A member C++ puts elsewhere is read from the wrong bytes in every element, element 0 too. The offset test expects its second problem to be exactly `C++ steps by 24 bytes, the shader by 32: element 1 from 8 bytes off, and each later one 8 bytes further`. Writing the words always is caught (`renders/mutations.out`).
every disagreement is reported | the header: "Every way a C++ struct's [[layout]] disagrees". The offset test expects exactly two problems, the count test exactly one. Comparing the size only when nothing else was reported is caught (`renders/mutations.out`).
a C++ struct that agrees gives an empty list | FRG's own `ObjectRecord`, compared by `offsetof` and `sizeof` with your [[layout]] of its GLSL declaration, must give none: your calculator is checked against a struct you did not write. Step 7's mistakes that move a member or the size (a `vec3` of 16 bytes, a size not rounded up, an alignment never raised) are caught by it (`renders/mutations.out`).

@checks

@hint
`std::to_string` turns each number into text. Compare as many members as both lists have: the loop runs while the index
is below both sizes. For D, subtract the smaller size from the larger: the two are unsigned, and the larger can be either.
Decide whether to write `"element 0 is read right, "` (its comma and space included) by whether the list of problems is still empty when you reach the size.

@pseudo
problems = empty list
if cppOffsets.size() != glsl.members.size():
    add "C++ has " + cpp count + " members, the shader " + glsl count
for k from 0 while k < both sizes:
    if cppOffsets[k] != glsl.members[k].offset:
        add "member " + k + ": C++ puts it at " + cppOffsets[k]
            + ", the shader at " + glsl.members[k].offset
if cppSize != glsl.size:
    off = the larger size - the smaller
    first = "element 0 is read right, " if problems is empty else ""
    add "C++ steps by " + cppSize + " bytes, the shader by "
        + glsl.size + ": " + first + "element 1 from " + off
        + " bytes off, and each later one " + off + " bytes further"
return problems

@mine

@seen

# Run the tests

## Step 10 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 88)
TestEngine.bat 88
REM this lesson and every one before it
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

**Done when** all 16 pass, and `TestEngine.bat 88 upto` passes too. Two need a GPU; elsewhere they are skipped, and say
so.

Of 27 small changes to the reference FRG's code for this lesson, 26 were caught by these tests. The 27th, the size-0
check left out, crashed the run: SIGFPE in "An empty struct is 0 bytes, aligned to 4 or 16, and a buffer holds none of
it", the test the crash names, and the 4 craft tests after it did not run (`renders/mutations.py`,
`renders/mutations.out`, `renders/keep_zero_guard.txt`). That is Linux's name for the crash; on Windows, which was not
tried, the test runner's source names it "Divide by zero error".

@box At work
GPU-driven renderers keep the scene in a few such buffers, read by the first [[instance]] or an index in a command. A
pass that needs one field pays for the cache lines that field sits in, mostly filled with other fields (not measured
here), so records are often split by who reads them: the bounds
in one tight array for culling, transforms and materials in others for what survives. Each such struct is worth
checking against what the shader declares, as `ObjectRecord` is here: its size by a `static_assert`, its offsets by a
test through `CompareLayout`.
@end

# Where this shows up next

- [Lesson 89](lesson:89), the meshlet pipeline builder, opens with this lesson's fixit: a colleague's particles,
  written by C++ and moved by a shader.
- [Lesson 90](lesson:90), mesh and task shaders, lays out its std140 block of scene values by Step 3's rules.
- [Lesson 120](lesson:120), ray generation and miss, uses Step 2's scalar in a `vec3`'s fourth slot, and
  [Lesson 121](lesson:121), closest hit and any hit, its second `vec3` at 16.
- No later lesson reads `ObjectRecord`, `LayoutStruct`, `RecordsInBuffer` or `CompareLayout`: they are this lesson's.
