lesson: 74
title: The streaming allocator
emoji: 🚚
kind: Engine
time: about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then four steps, each tested.

# Warm-up

One fixit from Lesson 73, about ten minutes. A colleague's plan binds every tile of a sparse image and misses six.
Before you open a hint, work out how many tiles down level 1 of a 600-texel-high image is, with tiles of 128.

@fixit 73a

# Before you start

@outcome
The decisions a streamer makes each frame, before it frees or loads anything: whether a load fits in the memory budget,
what to evict for it, whether it can ever fit, and which mip level is worth loading at all. And the budget itself, as
the device reports it. Measured first: the course's GPU's own budget as memory is allocated and written; a model, run
on the CPU, of a camera swinging along a row of textures, in seven runs: three ways of choosing what to evict, one of
the level loaded, and three of refusing a load that cannot fit; and the bytes of each level of a texture. Then
`Streaming.cpp`.

**Time:** about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then four steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A budget, and what fills it {background}

Lesson 73 made an image whose memory is bound a tile at a time. Whatever is streamed, tiles, textures at some level,
whole buffers, the program decides how much memory it lets them have: a budget. Each frame, the textures the camera
sees ask to be loaded, at the level their size on screen needs. A load that fits in what is left is loaded. One that
does not needs room: something resident must go, an eviction.

The picture is Step 8's answer for four items and one load. Step 4 explains what "in flight" means, and Step 8 the
order of the evictions.

@figure budget

Three things make that more than a sum. An item a frame still in flight uses cannot go: its memory is still being
read (Lesson 37, Step 1: with two frames in flight, the GPU draws one frame while the CPU records the next). A load
that cannot fit, however much is evicted, must be refused before anything is evicted for it, or the evictions were for
nothing. And the level asked for decides how much a load costs in the first place.

## Step 2 · Measured: the device's own budget {background}

`VK_EXT_memory_budget` lets a program ask the device, for each memory heap, for its budget, "a rough estimate of how
much memory the process can allocate from that heap before allocations may fail or cause performance degradation",
and its usage, "an estimate of how much memory the process is currently using in that heap" (the specification,
Vulkan-Docs 1.4.357, on `VkPhysicalDeviceMemoryBudgetPropertiesEXT`). Asked on the course's GPU, with 64 MiB and then 256 MiB allocated,
each then written, then both freed (`renders/measure74.cpp`, run by `renders/make.sh`; everything it printed is in
`renders/make.out`). Each answer is set beside the machine's own memory figures, `MemTotal` and `MemAvailable` from
Linux's `/proc/meminfo`, read just before and just after the query:

@terminal renders/make.out 1-21

The course's GPU is the CPU (lavapipe: llvmpipe, a software GPU, Vulkan 1.4.318), and its one heap (the third line:
"memory heaps: 1") is the machine's memory: its size is `MemTotal`, all of the machine's
memory, and its budget is the same, at every point. Its usage is the machine's too: `MemTotal` minus `MemAvailable`, the
memory every program on the machine is using, at every point. The specification asks for "how much memory the process is
currently using"; this GPU reports the whole machine, so its usage changes with every other program, and the megabytes
themselves are different on every run, which is why the lines above show only how they compare. The query worked for the
device made without the extension too, and the validation layer (1.4.357, the run's second line) reported no error either
way. Its errors go to the measuring program's own messenger, which prints each one and lets the call go on; none
came, and the run's line says "the layer: nothing". The query is a question to the
physical device, and needs the extension supported, not enabled. The specification says so: with an instance and a
physical device of Vulkan 1.1 or later, as the course's are, "physical-device-level functionality of a device extension
can be used with a physical device if the corresponding extension is enumerated by vkEnumerateDeviceExtensionProperties
for that physical device, even before a logical device has been created". So on this GPU the device's budget is no guide
to what a streamer should spend; a streamer's own budget, a number it chooses, is what the rest of this lesson works
with. On another GPU the budget may be smaller than the heap and change as other programs take memory: the specification
calls it an estimate, and says "The values returned in this structure are not invariant". That was not measured here.

## Step 3 · Measured: a model of a camera's walk {background}

A model, run on the CPU, not on the GPU: 48 textures of 2048 by 2048 in a row, a camera swinging along them four times
in 1000 frames, seeing two textures behind it and six ahead. Each frame, every texture it sees is loaded at the level
its size on screen asks for (Step 5), in a budget of 48 MiB, with 2 frames in flight. Seven runs: three ways of
choosing what to evict, one of the level loaded, and three of refusing a load that cannot fit. The first six evict as
they go: one candidate after another, until the load fits or the candidates run out, and only then is the load
refused. The last decides first, as `ChooseEvictions` (Step 8) will: it adds up all that may be evicted, and when that
is not enough, refuses the load before evicting anything.

@terminal renders/make.out 22-52

Oldest first, with the items of the 2 frames in flight kept: 906 loads, 1312 refused when the room was not there, and
174 of its 263 evictions made for a load that was then refused: two in every three of them for nothing. None of the
263 was of a texture a frame in flight used. The model marks a texture the camera sees as used by that frame before
it decides anything, so a texture drawn at a coarser level, because its sharper level was refused, is in flight too.
The same walk with in-flight items not kept: 5186 evictions of an item a running frame still used, each one memory
that frame may still read, and 5597 loads, six times as many, the same textures thrown out and loaded again frame
after frame. Lowest priority first made no difference in this model: the same loads and evictions, to the one. Every
texture at level 0, 21.33 MiB each, fitted two at a time: 6159 loads refused.

One texture larger than the whole budget, evicting for it: 255 evictions, 167 of them for nothing. Refused before any
eviction, because it can never fit (Step 7's `CanEverFit`): 151 for nothing, 16 fewer. The totals did not move, the
same 255 evictions and the same 884 loads, and the other loads that did not fit still evicted for nothing. Only
deciding first, the last run, made none: 0 evictions for nothing.

Its totals are the first run's all the same: 263 evictions, 906 loads, 1312 loads refused. The run's last line says
why. A refusal spared 174 items, and all 174 were evicted by a later load, one that did fit. So in this model deciding
first did not lower the number of evictions. It changed what each one was for: all 263 made room for a load that was
then loaded, and a spared item stayed resident until that load came.

## Step 4 · In flight, counted in frames {background}

Lesson 41 measured a released slot handed out again too soon (its Step 3), and gave the rule (its Step 4): with two
frames in flight, a slot last read by
frame k was safe to reuse from frame k + 2, because frame k + 2 waits for frame k's fence before it begins. An item is
the same: used by frame k, it is in flight in frames k and k + 1, and may go from frame k + 2, as long as the
decision is made after frame k + 2 has waited for its slot's fence, as Lesson 41's `Acquire` is ("a frame's `Acquire`
comes after that frame has waited for its frame slot's fence", its Step 4). So an item is in flight while
`lastUsedFrame + framesInFlight > currentFrame`; with 0 frames in flight, nothing waits on the GPU, and nothing is.
The framework's own loop runs one frame in flight ([Lesson 37](lesson:37#step-19), Step 19: each frame waits for the
last frame's fence before it starts), so an app on it passes 1; a loop that keeps two frames in flight passes 2. The
number is the caller's, which is why every function here takes it.

`ChooseEvictions` (Step 8) keeps the rest of the order: the least recently used first, because an item not used for
many frames is not on screen, whatever its priority said when it was; then the least wanted; then the lowest [[id]],
so that the same inputs always give the same evictions and a test can say which.

## Step 5 · Measured: the level worth loading {background}

A texture seen 100 pixels across cannot show more than 100 texels across. The level to load is the smallest one that
still covers that: the bytes of a 2048 by 2048 RGBA8 texture, from each level down to 1 by 1:

@terminal renders/make.out 53-59

@figure levels

Each level is a quarter of the one before, so from level 0 a texture is 256 times the bytes it is from level 4, which
already covers 100 pixels. Larger than level 0 asks for level 0, the best there is; a pixel or less asks for the last
level, never one past it.

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/GpuMemory/Streaming.cpp` (new) | what is free; what to evict; which level; the device's budget | 7 to 10 |

The file starts as frg/src/README.md shows: the module's `Pch.hpp`, then its own header, `GpuMemory/Streaming.hpp`.
Its functions go inside the module's namespace, `FRG::GpuMemory`, with one `using namespace` line above it for the
other module they use: `FRG::Core`, for `Result` and `Error` in Step 10.

`Streaming.hpp` is given, with `Streamable`, `EvictionPlan` and `HeapBudget`. Run `TestEngine.bat 74` (Linux:
`./TestEngine.sh 74`) before writing anything. All 13 tests wait:

@terminal sim/step-0.txt 3-32

# Part 3 · Build it

## Step 7 · What is free {quick} `bool InFlight(const Streamable& item, uint64_t currentFrame, uint32_t framesInFlight) noexcept;   uint64_t ResidentBytes(const std::vector<Streamable>& resident) noexcept;   uint64_t EvictableBytes(const std::vector<Streamable>& resident, uint64_t currentFrame, uint32_t framesInFlight) noexcept;   bool CanEverFit(uint64_t bytes, uint64_t budgetBytes) noexcept;`

@job
Four small answers that Step 8 is built from. `InFlight` says whether a resident item may still be in use on the GPU,
from the frame that last used it, this frame's number, and how many frames are in flight. `ResidentBytes` adds up what
every resident item costs; `EvictableBytes` adds up only the items not in flight. `CanEverFit` says whether a load of
`bytes` could ever be resident in the budget. They are the first functions of the new file
`frg/src/GpuMemory/Streaming.cpp`. No Vulkan call, and nothing can fail.

@idea
1. **In flight, counted in frames.** Step 4 is the whole of `InFlight`: with two frames in flight, an item used by
   frame k is in flight in frames k and k + 1, and may go from frame k + 2. Said for any number of frames: an item is
   in flight while the number of the frame that last used it, plus the frames in flight, is still above this frame's
   number. With 0 frames in flight nothing waits on the GPU: the sum is the last-used frame itself, never above this
   frame's number (a last-used frame in the future would be the caller's bug), and nothing is in flight.
2. **What the budget holds now.** `ResidentBytes` adds up the bytes of every resident item, in flight or not: that is
   what the budget is spending. A list with no items holds 0 bytes.
3. **The most an eviction could free now.** `EvictableBytes` is the same sum over only the items that `InFlight`
   (station 1) says are not in flight. An item a running frame may still read cannot go, so its bytes cannot make room.
   The two sums answer different questions, and Step 8 asks both.
4. **Whether a load could ever fit.** With everything evicted, the room is the whole budget. So a load can fit some day
   only if it is at most the budget; one byte more, and no eviction can help. That is the question Step 3 measured (asked
   first, 16 fewer evictions were made for nothing), and `CanEverFit` asks it. At most, not below: a load of exactly the budget fits in an empty
   budget.
5. **Nothing can fail.** Sums and comparisons of integers: no Vulkan call, and no error to return. The header declares
   all four `noexcept`, and a definition has to say so too: g++ 13.3.0 refuses one without it. `renders/ne.cpp`
   is such a pair, and `renders/ne.out` its answer: "declaration of 'bool F(int)' has a different exception specifier".

@plan
1. Start `Streaming.cpp` as Step 6 says. Inside the namespace, `InFlight`: return whether the item's last-used frame
   plus the frames in flight is greater than the current frame.
2. `ResidentBytes`: start a total at `0u`, add each item's bytes to it, and return it.
3. `EvictableBytes`: the same loop, but add an item's bytes only when `InFlight`, given that item, the current frame
   and the frames in flight, says it is not in flight.
4. `CanEverFit`: return whether the bytes are at most the budget.
5. Mark all four `noexcept`, as the header does.

@rules
`InFlight`: `lastUsedFrame + framesInFlight > currentFrame` | the header's words, for Step 4's reason: the frame before this one may still be running, so its items are as busy as this frame's. The test, at frame 1000 with 2 in flight, expects frames 1000 and 999 in flight and 998 not; 998 in flight with 3; and the item used this very frame not in flight with 0. This frame only, and `>=` in place of `>`, are each caught (`renders/mutations.out`, "in flight: this frame only", "in flight: one frame too many").
`ResidentBytes`: every item's `bytes`, added; 0 for no items | the header: "The bytes of every item". The test expects 400 for its four items of 100, and 0 for an empty list. The first item's bytes alone is caught ("resident: first only").
`EvictableBytes`: the `bytes` of the items that are not `InFlight`, added | the header: the bytes of the items "that are not in flight: the most an eviction can free now". The test expects 300 at frame 1000 with 2 frames in flight, and 200 with 3, when the item used two frames ago is in flight too. The in-flight items counted is caught ("evictable: in flight counted").
`CanEverFit`: `bytes` at most `budgetBytes` | the header: "one larger than the whole budget never can". At most, not below: the test expects 401 in 400 refused, 400 in 400 allowed, and 0 in 0 allowed. Strictly smaller is caught ("fit: strictly smaller").

@checks

@hint
`Streamable` is given in `Streaming.hpp`: `id`, `bytes`, `priority`, `lastUsedFrame`. `EvictableBytes` is
`ResidentBytes` with one `if`, and that `if` is a call of `InFlight`. Each function is a line or a short loop.

@pseudo
InFlight(item, currentFrame, framesInFlight):
    item.lastUsedFrame + framesInFlight > currentFrame

ResidentBytes(resident):
    the sum of item.bytes over every item

EvictableBytes(resident, currentFrame, framesInFlight):
    the sum of item.bytes over the items
    for which InFlight(item, currentFrame, framesInFlight) is false

CanEverFit(bytes, budgetBytes):
    bytes <= budgetBytes

@mine

@seen

## Step 8 · What to evict {think} `EvictionPlan ChooseEvictions(const std::vector<Streamable>& resident, uint64_t budgetBytes, uint64_t neededBytes, uint64_t currentFrame, uint32_t framesInFlight);`

@job
`ChooseEvictions` decides what to evict from `resident` so that `neededBytes` more fit in `budgetBytes`, at frame
`currentFrame` with `framesInFlight` frames in flight. Its answer is an `EvictionPlan`: whether the load fits, and the
[[ids]] of the items to evict, in the order chosen. It evicts nothing itself: the caller acts on the whole answer. A load
that cannot fit gets `fits` false and no evictions.

@idea
1. **The room, first.** `ResidentBytes` (Step 7) gives what the budget holds now; the room is the budget minus that.
   But a budget can drop below what is resident: the program lowers it when it has less memory to give (on another
   GPU the device's own budget may change, Step 2). Then the subtraction, of unsigned 64-bit numbers, would not go below 0:
   it would wrap round to a huge number, just under 2^64, and every load would seem to fit. So when what is resident is more
   than the budget, the room is 0.
2. **Room enough: nothing to do.** If the room is at least what is needed, the load fits as it is, with nothing
   evicted. Evicting anyway would throw out what will only be loaded again.
3. **What is short: the load and any overspend.** After the evictions, what is resident plus the load must be within
   the budget. So what has to be freed is what is resident, plus what is needed, minus the budget: 400 resident in a
   budget of 300, and 50 more, is 150 to free, not 50. It is worked out only after station 2, when the room is less
   than what is needed, so the sum is above the budget and the difference above 0. One case is left out: a load so
   large that the sum passes 2^64 and wraps (station 4). `CanEverFit` refuses that load before what is short is used.
4. **Decide before choosing.** Two answers from Step 7 say whether the load can be made to fit now. `CanEverFit`
   answers false for a load larger than the whole budget, and `EvictableBytes` gives the most an eviction can free now.
   If the load can never fit, or what may be evicted is less than what is short, the answer is "does not fit", with
   nothing evicted: evictions for a load that is refused anyway are thrown away (Step 3 measured 174 of 263 that way,
   and 0 when deciding first). The first question is not just a quicker form of the second: a load so large that
   resident plus it passes 2^64 wraps round to a small "short", and only `CanEverFit` sees it.
5. **The candidates: items no frame in flight uses.** `InFlight` (Step 7) answers for each item; the ones it says are
   not in flight go into a list of their own, so that they can be put in order. The caller's list is left as it was.
6. **Step 4's order.** The least recently used first: an item no frame has used for long is not on screen, whatever
   its priority said when it was. Then the lowest priority, the least wanted. Then the lowest [[id]], so that the same
   inputs always give the same evictions, and a test can say which.
7. **Take until enough, and no more.** The candidates are taken in that order, each [[id]] added to the plan, until
   the bytes freed reach what is short. Not until the bytes needed: the room already there counts, and freeing all of
   it would throw out more than the load needs. Station 4 has made sure the candidates are enough, so the answer is
   "fits".
8. **An upgrade asks for the difference.** This is how the caller uses it, not code in the function. A texture already
   resident at a coarser level and wanted sharper costs only the new level's bytes minus the old: that is what it
   passes as the bytes needed, with the texture left in the resident list and this frame as its last-used frame. It is
   on screen, so that is true, and with at least 1 frame in flight it is then in flight: never a candidate to make room
   for itself, as `ChooseEvictions`' comment in the header says. Step 3's model does the same: a texture
   the camera sees is marked as used by this frame before its load is decided.

The figure is stations 1 to 7, the order of the questions:

@figure choose_flow

@plan
1. In `ChooseEvictions`: find what is resident with `ResidentBytes`. The room is the budget minus that when the budget
   is larger, and `0u` otherwise.
2. If the room is at least the bytes needed, return a plan that fits and evicts nothing.
3. Work out what is short: what is resident, plus the bytes needed, minus the budget.
4. If `CanEverFit` says the bytes needed never fit in the budget, or `EvictableBytes`, given the current frame and the
   frames in flight, is less than what is short, return a plan that does not fit and evicts nothing.
5. Copy every item that `InFlight` says is not in flight into a new vector of candidates.
6. Sort the candidates with `std::sort`: the smaller last-used frame first; for equal frames, the smaller priority; for
   equal priorities, the smaller [[id]].
7. Start a plan that fits, with no evictions, and a count of bytes freed at `0u`.
8. Go through the candidates in order. Stop once the bytes freed reach what is short; otherwise add the candidate's [[id]]
   to the plan's evictions, and its bytes to the bytes freed.
9. Return the plan.

@rules
the room is the budget minus `ResidentBytes`, or 0 when what is resident is more | the header: "Already room (budget minus ResidentBytes ...)", and a budget can be "already overspent (it shrank)". Subtracted as it is, a budget below what is resident wraps round to a huge room, just under 2^64; then the tests of a load that cannot fit and of an overspent budget fail (`renders/mutations.out`, "room: overspent wraps").
room at least `neededBytes`: `fits` true, nothing evicted | the header's first case. The test asks for 100 more in a budget of 800 holding 400, and expects it to fit with nothing evicted; and 0 more in a full budget of 400, and expects it to fit. The check left out is caught ("room: never checked").
what is short is `ResidentBytes` plus `neededBytes`, minus `budgetBytes` | the header: a budget already overspent "has its overspend freed too, not only the load's bytes". 400 resident in a budget of 300, and 50 more, is 150 to free; freeing 50 would say "fits" and leave the budget 50 over. The test expects items 3 and 1 evicted for exactly that, and what is left plus the 50 within 300. The bytes needed minus the room in its place is caught ("short: the overspend not freed").
`CanEverFit(neededBytes, budgetBytes)` false, or `EvictableBytes` below what is short: `fits` false and nothing evicted, decided before anything is chosen | the header: "Decided before choosing, so a load that will fail costs no eviction" (Step 3: 174 of 263 evictions for nothing when evicting as it went; 0 when deciding first). The test expects refusals with nothing evicted for 401 in a budget of 400; for 301 with 300 evictable; for 350 in a budget shrunk to 300; for 250 more in that budget, 350 to free with 300 evictable; and for `UINT64_MAX - 99` more beside 400, whose sum wraps round to 0 short, so that only `CanEverFit` refuses it. Either question left out, and a refusal that still names an item, are each caught ("refuse: never-fit not checked", "refuse: evictable not checked", "refuse: still evicts").
the candidates are the items not `InFlight` | the header: "the items not in flight". The test expects item 4, used this frame, never evicted, and with 3 frames in flight item 2 kept too. But in-flight items left among the candidates sort after every item not in flight (a frame used them later), and the refusal before has made sure the items not in flight are enough: they are never reached, and no test can see them there (`renders/mutations.out`, "candidates: in flight too (passes)"). Checked only by reading it.
the candidates sorted by `lastUsedFrame`, then `priority`, then `id`, each the smaller first | the header's order. The tests expect item 3, the oldest, before item 1, the most wanted but unused for 500 frames; and among three items of one frame, 5 and 6 (the lower priority) before 7, and 5 before 6 (the lower [[id]]), though 6 comes before 5 in the list. Newest first, priority before recency, the most wanted first, and the [[id]] not compared are each caught ("sort: newest first", "sort: priority first", "sort: most wanted first", "sort: [[id]] not compared").
taken in that order, their [[ids]] added to `evict`, until the bytes freed reach what is short; then `fits` true | the header: "taken in that order until the bytes they free reach what is short". The test asks for 250 in a full budget of 400 and expects items 3, 1, 2 in that order, and for 150 in a budget of 450 holding 400 and expects item 3 alone. One item too many, every candidate, taking until the bytes needed, and `fits` false are each caught ("take: one too many", "take: all", "take: what is needed, not what is short", "fits: false when evicting").

@checks

@hint
Step 7's four functions answer every question but the order. Copy the items that are not in flight into a new
`std::vector<Streamable>` and `std::sort` it with a lambda that compares `lastUsedFrame`, then `priority`, then `id`.
`short_` is a fine name for what is short (`short` alone is a C++ keyword). The trap is the order of the two
early returns: room first, then the refusal, so that what is short is never computed for a load that already fits.
With the refusal first, 100 more in a budget of 800 holding 400 is 500 minus 800 short, which wraps to a huge number,
more than can be evicted: a load that fits is refused (`renders/mutations.out`, "room: never checked").

@pseudo
used = ResidentBytes(resident)
room = budgetBytes - used if budgetBytes > used, else 0
if room >= neededBytes: return { fits = true, evict nothing }
short_ = used + neededBytes - budgetBytes
if not CanEverFit(neededBytes, budgetBytes)
   or EvictableBytes(resident, currentFrame, framesInFlight) < short_:
    return { fits = false, evict nothing }
candidates = the items not InFlight(item, currentFrame, framesInFlight)
sort candidates by lastUsedFrame, then priority, then id, smaller first
plan = { fits = true };  freed = 0
for each candidate, in order:
    if freed >= short_: stop
    append its id to plan.evict;  freed += its bytes
return plan

@mine

@seen

## Step 9 · Which level {quick} `uint32_t DesiredMip(uint32_t screenPixels, uint32_t baseSize, uint32_t mipLevels) noexcept;`

@job
`DesiredMip` says which mip level of a texture to load: the smallest level, the highest number, that is still at least
`screenPixels` across, for a texture whose level 0 is `baseSize` texels across and which has `mipLevels` levels. The
answer is never past the last level, and 0 when there are no levels.

@idea
1. **The level that covers what is seen.** Step 5 and its figure: a texture seen 100 pixels across cannot show more
   than 100 texels across. So the level to load is the smallest one still at least that wide, and each level smaller
   costs a quarter of the bytes of the one before.
2. **Walk down from level 0.** Start at level 0 and go one level smaller for as long as the next level exists and
   still covers what is seen. A texture seen larger than level 0 stays at level 0: there is nothing sharper to load.
3. **The size of a level.** Level L is level 0 halved L times, which is `baseSize` shifted right by L, but never less
   than 1 texel: that is how the specification sizes every mip level, and how `MipExtent`
   ([Lesson 48](lesson:48#step-9), Step 9) gives a level's size, halved and never below 1. The floor matters when
   `baseSize` is the shorter side: a texture 1000 wide and 2048 high has 12 levels, and its width at level 10 would
   otherwise be 0. A shift by 32 or more is undefined in C++ (Lesson 48, Step 9), and none is made here for a real
   image: a 32-bit size has at most 32 levels, and station 4 keeps the shift below the number of levels. A count above
   32 is no image's, and `DesiredMip` relies on that.
4. **The last level stops the walk.** The walk asks about the next level, never this one, so a footprint of 1 pixel,
   or of none, gets the last level, `mipLevels` − 1, and never one past it. Which of the two questions comes first
   does not change the answer: `renders/order.cpp` asked them both ways in 1,440,288 cases, and no answer differed
   (`renders/order.out`). Whether the level exists is still asked first, for the shift: then no level past the last
   has its size worked out. Asked second, a texture of 32 levels has its size shifted by 32, and g++'s check for
   undefined behaviour (`-fsanitize=undefined`) says so in the same file: "shift exponent 32 is too large for 32-bit type 'unsigned int'". With 0 levels the walk never starts, and the
   answer is 0, the header's answer for a count of 0; an early return says it plainly.
5. **Nothing can fail.** A loop over integers, for any count of levels an image can have: `noexcept`, as the header
   declares.

@plan
1. In `DesiredMip`: if the number of levels is `0u`, return `0u`.
2. Start at level `0u`.
3. While the level after this one exists (its number is below the number of levels), and its size is at least the
   pixels seen, move to it. Its size is the base size shifted right by its number, but never less than `1u`: the larger of the
   two. Ask whether it exists first: then the size of a level that does not exist is never worked out.
4. Return the level.

@rules
0 levels: 0 | the header: "0 for a mipLevels of 0". The test asks for 1 pixel of a texture of 0 levels and expects 0. The walk of the next rule gives 0 then too, since no level after level 0 exists, so the early return left out changes nothing (`renders/mutations.out`, "mip: no levels (passes)"): checked only by reading it.
from level 0, one level more while the next level exists and its size is at least `screenPixels` | the header: "the smallest level (the highest number) still at least screenPixels across". For a 2048 texture of 12 levels the test expects level 4 for 100 pixels (128 covers 100, 64 does not), level 4 for exactly 128 (at least, not above), and level 0 seen 2048 or 3000 across; for a 1000 texture of 10 levels seen 100 across, level 3 (125 covers 100; 62 does not). Strictly above, and a step onto the level that does not cover, are each caught ("mip: covers strictly", "mip: the level that does not cover").
the next level's size is `baseSize >> (level + 1)`, but at least 1 | the specification's mip level sizing: halved, and never below 1, as Lesson 48's `MipExtent` keeps it. The test asks for 1 pixel of the texture 1000 wide and 2048 high, 12 levels, and expects level 11; without the floor, the walk stops at level 9, where the next level's width would be 1000 shifted right ten times, 0. Caught ("mip: no one-texel floor"); that run's output is kept in `renders/keep_floor.txt`: `DesiredMip(1u, 1000u, 12u) == 11u`, "got: 9 == 11".
never past `mipLevels - 1` | the header: "at most mipLevels - 1". For a 2048 texture of 12 levels the test expects level 11 for 1 pixel and for 0; with 5 levels, level 4 for 1 pixel; with 1 level, level 0. The walk's first question asked of this level, not the next, is caught ("mip: one level too far").

@checks

@hint
One `while` loop. `std::max(baseSize >> (level + 1u), 1u)` is the next level's size; mind that the loop asks about the
next level, `level + 1u`, not this one, so it stops at the last level whatever the screen asks. Put the comparison
with `mipLevels` first in the condition, so the size of a level that does not exist is never worked out.

@pseudo
if mipLevels == 0: return 0
level = 0
while level + 1 < mipLevels
      and max(baseSize >> (level + 1), 1) >= screenPixels:
    level = level + 1
return level

@mine

@seen

## Step 10 · The device's budget {quick} `Core::Result<std::vector<HeapBudget>> QueryHeapBudgets(VkPhysicalDevice physical);`

@job
`QueryHeapBudgets` asks the physical device, through `VK_EXT_memory_budget`, for each memory heap's size, budget and
usage, now, and returns one `HeapBudget` for each heap, in heap order. A device that does not list the extension gets
`FeatureUnsupported`, "the device does not have VK_EXT_memory_budget".

@idea
1. **A question to the physical device.** No logical device is needed: Step 2 measured the query working for a device
   made without the extension, and quoted the specification, which lets a physical-device query use an extension the
   device lists. So the extension has to be supported, not enabled.
2. **Is the extension there?** `vkEnumerateDeviceExtensionProperties` lists the device's extensions, called twice as
   Lesson 10's `DescribePhysicalDevice` does it ([Lesson 10](lesson:10#step-27), Step 27): once for the count, once
   for the list. When none is named `VK_EXT_memory_budget`, the answer is an `Error` ([Lesson 10](lesson:10#step-1),
   Steps 1 and 4: a failure that keeps its reason, and a code to branch on) with the code `FeatureUnsupported`, returned in the `Result`
   in place of the heaps.
3. **One call fills two structures.** The budgets come the way Vulkan extends a query: the extension's structure,
   `VkPhysicalDeviceMemoryBudgetPropertiesEXT`, linked onto the `pNext` of the core one,
   `VkPhysicalDeviceMemoryProperties2` (the `pNext` chain, [Lesson 06](lesson:6#step-5), Step 5, used here for reading,
   as Lesson 10's Step 27 reads a GPU's subgroup properties). Each says what it is in its `sType`, and one call of
   `vkGetPhysicalDeviceMemoryProperties2` fills both.
4. **Only the heaps there are.** The arrays that come back are `VK_MAX_MEMORY_HEAPS` long, 16 entries; only the first
   `memoryHeapCount` entries of `memoryHeaps` are heaps (the specification, Vulkan-Docs 1.4.357: the count "is the
   number of valid elements in the memoryHeaps array"), and past that count `heapBudget` and `heapUsage` are 0 (the
   same page: they "must be zero for array elements greater than or equal to
   VkPhysicalDeviceMemoryProperties::memoryHeapCount").
5. **Asked each time.** The specification calls the budget an estimate and says the values "are not invariant": they
   change as memory is used. So the function asks the device on every call and keeps nothing; a caller that wants
   today's numbers asks again.

@plan
1. In `QueryHeapBudgets`: ask `vkEnumerateDeviceExtensionProperties` for the number of the device's extensions, then
   for the list.
2. If no extension in the list has the name `VK_EXT_MEMORY_BUDGET_EXTENSION_NAME` (compare with `std::strcmp`),
   return an `Error` with `ErrorCode::FeatureUnsupported` and `"the device does not have VK_EXT_memory_budget"`.
3. Make a `VkPhysicalDeviceMemoryBudgetPropertiesEXT` and a `VkPhysicalDeviceMemoryProperties2`, both zeroed, each
   with its `sType`, and point the second's `pNext` at the first.
4. Call `vkGetPhysicalDeviceMemoryProperties2` with the physical device and the second structure.
5. For each heap index below the heap count in the second structure's memory properties, add a `HeapBudget`: that
   heap's size, the budget structure's budget at that index, and its usage at that index.
6. Return the list.

@rules
the device's extensions listed with `vkEnumerateDeviceExtensionProperties` (the count, then the list); without `VK_EXT_memory_budget`, `FeatureUnsupported` | the header: "FeatureUnsupported when the device does not have VK_EXT_memory_budget"; the specification lets the query use the extension only when the device lists it (Step 2). The text of the error is not checked. The test looks for the extension itself, and skips only when the device truly lacks it, so a check that wrongly answers "unsupported" fails rather than skips, and is caught (`renders/mutations.out`, "budget: says unsupported when it is"). On a GPU that has the extension, the check left out passes ("budget: no extension check (passes)"): that half is checked only by reading it.
a `VkPhysicalDeviceMemoryBudgetPropertiesEXT` in the `pNext` of a `VkPhysicalDeviceMemoryProperties2`, each with its `sType`, filled by `vkGetPhysicalDeviceMemoryProperties2` | the specification: the extension's answers come only in that structure, and a `VkPhysicalDeviceMemoryProperties2`'s `pNext` may hold it (VUID-VkPhysicalDeviceMemoryProperties2-pNext-pNext); each `sType` must name its structure (VUID-VkPhysicalDeviceMemoryProperties2-sType-sType, VUID-VkPhysicalDeviceMemoryBudgetPropertiesEXT-sType-sType). Not chained, the budgets stay 0, and the test, which expects every budget above 0, fails ("budget: not chained"); that run's output is kept in `renders/keep_chain.txt`: `(*heaps)[h].budget > 0u`, "got: 0 >  0".
one `HeapBudget` for each of the first `memoryHeapCount` heaps, in heap order: the heap's `size`, its `heapBudget`, its `heapUsage` | the header: "Each memory heap ... in heap order"; the arrays are `VK_MAX_MEMORY_HEAPS` long, and the entries past `memoryHeapCount` are not heaps. The test expects as many as `vkGetPhysicalDeviceMemoryProperties` lists, each the same size, and each budget above 0 and at most its heap's size. One heap too many is caught ("budget: one heap too many"). The usage put in place of the budget passes on this GPU, whose usage is above 0 and below the heap's size ("budget: usage as budget (passes)"): the usage is checked only by reading it.
asked on every call, nothing kept | the header: "The values change from call to call; ask again rather than keep them"; the specification: "The values returned in this structure are not invariant." The test asks once, so an answer kept from the first call passes ("budget: kept from the first call (passes)"): checked only by reading it.

@checks The test needs a GPU with `VK_EXT_memory_budget`: on a machine without one it is skipped, and says so. What you see now is from the course's GPU, which has it.

@hint
`std::any_of` with `std::strcmp` against `VK_EXT_MEMORY_BUDGET_EXTENSION_NAME` finds the extension in the list. Both
structures are value-initialised and given their `sType`; the budget structure's address goes in the properties'
`pNext`. The heaps are in `properties.memoryProperties.memoryHeaps`, the budgets in `heapBudget` and `heapUsage`.

@pseudo
extensions = vkEnumerateDeviceExtensionProperties(physical)
             (the count, then the list)
if none is named VK_EXT_MEMORY_BUDGET_EXTENSION_NAME:
    return Error(FeatureUnsupported,
                 "the device does not have VK_EXT_memory_budget")
budget = { sType MEMORY_BUDGET_PROPERTIES_EXT }
properties = { sType MEMORY_PROPERTIES_2, pNext = &budget }
vkGetPhysicalDeviceMemoryProperties2(physical, &properties)
heaps = empty
for h below properties.memoryProperties.memoryHeapCount:
    append { memoryHeaps[h].size, budget.heapBudget[h],
             budget.heapUsage[h] }
return heaps

@mine

@seen

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 74)
TestEngine.bat 74
REM this lesson and every one before it
TestEngine.bat 74 upto
```

@tests
An item is in flight for as many frames as are in flight | in flight
Resident and evictable bytes are counted apart | two sums
An item larger than the budget can never fit | never
Nothing is evicted when there is already room | room
The least recently used item is evicted first | oldest first
Items last used in the same frame go by priority, then by [[id]] | the ties
Enough items are taken to make the room, and no more | enough
An item in flight is never evicted | kept
A load that cannot fit evicts nothing | refused first
A budget already overspent frees the overspend too | the overspend
The desired level is the smallest that still covers the screen | the level
A tiny footprint asks for the last level, and no further | the last
The device reports a budget for every heap | on the GPU

**Done when** all 13 pass, and `TestEngine.bat 74 upto` passes too. One needs a GPU with `VK_EXT_memory_budget`; on a
machine without one it is skipped, and says so. The model of Step 3 ran on the CPU; no GPU with memory of its own was
available to measure a budget that changes.

The maintainer's `renders/mutations.py` makes 31 small changes to the reference's code for this lesson, at least one
for each rule of Steps 7 to 10; `renders/mutations.out` shows which tests fail for each. 26 were caught by a test that
failed, and none crashed the run. The five not caught are the five the rules say no test can see. Two change nothing:
the in-flight items left among the candidates are always last in the order, behind enough items not in flight, which
the check before has made sure of (Step 8); and `DesiredMip`'s early return for 0 levels gives the 0 the walk gives
anyway (Step 9). Two cannot be seen on the course's GPU (Step 10): `QueryHeapBudgets` without its check for the
extension, on a GPU that has it; and a usage reported as the budget, which on this GPU is still above 0 and below the
heap's size. One cannot be seen on any GPU: an answer kept from the first call, since the test asks once. The opposite of the first, the check
answering "unsupported" on a GPU that has the extension, is caught: the GPU test looks for the extension itself, and
runs whenever it is there.

@box At work
This is the course's own summary of how a streamer in an engine decides; it was not checked against any engine's
source or documentation. A budget the engine sets, below what the device reports so
the driver and other programs keep room; requests sorted by what the frame needs most; evictions decided as a whole,
oldest first, never anything a frame in flight uses; and the level chosen from the size on screen, so that most
textures in a frame are loaded far from level 0.
@end

# Where this shows up next

- [Lesson 75](lesson:75) is buffer device address.
- [Lesson 76](lesson:76) streams the tiles of a sparse image: its App A asks `ChooseEvictions` what to evict for each
  load, with Step 4's count of frames in flight.
- [Lesson 78](lesson:78) looks for its own extension the way `QueryHeapBudgets` does in Step 10.
