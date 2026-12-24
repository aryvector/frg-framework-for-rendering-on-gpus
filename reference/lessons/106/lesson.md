lesson: 106
title: Scene update and dirty tracking
emoji: 🔄
kind: Engine
shape: 4
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 105, about ten minutes. A colleague's prediction of the resolved frame keeps no sample at a pixel
where the frame shows one. Before you open a hint, say what a cast to an integer makes of 0.96.

@fixit 105a

# Before you start

@outcome
Uploading only what changed in a scene the GPU reads, to every copy that needs it. You track which objects each frame
slot's copy is missing, make the copy ranges that bring it up to date, and check them. Measured first, on the course's
GPU: six frames of sixteen moving objects with two frames in flight, the copies drawn every frame. The same with every
slot cleared when one uploads, and one copy command whose regions overlap. Then `SceneUpdate.cpp`: the tracker's bits,
the uploads, and their checks.

**Time:** about two hours. Ten minutes of warm-up, thirty of reading with measurements, then three steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A copy for each frame in flight {background}

**What it is for.** [Lesson 88](lesson:88#step-1) put the scene in a GPU buffer, one record an object, found by the
object's number. Objects move every frame. With a thousand objects of which a few dozen [[moved]], copying all thousand
records again wastes the copy; only the changed ones need to go.

**Where it sits.** [Lesson 36](lesson:36#step-4)'s frame loop uses two *frame slots* in turn. So the GPU may still read
the scene for frame k while the CPU prepares frame k + 1: two frames are *in flight* ([Lesson 37](lesson:37#step-1)).
Anything the GPU reads for a frame therefore exists once for each slot ([Lesson 37](lesson:37#step-2), Step 2): two
copies of the scene buffer. New data reaches a copy through a *staging buffer* ([Lesson 15](lesson:15#step-1)): a buffer
the CPU writes, from which `vkCmdCopyBuffer` copies into the GPU's buffer. Here the staging buffer holds the whole
scene, laid out as the copies are, so a record sits at the same offset in both.

One new word: a copy is
{{stale|stale|stale|Missing an object's latest change: that slot's copy of the scene still holds the old record.}}
for an object when it lacks the object's latest change.

**The bits.** This lesson's tracker keeps, for each object, one **stale bit** for each slot: set in every slot when the
object changes, cleared in one slot when that slot's copy receives it.

**One object, by numbers.** In Step 2's scene, object i [[moves]] on frame f when (i + f) mod 3 is 0, so object 2 moves
on frames 1 and 4. Frame f uses slot f mod 2. The bits are written slot 1 first: `10` means stale in slot 1 only.

| Frame | Slot | Object 2 | Bits before the slot's upload | Bits after it |
|---|---|---|---|---|
| 0 | 0 | marked at the start | 11 | 10 |
| 1 | 1 | [[moves]] | 11 | 01 |
| 2 | 0 | stays | 01 | 00 |
| 3 | 1 | stays | 00 | 00 |
| 4 | 0 | [[moves]] | 11 | 10 |
| 5 | 1 | stays | 10 | 00 |

On frame 2, slot 0's bit is still set from frame 1's move, made while it was slot 1's turn, so slot 0's copy takes
that move now. The copy the GPU is reading is never written; each copy catches up on its own slot's frame.

## Step 2 · Measured: six frames {background}

Sixteen objects of 16 bytes, a `vec4` each, in a 4 by 4 grid; on frame f, object i [[moves]] 2 pixels right when (i + f)
mod 3 is 0. Two frames in flight, two copies of the scene, both 0 at first; every object marked at the start. Each frame
copies its slot's ranges with one `vkCmdCopyBuffer`, each range one *region* of the command: a source offset, a
destination offset and a size ([Lesson 15](lesson:15#step-17)), here the same offset in both buffers. Then a compute
pass draws each object as a 4 by 4 square from that slot's copy, and the picture is compared with where the objects are.
The program is not in your copy, since it holds this lesson's answer; everything it printed is in `renders/make.out`.
Validation layer 1.4.357, on lavapipe (llvmpipe, a software GPU). The program listens for validation errors only, with
synchronization validation off, as the layer has it by default; "the layer: nothing" means no error:

@terminal renders/make.out 1-20

Every frame right. A third of the objects move each frame, so a slot misses two frames' worth, about two thirds. Merged
across one clean object, a range covers nearly everything: 1472 bytes, where the whole scene every frame is 1536. Not
merged, 1184 bytes in up to six ranges. Which is cheaper depends on the GPU's cost for each region against its cost for
each byte, which this course does not measure.

@figure ranges

## Step 3 · Measured: every slot cleared at once {background}

The same frames with `TakeUploads` clearing every slot's bit, not only its own:

@terminal renders/make.out 21-29

Frames 1 to 5 each wrong, by 80 to 192 pixels. On frame 1, slot 1 never received the first full upload: the objects
that did not move then are at (0, 0) in its copy. After that, each copy misses every change made while it was the other
slot's turn. It copied fewer bytes, 672, which reads as a saving, and the layer reported no error, since every copy
was valid; only its data was old. The figure follows Step 1's object 2 both ways: its first row is Step 2's run, its
second this one.

@figure slots

## Step 4 · Measured: two regions that overlap {background}

@terminal renders/make.out 30-31

The specification forbids this since its version 1.4.358: "Each memory location accessed by this command must not be
accessed by more than one destination region" (`VUID-vkCmdCopyBuffer-pRegions-12482`). It has these words from 1.4.360
to 1.4.369, the newest on 21 November 2026; `renders/spec_12482.txt` has the rule's text in each version. {os|The SDK
installed here is 1.4.357,|The layer installed here is 1.4.370, and it reported the rule. An older layer does not. The SDK
of the Windows recording is 1.4.357,} and its registry, the list of every rule with its VUID, has no 12482. Its one rule on
regions that overlap, `VUID-vkCmdCopyBuffer-pRegions-00117`, reads "The union of the source regions, and the union of
the destination regions, specified by the elements of `pRegions`, must not overlap in memory". It sets a source
against a destination, not two destinations. Layer 1.4.357 reported no error for two destinations that overlap. So FRG
checks the ranges itself{os||, whichever layer is installed}.

## Step 5 · What the framework decides {background}

- **The bits**: one for each slot, set in every slot by `MarkDirty`; 1 to 32 slots, so a `uint32_t` an object; an object
  or a slot that does not exist is refused, never shifted by.
- **The uploads**: a slot's stale objects in order, merged across at most `maxGap` clean ones, only that slot's bits
  cleared.
- **Their checks**: each range empty or past the buffer's end, then each pair that writes the same bytes, with the bytes
  named.

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/GpuDriven/SceneUpdate.cpp` (new) | the bits; the uploads; their checks | 7 to 9 |

Scene updates belong to the GpuDriven module, the one that answers how the GPU decides what to draw, beside Lesson
88's `GpuScene.hpp`. The file starts as frg/src/README.md shows: the module's `Pch.hpp`, then its own header,
`GpuDriven/SceneUpdate.hpp`. Its functions go inside the module's namespace, `FRG::GpuDriven`. It needs no
`using namespace` line: it uses Vulkan's types and the standard library's, and no other module's.

`SceneUpdate.hpp` is given, with `CopyRange` (an `offset` and a `size` in bytes, the same in the staging buffer and the
copy), `DirtyTracker` and the sentences `ValidateRanges` gives. Run `TestEngine.bat 106` before writing anything. All 18
tests wait:

@terminal sim/step-0.txt 4-56

# Part 3 · Build it

## Step 7 · The bits {think sim=7} `DirtyTracker(uint32_t objectCount, uint32_t framesInFlight);   bool MarkDirty(uint32_t object);   bool IsStale(uint32_t object, uint32_t slot) const;`

A `DirtyTracker` holds Step 1's bits: one `uint32_t` an object, bit s for slot s. `MarkDirty` says an object changed;
`IsStale` asks one bit. The comments write the bits slot 1 first, as in Step 1:

```
DirtyTracker t(8u, 2u);              // 8 objects, 2 slots: every object's bits 00, stale nowhere
bool marked = t.MarkDirty(3u);       // marked true; object 3's bits 11: stale in slots 0 and 1
bool a = t.IsStale(3u, 1u);          // a true: slot 1's copy is missing object 3
bool b = t.IsStale(2u, 0u);          // b false: object 2 never changed
bool c = t.IsStale(3u, 2u);          // c false: there is no slot 2
bool refused = t.MarkDirty(8u);      // refused false: there is no object 8, and nothing changed
```

**The contract.** The constructor keeps the object count and the slot count, brought into 1 to 32, and starts every
object stale nowhere. `MarkDirty` sets the object's bit in every slot and returns true. For an object at or past the
count it returns false and changes nothing. `IsStale` is true only for an object and a slot that exist, with the bit
set.

More cases, each a test's:

| The tracker and the calls | Result | Why |
|---|---|---|
| `DirtyTracker(4u, 0u)`, then `MarkDirty(2u)` | object 2 stale in slot 0 | 0 slots is taken as 1 |
| `DirtyTracker(4u, 40u)`, then `MarkDirty(1u)` | stale in slots 0 and 31; `IsStale(1u, 32u)` false | more than 32 is taken as 32: a `uint32_t` has 32 bits |
| 2 slots, `MarkDirty(4u)`; `IsStale(4u, 32u)`, `IsStale(4u, 40u)` | false, false | no such slot, so no bit is read |
| 8 objects; `IsStale(8u, 0u)` | false | no such object |
| 2 slots; `MarkDirty(5u)`, slot 0 uploads it (Step 8), `MarkDirty(5u)` | bits 10, then 11 | a mark sets every bit, whatever was there |

@byhand
Q: A tracker of 3 slots. What number does `MarkDirty` store for the object?
A: 7, binary 111: one shifted left by 3 is 8, less one is 7.
Q: The same formula for 32 slots?
A: It shifts by 32, which C++ leaves undefined: nothing says which bits come out. So 32 slots get the number with every
bit set, written whole. With the shift, the 32-slot test fails in this build ("7 mark: sanitize no 32 case" in
`renders/mutations.out`; the Deeper box under Step 10 says what the build did).
Q: `IsStale` with the slot left unchecked. After row 3's `MarkDirty(4u)` on 2 slots, what is `IsStale(4u, 32u)`?
A: Nothing sure: reading bit 32 shifts by 32, undefined again. Only checking the slot first makes it false on every
compiler. In this build the test of a slot that does not exist fails ("7 stale: slot unchecked").
Q: `MarkDirty` turns the bits over (`^=`) instead of setting them. An object marked twice in one frame?
A: Bits 00: the second mark undoes the first, and the object is never copied. Stale is a bit, not a count ("7 mark: a
second mark undoes the first").
Q: `MarkDirty` does nothing when some slot is still stale. The last row of the table?
A: Bits stay 10: slot 0 never copies the second change ("7 mark: skipped while any slot is stale"; the GPU test fails
too).

**Also required.** An object at or past the count is refused before the vector is indexed. With `>` in place of `>=`,
`MarkDirty(8u)` on 8 objects writes one past the vector. `TestEngine.bat 106 sanitize` builds the tests with
AddressSanitizer, which checks every memory access as the program runs; built so, the run stops there, AddressSanitizer
reporting "[[heap-buffer-overflow]]" ("7 mark: sanitize no range check"). `IsStale` asks the object first for the same
reason: unchecked, `IsStale(8u, 0u)` on 8 objects reads one past the vector. In an ordinary build here that read found
slot 0's bit clear and every test passed ("7 stale: object unchecked"); only the sanitize build stops it ("7 stale:
sanitize object unchecked").

@linux
On Linux the ordinary build stops there too: GCC 16's library checks a vector's index in a build without optimisation,
and the test program crashes at that read.
@end

**Write** the constructor, `MarkDirty` and `IsStale` in the new `SceneUpdate.cpp`.

@details Need a reminder? Bits of an unsigned number
`1u << 3` is 8, binary 1000: a one [[moved]] left three places. `13u >> 2` is 3: 1101 [[moved]] right two places is 11.
`x & 1u` keeps only the lowest bit of `x`, and `~x` turns every bit of `x` over. A shift by the type's width or more,
32 for a `uint32_t`, is undefined in C++.
@end

@nudge
The constructor gets `framesInFlight` from the caller. Which standard function brings a number into 1 to 32?

@nudge
How many bits does the mask of N slots have set, and how is that number made from a shift? Which N cannot use it?

@nudge
In `IsStale`, which two questions must be answered before any bit is read? `&&` stops at the first false.

@mine

@seen One of the 18 passes, the marking test. Most of this step's other tests call Step 8's `TakeUploads` too, so they
wait for it.

## Step 8 · The uploads {think sim=8} `std::vector<CopyRange> TakeUploads(uint32_t slot, VkDeviceSize objectSize, uint32_t maxGap);`

`TakeUploads` gives the copy ranges that bring one slot's copy up to date, and marks that slot up to date. Object o is
`objectSize` bytes at o × `objectSize`. Two stale objects with at most `maxGap` clean objects between them share one
range, the clean ones copied too: a few unchanged bytes can cost less than another copy region (Step 2). Each range is
written `{offset, size}`:

```
DirtyTracker t(100u, 2u);                                // 100 objects, 2 slots
t.MarkDirty(10u);                                        // object 10's bits 11
t.MarkDirty(12u);                                        // object 12's bits 11; object 11 is clean
std::vector<CopyRange> r = t.TakeUploads(0u, 64u, 1u);   // r: {640, 192}, objects 10 to 12, the clean 11 copied too
bool a = t.IsStale(12u, 0u);                             // a false: slot 0's copy has it now; bits 10
bool b = t.IsStale(12u, 1u);                             // b true: slot 1's copy still lacks it
std::vector<CopyRange> again = t.TakeUploads(0u, 64u, 1u);   // again: empty
```

**The contract.** For a slot at or past the slot count, no ranges and nothing changed. Otherwise it takes that
slot's stale objects in increasing order. Each starts a range, unless a range exists and at most `maxGap` clean objects
lie between the object and the last one taken; then it grows that range to its own end. Each object taken loses this
slot's bit only.

More cases, each a test's, with 64-byte objects:

| Marked, then the call | Ranges | Why |
|---|---|---|
| nothing; slot 0 | none | a frame where nothing [[moved]] copies nothing |
| 7; `maxGap` 0 | {448, 64} | 7 × 64 |
| 3, 5, 4; `maxGap` 0 | {192, 192} | neighbours: 0 clean objects between them |
| 10, 12; `maxGap` 0 | {640, 64}, {768, 64} | one clean object is more than 0 |
| 10, 20; `maxGap` 1 | {640, 64}, {1280, 64} | nine clean objects |
| 0, 2 of 4 objects; `maxGap` 1 | {0, 192} | object 0 starts the first range: there is no range before it |
| 50, 2, 70, 3, 90; `maxGap` 0 | {128, 128}, {3200, 64}, {4480, 64}, {5760, 64} | increasing order, whatever order they were marked in |
| 1 on 40 slots, taken as 32; slot 32 | none | the slots are 0 to 31 |
| 4 on 2 slots; slots 2, 32, 40 | none, and object 4 still stale in slots 0 and 1 | no such slot |
| 2 marked twice; `maxGap` 0 | {128, 64} | stale is a bit |

@byhand
Q: The range grown by one object's size, not to the object's end. What is the trace's `r`?
A: {640, 128}: it ends at 768, where object 12 begins, so object 12 is never copied ("8 take: merge grows by one
object"). Fixit 106a, in Lesson 107, is this mistake.
Q: Every slot's bit cleared when slot 0 uploads. What is `b`?
A: False, so slot 1 never copies object 12, and draws it where it was: Step 3's frames ("8 take: clears every slot").
Q: The gap asked even before any object was taken. Objects 0 and 2, `maxGap` 1: with "none yet" kept as -1, how many
clean objects does the gap count before object 0, and what does object 0 then do?
A: 0 − (−1) − 1 = 0, at most 1, so object 0 grows the last range of an empty list: `back()` of an empty vector,
undefined. So the gap is asked only once a range exists. In this build the test program crashed. The test library the
tests are built with, doctest, reported the test CRASHED with "SIGSEGV - Segmentation violation signal", its words for
an access violation. The summary said "16 not run: the run stopped at the crash."
(`renders/kept_first_range_guard.out`).
Q: The slot left unchecked. Slot 32 of the two-slot tracker with object 4 marked (the table's row "4 on 2 slots"): which
slot's bits does `TakeUploads` read and clear?
A: None you can name: bit 32 is a shift by 32, undefined, so the caller's bug can hide and another slot's upload be
lost. Only checking the slot first gives no ranges on every compiler. The Deeper box under Step 10 says what this build
did.

**Write** `TakeUploads`.

@details Need a reminder? The last element of a vector
`v.back()` is the last element of a `std::vector`, as a reference: `v.back().size = 5u;` changes it in place.
On an empty vector it is undefined.
@end

@nudge
When an object is taken, how do you know whether there is a range to grow? What can the "last object taken" hold
before the first one?

@nudge
Between the last object taken and this one, how many objects lie? Which type keeps that count from wrapping?

@nudge
After a merge, where must the range end, whatever lay in the gap?

@mine

@seen 12 of the 18 pass. The six that wait need Step 9's functions.

## Step 9 · Their checks {think sim=9} `VkDeviceSize UploadBytes(const std::vector<CopyRange>& ranges) noexcept;   std::vector<std::string> ValidateRanges(const std::vector<CopyRange>& ranges, VkDeviceSize bufferSize);`

`UploadBytes` adds up the bytes a list of ranges copies: Step 2's number. `ValidateRanges` says every way the list
cannot go to one `vkCmdCopyBuffer` into a buffer of `bufferSize` bytes, one sentence each, and nothing when it can:

```
std::vector<CopyRange> ranges = {{0u, 0u}, {900u, 200u}, {950u, 100u}};   // each {offset, size}
VkDeviceSize bytes = UploadBytes(ranges);                                 // bytes: 300
std::vector<std::string> problems = ValidateRanges(ranges, 1024u);
// problems[0]: "range 0 is empty"
// problems[1]: "range 1, bytes 900 to 1100, runs past the buffer's 1024"
// problems[2]: "range 2, bytes 950 to 1050, runs past the buffer's 1024"
// problems[3]: "ranges 1 and 2 both write bytes 950 to 1050"
```

A copy region of size 0 is invalid (`VUID-VkBufferCopy-size-01988`), so is one past the buffer's end
(`VUID-vkCmdCopyBuffer-size-00116`), and two regions that write the same bytes break Step 4's rule.

**The contract.** For each range in order: if its size is 0, "range I is empty"; if it runs past the buffer, "range I,
bytes OFFSET to END, runs past the buffer's SIZE". Then each pair I before J that shares a byte: "ranges I and J both
write bytes FROM to TO". Nothing stops the check early. Every number is the true one, even an end past 2^64 − 1.

More cases, each a test's, in a buffer of 1024:

| The ranges | Sentences | Why |
|---|---|---|
| {0, 128}, {64, 64} | "ranges 0 and 1 both write bytes 64 to 128" | from the later start to the first end |
| {960, 128} | "range 0, bytes 960 to 1088, runs past the buffer's 1024" | |
| {0, 64}, {64, 64} | none | they meet: range 0 ends where range 1 begins |
| {0, 2048} | "range 0, bytes 0 to 2048, runs past the buffer's 1024" | larger than the buffer itself |
| {128, 64}, {0, 64} | none | the later range listed first: both are asked |
| {0, 128}, {64, 0} | "range 1 is empty" only | an empty range shares no byte |
| 128 bytes at 2^64 − 64, 96 at 2^64 − 48 | "range 0, bytes 18446744073709551552 to 18446744073709551680, runs past the buffer's 1024", the same for range 1 to 18446744073709551664, "ranges 0 and 1 both write bytes 18446744073709551568 to 18446744073709551664" | the ends pass 2^64 − 1 |
| the lesson's scene test: the ranges of its 37 changed objects of 1000, 64 bytes each, `maxGap` 2, in a buffer of 64000 | none | the last range, holding object 999, ends at 64000: the buffer's last byte is its last |

@byhand
Q: "Past the buffer" asked as `offset + size > bufferSize`. What does the row near 2^64 give?
A: Only the pair's sentence. 2^64 − 64 + 128 wraps round to 64, and 2^64 − 48 + 96 to 48, both inside 1024 ("9 validate:
end wraps"). Asking `size > bufferSize`, then `offset > bufferSize - size`, makes no sum; the size first, since
`bufferSize - size` wraps for the {0, 2048} row.
Q: Write range 0's end in that row by hand. 2^64 is 1844674407370955161 tens and 6.
A: The sum wraps to 64. Its last digit 4 plus 6 is 10: digit 0, carry 1. The tens are 1844674407370955161 + 6 (the sum's
tens) + 1 = 1844674407370955168, so the end is 18446744073709551680.
Q: The carry dropped: the tens without it, then the 10 written whole?
A: "range 0, bytes 18446744073709551552 to 184467440737095516710, ...", one digit too many
(`renders/kept_carry_dropped.out`).
Q: A pair asked as `from - offset <= size` for each. What does {0, 64}, {64, 64} give?
A: "ranges 0 and 1 both write bytes 64 to 64": ranges that only meet, reported ("9 validate: touching overlap").
Q: Only the first range of a pair asked, `from - a.offset < a.size`. What does {128, 64}, {0, 64} give?
A: "ranges 0 and 1 both write bytes 128 to 192": range 1 ended at 64, before `from`, but nobody asked it ("9 validate:
second range not asked").

**Also required.** `UploadBytes` is `noexcept`, as the header declares it. Without it {os|the code does not build|GCC builds the code with a warning, and clang and MSVC refuse it}; MSVC
19.51 says "error C2382: 'FRG::GpuDriven::UploadBytes': redefinition; different exception specifications" ("9 bytes:
noexcept dropped (does not build)"). An empty list is no problem and no copy:
`vkCmdCopyBuffer` needs at least one region (`VUID-vkCmdCopyBuffer-regionCount-arraylength`), so the caller records it
only when there is a range. No test hands `ValidateRanges` an empty list, so that is checked only by reading your code
("9 validate: an empty list is a problem (passes)").

**Write** `UploadBytes` and `ValidateRanges`, with a small helper in an unnamed namespace that writes an end.

@details Need a reminder? Unsigned numbers wrap
`uint64_t` arithmetic is done modulo 2^64: `18446744073709551615u + 2u` is 1, and `0u - 1u` is 18446744073709551615.
A comparison made after such a sum compares the wrapped number. `std::to_string(1844u)` gives "1844".
@end

@nudge
Which two comparisons say a range runs past the buffer without adding its offset and size, and which must come first?

@nudge
At `from`, the later of two starts, how many bytes does each range have left? When does each have at least one?

@nudge
How can you tell that `offset + size` wrapped? Then how far past 2^64 is the true end?

@mine

@seen All 18 pass, the GPU test with them.

# Run the tests

## Step 10 · Run the tests {quick}

```
cd frg
REM this lesson
TestEngine.bat 106
REM this lesson and every one before it
TestEngine.bat 106 upto
REM when the tests crash instead of failing (Step 8)
TestEngine.bat 106 sanitize
```

@tests
Marking an object makes every slot's copy of it stale, and nothing else | marking
Nothing changed, nothing to upload | nothing
One changed object is one range, at its own offset | one range
Neighbouring changes become one range | neighbours
A small gap is copied over; a large one is not | the gap
Object 0 starts the first range, whatever maxGap is | object 0
A change reaches every frame in flight | every slot
A change after a slot uploaded makes it stale again | stale again
Marking twice uploads once | twice
An object that does not exist is refused | refused
Ranges come out in order, never overlapping | in order
Upload bytes add up | bytes
Invalid ranges are reported | the sentences
Every problem is said, each range's first, then the pairs | every problem
A slot that does not exist uploads nothing and changes nothing | no slot
Thirty-two frames in flight are 32 bits, all set | 32 slots
The lesson's scene: 37 changes, far fewer bytes | a big scene
On the GPU: six frames, two in flight, every object drawn where it is | on the GPU

**Done when** all 18 pass, and `TestEngine.bat 106 upto` passes too. One needs a GPU; elsewhere it is skipped, and says
so.

@details Deeper: what these tests catch
The [[reference]] FRG's code for this lesson was changed in 39 small ways, one at a time, and these tests were run on
each. The changes are in `renders/mutations.py`, built with cl as `TestEngine.bat` builds; its output is
`renders/mutations.out`. Each run has 22 tests: the 18 here and the 4 of TestCraft.cpp, linked into every run. 33 fail
a test. Step 8's missing guard {os|crashes|and Step 7's read of an object past the count crash}
the run. Two, built as `sanitize` mode builds, are stopped by AddressSanitizer: Step 7's write and read one past the
vector (its "Also required"). {os|One does not build, `noexcept` left out of `UploadBytes`; one passes, an empty list called
a problem (Step 9).|Two pass: `noexcept` left out of `UploadBytes`, which GCC only warns about, and an empty list called
a problem (Step 9).}

Three of them shift by 32: the 32 slots' mask made by the shift, and the slot unchecked in `IsStale` and in
`TakeUploads`. They were built with AddressSanitizer, which does not look at shifts; MSVC has no checker for them. In
this build (MSVC 19.51, x64) a shift by 32 came out as a shift by 0. The 32 slots' mask was 0: one less one, so object
1 was stale in neither slot 0 nor slot 31. `IsStale(4u, 32u)` on two slots read slot 0's bit, true. `TakeUploads` for
slot 32 of two gave slot 0's range, {256, 64}, and left object 4 stale in slot 1 only (`renders/kept_take_slot.out`):
the caller's bug hidden, and slot 0's upload lost. Each failed the tests, as did the two unchecked slots in ordinary
builds. C++ does not promise a shift by 0, so another compiler may fail them differently.
@end

@box At work
A renderer's scene update runs every frame, between the simulation and the draw. The simulation marks what [[moved]].
Each frame's slot takes its uploads into a staging area of its own, since with frames in flight the CPU writes the next
frame's while the GPU copies this one's. The measurement here waited for each frame to finish, so one staging buffer
was enough. A renderer that overlaps its frames needs one for each slot, as Lesson 37's ring has one of everything.
@end

# Where this shows up next

- [Lesson 107](lesson:107) is debugging work the CPU never issued.
