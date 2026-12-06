lesson: 81
title: Occlusion and pipeline statistics queries
emoji: 👁
kind: Engine
time: about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then four steps, each tested.

# Warm-up

One fixit from Lesson 80, about ten minutes. A colleague's profiler times the first frame; in the second, the validation
layer reports every timestamp, and the frame's submission comes back as an error. Before you open a hint, say what must happen to a query before each time it is written.

@fixit 80a

# Before you start

@outcome
Two more kinds of query, which count instead of timing. An occlusion query counts the samples of the draws inside it
that passed the per-fragment tests (in this lesson only the depth test is on): how much of an object was seen. A pipeline statistics query counts what each stage of the
pipeline did: vertices, primitives, shader invocations. Measured first, on the course's GPU (lavapipe: llvmpipe, a software GPU): squares in front, behind,
half hidden and off screen; the statistics of three draws and of a dispatch; and the rules of a query as the layer
checks them. Then `Queries.cpp`: the order of the statistics, a pool of either kind, occlusion culling's decision, and
recording and reading the queries.

**Time:** about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then four steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Queries that count {background}

Lesson 80's timestamp is written at one moment. These two are begun and ended around commands, `vkCmdBeginQuery` and
`vkCmdEndQuery`, and a query begun "is considered active within the command buffer it was called in until that same
query is ended". While it is active, it counts:

| Kind | What it counts | Its values |
|---|---|---|
| occlusion | the samples of its draws that passed every per-fragment test: scissor, sample mask, stencil and depth among them (here only the depth test is on) | one |
| [[pipeline]] statistics | for each statistic asked for, what that stage of the [[pipeline]] did | one a statistic |

An occlusion query is how a renderer asks whether an object is seen at all: draw something cheap in its place, its
bounding box, and count. A statistics query is how it asks what a draw cost each stage. Both are reset before they are
begun, as Lesson 80's timestamps are, and read once the commands have run.

## Step 2 · Measured: what an occlusion query counts {background}

A 64 by 64 target, its depth cleared to 1 and tested `LESS`; one draw a query, in this order
(`renders/measure81.cpp`, run by `renders/make.sh` with validation layer 1.4.357 on, on lavapipe (llvmpipe, a software GPU, which reports
Vulkan 1.4.318): "the course's GPU" on this page. Everything the program printed is in `renders/make.out`):

@terminal renders/make.out 1-19

@figure squares

Each count is exactly the pixels a draw covered and won the depth test: 1024 for the square in front, 0 for the one
behind it, 512 for the half not behind. A draw off the target counted 0. With four samples a pixel, every count was
four times as large: a query counts samples. Query 3 asked for the exact count, `VK_QUERY_CONTROL_PRECISE_BIT`, which
the specification (Vulkan-Docs 1.4.357, as every quotation of it on this page) describes as "an implementation must return a result that matches the actual number of samples
passed"; without it, the specification does not promise that. On the course's GPU every count was exact either way.

Without `PRECISE` the promise is much smaller than it looks: "an implementation may generate any non-zero result value
for the query if the count of passing samples is non-zero", and the specification adds that "some implementations may
only return zero or one". So a query without `PRECISE` tells only zero from not zero. A threshold above 1 (Step 9)
needs `PRECISE`, and `PRECISE` needs the `occlusionQueryPrecise` feature (Step 4).

## Step 3 · Measured: what a statistics query counts {background}

Seven statistics asked for, three draws of a square of two triangles, six vertices each: one in front, one behind it,
and one 64 by 64 square of which only a 16 by 16 corner (a sixteenth of it) is on the target; then a dispatch of 8
groups of 64 with two statistics asked for:

@terminal renders/make.out 20-33

Every draw went through the same front of the [[pipeline]]: 6 vertices, 2 triangles, 6 vertex shader invocations.
Then 2 primitives went into clipping and 2 came out, for all three draws. Those are
the two clipping statistics: "clipping invocations" counts "the number of primitives processed by the Primitive
Clipping stage", and "clipping primitives" "the number of primitives output by the Primitive Clipping stage". How many
come out for one that went in is the GPU's choice: "implementation-dependent", the specification says, within two
limits. For a primitive with at least one vertex inside the clipping volume, "the counter is incremented by one or
more"; for any other, "by zero or more". So these numbers are the course's GPU's: there, every triangle counted once in
and once out, even the second triangle of the corner square, whose three vertices are all off the target. Another GPU
may show other numbers for the corner draw.

The fragment shader ran 1024 times for the square in front, 0 for the one behind it, 256 for the 16 by 16 corner on the
target. Fragments off the target are never made, on any GPU: those "which lie outside the framebuffer are not produced,
nor are they processed by any later stage of the pipeline". And on this GPU the depth test ran before the fragment
shader, so the hidden square cost no fragment shading. The seventh value, compute shader invocations, is left out of
the table. The dispatch: 512 compute invocations, and the vertex shader's 0 came first, because its bit is lower.

The figure draws that rule with an example of its own, which is not one of the runs above: three statistics asked for
(bits 0, 2 and 7), and their three values, lowest bit first:

@figure order

Vulkan 1.0 has eleven statistics, one bit each. These are all of Vulkan 1.0's, and the name FRG gives each one (Step 7
returns these strings; the tests check every one). Extensions add three more, at bits 11 to 13: task shader and mesh
shader invocations (`VK_EXT_mesh_shader`; a test of [Lesson 92](lesson:92) asks for the second) and one vendor's. FRG
gives those three no name.

| Bit | `VK_QUERY_PIPELINE_STATISTIC_..._BIT` | Its name in FRG |
|---|---|---|
| 0 | `INPUT_ASSEMBLY_VERTICES` | input assembly vertices |
| 1 | `INPUT_ASSEMBLY_PRIMITIVES` | input assembly primitives |
| 2 | `VERTEX_SHADER_INVOCATIONS` | vertex shader invocations |
| 3 | `GEOMETRY_SHADER_INVOCATIONS` | geometry shader invocations |
| 4 | `GEOMETRY_SHADER_PRIMITIVES` | geometry shader primitives |
| 5 | `CLIPPING_INVOCATIONS` | clipping invocations |
| 6 | `CLIPPING_PRIMITIVES` | clipping primitives |
| 7 | `FRAGMENT_SHADER_INVOCATIONS` | fragment shader invocations |
| 8 | `TESSELLATION_CONTROL_SHADER_PATCHES` | tessellation control shader patches |
| 9 | `TESSELLATION_EVALUATION_SHADER_INVOCATIONS` | tessellation evaluation shader invocations |
| 10 | `COMPUTE_SHADER_INVOCATIONS` | compute shader invocations |

## Step 4 · Measured: the rules of a query {background}

Five ways to break them. Each line "the layer:" names the VUID that validation layer 1.4.357 reported, and the words
quoted below are that layer's (`renders/words.out`). The measuring program's messenger returns `VK_FALSE`, as an
application's should: the layer reports, and the call goes on to the driver. That is why case 10 could crash after its
report. The tests' messenger returns `VK_TRUE`, which stops a reported call in the layer, before the driver sees it.

The run:

@terminal renders/make.out 34-47

- **No feature, no statistics pool.** "If the pipelineStatisticsQuery feature is not enabled, queryType must not be
  VK_QUERY_TYPE_PIPELINE_STATISTICS" (00791). The device must be made with it; Step 8 shows how.
- **One active query a type.** A second occlusion query begun inside the first: "queryPool must have been created with
  a queryType that differs from that of any queries that are active within commandBuffer" (01922).
- **No feature, no `PRECISE`.** 00800: the flag needs `occlusionQueryPrecise`, and only an occlusion query takes it.
- **Begun and ended in the same place.** Begun before the rendering, ended inside it: "the corresponding
  vkCmdBeginQuery* command must have been called previously within the same subpass" (07007).
- **Ended without being begun.** 01923, "All queries used by the command must be active"; then the program crashed on
  this GPU, signal 11. Case 11 is the same program with the layer off: it crashed the same way, and with no layer nothing was reported. So
  the layer's message, which came before the crash, is the only explanation the program gives.

## Step 5 · What the framework decides {background}

- **The order of the values.** A statistic's value comes after those of the asked-for bits below it (Step 3), and a
  query writes as many as there are bits: both worked out from the flags, never assumed.
- **A pool of either kind**, refusing a pool of nothing, a statistics query of no statistics, and statistics on a GPU
  without the feature.
- **Record, then read without waiting**, with each query's availability, as Lesson 80's timer does: a query that has
  not been ended, or not run, has no values.
- **Culling's decision.** A renderer reads last frame's occlusion queries while it records this frame. One that came
  back with fewer samples than a threshold is skipped this frame; one with no answer yet is drawn.

@figure culling

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Profiling/Queries.cpp` (new) | the statistics' order and names; the pools; the decision; recording and reading; the copy on the GPU | 7 to 11 |

The file starts as frg/src/README.md shows: the module's `Pch.hpp`, then its own header, `Profiling/Queries.hpp`.
`Queries.hpp` only names the `Device` class, so the file also includes the header that defines it (Step 8 asks a
device for its handles), the one that defines `FRG_ASSERT` (Step 10), and the one that defines `Buffer` (Step 11 asks a buffer for its
size and usage). Its functions go inside the module's
namespace, `FRG::Profiling`, with two `using namespace` lines above it for the other modules they use: `FRG::Core`,
for `Result`, `Error` and `UniqueHandle`, and `FRG::Devices`, for `Device`.

`Queries.hpp` is given, with `QueryPool`. Run `TestEngine.bat 81` (Linux: `./TestEngine.sh 81`) before writing
anything. All 13 tests wait:

@terminal sim/step-0.txt 3-32

# Part 3 · Build it

## Step 7 · The statistics {quick} `uint32_t StatisticsCount(VkQueryPipelineStatisticFlags flags) noexcept;   std::optional<uint32_t> StatisticIndex(VkQueryPipelineStatisticFlags flags, VkQueryPipelineStatisticFlagBits statistic) noexcept;   const char* StatisticName(VkQueryPipelineStatisticFlagBits statistic) noexcept;`

@job
Three small functions about the statistics a statistics query counts (Step 3). `StatisticsCount`: how many values one
query writes for a set of statistics flags. `StatisticIndex`: where one statistic's value is among them, or nothing
when the flags do not ask for it. `StatisticName`: a statistic's name, as a profiler shows it. They go in the new
`Queries.cpp`, in `frg/src/Profiling/`. No Vulkan call; none can fail.

@idea
1. **One value a bit asked for.** A statistics query writes one value for each bit set in its flags (Step 3 asked for
   seven statistics and read seven values a query). So the number of values is the number of bits set: nothing else
   decides it. The standard library counts the bits of an unsigned integer in one call, and the flags are one.
2. **In the order of the bits.** The values come lowest bit first (Step 3: in the dispatch, the vertex
   shader's 0 came before the compute shader's 512; the figure there draws the rule). So the values before a statistic's own are those of the asked-for
   bits below it, and its place is how many of those there are.
3. **A mask of the bits below.** A statistic is a single bit. That bit minus one is a number whose bits are every bit
   below it, and nothing else: bit 7 is 128, and 127 is bits 0 to 6. Keep only those bits of the flags, count them with
   `StatisticsCount` (station 1), and the count is the place. One question comes first: when the flags do not hold the
   statistic, it has no place, and the answer is nothing.
4. **A name for people.** A profiler shows these values to people, so each of the eleven statistics gets its name in
   words, the third column of Step 3's table, word for word; the enum's names are for code. Any other value is `"unknown"`: a bit no
   statistic has (the test tries bit 30), and also the three statistics that extensions add (Step 3), which FRG does
   not name. A string literal lasts as long as the program, so returning a pointer to one is
   safe.
5. **Nothing can fail.** Counting bits and choosing a string call nothing that can fail, which is why the header
   declares all three `noexcept`. The definitions say `noexcept` too: GCC refuses a definition whose exception
   specification differs from its declaration's (g++ 13.3.0 on a two-line example, `renders/gcc.out`; MSVC was not
   tried here).

@plan
1. In `Queries.cpp`, `StatisticsCount`: return the number of bits set in the flags, as a `uint32_t`.
2. `StatisticIndex`: if the flags and the statistic have no bit in common, return nothing.
3. Otherwise make the mask of the bits below the statistic (the statistic minus one), keep only those bits of the
   flags, and return `StatisticsCount` of what is left.
4. `StatisticName`: choose by the statistic. For each of the eleven statistics, return its name from Step 3's table;
   for any other value, return `"unknown"`.

@rules
`StatisticsCount` is the number of bits set in the flags | the header: "the values a statistics query writes for one query". The tests: no flags, 0; six statistics, 6; compute alone, 1. A count one too few is caught (`renders/mutations.out`).
`StatisticIndex` is nothing when the flags do not hold the statistic | the header: "nullopt when flags does not ask for it". The test asks where clipping primitives are among vertex and compute shader invocations. Leaving the check out is caught (`renders/mutations.out`).
otherwise it is the number of the flags' bits below the statistic's own | the header: "the number of bits of flags below it", because the values of those bits come first (station 2). The tests: among six, input assembly vertices at 0 and fragment shader invocations at 5; among vertex and compute shader invocations, compute at 1 (Step 3's dispatch). Counting the bits above instead, and counting the statistic's own bit too, are each caught (`renders/mutations.out`).
`StatisticName` gives each of Vulkan 1.0's eleven statistics the name in the third column of Step 3's table, word for word, and any other value `"unknown"` | the header: "as a profiler shows it ... "unknown" for any other value". The test compares all eleven strings, and a bit no statistic has (bit 30). A name given to the wrong bit, a name with a word missing, and an empty string for "unknown" are each caught (`renders/mutations.out`).

@checks

@hint
`std::popcount` (`<bit>`, which the module's `Pch.hpp` already includes) counts the bits set in an unsigned integer, and `VkQueryPipelineStatisticFlags` is one;
it returns an `int`, so cast it. `StatisticName` is a `switch` on the statistic, with `default` for "unknown"; it
returns string literals, which live for the whole program.

@pseudo
StatisticsCount(flags) = the number of bits set in flags

StatisticIndex(flags, statistic):
    if flags AND statistic is 0: return nothing
    return StatisticsCount(flags AND (statistic - 1))

StatisticName(statistic), by statistic:
    INPUT_ASSEMBLY_VERTICES       "input assembly vertices"
    INPUT_ASSEMBLY_PRIMITIVES     "input assembly primitives"
    VERTEX_SHADER_INVOCATIONS     "vertex shader invocations"
    GEOMETRY_SHADER_INVOCATIONS   "geometry shader invocations"
    GEOMETRY_SHADER_PRIMITIVES    "geometry shader primitives"
    CLIPPING_INVOCATIONS          "clipping invocations"
    CLIPPING_PRIMITIVES           "clipping primitives"
    FRAGMENT_SHADER_INVOCATIONS   "fragment shader invocations"
    TESSELLATION_CONTROL_SHADER_PATCHES
                                  "tessellation control shader patches"
    TESSELLATION_EVALUATION_SHADER_INVOCATIONS
                          "tessellation evaluation shader invocations"
    COMPUTE_SHADER_INVOCATIONS    "compute shader invocations"
    any other value               "unknown"

@mine

@seen

## Step 8 · The pools {think} `static Core::Result<QueryPool> CreateOcclusion(const Devices::Device& device, uint32_t count);   static Core::Result<QueryPool> CreateStatistics(const Devices::Device& device, uint32_t count, VkQueryPipelineStatisticFlags statistics);`

@job
A `QueryPool` owns one Vulkan query pool, of occlusion queries or of [[pipeline]] statistics queries. `CreateOcclusion`
makes one of `count` occlusion queries, each writing one value. `CreateStatistics` makes one of `count` statistics
queries, each counting the statistics asked for and writing a value for each. Both refuse a pool of no queries with
`InvalidArgument`; `CreateStatistics` refuses no statistics the same way, and a GPU without the
`pipelineStatisticsQuery` feature with `FeatureUnsupported`. Their small companions: the pool's deleter, `Handle`,
`Count` and `ValuesPerQuery`.

@idea
1. **Refuse what is wrong before Vulkan sees it.** A pool of 0 queries, of either kind, or a statistics query of no
   statistics, is a mistake in the program, not a pool: Vulkan forbids a pool of 0 queries
   (`VUID-VkQueryPoolCreateInfo-queryCount-02763`), and a query that counts nothing has no use. Returning
   `InvalidArgument` (Lesson 10's `Error`, in the `Result`) says so in words, where a call to Vulkan would only draw a
   message from the layer.
2. **Ask the GPU for the feature.** A statistics pool needs the `pipelineStatisticsQuery` feature (Step 4, case 6:
   `VUID-VkQueryPoolCreateInfo-queryType-00791`). `Device::PhysicalHandle()` (Lesson 10, Step 28) gives the GPU the
   device was made on, and `vkGetPhysicalDeviceFeatures` fills in what that GPU has. Without the feature no device on
   that GPU can make a statistics pool: `FeatureUnsupported`. Whether this device was made with the feature, the device
   cannot say; enabling it is the caller's part (after the rules).
3. **One helper makes the Vulkan pool.** The two kinds differ in two numbers given to Vulkan: the query type, and the
   statistics to count (none for occlusion). Everything else is the same: the create info, the call to
   `vkCreateQueryPool` with `Device::Handle()` (Lesson 10, Step 28: the `VkDevice`), and its failure, `VulkanCallFailed`
   with the call's `VkResult`. So one helper of the file's own does it, and both functions call it.
4. **Owned at once.** The moment the helper hands back a pool, a `UniqueHandle` (Lesson 01) takes it, with a deleter
   holding the device's handle: from then on the pool is destroyed when the `QueryPool` is, and only if it holds one
   (Lesson 01, Step 5). `Create` functions are members, so they may use `QueryPool`'s private default constructor, as
   `GpuTimer::Create` does (Lesson 80, Step 9).
5. **Keep what later steps need.** The device's handle (Step 10's read calls Vulkan with it); the type (Step 10's
   `Begin` asks it); the number of queries; and the values a query writes: 1 for occlusion, and for statistics the
   number of statistics, `StatisticsCount` (Step 7). That last number is a caller's size of each answer; with one more word for the
   availability, it is the stride of every read (Step 10).
6. **The deleter.** It destroys the pool with the device it holds, and calls nothing when it holds no device or is given
   no pool: `vkDestroyQueryPool` needs a valid device (`VUID-vkDestroyQueryPool-device-parameter`), and with no pool
   there is nothing to destroy. It is Lesson 80's `GpuTimer` deleter again.

@plan
1. The pool's deleter: if it is given a pool and holds a device, destroy the pool with `vkDestroyQueryPool`.
2. In an unnamed namespace, a helper given the device, a query type, a count and the statistics: fill a
   `VkQueryPoolCreateInfo` with the three, and call `vkCreateQueryPool` with the device's handle. If the call fails,
   return a `VulkanCallFailed` error that names `vkCreateQueryPool` and holds its result; otherwise return the pool.
3. `CreateOcclusion`: if the count is `0u`, return `InvalidArgument`. Call the helper with
   `VK_QUERY_TYPE_OCCLUSION`, the count and no statistics; if that fails, return its error.
4. Make an empty `QueryPool`. Give it the pool, in a `UniqueHandle` whose deleter holds the device's handle; keep the
   device's handle, the type, the count, and `1u` as the values a query. Return it.
5. `CreateStatistics`: if the count is `0u`, or no statistics are asked for, return `InvalidArgument`. Ask
   `vkGetPhysicalDeviceFeatures` about the device's GPU; if it lacks `pipelineStatisticsQuery`, return
   `FeatureUnsupported`.
6. Call the helper with `VK_QUERY_TYPE_PIPELINE_STATISTICS`, the count and the statistics; if that fails, return its
   error. Then as in 4, with the statistics type, and `StatisticsCount` of the statistics as the values a query.
7. `Handle()`, `Count()` and `ValuesPerQuery()` return the pool's handle, the count and the values a query.

@rules
0 queries is `InvalidArgument`, for both kinds, and so are statistics of none | the header: "InvalidArgument for 0 queries or no statistics". Refused before Vulkan, which forbids a pool of 0 queries (`VUID-VkQueryPoolCreateInfo-queryCount-02763`). The test expects the code for all three. An occlusion pool of 0 accepted, and no statistics accepted, are each caught (`renders/mutations.out`); a statistics pool of 0 accepted has no mutation, so that one is checked by the test alone.
a GPU without `pipelineStatisticsQuery` (its `vkGetPhysicalDeviceFeatures`) is `FeatureUnsupported` | the header: "FeatureUnsupported when the GPU does not have the feature". Step 4: a statistics pool needs the feature, and a GPU without it can never make one. The tests run only on a GPU with the feature, so leaving this check out passes every one of them (`renders/mutations.out`): checked only by reading your code.
the Vulkan pool is made of the type, the count and, for statistics, the statistics; a failed `vkCreateQueryPool` is `VulkanCallFailed` | the header: "VulkanCallFailed with vkCreateQueryPool's VkResult". A statistics pool made without its statistics is caught: four tests fail (`renders/mutations.out`). No test makes the creation fail: that half is checked only by reading it.
the pool keeps the pool, the device's handle, the type, the count, and the values a query: 1 for occlusion, `StatisticsCount` of the statistics for statistics; `Handle`, `Count` and `ValuesPerQuery` return them | the header: "The values one query writes: 1 for occlusion, StatisticsCount of the statistics for statistics". The test reads a count of 4 and 1 value from an occlusion pool, a count of 2 and 6 values from a statistics pool, and a handle that is not null. Values of 0 for occlusion, 1 for statistics, a count not kept (that run crashed; Step 11), and a type not kept (which Step 10's `Begin` asks) are each caught (`renders/mutations.out`).
the deleter destroys the pool with the device it holds, and calls `vkDestroyQueryPool` only when it has both a device and a pool | Vulkan: `vkDestroyQueryPool` needs a valid device (`VUID-vkDestroyQueryPool-device-parameter`); a null pool would be allowed (`VUID-vkDestroyQueryPool-queryPool-parameter`), but then there is nothing to destroy. A deleter that never destroys is caught: when the tests' device is destroyed, validation layer 1.4.357 reports `VUID-vkDestroyDevice-device-05137`, the device's "leaked objects that have not been destroyed", which are the test's query pools, and seven tests fail (`renders/mutations.out`; that run's whole output, with the layer's messages, is `renders/keep_never.out`, and its handles differ from run to run). The check for a device cannot be seen: a `UniqueHandle` never calls its deleter without a pool, and every deleter here is given the device, so dropping the check passes every test (`renders/mutations.out`): checked only by reading it.

@p
**What the caller does.** A GPU that has the feature does not give it to a device unasked: Step 4's case 6 was such a
device, and the layer reported 00791. The caller enables it when the device is made, with a
`VkPhysicalDeviceFeatures2` chained through `DeviceBuilder::AddExtensionStruct` ([Lesson 06](lesson:6#step-15)). This
is how this lesson's tests make their device (`MakeQueryKit` in `Test81Queries.cpp`; `occlusionQueryPrecise` is there
for `PRECISE`):

```
    static VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    features.features.pipelineStatisticsQuery = VK_TRUE;
    features.features.occlusionQueryPrecise = VK_TRUE;
    return FRG::Test::MakeKit([](DeviceBuilder& b) { b.AddExtensionStruct(&features); });
```

`static` because the test's lambda captures nothing: a lambda without captures cannot use a local variable of
`MakeQueryKit`, and it can use a static one.

@checks The pools' test needs a GPU with `pipelineStatisticsQuery` and `occlusionQueryPrecise`, and is skipped, saying so, without them; so are the six of Step 10 and the two of Step 11.

@hint
Lesson 80's `GpuTimer` has the same shape: a private default constructor that `Create` may use, and the pool in a
`UniqueHandle<VkQueryPool, PoolDeleter>`. `Device` is defined in `Devices/Device.hpp`. The helper can return a
`Result<VkQueryPool>`; `return pool.GetError();` passes its failure on. The feature: `vkGetPhysicalDeviceFeatures` of
`device.PhysicalHandle()`, into a `VkPhysicalDeviceFeatures`.

@pseudo
PoolDeleter(handle):
    if handle and owner: vkDestroyQueryPool(owner, handle)

MakePool(device, type, count, statistics):     (an unnamed namespace)
    info = VkQueryPoolCreateInfo: sType, queryType = type,
           queryCount = count, pipelineStatistics = statistics
    result = vkCreateQueryPool(device, &info, ..., &pool)
    on failure: return Error(VulkanCallFailed, "vkCreateQueryPool", result)
    return pool

CreateOcclusion(device, count):
    if count == 0: return Error(InvalidArgument, "a pool of 0 queries")
    pool = MakePool(device, OCCLUSION, count, 0)
    on failure: return its error
    out: pool_ owns it (its deleter holding the device's handle),
         device_, type_ = OCCLUSION, count_ = count, values_ = 1
    return out

CreateStatistics(device, count, statistics):
    if count == 0: return Error(InvalidArgument, "a pool of 0 queries")
    if statistics == 0:
        return Error(InvalidArgument,
                     "a statistics query of no statistics")
    features = vkGetPhysicalDeviceFeatures(the physical device)
    if not features.pipelineStatisticsQuery:
        return Error(FeatureUnsupported, "the GPU does not have the"
                     + " pipelineStatisticsQuery feature")
    pool = MakePool(device, PIPELINE_STATISTICS, count, statistics)
    on failure: return its error
    out: as for occlusion, but type_ = PIPELINE_STATISTICS,
         values_ = StatisticsCount(statistics)
    return out

Handle = the pool's handle;  Count = count_;  ValuesPerQuery = values_

@mine

@seen

## Step 9 · Seen or not {quick} `bool IsVisible(const std::optional<uint64_t>& samples, uint64_t threshold = 1u) noexcept;`

@job
Occlusion culling's decision (Step 5): given last frame's occlusion count for an object, or nothing when its query has
no answer yet, say whether to draw the object this frame. Draw it unless its count came back below `threshold`, which
is 1 unless given.

@idea
1. **No answer: draw.** The two possible mistakes cost differently. Drawing an object that turned out hidden costs one
   draw; leaving out one that is seen leaves a hole in the frame for a frame. So an object whose query has not come
   back is drawn.
2. **An answer: compare it with the threshold.** At least `threshold` samples, and the object is drawn; fewer, and it
   is skipped this frame. Step 5's figure is that decision, from one frame to the next.
3. **The threshold.** The header gives it a default of 1, which keeps everything that showed at all; a caller may ask
   for more, as an object of a few samples may not be worth its draw. A threshold above 1 needs a query begun with
   `PRECISE` (Step 2): without it a count only tells zero from not zero. The default is the header's, so the
   definition does not repeat it: GCC refuses a default argument given twice (g++ 13.3.0 on a two-line example,
   `renders/gcc.out`; MSVC was not tried here).
4. **Nothing can fail.** It is one comparison, and the header declares it `noexcept`.

@plan
1. In `IsVisible`: if the samples hold no value, return true.
2. Otherwise return whether the value is at least the threshold.

@rules
no answer is `true` | the header: "A query not yet available (nullopt) counts as visible: an object is never left out for lack of an answer". The test expects it. An answer of nothing read as hidden is caught (`renders/mutations.out`).
an answer is visible when it is at least `threshold` | the header: "draw it unless its query came back with fewer than threshold samples". The test: 0 hides and 1 shows at the default; at a threshold of 16, 15 hides and 16 shows. "More than", in place of "at least", is caught (`renders/mutations.out`).

@checks

@hint
A `std::optional` tests as a `bool`, and `*samples` is its value.

@pseudo
if samples has no value: return true
return the value >= threshold

@mine

@seen

## Step 10 · Recording and reading {think} `void Reset(VkCommandBuffer cmd) const;   void Begin(VkCommandBuffer cmd, uint32_t query, bool precise = false) const;   void End(VkCommandBuffer cmd, uint32_t query) const;   Result<std::vector<std::optional<std::vector<uint64_t>>>> Read() const;`

@job
What uses a pool. `Reset` records the reset of every query of the pool. `Begin` and `End` record the start and the end
of one query around some commands; `Begin` can ask an occlusion query for the exact count (`precise`). `Read` returns
each query's values, or nothing for a query that has no answer: not ended, or not yet run. Two mistakes are bugs,
reported with `FRG_ASSERT`: a query past the last, for which nothing is recorded, and `precise` asked of a statistics
pool, whose query then begins without it. `Read` fails, with `VulkanCallFailed`, only on a real error.

@idea
1. **Reset them all, once.** A query is reset before it is begun (Step 1), as Lesson 80's timestamps are. One reset of
   the whole pool, recorded before any query is begun, covers every query.
2. **A query past the last: report it, record nothing.** That is a bug in the program, and `FRG_ASSERT` reports it
   where it was made ([Lesson 05](lesson:5#step-18): a Critical line in the log, then a test's handler, if one is set,
   which lets the program go on; with none, the program stops). Because the program may go on, the function then returns before
   Vulkan records a query that is not there (`VUID-vkCmdBeginQuery-query-00802`, `VUID-vkCmdEndQuery-query-00810`).
   `Begin` and `End` alike; Lesson 80's `GpuTimer::Begin` has the same effect (Step 9 there).
3. **`PRECISE` only on occlusion.** Only an occlusion query takes the flag (Step 4: 00800). Asked of a statistics pool,
   it is a bug: report it, then begin the query anyway, without the flag, so that the `End` after it is not a second
   error. On an occlusion pool the flag is passed when asked: only with it is a count above 1 promised to be the real
   count (Step 2). `Begin` cannot ask whether the device was made with `occlusionQueryPrecise`: enabling it is the
   caller's part, as `pipelineStatisticsQuery` is in Step 8. Without it, `PRECISE` is 00800 (Step 4, case 8).
4. **One read of every query, never waiting.** `vkGetQueryPoolResults` reads them all at once. Culling reads last
   frame's answers while it records this frame, so the read must not stop the CPU for the GPU; and the specification
   promises no end to a wait for a query that is never begun ([Lesson 80](lesson:80#step-10)). So: 64-bit values, the
   availability asked for, no wait.
5. **What comes back, word by word.** For each query, its values, then one more word: its availability, which Vulkan
   writes "directly after the results of each query". So a query takes the values a query (Step 8 kept them) and one,
   and that is the stride. `VK_SUCCESS` and `VK_NOT_READY` are both answers: `VK_NOT_READY` says some queries have no
   answer yet, which their availability words then show. Any other result is a real error.
6. **Each query's answer.** One entry a query. An availability that is not 0: the answer is the query's values; 0: the
   answer is nothing. The figure is two reads the tests make.

@figure read_words

@plan
1. `Reset`: record one `vkCmdResetQueryPool` of this pool, from query `0u`, for every query of it.
2. `Begin`: if the query is not below the count, report it with `FRG_ASSERT` and return.
3. Report it with `FRG_ASSERT` when the exact count is asked of a pool that is not of occlusion queries.
4. Record `vkCmdBeginQuery` of the query: with `VK_QUERY_CONTROL_PRECISE_BIT` when the exact count is asked and the
   pool is of occlusion queries, and with no flag otherwise.
5. `End`: the same check of the query as in `Begin`, then record `vkCmdEndQuery` of it.
6. `Read`: make room for as many 64-bit words as the count times (the values a query and one). Call
   `vkGetQueryPoolResults` once, with the device's handle kept in Step 8, for every query, into that room, with a
   stride of the values a query and one, in bytes, and the flags `VK_QUERY_RESULT_64_BIT` and
   `VK_QUERY_RESULT_WITH_AVAILABILITY_BIT`.
7. If the result is neither `VK_SUCCESS` nor `VK_NOT_READY`, return a `VulkanCallFailed` error that names
   `vkGetQueryPoolResults` and holds the result.
8. Make one entry for each query, each nothing. For each query, look at its words: if the word after its values is not
   0, its entry is its values. Return the entries.

@rules
`Reset` records one `vkCmdResetQueryPool` of all `Count()` queries | the header: "Records the reset of every query, before any of them is begun". The test of a reset reads every query as nothing after it; a reset of one query fails four tests (`renders/mutations.out`).
`Begin` and `End` of a query not below `Count()`: `FRG_ASSERT`, and return without recording anything | the header: "A query past the last: FRG_ASSERT, and nothing is recorded". Vulkan forbids such a query (`VUID-vkCmdBeginQuery-query-00802`, `VUID-vkCmdEndQuery-query-00810`). The test counts one assertion for `Begin(2)` of a pool of 2 and a second for `End(2)`. A bound one too far, and a `Begin` or an `End` that records after its assertion, are each caught (`renders/mutations.out`).
`Begin` with `precise` on a statistics pool: `FRG_ASSERT`, then the query begun without the flag | the header: "precise on a statistics pool, which must not have the flag (VUID-vkCmdBeginQuery-queryType-00800): FRG_ASSERT, and the query is begun without it". The test counts a third assertion there, none for the `End` after it, and the layer reports nothing. The flag passed on, and no assertion, are each caught (`renders/mutations.out`).
`Begin` on an occlusion pool passes `VK_QUERY_CONTROL_PRECISE_BIT` when `precise`, and no flag otherwise | the header: "precise asks an occlusion query for the exact count". The flag always passed is caught, but only through the statistics pools, where Vulkan forbids it (00800): the three tests that fail there all use a statistics pool, and the occlusion test passes (`renders/mutations.out`). On an occlusion pool that did not ask for it, the flag breaks no rule on the tests' device, which has `occlusionQueryPrecise`, and changes no count on the course's GPU: no flag otherwise is checked only by reading it. The occlusion test begins its third query precise, but on the course's GPU every count was exact without the flag (Step 2), so never passing it passes every test (`renders/mutations.out`): that half too is checked only by reading it.
`Read` makes one `vkGetQueryPoolResults` of all the queries, with `VK_QUERY_RESULT_64_BIT` and `VK_QUERY_RESULT_WITH_AVAILABILITY_BIT`, without `VK_QUERY_RESULT_WAIT_BIT`, and a stride of `ValuesPerQuery() + 1` 64-bit words | the header: "Read with 64-bit values and VK_QUERY_RESULT_WITH_AVAILABILITY_BIT, without VK_QUERY_RESULT_WAIT_BIT". A stride with no room for the availability is caught (`renders/mutations.out`). The test of a query never begun reads on a thread of its own and fails after 10 seconds ("Read had not returned after 10 seconds"); on the course's GPU a read that waits returned all the same, so it passes there (`renders/mutations.out`): no `WAIT` is checked only by reading it.
`VK_SUCCESS` and `VK_NOT_READY` are both answers; any other result is `VulkanCallFailed` | the header: "VulkanCallFailed with vkGetQueryPoolResults' VkResult when it is an error (VK_NOT_READY is not one)". The tests of a query never begun and of a reset expect a result, not an error; `VK_NOT_READY` taken for an error is caught (`renders/mutations.out`). No test makes the read fail: that half is checked only by reading it.
a query's availability is the word after its values; not 0, the query's answer is all its values; 0, it is nothing | the specification: "an extra availability or status value written directly after the results of each query"; the header: "nullopt for a query that is not available". The tests read one value a query of occlusion (1024, 0, 512, 0, as Step 2 measured), six a query of statistics, two of a dispatch (0, then 512), and nothing for a query never begun. The availability ignored, and only the first value kept, are each caught (`renders/mutations.out`).
the result has one entry per query | the occlusion test checks the size. One entry too many is caught (`renders/mutations.out`).

@checks The test of a query never begun reads on a thread of its own, so a `Read` that waits fails that test after 10 seconds instead of stopping every test after it. The test of the bugs records into a command buffer it never submits.

@hint
`vkCmdResetQueryPool`, `vkCmdBeginQuery` (its flags a `VkQueryControlFlags`), `vkCmdEndQuery`, `vkGetQueryPoolResults`.
Inside an `if (query >= count_)`, `FRG_ASSERT(query < count_, ...)` is always false, so it always reports. A query's
answer is a `std::vector<uint64_t>` made from its `values_` words.

@pseudo
Reset(cmd) = vkCmdResetQueryPool(cmd, pool, 0, count_)

Begin(cmd, query, precise):
    if query >= count_:
        FRG_ASSERT(query < count_, "Begin: a query past the pool's last")
        return
    FRG_ASSERT(not precise or type_ is OCCLUSION,
               "Begin: PRECISE asked of a statistics query")
    flags = PRECISE if precise and type_ is OCCLUSION, else none
    vkCmdBeginQuery(cmd, pool, query, flags)

End(cmd, query):
    if query >= count_:
        FRG_ASSERT(query < count_, "End: a query past the pool's last")
        return
    vkCmdEndQuery(cmd, pool, query)

Read():
    stride = values_ + 1           (the values, then the availability)
    words = stride * count_ numbers of 64 bits
    result = vkGetQueryPoolResults(device_, pool, 0, count_,
                 the size of words in bytes, words,
                 stride * 8 bytes, 64_BIT | WITH_AVAILABILITY)
    if result is neither VK_SUCCESS nor VK_NOT_READY:
        return Error(VulkanCallFailed, "vkGetQueryPoolResults", result)
    results = count_ entries, each nothing
    for each query q:
        at = the words from stride * q
        if at[values_] is not 0:
            results[q] = the values_ words from at
    return results

@mine

@seen

## Step 11 · Copied on the GPU {think} `VkDeviceSize ResultStride() const noexcept;   void RecordCopyResults(VkCommandBuffer cmd, const Resources::Buffer& buffer, VkDeviceSize offset, uint32_t firstQuery = 0u, uint32_t count = kToTheLast) const;`

@job
What a GPU pass that decides from queries needs. `ResultStride` gives the bytes one query takes: its values, then its
availability, 8 bytes each. `RecordCopyResults` records a copy, on the GPU, of some of the pool's queries into a
buffer. The words are laid out as `Read` reads them: query after query, each its values and then its availability.
The copy starts at query `firstQuery`, at byte `offset` of the buffer, and copies `count` queries. A `count` of
`kToTheLast` copies every query from `firstQuery` to the pool's last. Four mistakes are bugs, reported with
`FRG_ASSERT`, and then nothing is recorded: a range outside the pool, an offset that is not a multiple of 8, words
that do not fit in the buffer, and a buffer that cannot be copied into.

@idea
1. **Why a copy on the GPU.** `Read` (Step 10) brings the answers to the CPU, a frame or two late (Step 5). A GPU pass
   that decides from them (a compute pass that culls, the count of an indirect draw) wants them in a buffer, without
   the CPU in between. `vkCmdCopyQueryPoolResults` writes them there. [Lesson 84](lesson:84) copies one occlusion
   answer with the same command, as one 32-bit value: the predicate of conditional rendering.
2. **The same words as `Read`.** The copy takes `Read`'s flags: 64-bit values, and the availability after them. It
   takes `Read`'s stride too: the values a query and one, in bytes. So a reader decodes the buffer as Step 10's figure
   shows, with query `firstQuery` first, at the offset. `ResultStride` names that stride. The caller sizes the buffer
   with it: `ResultStride()` times the number of queries, from the offset. The figure after these ideas is the buffer
   of this step's test: two copies, one from each pool.
3. **The GPU waits; the CPU must not.** `Read` never waits (Step 10, idea 4): the CPU must go on recording. The copy
   adds `VK_QUERY_RESULT_WAIT_BIT`: the GPU waits for each answer before it copies it, and the CPU goes on all the
   same. So every copied query's availability word is not 0. Vulkan also asks, whatever the flags, that each query of
   the range was made available by commands that run before the copy (`VUID-vkCmdCopyQueryPoolResults-None-08752`):
   ended, earlier in the command buffer or in one submitted before it. A query never begun has no answer to copy.
   Keeping that rule is the caller's part: the pool cannot know which queries were begun.
4. **Count to the last.** Most copies take every query from one of them to the end. `kToTheLast` (the largest
   `uint32_t`) asks for that, and the function works out `Count() - firstQuery`. It does so only when `firstQuery` is
   inside the pool. Otherwise the range is the first bug of idea 5.
5. **Four bugs, reported, and nothing recorded.** Each is a rule Vulkan states:
   - the range: `firstQuery` below `Count()` (`VUID-vkCmdCopyQueryPoolResults-firstQuery-09436`), and `firstQuery`
     plus the number not past it (`-firstQuery-09437`). Vulkan allows a copy of no query, but it copies nothing:
     asking for one is a mistake, so it is refused too;
   - the offset a multiple of 8, as 64-bit values need (`-flags-00823`);
   - the words fit in the buffer from the offset (`-dstBuffer-00824`);
   - the buffer made with `VK_BUFFER_USAGE_TRANSFER_DST_BIT` (`-dstBuffer-00825`).

   As in `Begin` (Step 10, idea 2), each is reported with `FRG_ASSERT`, and then the function returns before Vulkan
   sees the copy. All four are worked out first, so one call reports every rule it breaks.
6. **A fit without a sum that wraps.** `offset + bytes <= size` can wrap around for a huge offset, and then pass. So
   ask `offset <= size` first, and then `bytes <= size - offset`. The fit is reported only for a range inside the
   pool: outside it, the number of bytes means nothing.
7. **The reader needs a barrier.** The copy is a transfer write: `VK_PIPELINE_STAGE_2_COPY_BIT`,
   `VK_ACCESS_2_TRANSFER_WRITE_BIT`. Whatever reads the words next waits for it through a barrier:
   `Sync::RecordBufferBarrier` of the same bytes for a shader or an indirect draw ([Lesson 26](lesson:26)),
   `RecordHostReadBarrier` for the CPU. That barrier is the caller's: the function cannot know what reads next. The
   copy is recorded outside rendering (`VUID-vkCmdCopyQueryPoolResults-renderpass`).

@figure copy_words

@plan
1. `ResultStride`: return the values a query and one, times 8 bytes (the size of a 64-bit word), as a `VkDeviceSize`.
2. `RecordCopyResults`: work out the number of queries. It is the pool's count less `firstQuery` when `count` is
   `kToTheLast` and `firstQuery` is below the pool's count, and `count` otherwise.
3. Work out four answers. The range is in the pool: the first below the count, at least one query, and no more than
   the count less the first. The offset is a multiple of 8. The bytes (the stride times the number) fit from the
   offset, as idea 6 asks. The buffer's usage has `VK_BUFFER_USAGE_TRANSFER_DST_BIT`.
4. Report each answer that is false with `FRG_ASSERT`. Report the fit only when the range is in the pool.
5. If any of the four is false, return.
6. Record one `vkCmdCopyQueryPoolResults` of this pool: from `firstQuery`, of the number worked out, into the buffer's
   handle from the offset, with a stride of `ResultStride()`, and the flags `VK_QUERY_RESULT_64_BIT`,
   `VK_QUERY_RESULT_WITH_AVAILABILITY_BIT` and `VK_QUERY_RESULT_WAIT_BIT`.

@rules
`ResultStride()` is `(ValuesPerQuery() + 1) * 8` bytes | the header: "ValuesPerQuery() values and then its availability, each a 64-bit word". The copy's test expects 16 for an occlusion pool and 56 for a pool of six statistics.
the copy is `Read`'s words: from `firstQuery`, at the offset, a stride of `ResultStride()`, 64-bit values, each query's availability after its values | the header: "laid out as Read reads them". The copy's test compares every copied word with `Read`'s answer: occlusion queries 1 to 3 from byte 8, both statistics queries from byte 56. It also expects bytes 0 to 8 as the fill left them. A copy from query 0 instead of `firstQuery`, and a stride 8 bytes short, are each caught (`renders/copy_mutations.txt`).
`kToTheLast` copies every query from `firstQuery` to the last | the header: "A count of kToTheLast copies every query from firstQuery to the last". The occlusion copy gives only `firstQuery` (1) and copies 3 queries; the statistics copy gives neither and copies both.
`VK_QUERY_RESULT_WAIT_BIT` | the header: "The copy waits on the GPU for each query's answer (VK_QUERY_RESULT_WAIT_BIT)". The test expects every copied availability word not 0. On the course's GPU the copy without the flag passes all the same (`renders/copy_mutations.txt`): the flag is checked only by reading it.
a range outside the pool, an offset that is not a multiple of 8, words that do not fit, a buffer without `TRANSFER_DST`: `FRG_ASSERT` for each, then return without recording anything | the header: "Each is reported with FRG_ASSERT, and then nothing is recorded". The test of the bugs counts one assertion for each of seven broken copies, and none for an eighth that keeps every rule; the layer reports nothing, so none of them reached Vulkan. A check of the offset by 4, a fit that forgets the offset, a copy of no query let through, no check of the usage, and broken copies recorded after their assertions are each caught (`renders/copy_mutations.txt`).
the fit is worked out without a sum that can wrap | idea 6. No test makes an offset that large: checked only by reading it.

@checks The test of the bugs records into a command buffer it never submits. The copy's test runs with synchronization validation, so the barriers before and after the copy are checked too.

@hint
`vkCmdCopyQueryPoolResults`. A `Buffer` has `Size()`, `Usage()` and `Handle()`. Ask `offset <= size` before you
subtract. `FRG_ASSERT(x, ...)` reports when `x` is false: work out all four first, report them, then return once.

@pseudo
ResultStride() = (values_ + 1) * 8

RecordCopyResults(cmd, buffer, offset, firstQuery, count):
    n = count_ - firstQuery  if count is kToTheLast and firstQuery < count_
        count                otherwise
    inPool   = firstQuery < count_ and n >= 1 and n <= count_ - firstQuery
    aligned  = offset is a multiple of 8
    bytes    = ResultStride() * n
    fits     = offset <= buffer.Size() and bytes <= buffer.Size() - offset
    writable = buffer.Usage() has TRANSFER_DST
    FRG_ASSERT(inPool, "RecordCopyResults: no query, or a query past ...")
    FRG_ASSERT(aligned, "RecordCopyResults: an offset that is not ...")
    FRG_ASSERT(not inPool or fits, "RecordCopyResults: the results ...")
    FRG_ASSERT(writable, "RecordCopyResults: a buffer made without ...")
    if any of the four is false: return
    vkCmdCopyQueryPoolResults(cmd, pool, firstQuery, n, buffer.Handle(),
                              offset, ResultStride(),
                              64_BIT | WITH_AVAILABILITY | WAIT)

@mine

@seen

# Run the tests

## Step 12 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 81)
TestEngine.bat 81
REM this lesson and every one before it
TestEngine.bat 81 upto
```

@tests
A statistics query writes one value a statistic asked for | the count
A statistic's value comes after the values of the bits below it | the order
Each statistic has its name | names
Occlusion visibility: an answer of 0 hides, no answer shows | visible
Pools are made with what a query of each kind writes | the pools
An occlusion query counts the samples that passed | occlusion
A statistics query counts each stage's work, in the order of the bits | statistics
A query never begun reads as nothing, and the read does not wait for it | no answer
Compute work is counted too | compute
Reset makes every query unavailable again | reset
Begin and End refuse a query past the last, and PRECISE on a statistics query | the bugs Begin and End report
RecordCopyResults copies on the GPU what Read reads | the copy
RecordCopyResults refuses a range outside the pool, an offset off 8, and a buffer that cannot take the copy | the bugs the copy reports

**Done when** all 13 pass, and `TestEngine.bat 81 upto` passes too. Nine need a GPU with `pipelineStatisticsQuery` and
`occlusionQueryPrecise`; elsewhere they are skipped, and say so.

The maintainer made 33 small changes to the reference implementation's code for this lesson, one at a time, and ran
these tests on each (`renders/mutations.py`; its output, `renders/mutations.out`, 15 tests in each run: the 11 here and
the 4 of TestCraft.cpp, linked into every run). 29 were caught by at least one test. One of them, a statistics pool
that kept a count of 1 (Step 8), is marked CRASHED there: the pools' test failed on the count, and then the statistics
test's `Begin` of its second query reached `FRG_ASSERT` ("Begin: a query past the pool's last"), which stopped the
program (SIGABRT), so the eight tests after it did not run (that run's whole output is `renders/keep_count.out`). The four not caught
are four of the seven things the rules mark "checked only by reading it". Three cannot be seen on the course's GPU: the feature not asked about, where the GPU has
it (Step 8); `PRECISE` never passed, where every count was exact without it (Steps 2 and 10); and a read that waits,
which returned here for a query never begun (Step 10). The fourth, marked "(passes)", is not meant to be caught: the
deleter's check for a device, which no deleter here is ever without (Step 8). The other three of the seven have no mutation: a failed
`vkCreateQueryPool` (Step 8) and a failed `vkGetQueryPoolResults` (Step 10), which no test can make happen, and `PRECISE`
passed on an occlusion pool that did not ask for it (Step 10), which changes nothing these tests can see. A GPU that keeps the promise to wait
would wait for that query forever, so the test "A query never begun reads as nothing" reads on a thread of its own:
there, a read that waits fails that one test after 10 seconds instead of stopping every test after it.

The two tests of Step 11 came after those runs (26 November). Eight changes to `RecordCopyResults` were run on their
own instead (`renders/copy_mutations.txt`): seven are caught, each by one of the two. The eighth, the copy without
`WAIT`, passes on the course's GPU, as Step 11's rules say: the flag is checked only by reading it.

@box At work
Occlusion culling with queries draws each object's bounding box, depth tested and with no colour written, inside a
query, and decides from the answer a frame or two later, as Step 5 does. The delay is the price: an object hidden last
frame that comes into [[view]] this frame is skipped once, and appears a frame late. With more than one frame in flight,
each frame in flight needs a pool of its own, read before its own frame's command buffer resets it. One pool shared
by every frame would be reset by the next frame's commands, which may run on the GPU before the CPU has read last
frame's answers. The specification's advice is the same: "Applications can double-buffer query pool usage, with a pool
per frame". Statistics queries are a profiler's tool: how many fragments a pass shaded against the pixels on screen
says how much was drawn and thrown away.
@end

# Where this shows up next

- [Lesson 82](lesson:82) is indirect command buffers.
