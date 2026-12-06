lesson: 106
title: Scene update and dirty tracking
emoji: 🔄
kind: Engine
time: about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 105, about ten minutes. A colleague's prediction of the resolved frame keeps no sample at a pixel
where the frame shows one. Before you open a hint, say what a cast to an integer makes of 0.96.

@fixit 105a

# Before you start

@outcome
Uploading only what changed in a scene the GPU reads, to every copy that needs it: which objects each frame slot's copy
is missing, the copy ranges that bring it up to date, and a check of those ranges. Measured first, on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318) with the validation layer, version 1.4.357:
six frames of sixteen moving objects with two frames in flight, the copies drawn every frame; the same with every slot
cleared when one uploads; and one copy command whose regions overlap. Then `SceneUpdate.cpp`: the tracker's bits, the
uploads, and their checks.

**Time:** about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then three steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A copy for each frame in flight {background}

Lesson 88 laid out a scene's records for GPU buffers. With two frames in flight, Lesson 37's frame slots, the GPU may still be reading
the scene for one frame while the CPU prepares the next, so each slot has a copy of its own. An object that [[moves]] must
reach both copies, each on its own slot's frame: the copy the GPU is reading now cannot be written.

So the tracker keeps, for each object, one **stale bit** for each slot: set in every slot when the object changes,
cleared in one slot when that slot's copy receives it. A slot's upload is the objects whose bit is set in that slot, as
copy ranges from a staging buffer that holds the whole scene, laid out as the copies are.

@figure slots

## Step 2 · Measured: six frames {background}

Sixteen objects of 16 bytes, a `vec4` each, in a 4 by 4 grid; on frame f, object i [[moves]] 2 pixels right when (i + f) mod 3
is 0. Two frames in flight, two copies of the scene, both 0 at first; every object marked at the start. Each frame copies
its slot's ranges with one `vkCmdCopyBuffer`, then a compute pass draws each object as a 4 by 4 square from that slot's
copy, and the picture is compared with where the objects are (`renders/measure106.cpp`, run by `renders/make.sh`;
everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-20

The line "the layer: nothing" means that the validation layer, version 1.4.357 (line 1), reported no error in that run; the program
listens for errors only, and leaves the layer's synchronization checks off, as the layer has them by default.

Every frame right. A third of the objects move each frame, so a slot misses two frames' worth, about two thirds: merged
across one clean object, a range covers nearly everything, 1472 bytes where the whole scene every frame is 1536; not
merged, 1184 bytes in up to six ranges. Which is cheaper depends on the GPU's cost for each region against its cost for
each byte, which this course does not measure.

@figure ranges

## Step 3 · Measured: every slot cleared at once {background}

The same frames with `TakeUploads` clearing every slot's bit, not only its own:

@terminal renders/make.out 21-29

Frames 1 to 5 each wrong, by 80 to 192 pixels. On frame 1, slot 1 never received the first full upload: the objects
that did not move then are at (0, 0) in its copy. After that, each copy misses every change made while it was the other
slot's turn. It copied fewer bytes, 672, which reads as a saving, and the validation layer, version 1.4.357, reported no error: every
copy was valid, of the wrong data.

## Step 4 · Measured: two regions that overlap {background}

@terminal renders/make.out 30-31

The specification, since its version 1.4.358 (in these words since 1.4.360, and still in 1.4.369, the newest on
21 November 2026; `renders/spec_12482.txt` has the rule's text in each version): "Each memory location
accessed by this command must not be accessed by more than one destination region"
(`VUID-vkCmdCopyBuffer-pRegions-12482`). The rule is newer than both registries installed
here, 1.3.275 (the system's) and 1.4.357 (built from Khronos' sources, at /opt/vulkan14), which have no such statement. Their one rule on
regions that overlap, `VUID-vkCmdCopyBuffer-pRegions-00117`, reads in both "The union of the source regions, and the union of the
destination regions, specified by the elements of `pRegions`, must not overlap in memory": a source against a
destination, not two destinations. The validation layer, version 1.4.357 (`renders/make.out`, line 1), reported no error
for two destinations that overlap. FRG checks the ranges itself.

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

`SceneUpdate.hpp` is given, with `CopyRange`, `DirtyTracker` and the sentences `ValidateRanges` gives. Run
`TestEngine.bat 106` (Linux: `./TestEngine.sh 106`) before writing anything. All 18 tests wait:

@terminal sim/step-0.txt 3-55

# Part 3 · Build it

## Step 7 · The bits {think} `DirtyTracker(uint32_t objectCount, uint32_t framesInFlight);   bool MarkDirty(uint32_t object);   bool IsStale(uint32_t object, uint32_t slot) const;`

@job
A `DirtyTracker` remembers, for each of `objectCount` objects, which frame slots' copies of the scene are missing its
latest change (Step 1). The constructor makes a tracker in which nothing is stale, for `framesInFlight` slots.
`MarkDirty` says that an object changed: from then on every slot's copy is missing it. It returns false, and changes
nothing, for an object that does not exist. `IsStale` says whether one slot's copy is missing one object. All three go
in the new file `frg/src/GpuDriven/SceneUpdate.cpp`.

@idea
1. **One number an object.** Each object gets a `uint32_t`, with one bit in it for each slot: bit s set means slot s's
   copy is missing the object (Step 1). A `uint32_t` has 32 bits, so a tracker has 1 to 32 slots: the constructor
   brings what it is given into that range (`std::clamp` returns the value, or the nearer end when it is outside), and
   every object starts at 0, stale nowhere, since nothing has changed yet.
2. **A change sets every slot's bit.** No copy has the new data yet, so every slot's bit goes on; an upload (Step 8)
   will clear only its own. The bits are set, not counted: an object [[moved]] twice in one frame is still one upload,
   and a mark after an upload sets the bits again, whatever they were. The figure follows one object's two bits over
   six frames.
3. **The mask of every slot, without an undefined shift.** For N slots the mask is N bits set: one shifted left by N,
   less one. But C++ leaves a shift of a 32-bit value by 32 or more undefined, so for 32 slots that cannot be written:
   the mask with every bit set is written whole instead.
4. **Refuse what does not exist, before using it.** An object at or past the count would index past the array, so
   `MarkDirty` returns false for it and changes nothing. A slot from the count to 31 would read a bit no slot owns, always 0; from 32 on, the
   shift itself is undefined in C++, and on x86-64 slot 32 read slot 0's bit (Step 10). So `IsStale` answers false for
   a slot at or past the count, and checks it before the shift: `&&` evaluates left to right and stops at the first
   false, so the checks go first in one expression.

@figure slots

@plan
1. In the new `SceneUpdate.cpp`, the constructor: keep the object count; keep the slot count, brought into 1 to 32 by
   `std::clamp`; make the stale bits, one `uint32_t` of `0u` for each object.
2. `MarkDirty`: for an object at or past the object count, return false. Otherwise set the object's bits to the mask of
   every slot: `~0u` when there are 32 slots, and otherwise one shifted left by the slot count, less one. Return true.
3. `IsStale`: return true only when the object is below the object count, the slot is below the slot count, and the
   slot's bit of the object's bits is set, asked in that order.

@rules
a tracker has 1 to 32 slots: `framesInFlight` of 0 is taken as 1, more than 32 as 32 | the header: "The frame slots, 1 to 32: one bit each in a uint32_t. 0 is taken as 1, more than 32 as 32." The 32-slot test makes trackers of 0 and of 40 slots, and expects them to behave as 1 and as 32: with 40, slot 31 is stale after a mark, and slot 32 is not. No clamp, and no upper clamp, are each caught (`renders/mutations.out`).
the stale bits start at 0, one `uint32_t` for each object | nothing has changed yet. The marking test expects object 3 not stale in slot 0 before it is marked; every object stale from the start is caught (`renders/mutations.out`).
`MarkDirty` of an object at or past `objectCount` returns false and changes nothing | the header: "false, changing nothing, if the object does not exist". An object number past the end would, in a careless tracker, write past its own array: measured with `>` in place of `>=`, a write one past the end: built with `TestEngine.sh`'s sanitize flags, AddressSanitizer stopped the run ("heap-buffer-overflow"; `renders/mutations.out`, "7 mark: sanitize no range check"). The refusal test expects false, and then no uploads at all.
`MarkDirty` sets every slot's bit, and returns true | the header: "every frame slot's copy is now stale": a change is missing from every copy until each uploads it (Step 1). The marking test expects object 3 stale in both slots of two after the mark, object 2 not stale in slot 0, and object 4 not stale in slot 1; one slot's bit alone is caught (`renders/mutations.out`).
with 32 slots, the mask is `~0u`; with fewer, `(1u << framesInFlight) - 1u` | `1u << 32` is undefined in C++: the mask of all 32 bits cannot be made by shifting. The 32-slot test expects slots 0 and 31 both stale after a mark; the shift by 32, run under the sanitizers, is caught (`renders/mutations.out`).
stale is a bit, not a count | an object [[moved]] twice in one frame is one upload. The test marks one object twice and expects one range of one object's size; a second mark that undoes the first is caught (`renders/mutations.out`).
a mark after an upload sets the bits again | the header: "every frame slot's copy is now stale", whatever came before: the copy that uploaded is out of date once more. The test uploads slot 0, marks the object again, and expects it stale in both slots; a mark skipped while some slot is still stale is caught (`renders/mutations.out`).
`IsStale` is false for an object or a slot that does not exist, and the slot is checked before any shift | the header: "False for an object or a slot that does not exist". A slot of 40 shifted by 40 is undefined too; a slot that does not exist is stale in nothing. On x86-64, where the course was measured, a shift by 32 came out as a shift by 0 and read slot 0's bit, so the tests ask for slots 2, 32 and 40 of a two-slot tracker, and object 8 of eight. The object unchecked, and the slot unchecked (with and without the sanitizers), are each caught (`renders/mutations.out`).

@checks The refusal test, the 32-slot test, the test of a slot that does not exist, "Marking twice uploads once" and "A change after a slot uploaded makes it stale again" also call Step 8's `TakeUploads`, so they wait for it, though most of what they check is this step's.

@hint
`std::clamp(framesInFlight, 1u, 32u)` in the member initialiser list gives the slot count; `std::vector<uint32_t>(objectCount, 0u)`
the bits. Reading slot s's bit is `(bits >> s) & 1u`, and is only safe once `s < framesInFlight_` has been checked:
`&&` evaluates left to right and stops at the first false, so put the checks first in one expression.

@pseudo
DirtyTracker(objectCount, framesInFlight):
    objectCount_    = objectCount
    framesInFlight_ = framesInFlight clamped to 1 .. 32
    staleSlots_     = objectCount zeros

MarkDirty(object):
    if object >= objectCount_: return false
    staleSlots_[object] = all ones (~0u)          if framesInFlight_ is 32
                          (1 << framesInFlight_) - 1   otherwise
    return true

IsStale(object, slot):
    return object < objectCount_ and slot < framesInFlight_
           and bit slot of staleSlots_[object] is set

@mine

@seen

## Step 8 · The uploads {think} `std::vector<CopyRange> TakeUploads(uint32_t slot, VkDeviceSize objectSize, uint32_t maxGap);`

@job
`TakeUploads` gives the copy ranges that bring one slot's copy of the scene up to date, and marks that slot up to date.
Each stale object is `objectSize` bytes at `object × objectSize`, in the staging buffer and in the copy alike, which
share a [[layout]]. Two stale objects with at most `maxGap` clean ones between them go in one range, the clean ones copied
too. A slot that does not exist gets no ranges, and nothing changes.

@idea
1. **Nothing for a slot that does not exist.** Slot 2 of two frames in flight is a caller's bug. Unchecked, slot 2 would
   read bit 2, which no slot owns and `MarkDirty` never sets: nothing, by luck. Slot 32 is the danger: a shift by 32 or
   more is undefined (Step 7), and on x86-64 it answered with slot 0's ranges and cleared slot 0's bits
   (`renders/kept_take_slot.out`), which hides
   the bug and loses slot 0's upload. So that question comes before everything else, and the answer is an empty list.
2. **Walk the objects once, in order.** Each object whose bit for this slot is set is taken, and the others are
   passed over. Walking in increasing order makes every range start after the one before ends, which one copy command
   needs (Step 4), and lets the merging be done in the same single pass.
3. **Each object taken grows the last range, or starts one.** If there is a last range, and the clean objects between
   the last stale object and this one (this one's number, less the last one's, less one) are at most `maxGap`, the last
   range grows to this object's end, the clean ones copied with it. Otherwise a new range starts at this object. A few
   unchanged objects copied can cost less than another copy region; which is cheaper is the GPU's to say (Step 2), so
   `maxGap` is the caller's.
4. **The first stale object has nothing to grow.** Before it there is no last range. The last stale object is kept as
   a signed number that starts at -1, "none yet", and the gap is asked only when it is not -1. Asked anyway, object 0
   with `maxGap` 1 counts 0 - (-1) - 1 = 0 clean objects after "no object at all", and grows a range that does not
   exist.
5. **Clear this slot's bit, and only it.** Each object taken is now in this slot's copy; the other slots' copies still
   lack it, each until its own frame. Step 3 measured what clearing every slot's bit does.
The figure is Step 2's frame 2, merged across one clean object and across none.

@figure ranges

@plan
1. `TakeUploads`: start an empty list of ranges. For a slot at or past the slot count, return it at once.
2. Keep the last stale object taken as a signed 64-bit number, starting at `-1` for "none yet".
3. Visit the objects in increasing order, passing over each whose bit for this slot is not set.
4. For each object taken: if the last stale object is not `-1`, and the clean objects between it and this one number
   at most `maxGap`, make the last range reach to this object's end (its size becomes this object's end less the
   range's offset). Otherwise add a range at this object's offset, its number times the object size, of one object's
   size.
5. Remember this object as the last stale one, and clear this slot's bit of its bits, leaving the other slots' bits as
   they are.
6. Return the ranges.

@rules
a slot at or past the slot count gets no ranges, changes nothing, and is never shifted by | the header: "A slot that does not exist: no ranges, and nothing changed." C++ leaves a shift by 32 or more undefined; on x86-64, where the course was measured, a shift by 32 came out as a shift by 0 (Step 10), so an unchecked slot 32 reads and clears slot 0's bit. The test asks for slots 2, 32 and 40 of a two-slot tracker, then expects the object still stale in slots 0 and 1. The slot unchecked, with and without the sanitizers, is caught (`renders/mutations.out`); the whole output of the run without them is kept (`renders/kept_take_slot.out`): `TakeUploads` of slot 32 was not empty, and afterwards the object was no longer stale in slot 0. The checks of slots 2 and 40 did not fail in that run.
nothing stale is no ranges | the header: the ranges "cover every object stale in slot" (the header's words; its `@p`, Doxygen's mark before a parameter's name, is left out here and below), and a frame where nothing [[moved]] copies nothing: a tracker that always returns the whole scene is correct and wastes the bandwidth this lesson exists to save. The test expects an empty list from a tracker never marked; every object taken, stale or not, is caught (`renders/mutations.out`).
the objects are walked in increasing order | the header: "the ranges, in object order". The ranges then come out sorted and apart (Step 4: one copy's regions must not share bytes). The test marks 50, 2, 70, 3 and 90, and checks that each range ends at or before the next one begins; it also asks Step 9's `ValidateRanges`, so it passes there. The objects walked backwards is caught (`renders/mutations.out`).
a stale object that starts a range is `{object × objectSize, objectSize}` | the header: "each stale object being objectSize bytes at object x objectSize": the scene buffer is laid out object after object. The test marks object 7 of 64 bytes each and expects one range at 448, of 64 bytes; the offset counted in objects is caught (`renders/mutations.out`).
a stale object joins the last range when there is one, and when the clean objects between them, `object - lastStale - 1` of them, are at most `maxGap` | the header: "A stale object joins the previous range when at most maxGap clean objects lie between them". The tests: objects 3, 4 and 5 with `maxGap` 0, one range; 10 and 12 with `maxGap` 1, one range; with `maxGap` 0, two; 10 and 20 with `maxGap` 1, two. The gap compared with `<`, and `maxGap` ignored, are each caught (`renders/mutations.out`).
the range it joins grows to that object's end: its size becomes `(object + 1) × objectSize - offset` | the header: "the range then reaching to the end of this object". Grown by one object's size only, it would end short of the object when a gap was merged, and leave it uncopied. The test expects 10 and 12 merged as 3 × 64 bytes from 640; growing by one object is caught (`renders/mutations.out`).
before the first stale object there is no last range, whatever `maxGap` is | object 0 with `maxGap` 1 is 0 - (-1) - 1 = 0 clean objects after "no object at all", and a merge then grows `ranges.back()` of an empty list, which is undefined. Measured with the guard left out (`renders/mutations.out`, "8 take: no first-range guard"): the run crashed in the test "Object 0 starts the first range, whatever maxGap is", with a segmentation fault (SIGSEGV), and the 16 tests after it (12 of this lesson's, and the 4 of TestCraft.cpp that are linked into every run) never ran (`renders/kept_first_range_guard.out`). That test marks objects 0 and 2 with `maxGap` 1 and expects one range from 0, of 3 × 64 bytes.
each object taken has this slot's bit cleared, and only this slot's | the header: "Afterwards no object is stale in slot, and every other slot's stale bits are as they were", and its warning. Step 3: every slot's cleared, frames 1 to 5 were each wrong by 80 to 192 pixels, and the layer, version 1.4.357, reported no error. The test lets slot 0 take a change, expects it still stale in slot 1, lets slot 1 take it, and then expects both empty. Clearing every slot's bit, and clearing nothing (slot 0 would take the change again), are each caught (`renders/mutations.out`).

@checks "Object 0 starts the first range, whatever maxGap is" is the test that meets the missing guard: if the run stops there, reported as a crash, look at what happens before the first range exists.

@hint
Keep the last stale object as an `int64_t` starting at -1: in it, -1 means "none yet", and `int64_t(o) - lastStale - 1`
is the gap with no unsigned wrap. Compare it with `int64_t(maxGap)`. `ranges.back()` is the range to grow. Clearing
slot s's bit is `bits &= ~(1u << s)`, safe because the slot was checked first.

@pseudo
ranges = []
if slot >= framesInFlight_: return ranges
lastStale = -1                          (a signed 64-bit integer)
for each object o from 0 to objectCount_ - 1:
    if bit slot of staleSlots_[o] is not set: go on to the next
    if lastStale >= 0 and o - lastStale - 1 <= maxGap:
        ranges.back().size = (o + 1) * objectSize - ranges.back().offset
    else:
        append { o * objectSize, objectSize }
    lastStale = o
    clear bit slot of staleSlots_[o]
return ranges

@mine

@seen

## Step 9 · Their checks {think} `VkDeviceSize UploadBytes(const std::vector<CopyRange>& ranges) noexcept;   std::vector<std::string> ValidateRanges(const std::vector<CopyRange>& ranges, VkDeviceSize bufferSize);`

@job
`UploadBytes` adds up the bytes a list of ranges copies: the number the lesson compares with copying the whole scene.
`ValidateRanges` says every way a list of ranges cannot be handed to one `vkCmdCopyBuffer` into a buffer of
`bufferSize` bytes, one sentence each, in a fixed order, and an empty list when the ranges are sound. No ranges at all is no
problem, and means no copy is recorded. Neither can
fail.

@idea
1. **Why FRG checks.** Step 4: two destination regions that write the same bytes are forbidden by the current
   specification (12482), a rule newer than both registries here; layer 1.4.357 reported no error for them. So the check is
   FRG's own, and it does not depend on the version.
2. **The bytes, added up.** `UploadBytes` sums the sizes: the number Step 2 compares with the whole scene.
3. **Each range on its own, in order.** Is it empty: a copy region of size 0 is invalid. Does it run past the buffer's
   end: its end is its offset plus its size, but near 2^64 that sum wraps round to a small number and would look
   inside the buffer. So the question is asked without making the sum: is the size larger than the buffer, or the
   offset larger than the buffer's size less the size. The size comes first, because for a range larger than the
   buffer that difference wraps too.
4. **Then each pair.** Two ranges share bytes exactly when the later of their two starts, `from`, comes before both
   their ends; asked of each range as "`from` less its offset is below its size", which cannot wrap. Ranges that only
   meet, one ending where the next begins, share none. The shared bytes run from `from` for the smaller of what each
   range has left there.
5. **Every problem, in a fixed order.** Every range's problems, in order, then every pair's. None stops the others, so
   one reading fixes them all, and a test, or a person, can compare the whole list. An empty list is no problem, and
   no copy: `vkCmdCopyBuffer` needs at least one region, so the caller records it only when there is a range.
6. **Ends past 2^64 − 1, written exactly.** Such an end is 2^64 plus the wrapped sum. 2^64 is
   1,844,674,407,370,955,161 × 10 + 6, so the end is written as its tens, which fit in 64 bits, then its last digit.

@plan
1. `UploadBytes`, `noexcept` as the header declares it: add up the ranges' sizes and return the sum, `0u` for none.
2. `ValidateRanges`: start an empty list of problems.
3. For each range in order, with its index I: if its size is `0u`, add "range I is empty". Then, if its size is larger
   than the buffer's size, or its offset is larger than the buffer's size less its size, add "range I, bytes OFFSET to
   END, runs past the buffer's SIZE".
4. Then for each pair of ranges, I before J: take as `from` the larger of the two offsets. If, for both ranges, `from`
   less the range's offset is below the range's size, add "ranges I and J both write bytes FROM to TO", TO being `from`
   plus the smaller of what each range has left from `from`.
5. Write every number with `std::to_string`, except an end, which can pass 2^64 − 1: write it with a small helper in an
   unnamed namespace. The helper adds the offset and the size. The sum wrapped when it is less than the offset; when it
   did not, the helper gives the plain sum. When it did, the true end is 2^64 plus the sum, and 2^64 is
   1,844,674,407,370,955,161 tens and 6. So take 6 plus the sum's last digit, a number from 6 to 15: the true end's
   tens are 1,844,674,407,370,955,161 plus the sum's own tens (the sum divided by ten, rounded down), plus 1 when that
   number is 10 or more; the end's last digit is that number's last digit. Write the tens, then the digit.
6. Return the list.

@rules
`UploadBytes` is the sum of the sizes, and 0 for no ranges | the header: "Total bytes the ranges copy". The test expects 256 for 64 and 192 bytes, and 0 for an empty list; counting ranges in place of bytes is caught (`renders/mutations.out`).
`UploadBytes` is `noexcept`, as the header declares it | a definition whose exception specification differs from its declaration's does not compile: without it, the code does not build (`renders/mutations.out`). A sum cannot throw.
no ranges is no problem, and no copy | the header: "An empty list is no problem, and no copy: vkCmdCopyBuffer needs at least one region (VUID-vkCmdCopyBuffer-regionCount-arraylength)", "regionCount must be greater than 0"; so the caller records the copy only when there is a range, as the GPU test does. No test hands `ValidateRanges` an empty list: an empty list called a problem passes every test (`renders/mutations.out`), so this is checked only by reading it.
every problem is said, none stops the check | the header's "What to say" lists each range's problems and each pair's: a list with four faults says four things, and they are fixed at once. The test hands over three faulty ranges, two of them sharing bytes, and expects exactly four sentences; the pairs skipped once a range has a problem is caught (`renders/mutations.out`).
first, for each range in order: of size 0, "range 2 is empty"; then, if its end is past `bufferSize`, "range 0, bytes 960 to 1088, runs past the buffer's 1024" | the header's words. A region of size 0 is invalid in a copy (`VUID-VkBufferCopy-size-01988`), and so is one that runs past the destination's end (`VUID-vkCmdCopyBuffer-size-00116`). The test compares the sentences whole: "range 1 is empty", and "range 0, bytes 960 to 1088, runs past the buffer's 1024" for 128 bytes at 960 in a buffer of 1024. The empty range left unsaid is caught (`renders/mutations.out`). The end is `offset + size`; near 2^64 it is asked another way, below.
a range that ends exactly at `bufferSize` is not past it | 00116: the size "must be less than or equal to the size of dstBuffer minus dstOffset": its last byte is the buffer's last. The lesson's scene and the GPU test each have a range that ends at their buffer's last byte, and fail if that is called a problem (`renders/mutations.out`).
then each pair `i` before `j`: `from` the larger offset; they share bytes when `from` comes before each range's end, asked of each as `from - offset < size`; then "ranges 0 and 1 both write bytes 64 to 128", from `from` to `from` plus the smaller of the two `size - (from - offset)`, what each has left | the header: "Then each pair that shares bytes, the earlier range first". The bytes say where to look, where "ranges 0 and 1 overlap" says only that something is wrong. The test expects exactly that sentence for 128 bytes at 0 and 64 bytes at 64. Both ranges are asked, not only the one that starts first: the test lists 64 bytes at 128 before 64 at 0 and expects nothing, and an empty range at 64 inside 128 bytes at 0 and expects only "range 1 is empty". The pairs never asked, the pair's sentence never said, and the second range not asked, are each caught (`renders/mutations.out`).
`from - offset < size`, not `<=` | two ranges that meet, one ending where the next begins, share no byte: a copy of both is valid. The test expects nothing for 64 bytes at 0 and 64 at 64; `<=` is caught (`renders/mutations.out`).
no end is compared after adding up: past the buffer is `size > bufferSize`, or `offset > bufferSize - size`, the size asked first; a pair is asked as above; and the ends are written out exactly, even past 2^64 − 1 | `offset + size` wraps round to a small number for a range that ends past 2^64 − 1: a range far past the buffer would look inside it, and two ranges that share bytes would look apart. Past 2^64 − 1 the true end is 2^64 plus the wrapped sum, and 2^64 is 1,844,674,407,370,955,161 × 10 + 6, so the end is written as its tens, which fit in 64 bits, then its last digit. The test hands over 128 bytes at 2^64 − 64 and 96 at 2^64 − 48 in a buffer of 1024, and expects "range 0, bytes 18446744073709551552 to 18446744073709551680, runs past the buffer's 1024", "range 1, bytes 18446744073709551568 to 18446744073709551664, runs past the buffer's 1024" and "ranges 0 and 1 both write bytes 18446744073709551568 to 18446744073709551664". The size is asked first because `bufferSize - size` wraps too, for a range larger than the buffer: the test expects "range 0, bytes 0 to 2048, runs past the buffer's 1024" for 2048 bytes at 0. The end added up, the pair asked by adding up, the end printed wrapped, the last digit's carry dropped (the first end came out as 184467440737095516710; `renders/kept_carry_dropped.out`), and the size's half of the question dropped, are each caught (`renders/mutations.out`).
the ranges' problems all come before the pairs' | the header: "What to say, in this order": a test, and a reader, can then compare the whole list. The test expects range 0's, range 1's and range 2's sentences, then the pair's: "range 0 is empty", "range 1, bytes 900 to 1100, ...", "range 2, bytes 950 to 1050, ...", "ranges 1 and 2 both write bytes 950 to 1050". The pairs asked before the ranges is caught (`renders/mutations.out`).

@checks The GPU test, "On the GPU: six frames, two in flight, every object drawn where it is", runs Steps 7 and 8 too: it checks each frame's ranges with `ValidateRanges`, then draws from the slot's copy. If it reports pixels unlike the scene on some frames, look at which slot's bits Step 8 clears. Without a GPU it is skipped, and says so.

@hint
`std::to_string` turns each number into text. For the pairs, two loops, `j` from `i + 1`; `std::max` of the two offsets
gives `from`, and `std::min` of what each range has left from there, `size - (from - offset)`, how many bytes they
share. No sum is compared anywhere, since near 2^64 `offset + size` wraps; the sum is made only to print an end. It wrapped
when `sum < offset`. Then `last = 6 + sum % 10` (6 to 15), the tens are `1844674407370955161 + sum / 10 + last / 10`
(the `last / 10` is the carry, 0 or 1), and the digit after them is `last % 10`.

@pseudo
UploadBytes(ranges): the sum of r.size over the ranges

ValidateRanges(ranges, bufferSize):
    problems = []
    for each range i, in order:
        if size is 0:
            add "range I is empty"
        if size > bufferSize or offset > bufferSize - size:
            add "range I, bytes OFFSET to END, runs past the buffer's SIZE"
    for each pair i < j:
        from = max(offset i, offset j)
        if from - offset i < size i and from - offset j < size j:
            left i = size i - (from - offset i)
            left j = size j - (from - offset j)
            add "ranges I and J both write bytes FROM to TO"
    return problems

TO is from + the smaller of left i and left j. No sum is compared, since it
can wrap; END and TO are written exactly, even past 2^64 - 1:

end as text(offset, size):
    sum = offset + size                      (wraps past 2^64 - 1)
    if sum >= offset: return the sum as text (it did not wrap)
    last = 6 + sum mod 10                    (6 to 15; 2^64 ends in 6)
    tens = 1844674407370955161 + sum / 10 + last / 10
    return tens as text, then the digit last mod 10

@mine

@seen

# Run the tests

## Step 10 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 106)
TestEngine.bat 106
REM this lesson and every one before it
TestEngine.bat 106 upto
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

The maintainer made 38 small changes to the reference implementation's code for this lesson, one at a time, and ran
these tests on each (`renders/mutations.py`; its output, `renders/mutations.out`, 22 tests in each run: the 18 here and
the 4 of TestCraft.cpp, linked into every run). 36 were caught: 34 by a test that failed, one by the sanitizer, one by
a crash. One does not compile, as Step 9's rules say: `noexcept` left out of `UploadBytes`. One passes, as Step 9's rules
say: an empty list called a problem, which no test hands to `ValidateRanges`.

The one the sanitizer caught, a write one past the tracker's array, was built with the flags of `TestEngine.sh`'s sanitize mode (the
reference implementation's code only; the tests' objects plain), and AddressSanitizer stopped the run
("heap-buffer-overflow"). Two leave a slot of 32 or more unchecked, each
run with and without the sanitizers, and all four runs failed the tests: C++ leaves a shift by 32 undefined, and on
x86-64, where they were run, a shift by 32 came out as a shift by 0 and read slot 0's bit. On another machine that is
not promised. A build with the flags of `TestEngine.sh`'s sanitize mode names such a shift: that build of `IsStale` with its slot
unchecked printed "runtime error: shift exponent 32 is too large for 32-bit type 'unsigned int'" (UBSan;
`renders/kept_stale_sanitize.out`). `TestEngine.bat`'s sanitize mode has AddressSanitizer only, no UBSan, and was not
run here. The crash: Step 8's guard left out stopped the run in "Object 0 starts the first range, whatever maxGap is"
with a segmentation fault, and the test program said so: "CRASHED", then "16 not run: the run stopped at the crash"
(`renders/kept_first_range_guard.out`).

@box At work
A renderer's scene update runs every frame, between the simulation and the draw: the simulation marks what [[moved]], and
each frame's slot takes its uploads into a staging area of its own, since with frames in flight the CPU writes the next
frame's while the GPU copies this one's. The measurement here waited for each frame to finish, so one staging buffer was
enough for it; a renderer that overlaps its frames needs one for each slot, as Lesson 37's ring has one of everything.
@end

# Where this shows up next

- [Lesson 107](lesson:107) is debugging work the CPU never issued.
