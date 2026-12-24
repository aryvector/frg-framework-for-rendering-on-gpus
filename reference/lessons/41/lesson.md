lesson: 41
title: Bindless descriptor indexing
emoji: 🎟️
kind: Engine
time: about an hour and a quarter: ten minutes of warm-up, thirty of reading with measurements, then four steps, each checked.
shape: 4

# Warm-up

One fixit from Lesson 40, about ten minutes. A colleague's mirror shows a dark wall where the warm one should be:
before you open a hint, say which way the eye's ray arrives at the surface.

@fixit 40a

# Before you start

@outcome
How a renderer gives every texture a numbered slot in one table, and why a slot given back waits before it is handed
out again. Measured: a slot reused too early, read wrong by {os|15|13} frames of 16 with the validation layer silent; what the
waiting costs in slots; a slot released twice. Your FRG gains the 7 functions of `BindlessIndexAllocator`; its 8 tests
need no GPU.

**Time:** about an hour and a quarter. Ten minutes of warm-up, thirty of reading with measurements, then four steps,
each checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · An index instead of a binding {background}

**What it is for.** Up to now a draw that wants a texture binds a descriptor set holding it (Lesson 30, Steps 1 and
2). A *descriptor* is a small record that tells a shader where one resource is; a *descriptor set* is a group of them,
bound together for a draw. A scene with hundreds of textures then binds hundreds of sets, one draw at a time.

**Where it sits.** The other way, called *bindless*, puts every texture in one table: one large array of descriptors
in one set, bound once.

A texture's place in the array is its *slot*, numbered from 0: in the figure, slot 0 holds the brick texture and slot
1 the grass. A draw carries only its texture's slot number, in a push constant (Lesson 04, Step 1: a small block of
data handed to a draw directly). The wall's draw carries 0:

@figure table

Lesson 42 builds the table. This lesson is the bookkeeping beside it: which slot is free, and when a slot given back
may be handed out again.

**One slot, by numbers.** The GPU reads whatever slot 0 holds when it runs the wall's draw. With frames in flight,
that is late (Lesson 37, Step 1): the CPU records frame k + 1 while the GPU still runs frame k. A frame whose work is
submitted but not finished is *in flight*.

## Step 2 · Three states for every slot {background}

A slot is *free*, *in use* by a texture, or *pending*: given back, but perhaps still read by a frame in flight. Giving
a slot back is called *releasing* it.

@figure states

Pending is Lesson 37's rule applied to a number. Lesson 37, Step 2: what the CPU writes for a frame is not written
again until the frame that read it has finished. A slot is written when a texture is given it, so a slot given back
goes to no other texture until then. A function called `EndFrame` counts the frames, once a frame. The rule is:
**a slot released during frame N may be handed out again from frame N + D**. D is how many frames a released slot
waits: its *deferral*. The class's header calls D `framesInFlight`, but it is a wait, not a count of frames in flight.
Steps 3 and 4 measure how large D must be with 2 frames in flight.

## Step 3 · Reused too early, measured {background}

A small program, `renders/measure41.cpp`, runs two frames in flight. Each frame first waits for the fence of the frame
two before it (Lesson 37, Step 1). A fence is what the GPU signals when a submission has finished. Its table is a
stand-in for Lesson 42's: a host-visible buffer of numbers, one per slot, mapped so the CPU writes it through a
pointer (Lesson 11, Step 5). Frame k takes a slot with `Acquire`, writes k into it, records slow GPU work, then a
"draw" that copies the slot's number into frame k's result, submits, and releases the slot. The allocator defers a
released slot's reuse by 0, 1 or 2 frames:

@terminal renders/make.out 1-15

@figure timeline

Deferred by 0 or 1, every texture got slot 0, and {os|15 frames|13 or 14 frames} of 16 drew the next frame's texture: frame k + 1 wrote into
slot 0 before frame k's draw ran. Deferred by 1, a slot released in frame k is free as frame k ends, while frame k is
still in flight. Deferred by 2, the frames took slots 0 and 1 in turn, and each drew its own texture. So a slot
released in the frame of its last draw needs a deferral of 2.

The validation layer 1.4.357 reported nothing to FRG's messenger, with synchronization validation on (Lesson 26,
Step 2: the part of the layer that reports two GPU accesses nothing orders). The messenger takes warnings and errors
and stops no call. The early write is the CPU's, through mapped memory: not a GPU access, as Lesson 37, Step 2 found.

@details Deeper: the program, and what its runs show
Each frame takes one of two frame slots in turn (Lesson 36, Step 4: a command buffer and a fence that every second
frame uses). The slow work is 12 clears of a 1024 by 1024 image. The program needs the reference engine, which is not
in your copy; its output is `renders/make.out`.

Which frames read wrong is a matter of timing. {os|A second run gave the same lines (`renders/make.run2.out`); another
machine need not.|Another run, or another
machine, need not give the same lines.} Only the course's GPU, lavapipe, was measured.

The program makes its instance with FRG's own messenger (Lesson 10, Step 24). The messenger asks the layer for
warnings and errors, puts each message in the log under "Validation", and returns `VK_FALSE`, so it stops no call.
The program counts those records after each run. That synchronization validation was on is shown by a hazard made on
purpose in the same program; the second line is the layer the loader found:

@terminal renders/make.out 31-31

@terminal renders/make.out 40-40

Lesson 42, Step 4 reuses a slot too early with a real descriptor.
@end

## Step 4 · Counted from the release {background}

The rule counts from the release, not from the last draw. The same runs, each texture released a frame after its draw,
before the next frame's `Acquire`:

@terminal renders/make.out 16-30

Now deferring by 1 is enough. Texture k, last read by frame k and released in frame k + 1, is handed out again in
frame k + 2. That frame first waited for frame k's fence. So with 2 frames in flight a deferral of 2 is safe whenever
the release comes in the frame of the last draw or later, and a release a frame later needs only 1. The frame loop
calls `EndFrame` once a frame, after the frame's last release, and a frame's `Acquire` only after that frame's fence
wait.

## Step 5 · What waiting costs {background}

100 textures live, 5 of them replaced every frame, for 1,000 frames. The allocator runs alone, no GPU, in the same
program:

@terminal renders/make.out 32-36

Each frame of deferral costs 5 slots, the 5 released in each frame. So a table is sized for the textures live at once,
plus those replaced per frame times the deferral.

## Step 6 · A slot released twice {background}

Two owners of one texture both give its slot back. The same program, with a deferral of 0, so a release frees at once:

@terminal renders/make.out 37-39

The heading's "0 frames in flight" is that deferral of 0. This lesson's class remembers, per slot, whether it is
handed out, and refuses the second release. The last line is a model, a plain *free list* (Lesson 11, Step 2: the
record of what is free) in the same program. The slot goes on the list twice, and the next two textures get the same
slot. With one slot for two textures, the second's write replaces the first's (reasoned, not run).

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Descriptors/BindlessIndex.cpp` (new) | the 7 functions of `BindlessIndexAllocator` | 8 to 11 |

The class is declared in `frg/include/Descriptors/BindlessIndex.hpp`, with its members and their starting values:

| Member | What it holds | Starts at |
|---|---|---|
| `capacity_` | the number of slots in the table | 0 |
| `framesInFlight_` | how many frames a released slot waits | 2 |
| `nextUnused_` | the first slot never handed out | 0 |
| `frame_` | the frame count, which `EndFrame` adds 1 to; 64 bits | 0 |
| `free_` | slots given back and safe again | empty |
| `pending_` | slots given back and still waiting, each a `PendingSlot` of `index` and `releasedOnFrame` | empty |
| `held_` | a `std::vector<bool>`, one entry per slot, true while the slot is handed out | empty |
| `inUse_` | how many slots are handed out now | 0 |

The file starts with its module's `Pch.hpp`, then `<Descriptors/BindlessIndex.hpp>`, and puts its functions in
`namespace FRG::Descriptors` (`frg/src/README.md` shows the shape). It names nothing from another module, so it needs
no `using namespace` line. Run `TestEngine.bat 41` before writing anything. Every test waits for the constructor, and
the list at the end names all seven functions:

@terminal sim/step-0.txt 23-37

# Part 3 · Build it

## Step 8 · The constructor and the counts {quick sim=8} `BindlessIndexAllocator(uint32_t capacity, uint32_t framesInFlight);   uint32_t Capacity() const noexcept;   uint32_t InUse() const noexcept;   uint32_t Pending() const noexcept;`

The constructor makes the bookkeeping for a table of `capacity` slots, whose slots, once given back, wait
`framesInFlight` frames. Three counts report it.

```
BindlessIndexAllocator slots{4u, 2u};   // a table of 4 slots; a slot given back waits 2 frames
uint32_t c = slots.Capacity();          // c: 4
uint32_t u = slots.InUse();             // u: 0: nothing handed out yet
uint32_t p = slots.Pending();           // p: 0: nothing given back yet
```

**The contract.** The constructor keeps both numbers and makes `held_` one `false` per slot; every other member keeps
its starting value. `Capacity` is the capacity, `InUse` the slots handed out now, `Pending` the entries of `pending_`.

@byhand
Q: A constructor that keeps only the capacity. What does an allocator made with a deferral of 0 then wait?
A: 2 frames, the header's starting value of `framesInFlight_`. "Zero frames in flight reuses immediately" fails, and so does "Reclaimed slots are preferred over unused space", made with 1.
Q: `held_{capacity, false}` in place of round brackets?
A: Braces ask for a list of two `bool`s, and `capacity` cannot become a `bool` in braces. {os|MSVC 19.51 refuses it: `error C2398: Element '1': conversion from 'uint32_t' to 'bool' requires a narrowing conversion`.|MSVC 19.51 refuses it. GCC 16.2 only warns (`narrowing conversion`), and makes a `held_` of two entries, whatever the capacity: "A slot that is not in use cannot be released" then reads past its end, and is reported as `CRASHED` (`renders/mutations.out`).}
Q: Two of four slots handed out, one given back with a deferral of 2. What do `InUse` and `Pending` say? And an `InUse` that returns `nextUnused_`?
A: 1 and 1. `nextUnused_` is 2, the slots ever handed out: "In-use and pending counts stay honest" expects 1.

**Write** the constructor and the three counts in `BindlessIndex.cpp`.

@details Need a reminder? The member initialiser list
The part after the constructor's colon gives each member its value before the body runs, so the body can be empty.
Lesson 01, Step 5 wrote one for `UniqueHandle`.
@end

@nudge
Which members does the header leave without the value this table needs? Which of them depend on the two numbers given?

@nudge
`held_` is a `std::vector<bool>`. Which of its constructors makes a given number of entries, all one value, and in
which order does it take the two?

@nudge
`pending_.size()` is a `std::size_t`. What does `Pending` return?

@mine

@seen Every test also calls `Acquire`, so each now waits for it.

## Step 9 · Acquire {quick sim=9} `std::optional<uint32_t> Acquire();`

`Acquire` hands a texture a slot nobody holds. A slot comes from one of two places: the free list, `free_` (given
back, and safe again), or `nextUnused_` (never handed out). When neither has one, the table is full.

```
BindlessIndexAllocator slots{2u, 0u};          // a table of 2 slots
std::optional<uint32_t> a = slots.Acquire();   // a: 0, the first slot never handed out.   InUse(): 1
std::optional<uint32_t> b = slots.Acquire();   // b: 1.   InUse(): 2
std::optional<uint32_t> c = slots.Acquire();   // c: empty: the table is full
```

**The contract.** A slot from `free_` first, taken off the list; else `nextUnused_`, which then goes up by 1; else
`std::nullopt`. The slot handed out is marked in `held_` and counted in `inUse_`.

One more case: slot 0 given back and safe again (Steps 10 and 11), slot 1 never handed out. `Acquire` gives 0. A slot
given back comes first, or a long run creeps through the whole table while freed slots sit idle (the header's rule).

@byhand
Q: A version that reads the free list's last slot and leaves it there. A table of 4, a deferral of 0: slot 0 handed out and given back, then two `Acquire`s?
A: 0 and 0: one slot for two textures. "A slot that is not in use cannot be released" expects two different slots.
Q: A version that answers a full table with `capacity_` instead of nothing. What is `c`?
A: 2: a slot past the end of the table, so the shader would read outside the array (reasoned, not run). "A full table refuses rather than overflowing" fails.
Q: A version that never sets `held_` for the slot it hands out. What does `Release` (Step 10) say of every slot?
A: `false`: not handed out. All six tests that give a slot back fail.

**Write** `Acquire`.

@details Need a reminder? std::optional
`std::optional<uint32_t>` holds a number, or nothing (Lesson 11, Step 2). `return 5u;` gives one that holds 5, and
`return std::nullopt;` one that holds nothing. `if (a)` asks which; `a == 0u` is true only when it holds 0.
@end

@nudge
Which of the two places do you look in first, and why does the header care?

@nudge
A slot taken from `free_` is out now. What must happen to its entry on the list?

@mine

@seen

## Step 10 · Release {think sim=10} `bool Release(uint32_t index);`

`Release` takes a slot back from a texture that no longer needs it. It refuses a slot that is not handed out: outside
the table, never handed out, or released already (Step 6).

```
BindlessIndexAllocator slots{4u, 2u};          // a slot given back waits 2 frames
std::optional<uint32_t> a = slots.Acquire();   // a: 0.   InUse(): 1
bool ok = slots.Release(*a);                   // ok: true.   InUse(): 0, Pending(): 1
bool again = slots.Release(*a);                // again: false: slot 0 is not handed out. Nothing changes
std::optional<uint32_t> b = slots.Acquire();   // b: 1: slot 0 still waits
```

**The contract.** A slot handed out: `true`, no longer held, one fewer in use, and onto `pending_` with `frame_` as its
release frame, or straight onto `free_` when it is already safe. Any other slot: `false`, and nothing changes.

"Already safe" is `EndFrame`'s own test (Step 11): `frame_` has reached the release frame plus `framesInFlight_`.

Further cases, each from a new table of 4:

| What happens first | The call | Gives |
|---|---|---|
| a deferral of 0; slot 0 handed out | `Release(0)`, then `Acquire()` | `true`, `Pending()` 0, then slot 0 again |
| nothing handed out | `Release(3)` | `false`: never handed out |
| nothing handed out | `Release(4)` | `false`: outside the table |

@byhand
Q: Released now, the release frame is `frame_` itself. With what deferral is the slot already safe?
A: Only 0: `frame_` is at least `frame_ + framesInFlight_` only when `framesInFlight_` is 0. So asking `EndFrame`'s test gives "free at once" with a deferral of 0, and needs no special case: "Release applies the same rule" (the header).
Q: A version with no `held_` check, a deferral of 0: slot 0 handed out, released twice, then two `Acquire`s?
A: Both `true`; then 0 and 0, Step 6's bug. "A slot that is not in use cannot be released" fails.
Q: A version that forgets to take 1 from `inUse_`. One slot handed out and given back, then two handed out: `InUse()`?
A: 3 where it should be 2. "In-use and pending counts stay honest" fails, and so does "A slot that is not in use cannot be released".
Q: A version that writes 0 as the release frame. A slot released during frame 5, a deferral of 2: from which frame is it free?
A: From frame 6, the next `EndFrame`, where the rule says 7. Every test releases during frame 0, so all 8 pass: this one is checked only by reading it.

**Also required.** Ask whether the index is inside the table before reading `held_[index]`: for `Release(4)` that read
would be past the vector's end, which C++ leaves undefined{os| (reasoned, not run)|}. Asked the other way round, {os|all 8 tests
still pass (`renders/mutations.out`): this one is checked only by reading it.|the read
stops the program here: in a build without optimisation, GCC's library checks the index. "A slot that is not in use
cannot be released" is reported as `CRASHED` (`renders/mutations.out`).}

**Write** `Release`.

@nudge
Two things decide whether a slot is out: is the index inside the table, and what does `held_` say. Which one must be
asked first, and how does `||` let one guard the other?

@nudge
Where does a slot go when it is safe at once, and where otherwise? What does `pending_` need to remember about it?

@mine

@seen

## Step 11 · EndFrame {think sim=11} `void EndFrame();`

The frame loop calls `EndFrame` once a frame, after the frame's last `Release` and before the next frame's first
`Acquire` (Step 4). It counts one more frame and frees the pending slots that are now safe.

```
BindlessIndexAllocator slots{4u, 2u};          // a slot given back waits 2 frames
std::optional<uint32_t> a = slots.Acquire();   // a: 0
bool ok = slots.Release(*a);                   // released during frame 0.   Pending(): 1
slots.EndFrame();                              // frame 1.   Pending(): 1: frame 0 may still be in flight
slots.EndFrame();                              // frame 2 = 0 + 2.   Pending(): 0: slot 0 is free
std::optional<uint32_t> b = slots.Acquire();   // b: 0, from the free list.   InUse(): 1
```

**The contract.** `frame_` goes up by 1 first. Then each pending slot with `frame_` at least its release frame plus
`framesInFlight_` [[moves]] to `free_`; the others stay pending, and `inUse_` is not touched.

@byhand
Q: A version that compares first and counts the frame after. In the trace, what is `Pending()` after the second `EndFrame`?
A: 1: every slot waits a frame longer. Three tests fail, among them "A released slot becomes reusable after enough frames", which expects 0 there.
Q: The same trace with `>` in place of `>=`?
A: 1 again: at exactly frame 2 the frames that could read slot 0 have finished (Steps 3 and 4), and `>` keeps it a frame longer. The same three tests fail.
Q: A version that also takes 1 from `inUse_` for each slot it frees. Two slots handed out, one given back, two `EndFrame`s: `InUse()`?
A: 0 where it should be 1: `Release` already counted that slot out. "In-use and pending counts stay honest" fails.
Q: A walk that erases each freed entry from `pending_` as it goes and then steps on. Three slots released in one frame, all safe at once: how many stay pending?
A: 1: after each erase the next entry moves into the place just walked, and the step skips it. No test has two slots pending at once, so all 8 pass (`renders/mutations.out`): checked only by reading it.

**Write** `EndFrame`.

@nudge
The frame that starts now is the one a slot is compared against. So which comes first, the count or the comparison?

@nudge
Removing entries from a vector while walking it skips some. Where else could the slots that stay go, so that the walk
removes nothing?

@mine

@seen

# Run the tests

## Step 12 · Run the tests {quick}

```
cd frg
TestEngine.bat 41
TestEngine.bat 41 upto
```

The first line runs this lesson's tests, the second this lesson's and every one before it.

@tests
Slots are handed out from the start | 0, then 1, and the capacity
A full table refuses rather than overflowing | nothing from a full table
A released slot is not reused immediately | `Pending()` 1, and another slot handed out
A released slot becomes reusable after enough frames | free from frame N + 2, not before
Reclaimed slots are preferred over unused space | the free list first
In-use and pending counts stay honest | `InUse` and `Pending` through a release and two frames
Zero frames in flight reuses immediately | free at once, in `Release`
A slot that is not in use cannot be released | twice, never handed out, outside the table

**Done when** all 8 pass, and `TestEngine.bat 41 upto` passes too. None needs a GPU.

@box At work
Texture slots, query indices and entity [[handles]] are all numbers handed out and given back. Step 3's bug passes a
test that checks only counts and ranges, since both stay right, and each wrong picture lasts one frame. A test for it
checks when a number may come back, as this lesson's tests do with `Pending`.
@end

# Going deeper

@details A generation per slot
Keep a counter per slot, add 1 to it each time the slot is released, and hand out the pair (slot, generation). Whoever
holds an old pair can be told that its texture is gone, because the slot's counter has [[moved]] on. The GPU still reads
by slot alone, so this catches CPU-side mistakes only, such as using a slot after its release.
@end

@details Why the frame count is 64 bits
At 60 frames a second a 32-bit count wraps to 0 after 2^32 / 60 seconds, about 828 days (arithmetic; Lesson 37, Step
6). Near the wrap, a release frame plus the deferral would pass the top and come back small: a slot would come free
too early, Step 3's bug, or never. `releasedOnFrame + framesInFlight_` adds a 32-bit number to a 64-bit one, so the
sum is 64-bit too. Both are reasoned, not run: no trace here makes a 32-bit count.
@end

# Where this shows up next

- [Lesson 42](lesson:42) builds the table these slots number: one descriptor set, its binding flags, and the writes
  that put a texture in a slot.
