lesson: 74
title: The streaming allocator
emoji: 🚚
kind: Engine
time: about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then four steps, each checked.
shape: 4

# Warm-up

One fixit from Lesson 73, about ten minutes. A colleague's plan binds every tile of a sparse image and misses six.
Before you open a hint, work out how many tiles down level 1 of a 600-texel-high image is, with tiles of 128.

@fixit 73a

# Before you start

@outcome
What a streamer decides each frame, before freeing or loading anything: whether a load fits in a memory budget, what
to evict for it, whether it can ever fit, which mip level is worth loading. And the budget the device itself
reports. Measured first: the budget the course's GPU reports as memory is allocated and written. Then a model, run on
the CPU, of a camera swinging along a row of textures, and the bytes of each level of a texture. Your FRG gains seven
functions, in `Streaming.cpp`; 13 tests, one of which needs a GPU.

**Time:** about two hours. Ten minutes of warm-up, thirty-five of reading with measurements, then four steps, each
checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A budget, and what fills it {background}

**What it is for.** A game's world holds more textures than fit in memory at once. A
{{streamer|streamer|streamers|The part of a program that loads data while it runs, as it is needed, and frees what is no longer needed.}}
keeps in memory only what the camera needs now, and loads the rest as the camera travels.

**Where it sits.** The streamer chooses how many bytes its textures, tiles or buffers may take: its
{{budget|budget|budgets|The number of bytes a program lets one kind of data use; a load that would pass it must first make room.}}.
An item in memory now is
{{resident|resident|resident|In memory now, ready to be drawn from.}}.
Each frame, the textures the camera sees ask to be loaded. A load that fits in what is left of the budget is loaded. One
that does not needs room: something resident must go, an
{{eviction|eviction|evictions,evict,evicted,evicting|Freeing a resident item to make room for a load.}}.

**One load, by numbers.** Four resident items of 100 bytes fill a budget of 400, and a load of 250 more comes:

@figure budget

Item 4 was used by this frame, which the GPU is about to draw or still drawing. It is *in flight*, its memory still to
be read, so it cannot go (Step 4 counts that, and says why the oldest goes first). A load of 301 cannot fit with all
three others evicted, and a load of 401 never fits. Either is refused before anything is evicted for it, or the
evictions were for nothing (Step 3 counts them). And the level a texture is loaded at decides what the load costs in
the first place (Step 5).

## Step 2 · Measured: the device's own budget {background}

A device can report a budget too. Memory on a GPU comes in
{{memory heaps|memory heap|memory heaps,heap,heaps|One pool of memory a GPU offers, with its size in bytes; each memory type (Lesson 11, Step 5) takes its memory from one heap.}}
(Lesson 10, Step 27).
The extension `VK_EXT_memory_budget` gives two numbers for each heap. The specification (Vulkan-Docs 1.4.357) calls the
budget "a rough estimate of how much memory the process can allocate from that heap before allocations may fail or
cause performance degradation". The usage is "an estimate of how much memory the process is currently using in that
heap".

A program asks on the course's GPU, with validation layer 1.4.357 on. First it asks a device made without the
extension, then one made with it, while it allocates 64 MiB and then 256 MiB, writes each, and frees both. Beside
each answer it reads the machine's memory just before and just after the query: `total`, {os|Windows' physical memory|the machine's physical memory as `/proc/meminfo` gives it}, and
`available`, what of it is free for programs now. The numbers change on every run, so the program prints only how they
compare (all it printed is in `renders/make.out`):

@terminal renders/make.out 1-21

The course's GPU is lavapipe (llvmpipe, a GPU in software that runs on the CPU, Vulkan 1.4.318). Its one heap is the
machine's memory: {os|its size is `total`, and its budget is that size at every point. Its usage is `total` minus
`available`: what every program on the machine is using, not this process alone. So this budget is no guide to what a
streamer should spend.|its size is `total` at every point. Its budget is not that size, and its usage is not `total` minus
`available`, what every program on the machine is using. What the two numbers are instead, these lines do not say.} The rest of the lesson works with a budget the streamer chooses itself.

The layer reported no error ("the layer: nothing": the program's own messenger prints each error and lets the call go
on), and the query worked on the device made without the extension too.

@details Deeper: the device made without the extension, another GPU, and one run that said "no"
The query is a question to the physical device, which needs the extension listed, not enabled. The specification
(Vulkan-Docs 1.4.357, the chapter on extensions): "Physical-Device-Level functionality does not have any enabling
mechanism and can be used as long as the VkPhysicalDevice supports the device extension as determined by
vkEnumerateDeviceExtensionProperties." So the device's create call does not matter.

On a GPU with memory of its own, the budget may be below the heap's size and move as other programs take memory. The
specification says "The values returned in this structure are not invariant." No such GPU was measured here.

"usage = total - available: yes" means the usage lay between the two readings of `total` minus `available`, before and
after the query. {os|Every other program changes those numbers too, so a reading can miss. The program was run three times
with no other build running. The second run said yes at every point, as the first did (`renders/make.run2.out`). The
third said "no" at one point, after freeing both (`renders/make.run3.out`, line 20): the machine's memory changed
between the readings. Its other six points said yes.|Every other program changes those numbers too, so one reading can miss. Here all seven points
say "no". On Windows, with an older lavapipe, all seven said "yes" in two runs, and six of seven in a third.}
@end

## Step 3 · Measured: a model of a camera's walk {background}

What the order of the decisions costs, in a model run on the CPU (part 2 of the program behind `renders/make.out`).
48 textures of 2048 by 2048 stand in a row. A camera swings along them four times in 1000 frames, and sees the two
behind it and the six ahead. Each frame, every texture it sees is loaded at the level its size on screen asks for, in a
budget of 48 MiB, with 2 frames in flight.

Four words from later steps, each at its minimum. A *level* of a texture is a smaller copy of it, each half the width
of the one before (Step 5). An item is *in flight* while a frame the GPU may still be drawing used it: with 2 frames in
flight, this frame and the one before (Step 4). A texture's *priority* is how much it is wanted; in the model, its size
on screen. *Oldest first* evicts first the item that no frame has used for the longest.

There are seven runs. The first five evict as they go: one candidate after another, until the load fits or the
candidates run out, and only then is the load refused. The sixth first refuses a texture larger than the whole budget
(Step 7's `CanEverFit` asks that), and otherwise evicts as the first five do. The last decides first, as
`ChooseEvictions` (Step 8) will: it adds up all that may be evicted, and when that is not enough it refuses the load
before evicting anything.

@terminal renders/make.out 22-52

- **Oldest first, in-flight items kept** (the first run): 906 loads, 1312 refused, 263 evictions. 174 of those 263
  were for a load then refused: two in three, for nothing.
- **In-flight items not kept**: 5186 evictions of an item a running frame still used, each one memory that frame may
  still read. And 5597 loads, six times as many: the same textures thrown out and loaded again.
- **One texture larger than the whole budget**: evicting for it, 167 evictions for nothing. Refused before any eviction
  because it can never fit (Step 7's `CanEverFit`), 151: 16 fewer.
- **Deciding first** (the last run): 0 evictions for nothing. Its loads, evictions and refusals equal the first run's:
  906, 263 and 1312. Its last line says why: a refusal spared 174 items (each a candidate of a load refused before
  anything was evicted), and a later load that did fit evicted all 174. All 263 evictions made room for a load that was
  then made.

@details Deeper: the other two runs, and the model's bookkeeping
Lowest priority first gave the same loads and evictions as the first run, to the one. Every texture at level 0, 21.33
MiB each, fitted two at a time: 6159 loads were refused.

A texture the camera sees is marked as used by this frame before anything is decided, as Step 8's Deeper box tells a
caller to do. So a texture drawn at a coarser level, because its sharper level was refused, is in flight too, and none
of the first run's 263 evictions was of a texture in flight. The size on screen is 1400 pixels over 1 plus the square
of the distance from the camera, in textures; the priority is that size.
@end

## Step 4 · In flight, counted in frames {background}

Lesson 36's frame loop kept two *frame slots* (Step 4 there): two command buffers and two fences, used in turn. A
fence is the flag the GPU sets when a submission has finished (Lesson 15, Step 4). With two frames in flight the GPU
draws frame k while the CPU records frame k + 1, and frame k + 2, which takes frame k's slot again, first waits for
frame k's fence. Lesson 41, Step 4 drew the rule from that. A slot last read by frame k may be handed out again from
frame k + 2, because a frame's `Acquire` comes after that frame's fence wait.

An item is the same. At frame 1000, with 2 frames in flight:

| Item last used by frame | In flight? | Why |
|---|---|---|
| 1000 | yes | this frame: recorded now, drawn next |
| 999 | yes | the frame before: the GPU may still be drawing it |
| 998 | no | frame 1000 waited for frame 998's fence before it began |

So an item is in flight while its last-used frame plus the frames in flight is above this frame's number:
`lastUsedFrame + framesInFlight > currentFrame`. With 0 frames in flight, nothing is. The framework's own loop keeps one
frame in flight by default ([Lesson 37](lesson:37#step-19), Step 19: each frame waits for the one before). So an app on
it passes 1; a loop with two frames in flight passes 2. The number is the caller's, which is why every function here
takes it.

The items that may go are evicted in an order that never changes. The least recently used first: an item no frame has
used for long is not on screen, whatever its priority said when it was. Then the lowest priority, the least wanted.
Then the lowest [[id]], so that the same inputs always give the same evictions and a test can say which.

## Step 5 · Measured: the level worth loading {background}

An image's *mip levels* (Lesson 26, Step 1) are its full-size picture, level 0, and its halvings: each level half the
width and height of the one before, down to 1 by 1. A texture seen from far away is read from a small level.

A texture seen 100 pixels across cannot show more than 100 texels across. So the level to load is the smallest one that
still covers that. Loaded from a level, a texture also holds every level below it. The bytes of a 2048 by 2048 texture
of four bytes a texel (RGBA8), from each level down to 1 by 1 (part 3 of the program behind `renders/make.out`):

@terminal renders/make.out 53-58

@figure levels

Each level is a quarter of the one before, so from level 0 a texture is 256 times its bytes from level 4, which
already covers 100 pixels. Seen larger than level 0 it asks for level 0, the best there is; seen a pixel across or less,
for the last level, never one past it.

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/GpuMemory/Streaming.cpp` (new) | what is free; what to evict; which level; the device's budget | 7 to 10 |

The file starts as `frg/src/README.md` shows: the module's `Pch.hpp`, then its own header, `GpuMemory/Streaming.hpp`.
Its functions go inside the module's namespace, `FRG::GpuMemory`, with one `using namespace` line above it for the
other module they use: `FRG::Core`, for `Result` and `Error` in Step 10.

`Streaming.hpp` is given, with `Streamable`, `EvictionPlan` and `HeapBudget`. Run `TestEngine.bat 74` from the `frg`
folder before writing anything. All 13 tests wait:

@terminal sim/step-0.txt 4-33

# Part 3 · Build it

## Step 7 · What is free {quick sim=7} `bool InFlight(const Streamable& item, uint64_t currentFrame, uint32_t framesInFlight) noexcept;   uint64_t ResidentBytes(const std::vector<Streamable>& resident) noexcept;   uint64_t EvictableBytes(const std::vector<Streamable>& resident, uint64_t currentFrame, uint32_t framesInFlight) noexcept;   bool CanEverFit(uint64_t bytes, uint64_t budgetBytes) noexcept;`

Four small answers that Step 8 is built from. `Streaming.hpp` gives `Streamable`, one resident item: `{id, bytes,
priority, lastUsedFrame}`, the priority higher for an item more wanted. These are the tests' four items, Step 1's
figure, at frame 1000 with 2 frames in flight:

```
std::vector<Streamable> resident = {
    {1u, 100u, 0.9f, 500u},                          // the most wanted, not used for 500 frames
    {2u, 100u, 0.1f, 998u},                          // the least wanted, used two frames ago
    {3u, 100u, 0.5f, 100u},                          // the oldest
    {4u, 100u, 0.5f, 1000u}};                        // used by this frame
bool a = InFlight(resident[3], 1000u, 2u);           // a: true: 1000 + 2 is above 1000
bool b = InFlight(resident[1], 1000u, 2u);           // b: false: 998 + 2 is not above 1000
uint64_t all = ResidentBytes(resident);              // all: 400
uint64_t spare = EvictableBytes(resident, 1000u, 2u); // spare: 300, items 1, 2 and 3
bool fits = CanEverFit(400u, 400u);                  // fits: true: a load of the whole budget fits in an empty one
bool never = CanEverFit(401u, 400u);                 // never: false: no eviction can make 401 bytes of room
```

**The contract.** `InFlight` is true while `lastUsedFrame + framesInFlight > currentFrame`. `ResidentBytes` adds every
item's bytes, `EvictableBytes` only those of items not in flight, and `CanEverFit` asks whether the bytes are at most
the budget. Nothing can fail.

Further cases:

| Call | Result | Why |
|---|---|---|
| `InFlight(resident[1], 1000u, 3u)` | true | 998 + 3 is above 1000 |
| `InFlight(resident[3], 1000u, 0u)` | false | with 0 frames in flight, nothing is |
| `EvictableBytes(resident, 1000u, 3u)` | 200 | item 2 is in flight too |
| `ResidentBytes({})` | 0 | no items |
| `CanEverFit(0u, 0u)` | true | 0 is at most 0 |

@byhand
Q: A version of `InFlight` with `>=` for `>`. What does `b` become, and what does `EvictableBytes(resident, 1000u, 2u)` give?
A: `b` is true: 998 + 2 is 1000, and 1000 >= 1000. The evictable bytes fall to 200. Among the tests that fail: "An item is in flight for as many frames as are in flight" and "Resident and evictable bytes are counted apart".
Q: A version of `CanEverFit` with `<` for `<=`. What is `fits`?
A: false: a load of exactly the budget is refused, though it fits once everything else is evicted. "An item larger than the budget can never fit" fails.
Q: The header declares all four `noexcept`. Your definition of `InFlight` leaves it off. What happens?
A: {os|The build fails.|GCC builds it with a warning: the definition "has a different exception specifier". clang and MSVC refuse it.} MSVC 19.51 says "error C2382: 'InFlight': redefinition; different exception specifications". `renders/ne.out` is the same on a two-line file.

**Write** `InFlight`, `ResidentBytes`, `EvictableBytes` and `CanEverFit`, the first functions of `Streaming.cpp`.

@nudge
`EvictableBytes` is `ResidentBytes` with one question asked of each item. Which of the other three functions asks it?

@mine

@seen Three pass now: the in-flight test, the two sums, and `CanEverFit`. The other ten wait for Steps 8 to 10.

## Step 8 · What to evict {think sim=8} `EvictionPlan ChooseEvictions(const std::vector<Streamable>& resident, uint64_t budgetBytes, uint64_t neededBytes, uint64_t currentFrame, uint32_t framesInFlight);`

`ChooseEvictions` decides what to evict from `resident` so that `neededBytes` more fit in `budgetBytes`, at frame
`currentFrame` with `framesInFlight` frames in flight. Its answer is an `EvictionPlan`, given: `fits`, and `evict`, the
[[ids]] to evict in the order chosen. It evicts nothing itself: the caller acts on the whole answer.

Two words first. The *room* is the budget minus what is resident: what a load may take with nothing evicted. What is
*short* is what must be freed for the load: what is resident, plus the load, minus the budget. With `resident` Step 7's
four items, at frame 1000 with 2 frames in flight:

```
EvictionPlan plan = ChooseEvictions(resident, 400u, 250u, 1000u, 2u);  // plan: fits; evict {3, 1, 2}: 250 short
EvictionPlan room = ChooseEvictions(resident, 800u, 100u, 1000u, 2u);  // room: fits; evict {}: the room is 400
EvictionPlan none = ChooseEvictions(resident, 400u, 301u, 1000u, 2u);  // none: does not fit; evict {}: 301 short,
                                                                       //       300 evictable
EvictionPlan over = ChooseEvictions(resident, 300u, 50u, 1000u, 2u);   // over: fits; evict {3, 1}: the room is 0,
                                                                       //       and 400 + 50 - 300 is 150 short
```

**The contract.** The room is the budget minus `ResidentBytes`, or 0 when that is more; with room enough, the load fits
with nothing evicted. Otherwise, when `CanEverFit` says no or `EvictableBytes` is below what is short, it does not fit
and nothing is evicted. Else, Step 4's order is taken among the items not in flight, until what is short is freed.

Further cases, all from the tests:

| Budget | Needed | Result | Why |
|---|---|---|---|
| 400 | 100 | fits; evict {3} | the oldest goes, though item 1 is the most wanted |
| 450 | 150 | fits; evict {3} | the room is 50, so 100 is short |
| 400 | 0 | fits; evict {} | nothing is needed |
| 400 | 300 | fits; evict {3, 1, 2} | 300 short and 300 evictable: just enough |
| 400 | 200, with 3 frames in flight | fits; evict {3, 1} | items 2 and 4 are in flight |
| 300 | 250 | does not fit; evict {} | 350 short, 300 evictable |
| 400 | 401 | does not fit; evict {} | it can never fit |
| 300 | 350, at frame 2000 | does not fit; evict {} | nothing is in flight and all 400 may go, but 350 never fits in 300 |
| 300 | `UINT64_MAX - 99u` | does not fit; evict {} | 400 plus it wraps round to 0 short: only `CanEverFit` sees it |

And three items last used in the same frame, 10, in a budget of 300 they fill: `{7u, 100u, 0.8f, 10u}`, `{6u, 100u,
0.2f, 10u}` and `{5u, 100u, 0.2f, 10u}`. For 200 more it evicts {5, 6}: the lower priority first, and of those two the
lower [[id]], though 6 comes first in the list. For 100 more, {5}.

@byhand
Q: A version with no room check: it works out what is short at once. What does `room` become?
A: does not fit, nothing evicted. 400 + 100 − 800 wraps round to just under 2^64, more than can ever be evicted. "Nothing is evicted when there is already room" fails.
Q: A version whose room is `budgetBytes - ResidentBytes(resident)`, as it is. What does `over` become?
A: fits, nothing evicted: 300 − 400 wraps round to a room just under 2^64. The budget stays 100 over. "A budget already overspent frees the overspend too" fails.
Q: A version whose short is the bytes needed minus the room. What does `over` become?
A: fits; evict {3}: 50 short, so one item. 350 stay resident in a budget of 300. The same test fails.
Q: A version without the `CanEverFit` question. Which row of the table changes?
A: The last: what is short wraps round to 0, 300 evictable is not below 0, and the plan says "fits" with nothing evicted. "A load that cannot fit evicts nothing" fails.
Q: A version that takes candidates until the bytes freed reach `neededBytes`, not what is short. The second row?
A: evict {3, 1}: 200 freed where 100 was short, one item too many. "Enough items are taken to make the room, and no more" fails.

**Also required.** Only the items not in flight are candidates. An in-flight item left among them sorts after every
item not in flight, and the refusal before has made sure those are enough. So no test sees it: checked only by reading
(`renders/mutations.out`, "candidates: in flight too (passes)").

**Write** `ChooseEvictions`.

@details Need a reminder? Unsigned numbers wrap round
A `uint64_t` has no negative values: arithmetic on it goes round modulo 2^64.
`uint64_t a = 300u; uint64_t b = a - 400u;` leaves `b` at 2^64 − 100, a huge number. Compare before you subtract
when the result could go below 0.
@end

@details Need a reminder? Sorting by more than one key
`std::sort(v.begin(), v.end(), less)` puts `v` in order, where `less(a, b)` is true when `a` goes first. For words by
length, then alphabetically: `[](const std::string& a, const std::string& b) { if (a.size() != b.size()) return a.size()
< b.size(); return a < b; }`.
@end

@details Deeper: an upgrade asks for the difference
How a caller uses `ChooseEvictions`, not code in it. A texture already resident at a coarser level and wanted sharper
costs only the new level's bytes minus the old. The caller passes that as `neededBytes`, and leaves the texture in
`resident` with this frame as its `lastUsedFrame`. It is on screen, so that is true; with at least 1 frame in flight it
is then in flight, and never chosen to make room for itself (the header's comment on `ChooseEvictions` says so). Step
3's model does the same.
@end

@nudge
Two early answers come before anything is chosen. Which comes first, and what goes wrong for `room` if the other does?

@nudge
What is short when the budget is already overspent? Work `over` by hand before you write the subtraction.

@nudge
The candidates are a list of your own, so the caller's stays as it was. What do you compare first, second and third?

@mine

@seen Ten pass now: Step 7's three and the seven of `ChooseEvictions`. Three wait for `DesiredMip` and `QueryHeapBudgets`.

## Step 9 · Which level {quick sim=9} `uint32_t DesiredMip(uint32_t screenPixels, uint32_t baseSize, uint32_t mipLevels) noexcept;`

`DesiredMip` says which mip level of a texture to load, Step 5's choice: for a texture whose level 0 is `baseSize`
texels across, with `mipLevels` levels, seen `screenPixels` across.

```
uint32_t a = DesiredMip(100u, 2048u, 12u);    // a: 4: level 4 is 128 across and covers 100; level 5, 64, does not
uint32_t b = DesiredMip(3000u, 2048u, 12u);   // b: 0: nothing is sharper than level 0
uint32_t c = DesiredMip(1u, 2048u, 12u);      // c: 11: the last level, 1 across
```

**The contract.** The smallest level, the highest number, still at least `screenPixels` across, and never past
`mipLevels - 1`; level L is `baseSize` shifted right by L, but never below 1. With 0 levels, 0.

Further cases:

| Call | Result | Why |
|---|---|---|
| `DesiredMip(128u, 2048u, 12u)` | 4 | 128 covers 128: at least, not above |
| `DesiredMip(2048u, 2048u, 12u)` | 0 | level 0, 2048 across, covers 2048; level 1, 1024, does not |
| `DesiredMip(100u, 1000u, 10u)` | 3 | 125 covers 100; 62 does not |
| `DesiredMip(1u, 1000u, 12u)` | 11 | 1000 wide and 2048 high: from level 10 on, 1000 shifted is 0, kept at 1 |
| `DesiredMip(0u, 2048u, 12u)` | 11 | no footprint: still the last level |
| `DesiredMip(1u, 2048u, 5u)` | 4 | five levels: the last is 4 |
| `DesiredMip(1u, 2048u, 1u)` | 0 | one level |
| `DesiredMip(1u, 2048u, 0u)` | 0 | no levels |

@byhand
Q: A version without the floor of 1: the size is `baseSize` shifted, as it is. What does `DesiredMip(1u, 1000u, 12u)` give?
A: 9. At level 9 the next level's width is 1000 shifted right ten times, 0, below 1 pixel, so the walk stops. "A tiny footprint asks for the last level, and no further" fails (`renders/keep_floor.txt`).
Q: A version that asks whether this level exists, `level < mipLevels`, in place of the next one. What is `c`?
A: 12, a level past the last. The same test fails.
Q: Does it matter which of the two questions, "does the next level exist" and "does it cover", is asked first?
A: Not for the answer: `renders/order.out` asked them both ways in 1,440,288 cases, and no answer differed. Asked size first, a texture of 32 levels is shifted by 32, which is undefined behaviour in C++ (Lesson 48, Step 9). The cl build behind `renders/order.out` gave 31 both ways, and nothing reported the shift, so "existence first" is checked only by reading.

**Also required.** 0 for 0 levels. The walk gives 0 then too, so no test sees an early return left out: checked only by
reading (`renders/mutations.out`, "mip: no levels (passes)").

**Write** `DesiredMip`.

@details Need a reminder? Right shifts, and std::max
`x >> n` halves an unsigned `x` n times, rounding down: `1000u >> 3u` is 125, and `1000u >> 10u` is 0. `std::max(a, b)`
(`<algorithm>`) gives the larger of two values of one type.
@end

@nudge
Walk from level 0. What two things must be true of the next level before you move to it?

@mine

@seen Twelve pass now. "The device reports a budget for every heap" waits for `QueryHeapBudgets`.

## Step 10 · The device's budget {quick sim=10} `Core::Result<std::vector<HeapBudget>> QueryHeapBudgets(VkPhysicalDevice physical);`

`QueryHeapBudgets` is Step 2's question, asked through your engine: each memory heap's size, budget and usage, now.
`HeapBudget` is given: `{size, budget, usage}`, in bytes. Three things it is built from, each met before:

- **The device's extensions.** `vkEnumerateDeviceExtensionProperties` lists them in two calls, as Lesson 10, Step 23
  listed the loader's: once with a null array for the count, then with an array of that count to fill.
- **A failure with its reason.** `Result<T>` holds either a value or an `Error` ([Lesson 10](lesson:10#step-1), Step
  1), and an `Error` carries a code for the program to branch on (Step 4 there). A device without the extension gets
  the code `FeatureUnsupported`.
- **The `pNext` chain, for reading.** A Vulkan structure can carry another on its `pNext`
  ([Lesson 06](lesson:6#step-5), Step 5), each saying in its `sType` what it is; Lesson 10, Step 27 read a GPU's
  subgroup properties that way. Here a `VkPhysicalDeviceMemoryBudgetPropertiesEXT` goes on the `pNext` of a
  `VkPhysicalDeviceMemoryProperties2`, and one call of `vkGetPhysicalDeviceMemoryProperties2` fills both.

With `device` an FRG device on the course's GPU:

```
Result<std::vector<HeapBudget>> heaps = QueryHeapBudgets(device.PhysicalHandle());
                                                  // heaps: a value, 1 HeapBudget: the course's GPU has one heap
const HeapBudget& h = (*heaps)[0];                // h.budget equals h.size; h.usage is above 0 and below h.size
```

@linux
That last comment is Windows'. With the Linux recording's lavapipe `h.budget` is not equal to `h.size` (Step 2).
@end

**The contract.** Without `VK_EXT_memory_budget` in the device's list, `FeatureUnsupported` with "the device does not
have VK_EXT_memory_budget". Otherwise one `HeapBudget` for each of the first `memoryHeapCount` heaps, in heap order:
the heap's `size`, its `heapBudget` and its `heapUsage`, asked again on every call.

One more case: the arrays that come back are `VK_MAX_MEMORY_HEAPS` long, 16 entries. Only the first `memoryHeapCount`
are heaps ("the number of valid elements in the memoryHeaps array", the specification, Vulkan-Docs 1.4.357); past
that count the budgets and usages "must be zero".

@byhand
Q: The budget structure left off the `pNext`. What is `h.budget`?
A: 0: nothing fills it. The test expects every budget above 0, and its check `(*heaps)[h].budget > 0u` fails with 0 on the left (`renders/keep_chain.txt`).
Q: A loop with `<=` for `<` over the heap count. How many `HeapBudget`s come back?
A: 2, one past the last heap. The test expects as many as `vkGetPhysicalDeviceMemoryProperties` lists, 1, and fails.
Q: The usage put in the budget's place. What does the test say?
A: It passes: {os|on this GPU the usage is above 0 and below the heap's size, and the test asks only that a budget be above 0 and at most the heap's size.|the test asks only that a budget be above 0 and at most the heap's size, and a usage can be both.} The budget is checked only by reading.

**Also required.** `FeatureUnsupported` when the extension is missing. The course's GPU has it, so no test here reaches
that branch, and a version without the check passes: checked only by reading. A check that wrongly answers
"unsupported" is caught, because the test looks for the extension itself and runs whenever it is there. Asked on every
call, nothing kept: the test asks once, so checked only by reading too (`renders/mutations.out`).

**Write** `QueryHeapBudgets`.

@details Need a reminder? Finding a name in a list of C strings
`std::strcmp(a, b)` (`<cstring>`) is 0 when two C strings are equal. `std::any_of(v.begin(), v.end(), pred)`
(`<algorithm>`) is true when `pred` is true for at least one element.
@end

@nudge
Both structures need their `sType` before the call. Which one goes in the call, and which is reached through it?

@mine

@seen All 13. The GPU test needs a GPU with `VK_EXT_memory_budget`; on one without, it is skipped, and says so.

# Run the tests

## Step 11 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 74
TestEngine.bat 74 upto
```

@tests
An item is in flight for as many frames as are in flight | Step 4's rule, and 0 frames in flight
Resident and evictable bytes are counted apart | the two sums
An item larger than the budget can never fit | at most, not below
Nothing is evicted when there is already room | room first
The least recently used item is evicted first | oldest first
Items last used in the same frame go by priority, then by [[id]] | the ties
Enough items are taken to make the room, and no more | until what is short is freed
An item in flight is never evicted | kept
A load that cannot fit evicts nothing | refused first, the wrap round included
A budget already overspent frees the overspend too | what is short
The desired level is the smallest that still covers the screen | the level
A tiny footprint asks for the last level, and no further | the last, and the floor of 1
The device reports a budget for every heap | on the GPU

**Done when** all 13 pass, and `TestEngine.bat 74 upto` passes too. One test needs a GPU with `VK_EXT_memory_budget`;
on a machine without one it is skipped, and says so. Step 3's model ran on the CPU: no GPU with memory of its own was
here to measure a budget that changes.

@details Deeper: how the tests themselves were tested
31 wrong versions of the [[reference]] engine's code for this lesson, each one mistake against a rule of Steps 7 to 10,
were run through `TestEngine.bat 74` (`renders/mutations.py`, `renders/mutations.out`). 26 fail at least one of the 13
tests, and none crashed the run. The 5 marked "(passes)" pass all 13, and each breaks a rule the steps call "checked
only by reading":

- in-flight items left among the candidates (Step 8);
- no early return for 0 levels (Step 9);
- three of Step 10: no check for the extension, the usage reported as the budget, and an answer kept from the first
  call.

Two runs are kept whole: `renders/keep_chain.txt` (the budget structure not chained) and `renders/keep_floor.txt` (no
floor of 1). Their INFO lines name `Reference.cpp`, the file the reference engine's code was in. A log line names the
file and line that wrote it (Lesson 05's `LogInfo`), so in your own run they name your own files.
@end

@box At work
This is the course's own summary of how a streamer in an engine decides; it was not checked against any engine's
source or documentation.

- A budget the engine sets, below what the device reports, so the driver and other programs keep room.
- Requests sorted by what the frame needs most.
- Evictions decided as a whole, oldest first, never anything a frame in flight uses.
- The level chosen from the size on screen, so that most textures in a frame are loaded far from level 0.
@end

# Where this shows up next

- [Lesson 75](lesson:75) is buffer device address.
- [Lesson 76](lesson:76) streams the tiles of a sparse image: its App A asks `ChooseEvictions` what to evict for each
  load, with Step 4's count of frames in flight.
- [Lesson 78](lesson:78) looks for its own extension the way `QueryHeapBudgets` does in Step 10.
