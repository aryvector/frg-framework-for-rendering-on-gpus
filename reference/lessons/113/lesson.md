lesson: 113
title: Testing: from the spec to a test
emoji: 📜
kind: Testing
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then four steps of tests, each judged.
shape: 4

# Warm-up

One fixit from Lesson 112, about ten minutes. A colleague's copy of the check passes an object drawn twice. Before you
open a hint, say what `count` holds after the loop when the first appearance ends in `break`.

@fixit 112a

# Before you start

@outcome
Tests written from the specification's rules. For each rule of one command, a case that breaks it and nothing else,
and a case at its edge that must be allowed. Then the validation layer as a second reader of the same rules, and a run
that shows where the results went. You write four tests of `QueryCopy`, a small check given to you that keeps the rules
of `vkCmdCopyQueryPoolResults` before it records one. First, measurements on the course's GPU (lavapipe, which runs on
the CPU) with validation layer {os|1.4.357|1.4.370}. They show what the layer reports for each rule broken, where {os|it|an older layer} and the
specification's words part, and every byte of three copies run. Then the judge runs your tests on the correct code and
on fifteen planted bugs.

**Time:** about two hours: ten minutes of warm-up, thirty of reading with measurements, then four steps of tests,
each judged.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A rule is a sentence with a number {background}

**What it is for.** Every Vulkan command in the specification ends with its *valid usage*: sentences with "must" in
them. Each has a VUID, a valid usage [[ID]] ([Lesson 03](lesson:3#step-6), Step 6), such as
`VUID-vkCmdCopyQueryPoolResults-dstBuffer-00825`, by which the validation layer names the rule it saw broken. A rule
is something a test can break on purpose.

**Where it sits.** This lesson's command is `vkCmdCopyQueryPoolResults`. A query pool
([Lesson 80](lesson:80#step-1), Step 1) holds numbered queries, each a slot the GPU writes a result into, such as a
timestamp; [Lesson 80](lesson:80) read them on the CPU with `vkGetQueryPoolResults`. `vkCmdCopyQueryPoolResults` is
the GPU's way: a command, recorded in a command buffer, that copies the results of some queries into a buffer
([Lesson 84](lesson:84) used it for an occlusion count). Its arguments after the command buffer, one a row:

| Argument | What it is | In the copy most of this lesson starts from |
|---|---|---|
| `queryPool` | the pool the results come from | a timestamp pool of 4 queries |
| `firstQuery` | the first query copied | 0 |
| `queryCount` | how many queries are copied | 4 |
| `dstBuffer` | the buffer the results go into | 128 bytes |
| `dstOffset` | the byte of the buffer where the first result goes | 8 |
| `stride` | the bytes from one query's result to the next | 24 |
| `flags` | how each result is written | the three below |

Three flags matter here, each on its own:

- `VK_QUERY_RESULT_64_BIT`: each value takes 8 bytes; without it, 4.
- `VK_QUERY_RESULT_WITH_AVAILABILITY_BIT`: after each value, a second number of the same size, saying whether the
  query had a result.
- `VK_QUERY_RESULT_WAIT_BIT`: the copy waits until each query has its result.

For occlusion and timestamp pools, eleven of its rules in version 1.4.357 of the specification are about what a check
can see in the arguments, before recording:

| VUID | The rule, in the specification's words |
|---|---|
| `firstQuery-09436` | firstQuery must be less than the number of queries in queryPool |
| `firstQuery-09437` | The sum of firstQuery and queryCount must be less than or equal to the number of queries in queryPool |
| `queryCount-09438` | If queryCount is greater than 1, stride must not be zero |
| `queryType-09439` | If the queryType used to create queryPool was VK_QUERY_TYPE_TIMESTAMP, flags must not contain VK_QUERY_RESULT_PARTIAL_BIT |
| `dstOffset-00819` | dstOffset must be less than the size of dstBuffer |
| `flags-00822` | If VK_QUERY_RESULT_64_BIT is not set in flags then dstOffset must be a multiple of 4 |
| `queryCount-12254` | If queryCount is greater than 1 and VK_QUERY_RESULT_64_BIT is not set in flags then stride must be a multiple of 4 |
| `flags-00823` | If VK_QUERY_RESULT_64_BIT is set in flags then dstOffset must be a multiple of 8 |
| `queryCount-12255` | If queryCount is greater than 1 and VK_QUERY_RESULT_64_BIT is set in flags then stride must be a multiple of 8 |
| `dstBuffer-00824` | dstBuffer must have enough storage, from dstOffset, to contain the result of each query, as described here |
| `dstBuffer-00825` | dstBuffer must have been created with the VK_BUFFER_USAGE_TRANSFER_DST_BIT usage flag set |

(Each VUID begins `VUID-vkCmdCopyQueryPoolResults-`; the words are the registry's, `validusage.json` of the Vulkan SDK
1.4.357, as the layer quoted them in `renders/words.out`. In 00824, "here" links to the part of the specification
Step 4 reads.)

**The subject.** `QueryCopy` (in `subject\QueryCopy.hpp`) is a check given to you. A `QueryCopy` describes one copy:
the pool's type and size, the queries, the buffer's size and usage, the offset, the stride and the flags.
`QueryCopyProblems` lists the rules it breaks, each ending with its VUID in parentheses; `QueryCopyEnd` says where
its results end; `RecordQueryCopy` records the copy only when nothing is broken. It keeps nine rules, not eleven: its
header lists the stride with the offset under 00822 and 00823. It checks a stride's alignment even for one query,
where 12254 and 12255 ask it only for more than one. No copy in this lesson has one query and a stride out of line,
so its tests never see that; Step 11 is where the two numberings meet.

**One rule, two tests.** A test that breaks a rule, and only it, finds a rule left out or named wrongly. A test on the
allowed side of the rule's edge finds a rule kept too strictly:

@figure rule

@details Deeper: the rules QueryCopy does not check
The command has more rules. Performance queries (09440, 09441, 03232, 02734), a Qualcomm extension's elapsed-time
queries (12424) and the status results of the video extensions (09442, 09443, 11874) are about pools and flags this
course does not use. Others depend on what earlier commands did: no query may be uninitialized when the copy runs
(09402), each must have been made available by commands executed before it (08752), none may still be active (07429).
A buffer that is not sparse must be bound completely and contiguously to one `VkDeviceMemory` (00826). The command
buffer must be recording, outside a render pass and outside a video coding scope, from a pool whose queue can do
graphics or compute. And every command has the implicit rules: valid handles and flag bits, all from one device. None
of these is in a `QueryCopy`'s arguments. Step 12's run keeps the second group: it resets and writes each query before
the copy, with the layer watching.
@end

## Step 2 · Measured: each rule broken alone {background}

A program, `renders/measure113.cpp`, records the same copy again and again, each time with one rule broken, into a
command buffer that is never submitted, with validation layer {os|1.4.357|1.4.370} on lavapipe. Its messenger
([Lesson 10](lesson:10#step-9), Step 9) hears the layer's errors and warnings and returns `VK_FALSE`, which lets each
call go on to the driver; "said nothing" below means it heard none. What it printed (`renders/make.out`):

@terminal renders/make.out 1-32

Every rule, broken alone, was reported once, with its own VUID, and nothing else was. The two offsets were named 00822
and 00823, the two strides 12254 and 12255: `QueryCopy` names all four 00822 or 00823 (Step 1). Two cases need a word.
"firstQuery 4, queryCount 0" breaks 09436 alone: 4 + 0 is 4, which 09437 allows. The buffer of 88 bytes would hold the
four values without their availability: the rule counts both.

Two of the messages whole (section 6 of the same run; `\n` is a line break in the text, and a handle's value may differ
from run to run):

@terminal renders/make.out 117-129

The message ends with a link to the rule, and the VUID is the link's last part, after `#`. It appears nowhere else in
the text. Step 11 reads it there.

## Step 3 · Measured: two at once, and each edge {background}

@terminal renders/make.out 33-59

Two rules broken at once gave two VUIDs. A test that broke both and asked only that something be reported would pass
on a check that kept one and forgot the other. So each case breaks one rule.

At the edges, the layer said nothing where a rule allows exactly what was asked:

- the pool's last query;
- one query with a stride of 0;
- no queries at an aligned offset;
- `VK_QUERY_RESULT_PARTIAL_BIT` on an occlusion pool (09439 refuses it only on a timestamp pool).

{os|But it reported 00824 for the buffer of 96 bytes, which holds the copy's results exactly,
and for the 32-bit copy's 48 bytes, which do too. Step 4 is about that.|And the buffer of 96 bytes, which holds the copy's results exactly, and the 32-bit copy's 48 bytes, which do too. An
older layer reported 00824 for both. Step 4 is about that.}

## Step 4 · Measured: where the layer and the specification part {background}

@linux Fixed in the layer on this system
This step is about the layer 1.4.357, as the course ran it on Windows, so everyone sees its output. The layer 1.4.370,
which ran on Linux, draws the line where the course does. Its lines for the same four buffers:

@terminal renders/make.linux.out 50-58

Its message has the course's formula in it: "Query size equation: dstOffset + ((queryCount - 1) * stride) + querySize",
which is 8 + 3 × 24 + 16 = 96. Read on for how to find such a thing when a tool has it wrong.
@end

@terminal renders/make.out 60-70 linux same

The layer {os||1.4.357} says what it counts: "storage required (104) equal to dstOffset + (queryCount * stride)". A whole stride for
every query, the last one included.

The specification says where the results go, in its chapter on queries (Vulkan-Docs 1.4.357,
`queries-operation-memorylayout`, the place 00824's "here" links to). Its words: "The first query's result is written
starting at the first byte requested by the command, and each subsequent query's result begins stride bytes later."
It gives no
formula for the total. The course reads it so: query i's result starts at dstOffset + i × stride, and the last one
takes its own 16 bytes, not a whole stride. The copy then ends at 8 + 3 × 24 + 16 = 96, and a buffer of 96 to 103 bytes
is enough, where the layer reports 00824.

It parts the other way too. One query with a stride of 0 writes its 16 bytes from byte 8 to byte 23. Buffers of 16
and of 23 bytes cannot hold them, and the layer, counting 8 + 1 × 0 = 8, said nothing for either.

@figure line

So the layer is one reading of the rules, {os|version 1.4.357 here, and it can be wrong|and version 1.4.357 was wrong} in both directions. `QueryCopy`
keeps the reading of the words. Your tests do the same: Step 10's edges follow the words, with no layer, and Step 11,
which asks the layer, uses only cases where the two agree{os||, with either version}.

## Step 5 · Measured: a copy, run {background}

The rules say where results may go; a run shows where they went. Four timestamps written, then copied into a buffer
whose every byte was `0xAB`, three times: 64-bit, 32-bit, and queries 1 and 2 alone. After each run, the same four
queries read the CPU's way, with `vkGetQueryPoolResults`, 64-bit:

@terminal renders/make.out 71-116

@figure layout

Each query's value at dstOffset + i × stride, its availability straight after it, and every other byte as it was.
`firstQuery` picks which query comes first, not where it goes: the copy of queries 1 and 2 put query 1 at byte 8. The
availability was 1. The specification asks only for a value that is not 0: "A value of zero indicates that the results
are not yet available, otherwise the query is complete and results are available".

A timestamp is the GPU's counter, so a test cannot know its value beforehand. It can read the same query a second way,
with `vkGetQueryPoolResults`, and compare. In 32 bits, each value read was over 32 bits, and the copy wrote its low 32
bits, as [Lesson 80](lesson:80#step-3), Step 3 measured `vkGetQueryPoolResults` doing; the specification allows "either
wrap or saturate" (all ones). No two of the four timestamps were equal in any run. That matters: a copy from the wrong
query shows only because the values differ.

@details Deeper: when 32 bits must wrap
In version 1.4.357 the sentence after "either wrap or saturate" adds: "If the maintenance7 feature is enabled, for an
unsigned integer query, the 32-bit result value must be equal to the 32 least significant bits of the equivalent 64-bit
result value." Neither the measurement nor the tests enable `maintenance7`, so both stay allowed here.
@end

## Step 6 · What one narrow test misses {background}

One test: for each broken case of Step 2, `QueryCopyProblems` must not be empty, and the copy every case starts from
must give no problem. The other three tests empty. Judged (`renders/narrow.out`; its file holds Step 9's base and
twelve cases, so it is not in your copy):

@terminal renders/narrow.out 15-44

It finds five bugs: 01, 03, 07 and 13, where a broken case is not refused at all, and 04, which refuses the copy every
case starts from. It misses ten:

- Bug 05 refuses the short buffers, but names the offset's rule, 00819.
- Bugs 02, 06 and 12 refuse too much, which no broken case can show; bug 02 also allows too much, a buffer of 23
  bytes for one query's 16 bytes from byte 8.
- Bugs 10 and 11 get the size wrong only where no broken case looks: a stride too large to add up, and flags without
  availability.
- Bug 08 records what it refuses, and bugs 09, 14 and 15 record a copy other than the one checked: no look at
  `QueryCopyProblems` sees either.

## Step 7 · Four tests {background}

- **each rule broken alone**: exactly one problem, with that rule's VUID. Finds a rule left out, or named wrongly.
- **each edge, allowed**: no problem on the allowed side of every rule, `QueryCopyEnd` against an end worked out by
  hand, and one byte short refused. Finds a rule kept too strictly, and a wrong end.
- **the layer**: each broken case refused by `RecordQueryCopy` with nothing recorded, then recorded directly, and the
  layer's VUID the one `QueryCopy` named. Finds a check that records what it refuses.
- **a run**: three copies recorded by `RecordQueryCopy`, run, and every byte read. Finds a recording with the wrong
  first query, count, flags, offset or stride.

Which test fails on which bug, every test of this lesson's answer run on every bug, each in a process of its own as the
judge runs them (`renders/matrix.out`):

@figure matrix

Every bug fails at least one test. Bugs 02, 06, 10, 11 and 12 fail only the edges, 08 only the layer, 09, 14 and 15
only the run. The first test catches nothing the third does not, on this machine; but the third needs a GPU and the
layer, and the first runs anywhere. The judge names only the first test that catches a bug; this figure has every test
that fails on each.

# Part 2 · Where the code goes

## Step 8 · Your file, and the judge as shipped {background}

Everything is in `testing\113-from-the-spec-to-a-test\`:

| File | What it is |
|---|---|
| `subject\QueryCopy.hpp` | the rules `QueryCopy` keeps, with their VUIDs, and where the results go. Read it |
| `subject\QueryCopy.cpp` | the code. Given; you do not change it |
| `MyTests.cpp` | yours: four tests, each with its title, why it matters, a hint, and an empty body |
| `judge.txt`, `planted\` | one world, this GPU, and fifteen bugs. Read them after the judge has named them |

Keep the titles and the suite `TEST_SUITE("L113")`: the judge runs that suite and finds the tests by their titles. As
shipped, every test is empty. From the course folder:

```
JudgeTests.bat 113
```

@terminal sim/step-0.txt 7-33

No problem on the correct code, and no bug caught.

# Part 3 · Write the tests

## Step 9 · Each rule broken alone {think sim=9}

"Each rule broken alone is reported once, with its own VUID" checks the nine rules one by one. `QueryCopyProblems`
reads only the `QueryCopy` it is given: no device, no Vulkan call, so this test runs anywhere, on the CPU alone. A
`QueryCopy` is a plain struct of the copy's arguments and what the check needs to know of the pool and the buffer:

```
QueryCopy b;                                                // every field its default: 0, a timestamp pool
b.poolQueries = 4u, b.firstQuery = 0u, b.queryCount = 4u;   // queries 0 to 3 of a pool of 4
b.bufferSize = 128u, b.bufferUsage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
b.dstOffset = 8u, b.stride = 24u;                           // query i's result starts at 8 + i * 24
b.flags = VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT | VK_QUERY_RESULT_WAIT_BIT;
std::vector<std::string> none = QueryCopyProblems(b);       // none: empty: every rule kept
b.firstQuery = 1u;                                          // queries 1 to 4: one past the pool's last
std::vector<std::string> one = QueryCopyProblems(b);        // one: 1 problem, "firstQuery + queryCount, 5, is more than the pool's 4 queries (VUID-vkCmdCopyQueryPoolResults-firstQuery-09437)"
b.firstQuery = 0u, b.flags = VK_QUERY_RESULT_WITH_AVAILABILITY_BIT | VK_QUERY_RESULT_WAIT_BIT, b.stride = 22u;
std::vector<std::string> stride = QueryCopyProblems(b);     // stride: 1 problem, "dstOffset 8 and stride 22 must be multiples of 4 for 32-bit values (VUID-vkCmdCopyQueryPoolResults-flags-00822)"
```

The first copy is the **base**, the one every case starts from: the layer said nothing for it (Step 3). Each case is
the base with one change, so the one problem reported can only be that change's rule.

**The contract.** The base gives no problem. Each of the twelve cases below gives exactly one problem, ending with
`(`, the case's VUID written out in full and `)`; a failure names the case, the VUID wanted and every problem that came.

| Case | The base with | VUID | A bug that misses it |
|---|---|---|---|
| 1 | firstQuery 4, queryCount 0 | `firstQuery-09436` | none |
| 2 | firstQuery 1 | `firstQuery-09437` | none |
| 3 | queryCount 2, stride 0 | `queryCount-09438` | none |
| 4 | `VK_QUERY_RESULT_PARTIAL_BIT` added | `queryType-09439` | none |
| 5 | dstOffset 128, queryCount 0 | `dstOffset-00819` | none |
| 6 | 32-bit (no `VK_QUERY_RESULT_64_BIT`), dstOffset 2 | `flags-00822` | none |
| 7 | 32-bit, stride 22 | `flags-00822` | 13: checks a stride only for 64-bit values |
| 8 | dstOffset 4 | `flags-00823` | 01: aligns 64-bit values to 4 |
| 9 | stride 20 | `flags-00823` | 01 |
| 10 | a buffer of 95 bytes | `dstBuffer-00824` | 03 (its end is 88); 05 names `dstOffset-00819` |
| 11 | a buffer of 88 bytes | `dstBuffer-00824` | 03; 05 names `dstOffset-00819` |
| 12 | a buffer for `VK_BUFFER_USAGE_TRANSFER_SRC_BIT` only | `dstBuffer-00825` | 07: no usage check |

Cases 1 and 5 have no queries: nothing to store, so the size rule does not apply. No planted bug misses cases 1 to 6:
those rows are checked only by reading your test.

@byhand
Q: Case 1, firstQuery 4 and queryCount 0. Why does it break 09436 and not 09437 too?
A: 4 + 0 is 4, which is not more than the pool's 4: 09437 allows it. 4 is not less than 4: 09436 does not.
Q: You write case 7's VUID as `queryCount-12254`, the layer's. What happens on the correct `QueryCopy`?
A: Your test fails on correct code: `QueryCopy` names `flags-00822` for it, as the trace's third call shows. The VUIDs this test wants are the subject header's.
Q: The test asks only for "at least one problem, ending with the VUID". Which planted bug slips through then?
A: None. Bug 04 adds a second problem, 09437, to the nine cases whose firstQuery + queryCount is 4; but it also refuses the base, which fails the test anyway. So "exactly one" catches no planted bug on its own: checked only by reading. Write it all the same: a check that reports a second, wrong rule is wrong too.
Q: Why check the base first?
A: A check that refused everything would pass every negative case for the wrong reason. Bug 04 refuses the base, and the judge names this test for it.

**Also required.** Every test inside `TEST_SUITE("L113")` (the judge runs that suite only). `Base()`, the twelve cases
and a function that writes the problems one a line go above the first test, in an unnamed namespace: Steps 10 to 12
use them too. The base's flags include `VK_QUERY_RESULT_WAIT_BIT`, which Step 12's run needs.

**Write** the test in `MyTests.cpp`.

@details Need a reminder? An unnamed namespace, and a lambda that takes auto
`namespace { ... }` with no name makes what is inside it visible in this file only. A lambda whose parameter is `auto`
takes an argument of any type: `[](auto f) { ... }` can be given a different small lambda at each call.
@end

@nudge
Twelve cases, each the base with a change or two. What one small helper would let each case be one line: its name, its
VUID, and the change?

@nudge
Run here with `name` a `const char*`, `CHECK_MESSAGE(false, name << ...)` printed `1` for the name, where a
`std::string` printed it whole (`renders/stumbles.out`). What type keeps a case's name and VUID printable?

@nudge
`std::string` has a C++20 member that asks whether a string ends with another. What ending does each case want?

@mine

@seen

## Step 10 · Each edge {think sim=10}

"At each rule's edge the copy is allowed, and ends where the specification puts it" looks at the other side of every
rule. Step 9's cases all break a rule, so a check that refused more than the rules do would pass them all. Bugs 02, 06
and 12 do (Step 6). So do bugs 10 and 11, which get a size wrong where no broken case looks. Still arithmetic over a
struct, no GPU. Two more functions of the subject are `QueryResultBytes(flags)`, the bytes one query's result takes,
and `QueryCopyEnd(copy)`, the first byte after what a copy writes:

```
QueryCopy b = Base();                                       // Step 9's base: 4 queries from byte 8, stride 24, 64-bit with availability
VkDeviceSize one = QueryResultBytes(b.flags);               // one: 16: a value and its availability, 8 bytes each
VkDeviceSize end = QueryCopyEnd(b);                         // end: 96, which is 8 + 3 * 24 + 16
b.bufferSize = 96u;
std::vector<std::string> fits = QueryCopyProblems(b);       // fits: empty: 96 bytes hold the results exactly
b.bufferSize = 95u;
std::vector<std::string> tight = QueryCopyProblems(b);      // tight: 1 problem, "the results end at byte 96, past the buffer's 95 (VUID-vkCmdCopyQueryPoolResults-dstBuffer-00824)"
b.queryCount = 0u;
VkDeviceSize nothing = QueryCopyEnd(b);                     // nothing: 8: with no queries, the end is dstOffset
```

**The contract.** Each of the eight edges below gives no problem, and its `QueryCopyEnd` equals the end in the table,
written in your test as a number. `QueryResultBytes` gives 16, 8, 8 and 4 for the four sets of flags below. The three
copies that do not fit each give exactly one problem, ending `(VUID-vkCmdCopyQueryPoolResults-dstBuffer-00824)`, and
the last one's end is the largest `VkDeviceSize`.

| Edge: the base with | End | A bug it shows |
|---|---|---|
| nothing changed | 96 | 02 gives 104, whole strides |
| a buffer of 96 bytes | 96 | 02 refuses it |
| firstQuery 2, queryCount 2: the pool's last query | 48 | 04 refuses it |
| firstQuery 3, queryCount 1, stride 0 | 24 | 06 asks a stride of one query |
| queryCount 1, stride 0, a buffer of 24 bytes | 24 | 06 refuses it; 02 gives 8 |
| 32-bit, dstOffset 4, stride 12, a buffer of 48 bytes | 48 | 02 refuses it |
| queryCount 0, dstOffset 120 | 120 | none: checked only by reading |
| an occlusion pool, `VK_QUERY_RESULT_PARTIAL_BIT` added | 96 | 12 refuses PARTIAL on every pool |

| Flags | `QueryResultBytes` | Bug 11, availability always |
|---|---|---|
| 64-bit, availability, wait (Step 9's base) | 16 | 16 |
| availability, wait | 8 | 8 |
| `VK_QUERY_RESULT_64_BIT` alone | 8 | 16 |
| none | 4 | 8 |

| Does not fit: the base with | Why | A bug it shows |
|---|---|---|
| a buffer of 95 bytes | one short of 96 | 03 lets it through (its end is 88); 05 names `dstOffset-00819` |
| queryCount 1, stride 0, a buffer of 23 bytes | one short of 24 | 02 lets it through |
| stride 2^64 - 8 | the end does not fit in 64 bits | 10 wraps round to an end of 0, and sees no problem |

@byhand
Q: Your test works each end out with `QueryCopyEnd`'s own formula, not as a number. What can it no longer catch?
A: A mistake in that formula: the test agrees with whatever the subject computes the same way. Bug 02 works the end out as whole strides; a test that did too would say 104 is right for the base.
Q: The 32-bit edge: dstOffset 4, stride 12, four queries. Where does it end, and what did the layer say?
A: 4 + 3 × 12 + 8 = 48, an exact fit for its 48 bytes. The layer {os|reported 00824 for it|said nothing; version 1.4.357 reported 00824}, counting 4 + 4 × 12 = 52 (Step {os|3|4}).
Q: The stride 2^64 - 8. What is 8 + 3 × stride + 16 in 64 bits, and what does `QueryCopyEnd` give?
A: 3 × 2^64, which wraps round to 0: inside any buffer. `QueryCopyEnd` gives 18446744073709551615, every bit set, which is past the end of the base's 128 bytes. 2^64 - 8 is a multiple of 8, so no alignment rule is broken: the size rule is the only problem.
Q: Which edge alone shows bug 12?
A: The occlusion pool with `VK_QUERY_RESULT_PARTIAL_BIT`: 09439 is for timestamp pools only. Bug 12 refuses no other edge.

**Also required.** The 32-bit edge's dstOffset 4 and stride 12 are not multiples of 8, so a check that asked 32-bit
values for 8-byte alignment would refuse it. Of the fifteen planted bugs only two refuse this edge: 02 for its end,
and 04, which refuses the base too. None asks that alignment, so that half of the edge is checked only by reading.

**Write** the test.

@details Need a reminder? The largest unsigned value
`~VkDeviceSize(0)` turns every bit of a 64-bit 0 on: 2^64 - 1. `~VkDeviceSize(7)` turns on every bit but the lowest
three: 2^64 - 8.
@end

@nudge
Step 9's helper made a case from a name, a VUID and a change. What does an edge carry in place of the VUID?

@nudge
A plain `CHECK(a == b)` prints both sides when it fails. Which checks need nothing more?

@mine

@seen

## Step 11 · Ask the layer {think sim=11}

"A broken copy is refused and records nothing; recorded anyway, the layer names the same rule" brings in the second
reader. The VUIDs in `QueryCopy` were written by hand from the specification; the layer read the same rules on its own.
It judges the real pool and buffer, not the `QueryCopy`, so each case gets a real buffer of its size and usage. The
frame is a GPU test's ([Lesson 52](lesson:52#step-7), Step 7): `FRG_REQUIRE_GPU()` skips where there is no GPU, and
`FRG::Test::MakeKit()` gives a kit, a device with the validation layer on, an allocator and a command pool.
`FRG::Test::MakeBuffer` ([Lesson 54](lesson:54#step-11), Step 11) makes a buffer in the kit. A
`FRG::Test::ValidationWatch` called `watch` counts the validation errors from the moment it is made; `watch.New()` is
that count.
For one case, with a timestamp pool of 4 queries made with `vkCreateQueryPool` and a command buffer `cmd` from the
kit's pool, begun and never submitted:

```
QueryCopy b = Base();
b.flags = k32, b.stride = 22u;                              // b: 32-bit values, stride 22: flags-00822, by QueryCopy
Buffer buffer = FRG::Test::MakeBuffer(*kit, b.bufferSize, b.bufferUsage, MemoryUsage::DeviceLocal);   // a real buffer of 128 bytes, for TRANSFER_DST
FRG::Test::ValidationWatch refused;
Result<void> recorded = RecordQueryCopy(cmd, pool, buffer.Handle(), b);   // recorded: an error, InvalidArgument; refused.New(): 0
FRG::Test::ValidationWatch direct;
vkCmdCopyQueryPoolResults(cmd, pool, b.firstQuery, b.queryCount, buffer.Handle(), b.dstOffset, b.stride, b.flags);   // direct.New(): 1
std::string said = LastValidationErrorOnThisThread();       // said ends "queries.html#VUID-vkCmdCopyQueryPoolResults-queryCount-12254)"
```

(`k32` holds the flags of Step 9's third copy, the 32-bit ones; `LastValidationErrorOnThisThread` is [Lesson 05](lesson:5#step-17), Step 17's: the
text of the last error the layer reported.) The tests' messenger returns `VK_TRUE`, which tells the layer to stop each
call it reports: the direct copy never reaches the driver, and nothing is submitted.

@figure watches

**The contract.** For each of Step 9's twelve cases, `RecordQueryCopy` fails with 0 new errors, and the same copy
recorded directly gives exactly 1 new error, whose text holds `#`, the VUID `QueryCopyProblems` named, and `)`.

What the layer named for each case, run here (the same as Step 2):

| Cases | `QueryCopy` names | The layer's link ends |
|---|---|---|
| 1 to 6, 8, 10 to 12 | its VUID | `#` and the same VUID, then `)` |
| 7, a 32-bit stride | `flags-00822` | `#VUID-vkCmdCopyQueryPoolResults-queryCount-12254)` |
| 9, a 64-bit stride | `flags-00823` | `#VUID-vkCmdCopyQueryPoolResults-queryCount-12255)` |

Bug 08 records the copy before it checks it: `RecordQueryCopy` still fails, but the first watch counts 1 new error,
the copy it recorded. The judge catches it with this test only.

@byhand
Q: Why only Step 9's broken cases, and not Step 10's edges too?
A: At the size rule's edge {os|the two readers part: the layer reported|an older layer parts from the course: version 1.4.357 reported} 00824 for the exact fit of 96 bytes, which the course's reading, and `QueryCopy`, allow (Step 4). That edge would fail on correct code{os||, with that layer}. On the broken cases both agree.
Q: Why match `#`, the VUID and `)`, and not the VUID alone?
A: The VUID is at the end of the message's link, after its `#` and before the closing `)` (Step 2). The two marks also stop a VUID that is the start of a longer one from matching.
Q: Why exactly 1 new error, and not "at least 1"?
A: Each case breaks one rule, and the layer reported one (Step 2). A second error would be a second rule broken, which "at least 1" lets through.
Q: This test makes twelve errors on purpose. What would `FRG_CHECK_NO_VALIDATION_ERRORS` at its end do?
A: Fail on correct code. A watch made at the test's start would count all twelve errors; this test leaves that check out.

**Also required.**

- One timestamp pool of 4; for each case a buffer of its own size and usage, and a command buffer of its own, begun,
  then ended and freed. For `flags-00822`, `queryCount-12254` is accepted in place of the VUID, and for `flags-00823`,
  `queryCount-12255` (the table above).
- Where the layer is not installed, the test is skipped with its reason:
  `FRG_REQUIRE_GPU()`, then `FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), reason)`
  ([Lesson 52](lesson:52#step-1), Step 1; [Lesson 72](lesson:72#step-10), Step 10). Without the layer the direct
  recording gives no error, and the test would fail on correct code. The judge has one world, with the layer, so the
  skip is checked only by reading.
- The count of exactly one and the VUID comparison, taken out together, lose no planted bug. Without them, this test
  no longer fails on bugs 04 and 05 (`renders/matrix-lean.out`), which Step 9's test catches. The judge still said
  PASS (`renders/lean.out`). Write them all the same.
- Destroy the pool with `vkDestroyQueryPool` after the last case.

**Write** the test.

@nudge
The VUID `QueryCopyProblems` named sits inside the last parentheses of its one problem. Which `std::string` member
finds the last `"(VUID-"`, and where does the VUID end?

@nudge
A command buffer by hand: from which pool does `vkAllocateCommandBuffers` take it, and which two calls end its life
before the next case?

@mine

@seen

## Step 12 · A run, read byte by byte {think sim=12}

"A copy run writes each query's value and availability where the specification says, and nothing else" sees what
the other tests cannot. A recording with the wrong first query, count, flags, offset or stride passes every look at its
arguments (Step 5). It runs copies and reads every byte. `FRG::Test::Run` ([Lesson 54](lesson:54#step-11), Step 11)
records your commands, submits them and waits. `vkCmdResetQueryPool` makes queries ready to be written, and
`vkCmdWriteTimestamp2` writes the GPU's counter into one ([Lesson 80](lesson:80#step-1), Step 1).
`RecordHostReadBarrier` ([Lesson 26](lesson:26#step-15), Step 15) makes the copy's writes visible to the CPU. For one
copy, with the kit and a timestamp pool of 4:

```
QueryCopy b = Base();                                       // 4 queries from byte 8, stride 24, 64-bit with availability
Buffer buffer = FRG::Test::MakeBuffer(*kit, b.bufferSize, b.bufferUsage, MemoryUsage::HostVisible);
std::memset(buffer.MappedData(), 0xAB, size_t(b.bufferSize));   // all 128 bytes 0xAB
FRG::Test::Run(*kit, [&](VkCommandBuffer cmd) {
    vkCmdResetQueryPool(cmd, pool, 0u, b.poolQueries);
    for (uint32_t q = 0u; q < b.poolQueries; ++q)
        vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, pool, q);
    Result<void> recorded = RecordQueryCopy(cmd, pool, buffer.Handle(), b);   // recorded: a success
});                                                         // submitted, and waited for
const unsigned char* bytes = static_cast<const unsigned char*>(buffer.MappedData());
uint64_t value = 0u;
std::memcpy(&value, bytes + 8, 8u);                         // value: query 0's timestamp, as vkGetQueryPoolResults reads it
uint64_t available = 0u;
std::memcpy(&available, bytes + 16, 8u);                    // available: 1 on this GPU
unsigned char gap = bytes[24];                              // gap: 0xAB: bytes 24 to 31 are as they were
```

After the copy, inside the same function, the run records `RecordHostReadBarrier` from `VK_PIPELINE_STAGE_2_COPY_BIT`
and `VK_ACCESS_2_TRANSFER_WRITE_BIT`, the copy's stage and its writes. The copy's flags hold
`VK_QUERY_RESULT_WAIT_BIT`. The specification (Vulkan-Docs 1.4.357, chapter on queries) says of it: "If
VK_QUERY_RESULT_WAIT_BIT is set, this command defines an execution dependency with any earlier commands that writes
one of the identified queries." So the copy waits for the four timestamps written before it, with no barrier between
them in the code. That is the specification's sentence; no run here shows it.

**The contract.** Three copies, each into a host-visible buffer of its size and usage whose every byte was `0xAB`, run
after a reset and four timestamps. For each query copied, the i-th: at dstOffset + i × stride, the value
`vkGetQueryPoolResults` reads for query firstQuery + i, then an availability that is not 0. A 32-bit copy writes that
value's low 32 bits, or `0xFFFFFFFF`. Every other byte still `0xAB`. A warning, not a failure, where two of the four
readings are equal. No validation error. Skipped where the graphics queue writes no timestamps.

| Copy: the base with | Its results | A bug it shows |
|---|---|---|
| nothing changed | 4 × 16 bytes from byte 8, stride 24 | 09: 32-bit results in a 64-bit copy |
| 32-bit, dstOffset 4, stride 12, a buffer of 64 bytes | 4 × 8 bytes from byte 4 | none alone |
| firstQuery 1, queryCount 2 | queries 1 and 2, from byte 8 | 09; 14 puts query 0 at byte 8; 15 writes a third result at byte 56 |

Run here on bug 09, the value check failed for every query of both 64-bit copies. The 8 bytes read as a value hold the
low 32 bits of the timestamp and, above them, its 32-bit availability (`renders/matrix-kept/09.out`). On the first two
copies, bugs 14 and 15 write the same bytes as the correct code.

@byhand
Q: The 32-bit copy: where are query 2's value and its availability?
A: Bytes 28 to 31 (4 + 2 × 12) and 32 to 35. Bytes 24 to 27 and 36 to 39 stay `0xAB`.
Q: Why a third copy, of queries 1 and 2? The first two already copy every query.
A: Both start at query 0 and copy all four, so a recording that ignores the first query (bug 14) or the count (bug 15) writes the same bytes as the correct one. Only a copy that starts later and stops early tells them apart.
Q: Why 64 bytes for the 32-bit copy, not Step 10's exact 48?
A: The layer {os||1.4.357 }counts a whole stride for every query, 4 + 4 × 12 = 52, and would report 00824 for 48 (Step {os|3|4}): the watch would fail on correct code.
Q: The test asks for an availability of exactly 1. Is that right?
A: No: the specification asks only for a value that is not 0, and 1 is this GPU's choice (Step 5). On another GPU the test could fail on correct code.

**Also required.**

- `FRG_REQUIRE_GPU()`; a `FRG::Test::ValidationWatch`; then a block in which the kit is made and the pool destroyed;
  `FRG_CHECK_NO_VALIDATION_ERRORS(watch)` after the block ([Lesson 52](lesson:52#step-7), Step 7). No planted bug
  makes the layer report anything here: checked only by reading.
- `QueryTimestampProperties` ([Lesson 80](lesson:80#step-8), Step 8) of the kit's graphics queue family, then
  `FRG_REQUIRE_GPU_SUPPORT` on whether it gave a value, with the reason "the graphics queue writes no timestamps". The
  course's GPU writes them: checked only by reading.
- The buffer's `Flush()` after the paint and `Invalidate()` before the reads, each required
  ([Lesson 16](lesson:16#step-13), Step 13). This GPU's memory is coherent, so both are checked only by reading.
- `vkGetQueryPoolResults` of the 4 queries, 64-bit, with `VK_QUERY_RESULT_WAIT_BIT` and a stride of 8 bytes.
- The warning where two readings are equal, the saturated `0xFFFFFFFF`, the availability check and the barrier: no
  planted bug needs them, so each is checked only by reading.

**Write** the test.

@details Need a reminder? memcpy into a number, and WARN_MESSAGE
`std::memcpy(&value, bytes + at, 4u)` copies 4 bytes into the low end of a `uint64_t` that starts at 0, on a
little-endian CPU such as this machine's x86-64. `WARN_MESSAGE(condition, message)` prints its message where the
condition is false and fails nothing (`renders/stumbles.out`).
@end

@nudge
A byte written where nothing should go has some value you cannot predict. What does painting every byte first, and
marking the bytes each result should take, let you say about every other byte?

@nudge
Doctest printed `88-bit` for `w * 8u << "-bit"` with `w` 8 (`renders/stumbles.out`). Why, and what does a message
with arithmetic in it need?

@mine

@seen

# Run the judge

## Step 13 · Run the judge {quick}

```
JudgeTests.bat 113
```

@tests
Each rule broken alone is reported once, with its own VUID | each rule; bugs 01, 03, 04, 05, 07, 13
At each rule's edge the copy is allowed, and ends where the specification puts it | each edge; bugs 02, 06, 10, 11, 12
A broken copy is refused and records nothing; recorded anyway, the layer names the same rule | the layer; bug 08
A copy run writes each query's value and availability where the specification says, and nothing else | a run; bugs 09, 14, 15

The bugs in the last column are those the judge names each test for: the first test in your file that fails on them.
Step 7's figure has every test each bug fails.

**Done when** the judge says PASS. Two of the tests need a GPU, and Step 11 the validation layer; elsewhere they skip,
and say so. The tests were judged here on lavapipe with validation layer {os|1.4.357; how another version of the layer
counts the storage rule was not measured.|1.4.370, and on Windows with 1.4.357.}

@box At work
A check of your own in front of a Vulkan call is tested as here. A negative test breaks one rule and expects its
VUID, and a positive test at the edge expects none. The validation layer can stay in the test runs as a second
reader; where the two disagree, as at 00824's exact fit here, write down beside the test which reading the check
keeps, and why.
@end

# Where this shows up next

- [Lesson 114](lesson:114) is an engine lesson again: acceleration structure basics, in the framework's RayTracing
  module.
