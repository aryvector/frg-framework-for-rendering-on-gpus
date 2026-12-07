lesson: 41
title: Bindless descriptor indexing
emoji: 🎟️
kind: Engine
time: about an hour and a quarter: ten minutes of warm-up, forty of reading with measurements, then four steps, each checked.

# Warm-up

One fixit from Lesson 40, about ten minutes. A colleague's mirror shows a dark wall where the warm one should be:
before you open a hint, say which way the eye's ray arrives at the surface.

@fixit 40a

# Before you start

@outcome
How a renderer gives every texture a numbered slot in one big table, and why a slot given back cannot be handed out
again at once. Measured (the first two on the course's GPU): a slot reused one frame too early, read wrong by almost
every frame with two frames in flight and the validation layer (version 1.4.357, through FRG's own messenger) silent,
synchronization validation included; deferring the reuse by the frames in flight, and no wrong frame; what the
deferral costs in slots; and a slot released twice, given to two textures. Your FRG gains the 7 functions
of `BindlessIndexAllocator`; all 8 tests run without a GPU.

**Time:** about an hour and a quarter: ten minutes of warm-up, forty of reading with measurements, then four steps,
each checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · An index instead of a binding {background}

Up to now a draw that wants a texture binds a descriptor set holding it (Lessons 30 and 31). With hundreds of
materials that is hundreds of sets, bound one draw at a time, and the draws sorted so that the binds are few. The
other way, called bindless, puts every texture in one table, one large array of descriptors in one set, bound once,
and gives each draw just the number of its texture's slot, in a push constant:

@figure table

Lesson 42 builds that table. This lesson is the bookkeeping beside it: which slot is free, who holds which, and when
a slot given back may be given out again. A number in a push constant is only a number. When the GPU runs the draw,
it reads whatever the slot holds at that moment, and with frames in flight (Lesson 37, Step 1) that moment comes
after the CPU has [[moved]] on to the next frame.

## Step 2 · Three states for every slot {background}

A slot is free, in use by a texture, or pending: given back, but perhaps still read by a frame in flight.

@figure states

The rule for pending is Lesson 37's, applied to a number. Lesson 37, Step 2 found that anything the CPU writes for a
frame must not be written again until the frame that read it has finished. A slot's contents are written when a
texture is given the slot, so the slot must not be given to another texture until every frame that could read it
has finished. With frames counted by `EndFrame`, a slot released during frame N may be handed out again at frame
N + framesInFlight.

## Step 3 · Reused too early, measured {background}

A frame loop like Lesson 37's, two frames in flight, each frame waiting for its frame slot's fence before it starts
(a frame slot, from Lessons 36 and 37: one of the two sets of command buffer and fence that the frames use in turn,
not a table slot). The
table is a stand-in for Lesson 42's: a host-visible buffer of numbers, where what a slot holds is written by the CPU
when a texture is given the slot, as a descriptor would be. Each frame streams a texture in: it acquires a slot from
this lesson's allocator, writes the texture's number into it, records some GPU work that takes a while (clears of a
1024 by 1024 image) and then a draw, here a copy of what the slot holds into the frame's own result. Each texture is
drawn in one frame only and released at the end of that frame, after its draw is submitted. The allocator defers
reuse by 0, 1 or 2 frames (it is made with framesInFlight 0, 1 or 2; the loop itself always keeps 2 frames in flight):

@terminal renders/make.out 1-15

@figure timeline

Deferred by 0 or by 1, every frame's texture got slot 0, and almost every frame drew the texture of the frame after
it: frame k + 1 wrote its texture into slot 0 before frame k's draw had run. How many is a matter of timing: a frame
reads wrong whenever the next frame's write lands before its draw, so another run or another machine need not give the
same count (a second run here gave 15 of 16 again, deferred by 0 and by 1). Deferred by 1, a slot released in frame
k comes free at that frame's own `EndFrame`, and frame k + 1 takes it while frame k is still in flight: one frame of
deferral is one too few when the release comes in the frame of the draw. The last frame, with no frame after it,
always read its own. Deferred by 2, the frames take slots 0 and 1 in turn, and every frame drew its own texture. These runs are on the course's software GPU; a real GPU was not measured
here.

The validation layer reported nothing, with synchronization validation on, as in Lesson 37, Step 2. The program makes
its instance with FRG's own messenger (Lesson 10, Step 24): it asks the layer for warnings and errors, puts each one in
the log, and returns `VK_FALSE`, so it stops no call; the program counts the layer's messages in the log after each
run. That synchronization validation was on, checked in the same program with a hazard made on purpose, and which
layer the loader found, printed at the end of the same run:

@terminal renders/make.out 31-31

@terminal renders/make.out 40-40

The layer checks the GPU's accesses against each other; the write that comes too early is the CPU's, through mapped
memory. With a real table, Lesson 42's, the write is a descriptor update, and Lesson 42 says what the layer checks
there.

## Step 4 · Counted from the release {background}

The rule counts from the frame in which the slot was released, not from the frame that last drew with it. Released a
frame after its draw, at the start of the next frame before that frame's `Acquire`, the same textures:

@terminal renders/make.out 16-30

Now a deferral of 1 is enough: texture k was last read by frame k, released in frame k + 1, and handed out again in
frame k + 2, which waited for frame k's fence before it began. A deferral of 2 is safe too, one frame longer than it
needs. So N + framesInFlight is safe whenever the release comes in the frame of the last draw or later, and the
allocator need not know which. Two things the rule relies on, which the frame loop must keep: `EndFrame` is called
once a frame, after the frame's last `Release`; and a frame's `Acquire` comes after that frame has waited for its
frame slot's fence. Deferred by 0, even the later release goes wrong: frame k + 1 releases texture k's slot and takes it
straight back, while frame k is still in flight.

## Step 5 · What waiting costs {background}

A slot that waits is a slot nobody can use. 100 textures live, 5 of them replaced every frame, for 1,000 frames, the
allocator alone with no GPU:

@terminal renders/make.out 32-36

The table needs 5 more slots for every frame of deferral: the 5 released each frame wait that many frames. So a
table is sized for the textures live at once plus those replaced per frame times the frames in flight, and the cost
is small next to drawing the wrong texture.

## Step 6 · A slot released twice {background}

Releasing a slot twice is an easy mistake: two pieces of code that both think they own a texture. With a plain free
list, both releases are taken, the slot is on the list twice, and the next two textures are given the same slot.
This lesson's class keeps, per slot, whether it is handed out, and refuses the second release. Released twice, then
two textures given slots, with 0 frames in flight so that a release frees at once:

@terminal renders/make.out 37-39

The second line is a model, a few lines of plain free list in the measuring program, not a GPU run: with it, both
textures get slot 0. With one slot for both, the second texture's write would replace the first's, and the first
texture's draws would show the second's picture (reasoned, not run). The class says `false` to the second release and
the two textures get slots 0 and 1. A slot outside the table, or never handed out, is refused the same way.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Descriptors/BindlessIndex.cpp` (new) | the 7 functions of `BindlessIndexAllocator` | 8 to 11 |

The class is declared in `frg/include/Descriptors/BindlessIndex.hpp`, with its members: `capacity_` and `framesInFlight_`,
the two numbers it is made with; `nextUnused_`, the first slot never handed out; `frame_`, the frame count `EndFrame`
advances; `free_`, the slots given back and safe again; `pending_`, the slots given back and still waiting, each with
`releasedOnFrame`; `held_`, one `bool` per slot, true while it is handed out; and `inUse_`, the count of those. The
file's functions go inside `namespace FRG::Descriptors`, the module's namespace (`frg/src/README.md`); they name nothing
from another module, so the file needs no `using namespace` line. Run `TestEngine.bat 41` (Linux:
`./TestEngine.sh 41`) before writing anything (output from Linux; MSVC prints the parameter types in its own words,
not run here):

@terminal sim/step-0.txt 22-36

# Part 3 · Build it

## Step 8 · The constructor and the counts {quick} `BindlessIndexAllocator(uint32_t capacity, uint32_t framesInFlight);   uint32_t Capacity() const noexcept;   uint32_t InUse() const noexcept;   uint32_t Pending() const noexcept;`

@job
The constructor makes the bookkeeping for a table of `capacity` slots, whose slots, once given back, wait
`framesInFlight` frames before they are handed out again (Step 2). Nothing is handed out yet. `Capacity` says how many
slots the table has, `InUse` how many are handed out now, and `Pending` how many were given back and are still
waiting. They go in `BindlessIndex.cpp`, a new file (Step 7).

@idea
1. **Most of the starting state is written already.** The header gives every member its starting value: no slot
   handed out (`nextUnused_` 0, `inUse_` 0), frame 0, both lists empty. So the constructor keeps only the two numbers
   it is given: the capacity, which `Capacity` reports, and the frames in flight, which `Release` and `EndFrame`
   (Steps 10 and 11) wait by.
2. **One member's size depends on them.** `held_`, one `bool` per slot, all false: nothing is handed out yet.
   `Acquire` writes it and `Release` reads it for any slot below the capacity, so it needs exactly that many entries.
   `std::vector<bool>` has a constructor that takes a count and a value, and only round brackets call it: braces ask
   for a list of two `bool`s.
3. **Each count is read from where it is already kept.** The pending slots are the entries of `pending_`, so its size
   is the count, and nothing can let the two disagree. The slots in use are spread over `held_`, and counting its
   trues would read the whole table each time; so `Acquire` and `Release` keep a counter, `inUse_`, as they go
   (Steps 9 and 10), and `InUse` reads it.

@plan
1. In `BindlessIndex.cpp`, inside `FRG::Descriptors`, the constructor: in its initialiser list, keep the capacity in
   `capacity_` and the frames in flight in `framesInFlight_`, and make `held_` with round brackets, the capacity's
   count of `false`. The body stays empty.
2. `Capacity` returns `capacity_`; `InUse` returns `inUse_`.
3. `Pending` returns the number of entries in `pending_`, converted to `uint32_t`.

@rules
the two numbers given are kept: the capacity in `capacity_`, the frames in flight in `framesInFlight_` | `Capacity()` reports the first: the test expects 4 from an allocator made with 4. The second is what Steps 10 and 11 wait by: with the header's starting value of 2 left in its place, two tests fail (renders/mutations.out): "Zero frames in flight reuses immediately", made with 0, and "Reclaimed slots are preferred over unused space", made with 1, whose slot then waits a frame longer.
`held_` has one entry per slot, all false, made with round brackets | `Acquire` and `Release` read and write it for any slot below the capacity (Steps 9 and 10). Braces ask for a list of two `bool`s: g++ warns that the count is narrowed and builds a vector of 2, clang refuses it (both checked here, g++ 13.3 and clang 18.1; MSVC not run here). With the braces, all 8 tests still pass (renders/mutations.out): no test hands out a slot above 1, and the one read past the vector's end, `Release(3)`'s, is undefined behaviour that happened to give the `false` the test expects. So this rule is checked only by reading it, and by g++'s warning.
`Pending()` is the number of entries in `pending_` | the header: the slots "released but not yet eligible for reuse". "A released slot is not reused immediately" expects 1 after one release with 2 frames in flight; counting the free list instead fails it.
`InUse()` is the number of slots handed out now | "In-use and pending counts stay honest" expects 2, then 1 after one of the two is given back, and 1 still after two `EndFrame`s; the number of slots ever handed out fails it.

@checks

@hint
`std::vector<bool>` has a constructor that takes a count and a value; in the initialiser list, `held_(capacity, false)`
calls it, and `held_{capacity, false}` would not. `pending_.size()` is a `std::size_t`: a `static_cast<uint32_t>` turns
it into the type `Pending` returns.

@pseudo
constructor(capacity, framesInFlight):
    capacity_ = capacity;  framesInFlight_ = framesInFlight
    held_ = capacity entries, each false      (round brackets)
    every other member keeps its starting value from the header

Capacity = capacity_
InUse    = inUse_
Pending  = the number of entries in pending_, as a uint32_t

@mine

@seen None of 8 yet: every test also asks for `Acquire`, and the waiting lines now name it instead of the constructor.

## Step 9 · Acquire {quick} `std::optional<uint32_t> Acquire();`

@job
Hand a texture a slot nobody holds, and mark the slot as handed out. When there is no slot to give, answer with
nothing, `std::nullopt`: a full table is an ordinary answer, not an error.

@idea
1. **Two places a slot can come from.** One given back and safe again, on `free_`; or one never handed out, from
   `nextUnused_` up to the capacity.
2. **The free list first.** The header's rule: a slot that came back is handed out before a new one, so the table
   stays as small as it can. Otherwise a long run creeps through the whole table while freed slots sit idle. A slot
   taken from the free list comes off it: left there, it would be handed out twice.
3. **New slots in order, from 0.** The number goes into a push constant (Step 1), so small and dense is best:
   `nextUnused_` is the next one, and goes up by 1 each time.
4. **Full is an answer, not an error.** With nothing on the free list and no slot left below the capacity, the answer
   is `std::nullopt`, which the caller must handle. A slot past the end would make the shader read outside the array.
5. **Whatever it was, the slot is now out.** `held_` says so for that slot, and `inUse_` goes up by 1: `Release`
   (Step 10) asks `held_` whether a slot is really out, and `InUse` reads the counter. The figure is the two checks.

@figure acquire_flow

@plan
1. In `BindlessIndex.cpp`, `Acquire`: if `free_` is not empty, take its last entry and remove it from the list.
2. Otherwise, if `nextUnused_` is below `capacity_`, take `nextUnused_` and add 1 to it.
3. Otherwise return `std::nullopt`.
4. Set the slot's entry in `held_` to true, add 1 to `inUse_`, and return the slot.

@rules
a slot from `free_` first, and only then one never handed out | the header's rule. "Reclaimed slots are preferred over unused space", which passes in Step 11, gives slot 0 back in a table of 100 and expects 0, not 1, from the next `Acquire`: with a new slot taken first it gets 1.
slots never handed out go in order, from 0 | the test expects 0, then 1; slots counted from 1 fail it.
a slot taken from `free_` comes off it | left on the list, it would be handed out twice: "A slot that is not in use cannot be released" gives one slot back with no frames in flight and expects the next two slots to differ, and fails when the slot stays on the list. Which freed slot is taken first does not matter, and no test has two on the list at once.
full: `std::nullopt` | the header: "the index, or nothing when the table is full". The test makes a table of 2 and expects two slots, then none; handing out the slot past the end fails it.
the slot given: `held_` true for it, and `inUse_` one more | `Release` asks `held_` whether the slot is really out: not marked, every release is refused, and all six tests that give a slot back fail (renders/mutations.out). The test expects `InUse()` 2 after two slots.

@checks

@hint
A function returning `std::optional<uint32_t>` can `return index;` with a plain `uint32_t`, and `return std::nullopt;`
for none. `free_.back()` reads the last entry and `free_.pop_back()` removes it: the end of a vector is the cheap end
to take from. A slot never handed out is `nextUnused_` itself: take it, then add 1 to `nextUnused_`. The test compares
`allocator.Acquire() == 0u`: an optional equals a value only when it holds it.

@pseudo
Acquire():
    if free_ is not empty:
        index = the last entry of free_; remove it from free_
    else if nextUnused_ < capacity_:
        index = nextUnused_;  nextUnused_ += 1
    else:
        return nothing (std::nullopt)
    held_[index] = true;  inUse_ += 1
    return index

@mine

@seen Two of 8: slots come from the start, 0 then 1, and a full table refuses.

## Step 10 · Release {think} `bool Release(uint32_t index);`

@job
Take a slot back from a texture that no longer needs it, and answer `true`. Refuse a slot that is not handed out,
whether outside the table, never handed out, or released already (Step 6): answer `false` and change nothing. A slot
taken back waits, pending, until every frame that could still read it has finished (Step 2), unless no frame is in
flight: then it is free at once.

@idea
1. **Is this slot out at all?** `held_` knows, but only for a slot inside the table: so the range is asked first, and
   the vector is never read past its end. A slot that is not out (outside the table, never handed out, or released
   already) is refused, with `false`, and nothing changes: a second release would put the slot on the free list
   twice, and two textures would get it (Step 6).
2. **Take it back.** `held_` false for it, and `inUse_` one less.
3. **Is it safe to hand out again already?** That is the question `EndFrame` asks of every pending slot (Step 11),
   counted from the frame of the release (Step 4): safe once the frame count reaches the release frame plus the frames
   in flight. Released now, the release frame is `frame_` itself, so the answer is yes exactly when there are no frames
   in flight. Asking `EndFrame`'s own question, rather than writing a special case for 0, keeps the two agreeing; the
   header says so ("Release applies the same rule"). `frame_` is 64-bit (the header), so the sum cannot wrap.
4. **Free now, or pending.** Safe: onto `free_`. Otherwise onto `pending_`, as a `PendingSlot` (the header's small
   struct) of the slot and the frame of its release, which `EndFrame` compares against.
5. **The answer is a `bool`.** The header marks `Release` `[[nodiscard]]`, so the compiler warns a caller who ignores
   it: the caller learns of its own bug. The figure is this order.

@figure release_flow

@plan
1. In `BindlessIndex.cpp`, `Release`: if the index is not below `capacity_`, or its entry in `held_` is false, return
   `false`. Ask the range first.
2. Set the slot's entry in `held_` to false and take 1 from `inUse_`.
3. If `frame_` is at least `frame_` plus `framesInFlight_`, add the slot to `free_`; otherwise add a `PendingSlot` of
   the slot and `frame_` to `pending_`.
4. Return `true`.

@rules
a slot not in use is refused: `false`, and nothing changes | the header's rule: a second release would put one slot on the free list twice. The test releases one slot twice and expects `false` the second time, then two slots that differ; then `false` for slot 3 (never handed out) and slot 4 (outside a table of 4), and `InUse()` still 2. Without asking `held_`, it fails.
`index >= capacity_` is asked before `held_[index]` | so that the vector is never read past its end: the test's slot 4 is one past it, and a read there is undefined behaviour, not a sure failure. Asked the other way round, every test still passes (renders/mutations.out): checked only by reading it.
a slot taken back: `held_` false for it, and `inUse_` one less | "A slot that is not in use cannot be released" acquires one slot, gives it back, acquires two, and expects `InUse()` 2 (3 if `Release` did not count down). The counts test, which passes in Step 11, also expects `InUse()` 1 and `Pending()` 1 after giving back one of two slots, with 2 frames in flight.
safe at once exactly when `frame_ >= frame_ + framesInFlight_`: then onto `free_`; otherwise onto `pending_` | the header: "Release applies the same rule, so with 0 frames in flight a slot is free the moment it is released". "Zero frames in flight reuses immediately" expects `Pending()` 0 and the same slot back from `Acquire`, and fails when every slot goes to `pending_`. With 2 frames in flight the test expects `Pending()` 1 and a different slot from the next `Acquire`.
the slot's `releasedOnFrame` is `frame_` | the header: a slot released during frame N is reusable at frame N + framesInFlight, so the count starts at the frame of the release (Step 4). Every test releases on frame 0, so writing 0 there passes them all (renders/mutations.out): checked only by reading it.

@checks

@hint
`PendingSlot` is the header's small struct of `index` and `releasedOnFrame`; `PendingSlot{index, frame_}` makes one.
`||` asks its left side first and stops there when it is true, which is what lets the range check guard the read of
`held_`.

@pseudo
Release(index):
    if index >= capacity_ or not held_[index]: return false
    held_[index] = false;  inUse_ -= 1
    if frame_ >= frame_ + framesInFlight_:    (EndFrame's rule)
        add index to free_                    (only with 0 in flight)
    else:
        add PendingSlot{index, frame_} to pending_
    return true

@mine

@seen Five of 8: a released slot is not reused at once, 0 frames in flight reuses at once, and a slot not in use cannot be released.

## Step 11 · EndFrame {think} `void EndFrame();`

@job
The frame loop calls `EndFrame` once a frame, after the frame's last `Release` and before the next frame's first
`Acquire` (Step 4). It counts one more frame, and puts every pending slot that is now safe on the free list; the slots
still waiting stay pending, and the slots in use are not touched.

@idea
1. **Count the frame first.** `EndFrame` ends frame N and starts N + 1, so the count goes up first, and the pending
   slots are compared against the new count: a slot released in frame N with 1 frame in flight is free from the frame
   that starts now.
2. **Each pending slot: safe yet?** A slot released in frame N is safe from frame N + framesInFlight (Step 2): at
   exactly that frame the frames that could read it have finished (Steps 3 and 4), so the test is "at least", and
   "more than" would keep it one frame longer than needed. `releasedOnFrame + framesInFlight_` adds a 32-bit number to
   the 64-bit one, so the sum is 64-bit too. The header keeps the frame count 64-bit: at 60 frames a second a 32-bit
   count wraps to 0 after about 828 days ([Lesson 37, Step 6](lesson:37#step-6)), and near the wrap a slot would come
   free too early, Step 3's bug, or never.
3. **The safe ones to the free list, the rest stay.** `inUse_` is not touched: `Release` counted these slots out
   already.
4. **Not erasing while walking.** Entries removed from a vector while a loop goes through it shift under the loop,
   and the one after each removed entry is skipped (it waits a frame longer). Gather the ones that stay in a new
   vector, and swap it in: one pass, and none skipped. No test has two slots pending at once, so a skipping walk passes
   them all (renders/mutations.out). The figure is the walk.

@figure endframe_flow

@plan
1. In `BindlessIndex.cpp`, `EndFrame`: add 1 to `frame_`.
2. Make an empty vector of `PendingSlot` for the slots that stay.
3. For each entry of `pending_`: if `frame_` is at least its release frame plus `framesInFlight_`, add its slot to
   `free_`; otherwise add the entry to the new vector.
4. Swap `pending_` with the new vector.

@rules
the frame count goes up first | the header: a slot released during frame N is reusable at frame N + framesInFlight. Counted after the comparison, every slot waits a frame longer: "A released slot becomes reusable after enough frames" expects `Pending()` 0 after the second `EndFrame`, and "Reclaimed slots are preferred over unused space" (1 frame in flight) the slot back after one; both fail, and so does the counts test, which expects `Pending()` 0 after two `EndFrame`s (renders/mutations.out).
a pending slot is safe when `frame_ >= releasedOnFrame + framesInFlight_` | the header: reusable at N + framesInFlight, and "anything sooner risks a draw in flight holding it". The test releases a slot with 2 frames in flight, and expects `Pending()` 1 after one `EndFrame`, 0 after two, and the same slot from the next `Acquire`; `>` in place of `>=` fails it.
a safe slot goes onto `free_`; the others stay in `pending_`; `inUse_` is not touched | the header: `EndFrame` [[moves]] "eligible slots to free". The counts test expects `Pending()` 0 and `InUse()` still 1 after two `EndFrame`s, and fails when `EndFrame` counts a freed slot out of `inUse_` again; "A released slot becomes reusable after enough frames" expects the slot back from `Acquire`, and fails when a safe slot is dropped instead of freed.

@checks

@hint
A range-for over `pending_` with `const PendingSlot&`, a local `std::vector<PendingSlot>` for the slots that stay, and
`std::vector::swap` at the end. `slot.releasedOnFrame + framesInFlight_` adds a 32-bit number to a 64-bit one, so the
sum is 64-bit.

@pseudo
EndFrame():
    frame_ += 1
    still = an empty vector of PendingSlot
    for each slot in pending_:
        if frame_ >= slot.releasedOnFrame + framesInFlight_:
            add slot.index to free_
        else:
            add slot to still
    swap pending_ with still

@mine

@seen All 8.

# Run the tests

## Step 12 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 41)
TestEngine.bat 41
REM this lesson and every one before it
TestEngine.bat 41 upto
```

@tests
Slots are handed out from the start | `nextUnused_`, `Capacity`, `InUse`
A full table refuses rather than overflowing | `std::nullopt`
A released slot is not reused immediately | `pending_`
A released slot becomes reusable after enough frames | `EndFrame`, `>=`
Reclaimed slots are preferred over unused space | the free list first
In-use and pending counts stay honest | `inUse_`, `Pending`
Zero frames in flight reuses immediately | the rule applied in `Release`
A slot that is not in use cannot be released | `held_`

**Done when** all 8 pass, and `TestEngine.bat 41 upto` passes too. None needs a GPU.

@box At work
Handing out numbers for things that come and go is everywhere in a renderer and its tests: texture slots, mesh [[ids]],
query indices, entity [[handles]]. The bug of Step 3 is the kind a test suite misses: every count is right and every
number in range, and each wrong picture lasts one frame, and comes only when the GPU runs behind the CPU (here, in
15 frames of 16). A test for it checks when a
number may come back, not just that it does, as this lesson's tests do with `Pending` and the frame count. A common
next step is a generation count kept beside each slot and handed out with the number, so that a draw holding a stale
number can be caught rather than drawing the wrong texture.
@end

# Going deeper

@details A generation per slot
Keep a counter per slot, add 1 to it each time the slot is released, and hand out the pair (slot, generation). Whoever
holds an old pair can be told that its texture is gone, because the slot's counter has [[moved]] on. The GPU still reads
by slot alone, so this catches CPU-side mistakes, such as using a handle after its release; the deferral of this
lesson is still what keeps the frames in flight safe.
@end

# Where this shows up next

- [Lesson 42](lesson:42) builds the table these slots number: one descriptor set, its binding flags, and the writes
  that put a texture in a slot.
