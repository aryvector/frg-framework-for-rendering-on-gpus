lesson: 42
title: The bindless table
emoji: 🗂️
kind: Engine
time: about an hour and a half: ten minutes of warm-up, thirty of reading with measurements, then four steps, each checked.
shape: 4

# Warm-up

One fixit from Lesson 41, about ten minutes. A colleague's streamer gives a texture's slot back after its draw is
submitted and waits one frame: before you open a hint, say which frame first waits for the draw's fence.

@fixit 41a

# Before you start

@outcome
The table that Lesson 41's slots number: one descriptor set with one binding, an array of textures that every shader
reads by index. Its binding needs four flags. With any one left out, the validation layer said nothing here, so the
flags come from the specification's rules, not from a test. Your FRG gains 14 functions; 4 of the 12 tests need a GPU.

**Time:** about an hour and a half. Ten minutes of warm-up, thirty of reading with measurements, then four steps,
each checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One set for every texture {background}

**What it is for.** Lesson 41, Step 1 gave each texture a number, a slot, instead of a descriptor set of its own: a
draw hands its texture's number to the shader in a push constant. This lesson builds what the numbers point into.

**Where it sits.** A *descriptor* is a small record that tells a shader where one resource is (Lesson 17, Step 7). A
*descriptor set*
groups descriptors, each at a *binding* number, in the shape its set layout gives (Lesson 30, Step 1). The table is
one set with one binding, binding 0: an array of *combined image samplers*, each an image and its sampler in one
descriptor (Lesson 17, Step 13). The tests' shader reads it like this:

```
#version 450
#extension GL_EXT_nonuniform_qualifier : require
layout(local_size_x = 1) in;
layout(set = 0, binding = 0) uniform sampler2D textures[];
layout(set = 1, binding = 0) buffer Out { vec4 v[]; } outBuf;
void main() { for (int i = 0; i < 3; ++i) outBuf.v[i] = texture(textures[i], vec2(0.5)); }
```

`textures[]` has no size: the set says how many there are. `textures[i]` picks a texture by number. An `#extension`
line turns on a named piece of GLSL beyond the core language ([Lesson 18](lesson:18#step-2), Step 2). Indexing this
array with a variable needs `GL_EXT_nonuniform_qualifier`, the second line. The extension is named for a word it adds,
`nonuniformEXT`, which this shader does not use. `glslangValidator` is the command-line tool of glslang, the compiler
`shadertool` runs (Lesson 08, Step 3). Without the line, it refuses the shader:

@terminal renders/glsl_ext.out 3-4

Three parts from earlier lessons make the table:

@figure parts

`Add` takes a slot from Lesson 41's `BindlessIndexAllocator` and writes the texture's descriptor into the array
element of that number. `Remove` gives the slot back. The descriptor stays in the element until the slot is given out
again, and Lesson 41's frame count keeps that from happening while a frame in flight can still read it.

## Step 2 · The four flags {background}

A table is mostly empty, and it is written while frames use it. Two words for when a set is "in use". A set is
*bound* once `vkCmdBindDescriptorSets` has attached it to a command buffer being recorded (Lesson 30, Step 2). This
page calls a command buffer *pending* from its submit until the GPU has finished it; its fence says when (Lesson 15,
Step 4, teaches the submit and the fence). Plain Vulkan treats the two states differently. Writing a bound set
[[invalidates]] the command buffer, which may then not be submitted. Writing a set that a pending command buffer uses
is forbidden. Four flags on the binding relax that, one permission each, in the Vulkan specification's words:

| Flag | What it allows | The table's use |
|---|---|---|
| `PARTIALLY_BOUND` | "descriptors in this binding that are not dynamically used need not contain valid descriptors at the time the descriptors are consumed" | slots nobody has written yet |
| `UPDATE_AFTER_BIND` | descriptors "updated between when the descriptor set is bound in a command buffer and when that command buffer is submitted": "the submission will use the most recently set descriptors for this binding and the updates do not [[invalidate]] the command buffer" | `Add` while this frame, with the table bound, is recorded |
| `UPDATE_UNUSED_WHILE_PENDING` | descriptors updated "after a command buffer has bound this descriptor set, or while a command buffer that uses this descriptor set is pending execution, as long as the descriptors that are updated are not used by those command buffers" | `Add` while earlier frames are pending |
| `VARIABLE_DESCRIPTOR_COUNT` | "a variable-sized descriptor binding whose size will be specified when a descriptor set is allocated": the [[layout]]'s count is "an upper bound" | the size chosen when the set is made (Step 6) |

Two words of the table. A descriptor is *dynamically used* "if any shader
invocation executes an instruction that performs any memory access using the descriptor": an element the shader never
reads is not. A bound set's descriptors are *consumed*, read by Vulkan, at any time from the bind until the draw or
dispatch has run; with `UPDATE_AFTER_BIND`, from the submit.

Each flag also needs a feature of the device, and the way the shader reads the array needs two more. These six are
Vulkan 1.2's features of *descriptor indexing*: optional abilities that let a shader index arrays of descriptors and
let a set be partly empty or written while in use. Step 10's `MissingDescriptorIndexing` names all six.
`DeviceBuilder::SetDescriptorIndexing(true)` asks for them (Step 9); an app's device, made by `App::CreateDevice`,
asks with `DeviceFeatureSet::DescriptorIndexing()` ([Lesson 06](lesson:6#step-16), Step 16). And `UPDATE_AFTER_BIND`
needs two flags elsewhere: the set layout's
`VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT`, which Lesson 30's checks enforce, and the pool's
`VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT` (Step 10).

## Step 3 · Left out, measured {background}

A table of 8, made six ways: with all four flags, with each one left out, and with both update flags left out.
Element 0 is written red, the others left empty. A dispatch, recorded after some GPU work that takes a while, reads
element 0 and writes the colour out, so element 0 is the only element dynamically used. After the bind and before the
submit, element 0 is rewritten blue. While the submit is pending, element 3 is written. The program runs under the
tests' messenger, which stops each call the layer reports as an error. With all four flags, validation layer 1.4.357,
its default checks:

@terminal renders/make.out 1-11

The first line names this machine's GPU, lavapipe, a GPU that runs on the CPU; no hardware GPU was tried. The second
shows that the layer's messages reach the program: a buffer of size 0, made on purpose, is reported.

| Left out | What the layer said | Index 0 read |
|---|---|---|
| `PARTIALLY_BOUND` | nothing | blue |
| `UPDATE_AFTER_BIND` | nothing | blue |
| `UPDATE_UNUSED_WHILE_PENDING` | nothing | blue |
| `VARIABLE_DESCRIPTOR_COUNT` | nothing | blue |

Those four runs are `renders/make.out` lines 12 to 47. Only with both update flags left out did the layer speak:

@terminal renders/make.out 48-54

The rewrite after the bind made the command buffer invalid. The layer reported it at `vkEndCommandBuffer`, and the
tests' messenger stopped that call. The submit then failed too, so nothing ran. With each of the first three flags
left out, the run broke that flag's rule from Step 2, with no message. What a rule leaves undefined, another driver
may do differently. So the flags come from Step 2's rules: a test that passes without one proves nothing about it.

@details Deeper: why the layer said nothing with one update flag left
The specification's two rules for a set written while a command buffer uses it are written only for bindings created
without either update flag. The sentence that [[invalidates]] a command buffer applies only when "any of the descriptor
bindings that are updated were not created with" the `UPDATE_AFTER_BIND` or `UPDATE_UNUSED_WHILE_PENDING` bit.
`VUID-vkUpdateDescriptorSets-None-03047` says a set written must not be in use by a pending command buffer. It holds
only "for bindings which were created without" either bit. So with one update flag the writes break no VUID: they go
beyond what Step 2's descriptions allow, and no VUID states that. The layer has no check to run, and these runs did
not try its GPU-assisted checks.
@end

## Step 4 · A descriptor in use, rewritten {background}

Lesson 41, Step 3 reused a slot too early with a stand-in table. Here is the real one, FRG's `BindlessTable` made
with 0 frames in flight, so that a removed index comes back at once. Red is added and gets index 0. A dispatch that
reads index 0 is recorded after slow GPU work, and submitted. While it is pending, red is removed and green added:

@terminal renders/make.out 55-58

Green took index 0. In this run, the only one made, the dispatch recorded to read red read green, with no message:
the table's binding has both update flags (Step 3's Deeper box). Which colour it reads is a race. It read green
because the CPU's `Remove` and `Add` ran before the GPU reached the dispatch, queued behind the slow work; a GPU that
reached the dispatch first would read red. That case was not run. The table's defence is Lesson 41's: made with the
frames in flight, a removed index waits until no frame can read it.

## Step 5 · Few writes for many updates {background}

A frame that streams in many textures makes many updates. One `VkWriteDescriptorSet` can write a run of neighbouring
elements, so updates sorted by index and grouped into runs need fewer writes. 1,000 updates, to slots out of order,
every tenth the same slot as the one before, grouped by `GroupWrites` (Step 8):

@terminal renders/make.out 59-59

900 different slots in 261 runs: 261 writes instead of 1,000. What that saves in time depends on the driver; it was
not timed. Nothing in FRG calls `GroupWrites` yet: the table's `Add` writes one descriptor at a time.

## Step 6 · The size, chosen when the set is made {background}

The table's set layout declares `capacity` elements, and `VARIABLE_DESCRIPTOR_COUNT` makes that an upper bound. The
set gets its real size when it is allocated, from a `VkDescriptorSetVariableDescriptorCountAllocateInfo` chained to the
allocate info. Lesson 30 declared `DescriptorAllocator::Allocate(layout, variableCount)` and left it to this lesson
([Lesson 30](lesson:30#step-9), Step 9). Without the chained count, the specification says, "the variable lengths are
considered to be zero": every write into the binding is outside the set. FRG's table asks for its whole capacity.

@details Deeper: a smaller count does not save the device's limits
The specification (v1.4.357, at `VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT`) says: "For the purposes of
counting against limits such as `maxDescriptorSet*` and `maxPerStageDescriptor*`, the full value of descriptorCount
is counted". Inline uniform blocks are the exception, and the table holds none. That is the set layout's count, not the
count a set is allocated with. A renderer that must stay under the device's limits makes the [[layout]]'s `capacity`
smaller; a smaller variable count does not help.
@end

# Part 2 · Where the code goes

## Step 7 · Three files {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Descriptors/BindlessTable.cpp` (new) | `RequiredBindingFlags`, `GroupWrites`, `MissingDescriptorIndexing`, and the 9 functions of `BindlessTable` | 8, 10, 11 |
| `frg/src/Descriptors/DescriptorSetLayout.cpp` (yours, Lesson 30) | `DescriptorAllocator::Allocate(layout, variableCount)` | 9 |
| `frg/src/Devices/Device.cpp` (yours, Lesson 06) | `DeviceBuilder::SetDescriptorIndexing` | 9 |

`BindlessTable.hpp` declares the table and its members:

- `sets_`, Lesson 30's allocator, which owns the pool the set comes from
- `set_`, the one set
- `capacity_`
- `slots_`, Lesson 41's `BindlessIndexAllocator`
- `layout_`, the set layout, kept because a set may not be written once its [[layout]] is destroyed
- `device_`, for the writes

Run `TestEngine.bat 42` from the `frg` folder before writing anything. All 12 tests wait, and the list names the 14
functions to write. MSVC 19.51 spells each parameter type as the compiler sees it, so a `VkImageView` shows as
`VkImageView_T*`:

@terminal sim/step-0.txt 34-56

# Part 3 · Build it

## Step 8 · The flags and the runs {think sim=8} `VkDescriptorBindingFlags RequiredBindingFlags() noexcept;   std::vector<WriteRun> GroupWrites(std::vector<BindlessUpdate> updates);`

Two free functions, both in your new `BindlessTable.cpp`. `RequiredBindingFlags` gives Step 2's four flags as
one value, for the set layout builder's `SetBindingFlags` ([Lesson 30](lesson:30#step-11), Step 11). `GroupWrites`
does Step 5's grouping. A `BindlessUpdate` is one change to the table: a slot's `index`, and the `view` and `sampler`
to put there. `GroupWrites` reads only the index. A `WriteRun` is a `firstIndex` and a `count`: one write's worth.

```
VkDescriptorBindingFlags flags = RequiredBindingFlags();
                                     // flags: PARTIALLY_BOUND | UPDATE_AFTER_BIND | UPDATE_UNUSED_WHILE_PENDING
                                     //        | VARIABLE_DESCRIPTOR_COUNT
std::vector<BindlessUpdate> updates{BindlessUpdate{7u}, BindlessUpdate{2u}, BindlessUpdate{3u},
                                    BindlessUpdate{8u}, BindlessUpdate{3u}, BindlessUpdate{12u}};
                                     // updates: slots 7, 2, 3, 8, 3, 12, in the order a frame named them
std::vector<WriteRun> runs = GroupWrites(updates);
                                     // runs: {2, 2}, {7, 2}, {12, 1}: slots 2 and 3, 7 and 8, then 12
                                     // updates: as it was, 7, 2, 3, 8, 3, 12
```

**The contract.** `RequiredBindingFlags` returns the four flags ORed together. `GroupWrites` returns the fewest runs
of neighbouring slots that cover the updates, in index order; a slot named twice is one element, and no updates give
no runs.

Further cases, the tests' inputs, by index:

| `updates` | `runs` |
|---|---|
| 4, 5, 6 | {4, 3} |
| 0, 1, 5, 6 | {0, 2}, {5, 2} |
| 7, 2, 8, 1 | {1, 2}, {7, 2} |
| 3, 3, 4 | {3, 2} |
| none | none |
| 42 | {42, 1} |

@byhand
Q: A version that walks the updates in the order they came, without sorting. The row 7, 2, 8, 1?
A: Four runs of one: {7, 1}, {2, 1}, {8, 1}, {1, 1}. Neighbours in the table are not neighbours in the list, so no run ever grows. The test "Unsorted input is grouped correctly" expects two.
Q: A version that takes a slot named again for a gap. The row 3, 3, 4?
A: {3, 1}, {3, 2}: slot 3 in two runs, written twice. The test "A duplicate index does not lengthen a run" expects one run.
Q: A version that, at a gap, stretches the run to the new index. The row 0, 1, 5, 6?
A: {0, 7}: slots 2, 3 and 4 written, though nobody asked to change them.
Q: A version that never adds the run still open when the walk ends. The row 42? And the trace?
A: No runs at all. The trace gives {2, 2}, {7, 2}: slot 12 is lost.
Q: A version that answers an empty list with one run of 0. What would a loader do with it?
A: A write of no descriptors, which Vulkan forbids (`VUID-VkWriteDescriptorSet-descriptorCount-arraylength`: "descriptorCount must be greater than 0"). The test "An empty list produces no writes" expects none.

**Also required.** The new file starts with its module's `Pch.hpp`, then `<Descriptors/BindlessTable.hpp>`,
`<Devices/Device.hpp>` and `<Core/Log.hpp>`; then a `using namespace` line for each of `FRG::Core` and `FRG::Devices`,
and `namespace FRG::Descriptors {` around every function of Steps 8, 10 and 11.

**Write** `RequiredBindingFlags` and `GroupWrites`.

@details Need a reminder? Braces after a structure's name
`BindlessUpdate{7u}` sets the structure's members in the order they are declared: here `index` is 7. Members not given
keep their own initialisers from the header, so `view` and `sampler` are null.
@end

@details Need a reminder? std::sort with a comparison
`std::sort(v.begin(), v.end(), less)` sorts a vector in place, from `<algorithm>`. `less` is any function of two
elements that says whether the first goes first: `[](int a, int b) { return a > b; }` sorts the largest first.
@end

@nudge
`updates` comes by value. What does that let you do to it that you could not do to the caller's list?

@nudge
Once the updates are in index order, a later index can be one of three things compared with the run you have open.
Which three?

@nudge
When the walk ends, one run has not been added yet. Which?

@mine

@seen Seven of 12: the six of `GroupWrites` and the flags. Of the five still waiting, three wait for
`SetDescriptorIndexing` (Step 9), and two for `MissingDescriptorIndexing` (Step 10).

## Step 9 · Descriptor indexing, and the variable count {quick sim=9} `DeviceBuilder& SetDescriptorIndexing(bool enabled);   Result<VkDescriptorSet> Allocate(const DescriptorSetLayout& layout, uint32_t variableCount);`

Two additions to files of yours. `SetDescriptorIndexing` lets a program ask its device for descriptor indexing, the
features Step 2's flags need. `Allocate(layout, variableCount)` is Lesson 30's `Allocate(layout)` that also gives the
set's variable-sized binding its count (Step 6). `instance` is an `Instance` with the validation layer on (Lesson 10),
and this trace runs under a messenger that stops each call the layer reports, as the tests' does:

```
DeviceBuilder builder;
builder.SetPresentRequired(false);                  // builder: no window, so no queue family need present
builder.SetDescriptorIndexing(true);                // builder.Desc().features.descriptorIndexing: true
Result<Device> device = builder.Build(instance);    // device->EnabledVulkan12Features(): the six descriptor
                                                    //   indexing features on, and descriptorIndexing
Result<DescriptorSetLayout> layout = DescriptorSetLayoutBuilder()
    .AddBinding(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT, 8u)
    .SetBindingFlags(RequiredBindingFlags())
    .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT).Build(*device);
                                                    // layout: binding 0, at most 8 combined image samplers
Result<DescriptorAllocator> sets = DescriptorAllocatorBuilder().SetSetsPerPool(1u)
    .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 8u)
    .AddFlags(VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT).Build(*device);
                                                    // sets: pools of 1 set and 8 combined image samplers
Result<VkDescriptorSet> set = sets->Allocate(*layout, 3u);
                                                    // set: binding 0 has 3 elements, 0 to 2
```

Written by hand afterwards, element 2 of `set` takes a texture with no message; element 3 is refused,
`VUID-VkWriteDescriptorSet-dstArrayElement-00321`.

**The contract.** `SetDescriptorIndexing` stores the flag in the builder's description and returns the builder:
[Lesson 10](lesson:10#step-29)'s `Device::Create` already turns on what it stands for (Steps 29 and 30).
`Allocate` with a count of 0 is Lesson 30's `Allocate`; with any other, it chains one count for the one set it
allocates.

@byhand
Q: A version that never chains the count. What does the write of element 2 do?
A: The layer reports `VUID-VkWriteDescriptorSet-dstBinding-00316`, "dstBinding must be a binding with a non-zero descriptorCount": the set's binding has 0 elements, and the write is stopped. The test "A set with a variable count holds that many descriptors" fails on that message.
Q: A version that chains it with its `descriptorSetCount` left 0?
A: The same message: with a count of 0 sets, "the variable lengths are considered to be zero".
Q: A setter that stores nothing. What does `layout` give?
A: An error: the device has no descriptor indexing, so the layer reports the update-after-bind binding at `vkCreateDescriptorSetLayout`, and the call is stopped.

**Also required.** The count structure is declared in `Allocate`'s own scope, beside the allocate info: Vulkan reads
it during `vkAllocateDescriptorSets`, so it must still exist then. Checked only by reading it.

**Write** `SetDescriptorIndexing`, in your `Device.cpp`, and the second `Allocate`, in your `DescriptorSetLayout.cpp`.

@nudge
Your Lesson 30 `Allocate(layout)` already does all of the pool work. What is the only thing that changes?

@nudge
Which structure carries the count, and which field of the allocate info points at it?

@mine

@seen Eight: "A set with a variable count holds that many descriptors" passes.

## Step 10 · The table, made {think sim=10} `std::string MissingDescriptorIndexing(const VkPhysicalDeviceVulkan12Features& enabled);   static Core::Result<BindlessTable> Create(const Devices::Device& device, uint32_t capacity, uint32_t framesInFlight);   VkDescriptorSet Handle() const noexcept;   VkDescriptorSetLayout Layout() const noexcept;   uint32_t Capacity() const noexcept;`

`Create` makes the whole table: Step 1's set layout, a pool and the set, and Lesson 41's slots. Before making anything
it asks `MissingDescriptorIndexing` which of Step 2's six descriptor indexing features the device lacks. A
`VkPhysicalDeviceVulkan12Features` is the Vulkan 1.2 structure that lists them, one `VK_TRUE` or `VK_FALSE` each, and
the device's `EnabledVulkan12Features()` is the one it was made with ([Lesson 23](lesson:23#step-10), Step 10).
`device` is Step 9's:

```
VkPhysicalDeviceVulkan12Features none{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
                                                    // none: every feature VK_FALSE
std::string missing = MissingDescriptorIndexing(none);
    // missing: "runtimeDescriptorArray, descriptorBindingPartiallyBound,
    //   descriptorBindingSampledImageUpdateAfterBind, descriptorBindingUpdateUnusedWhilePending,
    //   descriptorBindingVariableDescriptorCount, shaderSampledImageArrayNonUniformIndexing"
missing = MissingDescriptorIndexing(device.EnabledVulkan12Features());   // missing: "", Step 9's device has all six
Result<BindlessTable> table = BindlessTable::Create(device, 8u, 2u);
    // table: Capacity() 8, Used() 0, Pending() 0; Handle() its set, Layout() that set's layout
```

**The contract.** `MissingDescriptorIndexing` names each of the six not `VK_TRUE`, in the header's order, joined by
", ". `Create` refuses a device that lacks any (`FeatureUnsupported`) and a capacity of 0 (`InvalidArgument`), each
logged once; otherwise it builds the [[layout]], the pool and the set, and passes on any error of theirs unlogged.

`Create` builds the [[layout]], the allocator and the set with the same builders as Step 9's trace, with `capacity`
where that trace has 8 or 3. One thing differs: the binding's stages are `VK_SHADER_STAGE_ALL`, so that a shader of
any stage may read the table. The tests read it only from a compute shader, so the other stages are checked only by
reading. The slots are Lesson 41's (Step 8), with `framesInFlight`.

Further cases. `plain` is a device made as Step 9's, without `SetDescriptorIndexing`; `app` one made from a
`DeviceFeatureSet` with `DescriptorIndexing()`, as an app's is:

| The call | Gives |
|---|---|
| `BindlessTable::Create(device, 0u, 2u)` | `InvalidArgument`, "a bindless table of capacity 0" |
| `BindlessTable::Create(plain, 8u, 2u)` | `FeatureUnsupported`, "a bindless table needs descriptor indexing; the device was made without runtimeDescriptorArray, descriptorBindingPartiallyBound, descriptorBindingSampledImageUpdateAfterBind, descriptorBindingUpdateUnusedWhilePending, descriptorBindingVariableDescriptorCount, shaderSampledImageArrayNonUniformIndexing: DeviceFeatureSet::DescriptorIndexing(), or DeviceBuilder::SetDescriptorIndexing(true)" |
| `BindlessTable::Create(app, 8u, 2u)` | a table; `app.EnabledFeatures().descriptorIndexing` is false |
| `MissingDescriptorIndexing` of `none` with only `descriptorIndexing` on | all six still: it is not one of them |
| the same, with all but `shaderSampledImageArrayNonUniformIndexing` on | "shaderSampledImageArrayNonUniformIndexing" |

@byhand
Q: A version that judges the device by `EnabledFeatures().descriptorIndexing`. The `app` row?
A: Refused, `FeatureUnsupported`, though the device has all six: only `SetDescriptorIndexing` sets that flag. The test "A device an app's DeviceFeatureSet made is accepted; one without a feature of the six is refused, naming it" fails.
Q: A version whose set layout lacks the update-after-bind-pool flag. What does the trace's `table` give?
A: Lesson 30's `Build` refuses the [[layout]], and `Create` passes it on: `InvalidArgument`, "the descriptor set layout is not valid:" then, on the next line, "binding 0 is update-after-bind but the [[layout]] lacks UPDATE_AFTER_BIND_POOL (VUID-VkDescriptorSetLayoutCreateInfo-flags-03000)".
Q: A version whose pool lacks its update-after-bind flag. The trace's `table`, here and in an app?
A: Here, `VulkanCallFailed`, "vkAllocateDescriptorSets": the layer reported `VUID-VkDescriptorSetAllocateInfo-pSetLayouts-03044`, and the messenger stopped the call. In an app, FRG's messenger returns `VK_FALSE`, so the call goes on. `renders/pool_flag.out` is a plain Vulkan program whose messenger does the same: the driver allocated the set anyway, and only the layer's message says so.
Q: A version that names the missing features with nothing between them. What is `missing` after the trace's second line?
A: "runtimeDescriptorArraydescriptorBindingPartiallyBound..." in one word. The test "MissingDescriptorIndexing names each feature of the six that is off" compares the whole text.

**Also required.**

- The allocator and the [[layout]] are kept in the table: destroying the pool frees the set, and a set may not be
  written once its [[layout]] is destroyed. Let the allocator go when `Create` returns and both GPU table tests fail
  (`renders/mutations.out`).
- `sets_` is a `std::optional`, because the allocator has no default constructor the table can call: the built
  allocator is emplaced into it. `Create` is a member, so it may use the table's private default constructor.
- Each refusal is logged with the category name `"Bindless"`. No test reads the log, and none makes a table of 0:
  both are checked only by reading them.

**Write** the five.

@details Need a reminder? std::optional's emplace
`std::optional<T> o;` holds nothing. `o.emplace(args)` builds a `T` inside it from `args`, and `o->` reaches it.
`std::move(r).Value()` takes the value out of a `Result` (Lesson 10).
@end

@nudge
Which two refusals can be decided before anything is made, and why decide them first?

@nudge
`MissingDescriptorIndexing` walks six features, each a member and a name. How can one loop walk both?

@nudge
Each part you build can fail and has logged its own error. What do you return then?

@mine

@seen Ten: `MissingDescriptorIndexing` names what is off, and a device from a `DeviceFeatureSet` gets its table while
one without a feature is refused. The two GPU tests that use a table also need `Add`.

## Step 11 · Add, Remove, EndFrame {quick sim=11} `Result<uint32_t> Add(VkImageView view, VkSampler sampler);   bool Remove(uint32_t index);   void EndFrame();   uint32_t Used() const noexcept;   uint32_t Pending() const noexcept;`

`Add` puts a texture in the table and returns its slot, which is also the array element a shader reads. The other
four hand Lesson 41's slots their questions. `red`, `green` and `blue` are 1 x 1 images of one colour each, ready to
sample, and `sampler` a sampler (Lesson 26):

```
Result<BindlessTable> table = BindlessTable::Create(device, 3u, 2u);   // 3 slots; a removed one waits 2 frames
Result<uint32_t> r = table->Add(red.View(), sampler);       // r: 0, and element 0 holds red;  Used() 1
Result<uint32_t> g = table->Add(green.View(), sampler);     // g: 1;  Used() 2
Result<uint32_t> b = table->Add(blue.View(), sampler);      // b: 2;  Used() 3
                                                            // a shader reads red, green, blue at 0, 1, 2
Result<uint32_t> full = table->Add(red.View(), sampler);
    // full: OutOfMemory, "the bindless table is full: 3 slots, 3 in use and 0 removed and waiting for the
    //   frames in flight"
bool removed = table->Remove(1u);                           // removed: true;  Used() 2, Pending() 1
table->EndFrame();                                          // index 1 has waited one frame of two
table->EndFrame();                                          // two: index 1 is free again;  Pending() 0
Result<uint32_t> again = table->Add(green.View(), sampler);   // again: 1;  Used() 3
```

**The contract.** `Add` takes a slot with `Acquire` ([Lesson 41](lesson:41#step-9), Step 9), then writes one
descriptor into that element; with none free it refuses, `OutOfMemory`, logged, writing nothing. `Remove` is
`Release`, `EndFrame` is `EndFrame`, `Used` is `InUse` and `Pending` is `Pending`, each the slots'.

The shader of the trace is Step 1's, run by hand on the table's set. Further cases, after `removed`:

| The call | Gives |
|---|---|
| `table->Remove(1u)` again | false: index 1 is not in use |
| `table->Add(...)` before any `EndFrame` | `OutOfMemory`, "... 3 slots, 2 in use and 1 removed and waiting ..." |
| the same after one `EndFrame` | the same refusal: index 1 waits two frames |

@byhand
Q: An `EndFrame` that does nothing. What is `again`?
A: Refused, `OutOfMemory`: index 1 never comes back. The test "A full table refuses, and a removed index comes back after the frames in flight" fails.
Q: A `Used` that counts the waiting slots too. `Used()` after `removed`?
A: 3. The same test expects 2.
Q: An `Add` that takes slot 0 when none is free. What is `full`?
A: 0, and red written over red in element 0, with no word of it. The test expects the fourth `Add` to fail.
Q: Slots made in Step 10 with 0 frames in flight. The second row of the table?
A: Index 1 at once: Step 4's bug. The test expects it back only after two `EndFrame`s.

**Also required.**

- The descriptor's image layout is `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`, the layout the textures are in when a
  shader reads them (`VUID-vkCmdDispatch-imageLayout-00344`). No test sees another: with `VK_IMAGE_LAYOUT_GENERAL`,
  every test passes (`renders/mutations.out`). Checked only by reading it.
- The refusal's code and message: no test reads them (`renders/mutations.out`). Checked only by reading them.
- `Remove` writes nothing: the old descriptor stays until the slot is given out again. The texture itself must live
  `framesInFlight` more frames, for [Lesson 37](lesson:37#step-1)'s reason: a frame in flight may still read it.

**Write** the five.

@details Need a reminder? std::optional<uint32_t>
`Acquire` returns a `std::optional<uint32_t>`: a number, or nothing. `if (!index)` asks whether it holds nothing, and
`*index` reads the number.
@end

@mine

@seen All 12.

# Run the tests

## Step 12 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 42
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

@details Deeper: how the tests themselves were tested
`renders/mutations.py` makes 27 small changes to the reference implementation's code for this lesson, each
aimed at one thing Steps 8 to 11 ask, and runs these tests on each; `renders/mutations.out` says what caught it.
24 were caught: 22 by a test that failed (one of those runs then crashed too), and 2 by a crash alone. For those 2,
TestEngine.bat printed "The tests did not fail: they crashed (exit code {os|-1073741819|139})." That code is {os|0xC0000005, an
access violation|128 + 11, and signal 11 is a
segmentation fault}: the program read or wrote memory it may not touch. The line under it, "crash came later, somewhere
unrelated to the mistake.", is the end of TestEngine.bat's general advice for a crash. It does not fit these 2: the
mutation is the only change from a run that passes, so the mutation caused the crash. The 3 that pass are the ones
the steps say no test can tell apart:

- a capacity of 0 not refused
- the descriptor's image layout `VK_IMAGE_LAYOUT_GENERAL`
- a full table refused with another code and message
@end

@box At work
Bindless tables are where renderers keep every texture, and their bugs are quiet. Step 3 broke rules with no message
and no wrong result. Step 4 rewrote a descriptor in use and got the wrong texture, still with no message. Tests for
such code check the rules they can see, as this lesson's do.
@end

# Going deeper

@details One body for both Allocates
Lesson 30's `Allocate(layout)` could become `return Allocate(layout, 0u);`, and Step 9's copy the only body. The
course keeps them apart so that Lesson 30's tests pass with Lesson 30's code alone; in your own FRG, once both pass,
folding them into one is a fair change to make.
@end

# Where this shows up next

- [Lesson 43](lesson:43) turns to depth precision.
- [Lesson 95](lesson:95) and [Lesson 96](lesson:96) draw whole scenes whose materials live in one table like this.
