lesson: 78
title: Robustness and null descriptors
emoji: 🛡
kind: Engine
time: about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then four steps, each tested.
shape: 4

# Warm-up

One fixit from Lesson 77, about ten minutes. A colleague's header places Lesson 77's kernels on the roofline, and puts
every heavy one below the ridge. Before you open a hint, say in which unit arithmetic intensity is counted.

@fixit 77a

# Before you start

@outcome
What a shader gets when it reads past the end of what its descriptor covers, and what a write there does: undefined
without robustness, defined with it. And a descriptor written with no resource at all, on purpose. Measured first, on
the course's GPU: reads and writes past a buffer descriptor's range, image loads out of bounds, and descriptors written
with `VK_NULL_HANDLE`, with the validation layer watching. Then `Robustness.cpp`: what the device has, a device made
with only what is asked for, the bytes a bounds check allows, and the rules of an empty descriptor. 15 tests, two of
which need a GPU.

**Time:** about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then four steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Past the end of a range {background}

**What it is for.** A shader finds a buffer through a descriptor ([Lesson 30](lesson:30#step-1)): a small record that
names the buffer, an offset into it and a range, in bytes. The shader works out its own indices, and a wrong one (a
count read from stale data, an index one too large) points past the range. A game that loads content made by its
players cannot trust every index in it.

**Where it sits.** What happens then is decided by the device, and by the features it was made with, as Lesson 23
made a device with `fillModeNonSolid` ([Lesson 23](lesson:23#step-10), Step 10). Vulkan's word for these features is
{{robustness|robustness|robustness,robust|The device features that make a shader's access past its descriptor's range, or outside an image, do something defined.}}:

| Feature | Where it comes from | What it promises |
|---|---|---|
| none | | nothing: the access is undefined |
| `robustBufferAccess` | Vulkan 1.0 | a write past the range is dropped or lands somewhere in the same buffer; a read returns one of several things, among them "Values from anywhere within the memory range(s) bound to the underlying buffer object" and "Zero values" |
| `robustBufferAccess2` | `VK_EXT_robustness2` | "out of bounds writes must be discarded, out of bound reads must return zero" |

The quotes are from the Vulkan specification, version 1.4.357. The extension's page adds that its rules "may be
expensive on some implementations, and should only be enabled when truly necessary". So a program asks for what it
needs, and no more. Images have a pair of features of their own, measured in Step 3, and the extension has a third,
for Step 4.

@details Deeper: where each quote is, and the extension's second name
`robustBufferAccess`, `robustImageAccess` and `robustImageAccess2`: `chapters/shaders.adoc` in Khronos's Vulkan-Docs,
tag v1.4.357, sections "Robust Buffer Access", "Robust Image Access" and "Robust Image Access 2". `robustBufferAccess2`:
`appendices/VK_EXT_robustness2.adoc`, which begins "This extension adds stricter requirements for how out of bounds
reads and writes are handled". The specification is not on this machine: these words were read in Khronos's
Vulkan-Docs, tag v1.4.357.
`robustImageAccess` came first as `VK_EXT_image_robustness`. By 1.4.357 `VK_EXT_robustness2` has a second name,
`VK_KHR_robustness2`: "All functionality in this extension is included in VK_KHR_robustness2, with the suffix changed
to KHR. The original type, enum, and command names are still available as aliases of the core functionality." That is
why a rule in Step 2 has `KHR` in its name, while this lesson's code uses the `EXT` names.
@end

## Step 2 · Measured: reads and writes past the range {background}

One case, followed through. A buffer of 32 words holds 1 to 32, and its descriptor covers 16 bytes: words 0 to 3. One
group of 32 invocations: each reads its own word, so 28 of them read past the range. Invocation 0 also writes 99 to
word 20, and reads words 4 to 7 as one `uvec4` through a second descriptor of 6 words, so half of it is in the range.
The shader's `length()` is the number of words its descriptor covers. The program behind `renders/make.out` is not in
your copy: its first part asks the device what Step 7's `QueryRobustness` asks. Its shader is in this step's Deeper
box.

The program is plain Vulkan, run on the course's GPU, lavapipe (llvmpipe, a software GPU), with validation layer
1.4.357 watching (`renders/make.out`; the layer's words for each rule are in `renders/words.out`). Its messenger lets
every call go on after the layer reports it (it returns `VK_FALSE`), so each case runs to the end. "the layer: nothing"
means the layer reported no error. Cases 2 to 5 make the device four ways; case 6 is case 2 with the range the whole
buffer:

@terminal renders/make.out 1-39

@figure words

The first lines are what the device has. Each robustness feature is 1: Step 1's two, and the image ones and
`nullDescriptor` of Steps 3 and 4. The next two lines are limits the extension adds, both 1 here; Step 5 says what they
mean. The last, `minStorageBufferOffsetAlignment`, is the number that, by the specification, a storage buffer
descriptor's offset must be a multiple of. Without robustness
(case 2), the reads past the range came back with what was in the buffer: words 4 to 7 as 5 6 7 8, and all 27 other
words past the range (word 20 left out, since invocation 0 writes it) as the buffer's own words. The write to word 20
was dropped: it was still 21. Case 6 shows it was dropped by the range: with the whole buffer in range, it landed. The
`uvec4` was cut at its range: 5 6 0 0. Three accesses past a range, three behaviours, none of them promised.

With `robustBufferAccess` (case 3), every read past the range was 0, one of the answers it allows. With
`robustBufferAccess2` (case 4) it was the same, the one answer it allows. Their difference did not show on this GPU.

`robustBufferAccess2` alone (case 5): the layer reported
`VUID-VkPhysicalDeviceRobustness2FeaturesKHR-robustBufferAccess2-04000` in `vkCreateDevice`,
"If robustBufferAccess2 is enabled then robustBufferAccess must also be enabled". With the call let through, the
device was made and worked here anyway.

The layer, in its default setting, reported no error for any access past a range: it checks the calls, not what a
shader does with them.

@details Deeper: the shader, the same program with the calls stopped, and the layer's other mode
The shader of cases 2 to 8, as the program has it. Invocation 0 also reads word 20 back after its write, into word 37
of the reads:

```
#version 450
layout(local_size_x = 32) in;
layout(set = 0, binding = 0) volatile buffer Data { uint v[]; } data;   // volatile: the read-back below is a real load
layout(set = 0, binding = 1) buffer Reads { uint v[]; } reads;
layout(set = 0, binding = 2) buffer Wide { uvec4 v[]; } wide;
void main()
{
    const uint i = gl_LocalInvocationID.x;
    reads.v[i] = data.v[i];
    if (i == 0u)
    {
        data.v[20] = 99u;
        reads.v[37] = data.v[20];   // read back, after the write, by the same invocation
        reads.v[32] = data.v.length();
        const uvec4 w = wide.v[1];
        reads.v[33] = w.x; reads.v[34] = w.y; reads.v[35] = w.z; reads.v[36] = w.w;
    }
}
```

The tests' messenger returns `VK_TRUE`, and then the layer stops each call it reports. `renders/stopping.out` is the
same program run that way. Case 5's `vkCreateDevice` returned -1000011001, which is `VK_ERROR_VALIDATION_FAILED`, and
there was no device at all:

@terminal renders/stopping.out 28-30

In the specification's section "Robust Buffer Access 2", a read past the range may also return a value the same
invocation wrote there. Layer 1.4.357 also has GPU-assisted validation, off by default; its list of settings names
"descriptors and buffer out of bounds validation when using descriptor indexing". It was not run here.
@end

## Step 3 · Measured: images out of bounds {background}

Images have a pair of features of their own. `robustImageAccess` (Vulkan 1.3): a read outside an image "will return
zero values, with (0,0,1) or (0,0,0) values inserted for missing G, B, or A components based on the format".
`robustImageAccess2` (`VK_EXT_robustness2`): the same, with (0,0,1) only. An image's format names the components of
each texel: `R32_UINT` has one, R, a 32-bit unsigned integer; `RGBA8_UNORM` has four, each a byte read as a number
from 0 to 1.

A 4 by 4 storage image cleared to 1s, read with `imageLoad` at (1, 1) inside, and at (4, 0) and (100, 100) outside, in
two formats:

@terminal renders/make.out 59-85

Inside, `RGBA8_UNORM` read 1 in each component, printed times 255. `R32_UINT` read 1 0 0 1: the format has one
component, and the missing G, B and A are filled in as 0, 0 and 1.
Outside, both formats read 0, the missing components filled in the same way: 0 0 0 0 for `RGBA8`, 0 0 0 1 for
`R32_UINT`. On this GPU that held with no robustness at all (case 9), where nothing promises it. With no image (case
12), every load read 0 0 0 0, alpha too.

## Step 4 · Measured: a descriptor with nothing in it {background}

One more word. A {{null descriptor|null descriptor|null descriptors|A descriptor written with VK_NULL_HANDLE in place of its buffer, image view or texel buffer view; with the nullDescriptor feature, its reads return 0 and its writes are dropped.}}
is a descriptor written with `VK_NULL_HANDLE`, no resource at all; the extension's third feature, `nullDescriptor`,
allows it. A bindless table ([Lesson 42](lesson:42)) can keep empty slots that way. Step 2's buffer again, its two
descriptors written with no buffer, offset 0 and `VK_WHOLE_SIZE`
(the rest of the buffer, from the offset):

@terminal renders/make.out 40-58

With the feature (case 7), every read was 0, `length()` was 0, and the layer reported nothing. There was no buffer for
the write to land in. The specification (1.4.357, `chapters/descriptorsets.adoc`): "Loads from a null descriptor return
zero values and stores and atomics to a null descriptor are discarded."

Without it (case 8), each of the two writes drew `VUID-VkDescriptorBufferInfo-buffer-02998`, "If the nullDescriptor
feature is not enabled, buffer must not be VK_NULL_HANDLE", and also `VUID-VkDescriptorBufferInfo-buffer-parameter`,
"If buffer is not VK_NULL_HANDLE, buffer must be a valid VkBuffer handle". With the calls let through, the shader read
the same zeros: it worked on this GPU, against the rules.

Then each kind of descriptor written with no resource, the layer checking `vkUpdateDescriptorSets`, the feature on and
then off:

@figure null_table

With the feature, a buffer must still be offset 0 and `VK_WHOLE_SIZE`: "If buffer is VK_NULL_HANDLE, offset must be
zero and range must be VK_WHOLE_SIZE" (02999). An input attachment can never be empty (07683). These are the rules'
words as layer 1.4.357 gives them (`renders/words.out`).

One more mistake, which Step 10 must be careful with: a write with no array of infos at all for its type. Here it is a
storage buffer, one descriptor, its `pBufferInfo` a null pointer:

@terminal renders/make.out 143-147

The layer reported `VUID-VkWriteDescriptorSet-descriptorType-00324`, whose words end "pBufferInfo must be a valid
pointer to an array of descriptorCount valid VkDescriptorBufferInfo structures". With the call let through, the program
crashed while it ran, with exception 0xC0000005: an access violation, a read through a pointer to memory the
program may not touch.

A null descriptor can be used, and reads as 0. Lesson 42's `PARTIALLY_BOUND` is another thing: it lets a slot go
unwritten only while no shader uses it (Lesson 42, Step 2).

@details Deeper: the runs behind the figure, case 8's dispatch, and the calls stopped
With the feature on, and off:

@terminal renders/make.out 86-142

Case 8's `vkCmdDispatch` also drew `VUID-vkCmdDispatch-None-08114` twice: a descriptor the bound pipeline uses must be
valid. Layer 1.4.357's words begin "Descriptors in each bound descriptor set, specified via vkCmdBindDescriptorSets,
must be valid if they are accessed as described by descriptor validity by the VkPipeline bound to the pipeline bind
point used by this command" (`renders/words.out` has them whole).

A null buffer at another offset or range drew no 02999 with the feature off: the layer gave it 02998 and
`buffer-parameter` only. The two QCOM types in 07683's words are Qualcomm's `VK_QCOM_image_processing`, not used here.

With the calls stopped, as under the tests (`renders/stopping.out`), case 8 had four errors: 02998 stopped each write,
so its second report never came, and 08114 stopped the dispatch. No shader ran: every word read back was still the
0xEE bytes the program had filled them with, 4008636142:

@terminal renders/stopping.out 44-53

And the write with no array of infos returned, stopped before anything read through the pointer:

@terminal renders/stopping.out 128-132
@end

## Step 5 · What the framework decides {background}

Four decisions, each from a step above.

- **Ask for what is wanted, nothing more** (Step 1). The plan holds what was asked for, what Vulkan requires with it
  (the next decision), and the extension only when one of its three features is.
- **`robustBufferAccess2` brings `robustBufferAccess`.** Step 2: Vulkan requires it, VUID 04000.
- **Refuse before the device is made.** A device asked for a feature it lacks is not made: "If any requested feature is
  not supported, vkCreateDevice must return VK_ERROR_FEATURE_NOT_PRESENT" (the specification, 1.4.357,
  `chapters/devsandqueues.adoc`; not measured here). The plan names every feature missing, so a program can ask for
  less in one go.
- **Know which bytes the check allows.** A {{bounds check|bounds check|bounds checks|The device's test of whether a shader's access is inside its descriptor's range, made for robustBufferAccess2.}}
  does not use the range exactly. `robustStorageBufferAccessSizeAlignment` is "the number of bytes that the range of a
  storage buffer descriptor is rounded up to when used for bounds-checking", "either 1 or 4"; the uniform one is "a
  power of two in the range [1, 256]". So bytes just past a range may still be read:

@figure rounding

And Step 4's rules become a check run before `vkUpdateDescriptorSets`, each problem ending with the VUID the layer
gives it.

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Descriptors/Robustness.cpp` (new) | what the device has; the plan and its structures; the bytes a check allows; empty descriptors | 7 to 10 |

The file starts as `frg/src/README.md` shows: the module's `Pch.hpp`, then its own header,
`Descriptors/Robustness.hpp`, and `Devices/Device.hpp` for the `DeviceBuilder` of Step 8. Its functions go inside the
module's namespace, `FRG::Descriptors`, with a `using namespace` line above it for each other module they use:
`FRG::Core` (for `Result` and `Error`) and `FRG::Devices` (for `DeviceBuilder`).

`Robustness.hpp` is given, with `RobustnessSupport`, `RobustnessRequest`, `RobustnessPlan`, `RobustnessChain` and
`NullBufferInfo`. Run `TestEngine.bat 78` from the `frg` folder before writing anything. All 15 tests wait:

@terminal sim/step-0.txt 4-37

# Part 3 · Build it

## Step 7 · What the device has {quick sim=7} `RobustnessSupport QueryRobustness(VkPhysicalDevice physical);`

`QueryRobustness` asks a GPU the questions of Step 2's first lines. `RobustnessSupport` is given: the four features
FRG plans with (`robustBufferAccess`, and the extension's `robustBufferAccess2`, `robustImageAccess2` and
`nullDescriptor`), `robustness2` for the extension itself, and the two alignments of Step 5. It starts with every
feature false and both alignments 1. Three things it is built from, each met before:

- **The device's extensions.** `vkEnumerateDeviceExtensionProperties` lists them in two calls, as Lesson 74's
  `QueryHeapBudgets` did ([Lesson 74](lesson:74#step-10), Step 10): once with a null array for the count, then with an
  array of that count to fill.
- **The `pNext` chain, for reading.** A Vulkan structure can carry another on its `pNext`
  ([Lesson 06](lesson:6#step-5), Step 5), each naming itself in its `sType`. One call of `vkGetPhysicalDeviceFeatures2`
  fills a `VkPhysicalDeviceFeatures2` (its `features` holds Vulkan 1.0's, `robustBufferAccess` among them) and a
  `VkPhysicalDeviceRobustness2FeaturesEXT` on its `pNext`. `vkGetPhysicalDeviceProperties2` does the same for
  a `VkPhysicalDeviceProperties2` and the extension's `VkPhysicalDeviceRobustness2PropertiesEXT`.
- **A `VkBool32`.** Each feature comes back as `VK_TRUE` or `VK_FALSE`; the support holds a `bool`.

With `device` an FRG device on the course's GPU:

```
RobustnessSupport s = QueryRobustness(device.PhysicalHandle());
                                                  // s.robustness2: true: the GPU lists VK_EXT_robustness2
bool all = s.robustBufferAccess && s.robustBufferAccess2 && s.robustImageAccess2 && s.nullDescriptor;
                                                  // all: true, as in Step 2's first lines
VkDeviceSize a = s.storageAlignment;              // a: 1, and s.uniformAlignment is 1 too
```

**The contract.** `robustness2` is true exactly when the device lists `VK_EXT_robustness2`, and `robustBufferAccess` is
Vulkan 1.0's feature, always asked. With the extension, the other three features and both alignments are the device's;
without it, they keep their defaults, and the extension's structures are never handed to Vulkan. Nothing can fail.

@byhand
Q: The extension's features structure is never put on the `pNext`. What is `all`, and what does the first test say?
A: `all` is false: nothing fills the structure, so its three features stay `VK_FALSE`. "The device's robustness is what Vulkan reports for it" fails, and the GPU test, told the device lacks them, is skipped, saying so (`renders/mutations.out`, "query: structure never chained").
Q: A version that reads `robustImageAccess2` from the structure's `robustBufferAccess2`. What is `s.robustImageAccess2` here?
A: true, the right answer by luck: the course's GPU has both. Every test passes ("query: image read as [[buffer]] (passes)"), so this is checked only by reading your code. The two alignments swapped pass the same way: both are 1 here.

**Also required.** The extension's structures go into the two calls only when the device has the extension, as the
header says. The course's GPU has it, so chaining them always passes every test here ("query: structures chained always
(passes)"), and so does leaving out the defaults for a device without it ("query: no early return (passes)"): both are
checked only by reading. Only a GPU without the extension could test them.

**Write** `QueryRobustness`, the first function of `Robustness.cpp`.

@details Need a reminder? Finding a name in a list of C strings
`std::strcmp(a, b)` (`<cstring>`) is 0 when two C strings are equal. An extension's name is a C string in
`VkExtensionProperties::extensionName`, and `VK_EXT_ROBUSTNESS_2_EXTENSION_NAME` is the name as a C string.
@end

@mine

@seen One passes now: "The device's robustness is what Vulkan reports for it". The GPU test waits for Step 8's
`PlanRobustness`, the other thirteen for Steps 8 to 10.

## Step 8 · The plan {think sim=8} `Core::Result<RobustnessPlan> PlanRobustness(const RobustnessSupport& support, const RobustnessRequest& request);   void ApplyRobustness(Devices::DeviceBuilder& builder, const RobustnessPlan& plan, RobustnessChain& chain);`

Two functions that turn Step 5's first three decisions into a device. `PlanRobustness` takes a `RobustnessRequest`
(what the program wants: `bufferAccess`, `bufferAccess2`, `imageAccess2`, `nullDescriptor`) and a support, and gives a
`RobustnessPlan`: each feature the device must be made with, and `needsRobustness2`, whether it needs the extension.
`ApplyRobustness` hands the plan to a `DeviceBuilder` before the device is built. What each is built from:

- **A failure with its reason.** `Result<T>` holds either a value or an `Error` ([Lesson 10](lesson:10#step-1), Step
  1), and an `Error` carries a code a program can branch on. A plan the device cannot meet gets `FeatureUnsupported`.
- **The builder's two calls.** `AddExtensionStruct` adds a structure of the caller's to the device's creation;
  `AddRequiredExtension` names an extension the device must have, or not be made. `Desc()` shows what the builder holds:
  `extensionStructs` and `requiredExtensions`. `AddExtensionStruct` stops the program with a `FRG_ASSERT` for a null
  structure, the same structure twice, or a second structure of a type Vulkan allows once (the checks of
  `AppendExtensionStruct`, [Lesson 06](lesson:6#step-14), Step 14).
- **Vulkan 1.0's features in one structure.** The device's `Create` merges a `VkPhysicalDeviceFeatures2` of the
  caller's into its own Vulkan 1.0 features ([Lesson 23](lesson:23#step-10), Step 10). So `robustBufferAccess` goes in
  the chain's `core`, and the extension's three in its `robustness2`.

`RobustnessChain` is given: the two structures, `core` and `robustness2`. The builder keeps only their addresses until
`Build`, so they must outlive `ApplyRobustness`; that is why they are the caller's, and why the chain cannot be copied.
With `s` Step 7's support, everything:

```
RobustnessRequest request;
request.bufferAccess2 = true;                     // request: robustBufferAccess2, nothing else
Result<RobustnessPlan> plan = PlanRobustness(s, request);
                                                  // plan: a value: robustBufferAccess and robustBufferAccess2 true,
                                                  //   robustImageAccess2 and nullDescriptor false, needsRobustness2 true
DeviceBuilder builder;
RobustnessChain chain;
ApplyRobustness(builder, *plan, chain);           // builder.Desc().extensionStructs: &chain.core, then &chain.robustness2
                                                  // chain.core.features.robustBufferAccess: VK_TRUE
                                                  // chain.robustness2: robustBufferAccess2 VK_TRUE, the other two VK_FALSE
                                                  // builder.Desc().requiredExtensions: "VK_EXT_robustness2"
```

**The contract.** `PlanRobustness` plans each feature as asked, `robustBufferAccess` for `bufferAccess2` too, and the
extension for any of its three; a planned feature the support lacks is `FeatureUnsupported`, "the device lacks " and
every lacking name, joined by ", ", in the plan's order: `robustBufferAccess`, `robustBufferAccess2`,
`robustImageAccess2`, `nullDescriptor`. `ApplyRobustness` gives `chain.core`, with its feature on, only
for `robustBufferAccess`; then, only with `needsRobustness2`, `chain.robustness2` with its three features as planned,
and the extension as required; nothing else.

Further cases:

| Support | Request | `PlanRobustness` gives | `ApplyRobustness` gives the builder |
|---|---|---|---|
| everything | nothing | a plan of nothing, `needsRobustness2` false | nothing |
| everything | `bufferAccess` | `robustBufferAccess` only, `needsRobustness2` false | `&chain.core` |
| everything | `nullDescriptor` | `nullDescriptor` and `needsRobustness2`, no `robustBufferAccess` | `&chain.robustness2`, its `nullDescriptor` `VK_TRUE`; the extension |
| everything | `imageAccess2` | `robustImageAccess2` and `needsRobustness2`, no `robustBufferAccess` | `&chain.robustness2`, its `robustImageAccess2` `VK_TRUE`; the extension |
| only `robustBufferAccess` | `bufferAccess2` and `nullDescriptor` | `FeatureUnsupported`: "the device lacks robustBufferAccess2, nullDescriptor" | |
| nothing | `bufferAccess` | `FeatureUnsupported`: "the device lacks robustBufferAccess" | |

The third and fourth rows have no `robustBufferAccess`: only `bufferAccess2` brings it. Null descriptors do not need it
either: "Accesses to null descriptors have well-defined behavior, and do not rely on robustness" (the extension's page).

@byhand
Q: A version that plans `robustBufferAccess` for `bufferAccess` only. What does the trace's plan hold, and what would the layer say when the device is made?
A: `robustBufferAccess2` without `robustBufferAccess`. The layer reports VUID 04000 in `vkCreateDevice` (Step 2, case 5). "robustBufferAccess2 brings robustBufferAccess with it" fails ("plan: 2 without 1").
Q: A version whose refusal names only the first feature lacking. What is the fifth row's detail?
A: "the device lacks robustBufferAccess2". "A feature the device lacks is refused, every one named" compares the whole detail, and fails.
Q: A version that copies `chain.robustness2` into a local structure and gives the local's address. What is the second pointer the builder holds?
A: Not `&chain.robustness2`: the address of a local that is gone once `ApplyRobustness` returns. "A plan is chained into the builder only as far as it goes" compares the pointers, and fails ("apply: a local structure").
Q: A device with `robustBufferAccess2` but not `robustBufferAccess`, asked for `bufferAccess2`. What does a version that checks `request.bufferAccess` in place of the plan's `robustBufferAccess` give?
A: A plan, where yours refuses with "the device lacks robustBufferAccess": the device must have everything it is made with. No test has such a device, so every test passes ("plan: request checked, not the plan (passes)"): checked only by reading.

**Also required.** `chain.core` is given before `chain.robustness2`, and no structure twice. The tests record a
`FRG_ASSERT` while they apply a plan, so `chain.core` given twice fails a test instead of ending the run.

**Write** `PlanRobustness` and `ApplyRobustness`.

@details Need a reminder? A lambda that captures by [[reference]]
`auto add = [&](int x) { total += x; };` makes a small function inside another. `[&]` lets it use the surrounding
function's variables by [[reference]], so `add(2)` changes the `total` outside it.
@end

@nudge
Four features, each asked the same question: planned, and supported? What is the one line you would write four times?

@nudge
Which structure belongs to which feature: `robustBufferAccess` came with Vulkan 1.0, the other three with the extension.

@mine

@seen Six pass now: Step 7's, and the five of the plan and the chain. The GPU test needs Step 10 too.

## Step 9 · The bytes a check allows {quick sim=9} `VkDeviceSize RobustRangeBytes(VkDeviceSize bufferBytes, VkDeviceSize offset, VkDeviceSize range, VkDeviceSize alignment) noexcept;`

`RobustRangeBytes` is Step 5's figure as a number: how many bytes, from a descriptor's offset, the bounds check lets a
shader reach. A range of `VK_WHOLE_SIZE` is the rest of the buffer from the offset. One more thing to know:
`VK_WHOLE_SIZE` is the largest 64-bit number, so adding anything to it wraps round to a small one.

```
VkDeviceSize a = RobustRangeBytes(128u, 0u, 18u, 4u);             // a: 20: 18 rounded up to a multiple of 4
VkDeviceSize b = RobustRangeBytes(128u, 0u, 18u, 1u);             // b: 18: an alignment of 1, the course's GPU
VkDeviceSize c = RobustRangeBytes(128u, 16u, VK_WHOLE_SIZE, 4u);  // c: 112: the rest of 128 bytes from byte 16
```

**The contract.** The range in bytes (`bufferBytes - offset` for `VK_WHOLE_SIZE`), rounded up to a multiple of
`alignment`; a multiple, and 0, stay as they are. The header's precondition is the caller's: the alignment is a power
of two, and the offset at most the buffer's size. Nothing can fail.

Further cases: 16 at 4 is 16, already a multiple; 1 at 256 is 256; 0 at 4 is 0; the whole of a 130-byte buffer at 4 is
132; and the whole of a 128-byte buffer from byte 128 is 0.

@byhand
Q: What does `RobustRangeBytes` give for a range of 18 bytes at an alignment of 8, and for 24 at 8?
A: 24 both times: 18 goes up to the next multiple of 8, and 24, a multiple already, stays.
Q: A version that rounds the range without turning `VK_WHOLE_SIZE` into bytes first. What is `c`?
A: 0: `VK_WHOLE_SIZE` is the largest 64-bit number, so the next multiple of 4 above it is one past the largest, which wraps round to 0. "VK_WHOLE_SIZE is the rest of the buffer from the offset" fails.
Q: A version that takes `VK_WHOLE_SIZE` as the whole buffer, `bufferBytes`. What is `c`?
A: 128, 16 bytes past the buffer's end. The same test fails ("range: whole is the buffer").

**Write** `RobustRangeBytes`, `noexcept` as the header declares it.

@details Need a reminder? Bits: AND, NOT
`x & m` keeps the bits that are 1 in both. `~m` turns every bit of `m` over. So `x & ~m` is `x` with the bits of `m`
cleared: `13 & ~4` is 1101 with its 100 cleared, 1001, which is 9.
@end

@mine

@seen Eight pass now. The seven of `ValidateNullDescriptors`, the GPU test among them, wait for Step 10.

## Step 10 · Empty slots {think sim=10} `std::vector<std::string> ValidateNullDescriptors(std::span<const VkWriteDescriptorSet> writes, bool nullDescriptorEnabled);`

`ValidateNullDescriptors` is Step 4's rules as a check, run on descriptor writes before they reach
`vkUpdateDescriptorSets`. It lists what is wrong with the descriptors written with `VK_NULL_HANDLE`, on a device whose
`nullDescriptor` feature is on or off.

A `VkWriteDescriptorSet` ([Lesson 31](lesson:31#step-1), Step 1) writes `descriptorCount` descriptors of one
`descriptorType`, and the type says which of three arrays holds their infos: `pBufferInfo` for buffers, `pImageInfo`
for images (each info's `imageView`), `pTexelBufferView` for texel buffers. `NullBufferInfo()`, in the header, is a
buffer info with no buffer, offset 0 and `VK_WHOLE_SIZE`. One write of two storage buffers, neither with a buffer:

```
VkDescriptorBufferInfo infos[2] = {NullBufferInfo(), {VK_NULL_HANDLE, 0u, 64u}};
VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
write.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
write.descriptorCount = 2u;
write.pBufferInfo = infos;                        // write: two storage buffers, element 1 with a range of 64
std::vector<std::string> on = ValidateNullDescriptors(std::span(&write, 1u), true);
                                                  // on: 1 problem, "write 0, element 1: " ... "not 0 and 64"
                                                  //   ... "(VUID-VkDescriptorBufferInfo-buffer-02999)"
std::vector<std::string> off = ValidateNullDescriptors(std::span(&write, 1u), false);
                                                  // off: 3 problems: element 0's 02998, element 1's 02998,
                                                  //   then element 1's 02999
```

**The contract.** For each write, then each element, counted from 0: a problem per broken rule, beginning `"write W,
element E: "` and ending with the rule's VUID in brackets; the words between are yours. A buffer's 02999 names its
offset and range, `"not OFFSET and RANGE"`, with `VK_WHOLE_SIZE` written as that word. An empty list means nothing is
wrong.

Further cases, one element each:

| The element | Feature off | Feature on |
|---|---|---|
| a uniform or storage buffer, dynamic or not: `NullBufferInfo()` | 02998 | nothing |
| the same, its buffer `VK_NULL_HANDLE` at offset 16, `VK_WHOLE_SIZE` | 02998, then 02999 "not 16 and VK_WHOLE_SIZE" | 02999 |
| a combined image sampler, a sampled or a storage image: `imageView` `VK_NULL_HANDLE` | `VUID-VkWriteDescriptorSet-descriptorType-02997` | nothing |
| an input attachment: `imageView` `VK_NULL_HANDLE` | `VUID-VkWriteDescriptorSet-descriptorType-07683` | 07683 |
| a uniform or storage texel buffer: its [[view]] `VK_NULL_HANDLE` | `VUID-VkWriteDescriptorSet-descriptorType-02995` | nothing |
| any of these with a real resource, not `VK_NULL_HANDLE` | nothing | nothing |
| a sampler | nothing | nothing |
| a write whose array for its type is a null pointer | nothing | nothing |

Two choices against the layer of Step 4. The check leaves out `buffer-parameter`: its words are about a buffer that is
not `VK_NULL_HANDLE`, and 02998 is the rule for one that is. And the second row names 02999 with the feature off, where
the layer gave none: both rules are broken. A real resource is the layer's business: it checks a real buffer's offset
and range against the buffer, which this function cannot see.

@byhand
Q: The trace's write, its first info changed to `{VK_NULL_HANDLE, 16u, VK_WHOLE_SIZE}`, the feature on. What comes back?
A: Two problems, each ending 02999: element 0's, "not 16 and VK_WHOLE_SIZE", then element 1's, "not 0 and 64".
Q: A version that looks only at element 0 of each write. What is `off`?
A: One problem, element 0's 02998. "A null buffer without the feature is reported" expects `"write 1, element 1: "` first, and fails ("null: only element 0").
Q: A version that reads `pBufferInfo[e]` without asking whether `pBufferInfo` is null, given a write whose `pBufferInfo` is null. What does `TestEngine.bat 78` show?
A: A read through the null pointer, as in Step 4's last measurement, now inside your own check. The run stops at "A write with no array of infos for its type is not looked at", shown as `CRASHED` with `SIGSEGV - Segmentation violation signal`, which is how the test framework names an access violation (exception 0xC0000005). The test after it never runs: "13 of 15 passing.   1 not run: the run stopped at the crash." (`renders/keep_infos_null.txt`, "null: buffer infos not checked for null").

**Also required.** No test writes a plain uniform buffer with no buffer, or an input attachment with no array of
infos: leaving out that type, or that pointer's check, passes every test ("null: uniform not looked at (passes)", "null:
input attachment infos not checked for null (passes)"). Both are checked only by reading.

**Write** `ValidateNullDescriptors`.

@details Need a reminder? A switch whose cases fall through
`switch (x) { case 1: case 2: f(); break; case 3: g(); break; default: break; }` calls `f` for 1 and for 2: a `case`
label with nothing after it falls through to the next one. `break` leaves the `switch`.
@end

@details Need a reminder? std::span and std::to_string
`std::span<const T>` is a [[view]] of an array: a pointer and a count.
`std::span(&x, 1u)` is a [[view]] of the one object `x`.
`std::to_string(7u)` is the text "7".
@end

@nudge
The type picks the array, and the array may be null. What must you ask before you read element E of it?

@nudge
With the feature off, a null buffer at offset 16 breaks two rules. Is your 02999 check inside the "feature off" branch?

@mine

@seen All 15. The GPU test runs Steps 7, 8 and 10 together on the course's GPU: it needs `robustBufferAccess2` and
`nullDescriptor`, and is skipped, saying so, on a GPU without them.

# Run the tests

## Step 11 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 78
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

**Done when** all 15 pass, and `TestEngine.bat 78 upto` passes too. The first and the last need a GPU. The last
checks that a write past the range is dropped, which the course's GPU does without robustness too (Step 2): there, the
reads past the range are what tell whether the plan was applied. Both alignments are 1 on the course's GPU, and no GPU
with 4 was here, so Step 9's rounding was not seen on a GPU.

@details Deeper: how the tests themselves were tested
50 wrong versions of the [[reference]] engine's code for this lesson, each one mistake against a rule of Steps 7 to
10, were run through `TestEngine.bat 78` (`renders/mutations.py`, `renders/mutations.out`). 43 fail at least one
test. Two of them stop the run: the null check of a write's array of infos left out, for buffers or for images
(Step 10's last By-hand question). Three of the changes to `QueryRobustness` show
"13 of 14 passing": the first test fails, and the GPU test, told that the device lacks the features, is skipped.
The 7 marked "(passes)" pass all 15, and each breaks a rule the steps call "checked only by reading": four in Step
7 (`robustImageAccess2` read from `robustBufferAccess2`'s field, the alignments swapped, the extension's
structures chained always, no early return), one in Step 8 (the refusal checked against the request), and two in
Step 10 (an input attachment's array of infos not checked, a plain uniform buffer not looked at). The kept run's
INFO lines name `Reference.cpp`, the file the reference engine's code was in; a log line names the file and line
that wrote it, so in your own run they name your own files.
@end

@box At work
Robustness is a safety net, not a fix: with it on, a bad index reads zeros instead of whatever lies past the range,
and the bad index is still there. An engine can turn it on where indices come from data it does not control, such as
content made by players or loaded from disk, and leave it off where it costs and the indices are its own. Null
descriptors let a bindless table keep slots that are empty on purpose, which read as 0, instead of filling each one
with a placeholder texture.
@end

# Where this shows up next

- [Lesson 79](lesson:79) is external memory and semaphores.
