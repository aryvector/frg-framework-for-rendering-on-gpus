lesson: 42
title: The bindless table
emoji: 🗂️
kind: Engine
time: about an hour and a half: ten minutes of warm-up, forty of reading with measurements, then four steps, each checked.

# Warm-up

One fixit from Lesson 41, about ten minutes. A colleague's streamer gives a texture's slot back after its draw is
submitted and waits one frame: before you open a hint, say which frame first waits for the draw's fence.

@fixit 41a

# Before you start

@outcome
The table Lesson 41's slots number: one descriptor set with one binding, an array of combined image samplers as long
as the table, that every shader reads by index. Its four binding flags, what each one allows, and what the validation
layer says when one is left out, measured: here, nothing, which is why the flags are set from the rules and not from
a test. A descriptor that a pending dispatch reads, rewritten through a table that reuses slots at once: the dispatch
read the new texture, with no message. Your FRG gains 13 functions: the table on Lesson 30's [[layouts]] and
allocator and Lesson 41's slots, the variable-count `Allocate` of Lesson 30's allocator, `SetDescriptorIndexing`, and
the grouping of updates into few writes; 12 tests, 4 of them on the GPU.

**Time:** about an hour and a half: ten minutes of warm-up, forty of reading with measurements, then four steps,
each checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One set for every texture {background}

Lesson 41 handed out the numbers; this lesson builds what they number. A `BindlessTable` is one descriptor set with one
binding, binding 0: an array of `capacity` combined image samplers. A shader declares it as an array without a size,
`layout(set = 0, binding = 0) uniform sampler2D textures[];`, and reads `textures[nonuniformEXT(index)]`, the index
from a push constant or a material. Three parts from earlier lessons make it:

@figure parts

`Add` takes a slot from Lesson 41's `BindlessIndexAllocator` and writes the texture's descriptor into that element;
`Remove` gives the slot back, and `EndFrame` advances the slots' frame count, so that a removed index comes back only
when no frame in flight can read it. The descriptor stays in the element until the slot is given out again.

## Step 2 · The four flags {background}

A binding that is written while frames use it, and that is mostly empty, needs four permissions, one flag each. In the
Vulkan specification's words:

| Flag | What it allows |
|---|---|
| `PARTIALLY_BOUND` | "descriptors in this binding that are not dynamically used need not contain valid descriptors at the time the descriptors are consumed": slots nobody has written yet. |
| `UPDATE_AFTER_BIND` | descriptors "updated between when the descriptor set is bound in a command buffer and when that command buffer is submitted": "the submission will use the most recently set descriptors for this binding and the updates do not [[invalidate]] the command buffer". |
| `UPDATE_UNUSED_WHILE_PENDING` | descriptors updated "after a command buffer has bound this descriptor set, or while a command buffer that uses this descriptor set is pending execution, as long as the descriptors that are updated are not used by those command buffers"; with `PARTIALLY_BOUND`, "not dynamically used". |
| `VARIABLE_DESCRIPTOR_COUNT` | "a variable-sized descriptor binding whose size will be specified when a descriptor set is allocated": the [[layout]]'s count is "an upper bound", and it must be the last binding. |

A table needs the first three: most of its slots are empty; `Add` runs while a frame is being recorded with the table
bound, and while earlier frames that bind it are in flight. The fourth lets one [[layout]], shared by every pipeline,
serve sets of different sizes; here the [[layout]] and the set are both made with `capacity`, so it costs nothing and
keeps that door open. `UPDATE_AFTER_BIND` also
asks that the [[layout]] be made with `VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT` and the pool with
`VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT`: Lesson 30's checks enforce the [[layout]] flag; the pool flag is checked
only by the validation layer (VUID-VkDescriptorSetAllocateInfo-pSetLayouts-03044), and Step 10 sets both. Each flag needs a feature of the
device too, which `DeviceBuilder::SetDescriptorIndexing(true)` turns on with the rest of descriptor indexing (Lesson
10 chains them). An app, whose device `App::CreateDevice` makes, asks for the six features the table uses with
`DeviceFeatureSet::DescriptorIndexing()` ([Lesson 06](lesson:6#step-16)).

## Step 3 · Left out, measured {background}

A table of 8 made five ways: with all four flags, and with each one left out. Element 0 is written red and the others
left empty; a dispatch, recorded after some GPU work that takes a while, reads element 0 and writes the colour out.
After the set is bound and before the submit, element 0 is rewritten blue: that is `UPDATE_AFTER_BIND`'s case. While
the submit is pending, element 3, which the dispatch does not read, is written: that is `UPDATE_UNUSED_WHILE_PENDING`'s.
The elements left empty are `PARTIALLY_BOUND`'s. Without `UPDATE_AFTER_BIND` the [[layout]] and the pool are also made
without their update-after-bind flags, as a [[layout]] with no update-after-bind binding would be made: the rules ask for
those two flags only with `UPDATE_AFTER_BIND`. A sixth way leaves out both update flags. What the validation
layer (version 1.4.357, its default checks) said at each moment, and what the dispatch read:

@terminal renders/make.out 1-54

The first line names the GPU and the layer these runs used, as the program found them. The second shows that the
layer's messages reach the program: a buffer of size 0, made on purpose, is reported. Every way whose submit went through read blue, on llvmpipe, the CPU driver these runs used (no hardware GPU was
tried). Way by way:

- Without `VARIABLE_DESCRIPTOR_COUNT` no rule is broken: the specification says a count chained for a [[layout]] with no
  variable binding is ignored, and the binding is simply 8 long.
- Without `PARTIALLY_BOUND` the empty elements break the rule that every descriptor a shader statically uses must be
  valid. Nothing was reported.
- Without `UPDATE_AFTER_BIND`, `UPDATE_UNUSED_WHILE_PENDING` still allows updates after the bind, but only of
  descriptors the command buffer does not use; element 0 is used, so its rewrite is outside what the flags allow.
  Nothing was reported.
- Without `UPDATE_UNUSED_WHILE_PENDING`, `UPDATE_AFTER_BIND` covers the time from the bind to the submit, and the write
  while pending is outside it. Nothing was reported.
- Without either update flag the layer spoke, twice. The rewrite after the bind made the command buffer invalid, and
  `vkEndCommandBuffer` was reported. This program runs with the tests' messenger, which stops in the layer every call
  the layer reports as an error, so the end of recording was stopped there: `vkEndCommandBuffer` returned
  `VK_ERROR_VALIDATION_FAILED_EXT`, where every other way's returned `VK_SUCCESS`. Then the submit was reported too: a
  command buffer submitted must be executable or pending (`VUID-vkQueueSubmit2-commandBuffer-03874`). The submit was
  stopped as well, and `vkQueueSubmit2` returned an error (FRG's `VulkanCallFailed`): nothing ran, so this way has no
  colour to show.

Why the layer said nothing with one update flag left: the specification's own rules for a set written while a command
buffer uses it leave out, in so many words, every binding that has either update flag. The sentence that makes a
command buffer invalid applies only when "any of the descriptor bindings that are updated were not created with" the
`UPDATE_AFTER_BIND` or `UPDATE_UNUSED_WHILE_PENDING` bit; and `VUID-vkUpdateDescriptorSets-None-03047`, that a set
written must not be used by a command buffer that is pending, holds only "for bindings which were created without"
either bit. So the ways with one update flag left break no VUID. What they do is outside what Step 2's descriptions of
the flags allow, and no VUID states that, so the layer has no check to run on it. The layer (version 1.4.357, its
default checks) did what the VUIDs say.

The driver here read blue in every way whose submit went through, the ways that go outside what the flags allow too. The
specification leaves what those ways do undefined, so another driver need not do the same. The flags come from Step 2's rules, and a test that passes without
one proves nothing about it. This was not tried with the layer's GPU-assisted checks.

## Step 4 · A descriptor in use, rewritten {background}

Lesson 41, Step 3 showed a slot reused too early with a stand-in table. Here with the real one: FRG's
`BindlessTable` made with 0 frames in flight, so that a removed index comes back at once. Red is added and gets index
0; a dispatch is recorded to read index 0, after GPU work that takes a while, and submitted. While it is pending, red
is removed and green added:

@terminal renders/make.out 55-58

Green took index 0, the dispatch that was recorded to read red read green, and the layer (version 1.4.357) said
nothing: the table's binding has both update flags, and `VUID-vkUpdateDescriptorSets-None-03047` holds only for a
binding with neither (Step 3). Writing a descriptor that a pending command buffer uses is outside every flag of Step
2: `UPDATE_UNUSED_WHILE_PENDING` covers only the ones it does not use. No VUID states that, so the layer has no check
for it; whether the layer's GPU-assisted checks would see it was not tried. The table's own answer is Lesson 41's: made with the frames in flight, a removed index
waits until no frame can read it, and the test "A full table refuses, and a removed index comes back after the frames
in flight" holds it to that.

## Step 5 · Few writes for many updates {background}

A frame that loads many textures makes many updates. One `VkWriteDescriptorSet` can write a run of consecutive
elements, so updates sorted by index and grouped into runs need fewer writes. `GroupWrites` does the grouping; a
duplicate index is the same element written again, and does not lengthen a run. 1,000 updates, spread over 1,200
slots out of order, every tenth the same slot as the one before:

@terminal renders/make.out 59-59

900 distinct slots, in 261 runs: 261 writes instead of 1,000. How much that saves in time depends on the driver; it was
not timed here. The table's `Add` writes one descriptor at a time, and nothing in FRG calls `GroupWrites` yet:
a loader that collects a frame's updates calls it, then writes each run with one `VkWriteDescriptorSet` whose
`descriptorCount` is the run's `count` and whose `pImageInfo` points at that many image infos in index order. A slot
named twice is one element of its run, so it gets one image info: the later update's, the texture that the two
updates written one after the other would leave there. `GroupWrites` returns only first indices and counts, so the
loader takes each element's texture from its own list.

## Step 6 · The size, chosen when the set is made {background}

The table's [[layout]] declares `capacity` elements, and `VARIABLE_DESCRIPTOR_COUNT` makes that an upper bound: the set
gets its real size when it is allocated, through a `VkDescriptorSetVariableDescriptorCountAllocateInfo` chained to the
allocate info. Lesson 30 declared `DescriptorAllocator::Allocate(layout, variableCount)` and left it for here (its
Step 9). Without the chained count, the variable binding of the set has 0 elements, and every write into it is
outside the set; the test "A set with a variable count holds that many descriptors" writes the last of 3. Here the
table's allocation asks for its whole capacity. The device's limits count the [[layout]]'s full count, so a renderer
that must stay under them makes the [[layout]]'s `capacity` smaller; a smaller variable count does not help. A missing
count makes that test fail; it runs before the table's tests, because "Textures added to the table are read by their
indices" writes into a set with no room, and on the course's driver that can crash the run.

# Part 2 · Where the code goes

## Step 7 · Three files {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Descriptors/BindlessTable.cpp` (new) | `RequiredBindingFlags`, `GroupWrites`, `MissingDescriptorIndexing`, and the 9 functions of `BindlessTable` | 8, 10, 11 |
| `frg/src/Descriptors/DescriptorSetLayout.cpp` (yours, Lesson 30) | `DescriptorAllocator::Allocate(layout, variableCount)` | 9 |
| `frg/src/Devices/Device.cpp` (yours, Lesson 06) | `DeviceBuilder::SetDescriptorIndexing` | 9 |

`BindlessTable.hpp` declares the table with its members: `sets_`, an `std::optional<DescriptorAllocator>` (the
allocator's default constructor is private, so the table cannot make an empty one); `set_`, the one set; `capacity_`; `slots_`, a `BindlessIndexAllocator`
(Lesson 41) made empty and replaced in `Create`; `layout_`, the set layout, kept alive because a set may not be
updated once its [[layout]] is destroyed; and `device_`, for the writes. `BindlessTable.cpp`'s functions go inside
`namespace FRG::Descriptors`, with a `using namespace` line above it for each other module the file names: `FRG::Core`
(`Result`, `Error`, the log) and `FRG::Devices` (`Device`). Run `TestEngine.bat 42` (Linux: `./TestEngine.sh 42`) before writing anything (output from Linux;
MSVC prints the parameter types in its own words, not run here):

@terminal sim/step-0.txt 34-55

# Part 3 · Build it

## Step 8 · The flags and the runs {think} `VkDescriptorBindingFlags RequiredBindingFlags() noexcept;   std::vector<WriteRun> GroupWrites(std::vector<BindlessUpdate> updates);`

@job
Two free functions, in the new `BindlessTable.cpp`. `RequiredBindingFlags` returns the binding flags a bindless
table's binding must declare: the four of Step 2, as one value. `GroupWrites` takes the updates a frame collected, in
any order and perhaps with a slot named twice, and returns the fewest runs of consecutive slots that cover them (Step
5), each a `WriteRun` of a first index and a count, in index order. An empty list gives no runs. Neither can fail.

@idea
1. **The flags, as one value.** The four of Step 2, combined into one `VkDescriptorBindingFlags`. A caller hands it
   straight to the set layout builder's `SetBindingFlags` ([Lesson 30](lesson:30#step-11)), and can log what it asks
   for. Why all four, when Step 3 saw no message with one left out: each allows a use the table makes (Step 2), and
   the specification is the only judge here, not what one driver let through.
2. **Nothing to group, nothing to return.** An empty list is answered first, with no runs: the walk below opens its
   first run from the first update, which an empty list does not have, and a run of 0 would become a write of no
   descriptors, which Vulkan forbids.
3. **Sort first, on a copy.** A run is a stretch of neighbours in the table. It can be seen in one pass only once
   neighbours in the table are neighbours in the list, so the updates are sorted by index. They come by value, so the
   function sorts its own copy and the caller's list stays as it was.
4. **One walk, one run open.** The first update opens a run of one element. Each later index is one of three things:
   the run's last element again (a duplicate: the same element written twice, which changes nothing), the element just
   after the run (the run grows by one), or anything further on (a gap: the run is done, and a new run of one opens at
   that index). The first two can never be the same index, so the order in which you test them does not matter.
5. **The last run, closed by hand.** The walk adds a run to the list only when the next run opens. So the run still
   open when the walk ends is added by nobody, unless you add it after the loop. The figure is the whole walk.

@figure flags_flow

@plan
1. In the new `BindlessTable.cpp`, `RequiredBindingFlags`: return `VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT`,
   `VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT`, `VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT` and
   `VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT`, combined with a bitwise or.
2. `GroupWrites`: start an empty list of runs. If there are no updates, return it.
3. Sort the updates by their index.
4. Open a run at the first update's index, with a count of `1u`.
5. Walk the updates from the second one on. For each index: if it is the run's last element (the run's first index
   plus its count, less one), go on to the next update; if it is the element just after the run (the first index plus
   the count), add one to the run's count; otherwise append the run to the list, and open a new run of `1u` at this
   index.
6. After the walk, append the run still open, and return the list.

@rules
`RequiredBindingFlags` holds all four: `PARTIALLY_BOUND`, `UPDATE_AFTER_BIND`, `UPDATE_UNUSED_WHILE_PENDING` and `VARIABLE_DESCRIPTOR_COUNT` | each allows a use the table makes (Step 2). The test "The binding flags include all four a bindless table needs" checks each of the four bits; no measurement can: in Step 3 the layer reported nothing with any one flag left out.
the updates are sorted by index before the walk | the header: "The runs are in order of index". The test "Unsorted input is grouped correctly" gives 7, 2, 8, 1 and expects two runs: 1 for 2, then 7 for 2.
an index equal to the run's last element changes nothing | the header: a duplicate index "must not lengthen the run". The test "A duplicate index does not lengthen a run" gives 3, 3, 4 and expects one run, 3 for 2.
an index just after the run makes the run one longer | the header: each run "covers consecutive indices". The test "Consecutive updates collapse into one write" gives 4, 5, 6 and expects one run, 4 for 3.
any other index closes the run and opens a new one of 1 at it | the header: "a new run starts wherever the next distinct index is not one past the previous"; a run spanning the gap would write slots nobody asked to change. The test "A gap starts a new write" gives 0, 1, 5, 6 and expects two runs, the first of 2, then 5 for 2.
an empty list gives no runs | the header: "No updates: no runs". A run of 0 would become a write of no descriptors (`VUID-VkWriteDescriptorSet-descriptorCount-arraylength`: "descriptorCount must be greater than 0"). The test "An empty list produces no writes" expects an empty vector.
the run still open is added after the walk | without it the last run is lost. The test "A single update produces one write of one" gives 42 and expects one run, 42 for 1.

@checks

@hint
`std::sort` over the vector, with a lambda that compares two `BindlessUpdate`s by their `index`. `WriteRun{index, 1u}`
makes a run of one. The walk starts at the second update, since the first opened the run. The flags are
`VK_DESCRIPTOR_BINDING_..._BIT` constants, combined with `|`.

@pseudo
RequiredBindingFlags():
    PARTIALLY_BOUND | UPDATE_AFTER_BIND
        | UPDATE_UNUSED_WHILE_PENDING | VARIABLE_DESCRIPTOR_COUNT

GroupWrites(updates):
    runs = empty
    if updates is empty: return runs
    sort updates by index
    run = { firstIndex = the first update's index, count = 1 }
    for each later update, with index i:
        if i == run.firstIndex + run.count - 1: skip it   (a duplicate)
        else if i == run.firstIndex + run.count: run.count += 1
        else: add run to runs; run = { i, 1 }              (a gap)
    add run to runs                                       (the last one)
    return runs

@mine

@seen Seven of 12: the six of `GroupWrites` and the flags. The three on the GPU wait for `SetDescriptorIndexing` (Step 9), then the table; the two of Step 10 wait for it.

## Step 9 · Descriptor indexing, and the variable count {quick} `DeviceBuilder& SetDescriptorIndexing(bool enabled);   Result<VkDescriptorSet> Allocate(const DescriptorSetLayout& layout, uint32_t variableCount);`

@job
Two additions to files of yours. `DeviceBuilder::SetDescriptorIndexing`, in `Device.cpp`, lets a program ask its device
for descriptor indexing, the features a bindless table needs (Lesson 10 turns them on), and returns the builder.
`DescriptorAllocator::Allocate(layout, variableCount)`, in `DescriptorSetLayout.cpp`, allocates a set as Lesson 30's
`Allocate(layout)` does, and also tells Vulkan how many descriptors the [[layout]]'s variable-sized binding gets in this
set (Step 6). It fails as Lesson 30's does.

@idea
1. **The setter records a wish.** `SetDescriptorIndexing` stores the flag in the builder's description and returns the
   builder, as the other setters you wrote in [Lesson 06](lesson:6#step-15) do. Nothing more is needed: Lesson 10's
   `Device::Create` already turns on the seven Vulkan 1.2 features the flag stands for when it is asked
   ([Lesson 10, Step 30](lesson:10#step-30)), and the device's `EnabledFeatures()` then reports it on.
2. **Lesson 30's allocation, all of it.** The new `Allocate` does everything Lesson 30's `Allocate(layout)` does
   ([Lesson 30, Step 18](lesson:30#step-18)): the budget, the pools, the counting, and a set or an error. The two could
   share one body; the course keeps Lesson 30's apart, so that Lesson 30's tests never need this lesson's function
   (Going deeper, at the end).
3. **One structure more, carrying the count.** A `VkDescriptorSetVariableDescriptorCountAllocateInfo`, chained to the
   allocate info, gives one count for each set allocated; this call allocates one set, so it gives one count. Without
   it, the specification says, "the variable lengths are considered to be zero": the set's variable binding would have
   no elements, and every write into it would be outside the set.
4. **Alive through the call.** Vulkan reads the chained structure during `vkAllocateDescriptorSets`, not at the moment
   it is chained. So it is declared in `Allocate`'s own scope, beside the allocate info: it still exists when the call
   reads it. One made inside a block that has ended would leave the allocate info pointing at nothing.
5. **A count of 0 chains nothing.** 0 is what the count is without the structure, so chaining it would change nothing.
   Leaving it out keeps the allocate info exactly Lesson 30's for a caller with no variable binding.

@plan
1. In your `Device.cpp`, `DeviceBuilder::SetDescriptorIndexing`: store the flag given in the description's
   descriptor-indexing feature, and return the builder.
2. In your `DescriptorSetLayout.cpp`, `DescriptorAllocator::Allocate` with a variable count: copy your Lesson 30
   `Allocate`, the one that takes only a [[layout]], whole.
3. Just before its allocate info, make a `VkDescriptorSetVariableDescriptorCountAllocateInfo`: its `sType`, a set count
   of `1u`, and its counts pointing at the variable count given.
4. Chain it to the allocate info's `pNext` when the variable count is not `0u`; otherwise leave `pNext` null.
5. The rest as in Lesson 30: allocate, count the set in its pool, return the set or the error.

@rules
`SetDescriptorIndexing` stores the flag given, and returns the builder | Lesson 10's `Device::Create` turns the features on only when they are asked for. Every GPU test of this lesson makes its device with `SetDescriptorIndexing(true)`, and the table refuses a device without them (Step 10), so "Textures added to the table are read by their indices" fails if the flag is not stored.
the count goes in a `VkDescriptorSetVariableDescriptorCountAllocateInfo` chained to the allocate info, with `descriptorSetCount` 1 and `pDescriptorCounts` pointing at the count | one count per set allocated: a `descriptorSetCount` that is not 0 must equal the allocate info's (`VUID-VkDescriptorSetVariableDescriptorCountAllocateInfo-descriptorSetCount-03045`), and one of 0 means, in the specification's words, "the variable lengths are considered to be zero". The test "A set with a variable count holds that many descriptors" allocates 3 from a [[layout]] of 8, writes element 2, the last of the 3, and fails on any validation error: without the count, that write is outside the set (Step 6).

@checks

@hint
The builder's other setters, in your `Device.cpp`, are the pattern for the first. For the second, copy your Lesson 30
`Allocate(layout)` whole and change only what goes into the allocate info. The structure's `sType` is
`VK_STRUCTURE_TYPE_DESCRIPTOR_SET_VARIABLE_DESCRIPTOR_COUNT_ALLOCATE_INFO`; `pDescriptorCounts` can point at the
parameter itself, which lives until the function returns. Mind the names: my Lesson 30 body already uses `count` in its
loops, so I called the structure `variable`.

@pseudo
SetDescriptorIndexing(enabled):
    desc_.features.descriptorIndexing = enabled;  return *this

Allocate(layout, variableCount):
    Lesson 30's Allocate(layout), unchanged, up to its allocate info;
    just before the allocate info:
        variable = { sType, descriptorSetCount = 1,
                     pDescriptorCounts = &variableCount }
    info.pNext = &variable if variableCount != 0, else null
    the rest unchanged: allocate, count it in the pool, return it

@mine

@seen Eight of 12: "A set with a variable count holds that many descriptors" passes.

## Step 10 · The table, made {think} `std::string MissingDescriptorIndexing(const VkPhysicalDeviceVulkan12Features& enabled);   static Core::Result<BindlessTable> Create(const Devices::Device& device, uint32_t capacity, uint32_t framesInFlight);   VkDescriptorSet Handle() const noexcept;   VkDescriptorSetLayout Layout() const noexcept;   uint32_t Capacity() const noexcept;`

@job
`MissingDescriptorIndexing` names the features of descriptor indexing a set of Vulkan 1.2 features lacks: six, in
the header's order, joined by ", ", or nothing when all are there. `Create` makes a whole table: one descriptor set whose one binding, binding 0, is an array of `capacity` combined image
samplers for every shader stage (Step 1), with the four flags; the [[layout]] and the pool that set needs; and Lesson 41's
slots for its indices, which wait `framesInFlight` frames. It refuses a device without descriptor indexing
(`FeatureUnsupported`, naming what is missing) and a capacity of 0 (`InvalidArgument`), and passes on any error from the parts it makes.
`Handle`, `Layout` and `Capacity` report the set, its [[layout]] and its size.

@idea
1. **Refuse what cannot work, before making anything.** A device without descriptor indexing first: the header
   promises that `Create` refuses it rather than leave it to the driver, and a driver need not refuse what breaks the
   rules ([Lesson 30, Step 8](lesson:30#step-8)): the table could be made, and only the validation layer would say so.
   The device's `EnabledVulkan12Features()` says what it was made with: your `Device::Create` keeps the Vulkan 1.2
   structure it enabled ([Lesson 23](lesson:23#step-10), Step 10), however the features were asked for. A program's
   own device asks with `SetDescriptorIndexing` (Step 9); an app's, made by `App::CreateDevice`, with a
   `DeviceFeatureSet` and `DescriptorIndexing()` (Lesson 06). So `Create` must not ask `EnabledFeatures().descriptorIndexing`:
   only the setter sets that flag, and an app's device would be refused with every feature on. Then a
   capacity of 0: a table with no slots can hold nothing, the caller's mistake, said before anything is made. Each
   refusal is logged once, where it is found, as every FRG function logs its own failures (Lesson 10).
2. **The slots, told the numbers.** The table's members are made before `Create` knows the capacity, so its slots
   start as an empty `BindlessIndexAllocator` ([Lesson 41, Step 8](lesson:41#step-8)). One made with the capacity and
   the frames in flight replaces it: it is a value, so assigning a new one is enough.
3. **The [[layout]], with every flag Step 2 asks for.** Lesson 30's `DescriptorSetLayoutBuilder`
   ([Lesson 30, Step 11](lesson:30#step-11)): binding 0, `capacity` combined image samplers, for every shader stage
   (one table, read by vertex, fragment and compute shaders alike), with `RequiredBindingFlags()` (Step 8). An
   update-after-bind binding needs the [[layout]]'s update-after-bind-pool flag, and Lesson 30's checks refuse the [[layout]]
   without it ([Lesson 30, Step 13](lesson:30#step-13)). Its `Build` ([Lesson 30, Step 14](lesson:30#step-14)) gives
   the [[layout]], or an error it has already logged.
4. **The pool, to match the [[layout]].** Lesson 30's `DescriptorAllocatorBuilder` ([Lesson 30, Step
   17](lesson:30#step-17)): one set per pool, `capacity` combined image samplers per set, and the pool's
   update-after-bind flag, which a set of such a [[layout]] must come from. The table is one set for the program's life,
   so a pool sized for exactly it wastes nothing. Its `Build` gives the allocator, or an error it has logged.
5. **The one set, sized when it is made.** Step 9's `Allocate` with a variable count of `capacity`: the set gets all of
   it (Step 6). It gives the set, or an error it has logged.
6. **Name what is missing.** Six features, each one an app could forget. `MissingDescriptorIndexing` walks the
   six, in the header's order, and names each that is not `VK_TRUE`, so the message says exactly what to ask for,
   and which call asks for all of them.
7. **Kept together, errors passed on.** The table keeps the [[layout]], the allocator (whose pool holds the set), the set
   and the device's handle: `Add` writes into the set through the device, for the table's whole life. An error from a
   part is returned as it is: the part logged it, and logging it again would print it twice.

@figure create_flow

@plan
1. In `BindlessTable.cpp`, `MissingDescriptorIndexing`: for each of the six features, in the header's order, add its
   name when it is not `VK_TRUE`, with ", " between two names; return the names.
2. `Create`: ask `MissingDescriptorIndexing` about the device's `EnabledVulkan12Features()`. If it names anything, log
   a `FeatureUnsupported` error with the category name `"Bindless"`, the message below in the pseudocode, and return
   it.
3. If the capacity is `0u`, log an `InvalidArgument` error the same way, and return it.
4. Make a table: `Create` is a member, so the private default constructor is open to it. Set its device handle and
   its capacity, and replace its slots with a `BindlessIndexAllocator` of the capacity and the frames in flight.
5. Build the [[layout]] with a `DescriptorSetLayoutBuilder`: binding `0u`, `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER`,
   `VK_SHADER_STAGE_ALL`, the capacity; the binding flags `RequiredBindingFlags()` returns; the [[layout]] flag
   `VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT`. If that fails, return its error; otherwise move the
   [[layout]] into the table.
6. Build the allocator with a `DescriptorAllocatorBuilder`: `1u` set per pool, the capacity in combined image samplers
   per set, the pool flag `VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT`. If that fails, return its error;
   otherwise put the allocator in the table's optional.
7. Allocate the set from the table's allocator, with the table's [[layout]] and a variable count of the capacity. If that
   fails, return its error; otherwise keep the set in the table, and return the table.
8. `Handle` returns the set, `Layout` the [[layout]]'s handle, `Capacity` the capacity.

@rules
`MissingDescriptorIndexing`: the names of the six not `VK_TRUE`, in the header's order, joined by ", "; empty for all six | the header. The test asks of a structure with none on (all six named, in order), with only `descriptorIndexing` on (still all six: it is not one of them), with all but the last (that one alone), and with all (empty).
a device is judged by `EnabledVulkan12Features()`, not by `EnabledFeatures().descriptorIndexing` | the header: "Create reads Device::EnabledVulkan12Features, so either way counts". The test makes a device from a `DeviceFeatureSet` with `DescriptorIndexing()`, checks that `EnabledFeatures().descriptorIndexing` is false there, and expects a table.
a device without one of the six is refused, `FeatureUnsupported`, logged, the message "a bindless table needs descriptor indexing; the device was made without " + the names + ": DeviceFeatureSet::DescriptorIndexing(), or DeviceBuilder::SetDescriptorIndexing(true)" | the header: `Create` "refuses a device without them, naming each one missing". The test makes a device with six of the seven and finds "the device was made without shaderSampledImageArrayNonUniformIndexing:" and "DeviceFeatureSet::DescriptorIndexing()" in the message. That it is logged is checked only by reading it.
the slots are a `BindlessIndexAllocator` of `capacity` and `framesInFlight` | the header: a removed index waits `framesInFlight` frames (Lesson 41). The test "A full table refuses, and a removed index comes back after the frames in flight" makes a table of 3 with 2 frames in flight, and expects a removed index back only after two `EndFrame`s.
the [[layout]]: binding 0, `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER`, `capacity` of them, with `RequiredBindingFlags()` and the [[layout]] flag `VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT` | the shader reads `textures[]` at set 0, binding 0, as the test's compute shader does. An update-after-bind binding needs the [[layout]] flag (`VUID-VkDescriptorSetLayoutCreateInfo-flags-03000`), and Lesson 30's checks refuse the [[layout]] without it: `Create` fails, and with it "Textures added to the table are read by their indices" and "A full table refuses, and a removed index comes back after the frames in flight". The failed test's report, kept in renders/mutations.out, says why: "no table: the descriptor set layout is not valid: binding 0 is update-after-bind but the [[layout]] lacks UPDATE_AFTER_BIND_POOL (VUID-VkDescriptorSetLayoutCreateInfo-flags-03000)".
the pool is made with `VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT` | a set of a [[layout]] made with the update-after-bind-pool flag must come from a pool made with this one (`VUID-VkDescriptorSetAllocateInfo-pSetLayouts-03044`). Only the validation layer checks it (Step 2). Handed the call, the course's GPU allocates the set anyway: in `renders/pool_flag.out`, a small program of plain Vulkan whose messenger lets every call go on, the layer (version 1.4.357) reports that VUID at the allocation and `vkAllocateDescriptorSets` returns 0, success. Under the tests, with the flag left out, "Textures added to the table are read by their indices" and "A full table refuses, and a removed index comes back after the frames in flight" fail, and the report kept in renders/mutations.out says "no table: vkAllocateDescriptorSets": the allocation failed. Since the same allocation succeeds in pool_flag.out, where the messenger lets the call go on, it is the layer's report that stopped it under the tests' messenger: no set, so no table. Without the layer no test can see it.
the set is allocated with a variable count of `capacity` | without the count the variable binding has no elements (Step 6), and every `Add` writes outside the set. The test "Textures added to the table are read by their indices" adds three textures to a table of 8; with the count left out, that test crashes (renders/mutations.out).
the table keeps the [[layout]] and the allocator as long as it lives | the header: the [[layout]] "lives as long as the table: a set may not be updated once its [[layout]] is destroyed" (the specification 1.4.357, in its chapter on fundamentals, as a general rule with no VUID: "Vulkan objects passed in during the creation or allocation of another object may be accessed by the implementation any time that the created/allocated object is accessed", and "Once an object is freed or destroyed it must not be accessed again, either directly or via access through another object"; the [[layout]] is passed in when the set is allocated). And "When a pool is destroyed, all descriptor sets allocated from the pool are implicitly freed and become invalid": the allocator owns the pool. With the allocator dropped when `Create` returns, "Textures added to the table are read by their indices" and "A full table refuses, and a removed index comes back after the frames in flight" fail (renders/mutations.out).
`Handle` is the set, `Layout` the [[layout]]'s handle, `Capacity` the capacity | "A full table refuses, and a removed index comes back after the frames in flight" expects `Capacity()` 3 from a table of 3; "Textures added to the table are read by their indices" gives `Handle()` and `Layout()` to its compute dispatch.

@checks

@hint
`MissingDescriptorIndexing` can walk a small array of pairs, a member's value and its name. `Create` is a member, so it can use the
private default constructor: make a `BindlessTable` and fill its members. `sets_` is a `std::optional`, because the
allocator's default constructor is private, so the table cannot make an empty one: `emplace` the built allocator into it. `std::move(result).Value()` takes the
value out of a `Result`. A small lambda that logs an error and returns it keeps the two refusals short.

@pseudo
MissingDescriptorIndexing(enabled):
    names = empty
    for each of the six, in the header's order:
        if enabled's member is not VK_TRUE: add its name (", " between two)
    return names

Create(device, capacity, framesInFlight):
    fail = a lambda: log the error (category "Bindless"), return it
    missing = MissingDescriptorIndexing(device.EnabledVulkan12Features())
    if missing is not empty:
        return fail(FeatureUnsupported,
            "a bindless table needs descriptor indexing; the device was "
            + "made without " + missing + ": "
            + "DeviceFeatureSet::DescriptorIndexing(), or "
            + "DeviceBuilder::SetDescriptorIndexing(true)")
    if capacity == 0:
        return fail(InvalidArgument, "a bindless table of capacity 0")
    table: device_ = the device's handle, capacity_ = capacity,
           slots_ = BindlessIndexAllocator{capacity, framesInFlight}
    layout = DescriptorSetLayoutBuilder:
        binding 0, COMBINED_IMAGE_SAMPLER, all stages, capacity;
        binding flags RequiredBindingFlags();
        layout flag UPDATE_AFTER_BIND_POOL;  Build(device)
    on failure: return its error               (Build has logged it)
    table.layout_ = the layout, moved in
    sets = DescriptorAllocatorBuilder:
        1 set per pool; capacity COMBINED_IMAGE_SAMPLER per set;
        pool flag UPDATE_AFTER_BIND;  Build(device)
    on failure: return its error
    table.sets_ = the allocator, emplaced
    set = table.sets_->Allocate(table.layout_, capacity)
    on failure: return its error            (Allocate has logged it)
    table.set_ = the set;  return table

Handle = set_    Layout = layout_.Handle()    Capacity = capacity_

@mine

@seen Ten: `MissingDescriptorIndexing` names what is off, and a device made from a `DeviceFeatureSet` gets its table
while one without a feature is refused. The two GPU tests that use a table also need `Add`.

## Step 11 · Add, Remove, EndFrame {quick} `Result<uint32_t> Add(VkImageView view, VkSampler sampler);   bool Remove(uint32_t index);   void EndFrame();   uint32_t Used() const noexcept;   uint32_t Pending() const noexcept;`

@job
`Add` puts a texture, a view and a sampler, in the table at a free slot, and returns that slot's number for the
shader, which is also the array element the shader reads. With no slot free it refuses with `OutOfMemory`, logged.
`Remove` gives a number back and `EndFrame` counts a frame; `Used` and `Pending` report the slots in use and the slots
waiting. All five pass the slot questions on to Lesson 41's allocator.

@idea
1. **The slots decide.** The table decides nothing about slots itself: every slot question goes to Lesson 41's
   allocator. Its `Acquire` ([Lesson 41, Step 9](lesson:41#step-9)) gives a free index, or nothing when none is free;
   `Release` ([Step 10](lesson:41#step-10)) gives an index back, and returns false when it was not in use; `EndFrame`
   ([Step 11](lesson:41#step-11)) counts a frame, after which a waiting index may come back; `InUse` and `Pending`
   ([Step 8](lesson:41#step-8)) count the slots.
2. **Add: a slot first, then one write.** Ask the slots for an index first: with none, there is nothing to write. With
   one, write one descriptor, the texture, into the array element of that number. The slot number is the array
   element: that is what makes the number `Add` returns the one a shader reads.
3. **Full: say which kind of full.** A table full of textures and a table whose free slots are all waiting for the
   frames in flight are different problems: the first wants fewer textures or more capacity, the second more capacity
   or fewer frames in flight. So the refusal's message gives the capacity, the slots in use and the slots waiting.
4. **Remove writes nothing.** The old descriptor stays in its element until the slot is given out again, and
   `PARTIALLY_BOUND` lets an element nobody reads hold anything. The texture itself, its image and view, must live
   `framesInFlight` more frames too, for Lesson 37's reason ([Lesson 37, Step 1](lesson:37#step-1)): what the GPU reads
   for a frame in flight must stay as it is until that frame is done, and a frame in flight may still read the texture
   through that descriptor.

@plan
1. `Add`: ask the slots for an index. If there is none, make an `OutOfMemory` error whose message gives the table's
   capacity, the slots in use and the slots removed and waiting; log it with the category name `"Bindless"`, and
   return it.
2. Otherwise make an image info of the sampler, the view and `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`.
3. Fill one `VkWriteDescriptorSet`: its `sType`, the table's set, binding `0u`, the index as the array element, one
   descriptor of type `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER`, and the image info.
4. Call `vkUpdateDescriptorSets` with the table's device, that one write, and no copies. Return the index.
5. `Remove`: return what the slots' `Release` returns for the index. `EndFrame`: call the slots' `EndFrame`.
6. `Used`: the slots' `InUse`. `Pending`: the slots' `Pending`.

@rules
the slot first, then the write, into the array element equal to the slot | the index is the array element: "Textures added to the table are read by their indices" adds red, green and blue to a fresh table, expects indices 0, 1 and 2, and reads red, green and blue there.
the write: the table's set, binding 0, one `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER`, the image in `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL` | the binding and the type the [[layout]] declares. The layout is the one the test's textures are in when the shader reads them, and the specification asks that the two match (`VUID-vkCmdDispatch-imageLayout-00344`). No test sees another layout: with `VK_IMAGE_LAYOUT_GENERAL` written in its place, all 10 tests pass (renders/mutations.out), so it is checked only by reading it.
no slot free: `Add` refuses, and writes nothing | the header: `Add` returns "an error when full". The test adds a fourth texture to a table of 3, and twice more while index 1 is pending, and checks only that `Add` fails: with `InvalidArgument` and a shorter message in place of `OutOfMemory` and its own, all 10 tests pass (renders/mutations.out), so the code and the message are checked only by reading them.
`Remove` is the slots' `Release` | the header: `Remove` returns "false, and nothing changes, when the index is not in use". The test removes index 1 (true), then removes it again (false).
`EndFrame` is the slots' `EndFrame` | "A full table refuses, and a removed index comes back after the frames in flight" removes index 1 of a table of 3 with 2 frames in flight, and gets it back only after two `EndFrame`s; never back means `EndFrame` was not passed on.
`Used` is the slots' `InUse`, and `Pending` the slots' `Pending` | "Textures added to the table are read by their indices" expects `Used()` 3 after three `Add`s; the full-table test expects `Used()` 2 and `Pending()` 1 just after removing one of three.

@checks

@hint
`VkDescriptorImageInfo` takes the sampler, the view and the layout, in that order; `VkWriteDescriptorSet` needs its
`sType`, and `vkUpdateDescriptorSets` takes the device, the count of writes and the writes, then 0 copies and a null
pointer. `std::to_string` turns the three numbers into text for the message; log the error as Step 10's refusals are
logged.

@pseudo
Add(view, sampler):
    index = slots_.Acquire()
    if none:
        error = Error(OutOfMemory, "the bindless table is full: "
            + capacity_ + " slots, " + slots_.InUse() + " in use and "
            + slots_.Pending()
            + " removed and waiting for the frames in flight")
        log it (category "Bindless");  return it
    image = { sampler, view, SHADER_READ_ONLY_OPTIMAL }
    write = { sType, dstSet = set_, dstBinding = 0,
              dstArrayElement = index, descriptorCount = 1,
              descriptorType = COMBINED_IMAGE_SAMPLER,
              pImageInfo = &image }
    vkUpdateDescriptorSets(device_, 1, &write, 0, null)
    return index

Remove(index) = slots_.Release(index)
EndFrame()    = slots_.EndFrame()
Used          = slots_.InUse()
Pending       = slots_.Pending()

@mine

@seen All 12.

# Run the tests

## Step 12 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 42)
TestEngine.bat 42
REM this lesson and every one before it
TestEngine.bat 42 upto
```

@tests
Consecutive updates collapse into one write | sorting, `firstIndex + count`
A gap starts a new write | the run ends at a gap
Unsorted input is grouped correctly | `std::sort` first
A duplicate index does not lengthen a run | `firstIndex + count - 1`
An empty list produces no writes | the early return
A single update produces one write of one | the last run pushed
The binding flags include all four a bindless table needs | `RequiredBindingFlags`
MissingDescriptorIndexing names each feature of the six that is off | the six, in order
A device an app's DeviceFeatureSet made is accepted; one without a feature of the six is refused, naming it | `EnabledVulkan12Features`
A set with a variable count holds that many descriptors | the chained count
Textures added to the table are read by their indices | `Create`, `Add`, `dstArrayElement`
A full table refuses, and a removed index comes back after the frames in flight | `slots_`, `EndFrame`

**Done when** all 12 pass, and `TestEngine.bat 42 upto` passes too. Four need a GPU.

@box At work
Bindless tables are where renderers keep every texture, and their bugs are quiet: Step 3 broke rules with no message
and no wrong result; Step 4 rewrote a descriptor in use and got the wrong texture, still with no message. A test suite for such code checks the
rules it can see, as this lesson's do (the flags asked for, the element written, when an index comes back), and runs
on more than one driver: what one driver tolerates, another may not. The validation layer's GPU-assisted checks are
the next tool when a texture is wrong only sometimes.
@end

# Going deeper

@details One body for both Allocates
Lesson 30's `Allocate(layout)` could become `return Allocate(layout, 0u);`, and the copy of Step 9 the only body. The
course keeps them apart so that Lesson 30's tests pass with Lesson 30's code alone; in your own FRG, once both
pass, folding them into one is a fair change to make.
@end

# Where this shows up next

- [Lesson 43](lesson:43) turns to depth precision.
