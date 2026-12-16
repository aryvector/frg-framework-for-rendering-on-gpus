lesson: 99
title: Pipeline variants and permutations
emoji: 🎛️
kind: Engine
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 98, about ten minutes. A colleague's pass culler does in one loop over each pass's uses what the
framework's `LivePasses` does in two, and their frame's blur, an in-place [[filter]], reads an image that holds nothing. Before
you open a hint, say what the set of needed resources holds after the blur's read is put in and its write, which comes
after it, is taken out.

@fixit 98a

# Before you start

@outcome
A renderer's shader features, a normal map, alpha testing, shadows, fog, as a key of bits, and the rules between them:
which keys are valid, which are the same pipeline as another, and the specialization data that tells one compiled
shader which variant it is. Measured first, on the course's GPU: one shader with eight bool specialization constants,
handed its data the right way, with its constants numbered from 1, and packed as C++ bools. Then
`PipelineVariants.cpp`: the rules, the keys that are one pipeline, and the constants.

**Time:** about two hours: ten minutes of warm-up, thirty of reading with measurements, then three steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One shader, many pipelines {background}

A material can have a normal map or not, be alpha-tested or not, receive shadows or not. One way is a single shader that
carries every feature's code and tests each feature as it runs. The other is a pipeline for each combination, each
carrying only the code of the features it has. The second does not need a shader source for each: a specialization
constant is a value the shader declares and the pipeline gives when it is made, after the SPIR-V is compiled. To the
driver's compiler it is a constant like any other, so a branch on it can be decided before the shader ever runs. One
SPIR-V module, a pipeline for each combination. Lesson 21 wrote `Specialization::Info`, and Lesson 55's
`ComputePipelineBuilder::SetSpecialization` takes a `Specialization` and hands its info to a compute pipeline when it
builds.

A key names the combination: bit i on, feature i on. Eight features make 2^8 = 256 keys. Three kinds of rule bind
them. A feature **needs** another: a normal map is read along the [[surface]]'s tangents. Two features **exclude** each other: in
this renderer a material's fragments are alpha-tested, kept whole or dropped, or alpha-blended, mixed with what is
behind them, not both. And a feature
matters **only with** another: soft shadows soften shadows that are there, and without shadows they change nothing.

@figure features

## Step 2 · Counting the pipelines {background}

A quarter of the 256 keys have a normal map without tangents; of the rest, a quarter have both alpha modes. The rules
leave 256 x 3/4 x 3/4 = 144 valid keys. Among those, soft shadows without shadows is the same pipeline as neither, so
the four settings of those two bits are three pipelines; fog and height fog the same. 144 x 3/4 x 3/4 = 81 different
pipelines, from 256 keys:

@figure grid

Two keys are the same pipeline when they have the same **canonical** form: the key with every bit that changes nothing
cleared. Clearing one bit can make another change nothing: if C only matters with B, and B only with A, a key with C and
B but not A loses B, and then C. So the clearing is repeated until a pass clears nothing.

A key can also have a bit no feature owns: bit 8 of eight features, from a material saved when there were nine. Built,
it would be some pipeline under a key no one can read; the framework calls it invalid and says which bit.

## Step 3 · Measured: telling the shader {background}

One compute shader with the eight features as `layout(constant_id = i) const bool` constants, false unless given, each
written out to a buffer as the shader sees it.

Vulkan gets the constants' values as bytes of data, with a **map entry** for each constant: which constant it fills (its
[[id]]), where its value starts in the data (its offset), and how many bytes it takes (its size). Lesson 21, Step 12,
wrote the `Info` that points a `VkSpecializationInfo` at the entries and the data.

Asked for tangents and fog, bits 1 and 6, with the validation layer on: measured with validation layer 1.4.357 on
lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318). The program is `renders/measure99.cpp`, run by `renders/make.sh`;
what it printed is in `renders/make.out`, and the layer's words for each VUID in `renders/words.out`. The run files do
not print those versions: they are this machine's, read with `vulkaninfo --summary`. The program's messenger only listens, and
only to the layer's errors: it returns `VK_FALSE`, so the layer reports and lets each call through, and a pipeline is
made whatever the layer says:

@terminal renders/make.out 1-9

With each constant a four-byte `VkBool32` at offset 4 x i, its [[id]] the feature's bit, the shader saw tangents and fog.
With the same data and the [[ids]] numbered from 1, it saw alpha test and height fog: each value went to the constant after
its own. [[Id]] 0, normal map, got nothing and kept its default, off; the last value went to [[id]] 8, which the shader does not
declare. The layer reported no error; and the same program listening for warnings and information too
(`renders/measure99all.cpp`) printed the same lines, and no message from the layer (`renders/all.out`; the Vulkan
loader's own information messages, "Loader Message", are taken out of it as `make.sh` takes them out of `make.out`,
and `renders/all.unfiltered.out` is a run with them left in: 128 of them, and no other message). The layer said
nothing, and that is the rule: the Vulkan specification (Vulkan-Docs 1.4.357) says that an entry whose [[id]] is no
constant of the shader "does not affect the behavior of the pipeline".

A GLSL `bool` constant is a SPIR-V boolean, and Vulkan requires its data to be a `VkBool32`'s size, four bytes
(`VUID-VkSpecializationMapEntry-constantID-00776`). The obvious C++ is an array of `bool`, one byte each:

@terminal renders/make.out 10-19

@figure packing

With each entry still four bytes and the offsets counted in bools, the layer reported only the three entries that reach
past the eight bytes of data (`VUID-VkSpecializationInfo-pMapEntries-00774`): entries 0 to 4 are within the data, so
Vulkan's checks pass them, and each read its own byte and the next three. The shader saw six features on, four of
them off in the key: normal map, alpha blend, shadows and soft shadows. Entries 5, 6 and 7 also read past the data,
which no rule defines: 5 and 6 had a 1 within the data and read as on, and 7 read as off here, from whatever lay past it.

With each entry one byte, the course's GPU gave the right answer, and the layer reported all eight entries: the wrong
size works here and is still wrong, and another driver may read four bytes.

The tests' messenger does not let such a call through: it returns `VK_TRUE`, which asks the layer to stop the call. The
same program with its messenger doing that (`STOP=1 bash make.sh`, its output in `renders/stop.out`) printed what making
each pipeline returned. Runs 1 and 2 were as above; in runs 3 and 4 the layer stopped the call, and there was no
pipeline to run:

@terminal renders/stop.out 12-21

## Step 4 · What the framework decides {background}

- **Valid**: no bit past the features; every feature that is on has all of its `needs` on and none of its `excludes`.
  An invalid key says why, one sentence per broken rule, naming the features.
- **One pipeline**: a key's canonical form, every bit whose `onlyWith` is not all on cleared, until nothing changes.
  What to build for the keys a scene uses: the valid ones, canonical, each once, in ascending order.
- **The constants**: constant [[id]] i for feature i, four bytes at offset 4 x i, `VK_TRUE` or `VK_FALSE`.

# Part 2 · Where the code goes

## Step 5 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Shaders/PipelineVariants.cpp` (yours since Lesson 21) | the rules; one pipeline; the constants | 6 to 8 |

The new functions go beside `Specialization::Info`, in the module's namespace, `FRG::Shaders`; the file uses no other
module, so it needs no `using` line. `PipelineVariants.hpp` is given, with `Feature`, `Specialization`, and the sentences
`ExplainInvalid` gives. Run
`TestEngine.bat 99` (Linux: `./TestEngine.sh 99`) before writing anything. All 16 tests wait:

@terminal sim/step-0.txt 3-52

# Part 3 · Build it

## Step 6 · The rules {think} `bool IsValidKey(const std::vector<Feature>& features, uint32_t key) noexcept;   std::vector<std::string> ExplainInvalid(const std::vector<Feature>& features, uint32_t key);`

@job
`IsValidKey` says whether a key obeys every rule: no bit past the features, and each feature that is on has everything it
`needs` on and nothing it `excludes` on. `ExplainInvalid` says why a key is not valid, one sentence for each broken rule,
naming the features; for a valid key it returns an empty list. Both go in your `PipelineVariants.cpp`, Lesson 21's file,
below its `Specialization::Info`. Neither can fail.

Both take the feature table as correct, a precondition that no test checks: at most 32 features, since a key has no bit
for more, and masks that name only bits of the features. Outside it the two disagree: for a feature that needs bit 5
of two features, `IsValidKey` said false and `ExplainInvalid` gave no sentence (`renders/explain99.cpp`, its output in
`renders/explain99.out`).

@idea
1. **A feature's rules are masks over the key's bits.** A `Feature`'s `needs`, `excludes` and `onlyWith` hold a bit
   for each feature, as the key does. So each rule is one comparison of the key with a mask (the figure: the key 0x0d
   against the masks of the features it has on).
2. **Stray bits first.** A key's bits at or past the number of features name no feature (Step 2): a material saved when
   there were more. Such a key is invalid whatever else it holds. The trap is 32 features: then no bit is stray, and the
   mask of "the bits past" cannot be made by shifting 1 by 32, which C++ leaves undefined.
3. **A rule binds only while its feature is on.** A feature that is off asks nothing of the others: alpha test off says
   nothing about alpha blend.
4. **Needs: all of them on.** A feature that is on needs every bit of its `needs` on: the key, masked with `needs`, must
   be `needs` itself. A feature that needs two others needs both.
5. **Excludes: none of them on.** A feature that is on needs every bit of its `excludes` off: the key, masked with
   `excludes`, must be 0.
6. **Explaining: the same questions, a pair at a time.** `ExplainInvalid` asks, of each feature that is on, about each
   feature in turn, so that its sentence can name both. "invalid key 0x0d" costs whoever reads it an afternoon; "normal
   map needs tangents" costs nothing.
7. **A pair said once, without losing a one-way rule.** Alpha test and alpha blend exclude each other: one broken rule,
   said once, under the earlier of the two. An exclusion that only the later feature makes must still be said, under
   that later feature: skipping every feature before the one at hand, to say a pair once, would lose it (the figure's
   lower half).
8. **Then the stray bits, lowest first.** A stray bit is a broken key: an empty list would call it valid.

@figure masks

@plan
1. In `PipelineVariants.cpp`, below Lesson 21's `Specialization::Info`, in an unnamed namespace: a helper that says
   whether bit i of a key is on, and one that gives a key's stray bits, none when there are 32 features, and
   otherwise the key with its low bits, one for each feature, cleared.
2. In `IsValidKey` (`noexcept`, as the header declares it): if the key has stray bits, return false.
3. For each feature that is on: if the key lacks a bit of its `needs`, return false; if the key has a bit of its
   `excludes`, return false. After the last feature, return true.
4. In `ExplainInvalid`: for each feature i that is on, in the features' order, and within it each feature j, in order:
   if i needs j and j is off, add the sentence on a need; if i excludes j and j is on, add the sentence on an exclusion,
   unless j comes before i and excludes i too (the sentence was then said under j).
5. Then, for each bit from the number of features up to bit 31 that is on in the key, add the sentence on a stray bit.
   Return the list.

@rules
a key with a bit at or past the number of features is invalid | the header: "False when key has a bit at or past the number of features". Step 2: a bit no feature owns is a pipeline under a key no one can read. The test asks for bit 8 of eight features, and bit 31 with tangents. Allowing stray bits, and a mask that leaves out bit N, the first past the features, are caught (renders/mutations.out, "6 valid: stray bits allowed", "6 valid: stray mask off by one").
with 32 features no bit is stray | every bit is then a feature's: the test expects bits 31 and 0 of 32 plain features to be valid. `1u << 32` is undefined in C++, so the mask cannot be made by that shift. Made that way anyway, built with g++ at -O0 (the flag is in `renders/mutations.py`; the compiler here is g++ 13.3.0, which the run file does not print), the test "A bit past the features is not a valid key" failed ("6 valid: the 32-feature shift"). The run records the failing test, not which of its checks failed: with eight features the change alters nothing, so only its 32-feature check can fail under it. Another compiler may do something else, which is what undefined means.
a feature's rules count only while it is on | the header: "when a feature that is on has one of its needs off; or when a feature that is on has one of its excludes on". Counting the rules of features that are off is caught, among others by "The rules cut 256 keys to 144" ("6 valid: rules of features that are off").
`needs` is all of its bits on, not any one | the header's `Feature`: "Bits that must also be on when this one is". The test's `c` needs `a` and `b`, and with only `a` on its key is invalid. Any one of them, and `needs` ignored, are caught ("6 valid: needs as any", "6 valid: needs ignored").
`excludes` is none of its bits on | the header's `Feature`: "Bits that must be off when this one is on". The test expects alpha test with alpha blend to be invalid. `excludes` ignored is caught ("6 valid: excludes ignored").
`ExplainInvalid` goes through each feature i that is on, in the features' order, and within it each feature j in order: i needs j and j is off is "normal map needs tangents, which is off"; i excludes j and j is on is "alpha test and alpha blend cannot both be on", i's name first | the header, "What to say, in this order". The test compares the whole list: for normal map, alpha test and alpha blend on, exactly those two sentences, in that order. A need left unsaid, and the features taken from the last, are caught ("6 explain: needs missing", "6 explain: features from the last").
a pair that excludes each other both ways is said once, under the earlier feature | the header: "Two features that exclude each other both ways are one sentence, under the earlier of the two". The test expects one sentence for alpha test and alpha blend; two are caught ("6 explain: mutual said twice").
a one-way exclusion is said under the feature whose rule it is, even when that feature comes later | the header: "the feature whose rule it is first". The test's `b` excludes `a`, and `a` excludes nothing: it expects "b and a cannot both be on". Skipping every j before i is caught ("6 explain: one-way said never").
then each stray bit, lowest first, up to bit 31: "bit 9 names no feature; there are 8" | the header: "Then each bit at or past the number of features, lowest first". The test gives two features and bits 1, 2 and 3, and expects bit 2's sentence, then bit 3's, each with "there are 2". Leaving them out is caught ("6 explain: stray bits silent"). No test has a key with a broken rule and a stray bit both, so the stray bits' place after the rules' sentences is checked only by reading it ("6 explain: stray bits before the rules (passes)").

@checks

@hint
Two small [[helpers]] in an unnamed namespace make both functions read as the rules do: whether bit i of a key is on, and
the key's stray bits (0 when there are 32 features, the most a key has bits for; otherwise the key with its low N bits cleared, through a
mask of N ones). `Feature`'s `needs`, `excludes` and `onlyWith` are masks of bits, as the key is. `std::to_string`
gives the numbers in the stray-bit sentence.

@pseudo
FeatureOn(key, i)   = bit i of key is 1             (unnamed namespace)
StrayBits(n, key)   = 0 if n >= 32,
                      else key & ~((1 << n) - 1)    (bits 0 to n-1 cleared)

IsValidKey(features, key):
    if StrayBits(number of features, key) != 0: return false
    for each feature i that is on in key:
        if (key & needs) != needs:  return false     (one it needs is off)
        if (key & excludes) != 0:   return false     (one it excludes is on)
    return true

ExplainInvalid(features, key):
    why = an empty list;  n = the number of features
    for each feature i that is on, in order:
        for each feature j, in order:
            if i needs j and j is off:
                add "I needs J, which is off"
            if i excludes j and j is on,
               and (i comes before j, or j does not exclude i):
                add "I and J cannot both be on"
    for each bit b from n to 31 that is on in key:
        add "bit B names no feature; there are N"
    return why

@mine

@seen

## Step 7 · One pipeline {think} `uint32_t Canonical(const std::vector<Feature>& features, uint32_t key) noexcept;   uint64_t CountValid(const std::vector<Feature>& features);   std::vector<uint32_t> VariantsToBuild(const std::vector<Feature>& features, const std::vector<uint32_t>& used);   uint64_t CountDistinct(const std::vector<Feature>& features);`

@job
Four functions about which keys are one pipeline. `Canonical` clears from a key every bit that changes nothing (Step 2).
`CountValid` counts the valid keys among all 2^N. `VariantsToBuild` turns the keys a scene uses into the pipelines to
build: the valid keys only, canonical, each once, ascending. `CountDistinct` counts the different pipelines that the
valid keys among all 2^N are.

@idea
1. **A bit that changes nothing.** Feature i changes nothing when its `onlyWith` is not 0 and not all of its bits are on
   (`onlyWith` 0 means the feature always matters). Such a bit is cleared: two keys that differ only there are one
   pipeline (Step 2).
2. **Clearing is not one pass.** Clearing one bit can make another change nothing: C only matters with B, and B only
   with A. A pass that looks at C before it clears B leaves C behind. No fixed order of a single pass saves you, since
   the chain can be declared either way round; so the pass repeats until it clears nothing. The figure is that chain
   declared both ways, a pass at a time.
3. **Counting every key.** `CountValid` asks `IsValidKey` (Step 6: true or false) of each key from 0 to 2^N - 1. The
   loop's key must be able to hold 2^N itself: in a `uint32_t`, with 32 features, the loop would never end. A loop that ends is
   still not a loop you can run: 32 features are 4294967296 keys, and `CountDistinct` would first hold them all in a vector of 16
   GiB. These counts are for a handful of features, as here.
4. **What to build: valid as asked, then canonical.** `VariantsToBuild` checks each key a scene uses as it was asked
   for, before making it canonical: canonical form can hide a contradiction. A material asking for one gets no pipeline,
   and `ExplainInvalid` (Step 6: one sentence per broken rule) says why. Take rain; wet, which only matters with rain; and dry, which excludes wet. A
   material asking for wet and dry, made canonical first, loses wet and passes as dry alone; checked as asked, it is
   refused.
5. **Each pipeline once, in order.** Sorted ascending, repeats removed: the same keys in any order give the same list,
   and no pipeline is built twice.
6. **The distinct pipelines: the list of every key.** `CountDistinct` is the length of `VariantsToBuild` over every
   key, so that "the same pipeline" has one meaning, and the count and the list cannot disagree. Step 2's figure is
   all 256 keys: which are valid, and which are one pipeline.

@figure chain

@plan
1. In `Canonical` (`noexcept`, as the header declares it): pass over the features, again and again until a pass clears
   nothing. In a pass, for each feature that is on whose `onlyWith` is not 0 and not all on in the key, clear its bit
   and note that something changed. Then return the key.
2. In `CountValid`: for every key from 0 up to, not including, 2 to the power of the number of features, with the
   loop's key a `uint64_t`, count it when `IsValidKey` accepts it. Return the count.
3. In `VariantsToBuild`: for each used key that `IsValidKey` accepts as it is, add its `Canonical` form to a list. Sort
   the list, remove its repeats, and return it.
4. In `CountDistinct`: make a list of every key, counted as in `CountValid`, and return the length of what
   `VariantsToBuild` gives for it.

@rules
a bit is cleared when it is on, its `onlyWith` is not 0, and not all of its `onlyWith` bits are on | the header's `Feature`: "This bit changes nothing unless all of these are on. 0: always matters." All, not any one: the test's `c` only matters with `a` and `b`, and with `a` alone it is cleared. Any one of them, and a bit of `onlyWith` 0 cleared, are caught (renders/mutations.out, "7 canonical: any of onlyWith", "7 canonical: onlyWith 0 cleared").
the clearing passes repeat until one clears nothing | the header: "the clearing goes on until a pass over the bits clears nothing". The tests have the chain of Step 2 declared both ways round. One pass, from the first feature or from the last, is caught ("7 canonical: one pass", "7 canonical: one pass, last feature first").
`CountValid` counts each key from 0 to 2^N - 1 that `IsValidKey` accepts, the loop's key a `uint64_t` | the header: "How many of the 2^N keys obey every rule". The test expects 144 for the lesson's eight features; starting at 1 is caught ("7 count: one key short"). 2^32 does not fit in a `uint32_t`, but no test has more than eight features: a `uint32_t` key passes every test ("7 count: a uint32_t key (passes)"), so the type of the loop's key, here and in `CountDistinct`, is checked only by reading it.
`VariantsToBuild` keeps a used key only when it is valid as asked, and then makes it canonical | the header: "the valid ones only, canonical"; "An invalid key gets no pipeline". The rain, wet and dry material is refused: the test expects nothing built. Building invalid keys, not making them canonical, and checking the canonical form are each caught ("7 build: invalid built", "7 build: not canonical", "7 build: canonical form checked").
the list is sorted ascending, each key once | the header: "each once, ascending". The test gives fog, fog with soft shadows, and fog again, and expects fog alone; and a second list back in ascending order. Not sorting, and keeping the repeats, are caught ("7 build: not sorted", "7 build: repeats kept").
`CountDistinct` is the number of different canonical forms among the valid keys | the header: "the number of different canonical forms among them". The test expects 81; counting the valid keys instead is caught ("7 distinct: valid keys counted").

@checks

@hint
`std::sort`, then `std::unique` followed by an `erase`: `std::unique` gathers the kept keys at the front and returns
where they end. What is left after that end is not the repeats: each element there "has a valid but unspecified
state" (cppreference, `std::unique`), and {1, 1, 2, 3} left 1 2 3, then 3 (`renders/unique99.cpp`, its output in
`renders/unique99.out`). So `erase` from that end to the vector's end. `uint64_t{1} << features.size()` is 2^N in a
type that holds it. A `bool` that the outer loop tests, set whenever a bit is cleared, is the "until nothing clears".

@pseudo
Canonical(features, key):
    repeat:
        changed = false
        for each feature i:
            with = features[i].onlyWith
            if i is on, with != 0, and (key & with) != with:
                clear bit i of key;  changed = true
    until changed is false
    return key

CountValid(features):
    count = 0
    for key from 0 to 2^N - 1 (the counter a uint64_t):
        if IsValidKey(features, key): count += 1
    return count

VariantsToBuild(features, used):
    build = an empty list
    for each key of used:
        if IsValidKey(features, key): append Canonical(features, key)
    sort build;  remove the repeats (std::unique, then erase)
    return build

CountDistinct(features):
    every = each key from 0 to 2^N - 1 (the counter a uint64_t)
    return the size of VariantsToBuild(features, every)

@mine

@seen

## Step 8 · The constants {think} `Specialization SpecializationFor(const std::vector<Feature>& features, uint32_t key);`

@job
`SpecializationFor` makes the `Specialization` that tells the one compiled shader which variant a key is: for each
feature, a map entry and a value. Feature i is the shader's `layout(constant_id = i) const bool` constant (Step 3), so
its entry says which constant it fills, where its value is in the data, and how many bytes it takes; the value says on
or off.

@idea
1. **One entry and one value for each feature.** A `Specialization` holds its map entries and its values in two lists.
   Lesson 21's `Specialization::Info` points a `VkSpecializationInfo` at them, with the data's size as four bytes for
   each value: so the two lists, in the features' order, are all there is to make.
2. **The constant's [[id]] is the feature's bit.** Step 3: numbered from 1, every value landed on the constant after its
   own, and the layer said nothing, since an entry whose [[id]] is no constant of the shader is allowed and ignored.
3. **Four bytes each, at offset 4 x i.** A bool constant's data must be a `VkBool32`'s size, four bytes. Step 3: packed
   as C++ bools, the layer reported only the three entries past the data, while the five within it each read their
   own byte and the next three. The figure is the right packing and the wrong one, and what each entry read.
4. **`VK_TRUE` or `VK_FALSE`, never the bit itself.** Vulkan takes nothing else where a `VkBool32` is expected, and
   fog's bit left in place is 64.

@figure packing_again

@plan
1. In `SpecializationFor`, start an empty `Specialization`.
2. For each feature i, in order: add a map entry with constant [[id]] i, offset i times the size of a `VkBool32`, and size
   the size of a `VkBool32`. Convert the offset to a `uint32_t` with a cast: the product is a `size_t`, and Clang
   refuses the line without it.
3. Then add the value: `VK_TRUE` when bit i of the key is on, `VK_FALSE` when it is off.
4. After the last feature, return the `Specialization`.

@rules
feature i's entry has `constantID` i | the header: "constant_id i". Step 3: numbered from 1, tangents and fog came out as alpha test and height fog, and the layer said nothing, since an entry whose [[id]] is no constant of the shader "does not affect the behavior of the pipeline". The test checks all eight; [[ids]] from 1 are caught (renders/mutations.out, "8 spec: [[ids]] from 1").
each entry is `sizeof(VkBool32)` bytes, four, at offset 4 x i | the header: "at byte offset 4 * i, four bytes"; a bool constant's data must be a `VkBool32`'s size (`VUID-VkSpecializationMapEntry-constantID-00776`). Step 3: with a messenger that lets the call through, C++ bools at one-byte offsets switched four more features on, and one-byte entries worked here and broke the rule eight times; under the tests' messenger, which stops a reported call, neither made a pipeline (`renders/stop.out`). The test checks the size and the offset of all eight; offsets counted in bools, and one-byte entries, are caught ("8 spec: bool offsets", "8 spec: one byte each").
one entry and one value per feature, in the features' order, and nothing more | the header: "One constant per feature". The tests check there are eight of each for eight features before reading them, and the info test, through Lesson 21's `Info`, expects 8 entries and 32 bytes, its pointers at your two vectors. Entries only for the features that are on are caught ("8 spec: entries only for features that are on").
value i is `VK_TRUE` when bit i of the key is on, `VK_FALSE` when it is off, never the bit itself | the header: "holding bit i of key as VK_TRUE or VK_FALSE"; the specification, in its Fundamentals chapter: "Applications must not pass any other values than VK_TRUE or VK_FALSE into a Vulkan implementation where a VkBool32 is expected". The test asks for tangents and fog, and expects 1 at 1 and 6, 0 everywhere else; the bit left in place is caught ("8 spec: bit left in place").

@checks The info test reads your result through Lesson 21's `Specialization::Info`, written already. The GPU test builds a compute pipeline for two keys with Lesson 55's `SetSpecialization` and reads back what the shader saw: it runs on your GPU, and without a Vulkan device it is reported as skipped.

@hint
`VkSpecializationMapEntry` is `{constantID, offset, size}`, and `sizeof(VkBool32)` is the four. The offset is a
`uint32_t` while `i * sizeof(VkBool32)` is a `size_t`: inside braces that is a narrowing conversion, which Clang refuses
and GCC warns of, so cast it with `static_cast<uint32_t>` (`renders/narrow99.cpp`; what g++ 13.3.0, clang++ 18.1.3 and
MinGW's g++ 13 said is in `renders/narrow99.out`; MSVC was not tried).

@pseudo
s = an empty Specialization
for each feature i, in order:
    append to s.entries { constantID = i,
                          offset = i * sizeof(VkBool32),
                          size = sizeof(VkBool32) }
    append to s.data: VK_TRUE if bit i of key is on, else VK_FALSE
return s

@mine

@seen

# Run the tests

## Step 9 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 99)
TestEngine.bat 99
REM this lesson and every one before it
TestEngine.bat 99 upto
```

@tests
A feature without what it needs is not a valid key | needs
Exclusive features cannot both be on | excludes
A bit past the features is not a valid key | stray bits
An invalid key says which rule it breaks | the sentences
A one-way exclusion and stray bits are explained too | the rest
The rules cut 256 keys to 144 | 144
A bit that changes nothing is cleared | onlyWith
Clearing continues until nothing changes | a chain
The 144 valid keys are 81 pipelines | 81
Materials that differ only in a bit that changes nothing share a pipeline | shared
Invalid keys are not built | not built
One specialization constant per feature, numbered as the feature | [[ids]]
Each constant is a four-byte VkBool32 | four bytes
The data holds each feature's bit, as 0 or 1 | 0 or 1
The specialization info points at the data | the info
On the GPU: the shader sees the features the key has on, and only those | on the GPU

**Done when** all 16 pass, and `TestEngine.bat 99 upto` passes too. One needs a GPU; elsewhere it is skipped, and says
so.

Of 30 small changes to the reference's code for this lesson, at least one aimed at each rule of Steps 6 to 8, the 28 aimed
at a rule a test checks were all caught by these tests; the two marked "(passes)" break a rule no test can see, and every
test passes with them (`renders/mutations.py`, `renders/mutations.out`).

@box At work
A renderer with a material system builds what its scenes use, not every key: the materials' keys go through
`VariantsToBuild` when content is loaded, and an invalid key stops the load with `ExplainInvalid`'s sentences. The
pipelines are built through Lesson 47's pipeline cache, so that a driver that keeps compiled code there need not compile
them again on the next run.
@end

# Where this shows up next

- [Lesson 100](lesson:100) is dynamic state: state the command buffer sets before each draw instead of a pipeline
  fixing it, so that one pipeline does the work of many.
