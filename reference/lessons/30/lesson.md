lesson: 30
title: Descriptors in practice
emoji: 🗂️
kind: Engine
time: about two and a half hours, in two sittings: the warm-up and Steps 1 to 9 (what a shader is handed, each piece measured on the GPU), then Steps 10 to 20 (the code). Step 9 is a good place to stop.
shape: 4

# Warm-up

One fixit from Lesson 29, about ten minutes. A colleague's terrain shader chooses its own mip level, and the far
ground sparkles: before you open a hint, say which of the two derivatives a level must suit, and why.

@fixit 29a

# Before you start

@outcome
How a shader is handed its buffers and images: the {{descriptor set layout|descriptor-set-layout|descriptor set layout,descriptor set layouts,set layout,set layouts|The description of one set of descriptors, binding by binding: each binding's number, descriptor type, array length and the shader stages that read it. A pipeline is compiled for it, and every descriptor set of that shape is allocated from it.}}
that says what a set holds, the sets themselves, and the pools they come from. On the course's GPU, a set layout that
disagrees with its shader is reported only by the validation layer, and a pool that has run out goes on handing out
sets. So your FRG checks a set layout's rules itself, takes it from the shader by reflection, and counts what each pool
has given out. It gains 27 functions; 8 of the 20 tests need a GPU.

**Time:** about two and a half hours, in two sittings: the warm-up and Steps 1 to 9 (what a shader is handed, each
piece measured on the GPU), then Steps 10 to 20 (the code). Step 9 is a good place to stop.

@figure route

@labels

# Part 1 · The problem

## Step 1 · What a shader asks for {background}

**What it is for.** A shader that reads a buffer must be told which buffer. Until now someone else did that:
`shadertool` in the shader lessons, the tests in the engine ones. This lesson is how it is done.

**Where it sits.** Lesson 17, Step 7 taught the words. A *descriptor* is a small record that tells a shader where one
resource is: which buffer, which image. The shader finds it by two numbers: its *set*, a group of descriptors bound
together, and its *binding*, its place in that group. Its *descriptor type* says what kind of resource it points to.

**One shader, by numbers.** `fill.comp`, the shader this lesson's tests run, is a *compute shader*: it runs on its own,
not as part of a draw. It covers a grid of work items, in groups of the size it declares:
`local_size_x = 64`, groups of 64 (Lesson 17, Step 2; [Lesson 55](lesson:55) in full). Each run writes `i * 7 + 1`
into word `i` of a buffer, `i` being the run's number, `gl_GlobalInvocationID.x`:

```
#version 450
layout(local_size_x = 64) in;
layout(set = 0, binding = 0) buffer Out { uint v[]; } outBuf;
void main() { const uint i = gl_GlobalInvocationID.x; outBuf.v[i] = i * 7u + 1u; }
```

`outBuf` is at set 0, binding 0. The word `buffer` makes it a *storage buffer*: a buffer the shader may read and
write, the kind for large arrays. `uniform` in its place would make it a *uniform buffer*: values the shader only
reads, the kind for a few constants such as a camera's matrices (Lesson 17, Step 13 has every descriptor type).

The GPU finds the buffer through a
{{descriptor set|descriptor-set|descriptor set,descriptor sets|A group of descriptors bound together for a draw or a dispatch, allocated from a descriptor pool in the shape of a descriptor set layout. The shader finds each descriptor in it by its binding number.}}:
one descriptor for each binding. Before any set exists, a set layout says what each binding will hold, and
it must say what the shader says, field by field:

@figure ask

## Step 2 · The objects between a buffer and a shader {background}

Five objects stand between the buffer and the shader that reads it. One row is made once, with the pipeline; the
other each time resources are handed over:

@figure path

A {{pipeline layout|pipeline-layout|pipeline layout,pipeline layouts|The list of descriptor set layouts (set 0, set 1, ...) and push-constant ranges a pipeline is compiled for. Pipelines with the same layout can use the same bound sets.}}
is the list of set layouts in set order: Lesson 21, Step 24's `Build` already makes one from the set layouts given to
the pipeline builder. A
{{descriptor pool|descriptor-pool|descriptor pool,descriptor pools|An object that sets are allocated from: made with a number of sets and a number of descriptors of each type, and reset all at once.}}
is where sets come from.

**The whole path, by numbers.** Made by hand on the course's GPU:

- a set layout of one storage buffer, a pool, a set;
- a 256-word buffer written into it;
- `fill.comp`'s pipeline made with the set layout;
- the set *bound* (attached to the command buffer for the commands after it, with `vkCmdBindDescriptorSets`);
- a *dispatch* (`vkCmdDispatch`, the command that runs a compute shader), here 4 groups of 64 runs.

@terminal renders/make.out 6-7

Every word as the shader wrote it, and nothing from the validation layer. The next three steps are what happens when
the objects do not agree.

The course's GPU is Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, a GPU that runs on the CPU.
Every run on this page is on it, on Windows 11, with this validation layer:

@terminal renders/make.out 29-29

The validation layer is Khronos's layer that checks every call against the specification's rules (Lesson 10, Step 5)
and names each broken rule by its VUID (Lesson 03, Step 6). It reports to *messengers*, objects it calls with each
message (Lesson 10, Step 9). Two listen in every run of `renders/make.out` and `make30b.out`. The tests' messenger
stops each call the layer reports as an error, so the driver never gets it. Steps 3 and 8 also switch it off for a
second call, to see what the driver does with it. FRG's own messenger logs each message and lets the call go on: its
log gives the lines `validation (ERROR): ...`, and `validation: nothing` means the layer reported no warning and no
error.

## Step 3 · A set layout that disagrees with the shader {background}

The same shader with a set layout whose binding 0 is a uniform buffer, then with one that has no binding 0.
Each pipeline is made twice, under the tests' messenger, then with it switched off:

@terminal renders/make.out 8-15

Under the tests' messenger neither pipeline is made: -1000011001 is `VK_ERROR_VALIDATION_FAILED`. Handed the call,
the driver makes both: 0 is `VK_SUCCESS`. Only the layer named the rule broken: for the wrong type, 07990, "the
corresponding descriptor set in layout must match the descriptor type"; for the missing binding, 07988, "must match
the shader stage". What such a pipeline does when it runs the specification does not say, and it was not run here. On
a machine without the layer, nothing reports the mistake.

A set layout written by hand drifts away from its shader the first time someone renumbers a binding in the GLSL and
not in the C++. That is why this lesson can make the set layout from the shader itself (Step 7).

## Step 4 · A set used before it is written {background}

A set fresh from the pool holds no valid descriptor yet: its first state is, in the specification's words, "largely uninitialized", except
for immutable samplers (Step 8). *Writing* a set puts a buffer's or an image's descriptor into a binding, with
`vkUpdateDescriptorSets`; [Lesson 31](lesson:31) builds FRG's writer, and this lesson's tests write their sets by hand.
A set whose binding 0 was never written, bound and dispatched:

@terminal renders/make.out 16-17

VUID-vkCmdDispatch-None-08114: descriptors the shader uses "must be valid". The tests' messenger stopped the call, so
the dispatch never reached the driver, and the command buffer was never submitted: what a shader reads through a
descriptor never written is not defined.

## Step 5 · Pools, and what a full one does {background}

**What it is for.** A pool hands out sets, and has two budgets: how many sets (`maxSets`), and how many descriptors of
each type (`pPoolSizes`, one `VkDescriptorPoolSize` per type).

**Where it sits.** The specification says that past either budget "the allocation may fail due to lack of space in
the descriptor pool", and that if it fails for that reason, `VK_ERROR_OUT_OF_POOL_MEMORY` must be returned. May, not
must.

**One full pool, by numbers.** On the course's GPU:

@terminal renders/make.out 18-22

@figure pool

Every allocation returned 0, and the layer said nothing: nothing invalid happened, because a driver may have room for
more than it was asked to make. Another driver may refuse, with -1000069000. So an allocator that opens a new pool only
when the driver refuses would never open a second pool here, and a test run here would say nothing of a driver that
refuses. FRG counts sets and descriptors per pool itself, and opens a new pool before either budget is spent.

Sets go back to a pool all at once: `vkResetDescriptorPool` gives back every set the pool handed out, once the GPU has
finished with all of them (VUID-vkResetDescriptorPool-descriptorPool-00313). The sets of one frame are made together
and thrown away together, so FRG uses that. After a reset, the course's GPU hands out from the same pool again:

@terminal renders/make.out 23-24

@details Deeper: one set at a time
A pool made with `VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT` also allows `vkFreeDescriptorSets`, one set at a
time. The price is fragmentation. The specification promises that fragmentation does not make an allocation fail only
while one of these holds:

- no set has been freed since the pool was made or reset;
- every set allocated since then, and the one asked for, has the same number of descriptors of each type.

FRG resets whole pools, which keeps that promise.
@end

## Step 6 · How many {background}

A shader stage can read only so many descriptors, and a pipeline can bind only so many sets. Every device meets
Vulkan's minimums; the course's GPU:

@terminal renders/make.out 1-5

| Limit | Every device (Vulkan 1.0) | Every Vulkan 1.4 device | The course's GPU |
|---|---|---|---|
| `maxBoundDescriptorSets` | 4 | 7 | 8 |
| `maxPerStageDescriptorUniformBuffers` | 12 | 15 | {os|1,000,000|1,015,808} |
| `maxPerStageDescriptorStorageBuffers` | 4 | 4 | {os|1,000,000|1,015,808} |
| `maxPerStageDescriptorSampledImages` | 16 | 16 | {os|1,000,000|1,015,808} |
| `maxPerStageDescriptorSamplers` | 16 | 16 | {os|1,000,000|1,015,808} |
| `maxPerStageDescriptorStorageImages` | 4 | 4 | {os|1,000,000|1,015,808} |
| `maxPerStageResources` | 128 | 200 | {os|1,000,000|1,015,808} |
| `maxPushConstantsSize` | 128 | 256 | 256 |

The course's GPU runs on the CPU, and its limits are a program's. A renderer that must run everywhere plans for the
minimums: 4 sets, and 4 storage buffers a stage. FRG's tests use one set.

## Step 7 · The set layout from the shader {background}

**What it is for.** Step 3's mistakes cannot happen to a set layout made from the shader.

**Where it sits.** *Reflection* reads what a compiled shader expects back out of its SPIR-V: Lesson 17's
`ReflectSpirv` gives every resource a module declares, with its set, binding, descriptor type and array count.

**Two stages, by numbers.** A pipeline has several stages, and two may declare the same binding: a camera's uniform
buffer, read by the vertex and the fragment shader. A set layout may hold each binding number once
(VUID-VkDescriptorSetLayoutCreateInfo-binding-00279; an NVIDIA extension aside). So the second stage's binding is not
added again: its stage joins the binding already there.

@figure merge

An array declared with no length, `sampler2D textures[]`, reflects with a count of 0 (Lesson 17, Step 14). A binding of
count 0 in a set layout is reserved: no shader may use it. Such arrays are for *bindless* tables, one large array of
every texture, whose binding is given its real size by hand ([Lesson 42](lesson:42)). This lesson's shaders declare
none.

## Step 8 · Flags, immutable samplers, and the rules {background}

Two more things a binding can carry, both used by later lessons, each with rules a driver need not check.

**Binding flags**, one set of bits per binding, in a structure chained to the create-info (Lesson 42 in full):

- `VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT`: the set may be written after it is bound;
- `VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT`: not every descriptor need be written;
- `VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT`: the array's length is chosen per set.

The rules: the variable count must be on the highest-numbered binding
(VUID-VkDescriptorSetLayoutBindingFlagsCreateInfo-pBindingFlags-03004); and a set layout with any update-after-bind
binding must have `VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT` among its own flags
(VUID-VkDescriptorSetLayoutCreateInfo-flags-03000).

**Immutable samplers.** A *sampler* says how a shader reads an image: filtering, edges (Lesson 26, Step 10). Immutable
samplers are written into the set layout itself, for a `SAMPLER` or `COMBINED_IMAGE_SAMPLER` binding: every set has
them from the moment it is allocated, and no write can change them. The rule: one per descriptor, "an array of
descriptorCount valid VkSampler handles" (VUID-VkDescriptorSetLayoutBinding-descriptorType-00282). On any other type,
"pImmutableSamplers is ignored": a sampler given to a uniform buffer is a mistake nothing reports.

**One broken rule, by numbers.** A set layout with binding 0 declared twice, made under the tests' messenger, then with
it switched off:

@terminal renders/make.out 25-28

As in Step 3, only the layer reports it. So FRG checks Step 7's binding numbers and these rules itself, before Vulkan
sees the set layout (Step 13), one message per rule broken; a test can run such checks without a GPU.

# Part 2 · Where the code goes

## Step 9 · Two files, and the order {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Descriptors/DescriptorSetLayout.cpp` (new) | the pool arithmetic, the set layout's description, assembly, rules and object, reflection, then the pools and the allocator | 10 to 15, 17 to 19 |
| `frg/src/Pipelines/GraphicsPipelineBuilder.cpp` (yours, from Lesson 21) | the two `AddDescriptorSetLayout` overloads | 16 |

The set layout comes before the allocator, so the tests try it on the GPU first with a set from a pool they make by
hand. The rest of `DescriptorSetLayout.hpp` is later lessons': `PlannedWrite`, `ValidateDescriptorWrites` and
`DescriptorWriter` are Lesson 31's, and the second `Allocate`, with a variable count, is Lesson 42's.

Run `TestEngine.bat 30` before writing anything. All 20 tests wait, each naming the first function it needs (the first
two shown):

@terminal sim/step-0.txt 4-9

@terminal sim/step-0.txt 50-82

The list cannot name what nothing calls yet, so one more comes in the steps: the builder's private `Last`, which only
its setters call. Twenty-seven in all.

# Part 3 · Build it

## Step 10 · The pool arithmetic {quick sim=10} `std::vector<PoolRequirement> ComputePoolRequirements(const std::vector<DescriptorBinding>& bindings, uint32_t setCount);`

`ComputePoolRequirements` says how many descriptors of each type a pool needs, to hand out `setCount` sets of a set
layout. A `DescriptorBinding` is one binding: its number `binding`, its `type`, its array length `count` (1 unless
set), its `stages`, and Step 8's `flags` and `immutableSamplers`. A `PoolRequirement` is a type and a count. A
*combined image sampler* is an image and its sampler in one descriptor (Lesson 17, Step 13):

```
DescriptorBinding camera;                                   // camera: binding 0, count 1, no type yet
camera.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;            // camera: one uniform buffer, at binding 0
DescriptorBinding textures;
textures.binding = 1u;
textures.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
textures.count = 16u;                                       // textures: an array of 16, at binding 1
std::vector<PoolRequirement> need = ComputePoolRequirements({camera, textures}, 4u);
                                                            // need: {UNIFORM_BUFFER, 4}, {COMBINED_IMAGE_SAMPLER, 64}
```

**The contract.** One requirement per type, its count the sum over the bindings of that type of count times `setCount`.
A type whose total is 0 gets no entry: Vulkan allows no pool size of 0 (VUID-VkDescriptorPoolSize-descriptorCount-00302).

Further cases:

| The bindings | `setCount` | `need` |
|---|---|---|
| `camera` alone | 10 | {UNIFORM_BUFFER, 10} |
| `camera`, and a second uniform buffer at binding 1 | 3 | {UNIFORM_BUFFER, 6}: one entry for the type |
| `camera` | 0 | empty |
| none | 10 | empty |
| one binding of 16,384 combined image samplers | 2 | {COMBINED_IMAGE_SAMPLER, 32768} |
| `camera`, and `textures` with a count of 0 | 4 | {UNIFORM_BUFFER, 4} |

@byhand
Q: A version that adds `setCount` for each binding, forgetting its count. What is `need`?
A: {UNIFORM_BUFFER, 4}, {COMBINED_IMAGE_SAMPLER, 4}: room for 4 textures where the 4 sets take 64. A binding of 16 looks like one line in the code, which is how pools come out too small.
Q: A version that appends one entry per binding. The second row?
A: {UNIFORM_BUFFER, 3} twice. The test "Bindings of the same type are merged into one requirement" expects one entry.
Q: A version that keeps a total of 0. The third row?
A: {UNIFORM_BUFFER, 0}, which Vulkan refuses in a pool (VUID 00302).

**Also required.** The new file starts with its module's `Pch.hpp`, then `<Descriptors/DescriptorSetLayout.hpp>`. Then
a `using namespace` line for each of `FRG::Core`, `FRG::Devices` and `FRG::Shaders`. Then
`namespace FRG::Descriptors {`, open to the end of the file, around every function of Steps 10 to 15 and 17 to 19
(`frg/src/README.md` shows the shape).

**Write** `ComputePoolRequirements`, in the new file.

@details Need a reminder? std::find_if
`std::find_if(v.begin(), v.end(), pred)` returns an iterator to the first element for which `pred` gives true, or
`v.end()` if none does. `pred` is often a lambda: `[&](const PoolRequirement& r) { return r.type == wanted; }`. It
comes from `<algorithm>`.
@end

@nudge
Before you look for an entry, what can you decide about a binding whose total is 0?

@nudge
How do you find the entry of the binding's type in the list built so far, if there is one?

@mine

@seen

## Step 11 · The set layout described {quick sim=11} `DescriptorSetLayoutBuilder& AddBinding(uint32_t binding, VkDescriptorType type, VkShaderStageFlags stages, uint32_t count = 1u);   DescriptorSetLayoutBuilder& SetBindingFlags(VkDescriptorBindingFlags flags);   DescriptorSetLayoutBuilder& SetImmutableSamplers(std::vector<VkSampler> samplers);   DescriptorSetLayoutBuilder& AddFlags(VkDescriptorSetLayoutCreateFlags flags);   DescriptorSetLayoutBuilder& AddExtensionStruct(void* structure);   DescriptorSetLayoutBuilder& SetDebugName(std::string name);   DescriptorBinding* Last(std::string_view what);`

`DescriptorSetLayoutBuilder` fills a `DescriptorSetLayoutDesc`, `desc_`, a call at a time: its `bindings`, its `flags`,
its `extensionStructs` and its `debugName`. `Desc()` reads it back:

```
DescriptorSetLayoutBuilder b;                                     // b.Desc(): no bindings, flags 0, no name
b.AddBinding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT);
                                                                  // bindings[0]: number 0, UNIFORM_BUFFER, stages VERTEX, count 1
b.AddBinding(2u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, VK_SHADER_STAGE_FRAGMENT_BIT, 4096u);
                                                                  // bindings[1]: number 2, SAMPLED_IMAGE, stages FRAGMENT, count 4096
b.SetBindingFlags(VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT);     // bindings[1].flags: PARTIALLY_BOUND   bindings[0].flags: 0
b.AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT).SetDebugName("materials");
                                                                  // flags: UPDATE_AFTER_BIND_POOL   debugName: "materials"
```

**The contract.** `AddBinding` appends a binding with the number, type, stages and count given. `SetBindingFlags` and
`SetImmutableSamplers` change the binding added last, which the private `Last` finds; `AddFlags` adds to the set
layout's flags, `AddExtensionStruct` appends with Lesson 06's `AppendExtensionStruct`, `SetDebugName` keeps the name.
Each returns the builder, so calls chain.

Further cases, each on a new builder. `s1` and `s2` are made-up sampler handles, numbers that never reach Vulkan:

| The calls | Afterwards |
|---|---|
| `AddBinding(1u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 2u).SetImmutableSamplers({s1, s2})` | `bindings[0].immutableSamplers`: s1, s2 |
| `SetBindingFlags(VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT)`, with no binding yet | `AssertionFailed` called once, "SetBindingFlags called before any AddBinding"; still no binding |
| `SetImmutableSamplers({s1})`, with no binding yet | the same, "SetImmutableSamplers called before any AddBinding" |
| `AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT).AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT)` | flags: both |
| `AddExtensionStruct(&mine)`, `mine` a Vulkan structure | `extensionStructs`: `&mine` |

`AssertionFailed` is Lesson 05, Step 18's report of a bug: it logs at Critical, then aborts, unless a handler that
returns has been set (the tests set one, to count). `Last` calls it with `"a binding added first"` as the condition,
and gives back `nullptr`.

@byhand
Q: A version of `AddBinding` that fills the structure in braces, `DescriptorBinding{binding, type, stages, count}`. What does `bindings[1]` hold after the trace's third line?
A: count 16 and stages 4096: the structure's fields run binding, type, count, stages, and `VK_SHADER_STAGE_FRAGMENT_BIT` is 16. Both are `uint32_t` underneath, so MSVC 19.51 compiles it without a word. Set the fields one by one, by name.
Q: A version of `SetBindingFlags` that changes the first binding. The trace's fourth line?
A: `bindings[0].flags` PARTIALLY_BOUND, and `bindings[1].flags` 0.
Q: A version of `Last` that returns `nullptr` without `AssertionFailed`. The second row?
A: Nothing at all happens, and nothing says so: the bug goes unseen. The test expects two assertions.
Q: A version of `AddFlags` that replaces the flags. The fourth row?
A: PUSH_DESCRIPTOR alone. No test calls `AddFlags` twice, so this passes them all (`renders/mutations.out`): checked only by reading it.

**Also required.** `AppendExtensionStruct` is declared in `Devices/FeatureChain.hpp`, which no other include of yours
brings in; without it MSVC 19.51 stops at the call: `error C3861: 'AppendExtensionStruct': identifier not found`.

**Write** the seven, in your new file.

@details Need a reminder? std::string_view and +
A `std::string_view` is a [[view]] of characters something else owns: a pointer and a length. It has no `+`: `what +
" called"` does not compile (MSVC 19.51: `error C2676: binary '+': 'std::string_view' does not define this operator or a
conversion to a type acceptable to the predefined operator`). `std::string(what) + " called"` makes a `std::string`
first.
@end

@nudge
`SetDebugName` and `SetImmutableSamplers` take their argument by value. What should they do with it, rather than copy
it again?

@mine

@seen

## Step 12 · The create-info {think sim=12} `void AssembleDescriptorSetLayout(const DescriptorSetLayoutDesc& desc, DescriptorSetLayoutAssembly& out);`

`AssembleDescriptorSetLayout` turns a description into the `VkDescriptorSetLayoutCreateInfo` that
`vkCreateDescriptorSetLayout` takes (Step 14). It writes into `out`, a `DescriptorSetLayoutAssembly`, which
holds the create-info `info`, and what it points at: `bindings`, one `VkDescriptorSetLayoutBinding` per binding, and
the binding flags, `bindingFlags` and `flagsInfo`. A create-info is pointers to arrays, which must live until Vulkan
has read them. They live in `out`, which cannot be copied or moved, so no pointer into it is left dangling (Lesson 21,
Step 13 did the same for a pipeline). `s` is a made-up sampler handle:

```
DescriptorSetLayoutBuilder b;
b.AddBinding(0u, VK_DESCRIPTOR_TYPE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT).SetImmutableSamplers({s});
b.AddBinding(3u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, VK_SHADER_STAGE_FRAGMENT_BIT, 64u);
DescriptorSetLayoutAssembly plain;
AssembleDescriptorSetLayout(b.Desc(), plain);   // plain.info: bindingCount 2, pBindings plain.bindings.data(), pNext null
                                                // plain.bindings[0].pImmutableSamplers: points at s
                                                // plain.bindings[1]: binding 3, count 64, pImmutableSamplers null
b.SetBindingFlags(VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT);          // binding 3: PARTIALLY_BOUND
DescriptorSetLayoutAssembly flagged;
AssembleDescriptorSetLayout(b.Desc(), flagged); // flagged.info.pNext: &flagged.flagsInfo
                                                // flagged.flagsInfo: bindingCount 2, flags 0 and PARTIALLY_BOUND, pNext null
```

The binding flags travel in a structure of their own, chained to the create-info by `pNext` (Lesson 06, Step 5: a
create-info's `pNext` points at a further structure, whose own `pNext` points at the next). The flags came with Vulkan
1.2's descriptor indexing, and each needs a feature of the device, which Lesson 42 turns on; so a set layout with no
flags is made without that structure.

**The contract.** One `VkDescriptorSetLayoutBinding` per binding: number, type, count, stages, and its samplers'
address, or `nullptr` when it has none. One flags entry per binding, 0 for a plain one. `info.pNext` is the flags
structure when any binding has flags, its own `pNext` then your chain; with none, your chain itself.

Your chain is `LinkExtensionStructs` of the description's `extensionStructs` (Lesson 06, Step 14): it links them in
order and gives back the first, or `nullptr` for none. Further cases:

| The change | Afterwards |
|---|---|
| `b.AddExtensionStruct(&mine)` before the first assembly | `plain.info.pNext`: `&mine`; `flagged.info.pNext`: `&flagged.flagsInfo`, whose `pNext` is `&mine` |
| `b.AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT)` | `info.flags`: UPDATE_AFTER_BIND_POOL |
| `plain` assembled again, from the flagged description | `plain.bindings` and `plain.bindingFlags`: 2 entries each, not 4: emptied first |

@byhand
Q: A version that always chains the flags structure. What is `plain.info.pNext`? With `mine` added?
A: `&plain.flagsInfo` both times, and with `mine`, `mine` behind it. The test "The set layout's create-info carries every binding, and binding flags only when there are some" expects `&mine` as the create-info's `pNext`.
Q: A version that appends a flags entry only for a binding that has flags. What is `flagged.flagsInfo.bindingCount`, and what does Vulkan say of it?
A: 1. The count must be 0 or the create-info's 2 (VUID-VkDescriptorSetLayoutBindingFlagsCreateInfo-bindingCount-03002), and the one entry, PARTIALLY_BOUND, would belong to binding 0.
Q: A version that always takes `immutableSamplers.data()`. What is `plain.bindings[1].pImmutableSamplers`?
A: Null here too: an empty `std::vector`'s `data()` is null in MSVC 19.51's library, so no test can tell (`renders/mutations.out`). The standard does not promise that, and Vulkan reads a pointer that is not null as samplers on a sampler binding: the `nullptr` is checked only by reading it.
Q: A version that does not empty `out` first. The third row?
A: 4 entries each, the first fill's two still in front. No test fills an assembly twice: checked only by reading it.

**Also required.** `LinkExtensionStructs` is declared in `Devices/FeatureChain.hpp`, with Step 11's `AppendExtensionStruct`.

**Write** `AssembleDescriptorSetLayout`.

@nudge
Going through the bindings, what must you remember for after the loop, to choose `info.pNext`?

@nudge
Each structure's `sType` is the one its name says. What does value-initialising a structure, `= {}`, give every field
you do not set?

@mine

@seen

## Step 13 · The rules {think sim=13} `std::vector<std::string> ValidateDescriptorSetLayout(const DescriptorSetLayoutDesc& desc);`

`ValidateDescriptorSetLayout` checks a description against the rules of Steps 7 and 8, before Vulkan sees it, and
returns one message per rule broken, each starting with the binding's number. The builder's `Validate()` calls it on
the builder's description:

```
DescriptorSetLayoutBuilder twice;
twice.AddBinding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
     .AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT);   // two bindings, both numbered 0
std::vector<std::string> m = twice.Validate();
          // m: one message, "binding 0 is declared twice (VUID-VkDescriptorSetLayoutCreateInfo-binding-00279)"
```

**The contract.** An empty list for a description that keeps every rule. Otherwise one message per rule broken, each
naming its binding by number, and ending with the VUID where the specification has one. A set layout with three
mistakes gets three messages, all fixed in one pass.

The other four rules, each broken alone; `s` is a made-up sampler. In each row the bindings are added in the order
written:

| The description | `Validate()` |
|---|---|
| binding 0, a uniform buffer, with `SetImmutableSamplers({s})` | `binding 0 has immutable samplers but its type takes no sampler: Vulkan would ignore them` |
| binding 0, `SAMPLER`, count 2, with `SetImmutableSamplers({s})` | `binding 0 needs one immutable sampler per descriptor, and has 1 for 2 (VUID-VkDescriptorSetLayoutBinding-descriptorType-00282)` |
| binding 0, `SAMPLED_IMAGE`, count 8, with `VARIABLE_DESCRIPTOR_COUNT`; then binding 1, `SAMPLER` | `binding 0 has a variable descriptor count but is not the highest-numbered binding (VUID-VkDescriptorSetLayoutBindingFlagsCreateInfo-pBindingFlags-03004)` |
| binding 0, `SAMPLED_IMAGE`, with `UPDATE_AFTER_BIND`; the set layout's flags 0 | `binding 0 is update-after-bind but the layout lacks UPDATE_AFTER_BIND_POOL (VUID-VkDescriptorSetLayoutCreateInfo-flags-03000)` |

The rules kept, and the order added:

| The description | `Validate()` |
|---|---|
| the last row, with `AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT)` | empty |
| binding 5, `SAMPLED_IMAGE`, count 8, with `VARIABLE_DESCRIPTOR_COUNT`; then binding 2, `SAMPLER` | empty: 5 is the highest number, though not the last added |
| binding 5, `SAMPLER`; then binding 2, `SAMPLED_IMAGE`, count 8, with `VARIABLE_DESCRIPTOR_COUNT` | `binding 2 has a variable descriptor count but is not the highest-numbered binding (...-03004)` |
| binding 0, `COMBINED_IMAGE_SAMPLER`, count 2, with two samplers; binding 5, `SAMPLED_IMAGE`, count 64, with `VARIABLE_DESCRIPTOR_COUNT` and `UPDATE_AFTER_BIND`; the pool flag | empty |
| the trace's two bindings, the second with `UPDATE_AFTER_BIND`; flags 0 | two messages: declared twice, and lacks `UPDATE_AFTER_BIND_POOL` |

@byhand
Q: A version whose "declared twice" check compares each binding with every binding, itself included. What is `m`? And for the second table's second row?
A: Four messages for the trace: each binding meets itself and the other. Two for a valid set layout: binding 5 and binding 2 each meet themselves. The test of a set layout that keeps every rule expects none.
Q: A version that takes the binding added last as the highest. The second table's second and third rows?
A: The second gets a message for binding 5, which is not the last added; the third gets none, because binding 2 was. The test builds both.
Q: A version that names a binding by its place in the list, `i`, not its number. The second table's third row?
A: "binding 1 has a variable descriptor count ...". No test reads the number (`renders/mutations.out`): checked only by reading it. The number is what the shader and the specification use.

**Write** `ValidateDescriptorSetLayout`.

@nudge
"The highest-numbered binding" is about numbers, and bindings may be added in any order. What must you know before the
loop starts?

@nudge
Comparing binding `i` with which others reports a pair once, and never a binding with itself?

@mine

@seen

## Step 14 · A set layout, for real {think sim=14} `void operator()(VkDescriptorSetLayout handle) const noexcept;   VkDescriptorSetLayout Handle() const noexcept;   const std::vector<DescriptorBinding>& Bindings() const noexcept;   Core::Result<class DescriptorSetLayout> Build(const Devices::Device& device) const;`

`DescriptorSetLayoutBuilder::Build` makes the `VkDescriptorSetLayout` the builder describes, as a `DescriptorSetLayout`
that owns the handle and keeps a copy of the bindings. `Handle()` and `Bindings()` give them back; `LayoutDeleter`
destroys the handle. `Build` returns a `Result` (Lesson 10, Steps 12 and 13: a value, or an `Error` with its code and
detail). `device` is a `Device` on the course's GPU (Lesson 06), with FRG's messenger, as an app has:

```
Result<DescriptorSetLayout> fill = DescriptorSetLayoutBuilder()
    .AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
    .SetDebugName("fill").Build(device);
                    // fill: a set layout; fill->Handle() not null; fill->Bindings(): one, binding 0, STORAGE_BUFFER
Result<DescriptorSetLayout> twice = DescriptorSetLayoutBuilder()
    .AddBinding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
    .AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
    .Build(device);
                    // twice: no set layout; InvalidArgument, "the descriptor set layout is not valid:\n
                    //   binding 0 is declared twice (VUID-VkDescriptorSetLayoutCreateInfo-binding-00279)"
                    // the validation layer: nothing, because Vulkan never saw it
```

**The contract.** Step 13's messages first: any, and `Build` returns `InvalidArgument`, "the descriptor set layout is
not valid:" then each message on a line of its own after two spaces, logged once at Error under `LogCategory()`.
Otherwise Step 12's assembly, here on the stack, then `vkCreateDescriptorSetLayout`; a negative result is
`VulkanCallFailed` naming the call, logged once. The set layout owns its handle, keeps a copy of the bindings, and is
named with the description's name.

The test of this step uses `fill` for real: a set from a pool made by hand, a buffer written into it, and `fill.comp`
run with a pipeline made for the set layout. Step 2's measurement did the same. Every word filled, and nothing from
the layer.

Further cases:

| The change | `Build` gives |
|---|---|
| `fill`'s builder without `SetDebugName` | the same set layout, with no name |
| a description that breaks two rules | `InvalidArgument`, with two messages |

@byhand
Q: A version that never asks `ValidateDescriptorSetLayout`. What is `twice` in an app, and in the tests?
A: In an app, FRG's messenger lets the call through: the driver makes the set layout, binding 0 twice, and the layer reports 00279 (measured in the trace's run; Step 8's run too). In the tests, their messenger stops the call (`renders/make.out` line 25: -1000011001 for the same call made by hand). The test "Build refuses a set layout that breaks a rule, before Vulkan sees it" fails.
Q: A version whose error says only "the descriptor set layout is not valid", without the messages. Which test notices?
A: The same one: it looks for "declared twice" in the error's detail.
Q: A version that does not keep the bindings. What is `fill->Bindings()`?
A: Empty. Step 18's allocator counts a set's descriptors from it, and Lesson 31 checks writes against it.
Q: A version that does not name the set layout. Which test notices?
A: None reads the name (`renders/mutations.out`): checked only by reading it. The name is what the layer's messages show for the set layout (Lesson 15, Step 11's `SetObjectName`).

**Also required.**

- The handle goes into a `UniqueHandle` (Lesson 01, Step 5) whose `LayoutDeleter` holds the device's handle;
  the deleter calls `vkDestroyDescriptorSetLayout` only when it has both a device and a handle.
- `DescriptorSetLayout` names the builder its friend, so `Build` may set its private `layout_` and `bindings_`.
- `SetObjectName` takes the handle as a number: `reinterpret_cast<uint64_t>(handle)`. A handle is a pointer on a 64-bit
  machine, and MSVC 19.51 refuses `static_cast`: `error C2440: 'static_cast': cannot convert from 'VkDescriptorSetLayout'
  to 'uint64_t'`.
- `DescriptorSetLayout.hpp` only declares the name `Device`. Calling `device.Handle()` needs `<Devices/Device.hpp>` in
  your file; without it: `error C2027: use of undefined type 'FRG::Devices::Device'`.

**Write** the four.

@nudge
What must `Build` know before it calls Vulkan at all, and what does it return when the answer is bad?

@nudge
The assembly points into the description and into itself. How long must it live, and where can it live for that long?

@mine

@seen Both tests watch the validation layer, where it is installed, and fail on any error it reports; so do the GPU
tests of Steps 15, 18 and 19.

## Step 15 · The set layout from reflection {quick sim=15} `DescriptorSetLayoutBuilder& AddFromReflection(const Shaders::ReflectionResult& reflection, uint32_t set);`

`AddFromReflection` adds the bindings one shader declares in one set, from Lesson 17's `ReflectSpirv` result. A
`ReflectionResult` has the module's `stage` and its `bindings`, each a `ReflectedBinding`: `set`, `binding` and `count`
(0 and 0 and 1 unless set), and `type`. Called once per stage, it builds Step 7's merged set layout:

```
ReflectedBinding camera;
camera.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;     // camera: set 0, binding 0, count 1, a uniform buffer
ReflectionResult vertex;
vertex.stage = ShaderStage::Vertex;
vertex.bindings.push_back(camera);                   // vertex: the vertex shader, declaring camera
ReflectionResult fragment = vertex;
fragment.stage = ShaderStage::Fragment;              // fragment: the fragment shader, declaring camera too
DescriptorSetLayoutBuilder b;
b.AddFromReflection(vertex, 0u).AddFromReflection(fragment, 0u);
                                                     // b.Desc().bindings: one, binding 0, UNIFORM_BUFFER, count 1,
                                                     //   stages VERTEX | FRAGMENT
```

**The contract.** For each reflected binding of set `set`: a number already in the description gets the shader's stage
ORed into its stages, and nothing else changes. A new number is added with `AddBinding`, its type and count as
reflected, a count of 0 too. The stage bit is Lesson 21, Step 8's `ToVulkan` of the reflection's stage.

Further cases:

| The change | `b.Desc().bindings` |
|---|---|
| `fragment` also declares binding 1, a `COMBINED_IMAGE_SAMPLER` array of 3 | binding 0 as above; binding 1, `COMBINED_IMAGE_SAMPLER`, count 3, stages FRAGMENT |
| `b.AddFromReflection(vertex, 1u)` alone | none: `vertex` declares nothing in set 1 |
| `fragment`'s binding 0 a `STORAGE_BUFFER` instead | one, still `UNIFORM_BUFFER`, stages VERTEX and FRAGMENT: two stages that disagree are a bug in the shaders |
| `camera.count` 0, a runtime array | one, count 0 (Step 7) |

@byhand
Q: A version that adds every reflected binding, its number already there or not. The trace's bindings?
A: Two, both numbered 0: Step 13's rule then refuses the set layout at `Build`. The test "A binding two stages declare becomes one binding with both stages" expects binding 0 once: two bindings in all, with its fragment shader's binding 1, where this version gives three.
Q: A version that ignores `set`. The second row?
A: binding 0, from set 0, added for set 1. The test asks `fill.comp`'s reflection for set 1 and expects nothing.
Q: A version that always uses `VK_SHADER_STAGE_COMPUTE_BIT`. The trace's stages?
A: COMPUTE alone. `fill.comp`'s test still passes (it is a compute shader); the two-stage test fails.

**Also required.** `DescriptorSetLayout.hpp` only declares the name `ReflectionResult`. Reading its members needs
`<Shaders/SpirvReflection.hpp>` in your file (MSVC 19.51 without it: `error C2027: use of undefined type
'FRG::Shaders::ReflectionResult'`).

**Write** `AddFromReflection`.

@nudge
Step 11's `AddBinding` already sets the fields in the right order. When can you call it, and when must you not?

@mine

@seen The test that merges two stages needs no GPU.

## Step 16 · Set layouts into the pipeline builder {quick sim=16} `GraphicsPipelineBuilder& AddDescriptorSetLayout(const Descriptors::DescriptorSetLayout& layout);   GraphicsPipelineBuilder& AddDescriptorSetLayout(VkDescriptorSetLayout layout);`

Two overloads add a set layout to your Lesson 21 pipeline builder's description, `desc_.setLayouts`: FRG's
`DescriptorSetLayout`, or a raw `VkDescriptorSetLayout` made elsewhere (a library's, say). The place in the list is the
set number (Step 2). `fill` is Step 14's set layout, and `raw` a made-up handle the builder only stores:

```
GraphicsPipelineBuilder p;
p.AddDescriptorSetLayout(*fill);       // p.Desc().setLayouts: fill->Handle(), set 0
p.AddDescriptorSetLayout(raw);         // p.Desc().setLayouts: fill->Handle(), then raw, set 1
```

**The contract.** Both append and return the builder; the overload for FRG's object passes its `Handle()` to the
other, so the list is appended to in one place.

The builder keeps only the handle, so the caller keeps the set layout alive until `Build` has made the pipeline layout.
Of `VkPipelineLayoutCreateInfo::pSetLayouts` the specification says "The implementation must not access these objects
outside of the duration of the command this structure is passed to".

@byhand
Q: A version that puts each handle first in the list. What is `setLayouts`?
A: raw, then `fill`'s: the set numbers swapped. The test expects `fill`'s first.
Q: A version whose overload for FRG's object passes `VK_NULL_HANDLE`. What is `setLayouts`?
A: null, then raw. The test expects `fill`'s handle.

**Also required.** `GraphicsPipelineBuilder.hpp` only declares the name `DescriptorSetLayout`, in `FRG::Descriptors`:
your file includes `<Descriptors/DescriptorSetLayout.hpp>`, to call `Handle()`, and has a `using namespace
FRG::Descriptors;` line beside its others.

**Write** both, in `frg/src/Pipelines/GraphicsPipelineBuilder.cpp`.

@nudge
Which of the two overloads should do the appending, so that it is written once?

@mine

@seen It is the one GPU test of the lesson that does not watch the validation layer.

## Step 17 · How big a pool is {quick sim=17} `std::vector<VkDescriptorPoolSize> MakeDescriptorPoolSizes(const DescriptorPoolDesc& desc);   DescriptorAllocatorBuilder& SetSetsPerPool(uint32_t sets);   DescriptorAllocatorBuilder& SetDescriptorsPerSet(VkDescriptorType type, uint32_t count);   DescriptorAllocatorBuilder& AddFlags(VkDescriptorPoolCreateFlags flags);   DescriptorAllocatorBuilder& AddExtensionStruct(void* structure);`

Step 18's allocator makes its pools from a `DescriptorPoolDesc`: `setsPerPool`, and `perSet`, the descriptors of each
type one set may take, as `PoolRequirement`s; then the pool's `flags` and `extensionStructs`. A programmer knows what one
set takes ("a material: two uniform buffers, four textures"). `MakeDescriptorPoolSizes` turns that into the
`VkDescriptorPoolSize` list one pool is made with: `type` and `descriptorCount`. `DescriptorAllocatorBuilder` fills the
description:

```
DescriptorAllocatorBuilder a;          // a.Desc(): 256 sets a pool; a set may take 2 UNIFORM_BUFFER,
                                       //   2 STORAGE_BUFFER, 4 COMBINED_IMAGE_SAMPLER, 1 STORAGE_IMAGE
std::vector<VkDescriptorPoolSize> sizes = MakeDescriptorPoolSizes(a.Desc());
                                       // sizes: UNIFORM_BUFFER 512, STORAGE_BUFFER 512,
                                       //   COMBINED_IMAGE_SAMPLER 1024, STORAGE_IMAGE 256
a.SetSetsPerPool(10u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 3u);
                                       // 10 sets a pool; a set may take 3 STORAGE_IMAGE: the defaults are gone
a.SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 2u);
                                       // a set may take 2 STORAGE_IMAGE: set again, not added
sizes = MakeDescriptorPoolSizes(a.Desc());
                                       // sizes: STORAGE_IMAGE 20
```

**The contract.** A pool size is each per-set count times `setsPerPool`, merged per type, with nothing of 0, as in
Step 10. The first `SetDescriptorsPerSet` throws the defaults away, and only the first; a type set twice is set, not
added.

Further cases, after the trace:

| The calls | Afterwards |
|---|---|
| `SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1u)` | sizes: STORAGE_IMAGE 20, then ACCELERATION_STRUCTURE_KHR 10: the order the types were first set |
| `SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_SAMPLER, 0u)` | no size for samplers (VUID 00302) |
| `AddFlags(VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT)` | flags: UPDATE_AFTER_BIND (two calls keep both, as in Step 11) |
| `AddExtensionStruct(&extra)` | `extensionStructs`: `&extra` |
| `SetSetsPerPool(0u)` on a new builder | `AssertionFailed` once, "a descriptor pool of 0 sets"; `setsPerPool` still 256 |
| a `DescriptorPoolDesc` made by hand, 10 sets, `perSet` {STORAGE_BUFFER, 1} and {STORAGE_BUFFER, 2} | sizes: STORAGE_BUFFER 30: merged |

The reason for the fifth row: a pool's `maxSets` must be above 0
(VUID-VkDescriptorPoolCreateInfo-descriptorPoolOverallocation-09227, an NVIDIA feature aside). The assertion's
condition is `"sets per pool > 0"`. Refusing a description made without the builder is the job of Step 18's `Create`.

@byhand
Q: A version of `MakeDescriptorPoolSizes` that does not multiply by `setsPerPool`. The trace's last `sizes`?
A: STORAGE_IMAGE 2: a pool with room for one set's images.
Q: A version of `SetDescriptorsPerSet` that clears the list on every call. The first row?
A: ACCELERATION_STRUCTURE_KHR 10 alone: the storage images are gone.
Q: A version that adds a type set twice. The trace's last `sizes`?
A: STORAGE_IMAGE 50: (3 + 2) times 10.
Q: A version of `SetSetsPerPool` that stores 0 after the assertion. The fifth row?
A: `setsPerPool` 0. The test expects 256.

**Write** the five, in your file.

@nudge
`MakeDescriptorPoolSizes` is Step 10's merge again. What changes, and what stays?

@nudge
How does `SetDescriptorsPerSet` know whether it is the first call?

@mine

@seen

## Step 18 · The allocator {think sim=18} `void operator()(VkDescriptorPool handle) const noexcept;   static Core::Result<DescriptorAllocator> Create(const Devices::Device& device, const DescriptorPoolDesc& desc = {});   Core::Result<DescriptorAllocator> Build(const Devices::Device& device) const;   Core::Result<VkDescriptorSet> Allocate(const DescriptorSetLayout& layout);`

`DescriptorAllocator` hands out sets, one per `Allocate`, from pools it makes itself, a new one whenever the next set
would not fit in the one it is using, by its own count (Step 5). `Create` checks the description and makes an allocator
with no pool yet; `DescriptorAllocatorBuilder::Build` is `Create` with the builder's description. `PoolCount()` (given)
says how many pools there are. `device` as in Step 14:

```
Result<DescriptorSetLayout> one = DescriptorSetLayoutBuilder()
    .AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(device);
                                                      // one: a set layout of one storage buffer
Result<DescriptorAllocator> sets = DescriptorAllocatorBuilder()
    .SetSetsPerPool(2u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Build(device);
                                                      // sets: pools of 2 sets and 2 storage buffers; no pool yet
Result<VkDescriptorSet> a = sets->Allocate(*one);    // a: a set; 1 pool, which by its count has handed out 1 set, 1 buffer
Result<VkDescriptorSet> b = sets->Allocate(*one);    // b: another; by its count pool 1 has handed out 2 sets, 2 buffers: full
Result<VkDescriptorSet> c = sets->Allocate(*one);    // c: another, from a second pool; 2 pools
```

**The contract.** `Allocate` first refuses a set that no pool of this description could ever hold: `OutOfMemory`,
naming the type and what to raise. Then it moves forward from its current pool while the set does not fit.
Fitting means one more set within `setsPerPool`, and, for each type, what the pool has handed out plus the set's need
within the pool's size. Past the last pool it makes a new one, with exactly the sizes it counts against. It asks that
pool for the set, then counts the set and its descriptors there.

Further cases, `two` a set layout of two storage buffers:

| The calls | Gives |
|---|---|
| `sets->Allocate(*one)` 7 times in all | 7 different sets, 4 pools |
| `two`, 6 times, from pools of 10 sets and 1 storage buffer a set | 2 pools: the sixth set would take the first pool to 12 buffers of its 10 |
| `two`, from pools of 1 set and 1 storage buffer a set | `OutOfMemory`, "one set of this layout needs 2 storage buffer descriptors, and a pool holds 1: raise it with DescriptorAllocatorBuilder::SetDescriptorsPerSet"; no pool made |
| a set layout of one `UNIFORM_TEXEL_BUFFER`, from the default pools | `OutOfMemory`, "one set of this layout needs 1 descriptor type 4 descriptors, and a pool holds 0: ..." |
| `DescriptorAllocator::Create(device, desc)`, `desc.setsPerPool` 0 | `InvalidArgument`, "a descriptor pool of 0 sets: setsPerPool must be above 0" |
| `DescriptorAllocator::Create(device)` | an allocator of the default description, no pool |

A type is named in a message by `DescriptorTypeName`, a helper of yours in an unnamed namespace above `Allocate`
(Lesson 31 uses it too). It names eight types: `sampler`, `combined image sampler`, `sampled image`,
`storage image`, `uniform buffer`, `storage buffer`, `dynamic uniform buffer` and `dynamic storage buffer`. Any other
is `descriptor type` and its number.

@byhand
Q: A version that counts only sets. The second row?
A: 1 pool: 6 sets fit its 10. It is asked for 12 buffers of its 10, and hands out all six, every result 0, with nothing from the layer (`renders/make30b.out`), so only the pool count shows it. The test "A pool is full when its descriptors run out, not only its sets" expects 2.
Q: A version that never counts what it handed out. The trace's `c`, and the first row?
A: Every set comes from the first pool: 1 pool at the end. The pool of 2 hands out all 7 (`renders/make30b.out`).
Q: A version without the check for the impossible set. The third row?
A: A set, from a new pool asked for 2 buffers of its 1 (Step 5); the next such set opens another pool, and so on. The test expects `OutOfMemory`.
Q: A version that makes each pool with `maxSets` one larger than `setsPerPool`. Which test notices?
A: None: the allocator still counts against `setsPerPool` (`renders/mutations.out`). Checked only by reading it.

**Also required.**

- `Create` keeps the device's address, so the `Device` must stay where it is while the allocator lives, as for
  Lesson 15's command pool. It makes no pool: an allocator nobody uses costs nothing.
- A new pool is made with `vkCreateDescriptorPool`: the description's extension structures linked as its `pNext`, its
  flags, `setsPerPool` as `maxSets`, and Step 17's sizes. It is kept with a `PoolDeleter` that holds the device's
  handle and calls `vkDestroyDescriptorPool` only when it has both a device and a handle; destroying a pool frees
  every set from it.
- Each new pool is logged at Debug: `Descriptor pool K created: S sets`, K the number of pools there are now, S
  `setsPerPool`.
- A negative result from `vkCreateDescriptorPool` or `vkAllocateDescriptorSets` is `VulkanCallFailed`, naming the call.
  Every failure of `Create` and `Allocate` is logged once, at Error, and returned. `DescriptorAllocator` declares no
  log category (its builder does), so these write `LogCategoryName{"DescriptorAllocator"}` themselves, as `Log.hpp`
  says; `LogCategory()` there is not a name MSVC 19.51 knows: `error C3861: 'LogCategory': identifier not found`.
- No test makes a Vulkan call fail or reads the log: these are checked only by reading them.

**Write** the four, and `DescriptorTypeName`.

@details Need a reminder? std::map and its operator[]
`std::map<VkDescriptorType, uint32_t> perType;` keeps one count per type. `perType[t] += 2;` adds 2 to `t`'s count;
`operator[]` first inserts a 0 for a type it does not hold, which is what makes the sum start at 0. Because it may
insert, it does not compile on a `const` map (MSVC 19.51: `error C2678: binary '[': no operator found which takes a
left-hand operand of type 'const std::map<VkDescriptorType,uint32_t,...>'`). `for (const auto& [t, n] : perType)`
goes through the map, naming each entry's two halves.
@end

@nudge
What does one set of this set layout need, by type, and what does one pool hold, by type? Which comparison of the two
must come before any pool is looked at?

@nudge
"Fits" has two parts. Which counts must the allocator keep for each pool, and when does it add to them?

@nudge
When the current pool does not fit, the allocator moves on. When does it stop moving, and what does it do then?

@mine

@seen A pool asked for more than its sizes is no error of the layer's (Step 5), so these tests count the pools.

## Step 19 · Every set back at once {quick sim=19} `void ResetPools();`

`ResetPools` gives back every set the allocator has handed out, so that the next frame's sets come from the same pools.
After Step 18's trace:

```
sets->ResetPools();                                   // every set given back; still 2 pools, each with nothing handed out
Result<VkDescriptorSet> d = sets->Allocate(*one);    // d: a set from the first pool; still 2 pools
```

**The contract.** Every pool is reset with `vkResetDescriptorPool`, flags 0, the only value Vulkan allows
(VUID-vkResetDescriptorPool-flags-zerobitmask). Every count of sets and of descriptors goes back to 0 with them, and
the next set comes from the first pool. The pools are kept. The allocator cannot know when the GPU has finished with
the sets (Step 5): the caller first waits on the fence of the last submission that used them.

Further cases:

| The calls | Pools |
|---|---|
| a new allocator, made as Step 18's `sets` is: 5 sets, `ResetPools`, three times | 3 |
| then one more set | still 3 |

@byhand
Q: A version that resets the pools but not the allocator's counts. The first row?
A: 8 pools. Each round finds the pools full by its own count: the second round finds one free place, in the third pool, and opens two more; the third opens three.
Q: A version that resets the counts but leaves the current pool where it was. The first row?
A: 7 pools: each round starts at the pool the last one ended in, and the pools behind it are never used again.
Q: A version that resets only the first pool. Which test notices?
A: None: the second pool goes on giving past its sizes (Step 5). Checked only by reading it (`renders/mutations.out`).
Q: A version that destroys the pools instead. The first row?
A: 0 pools after the third round: each `ResetPools` destroys them all. The test expects 3.

**Write** `ResetPools`.

@nudge
The allocator has two pictures of its pools: Vulkan's, and its own counts. What happens if only one of them is reset?

@mine

@seen The test then writes that one more set and runs `fill.comp` with it: every word filled.

# Run the tests

## Step 20 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 30
TestEngine.bat 30 upto
```

@tests
One binding needs one descriptor per set | count times sets
An array binding multiplies by its length | the binding's own count
Bindings of the same type are merged into one requirement | one entry per type
Different types stay separate | per type
Zero sets needs nothing | no zero entries
No bindings needs nothing | empty in, empty out
A large bindless array is sized correctly | 16,384 times 2
A set layout builder declares bindings, their flags and samplers, and the set layout's flags | the setters, `Last`
The set layout's create-info carries every binding, and binding flags only when there are some | the assembly
A set layout's rules are checked before Vulkan sees it | one message per rule, with its VUID where there is one
A set layout is made that a shader can really use | `Build`, judged by `fill.comp`
Build refuses a set layout that breaks a rule, before Vulkan sees it | the rules first
A set layout reflected from the shader is the one the shader needs | `AddFromReflection`
A binding two stages declare becomes one binding with both stages | the stages ORed, the count kept
A pipeline builder takes the engine's set layout and a raw one | in set order
Pools are sized per set, times the sets in each pool | the pool sizes, the setters
The allocator hands out more sets than one pool holds | sets counted; 0 sets per pool refused
A pool is full when its descriptors run out, not only its sets | descriptors counted
A set no pool could hold is refused, naming the type | refused first
ResetPools gives every set back at once | the pools and the counts

**Done when** all 20 pass, and `TestEngine.bat 30 upto` passes too. Eight need a GPU; on a machine without one they
are skipped, and say so.

@details Deeper: how the tests themselves were tested
`renders/mutations.py` makes 49 small changes to the reference implementation's code for this lesson. Each is aimed at
one thing Steps 10 to 19 ask (a binding's array length not counted, a variable count judged by the binding added last,
a pool's count of descriptors left out, among them). The script runs these tests on each; `renders/mutations.out` says
which test caught it. 39 were caught. The 10 that pass are the ones the steps say no test can tell apart:

- in Steps 11 and 17, `AddFlags` replacing the flags;
- in Step 12, the assembly not emptied, `data()` taken even when empty, and the set layout's flags left out;
- in Step 13, a binding named by its place;
- in Step 14, the name not set;
- in Step 18, the sets not counted, and a `maxSets` one larger;
- in Step 19, only the first pool reset.

Counting only descriptors, and not sets, passes because in no test do the sets run out before the buffers.
@end

@box At work
Descriptor pools are where "works on my GPU" hides: a renderer can run for months with pools far too small, until it
meets a driver that refuses. Its own counts, and a test that reads them, find that on the developer's machine.
@end

# Going deeper

@details Which set number for what
A pipeline layout is a list of set layouts, and the specification advises ordering them by how often they change:
"Place the least frequently changing descriptor sets near the start of the pipeline layout". The common choice: set 0
for the frame (the camera, the lights), set 1 for the material, set 2 for the object. Two pipeline layouts with
identically defined set layouts for sets 0 to N, and identical push-constant ranges, are "compatible for set N": the
sets bound for 0 to N stay bound when the pipeline changes. A renderer that switches material binds set 1 and set 2
again, and keeps set 0. With 4 sets the minimum (Step 6), that leaves one spare.
@end

# Where this shows up next

- [Lesson 31](lesson:31) writes buffers, images and samplers into a set, and checks the writes against the set
  layout's bindings, which `Build` kept for it.
- [Lesson 32](lesson:32) is push descriptors, dynamic offsets and descriptor copies: sets with no pool at all, and one
  set reused at different offsets.
- [Lesson 41](lesson:41) hands out the slots of a bindless table. [Lesson 42](lesson:42) is the table itself: the
  binding flags of Step 8, a binding given its capacity by hand, and, in its Step 9, the variable-count `Allocate`.
- [Lesson 55](lesson:55) builds compute pipelines, with their own `AddDescriptorSetLayout`, and dispatches them.
