lesson: 99
title: Pipeline variants and permutations
emoji: 🎛️
kind: Engine
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then three steps, each tested.
shape: 4

# Warm-up

One fixit from Lesson 98, about ten minutes. A colleague's pass culler does in one loop over each pass's uses what the
framework's `LivePasses` does in two, and their frame's blur, an in-place [[filter]], reads an image that holds nothing.
Before you open a hint, say what the set of needed resources holds after the blur's read is put in and its write, which
comes after it, is taken out.

@fixit 98a

# Before you start

@outcome
A renderer's shader features as a key of bits, with the rules between them: which keys are valid, which are the same
pipeline. Also the data that tells one compiled shader which [[variant]] it is. Measured first, on the course's GPU:
what a shader sees when that data is right, numbered wrong, or packed as C++ `bool`s. Then `PipelineVariants.cpp`: the
rules, one pipeline per canonical key, and the constants. 16 tests, one of which needs a GPU.

**Time:** about two hours. Ten minutes of warm-up, thirty of reading with measurements, then three steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One shader, many pipelines {background}

**What it is for.** A material can have a normal map or not, be alpha-tested or not, receive shadows or not. One shader
can carry every feature's code and test each feature as it runs, on every pixel. Or each combination gets a pipeline
of its own. All are made from one compiled shader, told which features it has when each pipeline is made.

**Where it sits.** Lesson 21, Step 12, taught the tool. A *specialization constant* is a constant in a shader whose
value the pipeline chooses when it is built. A `Specialization` holds the values in `data` and one *map entry* per
constant in `entries`: which constant it fills (its [[id]]), the byte its value starts at, and its size. `Info` points
a `VkSpecializationInfo` at them:

```
Specialization spec;
spec.entries = {{0u, 0u, 4u}};          // constant 0: its value at byte 0, 4 bytes long
spec.data = {200u};                     // that value: 200
VkSpecializationInfo info = spec.Info();
    // mapEntryCount 1, pMapEntries spec.entries.data()
    // dataSize 4: in bytes, not values; pData spec.data.data()
```

Its value is fixed when the pipeline is made. So a driver's compiler can treat it as a constant like any other, and
decide a branch on it before the shader runs. Nothing here measures what lavapipe's compiler does with it.
Lesson 55's `ComputePipelineBuilder::SetSpecialization` hands a `Specialization` to a compute pipeline.

**One key, by numbers.** A **key** names a combination: bit i on means feature i on. This lesson's renderer has eight
features, so 2^8 = 256 keys. Tangents (bit 1) and fog (bit 6) on, the rest off, is the key `0b01000010`, 66:

@figure features

Three kinds of rule bind the features, one at a time:

- A feature **needs** another: a normal map is read along the [[surface]]'s tangents, the directions along it in
  which the texture's u and v grow (Lesson 33, Step 3). So normal map without tangents is no material.
- Two features **exclude** each other: here a material's fragments are alpha-tested (kept whole or dropped) or
  alpha-blended (mixed with what is behind them), never both.
- A feature matters **only with** another: soft shadows soften shadows that are there, so without shadows they
  change nothing. Height fog, fog that varies with height, likewise changes nothing without fog.

## Step 2 · Counting the pipelines {background}

@figure grid

A quarter of the 256 keys have a normal map without tangents, and a quarter of the rest have both alpha modes:
256 x 3/4 x 3/4 = 144 keys break no rule. They are the **valid** keys.

Soft shadows without shadows is the same pipeline as no shadows, so the four settings of those two bits are three
pipelines; fog and height fog the same. 144 x 3/4 x 3/4 = 81 different pipelines, from the 144 valid keys.

Two keys are the same pipeline when they have the same **canonical** form: the key with every bit that changes nothing
cleared. Soft shadows alone, `0b00100000`, has the canonical form 0, the key with nothing on.

A key can also have a bit no feature owns: bit 8 of eight features, from a material saved when there were nine. Such
a **stray** bit makes the key invalid: built, it would be some pipeline under a key no one can read.

## Step 3 · Measured: telling the shader {background}

One compute shader with the eight features as `layout(constant_id = i) const bool` constants, each false unless the
pipeline says otherwise, writes each one out to a buffer as it sees it. The program is `renders/measure99.cpp`, built
and run by `renders/make.py` on the course's GPU, lavapipe (a software GPU), with the SDK's validation layer (1.4.357)
on. Its messenger listens to the layer's errors and returns `VK_FALSE`, so the layer reports and lets each call through,
and a pipeline is made whatever it says. Asked for tangents and fog:

@terminal renders/make.out 1-9

Case 1 saw what was asked. In case 2 each value went to the constant after its own. Normal map, [[id]] 0, got nothing
and kept its default, off. The last value went to [[id]] 8, which the shader does not declare. The layer said nothing,
even listening to warnings and information as well (`renders/all.out`). The specification (1.4.357,
`renders/spec-1.4.357.txt`) says why: an entry whose [[id]] is no constant of the shader "does not affect the behavior
of the pipeline".

A GLSL `bool` constant is a SPIR-V boolean, and Vulkan requires its data to be a `VkBool32`'s size, four bytes
(`VUID-VkSpecializationMapEntry-constantID-00776`). A C++ `bool` is one byte:

@terminal renders/make.out 10-19

@figure packing

In case 3 the layer reported three entries (`VUID-VkSpecializationInfo-pMapEntries-00774`); make.out does not say
which. By arithmetic they are 5, 6 and 7: entry i reads bytes i to i + 3, and only those three reach past the 8 bytes
of data. Entries 0 to 4 are within the data, so Vulkan's rules allow them. The shader saw {os|five|four}
features on that the key has off: normal map, alpha blend, shadows{os|, soft shadows and height fog| and soft shadows}. What entries 5 to 7
read past the data no rule defines{os||: in the Windows recording, which the figure shows, the shader saw height fog on too}.

In case 4 the shader saw what was asked, and the layer still reported all eight entries. The layer's words
for both VUIDs are in `renders/words.out`.

The tests' messenger returns `VK_TRUE` instead, which asks the layer to stop the call. The same program run that way
(in cmd, `set STOP=1` before `python make.py`) printed what making each pipeline returned. Cases 1 and 2 were as above;
in 3 and 4 the layer stopped the call, and there was no pipeline to run:

@terminal renders/stop.out 12-21

## Step 4 · The features as data {background}

A `Feature`, given in `PipelineVariants.hpp`, is a name and three masks. A **mask** is a key used as a set of features:
bit j on names feature j. `needs` holds the features that must be on whenever this one is, `excludes` those that must
then be off, and `onlyWith` those without which this one changes nothing (0: it always matters). The tests' eight
features:

```
std::vector<Feature> eight = {
    {"normal map", 1u << 1, 0u, 0u},     // needs bit 1: tangents
    {"tangents", 0u, 0u, 0u},
    {"alpha test", 0u, 1u << 3, 0u},     // excludes bit 3: alpha blend
    {"alpha blend", 0u, 1u << 2, 0u},    // excludes bit 2: alpha test
    {"shadows", 0u, 0u, 0u},
    {"soft shadows", 0u, 0u, 1u << 4},   // only with bit 4: shadows
    {"fog", 0u, 0u, 0u},
    {"height fog", 0u, 0u, 1u << 6},     // only with bit 6: fog
};
```

The traces of Steps 6 to 8 use this `eight`.

# Part 2 · Where the code goes

## Step 5 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Shaders/PipelineVariants.cpp` (yours since Lesson 21) | the rules; one pipeline; the constants | 6 to 8 |

The new functions go below `Specialization::Info`, in the module's namespace, `FRG::Shaders`; the file uses no other
module, so it needs no `using` line. `PipelineVariants.hpp` is given, with `Feature`, `Specialization` and the
sentences `ExplainInvalid` gives. Run `TestEngine.bat 99` from the `frg` folder before writing anything. All 16 tests
wait:

@terminal sim/step-0.txt 4-39

# Part 3 · Build it

## Step 6 · The rules {think sim=6} `bool IsValidKey(const std::vector<Feature>& features, uint32_t key) noexcept;   std::vector<std::string> ExplainInvalid(const std::vector<Feature>& features, uint32_t key);`

`IsValidKey` says whether a key obeys every rule. `ExplainInvalid` says why one does not, one sentence per broken rule
and naming the features: "invalid key 0x0d" costs whoever reads it an afternoon, "normal map needs tangents" nothing.

@figure masks

```
bool a = IsValidKey(eight, 0b00000011);   // a: true: normal map, with the tangents it needs
bool b = IsValidKey(eight, 0b00000001);   // b: false: normal map without tangents
bool c = IsValidKey(eight, 0b00001100);   // c: false: alpha test and alpha blend
bool d = IsValidKey(eight, 1u << 8);      // d: false: bit 8 names no feature
std::vector<std::string> why = ExplainInvalid(eight, 0b00001101);
// why: "normal map needs tangents, which is off", "alpha test and alpha blend cannot both be on"
std::vector<std::string> none = ExplainInvalid(eight, 0b00000010);   // none: empty: tangents alone is valid
```

**The contract.** A key is valid when it has no stray bit, and each feature that is on has all of its `needs` on and
none of its `excludes` on. `ExplainInvalid` gives the header's sentences, in its order, for each broken rule: empty for
a valid key.

@details Need a reminder? Bits of a whole number
`0b1101` is 13 written in bits, bit 0 last. `1u << 3` is a number with only bit 3 on: 8. `x & m` keeps the bits on in
both, so `0b1101 & 0b0110` is `0b0100`, and `~m` turns every bit of `m` over. Shifting a 32-bit number by 32 or more is
undefined in C++. `std::to_string(9)` (`<string>`) is the text `"9"`.
@end

Further cases, each a test's:

| Features | Key | `IsValidKey` | `ExplainInvalid` |
|---|---|---|---|
| `a`, `b`, and `c` that needs both | `0b101`: `a` and `c` | false: all of `needs`, not any | `c needs b, which is off` |
| the same | `0b111` | true | empty |
| `eight` | tangents and bit 31 | false | `bit 31 names no feature; there are 8` |
| 32 features, no rules | bits 31 and 0 | true: with 32 features no bit is stray | empty |
| `a`; `b` that excludes `a` | `0b11` | false | `b and a cannot both be on`: the rule is `b`'s |
| the same | `0b1110` | false | `bit 2 names no feature; there are 2`, then the same for bit 3 |

@byhand
Q: Alpha blend alone, `0b00001000`?
A: Valid. Alpha blend excludes alpha test, which is off; alpha test's own rule binds only while alpha test is on.
Q: A version that says a pair that excludes each other both ways under each of the two. What is `why`?
A: Three sentences: the two above, then "alpha blend and alpha test cannot both be on". The header says such a pair once, under the earlier feature. "An invalid key says which rule it breaks" fails (`renders/mutations.out`, "6 explain: mutual said twice").
Q: A version that, to say each pair once, skips every feature before the one it is at. What does the fifth row give?
A: An empty list for a key `IsValidKey` calls invalid: `b`'s rule names `a`, which comes before `b`, so it is never said. "A one-way exclusion and stray bits are explained too" fails ("6 explain: one-way said never").
Q: A version that is content with any one of the `needs` on. The first row?
A: `IsValidKey` says true. "A feature without what it needs is not a valid key" fails ("6 valid: needs as any").
Q: A version that makes the stray-bit mask by shifting 1 by the number of features, 32 included. The fourth row?
A: A shift by 32 is undefined in C++, so no compiler promises an answer. Built by cl here, "A bit past the features is not a valid key" failed ("6 valid: the 32-feature shift"). With eight features the change alters nothing, so only that test's 32-feature check can be the one that failed.

**Also required.** `noexcept` on `IsValidKey`'s definition, as the header declares it; cl refuses a definition without
it (MSVC 19.51): `error C2382: 'FRG::Shaders::IsValidKey': redefinition; different exception specifications`. The
stray bits' sentences come after the rules' sentences; no test has a key with both, so that order is checked only by
reading ("6 explain: stray bits before the rules (passes)").

**Write** `IsValidKey` and `ExplainInvalid`.

@details Deeper: outside the header's precondition
Both functions take the feature table as correct, and no test checks it: at most 32 features, and masks that name only
bits of the features. Outside it they can disagree. For two features, `a` needing bit 5, the key `0b01` is invalid to
`IsValidKey` and gets no sentence (`renders/explain99.cpp`, built with "My code"):

@terminal renders/explain99.out 6-6
@end

@nudge
A feature's `needs` is a mask. Masked with it, what must the key give when every feature it needs is on?

@nudge
With 32 features, which bits are stray? Why can that answer not come from a shift?

@nudge
You reach alpha blend, and alpha test is on. How do you know the pair was said already, and when would it not have been?

@mine

@seen Five pass now: the three of `IsValidKey` and the two of `ExplainInvalid`. The other eleven wait for Steps 7 and 8.

## Step 7 · One pipeline {think sim=7} `uint32_t Canonical(const std::vector<Feature>& features, uint32_t key) noexcept;   uint64_t CountValid(const std::vector<Feature>& features);   std::vector<uint32_t> VariantsToBuild(const std::vector<Feature>& features, const std::vector<uint32_t>& used);   uint64_t CountDistinct(const std::vector<Feature>& features);`

Four functions about which keys are one pipeline. A renderer gives `VariantsToBuild` the keys its materials use, and
builds what it returns.

```
uint32_t s = Canonical(eight, 0b00100000);   // s: 0: soft shadows without shadows changes nothing
uint32_t t = Canonical(eight, 0b00110000);   // t: 0b00110000: with shadows, soft shadows stays
uint64_t valid = CountValid(eight);          // valid: 144
uint64_t pipelines = CountDistinct(eight);   // pipelines: 81
std::vector<uint32_t> build = VariantsToBuild(eight, {0b01000000, 0b01100000, 0b01000000});
// build: {0b01000000}: fog; fog with soft shadows is fog, and each pipeline comes once
```

**The contract.** `Canonical` clears each bit that is on whose `onlyWith` is not 0 and not all on, pass after pass,
until a pass clears nothing. `CountValid` counts the valid keys from 0 to 2^N - 1, N the number of features.
`VariantsToBuild` keeps each used key that is valid as asked, in its canonical form, ascending, each once.
`CountDistinct` is the length of `VariantsToBuild` over every key.

@figure chain

Further cases, each a test's:

| Features | Call | Result | Why |
|---|---|---|---|
| `a`, `b`, and `c` that only matters with both | `Canonical`, `0b101`; `0b111` | `0b001`; `0b111` | all of `onlyWith`, not any; with all on, `c` stays |
| `c` only with `b`, `b` only with `a`, declared `c`, `b`, `a` | `Canonical`, `0b011` | 0 | `b` goes (`a` is off), then `c` |
| the same chain declared `a`, `b`, `c` | `Canonical`, `0b110` | 0 | the same, from the other end |
| `eight` | `Canonical`, height fog and tangents | `0b00000010` | height fog without fog |
| `eight` | `VariantsToBuild` of normal map, tangents, both | `{0b10, 0b11}` | normal map alone gets no pipeline |
| `eight` | `VariantsToBuild` of `0b00110000`, `0b10`, `0b11000000`, `0b10` | `{0b10, 0b00110000, 0b11000000}` | ascending, once |
| rain; wet, only with rain; dry, which excludes wet | `VariantsToBuild` of wet and dry, `0b110` | empty | invalid as asked |

@byhand
Q: A version that makes one pass, first feature to last. The second row?
A: `0b001`: the pass looks at `c` while `b` is still on, so `c` stays; then `b` is cleared. "Clearing continues until nothing changes" fails (`renders/mutations.out`, "7 canonical: one pass"). One pass from the last feature fails on the third row ("7 canonical: one pass, last feature first").
Q: The rain, wet and dry material, made canonical first and then checked?
A: Wet only matters with rain, which is off, so the canonical form is dry alone, `0b100`: valid, and built. The material asked for a contradiction. "Invalid keys are not built" fails ("7 build: canonical form checked").
Q: A version of `CountValid` whose loop starts at 1?
A: 143: the key 0, nothing on, is valid and never counted. "The rules cut 256 keys to 144" fails ("7 count: one key short").

**Also required.** The loop's key in `CountValid` and `CountDistinct` holds 2^N: with 32 features a `uint32_t` key
never reaches 2^32. No test has more than eight features, so the key's type is checked only by reading ("7 count: a
`uint32_t` key (passes)").

@details Need a reminder? std::sort and std::unique
`std::sort(v.begin(), v.end())` (`<algorithm>`) puts `v` in ascending order. `std::unique(v.begin(), v.end())` [[moves]]
the first of each run of equal neighbours to the front and returns where they end; what follows is left, not removed:
`{1, 1, 2, 3}` became 1 2 3, then a 3 (`renders/unique99.out`). `v.erase(from, v.end())` removes the elements from
`from` on.
@end

**Write** `Canonical`, `CountValid`, `VariantsToBuild` and `CountDistinct`.

@nudge
`c` only matters with `b`, and `b` only with `a`. When can clearing `b` make `c` change nothing, and how does your loop
see it?

@nudge
What is the largest key a `uint32_t` holds, and how many keys does a loop over 32 features count?

@nudge
For the rain, wet and dry material, which key must `IsValidKey` be asked about: the one the material asked for, or its
canonical form?

@mine

@seen Eleven pass now. The five of `SpecializationFor` wait for Step 8.

## Step 8 · The constants {think sim=8} `Specialization SpecializationFor(const std::vector<Feature>& features, uint32_t key);`

`SpecializationFor` makes the `Specialization` that tells the one compiled shader which [[variant]] a key is: for each
feature, a map entry and a value. Feature i is the shader's `layout(constant_id = i) const bool` constant (Step 3).

```
Specialization s = SpecializationFor(eight, 0b01000010);
// s.entries: 8; entry i: constantID i, offset 4 x i, size 4
// s.data: 0, 1, 0, 0, 0, 0, 1, 0
VkSpecializationInfo info = s.Info();
// info: mapEntryCount 8, dataSize 32, pMapEntries s.entries.data(), pData s.data.data()
```

**The contract.** One entry and one value per feature, in the features' order. Entry i fills constant i with the four
bytes at offset 4 x i. Value i is `VK_TRUE` when bit i of the key is on, `VK_FALSE` when it is off.

@byhand
Q: Entry 6 and value 6, for this key?
A: Constant 6, offset 24, size 4; value 1, `VK_TRUE`: fog is on.
Q: A version that numbers the [[ids]] from 1. What does the shader see for this key?
A: Alpha test and height fog, Step 3's case 2, and the layer says nothing. "One specialization constant per feature, numbered as the feature" fails, and so does the GPU test (`renders/mutations.out`, "8 spec: [[ids]] from 1").
Q: A version that leaves the bit in place. What is value 6?
A: 64. The specification allows only `VK_TRUE` or `VK_FALSE` where a `VkBool32` is expected (`renders/spec-1.4.357.txt`). "The data holds each feature's bit, as 0 or 1" fails ("8 spec: bit left in place").
Q: A version that counts offsets in values, not bytes. Entry 6's offset?
A: 6, not 24. "Each constant is a four-byte VkBool32" fails, and the GPU test ("8 spec: bool offsets").
Q: A version that makes entries only for the features that are on?
A: Two entries for eight values. Three tests fail: the [[ids]], the four bytes, and the info ("8 spec: entries only for features that are on").

**Also required.** The offset is a `uint32_t`, and `i * sizeof(VkBool32)` a `size_t`: inside braces that is a
narrowing conversion, which C++ does not allow. At TestEngine's warning level, /W3, cl (MSVC 19.51) builds it without
a word. So the cast that says the conversion is meant is checked only by reading.

**Write** `SpecializationFor`.

@nudge
Step 3's case 3 put the values at bytes 0 to 7. Which byte does value i start at, and how do you say that without
writing 4?

@nudge
`VK_TRUE` is 1. What does `key & (1u << 6)` give when fog is on, and is that `VK_TRUE`?

@mine

@seen All 16. The info test reads your result through Lesson 21's `Specialization::Info`. The GPU test builds a
compute pipeline for two keys with Lesson 55's `SetSpecialization` and reads back what the shader saw; without a Vulkan
device it is reported as skipped.

# Run the tests

## Step 9 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 99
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

**Done when** all 16 pass, and `TestEngine.bat 99 upto` passes too. The GPU test needs a GPU; without one it is
skipped, and says so.

@details Deeper: how the tests themselves were tested
30 wrong versions of the [[reference]] engine's code for this lesson, at least one against each rule of Steps 6 to 8,
were run against the tests (`renders/mutations.py`, `renders/mutations.out`). The 28 aimed at a rule a test checks
were all caught. The two marked "(passes)" break a rule no test can see, and every test passes with them.
@end

@box At work
A renderer with a material system builds what its scenes use, not every key: the materials' keys go through
`VariantsToBuild` when content is loaded, and an invalid key stops the load with `ExplainInvalid`'s sentences. The
pipelines go through [Lesson 47](lesson:47)'s pipeline cache, so that a driver that keeps compiled code there need not
compile them again on the next run.
@end

# Where this shows up next

- [Lesson 100](lesson:100) is dynamic state: state the command buffer sets before each draw instead of a pipeline
  fixing it, so that one pipeline does the work of many. It counts its pipelines as Step 2 did.
- [Lesson 101](lesson:101), shader objects and pipeline libraries, starts from Step 2's count too.
