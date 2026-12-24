lesson: 6
title: Device selection and feature chaining
emoji: 🔍
kind: Engine
time: about three hours, in two sittings: the warm-up first, then Steps 1 to 11, then the rest. Step 11 is a good place to stop.
shape: 4

# Warm-up

Two fixits, from Lessons 03 and 04, each about ten minutes. Both are other people's shaders.

@fixit 03a

@fixit 04a

# Before you start

@outcome
How FRG chooses a GPU: each judged against what the program needs, each refusal with its reason, the best chosen
the same way every run. Around it: a type for a set of bits, the `pNext` chain, the device builder, and the feature
set in which an app says once what it needs. Lesson 10 asks a real GPU, and creates the device.

**Time:** about three hours, in two sittings: the warm-up first, then Steps 1 to 11, then the rest. Step 11 is a good
place to stop.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One machine, several GPUs {background}

Many machines have more than one GPU. A laptop with a graphics card of its own usually has a second, smaller GPU built
into its processor, which saves battery. A machine can also have a GPU made of software. Mesa (a set of open-source
drivers) has one, lavapipe (Lesson 02): Vulkan run on the CPU, which names itself `llvmpipe (LLVM 21.1.7, 256 bits)`.
It is the device this course's own checks run on, on Windows 11.

Vulkan calls each GPU it lists a *physical device*, and hands you a `VkPhysicalDevice` for it: a handle, Lesson 01's
ticket. The program chooses one, and Lesson 10 makes a *device* from it (`VkDevice`): Vulkan's object for the GPU in
use, which almost every later call takes.

The obvious code takes the first GPU in the list:

```
uint32_t count = 1;
VkPhysicalDevice gpu;
vkEnumeratePhysicalDevices(instance, &count, &gpu);   // whichever comes first
```

On your machine that may be the fast one. On a colleague's laptop it may be the small one, and the program runs
slowly, or fails because that GPU lacks something you assumed every GPU has. And when a program does check, and finds
nothing it can use, it often prints only "no suitable GPU found". Your colleague has two GPUs, and nobody knows why
either was turned down.

So FRG judges every GPU, and keeps the reason for each refusal. It judges a plain description of a GPU, a
`DeviceDescription`, not the `VkPhysicalDevice` itself. Lesson 10 fills the description from Vulkan; the tests fill it
by hand. That is how a test checks "a GPU without ballot is refused" on a machine that has no such GPU.

## Step 2 · The question is asked of a queue family {background}

A GPU takes its work from *queues*. The program hands a queue a list of commands, and the GPU runs them in order.
(Lesson 15 records the first list and hands it to a queue.)

A GPU's queues come in {{queue families|queue-family|queue family,queue families,family,families|A group of a GPU's queues that can all do the same kinds of work (graphics, compute, transfer, presenting to a window).}}:
groups whose queues can all do the same kinds of work. Each family says whether it can draw (graphics), compute, copy
(transfer) and show pictures in the program's window (present), and how many queues it has. FRG needs one family
that can draw and, for a program with a window, present:

@figure families

So the question is one combined question, asked of each family in turn. Two separate questions, asked of the whole
GPU, approve the GPU in the figure and then use family 0, which cannot present. On most GPUs family 0 does
everything, so that bug passes on the machine you wrote it on.

## Step 3 · Judge first, then rank {background}

Choosing a GPU is two jobs, in this order. Three GPUs, for example:

| GPU | 1. Judge: does it have everything required? | 2. Rank the ones left |
|---|---|---|
| a graphics card, Vulkan 1.1, 48 GiB | no: "Vulkan 1.1, below the 1.3 required" | not ranked |
| built into the processor, Vulkan 1.3, 8 GiB | yes | first |
| llvmpipe, on the CPU, Vulkan 1.3, 8 GiB | yes | second |

Ranking puts a graphics card of its own (*discrete*) before one built into the processor (*integrated*), and that
before a CPU. More memory breaks a tie between two of the same type.

Only what passed is ranked. A score for a GPU that cannot run the program means nothing, and an unusable GPU must
never win on points. The answer for one GPU is a `DeviceVerdict`: suitable or not; if not, the reason; if so, a score
and the queue family to use. A reason, and not just "no", because there are several ways to fail and the person
reading the error needs to know which.

## Step 4 · A set of bits deserves a type {background}

One requirement is a set of *subgroup operations*. A subgroup (Lesson 02, Step 5) is the group of lanes, the GPU's
arithmetic units that share one instruction stream, which run together. Its operations let those lanes share values:
a vote, a ballot, a sum across the group (Lesson 19 uses them). Vulkan reports a GPU's operations as one `uint32_t`,
one bit for each:

| Bit | Value | Operation (`SubgroupOp::`) |
|---|---|---|
| 0 | 1 | `Basic` |
| 1 | 2 | `Vote` |
| 2 | 4 | `Arithmetic` |
| 3 | 8 | `Ballot` |
| 4 to 7 | 16 to 128 | `Shuffle`, `ShuffleRelative`, `Clustered`, `Quad` |

So a GPU with Basic, Vote and Ballot reports 1 + 2 + 8 = 11.

A plain integer is the trouble: a count fits in it as well, and so do another enum's bits. The compiler cannot tell
them apart, so passing the wrong one compiles. The template `Flags`, in `Core/Flags.hpp`, wraps the bits in a type:
`Flags<SubgroupOp>`, which `Devices/PhysicalDevice.hpp` calls `SubgroupOps`. It is built from `SubgroupOp` values, or
from a raw mask only through the named `FromMask` (Step 8). `SubgroupOps s = 3u;` does not compile, and neither does
`SubgroupOps s = VK_SUBGROUP_FEATURE_BALLOT_BIT;`.

Two questions about two sets are easily swapped, and the difference decides whether a GPU is refused. Does this set
hold *every* bit of that one (`Contains`), or *at least one* (`Intersects`)? Step 8 writes both.

@details Need a reminder? Bits, masks and the bit operators
`0b1011` is 11 written in binary: bits 3, 1 and 0 set. `1u << 3` is 8, a 1 [[moved]] three bits left. `a & b` keeps the
bits set in both, `a | b` the bits set in either: `0b1011 & 0b1100` is `0b1000`, `0b1011 | 0b1100` is `0b1111`.
@end

## Step 5 · The pNext chain {background}

Vulkan adds abilities without changing its old structures. A new ability comes with a new structure, linked onto an
old one through its `pNext` pointer. Lesson 05, Step 20 met this: `InstanceBuilder::AddExtensionStruct` keeps
structures of yours, and Lesson 10 links them onto the instance's *create-info*, the structure `vkCreateInstance`
takes, saying what to make. A device is made the same way:

@figure chain

Every such structure begins with the same two members. `sType` is a number that says which structure it is, so the
driver knows how to read the rest. `pNext`, 8 bytes further on, points at the next structure, or is null. One short
chain, followed through:

| The driver reads | its `sType` | so it is | its `pNext` |
|---|---|---|---|
| the `VkDeviceCreateInfo` | 3 | the device's create-info | the 1.2 structure |
| that structure | 51 | `VkPhysicalDeviceVulkan12Features` | the 1.3 structure |
| that structure | 53 | `VkPhysicalDeviceVulkan13Features` | null: the end |

Three things can go wrong with a chain, from mild to worst:

| Fault | What happens |
|---|---|
| a structure never linked | the feature it asks for stays off; using it anyway breaks the specification's rules |
| a type twice | most types are allowed once in a chain; what a driver does with a second is not defined |
| a loop | every type in it comes round again, which breaks the rule of the row above, and a reader that follows the pointers never reaches a null |

FRG's `FeatureChain` (Step 12) is built to rule out the last two. The first, a structure never added, no code can
catch for you.

A separate question: does the GPU's Vulkan version know a structure at all? `VkPhysicalDeviceVulkan13Features` means
nothing to a Vulkan 1.2 driver. Step 13's three gates answer it.

## Step 6 · The device builder, and what an app asks for {background}

The device is asked for *device extensions*. An extension (Lesson 05, Step 3) is an optional piece of Vulkan, named
by a string, that a program must ask for by name before using it. Lesson 05's were the instance's, such as
`VK_EXT_debug_utils`; a device has its own, such as `VK_KHR_swapchain`, which shows pictures in a window (Lesson 36).

The program describes the device it wants with a builder, as Lesson 05's `InstanceBuilder` describes the instance:

```
auto device = DeviceBuilder()
    .AddRequiredExtension(VK_KHR_SWAPCHAIN_EXTENSION_NAME)
    .AddExtensionStruct(&rayQueryFeatures)        // a feature the framework has no setter for
    .Build(instance);                             // Lesson 10
```

`DeviceBuilder` fills two things at once:

| Half | What it is | Who reads it |
|---|---|---|
| `DeviceDesc` | what the device will turn on | creation (Lesson 10) |
| `DeviceRequirements` | what a GPU must have to be chosen | selection: Steps 10 and 11 |

A required extension goes into both, so selection and creation can never disagree. `Build`, in Lesson 10, describes
every GPU, picks the best with this lesson's functions, and, if none qualifies, fails with every GPU and what it
lacked.

The builder has a setter for a handful of features, and Vulkan has hundreds. So an app says what it needs in a
`DeviceFeatureSet` instead (Steps 16 and 17):

- a queue that can draw, or compute too
- the extensions it must have, and those it would like
- any feature

**A feature is two numbers.** Vulkan turns a feature on when it is handed a structure of the right type with that one
member set to `VK_TRUE`. So a feature is the structure's type, and where its member starts, counted in bytes from the
structure's start: its *offset*. An app names a feature by its member, `&VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader`,
and the set turns that into the two numbers:

@figure feature

Vulkan 1.0's features are the exception: their structure, `VkPhysicalDeviceFeatures`, has no `sType`, and travels
16 bytes into a `VkPhysicalDeviceFeatures2`. So their type is that structure's, and 16 is added to the offset. From
this lesson's tests, with the two numbers each request becomes:

```
DeviceFeatureSet set;                                               // no feature asked yet
set.Require(&VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader)     // features: meshShader, required
   .Require(&VkPhysicalDeviceFeatures::samplerAnisotropy)           //         + samplerAnisotropy, required
   .Optional(&VkPhysicalDeviceVulkan12Features::shaderFloat16);     //         + shaderFloat16, optional
```

| Request | Type (`VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_...`) | Offset |
|---|---|---|
| `meshShader` | `MESH_SHADER_FEATURES_EXT` | 20 |
| `samplerAnisotropy` | `FEATURES_2` | 92: 16, plus 76 inside `VkPhysicalDeviceFeatures` |
| `shaderFloat16` | `VULKAN_1_2_FEATURES` | 44 |

@details Need a reminder? A pointer to a member
`&VkPhysicalDeviceVulkan12Features::shaderFloat16` names a member of the structure, not of any one object: "the
`shaderFloat16` of a `VkPhysicalDeviceVulkan12Features`". The feature set's header finds its offset from it.
@end

This lesson writes the asking, the names a person reads, and the structures that turn the features on; none of it
needs a GPU. [Lesson 10](lesson:10) adds the two calls that do: one asks a GPU what it lacks of the set, and one fills
a `DeviceBuilder` from it. [Lesson 37](lesson:37)'s framework takes a feature set when an app creates its device.

@details Deeper: how many features, and the structures not to chain yourself
The headers this course is checked with (1.4.357) list 267 structures of features, with 633 feature members in them,
counted over `kFeatureStructs`, the given table of feature structures. The members have 534 different names: a feature
that a Vulkan version took in appears both in its own structure and in that version's.

One kind of structure is not for `AddExtensionStruct`: one whose features a Vulkan version later took in, such as
`VkPhysicalDeviceMaintenance4Features` (taken into Vulkan 1.3). On a Vulkan 1.3 device FRG chains its own
`VkPhysicalDeviceVulkan13Features` whenever dynamic rendering, synchronization2 or demote to helper invocation is on.
All three are on by default. The third is what a shader's `discard` needs once glslang 15.4 and later compile it to a
demote (Lesson 10, Step 30). And Vulkan forbids both structures in one chain. Measured with plain Vulkan, validation
layer 1.4.357 and lavapipe, through a messenger that returns `VK_FALSE` as FRG's own does (Lesson 10 teaches both):
the layer reports `VUID-VkDeviceCreateInfo-pNext-06532`. The call goes on and makes the device (`renders/make.out`,
which records the layer's version). Ask through a `VkPhysicalDeviceVulkan13Features` of your own instead, with
`maintenance4` set: Lesson 10 merges it into the framework's.
@end

# Part 2 · Where the code goes

## Step 7 · Five files {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/include/Core/Flags.hpp` | the eleven template bodies, below `// YOUR IMPLEMENTATION GOES HERE.` | 8, 9 |
| `frg/src/Devices/PhysicalDevice.cpp` (new) | `ScoreDevice`, `SelectBestDevice`, `DescribeRejections` | 10, 11 |
| `frg/src/Devices/FeatureChain.cpp` (new) | `FeatureChain`, the three version gates, `AppendExtensionStruct`, `LinkExtensionStructs` | 12, 13, 14 |
| `frg/src/Devices/Device.cpp` (new) | the `DeviceBuilder` setters | 15 |
| `frg/src/Devices/DeviceFeatureSet.cpp` (new) | the `DeviceFeatureSet` asking functions, `NameOf`, `MakeStructures`, and `FeatureStructures`' `Find` and `Pointers` | 16, 17 |

`Flags`' bodies go in the header because they are templates (Lesson 01, Step 4). Each `.cpp` starts as
[Lesson 05, Step 7](lesson:5#step-7) showed: `#include "Pch.hpp"`, then its own header and the others whose names it
uses, and its definitions inside `namespace FRG::Devices { ... }`. A file that calls `AssertionFailed` or
`MayRepeatInChain`, from the Core module, also needs `using namespace FRG::Core;` above that namespace.

Run `TestEngine.bat 6` before writing anything. One test passes already: it only reads the builder's defaults, which
the header gives. Of the 41 others, 18 wait first for `Flags`. They are its own six tests, and the twelve
device-selection tests, which build every GPU's set of operations with `|` (Step 9):

@terminal sim/step-0.txt 4-9

and, after all of them, the count and the checklist of the 52 functions, grouped by file. It begins:

@terminal sim/step-0.txt 90-99

Until {os|Step 8, MSVC 19.51 (Visual Studio 2026) also warns `no definition for inline function` (warning C4506) about `FromMask`|Step 9, GCC 16.2 also warns `inline function ... used but never defined` about `Flags`' functions you have not written yet} (`renders/make.out`). TestEngine leaves that warning out of what it prints, since the checklist already
names the function; it is in `frg/build/build.log`.

# Part 3 · Build it

## Step 8 · Flags: the questions {think sim=8} `static constexpr Flags FromMask(MaskType mask) noexcept;   constexpr bool Empty() const noexcept;   constexpr bool Contains(Flags other) const noexcept;   constexpr bool Intersects(Flags other) const noexcept;`

Step 10 asks these questions of every GPU. A `Flags` is one integer, its private `mask_` (Step 4), so each body is a
little arithmetic on it, and none can fail.

Read each comment as what is true once its line has finished, as in Lesson 01:

```
SubgroupOps has = SubgroupOps::FromMask(0b1011);    // has:  Ballot, Vote, Basic       (mask 11)
SubgroupOps want = SubgroupOps::FromMask(0b1100);   // want: Ballot, Arithmetic        (mask 12)
bool all = has.Contains(want);                      // false: Arithmetic is missing
bool any = has.Intersects(want);                    // true: Ballot is in both
bool none = SubgroupOps{}.Empty();                  // true: a new set has no bits
```

@figure bits

**The contract.** `FromMask` holds exactly the mask's bits, and `Empty` is true when no bit is set. `Contains(other)`
is true when every bit of `other` is set here, more being fine; `Intersects(other)`, when at least one is.

Further cases:

| The call | The answer |
|---|---|
| `has.Contains(has)` | true: a set contains itself |
| `SubgroupOps{SubgroupOp::Basic}.Intersects(SubgroupOps{SubgroupOp::Arithmetic})` | false: no bit in both |
| `SubgroupOps::FromMask(0).Empty()` | true |
| `SubgroupOps{SubgroupOp::Ballot}.Empty()` | false: one bit is set |

@byhand
Q: `has.Contains(SubgroupOps::FromMask(0b0011))`: is every bit of Basic and Vote in `has`? And for a version of `Contains` that asks whether the two masks are equal?
A: True. The equal-masks version says false: it refuses a GPU because it offers more than was asked.
Q: A version of `Contains` that answers "at least one". In the trace, what is `all`?
A: True, where it should be false: a GPU without Arithmetic would be taken.
Q: `has.Contains(SubgroupOps{})` and `has.Intersects(SubgroupOps{})`: nothing asked for. What is each?
A: `Contains` is true: every bit of nothing is there. `Intersects` is false: there is no bit to share. The first is forced by the tests. The requirements most device tests use as they are (made by the tests' own helper, `Test06Device.cpp` lines 38 to 45) ask for no subgroup operation. Those tests expect a suitable GPU, so a `Contains` that said false there would refuse every GPU. No test asks the second; it follows from the contract.

**Also required.** Each definition outside the class has the shape Lesson 01, Step 4 showed: the line
`template <typename EnumT>`, then the class named as `Flags<EnumT>::`. `constexpr` and `noexcept` are written again.
`FromMask`'s return type, before the `::`, is written `Flags<EnumT>` (Lesson 01, Step 10). `static` is not written
again: MSVC 19.51 stops with `error C2724: ... 'static' should not be used on member functions defined at file
scope`.

**Write** `FromMask`, `Empty`, `Contains` and `Intersects`.

@details Need a reminder? A member may touch the private parts of any object of its class
`FromMask` is a member of `Flags`, so it may set the `mask_` of a `Flags` it makes, though `mask_` is private. Lesson
05's `ApiVersion::FromPacked` did the same ([Lesson 05, Step 8](lesson:5#step-8)).
@end

@nudge
`FromMask` has no object to start from. Which `Flags` can it make, and what does that one's mask start as?

@nudge
Look at the figure's third row. Which operator makes it from the two masks?

@nudge
For `Contains`, compare the third row with which other row? For `Intersects`, what must the third row not be?

@mine

@seen One more passes: `Empty`. The tests of `Contains`, `Intersects` and the round trip build their values with `|`, so they wait for Step 9's operators, and the runner names the one each is waiting for.

## Step 9 · Flags: combining {quick sim=9} `operator|=, operator&=, and the five operator| and operator& that take sets and single bits`

Seven operators that make sets. Every device test builds its GPU's operations with them:
`SubgroupOp::Basic | SubgroupOp::Vote` is the header's own operator for two bits (in `Devices/PhysicalDevice.hpp`), and
it wraps each bit in a set and calls your two-set `|`.

```
SubgroupOps ops{SubgroupOp::Basic};                  // ops:  Basic                 (mask 1)
ops |= SubgroupOp::Ballot;                           // ops:  Ballot, Basic         (mask 9)
SubgroupOps more = ops | SubgroupOp::Vote;           // more: Ballot, Vote, Basic   (mask 11); ops is still 9
SubgroupOps same = SubgroupOp::Vote | ops;           // the bit on the left: mask 11 as well
SubgroupOps both = ops & SubgroupOps::FromMask(0b1100);   // both: Ballot           (mask 8)
SubgroupOps one = ops & SubgroupOp::Ballot;          // one:  Ballot                (mask 8)
ops &= SubgroupOp::Basic;                            // ops:  Basic                 (mask 1)
```

**The contract.** `|=` and `&=` change this set to the bits in either, or in both, and return it; the free `|` and
`&` return a new set. The mixed ones (set `|` bit, bit `|` set, set `&` bit) treat the bit as a one-bit set.

Why the mixed ones? `|=` is a member, so the bit converts to a set through `Flags`' one-bit constructor. The free
operators are templates, and a template's enum type is worked out from the arguments exactly as written, with no
conversion tried. In `ops | SubgroupOp::Vote` the right side is not a `Flags<...>`, so the two-set operator does not
match. Without the mixed ones, MSVC 19.51 says `error C2678: binary '|': no operator found which takes a left-hand
operand of type ...`, and of the two-set operator, `could not deduce template argument`.

@byhand
Q: A two-set `&` that ORs where it should AND. In the trace, what is `both`'s mask?
A: 13 (9 OR 12): Ballot, Arithmetic and Basic, where it should be 8.
Q: Could bit `|` set be a member of `Flags`?
A: No. A member operator needs its own class on the left, and here the bit is on the left. That is one reason the header declares all five outside the class.
Q: Each mixed operator could do its own bit arithmetic. Why is it better for it to make a one-bit set and call a two-set operator?
A: The arithmetic stays in one place, so there is no second copy in which a `|` can be typed where `&` was meant.

**Also required.** `|=` and `&=` are members, defined as `Flags<EnumT>::operator|=` and returning `Flags<EnumT>&`. The
five free ones are defined with their own `template <typename EnumT>` line and no `Flags<EnumT>::`, with their
parameters exactly as declared (a set as `Flags<EnumT>`, a bit as the enum type itself). All seven repeat `constexpr` and
`noexcept`.

**Write** the seven operators.

@details Need a reminder? What a compound assignment returns
`a |= b` returns `a` itself, by reference, so `(a |= b) |= c` works as it does for plain integers.
@end

@nudge
The free operators cannot read `mask_`: it is private. Which public member gives a set's bits, and which function
turns bits back into a set?

@nudge
`Flags<EnumT>{b}` makes a one-bit set from the bit `b`. What do the mixed operators do with it?

@mine

@seen Five more Flags tests pass: the three that waited at Step 8 (their test values are built with `|`), and the two that test the combining operators themselves. The device tests wait for Steps 10 and 11, where `ScoreDevice`, `SelectBestDevice` and `DescribeRejections` are written.

## Step 10 · Judging one device {think sim=10} `DeviceVerdict ScoreDevice(const DeviceDescription& device, const DeviceRequirements& requirements);`

`ScoreDevice` is the judge of Step 3: one GPU's description against the requirements, and a verdict back. There is no
Vulkan call; the description holds everything.

Two things from Lesson 05 meet here. `ApiVersion{1u, 3u}` is Vulkan 1.3, and `ApiVersion(1u, 4u, 0u, 1u)` is version
1.4 of variant 1: a different API that shares the encoding, so not Vulkan at all. `IsVulkan()` is true when the
variant is 0. And `ApiVersion`'s comparisons, `<` and `>=`, compare the major number, then the minor; the patch takes
no part ([Lesson 05, Step 9](lesson:5#step-9)).

```
DeviceDescription gpu;                                  // a GPU, described by hand
gpu.name = "big";                                       // its name, for messages
gpu.type = DeviceType::DiscreteGpu;                     // a graphics card of its own
gpu.apiVersion = ApiVersion{1u, 3u};                    // Vulkan 1.3
gpu.deviceLocalBytes = 8ull << 30;                      // 8 GiB of its own memory
gpu.subgroupOps = SubgroupOp::Basic | SubgroupOp::Vote; // two subgroup operations
gpu.extensions = {"VK_KHR_swapchain"};                  // one device extension
gpu.queueFamilies = {QueueFamilyDescription{true, true, true, true, 1u}};
                                                        // family 0: graphics, compute, transfer,
                                                        // present; 1 queue
DeviceRequirements need;                                // the defaults: Vulkan 1.3 or later,
                                                        // and a family that can present
need.requiredExtensions = {"VK_KHR_swapchain"};         // and this extension

DeviceVerdict v = ScoreDevice(gpu, need);               // v: suitable, queueFamily 0, rejectReason "",
                                                        //    score: the discrete weight + 8
```

**The contract.** A GPU that fails a requirement is not suitable, and `rejectReason` names the first that fails, in
the table's order. A suitable one has the first family that does everything asked, and a score: type weight plus GiB.

Further cases, each one change to the trace's `gpu` or `need`, in the order the checks come. A family does everything
asked when it has graphics, at least one queue, presenting if `needsPresent` and compute if `needsCompute`, all at
once. The reasons are my answer's words; the tests check that
there is one, and that the first holds the word "variant".

| The change | The verdict |
|---|---|
| `apiVersion` is `ApiVersion(1u, 4u, 0u, 1u)` | refused: "its version is not a Vulkan version (variant 1)" |
| `apiVersion` is `ApiVersion{1u, 2u}` | refused: "Vulkan 1.2, below the 1.3 required" |
| `extensions` is empty | refused: "missing extension VK_KHR_swapchain" |
| `need.requiredSubgroupOps` is Basic and Ballot | refused: "missing required subgroup operations" |
| `need.requiredSubgroupOps` is Basic alone | suitable: more is fine |
| family 0 has graphics but cannot present; family 1 does everything | suitable, family 1 |
| family 0 does everything but has 0 queues; family 1 has 1 | family 1 |
| `need.needsCompute`, and family 0 has no compute | family 1 |
| two families that both do everything | family 0: the first |
| one family, which cannot present | refused: "no queue family satisfies all requirements"; with `need.needsPresent = false`, suitable |

The score's weights must be far apart, so the type always decides: discrete, integrated, virtual, CPU, then
"other". Any such weights pass; mine are 1,000,000, 500,000, 200,000, 10,000 and 0, so the trace's GPU scores
1,000,008. A 24 GiB discrete GPU beats a 1 GiB one, and 1,024 GiB of integrated still loses to a discrete GPU with none.

@byhand
Q: Vulkan 1.2, and no extensions. What is the reason?
A: "Vulkan 1.2, below the 1.3 required". The version is asked before the extensions, and the first check that fails ends the function.
Q: A version that leaves out `IsVulkan` and compares at once. The GPU of variant 1, version 1.4: what is the verdict?
A: Suitable. Its major and minor are 1.4, which is not below 1.3. That is why `IsVulkan` comes first: comparing a version of another API with a Vulkan version means nothing.
Q: A version that counts memory in MiB, not GiB. Integrated with 1,024 GiB, against discrete with none?
A: Integrated scores 500,000 + 1,048,576 = 1,548,576, above the discrete GPU's 1,000,000. Memory has overturned the type.
Q: A suitable GPU of type "other" with less than 1 GiB. What is its score?
A: 0. Step 11 needs that answer.

**Also required.** The score is an `int` (the header's `DeviceVerdict::score`), so the GiB are cast to one. The file is
new, `frg/src/Devices/PhysicalDevice.cpp` (Step 7).

**Write** `ScoreDevice`.

@details Need a reminder? Shifts, and GiB
`8ull << 30` is 8 [[moved]] 30 bits left: 8 times 2 to the power 30, which is 8 GiB in bytes (`ull` makes it a 64-bit
number first). `>>` [[moves]] bits right: `x >> 3` divides by 8 and throws the remainder away.
@end

@details Need a reminder? std::optional and std::find
A `std::optional` starts empty, can be given a value, and converts to `bool`: whether it holds one. `std::find`
searches a range for a value, and gives the range's end when the value is not there.
@end

@nudge
Every check that fails ends the function at once. What must the verdict hold when it ends there?

@nudge
The family search: what does it look at in each family, and when does it stop?

@nudge
How do you turn a type into a weight? A small function with a `switch`, in an unnamed namespace, is one way.

@mine

@seen

## Step 11 · Choosing between devices {think sim=11} `std::optional<size_t> SelectBestDevice(const std::vector<DeviceDescription>& devices, const DeviceRequirements& requirements);   std::string DescribeRejections(...);`

`SelectBestDevice` is Step 3's ranking: it judges every GPU with `ScoreDevice` and returns the index of the best
suitable one. `DescribeRejections` writes the text a person reads when none qualified. Here `gpu` and `need` are Step
10's.

```
DeviceDescription old = gpu;                                        // old: Step 10's GPU,
old.name = "old";                                                   //   named "old",
old.apiVersion = ApiVersion{1u, 1u};                                //   but Vulkan 1.1
old.deviceLocalBytes = 48ull << 30;                                 //   and 48 GiB
DeviceDescription modest = gpu;                                     // modest: Step 10's GPU,
modest.name = "modest";                                             //   named "modest",
modest.type = DeviceType::IntegratedGpu;                            //   but built into the processor

std::vector<DeviceDescription> gpus = {old, modest};                // gpus: [0] old, [1] modest
std::optional<size_t> best = SelectBestDevice(gpus, need);          // best: 1. old is refused
std::string text = DescribeRejections(gpus, need);                  // text: "old: Vulkan 1.1, below the 1.3 required\n"
                                                                    //       "modest: suitable\n"
```

**The contract.** `SelectBestDevice` gives the index of the best-scoring suitable GPU (of a tie, the first listed), or an
empty `std::optional`. `DescribeRejections` gives one line per GPU, in order: name, `": "`, `suitable` or the reason, newline.

Further cases:

| The list | `SelectBestDevice` |
|---|---|
| two copies of Step 10's GPU | 0: a later equal score never displaces an earlier one |
| one GPU, Vulkan 1.0 | nothing |
| no GPUs at all | nothing |
| a discrete GPU of Vulkan 1.1, then a suitable "other" GPU with no memory | 1 |

The last row is the hard one: both score 0. The first scores 0 because a refused GPU is never scored, and the second
because "other" weighs 0 and it has no memory.

@byhand
Q: A version that replaces the best with `>=`, not `>`. Two copies of Step 10's GPU: which index?
A: 1. The choice now depends on the order the driver lists its GPUs in, and "it sometimes picks the wrong GPU" is close to undebuggable.
Q: A version that does not skip a refused GPU. The last row of the table?
A: 0, the refused GPU. Nothing was chosen yet, so it became the best, and the usable one, also 0, is not strictly better.
Q: A version that starts the best score at 0 and takes a GPU only when its score is greater. The last row?
A: Nothing. The usable GPU scores 0, which is not greater than 0. So the first suitable GPU must become the best whatever its score.
Q: Why is the text a function of its own, and not built while selecting?
A: So that a program that starts normally never pays for a text nobody reads.

**Write** `SelectBestDevice` and `DescribeRejections`, in `PhysicalDevice.cpp`.

@nudge
Beside the index of the best so far, what else must the loop remember to compare the next GPU with?

@nudge
What tells you "nothing chosen yet", without a special score?

@mine

@seen

## Step 12 · The feature chain {think sim=12} `bool Add(ChainNode* node);   ChainNode* Head() const noexcept;   size_t Length() const noexcept;   bool Contains(uint32_t sType) const noexcept;   void Reset() noexcept;`

`FeatureChain` links FRG's own feature structures (Step 5). A `ChainNode` is Step 5's two members, `sType` and
`pNext`. The chain keeps pointers to nodes it does not own in `std::vector<ChainNode*> nodes_`, in the order they
came. The links are the nodes' own `pNext`s, and the list is how it finds the last node, and all of them again.

```
FeatureChain chain;                 // chain: empty. Head() is null, Length() is 0
ChainNode a{1u}, b{2u}, c{3u};      // three nodes, of types 1, 2 and 3; each pNext null
b.pNext = &a;                       // b still points at a, from some earlier use
bool added = chain.Add(&a);         // added: true.  chain: a        a -> null
added = chain.Add(&b);              // added: true.  chain: a b      a -> b -> null   (b's old pointer is gone)
added = chain.Add(&c);              // added: true.  chain: a b c    a -> b -> c -> null
```

**The contract.** `Add` refuses null or a held type (`false`, nothing changed); else it ends the chain with the node,
`true`. `Head` gives the first, or null; `Length`, how many; `Contains`, whether a type is held. `Reset` unlinks, then
forgets.

Further cases, after the trace:

| The call | The result |
|---|---|
| `chain.Add(nullptr)` | `false`, and still 3 nodes. A caller may write `Add(wanted ? &features : nullptr)` with no `if` |
| `ChainNode d{2u}; chain.Add(&d)` | `false`: type 2 is held. `c.pNext` is still null |
| `chain.Contains(2u)`, `chain.Contains(4u)` | `true`, `false` |
| `chain.Reset()` | `Length()` 0, `Head()` null, and `a`, `b` and `c` each point at nothing |

@byhand
Q: A version that never clears the new node's `pNext`. After `chain.Add(&b)`, where does the chain end?
A: It does not end: a -> b -> a -> b, a loop. `chain.Add(&c)` then links b to c, and the loop is gone: a stale pointer breaks the chain while its node is the last one, which is exactly when a create call would read it.
Q: A version of `Add` that links the old last node to the new one before it asks about the type. After `chain.Add(&d)` is refused, what is `c.pNext`?
A: `&d`. The call said "nothing happened", and the chain has a fourth node all the same. So every question comes before the first change.
Q: A `Reset` that only forgets the nodes. What does `a.pNext` hold afterwards, and why does it matter?
A: `&b`. The chain never owned the nodes, so they outlive it; used in the next chain, `a` would drag `b` in with it.

The header's `HasCycle` is optional: `TestEngine.bat bonus` checks it.

**Write** the five, in `frg/src/Devices/FeatureChain.cpp`.

@nudge
`Add` asks two questions before it changes anything. Which two, and which of your five functions answers the second?

@nudge
Which member of a `std::vector` gives its last element, and which says whether there is one?

@mine `Contains` is in the header too, so it is written here, where `Add` needs it; no test calls it on its own.

@seen

## Step 13 · Version gates {quick sim=13} `bool CanChainVulkan11Features(ApiVersion deviceVersion) noexcept;   ...12...;   ...13...;`

Three structures gather the features of a whole Vulkan version: `VkPhysicalDeviceVulkan11Features`, `...12Features`
and `...13Features`. A driver of an older version does not know them, and Lesson 10 asks these gates before chaining
each one.

```
bool g1 = CanChainVulkan11Features(ApiVersion{1u, 1u});        // false: this structure came with 1.2
bool g2 = CanChainVulkan11Features(ApiVersion{1u, 2u});        // true
bool g3 = CanChainVulkan13Features(ApiVersion{1u, 3u, 275u});  // true: the patch takes no part
bool g4 = CanChainVulkan13Features(ApiVersion{1u, 4u});        // true
bool g5 = CanChainVulkan13Features(ApiVersion{1u, 3u, 0u, 1u});// false: variant 1 is not Vulkan
```

**The contract.** Each gate is true for a Vulkan version at least the one that added its structure: 1.2 for the 1.1
and 1.2 structures, 1.3 for the 1.3 one. A version that is not Vulkan passes none.

| Version | `CanChainVulkan11Features` | `CanChainVulkan12Features` | `CanChainVulkan13Features` |
|---|---|---|---|
| 1.1 | false | false | false |
| 1.2 | true | true | false |
| 1.3 | true | true | true |
| 1.3 of variant 1 | false | false | false |

The trap is the first line. `VkPhysicalDeviceVulkan11Features`' name says which features it holds, Vulkan 1.1's, not
when it arrived. A 1.1 driver has never heard of it.

@byhand
Q: A 1.3 gate written with `>`, "above 1.3", not "at least". The third line?
A: False. 1.3.275 is not above 1.3, because the patch takes no part, so a 1.3 GPU would never get the 1.3 structure.

**Write** the three gates, in `FeatureChain.cpp`.

@nudge
Each gate is one `return` of two questions joined with `&&`. Which comes first, so that a version that is not Vulkan
is never compared?

@mine

@seen

## Step 14 · Two helpers every builder shares {think sim=14} `void AppendExtensionStruct(std::vector<void*>& structures, void* structure);   void* LinkExtensionStructs(const std::vector<void*>& structures, void* tail = nullptr) noexcept;`

Every builder from here on keeps a list of your structures and chains them into its create-info, as Lesson 05's
`InstanceBuilder` did by hand (Step 5). These two, in `FeatureChain.cpp`, do it once for every builder.

The trace makes each structure with only its first member written, `{VK_STRUCTURE_TYPE_...}`, as Lesson 05 made its
`VkApplicationInfo`; every other member is zero.

```
VkPhysicalDeviceRayQueryFeaturesKHR rayQuery{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};
VkPhysicalDeviceMeshShaderFeaturesEXT mesh{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT};
VkPhysicalDeviceFeatures2 tail{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
                                                    // three structures, each with only its sType set

std::vector<void*> list;                            // list: empty
AppendExtensionStruct(list, &rayQuery);             // list: rayQuery
AppendExtensionStruct(list, &mesh);                 // list: rayQuery, mesh
void* head = LinkExtensionStructs(list, &tail);     // head: &rayQuery
                                                    // rayQuery -> mesh -> tail
```

What is refused is a bug in the program, so it is reported with `AssertionFailed` ([Lesson 05, Step 18](lesson:5#step-18)).
`SetAssertHandler`, from the same step, installs a function that `AssertionFailed` calls with an `AssertionInfo` (the
condition, the message, the place) and then returns; a test installs one. So the code after the report runs, and the
list must be left as it was. Here a handler counts, and the list holds `rayQuery`:

```
int assertions = 0;
SetAssertHandler([&](const AssertionInfo&) { ++assertions; });   // each assertion adds 1 to assertions
AppendExtensionStruct(list, nullptr);           // assertions 1.  list: rayQuery, unchanged
AppendExtensionStruct(list, &rayQuery);         // assertions 2: the same structure again
VkPhysicalDeviceRayQueryFeaturesKHR again{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};
AppendExtensionStruct(list, &again);            // assertions 3: a second of a type allowed once
SetAssertHandler(nullptr);                      // back to the default handler
```

**The contract.** `AppendExtensionStruct` refuses null, the same structure again, and a second of a type allowed once
(one `AssertionFailed` each, list unchanged). `LinkExtensionStructs` links each to the next, the last to `tail`; gives the head.

Since every structure starts with `sType` and `pNext` (Step 5), any of them can be read through Vulkan's
`VkBaseInStructure`, and written through `VkBaseOutStructure`, whose `pNext` is not `const`.
`MayRepeatInChain(type)`, given in `Core/VkNames.hpp`, says whether Vulkan lets a type repeat.

Further cases:

| The calls | The result |
|---|---|
| two different `VkDevicePrivateDataCreateInfo`, a type Vulkan lets repeat | both kept |
| then the second of them again | 1 assertion: the same pointer, even for a type that may repeat |
| `LinkExtensionStructs({}, &tail)` | `&tail` |
| `LinkExtensionStructs({})` | null |

@byhand
Q: Why refuse the same structure twice, even when its type may repeat?
A: Linked, the chain would come back to it: a loop. Next to itself in the list, its `pNext` points at itself; in a list `p, q, p`, the chain is p -> q -> p.
Q: A `LinkExtensionStructs` that walks the list from the first structure, setting each `pNext` to "next" and then making it "next". In the trace, what is `head`, and what is the chain?
A: `head` is `&mesh`, and the chain is mesh -> rayQuery -> tail: backwards. Walking from the last structure, the one after each is always known when its turn comes.
Q: A version that lets every type repeat. In the second trace, what are `assertions` and the list at the end?
A: 2, and the list holds `rayQuery` and `again`: two structures of a type Vulkan allows once.

**Also required.** This lesson's tests count the assertions, not their words.

**Write** the two [[helpers]].

@details Deeper: Lesson 05's AddExtensionStruct, in one call
You may now make Lesson 05's `InstanceBuilder::AddExtensionStruct` one call to `AppendExtensionStruct`
(`Instance.cpp` then includes `<Devices/FeatureChain.hpp>`). If you do, keep Lesson 05's words: its test looks for
"null" in the null structure's message and "VK_STRUCTURE_TYPE" in the repeated type's.
@end

@details Need a reminder? From a void* to a structure
`static_cast<const VkApplicationInfo*>(p)` turns a `void* p` back into a pointer to a `VkApplicationInfo`. It is right
only when `p` really points at something that starts like one.
@end

@details Need a reminder? A lambda that counts
`[&](const AssertionInfo&) { ++assertions; }` is a function made on the spot. `[&]` lets it use, and change, the
variables around it, here `assertions`.
@end

@nudge
In `AppendExtensionStruct`, which question must come before anything reads the structure's type?

@nudge
A loop down a list, from the last index to 0, with a `size_t` index: `i >= 0` is always true for a `size_t`.
{os|MSVC 19.51 says nothing, even at `/W4`. Its `warning C4296: '>=': expression is always true` comes only when asked for, with `/w14296` or `/Wall`.|GCC 16.2 says nothing at `-Wall`, which `TestEngine.sh` uses. Its `comparison of unsigned expression in ‘>= 0’ is always true` comes only when asked for, with `-Wextra`.} Where else can the test that ends the loop go?

@mine

@seen

## Step 15 · The device builder's setters {quick sim=15} `DeviceBuilder& SetPhysicalDevice(VkPhysicalDevice); SetQueueFamily(uint32_t); SetQueuePriority(float); ...`

The setters fill Step 6's two halves, kept in the builder as `desc_` and `requirements_`. Each returns the builder,
so calls chain.

```
DeviceBuilder builder;                                  // desc: priority 1.0.  requirements: the defaults
builder.AddRequiredExtension("VK_KHR_swapchain");      // in both: requirements and desc
builder.AddOptionalExtension("VK_EXT_memory_budget");  // in desc only
builder.AddRequiredSubgroupOps(SubgroupOp::Ballot);    // requirements: Ballot
builder.AddRequiredSubgroupOps(SubgroupOp::Shuffle);   // requirements: Ballot, Shuffle
builder.SetQueueFamily(2u);                            // desc: family 2, and QueueFamilyChosen() is true
builder.SetQueuePriority(0.5f);                        // desc: priority 0.5
```

**The contract.** Each setter stores its value in its half (the table), or appends it to a list, and returns the
builder. `SetQueuePriority` and `AddExtensionStruct` refuse bugs: one `AssertionFailed` each, the old value kept.


| Setter | Into | Why there |
|---|---|---|
| `SetPhysicalDevice`, `SetQueueFamily` | `desc_`, and `physicalChosen_` or `queueChosen_` set true | a GPU or family named by hand: Build (Lesson 10) uses it and does not select |
| `SetQueuePriority` | `desc_.queuePriority` | creation |
| `SetMinimumApiVersion`, `SetPresentRequired`, `SetComputeRequired` | their field of `requirements_` | selection: a GPU without them is not chosen |
| `AddRequiredSubgroupOps` | ORed into `requirements_.requiredSubgroupOps` | each part of a program adds what it needs; a second call must not undo the first |
| `AddRequiredExtension` | `requirements_.requiredExtensions` and `desc_.requiredExtensions` | both (Step 6) |
| `AddOptionalExtension` | `desc_.optionalExtensions` | creation, if the GPU has it |
| the seven feature setters from `SetDynamicRendering` to `SetMultiview`, all but `SetDescriptorIndexing` | their field of `desc_.features` | creation |
| `SetFeatures` | all of `desc_.features` at once | creation |
| `AddExtensionStruct` | `desc_.extensionStructs`, through `AppendExtensionStruct` | it refuses what Step 14 refuses, as every builder does |

`SetQueuePriority` takes 0 to 1 only, because Vulkan requires it: `VUID-VkDeviceQueueCreateInfo-pQueuePriorities-00383`
(a VUID, Lesson 03, Step 6: the specification's name for one rule). A 1.5 is refused, and so is a NaN ("not a
number", the float that `0.0f / 0.0f` gives); the builder keeps 1.0. 0 and 1 themselves are taken.

@byhand
Q: An `AddRequiredSubgroupOps` that assigns instead of ORing. After the trace's two calls?
A: Shuffle alone. The first part of the program asked for Ballot, and it has been undone.
Q: `SetQueuePriority` written as "refuse if below 0 or above 1". What does it do with a NaN?
A: It stores it. Every `<`, `<=`, `>`, `>=` and `==` with a NaN is false, so neither question says "refuse". Asked as "accept only if at least 0 and at most 1", a NaN fails, as it should.

`SetSurface` waits for Lesson 36 and `SetDescriptorIndexing` for Lesson 42; the setters from `SetFillModeNonSolid` to
`SetAlphaToOne` name in their comments the lesson that writes each (23 to 45).

**Write** the setters, in `frg/src/Devices/Device.cpp`.

@nudge
Every setter ends the same way. How?

@nudge
`AddRequiredExtension` takes its name by value and puts it into two lists. Which one can take it with `std::move`
(Lesson 01, Step 8)?

@mine

@seen Every test of Steps 8 to 15 passes: 34 of the 42. The other eight are the feature set's, Steps 16 and 17.

## Step 16 · Asking for what an app needs {think sim=16} `DeviceFeatureSet& GraphicsOperations() &;   DeviceFeatureSet& ComputeOperations() &;   DeviceFeatureSet& RequireExtension(std::string name) &;   DeviceFeatureSet& OptionalExtension(std::string name) &;   DeviceFeatureSet& AddFeature(VkStructureType sType, size_t offset, bool required);   DeviceFeatureSet& DescriptorIndexing() &;`

The first half of `DeviceFeatureSet` (Step 6): the calls in which an app says what it needs of a GPU.

A feature is Step 6's two numbers, a type and an offset. The header's `Require` and `Optional` work them out (its
`OffsetOf` adds Vulkan 1.0's 16) and call your `AddFeature`; a `FeatureRequest` keeps the type, the offset, and
whether the GPU must have the feature.

`kFeatureStructs`, in the given `Devices/FeatureStructs.hpp` (generated from Vulkan's registry), lists every feature
structure:

- its type and its name
- the extension or Vulkan version it comes from
- its size
- its members, each an offset and a name

```
DeviceFeatureSet set;                                           // asks for graphics; nothing else
set.ComputeOperations();                                        // and compute
set.OptionalExtension("VK_EXT_mesh_shader");                    // optional: VK_EXT_mesh_shader
set.RequireExtension("VK_EXT_mesh_shader");                     // required: VK_EXT_mesh_shader
                                                                // optional: none
set.Optional(&VkPhysicalDeviceFeatures::samplerAnisotropy);     // features: [FEATURES_2, 92, optional]
set.Require(&VkPhysicalDeviceVulkan12Features::shaderFloat16);  // features: [FEATURES_2, 92, optional]
                                                                //           [VULKAN_1_2_FEATURES, 44, required]
set.Require(&VkPhysicalDeviceFeatures::samplerAnisotropy);      // still 2 features; the first now required
```

(92 and 44 are from Step 6's table; the types are shortened from `VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_...`.)

**The contract.** Each extension and feature is kept once: a required extension leaves the optional list, and a
feature asked twice stays in its first place, required if either asking was. Each function returns the set.

Further cases:

| The call | The result |
|---|---|
| a new set | `NeedsGraphics()` true, `NeedsCompute()` false |
| `OptionalExtension` of a name already required, or already optional | ignored |
| `RequireExtension` of a name already required | ignored |
| `AddFeature` with a type that is in no entry of `kFeatureStructs`, or an offset where none of its members starts | one `AssertionFailed` with the condition `"a feature member"`, exactly; nothing added |

`Require` and `Optional` cannot make a wrong pair: a member of anything but a feature structure does not compile (the
header's `static_assert`, a check the compiler makes and stops on). `AddFeature` takes plain numbers, and numbers can
be wrong. Here `set` is a new set, and a handler counts the assertions, as in Step 14 (`meshShader` starts at 20):

```
set.AddFeature(VK_STRUCTURE_TYPE_APPLICATION_INFO, 16u, true);   // assertions 1: no feature structure
set.AddFeature(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT, 21u, true);
                                                                 // assertions 2: no member starts at 21
```

`DescriptorIndexing` asks, with `Require`, for the six Vulkan 1.2 features a bindless table needs
([Lesson 42](lesson:42): one array of every texture a shader may read, each picked by its number). It asks in the
header's order, so none is forgotten. Asked twice, the set still holds six.

**Each asking function comes twice.** A `&` after a member function's brackets means it is called on a named set,
and returns that set. A `&&` there means it is called on a set made in the same line,
`DeviceFeatureSet{}.ComputeOperations()`. It returns the set as one to move from, since a set cannot be copied (it
owns Step 17's structures) and [Lesson 37](lesson:37)'s `CreateDevice` takes it by value.
([Lesson 10, Step 3](lesson:10#step-3) teaches these *ref-qualifiers* in full.) The header gives the `&&` forms; each
calls your `&` form.

@byhand
Q: A `RequireExtension` that appends the name but leaves the optional list alone. After the trace's fourth line?
A: VK_EXT_mesh_shader is in both lists: required, and optional too.
Q: `set.Require(&VkPhysicalDeviceVulkan12Features::shaderFloat16).Optional(&VkPhysicalDeviceVulkan12Features::shaderFloat16)`. How many requests, and is it required? And for a version where the later asking decides?
A: One, required. The later-asking version makes it optional: one part of the app needed it, and now the device may be made without it.
Q: A version that checks the type but not the offset. In the second trace, what happens on the second line?
A: No assertion, and a request at offset 21 is added: one byte into `meshShader`, which starts at 20.
Q: Why not the member called `descriptorIndexing` in `DescriptorIndexing`?
A: The header says so: it states that a GPU has the minimum set, and enabling it turns none of the six on.

**Also required.** Each of the five asking functions keeps the `&` after its brackets, as declared: a definition
without it matches no declaration. `GraphicsOperations` is not on the checklist (no test calls it, since a new set
already asks for graphics); write it anyway, for an app that wants to say so.

**Write** the asking functions and `AddFeature`, in a new `frg/src/Devices/DeviceFeatureSet.cpp`.

@details Need a reminder? std::erase and std::find on a vector of names
`std::erase` (C++20) removes from a vector every element equal to a value. `std::find` says whether a value is there
(Step 10's reminder).
@end

@nudge
Checking a request is two lookups in `kFeatureStructs`. What are they, and what should each give back when it finds
nothing? Step 17 uses both again: small [[helpers]] in an unnamed namespace.

@nudge
Before appending a feature, what must you look for among the requests already kept?

@nudge
`DescriptorIndexing`: `Require` returns the set. How do six of them chain into one `return`?

@mine

@seen

## Step 17 · Naming a feature, and the structures that enable it {think sim=17} `static std::string NameOf(const FeatureRequest& request);   static FeatureStructures MakeStructures(std::span<const FeatureRequest> features);   void* Find(VkStructureType sType) const noexcept;   std::vector<void*> Pointers() const;`

The rest of `DeviceFeatureSet.cpp`. `NameOf` gives a feature's name as a person reads it. Lesson 10 puts it into the
line that says what a GPU lacks, and "shaderFloat16 (Vulkan 1.2)" can be looked up where "feature 44 of type 51"
cannot. `MakeStructures` makes the structures that turn a list of features on, and returns them in a
`FeatureStructures`, which owns them. Here `set` comes from Step 16's first trace.

```
std::string first = DeviceFeatureSet::NameOf(set.Features()[0]);   // "samplerAnisotropy (Vulkan 1.0)"
std::string second = DeviceFeatureSet::NameOf(set.Features()[1]);  // "shaderFloat16 (Vulkan 1.2)"

FeatureStructures made = DeviceFeatureSet::MakeStructures(set.Features());
                                                // made: 2 structures, in this order:
                                                // a VkPhysicalDeviceFeatures2, then a VkPhysicalDeviceVulkan12Features
auto* core = static_cast<VkPhysicalDeviceFeatures2*>(made.Pointers()[0]);
                                                // core: sType FEATURES_2, pNext null,
                                                //       features.samplerAnisotropy VK_TRUE, every other member VK_FALSE
void* v12 = made.Find(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES);
                                                // v12: the second structure; its shaderFloat16 is VK_TRUE
void* none = made.Find(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES);   // null: never asked for
```

**The contract.** `NameOf`: the member's name, then in brackets "Vulkan " and the version, or the extension; else
`unknown feature`. `MakeStructures`: one zeroed structure per type, `sType` set, asked members `VK_TRUE`.

A structure is made from bytes: the code knows it only by its type number, not as a C++ type. The table entry gives
its size; that many zero bytes is a valid structure with every feature off, once its `sType` is written (through
`VkBaseOutStructure`, as in Step 14). Turning a feature on is writing 4 bytes, a `VkBool32` holding `VK_TRUE`, at its
offset.

Further cases:

| The call | The result |
|---|---|
| `NameOf` of the mesh-shader type, offset 16 | "taskShader (VK_EXT_mesh_shader)" |
| `NameOf` of `VK_STRUCTURE_TYPE_APPLICATION_INFO`, offset 0 | "unknown feature" |
| `MakeStructures` of meshShader, then a Vulkan 1.0 feature, then taskShader | 2 structures, in the order each type first appears: the mesh-shader one, with both members `VK_TRUE` (taskShader was asked as optional), then the Vulkan 1.0 one; each `pNext` null |
| `MakeStructures` of the mesh-shader type at offset 21, and of `VK_STRUCTURE_TYPE_APPLICATION_INFO` | no structure: a request that is no feature is skipped |

@byhand
Q: A version that makes a structure for every feature, not every type. The third row?
A: 3 structures, two of them of the mesh-shader type: a type twice in one chain (Step 5).
Q: A version that checks the type but not the offset. The last row?
A: 1 structure, and its 4 bytes land at 21 to 24: three in `meshShader`, which now reads 256, and one in the member after it. At an offset past the structure's size it writes outside its block. Measured with MSVC 19.51's AddressSanitizer, a request at offset 64 gave `heap-buffer-overflow`: a write of 4 bytes 24 bytes past the end of a 40-byte block (`renders/make.out`).
Q: What does `NameOf` give for the mesh-shader type at offset 21? No test checks this one.
A: "unknown feature": no member starts there. It follows from the contract.

**Also required.** `FeatureStructures` keeps its structures in its private `structures_`, a list of `Owned`, each an
`sType` and a `std::unique_ptr<std::byte[]>` called `bytes`. `MakeStructures` may fill that private list because
`DeviceFeatureSet` is a *friend* of `FeatureStructures`: the header's `friend class DeviceFeatureSet;` lets it use
the private members.

**Write** `NameOf`, `Find`, `Pointers` and `MakeStructures`.

@details Need a reminder? Bytes, std::memcpy, and moving on by a number of bytes
`std::make_unique` can make an array; an array of `std::byte` made that way starts all zero. A `std::unique_ptr` owns
what it points at and frees it when it ends, and its `get` gives the address. Memory from `new[]` is aligned for any
Vulkan structure (the header's note). `std::memcpy` copies a number of bytes from one address to another. `void` has no size, so a `void*` cannot be [[moved]] on by a number of bytes: MSVC 19.51 refuses it, with
`error C2036: 'void *': unknown size`. A `std::span` of requests,
`MakeStructures`' parameter, is a [[view]] of requests kept somewhere else; a vector of them converts to one.
@end

@nudge
`NameOf` and `MakeStructures` both start with Step 16's two lookups. What does each do when one finds nothing?

@nudge
How does `MakeStructures` know whether it has made a structure of this type already?

@nudge
The address to write at is the structure's address [[moved]] on by the offset, in bytes. What must the `void*` become
first?

@mine

@seen All 42 pass.

# Run the tests

## Step 18 · Run the tests {quick}

```
cd frg
REM this lesson
TestEngine.bat 6
REM this lesson and every one before it
TestEngine.bat 6 upto
```

The table says which step makes each test pass, as measured by running the steps in order:

@tests
A device meeting every requirement is accepted | `suitable`, no reason, and the queue family chosen
Every rejection explains itself | a reason for each of the five ways to fail
A device below the required API version is rejected | the version check
The chosen queue family satisfies every requirement at once | one combined question per family, the first that answers yes
Presentation is only required when the caller asks for it | `needsPresent`
A device missing required subgroup operations is rejected | `Contains`
Discrete outranks integrated, which outranks a CPU implementation | the type weights, all five in order
Memory breaks ties but never overturns device type | weights far apart, memory in whole GiB
Selection skips unsuitable devices however good they look | skip before comparing; the first usable GPU is the best so far whatever its score
Selection returns nothing when no device qualifies | an empty `std::optional`
Ties are broken by lowest index so the choice is reproducible | `>`, not `>=`
The rejection summary names every candidate | one line each: `name: reason` or `name: suitable`
An empty chain has nothing in it | a null head
A node joins the chain and terminates it | `pNext` cleared
Nodes link in the order they were added | the old tail points at the new node
Adding nothing is allowed and does nothing | null returns `false`
A duplicate sType is refused and nothing is modified | check, then change
Resetting unlinks the nodes as well as forgetting them | unlink, then clear
Walking the chain by pointer visits every node exactly once | the links are right
Feature structures are gated on the device's version | `IsVulkan`, then at least 1.2, 1.2 and 1.3
Flags: Contains means every bit | every bit of the other set
Flags: Intersects means any bit | at least one bit
Flags: empty means no bits | no bit set
Flags: the mask round-trips | `FromMask` and `Mask`
Flags: |= adds bits and &= keeps only shared ones | the compound forms
Flags: a set combines with a single bit, either way round | the mixed operators
A device builder starts from the defaults, having chosen nothing | given by the header
A required extension is required by selection and enabled by creation | both lists
Every feature setter lands in its field; SetFeatures sets them all | one field each
Selection requirements land where selection reads them | `requirements_`
Your own GPU and queue family are used as given | the chosen flags, and the priority check
Device extension structures chain in order, each type once | `AppendExtensionStruct`
Extension structures are appended once each, and linked in order | append, then link backwards
A type Vulkan allows more than once is appended more than once | `MayRepeatInChain`
A feature set asks for graphics, and keeps each extension once | each name once, required wins
A set asked of in the line that makes it is moved on, not copied | the `&&` forms (given) call your `&` ones
DescriptorIndexing requires the six Vulkan 1.2 features a bindless table needs | six `Require`s, in order
A feature is its structure's type and its member's offset | `AddFeature` keeps them, in order
A feature asked for twice is kept once, required if either asking was | look for the same type and offset first
A structure type or offset that is not a feature is a bug | both looked up in `kFeatureStructs`
A feature has a name a person can read | the member's name, then the version or the extension in brackets
The structures enable exactly what was asked, one per type, in the order asked | zero bytes, `sType`, `VK_TRUE` at each offset

**Done when** all 42 pass, and `TestEngine.bat 6 upto` passes too.

@box At work
Deciding which devices a test suite may run on is this lesson's logic: requirements, a reason for every device left
out, and the same choice every run. When a test is skipped on one machine and runs on another, the rejection text
tells you whether that was right.
@end

# Going deeper

@details Why the score is an int, and the weights are what they are
The score is a sum of whole numbers, a weight and whole GiB. So an `int` holds it exactly, and two devices tie only
when their type and their whole GiB are the same: that is what Step 11's tie rule is about. Counted in fractions of a
GiB, devices a few MiB apart would no longer tie, and the choice would turn on small differences. An `int` also has
room: the weights are at most a million, far below its limit of 2,147,483,647.

Any weights work as long as the type always decides first and memory only breaks ties. The gaps are 500,000 points
(discrete over integrated), 300,000, 190,000 and 10,000 (a CPU device over "other"). At the smallest, an "other" GPU
with 10,000 GiB ties a CPU one with none, and the first listed wins; with 10,001 GiB it wins wherever it is listed. A
64 GiB integrated GPU scores 500,064, still below a 1 GiB discrete one at 1,000,001. Each of these numbers was
run against my answer. A score that combined more things (supported features, say)
would need the same care: each tier far enough above the next that nothing below can overturn it.
@end

@details Why FeatureChain refuses a second node of a type, and your structures do not go through it
`FeatureChain` holds the framework's own feature structures, one of each type, so it can simply refuse any type it
already holds. Your structures can be anything that extends the create-info, and a few types Vulkan lets repeat:
`VkDevicePrivateDataCreateInfo` and `VkDeviceDeviceMemoryReportCreateInfoEXT` both extend `VkDeviceCreateInfo` and may
appear more than once. So yours are kept by `AppendExtensionStruct`, which asks `MayRepeatInChain`, and linked by
`LinkExtensionStructs`, never added to a `FeatureChain`. (None of the 267 feature structures in `kFeatureStructs` is
marked repeatable (counted over the table), so the feature query has no such case.)
@end

# Where this shows up next

- [Lesson 10](lesson:10) builds the device. It describes every GPU and chooses with Steps 10 and 11. It chains the
  framework's feature structures with Steps 12 and 13 and yours in front of them with Step 14, and creates the
  device. It also
  asks a GPU what it lacks of a `DeviceFeatureSet`, naming each missing feature with Step 17's `NameOf`, and fills a
  builder from the set with Step 17's structures.
- [Lesson 19](lesson:19) is about the subgroup operations a GPU may require; Step 10 is where a missing one becomes a
  reason.
- [Lesson 37](lesson:37)'s framework creates an app's device from the `DeviceFeatureSet` the app gives it.
