lesson: 81
title: Occlusion and pipeline statistics queries
emoji: 👁
kind: Engine
time: about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then five steps, each tested.
shape: 4

# Warm-up

One fixit from Lesson 80, about ten minutes. A colleague's profiler times the first frame; in the second, the validation
layer reports every timestamp, and the frame's submission comes back as an error. Before you open a hint, say what must
happen to a query before each time it is written.

@fixit 80a

# Before you start

@outcome
Two more kinds of query, which count instead of timing: an occlusion query counts how much of a draw was seen, and a
pipeline statistics query counts what each stage of the pipeline did. Measured first, on the course's GPU. Then
`Queries.cpp`: the order of the statistics, a pool of either kind, occlusion culling's decision, recording and reading
the queries, and a copy of their answers made on the GPU.

**Time:** about two hours. Ten minutes of warm-up, thirty-five of reading with measurements, then five steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Queries that count {background}

**What it is for.** Many objects a renderer draws end up hidden behind others, and a hidden object costs its whole
draw. The GPU can say how much of a draw was seen, and what each stage of the pipeline did: two more kinds of query.

**Where it sits.** A query ([Lesson 80](lesson:80#step-1), Step 1) is one slot the GPU writes a result into, for the
CPU to read later; a query pool holds a fixed number of one type, numbered from 0. A query is reset before it is used,
and is *available* once its result is written. A timestamp is written at one moment. The two kinds here are *begun* by
`vkCmdBeginQuery` and *ended* by `vkCmdEndQuery`, around other commands; in between, a query is **active**: it counts
what those commands do.

The first kind counts samples. A **sample** is one point of a pixel where the GPU tests whether a triangle covers it.
With one sample a pixel, a sample is a pixel; with four, as in multisampling ([Lesson 45](lesson:45#step-1), Step 1),
each pixel is tested at four points.

An **occlusion query** counts the samples of its draws that passed every test the GPU makes on each fragment (a
pixel a triangle covers, on its way to the target). Here only one of those tests is on: the depth test ([Lesson
21](lesson:21#step-19), Step 19), which keeps a fragment only if it is nearer than the depth already stored at its
pixel.

**Two queries, by numbers.** A target of 64 by 64 pixels, one sample a pixel, its depth cleared to the farthest value
(Step 2 measures these two):

| In the command buffer | Query 0 | Query 1 | Once the GPU has run it |
|---|---|---|---|
| reset queries 0 and 1 | unavailable | unavailable | |
| begin query 0, draw a 32 by 32 square, end query 0 | ended | unavailable | query 0: 32 × 32 = 1024 samples passed |
| begin query 1, draw the same square farther away, end query 1 | ended | ended | query 1: 0: every sample failed the depth test |

**Occlusion culling** draws something cheap in an object's place inside a query, and skips the object if the count
is 0. That cheap thing is the object's **bounding box**: the smallest box that holds the object, six flat faces drawn
in place of all its triangles. The second kind, a **pipeline statistics query**, counts one number for each statistic
asked for: the vertices read, the runs of each shader, the primitives clipped.

## Step 2 · Measured: what an occlusion query counts {background}

A 64 by 64 target, its depth cleared to 1 and tested `LESS`, one draw a query (`renders/measure81.cpp`, run by
`renders/make.py`; its output is `renders/make.out`, the layer's words `renders/words.out`). It ran on lavapipe
(llvmpipe (LLVM 21.1.7, 256 bits), a GPU in software; Vulkan 1.4.318) with validation layer 1.4.357, built with MSVC
19.51; its own messenger returns `VK_FALSE`, so a reported call goes on.

@terminal renders/make.out 1-20

@figure squares

Case 1 names the GPU, the layer and the compiler, then the two features this lesson needs: the course's GPU has
both. Cases 2 and 3 count the pixels each draw covered and won the depth test: 1024 for the square in front, 0
behind it, 512 for the half not behind it, 0 off the target. With four samples a pixel every count was four times as
large: a query counts samples.

One new word: **`PRECISE`**, `VK_QUERY_CONTROL_PRECISE_BIT`, a flag given to `vkCmdBeginQuery` that asks for the
exact count. Without it, a GPU may give any number above 0 for a draw that passed some samples. On the course's GPU
every count was exact either way. So a count compared with a number above 1 needs `PRECISE`, and `PRECISE` needs the
device feature `occlusionQueryPrecise` (Step 4).

@details Deeper: the specification's words
With `PRECISE`, "an implementation must return a result that matches the actual number of samples passed"
(Vulkan-Docs tag v1.4.357, as every quotation of the specification on this page; `renders/specquotes.out` finds
each one there). Without it, "an implementation may
generate any non-zero result value for the query if the count of passing samples is non-zero", and "some
implementations may only return zero or one".
@end

## Step 3 · Measured: what a statistics query counts {background}

Seven statistics asked for, around three draws of a square of two triangles, six vertices each. One square is in
front, one behind it, and one 64 by 64, with only a 16 by 16 corner on the target. Then two statistics around a
dispatch of 8 groups of 64 invocations (a group and an invocation as in [Lesson 55](lesson:55#step-2), Step 2):

@terminal renders/make.out 21-35

Every draw read 6 vertices, made 2 triangles (the primitives) and ran the vertex shader 6 times. The fragment shader
ran once a pixel covered on the target: 1024, 256 for the corner, and 0 behind, so on this GPU the depth test ran
before the fragment shader. A draw runs no compute shader: the seventh statistic, compute shader invocations, is 0 for
each. The clipping lines count the primitives into and out of clipping ([Lesson 24](lesson:24#step-3), Step 3).

@details Deeper: the clipping counts are this GPU's
"clipping invocations" counts "the number of primitives processed by the Primitive Clipping stage", and "clipping
primitives" "the number of primitives output by the Primitive Clipping stage". How many come out is the GPU's choice:
for a primitive with at least one vertex inside the clipping volume, "the counter is incremented by one or more"; for
any other, "by zero or more". On the course's GPU every triangle counted once in and once out, even the corner square's
second triangle, whose three vertices are all off the target; another GPU may count the corner draw otherwise.
Fragments off the target are never made, on any GPU: those "which lie outside the framebuffer are not produced, nor are
they processed by any later stage of the pipeline".
@end

**The order.** A statistic is one bit of the flags. A query writes one value for each bit asked for, lowest bit first:
in the dispatch, the vertex shader's 0 (bit 2) came before the compute shader's 512 (bit 10). The figure's example is
not one of the runs: three statistics asked for, at bits 0, 2 and 7.

@figure order

Vulkan 1.0 has eleven statistics, one bit each, with the name FRG gives each one (Step 7 returns these strings).
Extensions add three more, at bits 11 to 13: task and mesh shader invocations (`VK_EXT_mesh_shader`; a test of
[Lesson 92](lesson:92) asks for the second) and one vendor's. FRG gives those three no name.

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

Five ways to break them. After each case, `the layer:` names the VUID that validation layer 1.4.357 reported; its
words are in `renders/words.out`. The program's messenger returns `VK_FALSE`, as an application's should, so the call
goes on to the driver after the report. The tests' messenger returns `VK_TRUE`, which stops a reported call in the
layer.

@terminal renders/make.out 36-49

- **No feature, no statistics pool** (00791): the device must be made with `pipelineStatisticsQuery`; Step 8 shows how.
- **One active query a type** (01922): no second occlusion query begun inside the first.
- **No feature, no `PRECISE`** (00800): the flag needs `occlusionQueryPrecise`, and only an occlusion query takes it.
- **Begun and ended in the same place** (07007): not begun before the rendering and ended inside it.
- **Ended only after being begun** (01923). Case 10 then crashed with exception 0xC0000005, an access violation: the
  process touched memory it does not own. Case 11, the same with the layer off, crashed the same way and printed
  nothing first: the layer's report is the only explanation there is.

@details Deeper: the five rules in the specification's words
@terminal renders/words.out 1-10
@end

## Step 5 · What the framework decides {background}

Steps 7 to 11 write one part each, as the figure at the top shows: the statistics' order, the pools, occlusion
culling's decision, recording and reading, and the copy on the GPU. Occlusion culling reads last frame's answers while
it records this frame:

@figure culling

# Part 2 · Where the code goes

## Step 6 · One file {background}

Steps 7 to 11 write one new file, `frg/src/Profiling/Queries.cpp`. The file starts as `frg/src/README.md` shows: the
module's `Pch.hpp` (which brings `FRG_ASSERT`, [Lesson 05](lesson:5#step-18), Step 18), then its own header,
`Profiling/Queries.hpp`. `Queries.hpp` only names the `Device` and `Buffer` classes, so the file also includes
`Devices/Device.hpp` and `Resources/Buffer.hpp`, which define them.
Its functions go inside the module's namespace, `FRG::Profiling`, with a `using namespace` line above it for each other
module they use: `FRG::Core` (for `Result`, `Error` and `UniqueHandle`) and `FRG::Devices` (for `Device`).

`Queries.hpp` is given, with `QueryPool`. Run `TestEngine.bat 81` from the `frg` folder before writing anything. All
13 tests wait:

@terminal sim/step-0.txt 4-33

# Part 3 · Build it

## Step 7 · The statistics {quick sim=7} `uint32_t StatisticsCount(VkQueryPipelineStatisticFlags flags) noexcept;   std::optional<uint32_t> StatisticIndex(VkQueryPipelineStatisticFlags flags, VkQueryPipelineStatisticFlagBits statistic) noexcept;   const char* StatisticName(VkQueryPipelineStatisticFlagBits statistic) noexcept;`

Three small functions about Step 3's statistics. `StatisticsCount`: how many values one query writes for a set of
flags. `StatisticIndex`: where one statistic's value is among them. `StatisticName`: a statistic's name, as a profiler
shows it. No Vulkan call; none can fail.

```
VkQueryPipelineStatisticFlags two = VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT     // bit 2
                                  | VK_QUERY_PIPELINE_STATISTIC_COMPUTE_SHADER_INVOCATIONS_BIT;   // bit 10
uint32_t n = StatisticsCount(two);        // n: 2: two bits set, so a query of these writes two values
std::optional<uint32_t> c = StatisticIndex(two, VK_QUERY_PIPELINE_STATISTIC_COMPUTE_SHADER_INVOCATIONS_BIT);
                                          // c: 1: one asked-for bit, bit 2, is below bit 10
std::optional<uint32_t> f = StatisticIndex(two, VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT);
                                          // f: nothing: bit 7 is not asked for
const char* name = StatisticName(VK_QUERY_PIPELINE_STATISTIC_COMPUTE_SHADER_INVOCATIONS_BIT);
                                          // name: "compute shader invocations"
```

**The contract.** `StatisticsCount` is the number of bits set in the flags. `StatisticIndex` is nothing when the flags
do not hold the statistic, and otherwise the number of the flags' bits below the statistic's own. `StatisticName` gives
each of the eleven statistics the name in Step 3's table, word for word, and any other value `"unknown"`.

More cases, each a test's. The six statistics are those the tests ask of a draw (bits 0, 1, 2, 5, 6 and 7):

| The call | Result | Why |
|---|---|---|
| `StatisticsCount(0u)` | 0 | no bit set |
| `StatisticsCount` of the six | 6 | |
| `StatisticIndex` of the six, `INPUT_ASSEMBLY_VERTICES` | 0 | bit 0: nothing below it |
| `StatisticIndex` of the six, `FRAGMENT_SHADER_INVOCATIONS` | 5 | bits 0, 1, 2, 5 and 6 are below bit 7 |
| `StatisticName` of bit 30 | `"unknown"` | no statistic has bit 30 |

@byhand
Q: The figure's flags, bits 0, 2 and 7. Where is the fragment shader's value?
A: Value 2: two asked-for bits, 0 and 2, are below bit 7.
Q: The fragment shader's bit is 128. Which number has exactly bits 0 to 6 set, the bits below it?
A: 127, the bit minus one.
Q: A mask that keeps the statistic's own bit as well as every bit below it. What is `c`?
A: 2, where 1 is right: bit 10 itself is counted. {os|Three tests fail: the order's, the statistics' and the copy's|The test of the order fails. The statistics' test then reads past the end of a query's values and crashes, and the run stops there} ("7 index: bit itself counted" in `renders/mutations.out`).
Q: The first question left out: no check that the flags hold the statistic. What is `f`?
A: 1: bit 2 is below bit 7, so a place comes back for a value the query never writes. The test of the order fails ("7 index: absent not refused").

**Also required.**

- `"unknown"` for every value without a name, the three statistics of bits 11 to 13 too: the test tries only bit 30.
- `noexcept` on all three definitions, as in the header. MSVC 19.51 refuses a definition without its declaration's,
  `error C2382: 'F': redefinition; different exception specifications` (a function of two lines, `F`).
- The name returned is a string literal: it lasts as long as the program, so the pointer stays good.

**Write** the three, in the new `Queries.cpp`.

@nudge
A function of the standard library, in `<bit>` (which the module's `Pch.hpp` includes), counts the bits set in an
unsigned integer. Which is it, and what type does it return?

@nudge
Which number has exactly the bits below a statistic's bit set, and how do you keep only those bits of the flags?

@mine

@seen Three of the 13: the count, the order and the names. The rest wait for the functions of Steps 8 to 11.

## Step 8 · The pools {think sim=8} `static Core::Result<QueryPool> CreateOcclusion(const Devices::Device& device, uint32_t count);   static Core::Result<QueryPool> CreateStatistics(const Devices::Device& device, uint32_t count, VkQueryPipelineStatisticFlags statistics);`

A `QueryPool` owns one Vulkan query pool, of occlusion or of statistics queries. `CreateOcclusion` makes one
of `count` occlusion queries, each writing one value; `CreateStatistics` one of `count` statistics queries, each
writing one value a statistic. Their companions: the pool's deleter, `Handle`, `Count` and `ValuesPerQuery`.

Its shape is Lesson 80's `GpuTimer` ([Lesson 80](lesson:80#step-9), Step 9):

- the pool in a `UniqueHandle` ([Lesson 01](lesson:1#step-5), Step 5), whose deleter, `PoolDeleter`, keeps the device's
  handle (`Device::Handle()`, [Lesson 10](lesson:10#step-28), Step 28) in its member `owner`
- a private constructor that only the `Create` functions use
- a `Result` ([Lesson 10](lesson:10#step-2), Step 2) as the answer.

One thing is new: `vkGetPhysicalDeviceFeatures` fills a `VkPhysicalDeviceFeatures` with the features of a GPU, here
`device.PhysicalHandle()`, the GPU the device was made on.

With `device` an FRG device made with both features, and `two` Step 7's two statistics:

```
Result<QueryPool> occlusion = QueryPool::CreateOcclusion(device, 4u);
                                          // occlusion: 4 occlusion queries; Count() 4, ValuesPerQuery() 1
Result<QueryPool> stats = QueryPool::CreateStatistics(device, 2u, two);
                                          // stats: 2 queries of Step 7's two statistics; ValuesPerQuery() 2
Result<QueryPool> none = QueryPool::CreateOcclusion(device, 0u);
                                          // none: InvalidArgument, "a pool of 0 queries"
```

**The contract.** `CreateOcclusion`: 0 queries is `InvalidArgument`, "a pool of 0 queries"; otherwise a pool of
`count` occlusion queries, each writing 1 value. `CreateStatistics`: 0 queries is `InvalidArgument` too, no statistics
is `InvalidArgument`, "a statistics query of no statistics", and a GPU without `pipelineStatisticsQuery` is
`FeatureUnsupported`. Otherwise a pool of `count` queries of those statistics, each writing `StatisticsCount` of them.

More cases: Vulkan forbids a pool of 0 queries (`VUID-VkQueryPoolCreateInfo-queryCount-02763`), and a query of no
statistics counts nothing, so both are refused before Vulkan is called. A failed `vkCreateQueryPool` is
`VulkanCallFailed` with "vkCreateQueryPool" and its result. Each pool keeps the pool, the device's handle, its type, the
count and the values a query: Step 10 needs all five. The deleter calls `vkDestroyQueryPool` only when it holds both a
pool and a device.

**The caller's part.** A GPU that has a feature does not give it to a device unasked: Step 4's first case was such a
device. The caller asks for both features when the device is made, with a `VkPhysicalDeviceFeatures2` given to
`DeviceBuilder::AddExtensionStruct` ([Lesson 06](lesson:6#step-15), Step 15), as the tests do. With `instance` an FRG
instance:

```
VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
features.features.pipelineStatisticsQuery = VK_TRUE;   // statistics pools allowed on the device
features.features.occlusionQueryPrecise = VK_TRUE;     // PRECISE allowed on the device
Result<Device> device = DeviceBuilder().SetPresentRequired(false).AddExtensionStruct(&features).Build(instance);
                                                       // device: made with both features
```

`CreateStatistics` can ask only whether the GPU has the feature, never whether this device was made with it.

@byhand
Q: `QueryPool::CreateStatistics(device, 2u, 0u)`?
A: `InvalidArgument`, "a statistics query of no statistics".
Q: The values a query kept as 1 for statistics too. What is `stats->ValuesPerQuery()`, and what do the tests say?
A: 1, where 2 is right. Four tests fail: the pools', the statistics', the dispatch's and the copy's ("8 statistics: values 1" in `renders/mutations.out`).
Q: A device made without `pipelineStatisticsQuery`, on the course's GPU, which has it. What does `CreateStatistics` return in an app, under FRG's messenger?
A: A pool: the GPU has the feature, so the check passes. Validation layer 1.4.357 reports `VUID-VkQueryPoolCreateInfo-queryType-00791`, and FRG's messenger lets the call go on.
Q: A deleter that never destroys. What does the layer say?
A: When each test's device is destroyed, it reports `VUID-vkDestroyDevice-device-05137`, objects not destroyed: the test's query pools. All nine GPU tests fail ("8 deleter: never destroys"; that run's whole output is `renders/keep/8_deleter_never_destroys.txt`).

**Also required.** Checked only by reading, as every test passes without them here: the feature check, the deleter's
device check ("(passes)" in `renders/mutations.out`), a failed `vkCreateQueryPool` returned, and the errors' words.
`noexcept` on the deleter's call operator, `Handle`, `Count` and `ValuesPerQuery`, as in the header.

**Write** `PoolDeleter`'s call operator, `CreateOcclusion`, `CreateStatistics`, `Handle`, `Count` and
`ValuesPerQuery`.

@details Need a reminder? An unnamed namespace
`namespace { ... }` in a `.cpp` file makes what is inside it visible only in that file: a helper of the file's own,
in no header.
@end

@nudge
The two functions make a Vulkan pool the same way, except for two numbers given to Vulkan. Which two?

@nudge
Which members does Step 10's `Read` need, that the `Create` functions must fill now?

@mine

@seen Four of the 13: the pools' test now runs too.

## Step 9 · Seen or not {quick sim=9} `bool IsVisible(const std::optional<uint64_t>& samples, uint64_t threshold = 1u) noexcept;`

Occlusion culling's decision (Step 5): given an object's count from last frame's occlusion query, or nothing when the
query has no answer yet, say whether to draw the object this frame. Drawing an object that turned out hidden costs
one draw; skipping one that is seen leaves a hole in the frame. So an object without an answer is drawn.

```
bool a = IsVisible(std::nullopt);              // a: true: no answer yet, so the object is drawn
bool b = IsVisible(uint64_t(0u));              // b: false: no sample passed
bool c = IsVisible(uint64_t(15u), 16u);        // c: false: fewer than 16
bool d = IsVisible(uint64_t(16u), 16u);        // d: true: 16 is enough
```

**The contract.** No answer is `true`. An answer is `true` when it is at least `threshold`, which is 1 unless given.

A threshold above 1 skips objects of a few samples too, which may not be worth their draw. It needs a query begun
with `PRECISE`: without it a count may be any number above 0 (Step 2). Checked only by reading: no test compares a
count made without `PRECISE` with a threshold, and on the course's GPU every count was exact either way.

@byhand
Q: `IsVisible(uint64_t(1u))`?
A: `true`: one sample is at least the default threshold of 1.
Q: `>` in place of `>=`. What are `d` and `IsVisible(uint64_t(1u))`?
A: Both `false`: an object exactly at its threshold is skipped, one sample hides at the default. The test of visibility fails ("9 visible: threshold strict" in `renders/mutations.out`).

**Also required.** The default argument stays in the header only: MSVC 19.51 refuses it given again in the definition,
`error C2572: 'G': redefinition of default argument: parameter 1` (a function of two lines, `G`). `noexcept`, as in
the header.

**Write** `IsVisible`.

@details Need a reminder? std::optional as a condition
A `std::optional` is true as a condition when it holds a value, `*` reads that value, and `std::nullopt` is one
that holds nothing.
@end

@mine

@seen Five of the 13.

## Step 10 · Recording and reading {think sim=10} `void Reset(VkCommandBuffer cmd) const;   void Begin(VkCommandBuffer cmd, uint32_t query, bool precise = false) const;   void End(VkCommandBuffer cmd, uint32_t query) const;   Result<std::vector<std::optional<std::vector<uint64_t>>>> Read() const;`

`Reset` records the reset of every query of the pool; `Begin` and `End` the start and the end of one query. `Read`
returns each query's values, or nothing for a query without an answer, and never waits: culling reads last frame's
answers while it records this frame ([Lesson 80](lesson:80#step-10), Step 10, has the same read).

As there, `vkGetQueryPoolResults` with `VK_QUERY_RESULT_64_BIT` and `VK_QUERY_RESULT_WITH_AVAILABILITY_BIT` writes, for
each query, its values and then one word, its availability: not 0 when the query has an answer. Two reads the tests
make:

@figure read_words

`FRG_ASSERT(condition, message)` ([Lesson 05](lesson:5#step-18), Step 18) reports a broken condition through the
handler set; a test's handler counts it and lets the program go on. `ImmediateSubmit` ([Lesson 15](lesson:15#step-16),
Step 16) records, submits and waits. With `stats` Step 8's pool of 2 queries, `pool` a command pool, and `pipeline` a
compute pipeline whose groups have 64 invocations:

```
Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
    stats.Reset(cb);                                   // queries 0 and 1: reset, when this runs
    stats.Begin(cb, 0u);                               // query 0: active
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);   // 64 invocations a group
    vkCmdDispatch(cb, 8u, 1u, 1u);                     // 8 groups: 512 invocations
    stats.End(cb, 0u);                                 // query 0: ended. Query 1 is never begun
});                                                    // ran: success
Result<std::vector<std::optional<std::vector<uint64_t>>>> r = stats.Read();
                                                       // r: 2 entries: [0] 0 and 512; [1] nothing
```

**The contract.** `Reset`: one `vkCmdResetQueryPool` of all `Count()` queries. `Begin` and `End`: one `vkCmdBeginQuery`
and one `vkCmdEndQuery` of query `query`; `Begin` passes `VK_QUERY_CONTROL_PRECISE_BIT` when `precise` and the pool is
of occlusion queries. `Read`: one `vkGetQueryPoolResults` of every query, 64-bit, with availability, a stride of
`ValuesPerQuery() + 1` words; each entry is the query's values when its availability is not 0, and nothing otherwise.

More cases:

- A query not below `Count()`: `Begin` asserts "Begin: a query past the pool's last", `End` "End: a query past the
  pool's last", and nothing is recorded, since Vulkan forbids it (`VUID-vkCmdBeginQuery-query-00802`,
  `VUID-vkCmdEndQuery-query-00810`).
- `precise` on a statistics pool, which must not have the flag (Step 4, 00800): `Begin` asserts "Begin: PRECISE asked
  of a statistics query", then begins the query without the flag. So the `End` after it is no second mistake.
- `VK_SUCCESS` and `VK_NOT_READY` (some queries have no answer yet) are both answers;
  any other result is `VulkanCallFailed` with "vkGetQueryPoolResults" and the result.

`Begin` cannot ask whether the device was made with `occlusionQueryPrecise`: that is the caller's part, as in Step 8.

@byhand
Q: `stats.Begin(cb, 2u)` on this pool of 2, recorded and never submitted. What happens?
A: One assertion, "Begin: a query past the pool's last", and nothing is recorded: the layer, which checks each command as it is recorded, says nothing.
Q: `stats.Begin(cb, 0u, true)`, then `stats.End(cb, 0u)`?
A: One assertion, at `Begin`, "Begin: PRECISE asked of a statistics query"; the query begins without the flag, so the layer says nothing and `End` asserts nothing. A `Begin` that passes the flag on anyway draws `VUID-vkCmdBeginQuery-queryType-00800` from the layer (1.4.357), and the test of the bugs fails ("10 begin: precise on statistics passed").
Q: `VK_NOT_READY` treated as an error. What is `r`?
A: `VulkanCallFailed`: query 1 has no answer, so the call returns `VK_NOT_READY`. Two tests fail ("10 read: not ready an error").
Q: In the read of `stats`, which word is query 1's availability?
A: Word 5: 3 words a query, so query 1's are words 3 to 5, its availability last.
Q: `Read` right after a submission of `stats.Reset(cb)` alone?
A: Two entries, both nothing: every query reset, none ended. A `Read` that ignores the availability gives both an answer ("10 read: availability ignored").

**Also required.** Checked only by reading, because every test passes without them on the course's GPU:

- no `WAIT` (a read that waits returned here even for a query never begun: "10 read: waits (passes)")
- `PRECISE` passed when an occlusion query asks for it (every count here was exact without it, Step 2: "10 begin:
  precise never (passes)")
- no flag otherwise
- the failure of `vkGetQueryPoolResults` (no test makes it fail).

One entry a query, no more: one too many is caught ("10 read: one entry too many").

**Write** `Reset`, `Begin`, `End` and `Read`.

@nudge
How many 64-bit words does one query take in `Read`'s buffer, and which of them says whether it has an answer?

@nudge
Under a handler that lets the program go on, what must `Begin` do after the assertion for a query past the last?

@mine

@seen 11 of the 13: the six GPU tests of recording and reading now run too. The two left wait for Step 11.

## Step 11 · Copied on the GPU {think sim=11} `VkDeviceSize ResultStride() const noexcept;   void RecordCopyResults(VkCommandBuffer cmd, const Resources::Buffer& buffer, VkDeviceSize offset, uint32_t firstQuery = 0u, uint32_t count = kToTheLast) const;`

A GPU pass that decides from the answers, a compute pass that culls or an indirect draw's count, wants them in a
buffer, without the CPU in between: `vkCmdCopyQueryPoolResults` records that copy, in `Read`'s words. `ResultStride`
gives the bytes one query takes; `RecordCopyResults` copies `count` queries from `firstQuery` to a buffer from byte
`offset`, and a `count` of `kToTheLast` (the largest `uint32_t`) means to the pool's last. The copy adds
`VK_QUERY_RESULT_WAIT_BIT`: the GPU waits for each answer, so every copied availability word of a query ended before
the copy is not 0.

With `stats`, `pool` and `pipeline` as in Step 10, and `words` a buffer of 64 bytes the CPU can read, made with
`VK_BUFFER_USAGE_TRANSFER_DST_BIT` (a copy may write it) and filled with 7s. `RecordHostReadBarrier` ([Lesson
26](lesson:26#step-15), Step 15) is the barrier that makes the copy's writes visible to the CPU:

```
VkDeviceSize s = stats.ResultStride();                 // s: 24: two values and the availability, 8 bytes each
Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
    stats.Reset(cb);                                   // as in Step 10: queries 0 and 1 reset
    stats.Begin(cb, 0u);                               // query 0: active
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);   // 64 invocations a group
    vkCmdDispatch(cb, 8u, 1u, 1u);                     // 512 invocations
    stats.End(cb, 0u);                                 // query 0: ended
    stats.RecordCopyResults(cb, words, 8u, 0u, 1u);    // words, bytes 8 to 32: 0, 512, then query 0's availability
    RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);   // for the CPU's read
});                                                    // ran: success; bytes 0 to 8 and 32 on still 7s
```

**The contract.** `ResultStride()` is `(ValuesPerQuery() + 1) * 8` bytes. `RecordCopyResults`: one
`vkCmdCopyQueryPoolResults` of the queries from `firstQuery`, to the buffer from `offset`, a stride of `ResultStride()`,
64-bit, with availability and `WAIT`. Four mistakes are bugs: each broken rule is reported with `FRG_ASSERT`, and then
nothing is recorded.

The four, each a rule of Vulkan, and the test's eight calls on an occlusion pool of 2 queries (16 bytes a query).
`room` is a buffer of 64 bytes, `small` one of 24, both with `TRANSFER_DST`, and `storage` one of 64 without it:

| The call | The rule it breaks | Assertions |
|---|---|---|
| `RecordCopyResults(cb, room, 0u, 2u)` | the range starts in the pool (`VUID-vkCmdCopyQueryPoolResults-firstQuery-09436`) | 1 |
| `RecordCopyResults(cb, room, 0u, 1u, 2u)` | the range ends in the pool (`-firstQuery-09437`) | 1 |
| `RecordCopyResults(cb, room, 0u, 0u, 0u)` | at least one query (Vulkan copies nothing; a copy of none is a mistake) | 1 |
| `RecordCopyResults(cb, room, 4u)` | the offset a multiple of 8, as 64-bit values need (`-flags-00823`) | 1 |
| `RecordCopyResults(cb, small, 0u)` | the words fit: 32 bytes into 24 (`-dstBuffer-00824`) | 1 |
| `RecordCopyResults(cb, small, 16u, 0u, 1u)` | the words fit from the offset: 16 bytes at byte 16 of 24 | 1 |
| `RecordCopyResults(cb, storage, 0u)` | the buffer made with `TRANSFER_DST` (`-dstBuffer-00825`) | 1 |
| `RecordCopyResults(cb, small, 8u, 1u, 1u)` | none: bytes 8 to 24 of 24 | 0 |

The fit is reported only for a range inside the pool: outside it, the number of bytes means nothing, so the first
call asserts once.

@details Deeper: the reference's messages, and the caller's part
The reference's four messages: "RecordCopyResults: no query, or a query past the pool's last", "RecordCopyResults: an
offset that is not a multiple of 8", "RecordCopyResults: the results do not fit in the buffer from the offset",
"RecordCopyResults: a buffer made without VK_BUFFER_USAGE_TRANSFER_DST_BIT". The test counts the assertions, not their
words. The caller's part: each query copied must have an answer from commands that run before the copy. Each must be
ended earlier in the command buffer, or in one submitted before it (`VUID-vkCmdCopyQueryPoolResults-None-08752`). The
copy is recorded outside rendering (`VUID-vkCmdCopyQueryPoolResults-renderpass`). Whatever reads the words next waits
for the copy through a barrier from `VK_PIPELINE_STAGE_2_COPY_BIT`, `VK_ACCESS_2_TRANSFER_WRITE_BIT`: the pool cannot
know what reads next.
@end

@byhand
Q: `RecordCopyResults(cb, words, 8u, 1u)` of an occlusion pool of 4, as the copy's test does. Which queries, and which bytes?
A: Queries 1 to 3, three of them, at 16 bytes each: bytes 8 to 56.
Q: `RecordCopyResults(cb, storage, 4u)`?
A: Two assertions, the offset's and the buffer's, and nothing recorded: all four answers are worked out before any is reported.
Q: The fit written as `offset + bytes <= size`. An offset of 18446744073709551608 (2^64 − 8, a multiple of 8), one query of 16 bytes, `room`?
A: The sum wraps round to 8, which is not above 64, so that fit passes, and the copy reaches Vulkan. Asking `offset <= size` first, then `bytes <= size - offset`, gives the assertion. No test makes an offset that large: checked only by reading.
Q: A copy from query 0 in place of `firstQuery`. What do bytes 8 to 56 of the copy's test hold?
A: Queries 0 to 2, not 1 to 3, so the test that compares the copy with `Read` fails ("11 copy: from query 0" in `renders/mutations.out`).

**Also required.** `WAIT`, checked only by reading: on the course's GPU the copy without it passes the test all the
same ("11 copy: no wait (passes)"). `noexcept` on `ResultStride`, as in the header.

**Write** `ResultStride` and `RecordCopyResults`.

@nudge
Which of the four answers means nothing when the range is outside the pool?

@nudge
`offset + bytes` can wrap. What can you compare first, so that a subtraction cannot?

@mine

@seen All 13.

# Run the tests

## Step 12 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 81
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

**Done when** all 13 pass, and `TestEngine.bat 81 upto` passes too. Run with the lesson's answer, the first said:

@terminal sim/final.txt 4-7

and the second "870 of 870 passing", with 7 GPU tests of earlier lessons skipped on the course's GPU, each saying why.
Nine of this lesson's tests need a GPU with `pipelineStatisticsQuery` and `occlusionQueryPrecise`; elsewhere they are
skipped, and say so.

@details Deeper: how the GPU tests record
The tests of the bugs record into a command buffer they never submit: a mistake that reaches Vulkan is reported by the
layer as it is recorded, and the GPU never runs it. The tests' messenger returns `VK_TRUE`, so the layer also stops
each call it reports. The test of a query never begun reads on a thread of its own. So on a GPU that keeps the promise
to wait, a `Read` that waits would fail that one test after 10 seconds ("Read had not returned after 10 seconds"). It
would stop no test after it. The copy's test runs with synchronization validation, so its barriers are checked too.
@end

@details Deeper: how the tests themselves were tested
41 wrong versions of the [[reference]] engine's code for this lesson, each one mistake against a rule of Steps 7 to
11, were run through `TestEngine.bat 81` (`renders/mutations.py`, `renders/mutations.out`). 36 are caught. The five
marked "(passes)" pass: they are the rules the steps call checked only by reading. {os|One caught run
crashed: a|Three caught runs crashed. In one, a} statistics pool that kept a count of 1 (Step 8) made the second `Begin` of the statistics test a query past
the last. No handler was set there, so `FRG_ASSERT` stopped the program, and TestEngine printed "SIGABRT - Abort
(abnormal termination) signal" and "6 not run: the run stopped at the crash"
(`renders/keep/8_statistics_count_not_kept.txt`). {os||In the other two, a test read past the end of a query's values, where GCC's `std::vector` stops the program: the statistic's own bit counted (Step 7), and only a query's first value kept (Step 10). }The kept runs' log lines name `Reference.cpp`, the file the
[[reference]] engine's code was in; in your own run they name your own files.
@end

@box At work
Culling with queries draws each object's bounding box, depth tested, no colour written, and decides a frame or two
later, as Step 9 does: an object that comes into [[view]] appears a frame late. Each frame in flight needs a pool of its
own ("Applications can double-buffer query pool usage, with a pool per frame", the specification says). Statistics
queries are a profiler's tool: the fragment shader invocations of a pass, divided by the pixels on screen, say how
much was shaded and then drawn over.
@end

# Where this shows up next

- [Lesson 82](lesson:82) is indirect command buffers.
- [Lesson 84](lesson:84) copies one occlusion query's answer with `vkCmdCopyQueryPoolResults`, as the predicate of
  conditional rendering.
