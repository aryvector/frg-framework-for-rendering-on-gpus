lesson: 124
title: Hit records for a scene
emoji: 🧭
kind: Engine
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then three steps, each tested.
shape: 4

# Warm-up

One fixit from Lesson 123, about ten minutes. A colleague's hit region sends the second arrow to the third hit group.
Before you open a hint, say what must be a multiple of the base alignment, and what the stride is the distance
between.

@fixit 123a

# Before you start

@outcome
A plan for a scene's hit records: a block for each instance, one record for each of its geometries and each kind of
ray, blocks shared by copies of one mesh. With it, a check of every rule the plan must keep, and the hit list Lesson
123's `FillSbt` writes. Measured first, on lavapipe (llvmpipe, a software GPU): Lesson 114's three arrows, each made
here a bottom level of two geometries, traced with two kinds of ray. Then the trace's terms and the plan's offsets are
changed one way at a time. Then `HitRecordPlan.cpp`, in three steps.

**Time:** about two hours: ten minutes of warm-up, thirty of reading with measurements, then three steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · The formula's other three terms {background}

**What it is for.** A renderer traces more than one kind of ray: camera rays that colour what they hit, and shadow rays
that only need to know that something was hit. So one arrow must run one hit group for a camera ray and another for a
shadow ray. An arrow built from two parts, a head and a shaft, may also want a group for each part. Lesson 123 gave
each [[instance]] one record; this lesson gives it as many as it needs.

**Where it sits.** [Lesson 123](lesson:123#step-1)'s formula picks the record a hit runs:

`instanceShaderBindingTableRecordOffset + geometryIndex × sbtRecordStride + sbtRecordOffset`

Lesson 123 used only the first term, the [[instance]]'s record offset. The other three, one at a time:

- The **geometry index**. A bottom level can be built from several geometries, an array of
  `VkAccelerationStructureGeometryKHR`. In the specification's words (1.4.357), "the index of each element of the
  pGeometries or ppGeometries members of VkAccelerationStructureBuildGeometryInfoKHR is used as the geometry index
  during ray traversal". An arrow built as its head, then its shaft: the head is geometry 0, the shaft geometry 1.
- A **ray type** is one kind of ray, numbered from 0: here camera rays are type 0, shadow rays type 1. Every geometry
  needs a record for each ray type.
- `sbtRecordOffset` and `sbtRecordStride` are two arguments of `traceRayEXT`. A ray of type `r` passes `r` as
  `sbtRecordOffset`, and the number of ray types as `sbtRecordStride`. Both count records, not bytes: Lesson 123's
  stride was the bytes between records.

**One arrow, by numbers.** Two ray types, the arrow at record offset 0, so `sbtRecordStride` is 2:

| The hit | offset + geometry × stride + ray type | Record |
|---|---|---|
| a camera ray (type 0) on the head (geometry 0) | 0 + 0 × 2 + 0 | 0 |
| a shadow ray (type 1) on the head | 0 + 0 × 2 + 1 | 1 |
| a camera ray on the shaft (geometry 1) | 0 + 1 × 2 + 0 | 2 |
| a shadow ray on the shaft | 0 + 1 × 2 + 1 | 3 |

So each [[instance]] needs a **block** of `geometryCount × rayTypes` records, geometry `g`'s ray type `r` at
`g × rayTypes + r` inside it. Its record offset is where its block starts.

@figure block

Copies of one mesh with the same materials can **share** one block: the same offset for each, and no more records. The
caller says which with a **share key**, a number it chooses and gives with each [[instance]]: [[instances]] with the
same key share one block. The key `kUniqueBlock` (0xFFFFFFFF) means a block of the instance's own.

## Step 2 · Measured: one shared block, two ray types {background}

Lesson 114's three arrows are placed as they were there, each now a bottom level of two geometries, its head and its
shaft. Four hit groups, head and shaft for ray types 0 and 1, each have their own colour. The three [[instances]]
share one block of four records at offset 0. `renders/measure124.cpp`, run by `renders/make.py`, measured it on
lavapipe, a software GPU, with validation layer 1.4.357, the only device and layer on the machine. The tests' log
names the device `llvmpipe (LLVM 21.1.7, 256 bits)`, and `renders/mutations.out` names the layer on its first line.
Everything measure124 printed is in `renders/make.out`. Its messenger answers `VK_FALSE`: the layer reports what is
wrong, and the call still goes on to the driver. It asks the layer for errors only, so "layer: nothing" means no
error was reported:

@terminal renders/make.out 1-11

@image 124-right.png The camera's rays, ray type 0: every head red, every shaft green.

The 276 arrow pixels are 227 of head and 49 of shaft. Ray type 0 ran records 0 and 2; ray type 1, the same rays with
`sbtRecordOffset` 1, ran records 1 and 3: blue heads and yellow shafts. One block of four records served all three
arrows.

## Step 3 · Measured: the ray types left out of the trace {background}

@terminal renders/make.out 12-16

@figure flat

@image 124-flat.png The trace's sbtRecordStride 1: every shaft blue.

With `sbtRecordStride` 1, the shaft's geometry index counted one record instead of two, and every shaft ran record 1,
the head's hit group for ray type 1. Nothing reported it: record 1 is inside the region, and a stride of 1 is a valid
argument. The plan's `rayTypes` is the stride every trace must pass.

## Step 4 · Measured: past four bits {background}

Of `sbtRecordOffset` and `sbtRecordStride`, the GLSL extension says "Only the 4 least-significant bits are used; other
bits are ignored" (`GLSL_EXT_ray_tracing`), and the SPIR-V instruction the shader is compiled to says the same of both.
Both texts were read online in November 2026, in the KhronosGroup GLSL and SPIRV-Registry repositories; neither is
installed here. Three traces past four bits:

@terminal renders/make.out 17-31

`sbtRecordOffset` 16 ran ray type 0's records, as 0 does; `sbtRecordStride` 18 counted as 2, and the picture was the
planned one. `sbtRecordStride` 16 counted as 0: every shaft ran record 0 + 1 × 0 = 0, the head's, and all 276 arrow
pixels came out red. The layer reported nothing to the measuring program all three times: on lavapipe only the low
four bits were used, as the extension says. No other driver was measured, and 16 and 18 were constants compiled into
the ray generation shader.

Every trace passes the plan's ray types as its stride, so a plan of 16 ray types is read as a stride of 0, and every
geometry would run geometry 0's hit groups. Fifteen ray types are the most a plan can have.

## Step 5 · Measured: blocks of their own, and offsets planned for one ray type {background}

@terminal renders/make.out 32-41

@figure short

@image 124-short.png Offsets 0, 2 and 4 in a table of four-record blocks: the second arrow's head and shaft swapped.

A block of its own for each arrow, at offsets 0, 4 and 8, makes 12 records. The counts are those of 4 records (red
227, green 49), and every arrow has a red head and a green shaft. Sharing is not needed for a right picture; it
saves records. Offsets planned for one ray type, 0, 2 and 4, over blocks of four: the second arrow's head read record
2, a shaft's, and its shaft record 4, a head's. The third arrow came out right only because record 4 is a head's and
record 6 a shaft's. The layer reported no error to the measuring program.

The second arrow's block, records 2 to 5, overlaps the first arrow's, 0 to 3; the third arrow's, 4 to 7, overlaps it.
The plan's check, `ValidateHitPlan` of Step 9, says both, and says nothing of the two right plans
(`renders/step5check.cpp`, built with the answer's `HitRecordPlan.cpp`; no GPU is used):

@terminal renders/step5check.out 1-8

## Step 6 · What the framework decides {background}

- **The plan**: blocks in instance order, each where the one before ended; a shared key's block at its first
  instance's offset, adding nothing.
- **A record**: the specification's formula with the plan's terms, `HitRecordIndex` from Lesson 123; none for an
  instance the plan does not have.
- **The check**: every rule the plan breaks, one sentence each. No ray types or more than 15; a plan for another
  scene, said alone. Then each instance's empty geometry, 24-bit offset, records past the table, sharing with another
  geometry count or at another offset, and overlaps.
- **The hit list**: a group a record, in record order, for `FillSbt`; a shared block asked of its first instance only.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/RayTracing/HitRecordPlan.cpp` (new) | the plan and a record; the check; the hit list | 8 to 10 |

`HitRecordPlan.hpp` is given, with `InstanceHitRequest`, `HitRecordPlan`, the limits, `HardwareHitRecordIndex` and the
sentences `ValidateHitPlan` gives. It is in `frg/include/RayTracing/`, and declares everything in the RayTracing
module's namespace, `FRG::RayTracing`. The new file starts as every file of the module does, with the module's
`Pch.hpp` (the standard library: `std::map`, `std::set`, `std::string` are in it). Then comes its own header,
`RayTracing/HitRecordPlan.hpp`, which brings Lesson 123's `ShaderBindingTable.hpp` with it. Its functions go inside
`namespace FRG::RayTracing { ... }`; no `using namespace` line is needed. Run `TestEngine.bat 124` before writing
anything. One test passes, the given `HardwareHitRecordIndex`'s; 15 wait:

@terminal sim/step-0.txt 4-38

# Part 3 · Build it

## Step 8 · The plan and a record {think sim=8} `HitRecordPlan PlanHitRecords(const std::vector<InstanceHitRequest>& instances, uint32_t rayTypes);   uint32_t RecordFor(const HitRecordPlan& plan, uint32_t instance, uint32_t geometry, uint32_t rayType);`

`PlanHitRecords` gives each [[instance]] of the top level its record offset, and says how many records the table
needs. `RecordFor` answers, for that plan, which record a hit reads. Each `InstanceHitRequest` holds an instance's
geometry count and its share key; a `HitRecordPlan` holds the ray types, one offset for each instance, and
`recordCount`. Three [[instances]] of their own, with 2, 1 and 3 geometries, and two ray types:

```
std::vector<InstanceHitRequest> scene = {{2u, kUniqueBlock}, {1u, kUniqueBlock}, {3u, kUniqueBlock}};
HitRecordPlan plan = PlanHitRecords(scene, 2u);   // plan: rayTypes 2, offsets 0, 4 and 6, recordCount 12
uint32_t a = RecordFor(plan, 2u, 1u, 1u);         // a: 9 = 6 + 1 * 2 + 1
uint32_t b = RecordFor(plan, 3u, 0u, 0u);         // b: kNoRecord: the plan has no instance 3
```

**The contract.** `PlanHitRecords` keeps the ray types as given. It gives the [[instances]], in order, blocks of
`geometryCount × rayTypes` records, each where the one before ended. A key seen before (not `kUniqueBlock`) gives its
first offset and adds no records. `RecordFor` is Lesson 123's `HitRecordIndex` with the plan's terms, as `a` shows;
`kNoRecord` for an instance past the plan's offsets.

| The [[instances]] (geometries, key) | Ray types | Offsets | `recordCount` | Why |
|---|---|---|---|---|
| (2, 7), (1, `kUniqueBlock`), (2, 7), (2, 7) | 2 | 0, 4, 0, 0 | 6 | the copies of key 7 take its first block and add none |
| three of (1, `kUniqueBlock`) | 1 | 0, 1, 2 | 3 | `kUniqueBlock` is not a key: each instance gets its own block |
| (2, `kUniqueBlock`) | 16 | 0 | 32 | kept as given: saying that 16 is wrong is Step 9's job |
| (2, `kUniqueBlock`) | 0 | 0 | 0 | the same for 0 |

A plan that quietly changed 0 or 16 would hide the mistake from the check.

@byhand
Q: A version takes each offset after adding the block to the count. What offsets does the trace's `plan` get?
A: 4, 6 and 12, with `recordCount` still 12: each block starts where it ends, and the last one starts past the table.
Q: A version looks `kUniqueBlock` up in its map like any other key. What does the table's second row give?
A: Offsets 0, 0 and 0, and 1 record: the second and third [[instances]] find the first one's "key" and take its block.
Q: In the trace's `plan`, which record does a ray of type 1 read when it hits instance 1?
A: 5: its offset 4, plus geometry 0 times 2, plus ray type 1.

**Also required.** The test asks `RecordFor` for instance 3 of three. A version that compares with `>` in place of
`>=` reads one past the end of the offsets, which is undefined: what lies there decides whether the test fails.
AddressSanitizer (cl's `/fsanitize=address`) stops the program at a read or write past the end of an allocated block.
Built with it, as `TestEngine.bat 124 sanitize` builds, {os|the run stopped at the read|the run did not stop: the vector's block has room for more than its three offsets, so the read stays inside it. The test failed on the value instead, and an ordinary build stops at the read, where GCC 16's library checks the index} (`renders/mutations.out`,
"8 record: past the plan read, sanitize").

**Write** `PlanHitRecords` and `RecordFor`, in the new `HitRecordPlan.cpp`.

@details Need a reminder? std::map
`std::map<uint32_t, uint32_t> m;` keeps one value for each key. `m.find(k)` returns `m.end()` when `k` is not there,
or else an iterator whose `->second` is the value. `m.emplace(k, v)` puts `k` in with `v`, when `k` is not there yet.
@end

@nudge
When is an [[instance]]'s offset taken: before its block is added to the count, or after?

@nudge
Every instance that shares nothing carries the same number, 0xFFFFFFFF. What must you ask before you ask the map?

@mine

@seen Three: one record an instance, blocks of geometries times ray types, and the records. The tests of sharing and of
three hundred random scenes also ask Step 9's check, so they pass at Step 9.

## Step 9 · The check {think sim=9} `std::vector<std::string> ValidateHitPlan(const HitRecordPlan& plan, const std::vector<InstanceHitRequest>& instances);`

Every mistake measured in Part 1 was silent: the wrong record ran, and nothing reported it. So `ValidateHitPlan` is
the only place they are said. Given a plan and the [[instances]] it is meant for, it returns every rule the plan
breaks, one sentence each; an empty list means the plan is safe to trace. A plan made by `PlanHitRecords` breaks few
of them; a plan made or changed by hand, or for another scene, can break any.

An instance's block is a **range** of records: from its offset (its begin) up to, not including, the offset plus
`geometryCount × rayTypes` (its end). `[2, 6)` is records 2, 3, 4 and 5. Two ranges meet when each begins before the
other ends.

A plan can also be made by hand, its three members in order: `HitRecordPlan bad{2u, {0u, 2u, 4u}, 12u}` is 2 ray
types, offsets 0, 2 and 4, and 12 records. Step 5's three arrows, first as planned, then with Step 5's offsets:

```
std::vector<InstanceHitRequest> arrows(3, InstanceHitRequest{2u, kUniqueBlock});   // three arrows, 2 geometries each
HitRecordPlan good = PlanHitRecords(arrows, 2u);                 // offsets 0, 4 and 8; 12 records
std::vector<std::string> none = ValidateHitPlan(good, arrows);   // none: empty
HitRecordPlan bad{2u, {0u, 2u, 4u}, 12u};                        // Step 5's offsets: blocks [0, 4), [2, 6) and [4, 8)
std::vector<std::string> said = ValidateHitPlan(bad, arrows);
    // said: "instances 0 and 1: their records overlap", then "instances 1 and 2: their records overlap"
```

`[0, 4)` and `[4, 8)` only touch, so the first and third arrows do not meet.

**The contract.** The ray types first: 0, or more than `kMaxRayTypes` (15). Then a plan whose number of offsets is not
the number of [[instances]] gets that one sentence, and nothing after it. Then each instance in order: no geometries,
an offset past 24 bits, records past the table, a sharer's count, a sharer's offset, then its overlaps with each
earlier instance. Every sentence is collected; the count is the only early return.

Each row is one plan, and what the check says of it:

| The plan, for the [[instances]] (geometries, key) | `ValidateHitPlan` says |
|---|---|
| planned with 0 ray types, for (2, `kUniqueBlock`) | "rayTypes is 0: every trace needs at least one ray type" |
| planned with 15 ray types, the same | nothing: 15 is allowed |
| planned with 16 ray types, the same | "16 ray types: only 4 bits of sbtRecordOffset and sbtRecordStride are used, so the stride 16 would be read as 0" |
| planned with 1 ray type for two of (1, `kUniqueBlock`), given three, the third (0, `kUniqueBlock`) | "the plan has 2 offsets for 3 [[instances]]", and nothing of the third's empty block |
| planned with 1 ray type for (1, `kUniqueBlock`), (0, `kUniqueBlock`), (1, `kUniqueBlock`) | "instance 1 has no geometries" |
| `{1u, {16777215u, 16777216u}, 16777217u}` for two of (1, `kUniqueBlock`) | "instance 1: offset 16777216 does not fit the 24-bit instanceShaderBindingTableRecordOffset": 16777215 fits |
| `{2u, {0u, 4u}, 9u}` for (2, `kUniqueBlock`), (3, `kUniqueBlock`) | "instance 1: records 4 to 9 run past the table's 9 records"; with 10 records, nothing |
| `{2u, {0u}, 4u}` for (2147483648, `kUniqueBlock`) | "instance 0: records 0 to 4294967295 run past the table's 4 records" |
| planned with 2 ray types for (2, 7), (1, `kUniqueBlock`), (1, 7) | "instance 2 shares key 7 with 2 geometries but has 1" |
| `{2u, {0u, 4u}, 8u}` for two of (2, 7) | "instance 1 shares key 7 at offset 4, not the key's 0" |
| planned with 2 ray types for (2, 7), (1, `kUniqueBlock`), (2, 7), (2, 7) | nothing: copies at one offset share on purpose |

Three of the rows need a word:

- 16777215 is `kMaxInstanceRecordOffset`, the largest a 24-bit field holds. `MakeInstance`
  ([Lesson 114](lesson:114)) gives nothing for an offset of 2^24 or more, so the check says it first, and why.
- 2147483648 is 2^31: 2^31 geometries times 2 ray types is 2^32 records, a number 32 bits cannot hold.
- Two [[instances]] with the same key are not compared for overlap: they share on purpose. Two `kUniqueBlock`
  [[instances]] have equal keys too, but they are compared. An empty block overlaps nothing: its own sentence says it.

The sharer's two sentences measure each later instance with a key against the first one with that key: Step 8 made
the key's block from it.

@byhand
Q: The [[instances]] (2, 5), (0, `kUniqueBlock`), (3, 5), (1, `kUniqueBlock`), and the plan `{17u, {0u, 1u, 0u, 20u}, 50u}`. Their blocks are `[0, 34)`, `[1, 1)`, `[0, 51)` and `[20, 37)`. How many sentences, in what order?
A: Six: "17 ray types: only 4 bits of sbtRecordOffset and sbtRecordStride are used, so the stride 17 would be read as 1"; "instance 1 has no geometries"; "instance 2: records 0 to 50 run past the table's 50 records"; "instance 2 shares key 5 with 2 geometries but has 3"; "[[instances]] 0 and 3: their records overlap"; "[[instances]] 2 and 3: their records overlap". Instance 1's empty block meets nothing, and [[instances]] 0 and 2 share key 5.
Q: A version works the end out in 32 bits. What does the table's 2^31 row say?
A: Nothing: the end is 0, which is not past 4 records. The test "A block that runs past the table is reported" catches it.
Q: A version takes blocks that touch to meet: `<=` in place of `<`. What does the trace's `none` hold?
A: "[[instances]] 0 and 1: their records overlap" and "[[instances]] 1 and 2: their records overlap": `[0, 4)` touches `[4, 8)`, and `[4, 8)` touches `[8, 12)`.

**Also required.** The sentences are the header's, and the tests compare them exactly. The ray-types sentence names
the ray types twice, then their low four bits (`N & 15`).

**Write** `ValidateHitPlan`.

@details Need a reminder? std::to_string, and what emplace returns
`std::to_string(42u)` is the text `"42"`. `m.emplace(k, v)` returns a pair: an iterator to the key's entry, and a
`bool`, true when the key was new. `const auto [at, fresh] = m.emplace(k, v);` names the two parts.
@end

@nudge
Which one sentence leaves nothing else to say about the [[instances]], and why?

@nudge
For a sharer, what must you remember of the first instance with its key, and where do you keep it?

@mine

@seen Fourteen: the sharing and random-scene tests from Step 8, and every test of the check.

## Step 10 · The hit list {think sim=10} `std::vector<uint32_t> HitGroupsFor(const HitRecordPlan& plan, const std::vector<InstanceHitRequest>& instances, const std::function<uint32_t(uint32_t instance, uint32_t geometry, uint32_t rayType)>& groupOf);`

`FillSbt` ([Lesson 123](lesson:123#step-11), Step 11) takes the hit region's groups as a list in record order: entry
`k` is the group record `k` runs. `HitGroupsFor` makes that list from the plan. The caller says which group each
(instance, geometry, ray type) runs, through `groupOf`. Here ray type 0 runs group 10 × instance + geometry, and ray
type 1 always group 9:

```
std::vector<InstanceHitRequest> scene = {{2u, 4u}, {1u, kUniqueBlock}, {2u, 4u}};   // the first and third share key 4
HitRecordPlan plan = PlanHitRecords(scene, 2u);   // offsets 0, 4 and 0; 6 records
std::vector<uint32_t> asked;                      // the instance of each question, in order
auto groupOf = [&](uint32_t i, uint32_t g, uint32_t r) {
    asked.push_back(i);
    return r == 1u ? 9u : 10u * i + g;            // ray type 1: group 9; ray type 0: 10 * instance + geometry
};
std::vector<uint32_t> groups = HitGroupsFor(plan, scene, groupOf);
    // groups: 0, 9, 1, 9, 10, 9
    // asked: 0, 0, 0, 0, 1, 1: instance 2 shares instance 0's block, and is never asked
```

**The contract.** A list of `recordCount` entries, each 0 to begin with. For each instance in order, each geometry
below its count and each ray type below the plan's, `groupOf(i, g, r)` goes at `RecordFor(plan, i, g, r)`. A shared
block is asked of its first instance only. A record not below the list's size is skipped, `groupOf` not asked.

Two plans made by hand, two [[instances]] of one geometry each, one ray type, `groupOf` always 5:

| The plan | The list | Why |
|---|---|---|
| `{1u, {0u, 1u}, 1u}` | 5 | instance 1's record, 1, is past a list of one: not written, and `groupOf` is asked only of instance 0 |
| `{1u, {0u, 2u}, 3u}` | 5, 0, 5 | no instance reaches record 1: it keeps group 0 |

Every test's plan reaches every record, so the zeros are checked only by reading your code.

@byhand
Q: A version asks every instance, sharers included. What do the trace's `asked` and `groups` hold?
A: `asked` 0, 0, 0, 0, 1, 1, 2, 2, 2, 2, and `groups` 20, 9, 21, 9, 10, 9: instance 2's answers are written over instance 0's records.
Q: A version writes each group without asking whether its record is below the list's size. What happens with the table's first plan?
A: Group 5 is written one past the end of a list of one. In a plain build {os|the tests still passed|the test crashes at the write, which GCC 16's library checks}; built as `TestEngine.bat 124 sanitize` builds, AddressSanitizer stopped the run at the write (`renders/mutations.out`, "10 groups: no bound check, sanitize").

**Write** `HitGroupsFor`.

@details Need a reminder? A lambda, and std::function
`[&](uint32_t i) { return i + 1u; }` is a function written in place; `[&]` lets it use the variables around it, as
`asked` above. A `std::function<uint32_t(uint32_t, uint32_t, uint32_t)>` holds any such function of three numbers, and
is called like one. A `std::set<uint32_t>` holds each value once, and its `insert` says whether the value was new.
@end

@nudge
Which function of Step 8 already knows where a triple's record is?

@nudge
At instance 2, how do you know that key 4's block is written already?

@mine

@seen All 16: the hit list, and the plan traced on the GPU.

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
TestEngine.bat 124
TestEngine.bat 124 upto
```

The first runs this lesson's tests; the second, this lesson's and every one before it.

@tests
One geometry and one ray type is one record an instance | one record
An instance's block is its geometries times the ray types | blocks
RecordFor is the specification's rule with the plan's terms | RecordFor
Every instance, geometry and ray type has a record of its own, inside the table | every record
[[Instances]] with the same share key use one block | sharing
Sharing a block needs the same number of geometries, and the same offset | sharing's rule
No ray types, or more than fifteen, is reported | ray types
The hardware wraps what the plan must not: ray type 16 is ray type 0, and a stride of 16 is 0 | the hardware
An offset wider than 24 bits is reported | 24 bits
Overlapping blocks are reported | overlaps
A block that runs past the table is reported | past the table
An instance with no geometries is reported | no geometries
A plan for another scene is said, and only that | another scene
Every problem is said, the ray types first, then each instance's in order | every problem
HitGroupsFor fills every record from groupOf, a shared block once | the hit list
Each geometry and each ray type runs its own hit group, a shared block for the copies | traced

**Done when** all 16 pass, and `TestEngine.bat 124 upto` passes too. The last test traces the plan on the GPU: three
[[instances]], two sharing a block, two rays a pixel. It needs a GPU with ray tracing [[pipelines]]; on another GPU it
is skipped, and says why.

@details Deeper: how the tests themselves were tested
`renders/mutations.py` makes 39 small changes to the [[reference]] engine's code for this lesson, each breaking one rule
of one step, and `renders/mutations.out` says which test caught each. Two are built twice, plainly and as
`TestEngine.bat 124 sanitize` builds: 41 runs. With this lesson's 16 tests and the 4 of `TestCraft.cpp`, {os|37|38} of the 39
plain runs were caught, and {os|both sanitized runs stopped at the read or write past a vector. Two plain runs pass every
test: unreached records starting at group 1 (Step 10: checked only by reading), and `HitGroupsFor`'s size check left
out, where the write past the list went unnoticed. The other change built twice, `RecordFor`'s `>` in place of `>=`,
reads past the vector in a plain build: it failed a test in this run, but what it reads is undefined.|both sanitized runs: one stopped at the write past a vector, the other failed a test. One plain run passes every
test: unreached records starting at group 1 (Step 10: checked only by reading). The two changes built twice crash a
test in a plain build, where GCC 16's library checks a vector's index.}
@end

@box At work
A renderer's scene has thousands of [[instances]] and hundreds of materials; its hit records can be planned the way this
lesson plans them, and a record can hold the material's data after the handle. With more than one ray type, such as
the camera's and the shadow's, the stride every trace passes is best kept in one constant beside the plan. The
reason: a trace with another stride runs the wrong hit groups, and nothing reports it.
@end

# Where this shows up next

- [Lesson 125](lesson:125) is ray queries from a fragment shader.
- [Lesson 130](lesson:130) and [Lesson 132](lesson:132) plan their scenes' hit records with this lesson's functions.
