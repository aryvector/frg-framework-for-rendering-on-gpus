lesson: 78
title: Robustness and null descriptors
emoji: 🛡
kind: Engine
time: about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then four steps, each tested.

# Warm-up

One fixit from Lesson 77, about ten minutes. A colleague's header places Lesson 77's kernels on the roofline, and puts
every heavy one below the ridge. Before you open a hint, say in which unit arithmetic intensity is counted.

@fixit 77a

# Before you start

@outcome
What a shader gets when it reads past the end of what its descriptor covers, and what a write there does: undefined
without robustness, defined with it. And a descriptor written with no resource at all, on purpose. Measured first, on
the course's GPU: reads and writes past a buffer descriptor's range with each kind of robustness, image loads out of
bounds, and descriptors written with `VK_NULL_HANDLE`, with the validation layer watching. Then `Robustness.cpp`: what
the device has, a device made with only what is asked for, the bytes a bounds check allows, and the rules of an empty
descriptor.

**Time:** about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then four steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Past the end of a range {background}

A buffer descriptor covers part of a buffer: an offset and a range. A shader indexes into it with numbers it works
out, and a wrong number, a count read from stale data or an index one too large, points past the range. Vulkan's
answer depends on what the device was made with:

| Feature | Where it comes from | What it promises |
|---|---|---|
| none | | nothing: the access is undefined |
| `robustBufferAccess` | Vulkan 1.0 | writes past the range "will either be discarded, or modify values within the memory range(s) bound to the underlying buffer (including outside of the checked range). They will not modify any other memory."; a read returns one of several things, among them "Values from anywhere within the memory range(s) bound to the underlying buffer object, which may include bytes beyond the size of the buffer itself" and "Zero values" |
| `robustBufferAccess2` | `VK_EXT_robustness2` | "out of bounds writes must be discarded, out of bound reads must return zero" |
| `robustImageAccess` | Vulkan 1.3 (before it, `VK_EXT_image_robustness`) | reads from an image outside its size "will return zero values, with (0,0,1) or (0,0,0) values inserted for missing G, B, or A components based on the format" |
| `robustImageAccess2` | `VK_EXT_robustness2` | reads from an image outside its size "will return zero values, with (0,0,1) values inserted for missing G, B, or A components based on the format" |
| `nullDescriptor` | `VK_EXT_robustness2` | a descriptor may be written with `VK_NULL_HANDLE`: no resource at all |

All of these words are from the Vulkan specification, version 1.4.357 (Khronos's Vulkan-Docs, tag v1.4.357). Those
for `robustBufferAccess`, `robustImageAccess` and `robustImageAccess2` are from its chapter on shaders
(`chapters/shaders.adoc`, sections "Robust Buffer Access", "Robust Image Access" and "Robust Image Access 2"; its
section "Robust Buffer Access 2" comes in Step 2). Those for `robustBufferAccess2` are from its page for
`VK_EXT_robustness2` (`appendices/VK_EXT_robustness2.adoc`). That page begins "This extension adds stricter
requirements for how out of bounds reads and writes are handled" and adds that they "may be expensive on some
implementations, and should only be enabled when truly necessary". A program asks for what it needs, and no more.
The specification's text is not on this machine: these words were read in Khronos's repository.

By 1.4.357 the extension has a second name, `VK_KHR_robustness2`. Its page says: "All functionality in this extension
is included in VK_KHR_robustness2, with the suffix changed to KHR. The original type, enum, and command names are still
available as aliases of the core functionality." That is why a rule in Step 2 has `KHR` in its name, while this
lesson's code uses the `EXT` names.

## Step 2 · Measured: reads and writes past the range {background}

A buffer of 32 words holding 1 to 32, its descriptor a range of 16 bytes: 4 words. One group of 32 invocations: each
reads its own word, 0 to 31, so 28 of them read past the range; invocation 0 also writes 99 to word 20, and reads one
`uvec4` of words 4 to 7 through a second descriptor of 6 words, so half of it is in the range. Five cases, on devices
made four ways (case 6 is case 2's device, with the range the whole buffer), with validation layer 1.4.357 watching,
on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318): the run's first lines name both. This is the maintainer's
measurement, `renders/measure78.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`, the
layer's words in `renders/words.out`. The program listens for the layer's errors, so "the layer: nothing" means that the layer reported no error. Its messenger lets
every call go on after the layer reports it (it returns `VK_FALSE`), so that each case runs to the end. The tests'
messenger returns `VK_TRUE`, and then the layer stops the call it reports: `renders/stopping.sh` runs the same program
that way, and `renders/stopping.out` is what it printed.

@terminal renders/make.out 1-39

@figure words

The course's GPU has every feature of Step 1's table (each is 1 in the first lines), and both alignments are 1.
Without robustness, the reads past the range came back with what was in the buffer: words 4 to 7 as 5 6 7 8, and each
of the 27 words past the range other than word 20 as the buffer's own word ("27 of 27"; word 20 is left out of that
count because invocation 0 writes to it). The write to word 20 was dropped: the word was still 21. Case 6, the range
the whole buffer, shows the write was dropped by the range: there, it landed. And the `uvec4` was cut at its range,
5 6 0 0. Three accesses past a range, three different behaviours, none of them promised. With `robustBufferAccess`,
every read past the range was 0, one of the answers it allows. With `robustBufferAccess2` it was the same, the one
answer it allows where the invocation has not written itself (there, the specification's section "Robust Buffer
Access 2" lets the value it wrote come back instead). Their difference did not show on this GPU.
`robustBufferAccess2` alone, without `robustBufferAccess` (case 5): the layer reported, in `vkCreateDevice`,
`VUID-VkPhysicalDeviceRobustness2FeaturesKHR-robustBufferAccess2-04000`, "If robustBufferAccess2 is
enabled then robustBufferAccess must also be enabled", and with the call let through, the device was made and worked
here too. With the call stopped, as under the tests, `vkCreateDevice` returned -1000011001, which is
`VK_ERROR_VALIDATION_FAILED`, and there was no device at all (`renders/stopping.out`):

@terminal renders/stopping.out 28-30

The layer, in its default setting, reported no error for any access past a range: it checks the calls, not what a
shader does with them. (Layer 1.4.357 also has GPU-assisted validation, off by default; its list of settings names
"descriptors and buffer out of bounds validation when using descriptor indexing". It was not run here.)

## Step 3 · Measured: images out of bounds {background}

A 4 by 4 storage image cleared to 1s, loaded with `imageLoad` at (1, 1) inside, and at (4, 0) and (100, 100) outside,
in two formats:

@terminal renders/make.out 59-85

Inside, `R32_UINT` read 1 0 0 1: the format has one component, and the missing ones are filled in as 0, 0 and 1.
Outside, both formats read 0, the missing components filled in the same way: 0 0 0 0 for `RGBA8`, 0 0 0 1 for
`R32_UINT`. That is the extension's rule, "the out of bounds values are treated as zero, and then missing components
are inserted based on the format", and on this GPU it held with no robustness at all, where nothing promises it, and
with `robustImageAccess` (case 10), whose words allow (0,0,0) for the missing components too. With no image (case 12,
`robustImageAccess2` and `nullDescriptor` on), every load read 0 0 0 0, alpha too.

## Step 4 · Measured: a descriptor with nothing in it {background}

The buffer of Step 2 again, its descriptors written with no buffer, `VK_NULL_HANDLE`, offset 0 and `VK_WHOLE_SIZE`:

@terminal renders/make.out 40-58

With the feature, every read was 0, `length()` was 0, and the layer reported nothing. No buffer is bound, so there was
nothing for the write to land in; word 20, read back through the same descriptor straight after the write, was 0.
The specification's rule for it (1.4.357, `chapters/descriptorsets.adoc`): "Loads from a null descriptor return zero
values and stores and atomics to a null descriptor are discarded." And the extension's words: "Accesses to null
descriptors have well-defined behavior, and do not rely on robustness."

Without the feature, the layer reported six errors. The program writes two descriptors with no buffer, each with its
own call of `vkUpdateDescriptorSets`. It prints each VUID the first time it comes, with the call the layer reported it
in, and at the end how often each came. Each of the two writes drew 02998 and
`VUID-VkDescriptorBufferInfo-buffer-parameter` (its words: "If buffer is not VK_NULL_HANDLE, buffer must be a valid
VkBuffer handle"). And `vkCmdDispatch` drew `VUID-vkCmdDispatch-None-08114` twice. That rule says that a descriptor
the bound pipeline uses must be valid; layer 1.4.357's words for it begin "Descriptors in each bound descriptor set,
specified via vkCmdBindDescriptorSets, must be valid if they are accessed as described by descriptor validity by the
VkPipeline bound to the pipeline bind point used by this command" (`renders/words.out` has them whole). With those
calls let through, the shader read the same zeros: it worked on this GPU, against the rules.

With them stopped, as under the tests, there were four errors. 02998 came for each of the two writes and stopped it
(the second report, from the same call, never came). 08114 came twice in `vkCmdDispatch` and stopped the dispatch. So
no shader ran: every word the program read back was still the 0xEE bytes it had filled them with before, 4008636142
(`renders/stopping.out`):

@terminal renders/stopping.out 44-53

Then each kind of descriptor written with no resource, the layer checking `vkUpdateDescriptorSets`, with the feature
on:

@terminal renders/make.out 86-109

And with the feature off:

@terminal renders/make.out 110-142

@figure null_table

With the feature, a buffer must still be offset 0 and `VK_WHOLE_SIZE`: "If buffer is VK_NULL_HANDLE, offset must be zero
and range must be VK_WHOLE_SIZE". An input attachment can never be empty: "If descriptorType is
VK_DESCRIPTOR_TYPE_SAMPLE_WEIGHT_IMAGE_QCOM, VK_DESCRIPTOR_TYPE_BLOCK_MATCH_IMAGE_QCOM, or
VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, then the imageView member of each element of pImageInfo must not be
VK_NULL_HANDLE" (the two QCOM types are Qualcomm's `VK_QCOM_image_processing`, not used here). These are the rules'
words as layer 1.4.357 gives them (`renders/words.out`).

One more mistake, which Step 10 must be careful with: a write with no array of infos at all for its type. Here it is a
storage buffer, one descriptor, its `pBufferInfo` a null pointer:

@terminal renders/make.out 143-147

The layer reported `VUID-VkWriteDescriptorSet-descriptorType-00324`, whose words end "pBufferInfo must be a valid
pointer to an array of descriptorCount valid VkDescriptorBufferInfo structures". With the call let through, the
program was killed inside it by signal 11, which on Linux is an invalid memory access (`SIGSEGV`). With the call
stopped, it returned (`renders/stopping.out`):

@terminal renders/stopping.out 128-132

This is not Lesson 42's `PARTIALLY_BOUND`, which lets a slot go unwritten only while no shader uses it (Lesson 42,
Step 2): a null descriptor can be used, and reads as 0.

## Step 5 · What the framework decides {background}

Four decisions, each from a step above.

- **Ask for what is wanted, nothing more.** Step 1: the extension's rules "should only be enabled when truly
  necessary". The plan holds exactly what was asked for, and what Vulkan requires with it (the next decision), and the
  extension only when one of its three features is.
- **`robustBufferAccess2` brings `robustBufferAccess`.** Step 2: Vulkan requires it, VUID 04000.
- **Refuse before the device is made.** A device asked for a feature it lacks is not made: "If any requested
  feature is not supported, vkCreateDevice must return VK_ERROR_FEATURE_NOT_PRESENT" (the specification, 1.4.357,
  `chapters/devsandqueues.adoc`; not measured here). The plan names every feature missing, so a program can ask for
  less in one go.
- **Know which bytes the check allows.** The extension's properties: `robustStorageBufferAccessSizeAlignment` is "the
  number of bytes that the range of a storage buffer descriptor is rounded up to when used for bounds-checking", "either
  1 or 4"; the uniform one, "a power of two in the range [1, 256]". So bytes just past a range may still be read:

@figure rounding

And the rules of Step 4 as a check run before `vkUpdateDescriptorSets`, each problem ending with the VUID the layer
gives it.

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Descriptors/Robustness.cpp` (new) | what the device has; the plan and its structures; the bytes a check allows; empty descriptors | 7 to 10 |

The file starts as frg/src/README.md shows: the module's `Pch.hpp`, then its own header,
`Descriptors/Robustness.hpp`, and `Devices/Device.hpp` for the `DeviceBuilder` of Step 8. Its functions go inside the
module's namespace, `FRG::Descriptors`, with a `using namespace` line above it for each other module they use:
`FRG::Core` (for `Result` and `Error`) and `FRG::Devices` (for `DeviceBuilder`).

`Robustness.hpp` is given, with `RobustnessSupport`, `RobustnessRequest`, `RobustnessPlan`, `RobustnessChain` and
`NullBufferInfo`. Run `TestEngine.bat 78` (Linux: `./TestEngine.sh 78`) before writing anything. All 15 tests wait:

@terminal sim/step-0.txt 3-34

# Part 3 · Build it

## Step 7 · What the device has {quick} `RobustnessSupport QueryRobustness(VkPhysicalDevice physical);`

@job
`QueryRobustness` reports what a physical device offers: whether it has `VK_EXT_robustness2`, each of the four
features of Step 1's table that FRG plans with (`robustBufferAccess` from Vulkan 1.0, and the extension's
`robustBufferAccess2`, `robustImageAccess2` and `nullDescriptor`), and the two alignments the extension's bounds check
rounds a range up to (Step 5). It goes in the new `Robustness.cpp`, in `frg/src/Descriptors/`. It cannot fail: a device
without the extension answers with the three features false and both alignments 1.

@idea
1. **Is the extension there?** `vkEnumerateDeviceExtensionProperties` lists the device's extensions, called twice, for
   the count and then the list, as Lesson 10's `DescribePhysicalDevice` does ([Lesson 10](lesson:10#step-27), Step 27)
   and as Lesson 74's `QueryHeapBudgets` looked for its own extension ([Lesson 74](lesson:74#step-10), Step 10). The
   rest hangs on the answer: the extension's structures mean something only to a device that has it.
2. **Vulkan 1.0's feature, always.** `robustBufferAccess` is one of the core features every device answers for. One
   call, `vkGetPhysicalDeviceFeatures2`, fills a `VkPhysicalDeviceFeatures2`, whose `features` holds it.
3. **The extension's features ride on the same call.** With the extension, its features structure is linked onto the
   `pNext` of that `VkPhysicalDeviceFeatures2` (the `pNext` chain, [Lesson 06](lesson:6#step-5), Step 5), and the one
   call fills both. Without it, the `pNext` stays null. Each feature comes back as a `VkBool32`; compared with
   `VK_TRUE`, it becomes the `bool` the answer holds.
4. **The alignments are properties, not features.** The two alignments are the extension's properties: its properties
   structure on the `pNext` of a `VkPhysicalDeviceProperties2`, filled by `vkGetPhysicalDeviceProperties2`, the way
   Lesson 10's Step 27 reads a GPU's subgroup properties.
5. **Without the extension: the defaults.** `RobustnessSupport` starts with the three features false and both
   alignments 1, which already say "none of it, and nothing to round". So a device without the extension gets the
   answer as it stands after station 2. Nothing is returned that could fail: the header gives `QueryRobustness` no
   `Result`.

@plan
1. In `Robustness.cpp`, `QueryRobustness`: start a `RobustnessSupport` with its defaults.
2. Ask `vkEnumerateDeviceExtensionProperties` for the number of the device's extensions, then for the list. The
   support's `robustness2` is true when one of them is named `VK_EXT_ROBUSTNESS_2_EXTENSION_NAME` (compare with
   `std::strcmp`).
3. Make a `VkPhysicalDeviceRobustness2FeaturesEXT` and a `VkPhysicalDeviceFeatures2`, both zeroed, each with its
   `sType`. Point the second's `pNext` at the first only when the device has the extension; otherwise leave it null.
4. Call `vkGetPhysicalDeviceFeatures2`. The support's `robustBufferAccess` is true when the core features'
   `robustBufferAccess` is `VK_TRUE`.
5. If the device does not have the extension, return the support now.
6. Otherwise, set the support's other three features from the extension's structure, each true when it is `VK_TRUE`.
7. Make a `VkPhysicalDeviceRobustness2PropertiesEXT` and a `VkPhysicalDeviceProperties2` the same way, the second's
   `pNext` at the first, and call `vkGetPhysicalDeviceProperties2`.
8. The storage alignment is the properties' `robustStorageBufferAccessSizeAlignment`, the uniform one their
   `robustUniformBufferAccessSizeAlignment`. Return the support.

@rules
`robustness2` is true exactly when `VK_EXT_robustness2` is in the device's list of extensions | the header: "the device has VK_EXT_robustness2". The test lists the device's extensions itself and compares. The extension never found is caught (`renders/mutations.out`, "query: extension never found").
`robustBufferAccess` comes from the Vulkan 1.0 features, with or without the extension | the header: "Vulkan 1.0's feature". The test compares it with what `vkGetPhysicalDeviceFeatures` says. Never read is caught ("query: core feature not read").
the extension's structures go into the queries only when the device has the extension | the header: they "are asked for only when the device has the extension, as Lesson 74's QueryHeapBudgets asks for a budget"; the specification lets a physical-device query use an extension the device lists (quoted in Lesson 74, Step 2). The test fails on any error the validation layer reports, but on the course's GPU, which has the extension, chaining them always passes every test ("query: structures chained always (passes)"): checked only by reading it.
with the extension: the three features as the device reports them; `storageAlignment` from `robustStorageBufferAccessSizeAlignment` and `uniformAlignment` from `robustUniformBufferAccessSizeAlignment` | the header's fields. The test asks Vulkan for the same and compares each, and checks that the storage one is 1 or 4 ("This value must be either 1 or 4"). The features or the properties not chained are each caught ("query: structure never chained", "query: properties not chained"). On the course's GPU every feature is supported and both alignments are 1, so `robustImageAccess2` read from `robustBufferAccess2`'s field, or the two alignments swapped, give the right numbers there and pass every test ("query: image read as buffer (passes)", "query: alignments swapped (passes)"): checked only by reading it.
without the extension: the three features false and both alignments 1 | the header: "without it, the three features are false and both alignments 1". The course's GPU has the extension, so the early return left out passes every test here ("query: no early return (passes)"): checked only by reading it, and only a GPU without the extension could check it.

@checks

@hint
`vkEnumerateDeviceExtensionProperties` is called twice, for the count and then for the list; `std::strcmp` against
`VK_EXT_ROBUSTNESS_2_EXTENSION_NAME` finds it. The features: a `VkPhysicalDeviceRobustness2FeaturesEXT` in the `pNext`
of a `VkPhysicalDeviceFeatures2`, given to `vkGetPhysicalDeviceFeatures2`; the alignments: a
`VkPhysicalDeviceRobustness2PropertiesEXT` in the `pNext` of a `VkPhysicalDeviceProperties2`, given to
`vkGetPhysicalDeviceProperties2`. Each structure needs its `sType`, and a feature comes back as a `VkBool32`: compare it
with `VK_TRUE`.

@pseudo
support = a RobustnessSupport      (three false, alignments 1)
extensions = vkEnumerateDeviceExtensionProperties: the count, then the list
support.robustness2 = VK_EXT_ROBUSTNESS_2_EXTENSION_NAME is among them
features2 = VkPhysicalDeviceRobustness2FeaturesEXT, sType set
features  = VkPhysicalDeviceFeatures2, sType set,
            pNext = &features2 if support.robustness2, else null
vkGetPhysicalDeviceFeatures2(physical, &features)
support.robustBufferAccess = features.features.robustBufferAccess
if not support.robustness2: return support
support: its three features from features2
properties2 = VkPhysicalDeviceRobustness2PropertiesEXT, sType set
properties  = VkPhysicalDeviceProperties2, sType set,
              pNext = &properties2
vkGetPhysicalDeviceProperties2(physical, &properties)
support.storageAlignment = robustStorageBufferAccessSizeAlignment
support.uniformAlignment = robustUniformBufferAccessSizeAlignment
return support

@mine

@seen

## Step 8 · The plan {think} `Core::Result<RobustnessPlan> PlanRobustness(const RobustnessSupport& support, const RobustnessRequest& request);   void ApplyRobustness(Devices::DeviceBuilder& builder, const RobustnessPlan& plan, RobustnessChain& chain);`

@job
`PlanRobustness` turns a request (what the program wants) and a support (what the device has, Step 7) into a
`RobustnessPlan`: each feature the device must be made with, and whether it needs the extension. It fails, with
`FeatureUnsupported`, when the device lacks any feature the plan holds. `ApplyRobustness` then tells a `DeviceBuilder`
to make the device with the plan, through structures that live in the caller's `RobustnessChain`; it returns nothing.

@idea
1. **What was asked, and what Vulkan requires with it.** Each of the four features is planned as the request asks, and
   nothing more: the extension's rules "should only be enabled when truly necessary" (Step 1). One addition:
   `robustBufferAccess2` is not allowed without `robustBufferAccess` (VUID 04000, which the layer reported in Step 2),
   so `robustBufferAccess` is planned for either buffer request.
2. **The extension, only for its own features.** Three of the four come from `VK_EXT_robustness2`;
   `robustBufferAccess` is Vulkan 1.0's. So the plan needs the extension when it holds any of the three, and only then.
3. **Refuse, naming everything that is lacking.** Each planned feature is compared with the support (Step 7). A device
   asked for a feature it lacks is not made; refusing here, with every lacking feature named at once, in the plan's
   order, lets a program ask for less in one go. The plan is compared, not the request: the device must have everything
   it is made with, including the feature station 1 added. The refusal is an `Error` with the code
   `FeatureUnsupported` ([Lesson 10](lesson:10#step-1), Step 1: a failure that keeps its code and its reason),
   returned in the `Result` in place of the plan.
4. **The builder takes structures.** `ApplyRobustness` hands the plan to a `DeviceBuilder` with two of its calls.
   `AddExtensionStruct` adds a structure of the caller's to the device's creation; it stops the program with a
   `FRG_ASSERT` on a null structure, the same structure twice, or a second structure of a type Vulkan allows once (the
   checks of `AppendExtensionStruct`, [Lesson 06](lesson:6#step-14), Step 14). `AddRequiredExtension` names an
   extension the device must have, or not be made.
5. **Vulkan 1.0's feature goes in the chain's core structure.** For `robustBufferAccess`, the chain's
   `VkPhysicalDeviceFeatures2`, with that one feature set: the device's `Create` merges a `VkPhysicalDeviceFeatures2`
   of the caller's into its own Vulkan 1.0 features, and never chains a second ([Lesson 23](lesson:23#step-10),
   Step 10). Without the feature it is not given at all. A program that turns on other Vulkan 1.0 features sets them
   in the chain's core structure too, the header says: a second `VkPhysicalDeviceFeatures2` given to
   `AddExtensionStruct` is a `FRG_ASSERT`.
6. **The extension's three features, and the extension itself.** When the plan needs the extension, the chain's
   robustness structure gets its three features from the plan, each `VK_TRUE` or `VK_FALSE`, and is given to the
   builder; and the extension is required, not optional: the three features come only with it, so a device without it
   must not be made.
7. **In that order, and nothing else.** The core structure first, then the extension's. An empty plan gives the
   builder nothing.
8. **The structures are the caller's.** `AddExtensionStruct` keeps a pointer, and the device is made later, in
   `Build`: the structures must outlive this function, so they cannot be its local variables. That is why they live in
   the caller's `RobustnessChain`, which cannot be copied: a copy would leave the builder pointing at the original.

The figure is stations 1 to 3, `PlanRobustness`' order:

@figure plan_flow

@plan
1. In `PlanRobustness`: make a `RobustnessPlan`. Plan `robustBufferAccess` when the request asks for buffer access or
   for buffer access 2; plan each of the other three features as the request asks.
2. The plan needs the extension when it holds `robustBufferAccess2`, `robustImageAccess2` or `nullDescriptor`.
3. Go through the plan's four features in the plan's order. For each one planned that the support lacks, add its name
   to a text of what is lacking, after `", "` when the text is not empty.
4. If anything is lacking, return an `Error` with `ErrorCode::FeatureUnsupported` and `"the device lacks "` followed by
   that text. Otherwise return the plan.
5. In `ApplyRobustness`: if the plan holds `robustBufferAccess`, set that feature to `VK_TRUE` in the chain's core
   structure, and give the core structure's address to the builder's `AddExtensionStruct`.
6. Then, if the plan needs the extension: set the three features of the chain's robustness structure from the plan,
   each `VK_TRUE` or `VK_FALSE`; give that structure's address to `AddExtensionStruct`; and give
   `VK_EXT_ROBUSTNESS_2_EXTENSION_NAME` to `AddRequiredExtension`.

@rules
== PlanRobustness
`robustBufferAccess` is planned for `bufferAccess` or `bufferAccess2` | the header: "bufferAccess2 brings robustBufferAccess with it: Vulkan requires it (VUID-VkPhysicalDeviceRobustness2FeaturesKHR-robustBufferAccess2-04000)", "If robustBufferAccess2 is enabled then robustBufferAccess must also be enabled". The test asks for `bufferAccess2` alone and expects both. Left out, it is caught (`renders/mutations.out`, "plan: 2 without 1").
the other three features are planned as asked, and nothing unasked | Step 1: the extension's rules "should only be enabled when truly necessary". The test asks a device with everything for nothing, and expects nothing planned; and asks for `nullDescriptor` and expects it planned. `robustBufferAccess` always, and `nullDescriptor` never, are each caught ("plan: 1 always", "plan: null not planned").
`needsRobustness2` is set for `robustBufferAccess2`, `robustImageAccess2` or `nullDescriptor`, and only then | the header: "The extension is needed for robustBufferAccess2, robustImageAccess2 or nullDescriptor, and only then." The tests: `bufferAccess` alone plans no extension; `nullDescriptor` alone, or `imageAccess2` alone, plans the extension and not `robustBufferAccess` ("Accesses to null descriptors have well-defined behavior, and do not rely on robustness"). The extension for `robustBufferAccess` too, and none for `nullDescriptor`, are each caught ("plan: extension for 1 too", "plan: no extension for null").
a planned feature the device lacks: `FeatureUnsupported`, its detail `"the device lacks "` and every lacking feature's name, in the order `robustBufferAccess`, `robustBufferAccess2`, `robustImageAccess2`, `nullDescriptor`, joined by `", "` | the header: "its detail names every one it lacks, in the order of RobustnessPlan's members". One refusal tells the program all it must give up, not one at a time. The test compares the whole detail, `"the device lacks robustBufferAccess2, nullDescriptor"`, and, for a device with nothing asked for `bufferAccess`, `"the device lacks robustBufferAccess"`. No refusal, the first lacking feature only, and `robustBufferAccess2` compared with `robustBufferAccess`'s support are each caught ("plan: support not checked", "plan: first lacking only", "plan: 2 checked against 1").
the refusal looks at the plan's four features, not the request's | the header: FeatureUnsupported "when the device lacks a feature the plan needs": the device must have everything it is made with, including the `robustBufferAccess` the plan adds for `bufferAccess2`. No test has a device with `robustBufferAccess2` and without `robustBufferAccess`, so looking at the request passes every test ("plan: request checked, not the plan (passes)"): checked only by reading it.
== ApplyRobustness
with `robustBufferAccess` in the plan: `chain.core` with that feature `VK_TRUE`, given to `AddExtensionStruct`; without it, `chain.core` is not given | the header: "With robustBufferAccess: chain.core, that feature set, given to AddExtensionStruct ... Nothing else." The tests: a plan without it gives one structure only, and an empty plan none; the full plan's `chain.core` has the feature `VK_TRUE`. Given always, and the feature not set, are each caught ("apply: core always", "apply: core feature not set").
with `needsRobustness2`: the three features of `chain.robustness2` set from the plan, each `VK_TRUE` or `VK_FALSE`; `chain.robustness2` given to `AddExtensionStruct`; `VK_EXT_ROBUSTNESS_2_EXTENSION_NAME` given to `AddRequiredExtension` | the header: "chain.robustness2, its three features as planned, given to AddExtensionStruct, and VK_EXT_robustness2 to AddRequiredExtension". Required, not optional: a device without the extension cannot have its features. The test reads the three fields back and expects the extension as the one required. The structure not given, `nullDescriptor` or `robustBufferAccess2` not set, no extension, and the extension optional are each caught ("apply: structure not chained", "apply: null not set", "apply: 2 not set", "apply: no extension", "apply: extension optional").
`chain.core` is given before `chain.robustness2` | the test of a full plan expects two structures, `&chain.core` the first. The two given the other way round is caught ("apply: robustness2 before core").
no structure is given twice | the header: "a second VkPhysicalDeviceFeatures2 given to AddExtensionStruct is a FRG_ASSERT"; `Device.hpp` says the same of one structure given twice. The tests record assertions while they apply a plan, so this mistake fails them ("Is one structure given to it twice?") instead of ending the run ("apply: core given twice").
the structures given are the chain's, not copies | the header: "Each must live until DeviceBuilder::Build returns". The test compares the pointers the builder holds with the chain's own structures; a local copy of the robustness structure given in its place fails it: the first pointer the builder holds is not `&chain.robustness2` ("apply: a local structure").

@checks The last test, on the GPU, applies your plan too, first to a builder that is never built: it passes at Step 10.

@hint
`AddExtensionStruct` and `AddRequiredExtension` are `DeviceBuilder`'s. A small lambda in `PlanRobustness`, taking
"planned", "supported" and the name, keeps the four checks to four lines. Check the plan's fields, not the request's.

@pseudo
PlanRobustness(support, request):
    plan.robustBufferAccess  = request.bufferAccess or bufferAccess2
    plan.robustBufferAccess2 = request.bufferAccess2
    plan.robustImageAccess2  = request.imageAccess2
    plan.nullDescriptor      = request.nullDescriptor
    plan.needsRobustness2    = any of the last three
    lacking = ""
    for each of the four features, in the plan's order:
        if planned and not supported:
            append its name to lacking, after ", " if not empty
    if lacking is not empty:
        return Error(FeatureUnsupported, "the device lacks " + lacking)
    return plan

ApplyRobustness(builder, plan, chain):
    if plan.robustBufferAccess:
        chain.core.features.robustBufferAccess = VK_TRUE
        builder.AddExtensionStruct(&chain.core)
    if plan.needsRobustness2:
        chain.robustness2: its three features from the plan
        builder.AddExtensionStruct(&chain.robustness2)
        builder.AddRequiredExtension(VK_EXT_ROBUSTNESS_2_EXTENSION_NAME)

@mine

@seen

## Step 9 · The bytes a check allows {quick} `VkDeviceSize RobustRangeBytes(VkDeviceSize bufferBytes, VkDeviceSize offset, VkDeviceSize range, VkDeviceSize alignment) noexcept;`

@job
`RobustRangeBytes` says how many bytes, counted from a descriptor's offset, `robustBufferAccess2`'s bounds check lets a
shader reach: the descriptor's range, rounded up to a multiple of the alignment (Step 5's figure). A range of
`VK_WHOLE_SIZE` stands for the rest of the buffer. No Vulkan call and nothing to fail. The header's precondition is the
caller's: the alignment is a power of two, and the offset at most the buffer's size.

@idea
1. **The range as a number of bytes.** `VK_WHOLE_SIZE` means the rest of the buffer from where the descriptor starts:
   the buffer's bytes minus the offset, not the whole buffer. Any other range is already its bytes. This comes first:
   `VK_WHOLE_SIZE` is the largest 64-bit number, and adding anything to it wraps round to a small one.
2. **Rounded up, as the check rounds.** The extension's bounds check rounds the range up to a multiple of the alignment
   (Step 5's figure), so bytes just past the range, inside the rounded size, may still be read.
3. **Rounding with no division.** The alignment is a power of two: one bit set, and its multiples are exactly the
   numbers whose bits below that one are all 0. Clearing those low bits rounds a number down to a multiple. Adding
   `alignment - 1` first lifts a number that is not a multiple to or past the next multiple, but short of the one
   after, and keeps a multiple short of the next: so the clearing then rounds up. A multiple, and 0, stay as they are.
4. **Nothing can fail.** Arithmetic on integers: `noexcept`, as the header declares.

@plan
1. In `RobustRangeBytes`: the bytes are the buffer's bytes minus the offset when the range is `VK_WHOLE_SIZE`, and the
   range otherwise.
2. Add the alignment minus one to the bytes, then clear every bit below the alignment's bit, by keeping only the bits
   that are 0 in the alignment minus one. Return the result.
3. Mark it `noexcept`, as the header does.

@rules
a range of `VK_WHOLE_SIZE` is `bufferBytes - offset`; any other range is its bytes as it is | the header: "the range (VK_WHOLE_SIZE: the rest of the buffer)". The tests: 128 bytes at offset 16 is 112; at offset 128 it is 0; ranges of 0, 1, 16 and 18 bytes are used as they are. The whole buffer in place of the rest is caught (`renders/mutations.out`, "range: whole is the buffer").
the bytes are rounded up to a multiple of `alignment`; a multiple, and 0, stay as they are | the header's "rounded up to", the specification's words for the alignment. The tests: 18 at 4 is 20, 16 at 4 is 16, 18 at 1 is 18 (the course's GPU: the range itself), 1 at 256 is 256, 0 at 4 is 0, and a whole buffer of 130 at 4 is 132. Not rounded, rounded down, and one alignment too many are each caught ("range: not rounded", "range: rounded down", "range: one alignment too many").

@checks

@hint
Turn `VK_WHOLE_SIZE` into bytes before you round: it is the largest 64-bit number, and adding to it wraps round to a
small one. The low bits of a power of two `a` are the bits of `a - 1`; `~(a - 1)` keeps every bit above them.

@pseudo
bytes = bufferBytes - offset   if range is VK_WHOLE_SIZE
        range                  otherwise
return (bytes + alignment - 1) with the low bits cleared:
       (bytes + alignment - 1) AND NOT (alignment - 1)

@mine

@seen

## Step 10 · Empty slots {think} `std::vector<std::string> ValidateNullDescriptors(std::span<const VkWriteDescriptorSet> writes, bool nullDescriptorEnabled);`

@job
`ValidateNullDescriptors` looks at descriptor writes before they reach `vkUpdateDescriptorSets`, and lists what is
wrong with the descriptors written with no resource, `VK_NULL_HANDLE`, on a device whose `nullDescriptor` feature is on
or off: Step 4's rules, as a check. Each problem is one string that names the write and the element and ends with the
VUID the layer gives the same mistake. An empty list means nothing is wrong; the function reports, and never fails.

@idea
1. **Each element, by its type.** A write holds `descriptorCount` descriptors of one type, and the type says in which
   of three arrays their infos are: `pBufferInfo` for buffers, `pImageInfo` for images, `pTexelBufferView` for texel
   buffers. So each element of each write is looked at, and the write's type picks the array to look in and the rule
   that applies.
2. **The array before the element.** A write may have no array for its type. Such a write is already wrong in another
   way, which the layer reports itself (Step 4's last measurement); reading an element through the null pointer
   would crash the program inside its own check. So the array is looked at first, and with none, nothing is.
3. **Only empty slots.** A descriptor with a real resource is not this check's business: a real buffer's offset and
   range are checked by the layer against the buffer, which this function cannot see.
4. **Step 4's rules, one group of types at a time.** Buffers, uniform or storage, dynamic or not: without the feature,
   02998; with it or without, offset 0 and `VK_WHOLE_SIZE` (02999). Images, a combined image sampler, a sampled or a
   storage image: without the feature, 02997. An input attachment: never, 07683. Texel buffers, uniform or storage:
   without the feature, 02995. Step 4's figure is these rules but for two things. With the feature off, layer 1.4.357
   also gave each null buffer `VUID-VkDescriptorBufferInfo-buffer-parameter`; the check leaves it out, since its
   words are about a buffer that is not `VK_NULL_HANDLE`, and 02998 is the rule for one that is. And a null buffer at
   another offset or range drew no 02999 from the layer with the feature off, but it breaks both rules, and the check
   names both.
5. **Each problem says where, and which rule.** It begins with the write's and the element's numbers, counted from 0,
   because one write can hold many descriptors and the problem must say which; and it ends with the VUID the layer
   gives the same mistake, so the two can be matched.

@plan
1. In `ValidateNullDescriptors`: start an empty list of problems.
2. For each write, by its index W, and each of its elements E from `0u` below its descriptor count: make the prefix
   `"write "`, W, `", element "`, E, `": "`, the numbers written with `std::to_string`.
3. Choose by the write's descriptor type, with a `switch` whose cases fall through in the four groups below.
4. A uniform or storage buffer, dynamic or not: if the write has no buffer infos, or element E's buffer is not
   `VK_NULL_HANDLE`, nothing. Otherwise: with the feature off, add the prefix, words of yours saying there is no buffer
   and the feature is off, and `"(VUID-VkDescriptorBufferInfo-buffer-02998)"` at the end. Then, feature or not, if the
   offset is not `0u` or the range is not `VK_WHOLE_SIZE`, add the prefix, words of yours, then `"not "`, the offset,
   `" and "` and the range (the word `VK_WHOLE_SIZE` when it is), and `"(VUID-VkDescriptorBufferInfo-buffer-02999)"` at
   the end.
5. A combined image sampler, a sampled or a storage image: if the write has image infos, element E's image view is
   `VK_NULL_HANDLE` and the feature is off, add the prefix, your words, and
   `"(VUID-VkWriteDescriptorSet-descriptorType-02997)"` at the end.
6. An input attachment: if the write has image infos and element E's image view is `VK_NULL_HANDLE`, feature or not,
   add the prefix, your words, and `"(VUID-VkWriteDescriptorSet-descriptorType-07683)"` at the end.
7. A uniform or storage texel buffer: if the write has texel buffer views, element E's is `VK_NULL_HANDLE` and the
   feature is off, add the prefix, your words, and `"(VUID-VkWriteDescriptorSet-descriptorType-02995)"` at the end.
8. Any other type: nothing. When every write has been looked at, return the list.

@rules
== Every problem
problems in the order of the writes, then of their elements; each begins `"write W, element E: "`, both counted from 0 | the header: "Each problem names the write and its element by their indices". The tests read the problem at each position, `"write 1, element 1: "` first in one of them. Element 0 only is caught (`renders/mutations.out`, "null: only element 0").
== Buffers
a uniform or storage buffer, dynamic or not, whose `buffer` is `VK_NULL_HANDLE`, with the feature off: a problem ending `(VUID-VkDescriptorBufferInfo-buffer-02998)` | Vulkan's rule: "If the nullDescriptor feature is not enabled, buffer must not be VK_NULL_HANDLE". Step 4 measured the layer giving it for a storage, a uniform and a dynamic uniform buffer. The test writes all four kinds, but its plain uniform buffer is a real one: the three problems it expects are a storage, a dynamic uniform and a dynamic storage buffer, and it reads the VUID in the first. Buffers never looked at, the feature ignored, and the dynamic uniform or the dynamic storage buffer left out are each caught ("null: buffers never", "null: feature ignored for buffers", "null: dynamic not looked at", "null: storage dynamic not looked at"). No test writes a plain uniform buffer with no buffer, so that type left out passes ("null: uniform not looked at (passes)"): checked only by reading it.
the same null buffer, with the feature on or off, at an offset other than 0 or a range other than `VK_WHOLE_SIZE`: a problem holding `not OFFSET and RANGE`, both in decimal and RANGE written `VK_WHOLE_SIZE` when it is, ending `(VUID-VkDescriptorBufferInfo-buffer-02999)` | the header: "with or without it"; the rule has no condition on the feature ("If buffer is VK_NULL_HANDLE, offset must be zero and range must be VK_WHOLE_SIZE"), and Step 4 measured the layer reporting it with the feature on. With the feature off, layer 1.4.357 reported 02998 and `VUID-VkDescriptorBufferInfo-buffer-parameter` for the offset of 16 and the range of 64, and no 02999 (Step 4's last box), but both rules are broken, and the check names both. The test reads `"not 16 and VK_WHOLE_SIZE"` and `"not 0 and 64"`, and counts two problems with the feature and four without. The offset not checked, the range not checked, and 02999 only without the feature are each caught ("null: offset not checked", "null: range not checked", "null: 02999 only without feature").
with the feature on, a null buffer at offset 0 and `VK_WHOLE_SIZE` is no problem | that is `NullBufferInfo`: "offset 0 and VK_WHOLE_SIZE, as Vulkan requires of one", the header says; Step 4 measured the layer silent for it. The test writes it as a storage buffer and a dynamic uniform buffer, and expects nothing. A null buffer reported whatever the feature is caught ("null: null buffer reported with the feature").
== Images and texel buffers
a combined image sampler, a sampled or a storage image whose `imageView` is `VK_NULL_HANDLE`, with the feature off: a problem ending `(VUID-VkWriteDescriptorSet-descriptorType-02997)` | the header, and Vulkan's rule; Step 4 measured it for all three. The test looks for `02997`. The feature ignored, and the storage image left out, are each caught ("null: images ignore feature", "null: storage image not looked at").
an input attachment whose `imageView` is `VK_NULL_HANDLE`, feature or not: a problem ending `(VUID-VkWriteDescriptorSet-descriptorType-07683)` | the header: "for an input attachment, ever"; Step 4 measured 07683 with the feature on and off ("the imageView member of each element of pImageInfo must not be VK_NULL_HANDLE"). With the feature on, the test expects this one problem alone, `"write 5, element 0: "`. Allowed with the feature is caught ("null: input attachment allowed with feature").
a uniform or storage texel buffer whose [[view]] is `VK_NULL_HANDLE`, with the feature off: a problem ending `(VUID-VkWriteDescriptorSet-descriptorType-02995)` | the header, and Vulkan's rule; Step 4 measured it for both. The test looks for `02995`. Texel buffers never reported, and the storage one left out, are each caught ("null: texel views never", "null: storage texel not looked at").
== What is not looked at
a descriptor with a real resource is not looked at, and nor is any other type (a sampler has no resource to look at) | the header: "Descriptors of other types ... are not looked at", and the problems are those of "the descriptors written with no resource". The test gives a buffer handle that is not `VK_NULL_HANDLE` (a made-up one, never used) at offset 16 with a range of 64, likewise an image view (for a storage image and an input attachment) and a texel buffer [[view]], and a sampler, and expects nothing. A real buffer looked at is caught ("null: real buffers looked at").
an element's info is read only when the write's array for its type is not null | the header: "writes with no array of infos for their type, are not looked at". Such a write is already wrong, and the layer reports it (for buffers, `VUID-VkWriteDescriptorSet-descriptorType-00324`: Step 4 measured it for a storage buffer). On Linux the test calls your function in a child process, so a crash there fails that test alone; on Windows, the test's own comment says, doctest reports the access violation and then, by its source (`doctest.h`: `handleException` calls `std::exit` after the report), ends the run (not run here: this machine has no Windows). The test covers the buffers, the images and the texel buffers, and those checks left out are each caught ("null: buffer infos not checked for null", "null: image infos not checked for null"). An input attachment with no array is not in it, so that branch's check left out passes ("null: input attachment infos not checked for null (passes)"): checked only by reading it.

@checks The last test runs on the GPU with your code of Steps 7, 8 and 10 together. It needs `robustBufferAccess2` and `nullDescriptor`, and is skipped, saying so, on a GPU without them. Its check that a write past the range is dropped holds on the course's GPU even without robustness (Step 2): there, the reads past the range are what tell whether the plan was applied.

@hint
A `switch` on `descriptorType`, its cases falling through in the four groups of the rules, with `default` doing
nothing. The infos: `pBufferInfo[e].buffer`, `pImageInfo[e].imageView`, `pTexelBufferView[e]`. `std::to_string` writes
the numbers. Check the array's pointer before indexing it, in every group, not only the buffers'.

@pseudo
problems = an empty list
for each write W, and each element E below its descriptorCount:
    at = "write " + W + ", element " + E + ": "
    by the write's descriptorType:
    uniform or storage buffer, dynamic or not:
        skip if pBufferInfo is null, or its [E].buffer is not null
        info = pBufferInfo[E]
        if the feature is off:
            add at + "no buffer, and the nullDescriptor feature"
                   + " is not enabled"
                   + " (VUID-VkDescriptorBufferInfo-buffer-02998)"
        if info.offset != 0 or info.range != VK_WHOLE_SIZE:
            add at + "no buffer, so offset 0 and range VK_WHOLE_SIZE,"
                   + " not " + offset + " and " + range
                     (range: "VK_WHOLE_SIZE" if it is, else the number)
                   + " (VUID-VkDescriptorBufferInfo-buffer-02999)"
    combined image sampler, sampled image, storage image:
        if pImageInfo is not null, its [E].imageView is null,
        and the feature is off:
            add at + "no image view, and the nullDescriptor feature"
                   + " is not enabled"
                   + " (VUID-VkWriteDescriptorSet-descriptorType-02997)"
    input attachment:
        if pImageInfo is not null and its [E].imageView is null:
            add at + "no image view for an input attachment, which"
                   + " the nullDescriptor feature does not allow"
                   + " (VUID-VkWriteDescriptorSet-descriptorType-07683)"
    uniform or storage texel buffer:
        if pTexelBufferView is not null, its [E] is null,
        and the feature is off:
            add at + "no texel buffer view, and the nullDescriptor"
                   + " feature is not enabled"
                   + " (VUID-VkWriteDescriptorSet-descriptorType-02995)"
    any other type: nothing
return problems

@mine

@seen

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 78)
TestEngine.bat 78
REM this lesson and every one before it
TestEngine.bat 78 upto
```

@tests
The device's robustness is what Vulkan reports for it | the query
Asking for nothing plans nothing | nothing
robustBufferAccess2 brings robustBufferAccess with it | 04000
Null descriptors alone need the extension, and not robustBufferAccess | the extension
A feature the device lacks is refused, every one named | refused
A plan is chained into the builder only as far as it goes | the chain
A bounds check reaches the range rounded up to the alignment | rounded up
VK_WHOLE_SIZE is the rest of the buffer from the offset | the rest
A null buffer is allowed with the feature, at offset 0 and VK_WHOLE_SIZE | allowed
A null buffer without the feature is reported | 02998
A null buffer at an offset, or with a range, is reported even with the feature | 02999
Images and texel buffers need the feature; an input attachment never may be null | images
Descriptors with real resources are never reported | real ones
A write with no array of infos for its type is not looked at | no array
On the GPU: past the range reads 0, a write there is dropped, a null descriptor reads 0 | on the GPU

**Done when** all 15 pass, and `TestEngine.bat 78 upto` passes too. The first and the last need a GPU; the last also
needs `robustBufferAccess2` and `nullDescriptor`, and is skipped, saying so, on a GPU without them. Its check that the
write past the range is dropped cannot fail on the course's GPU, which drops it without robustness too (Step 2): there,
the reads past the range are what tell whether the plan was applied. The course's GPU has an alignment of 1 for both
kinds of buffer: no GPU with 4 was available, so the rounding of Step 9 was not seen on one.

The maintainer's `renders/mutations.py` makes 50 small changes to the reference's code for this lesson, at least one
for each rule of Steps 7 to 10; `renders/mutations.out` shows which tests fail for each, and `renders/keep/` has the
whole test output of each run, one file for each change. 43 were caught by a test that
failed. Among them: `chain.core` given to the builder twice, a `FRG_ASSERT`, which the tests record while they apply a
plan (the GPU test first to a builder that is never built), so that it fails a test instead of stopping the run
(`renders/keep/apply_core_given_twice.txt`); and
the null check of a write's array of infos left out, a read through a null pointer, which the test runs in a child
process so that it fails that test alone (`renders/keep/null_buffer_infos_not_checked_for_null.txt`). Three of the
changes to `QueryRobustness` show "17 of 18": the first test fails, and the GPU test, told that the device lacks the
features, is skipped, saying so (`renders/keep/query_extension_never_found.txt`).
The seven not caught are the seven the rules say no test can see. Four are in
Step 7, where the course's GPU has the extension, every feature and both alignments 1: `robustImageAccess2` read from
`robustBufferAccess2`'s field, the two alignments swapped, the extension's structures chained always, and the early
return without the extension left out. One is in Step 8: the refusal checked against the request, where no test's
device has `robustBufferAccess2` without `robustBufferAccess`. Two are in Step 10: an input attachment's missing array
of infos not checked, and a plain uniform buffer with no buffer not looked at. No test writes either.

@box At work
Robustness is a safety net, not a fix: with it on, a bad index reads zeros instead of whatever lies past the range,
and the bad index is still there. An engine can turn it on where indices come from data it does not control, such as
content made by players or loaded from disk, and leave it off where it costs and the indices are its own. Null
descriptors let a bindless table keep slots that are empty on purpose, which read as 0, instead of filling each one
with a placeholder texture.
@end

# Where this shows up next

- [Lesson 79](lesson:79) is external memory and semaphores.
