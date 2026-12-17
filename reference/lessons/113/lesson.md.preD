lesson: 113
title: Testing: from the spec to a test
emoji: 📜
kind: Testing
time: about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then four steps of tests, each judged.

# Warm-up

One fixit from Lesson 112, about ten minutes. A colleague's copy of the check passes an object drawn twice. Before you
open a hint, say what `count` holds after the loop when the first appearance ends in `break`.

@fixit 112a

# Before you start

@outcome
Tests written from the specification's rules: for each valid usage rule of one command, a case that breaks it and
nothing else, and a case at its edge that must be allowed; then the validation layer as a second reading of the same
rules, and a run that shows where the results went. In this lesson you write four tests of `QueryCopy`, a small check
given to you that keeps the rules of `vkCmdCopyQueryPoolResults` before it records one. Measured first, on the course's
GPU (lavapipe, a software GPU that runs on the CPU: it is llvmpipe, and reports Vulkan 1.4.318; no hardware GPU was
measured), with validation layer 1.4.357: what the layer reports for each rule broken alone, two at once, and each edge; where the layer and the
specification's words part; and every byte of three copies run. Then the judge runs your tests on the correct code
and on fifteen planted bugs.

**Time:** about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then four steps of tests,
each judged.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A rule is a sentence with a number {background}

Every command in the specification ends with its valid usage: sentences with "must" in them, each with an [[ID]], the
VUID (valid usage [[ID]]), such as `VUID-vkCmdCopyQueryPoolResults-dstBuffer-00824`, by which the validation layer names
the rule it saw broken.
`vkCmdCopyQueryPoolResults` copies the results of queries from a query pool into a buffer, on the GPU (Lessons 80 and 81
read results on the CPU, with `vkGetQueryPoolResults`; Lesson 84 used this command to copy an occlusion count into its
predicate). For occlusion and timestamp pools, eleven of its rules, in version 1.4.357 of the specification, are about
what a check can see in its arguments, before recording:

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

(Each VUID begins `VUID-vkCmdCopyQueryPoolResults-`; the words are the registry's, `validusage.json`, version 1.4.357,
in `renders/words.out` as validation layer 1.4.357 quoted them. In 00824, "here" is a link to another part of the
specification: Step 4 reads it.)

Version 1.3.275 of the registry has nine of them: no 12254 and no 12255. Its 00822 and 00823 hold the offset and the
stride together, for any number of queries: "If VK_QUERY_RESULT_64_BIT is not set in flags then dstOffset and stride
must be multiples of 4" (00822; 00823 the same for 8). `QueryCopy` keeps those nine, as 1.3.275 has them: it names
00822 or 00823 for a stride, and checks a stride's alignment even for one query, which 1.4.357 no longer asks. No copy
in this lesson has one query and a stride out of line, so its tests never see that difference; Step 11 is where the two
numberings meet.

The command has more rules, and `QueryCopy` checks none of them:

- **Other kinds of pool, and the video extensions.** Performance queries (09440, 09441, 03232, 02734), a Qualcomm
  extension's elapsed-time queries (12424), and the status results of the video extensions (09442, 09443, 11874).
  09443 and 11874 are about the flags, but their flag comes with those extensions, which this course does not use.
- **What earlier commands did.** No query may be uninitialized when the copy runs (09402); each must have been made
  available by commands executed before it (08752); none may still be active (07429).
- **The buffer's memory.** A buffer that is not sparse must be bound completely and contiguously to one
  `VkDeviceMemory` (00826).
- **The command buffer.** It must be recording, outside a render pass, not between a render pass's suspension and
  its resumption, and outside a video coding scope, from a pool whose queue can do graphics or compute.
- **The implicit rules** every command has: valid handles and flag bits, all from one device.

The first group is for pools `QueryCopy` is not for, or for flags of extensions this course does not use; the rest depend on the command buffer, the buffer's memory, or
what earlier commands did, none of which its arguments carry, or are checked by the layer on every command. Step 12's
run keeps the second group: it resets and writes each query before the copy, with the layer watching.

Each rule gives two tests. One breaks it, and only it, so that the problem reported can only be that rule's. The other
sits on the allowed side of its edge, so that a rule kept too strictly shows.

@figure rule

`QueryCopy` (in `subject/QueryCopy.hpp`) is the subject: a `QueryCopy` describes one copy, `QueryCopyProblems` lists
the rules it breaks, each ending with its VUID, `QueryCopyEnd` says where its results end, and `RecordQueryCopy`
records it only when nothing is broken.

## Step 2 · Measured: each rule broken alone {background}

Each case is one copy, the same every time but for one rule broken, recorded into a command buffer that is never
submitted, with the validation layer's core checks on (`renders/measure113.cpp`, run by `renders/make.sh`; everything
it printed is in `renders/make.out`).

How the program listens decides what "reported" means below. It is plain Vulkan, with a messenger of its own, run with
validation layer 1.4.357 on lavapipe. Its callback is given the layer's errors and warnings (validation and general
messages; no information, verbose or performance ones), sets aside one of them, the layer's own status message
(`WARNING-CreateInstance-status-message`), and returns `VK_FALSE`, which tells the layer to let the call go on. So in Steps 2 to 4 "reported" is an error or a warning that callback heard, and "said nothing" is none of them
heard; and each broken copy, once reported, still went on to lavapipe, which recorded it and came to no harm. None was
submitted. The tests listen another way, which Step 11 needs. What the program printed for each rule broken alone:

@terminal renders/make.out 1-32

Every rule, broken alone, was reported once, with its own VUID, and nothing else was (validation layer 1.4.357). Each
alignment, 4 bytes for 32-bit values and 8 for 64-bit ones, has two cases, one for the offset and one for the stride:
each is a separate place to get the alignment wrong. The layer named the two offsets 00822 and 00823, and the two
strides 12254 and 12255, 1.4.357's own rules for a stride; `QueryCopy` names all four 00822 or 00823, as 1.3.275 does
(Step 1). Two cases need a word. "First 4, count 0" breaks 09436 alone: with no queries, `firstQuery + queryCount` is
4, which 09437 allows, and there is nothing to store. A buffer of 88 bytes would hold the four timestamps without
their availability values: the rule counts what the flags ask for, values and availability both.

Two of the messages whole, as validation layer 1.4.357 wrote them (the same run, section 6; the `\n` is a line break
in the text, and the buffer's handle is a value that may differ from run to run):

@terminal renders/make.out 117-129

The text says what the layer saw, then "The Vulkan spec states:" and the rule's words, and it ends with a link to the
rule in the specification, whose last part, after `#`, is the VUID. The VUID appears nowhere else in the text. Step 11
reads it there.

## Step 3 · Measured: two at once, and each edge {background}

@terminal renders/make.out 33-59

Two rules broken at once gave two VUIDs. A test that broke both and asked only that something be reported would pass
on a check that kept one of them and forgot the other: that is why each case breaks one rule.

At the edges, the layer said nothing where a rule allows exactly what was asked: the last query of the pool, one query
with a stride of 0 (query 3 in 128 bytes, and query 0 in 24), no queries at the last aligned offset, and
`VK_QUERY_RESULT_PARTIAL_BIT` on an occlusion pool, which 09439 refuses only on a timestamp pool. But it reported 00824
for a buffer of 96 bytes, which holds the copy's results exactly, and for the 32-bit copy of 48 bytes, which does too.
Step 4 is about that.

## Step 4 · Measured: where the layer and the specification part {background}

@terminal renders/make.out 60-70

The message of validation layer 1.4.357 says what it counts: "storage required (104) equal to dstOffset + (queryCount *
stride)". It asks for a whole stride for every query, the last one included.

The rule asks for "enough storage, from dstOffset, to contain the result of each query, as described here". The
reference page of `vkCmdCopyQueryPoolResults` says that "stride is the stride in bytes between results for individual
queries within dstBuffer", and that the size the buffer needs "is determined as described above for
vkGetQueryPoolResults", whose own rule (`VUID-vkGetQueryPoolResults-dataSize-00817`) again says only "as described
here". Neither gives a formula for the total. "here" is a link to the specification's description of how query
results are laid out: in the specification's source of version 1.4.357, the section `queries-operation-memorylayout`
of the chapter on queries (`chapters/queries.adoc`, lines 1199 to 1207). Its description of the [[layout]] says: "The
first query's result is written starting at the first byte requested by the command, and each subsequent query's
result begins stride bytes later." The section, read to its end, gives no formula for the total either.

The course reads those words so: query i's result is written at dstOffset + i * stride, and the last one's result is
16 bytes here, not 24. By that reading the copy ends at 96, and a buffer of 96 to 103 bytes is enough: the layer
reports what the words allow.

It parts the other way too. One query with a stride of 0 writes its 16 bytes from byte 8 to byte 23; buffers of 16 and
of 23 bytes cannot hold them, and the layer, counting 8 + 1 * 0 = 8, said nothing for either.

@figure line

So the layer is one reading of the rules, written by people, version 1.4.357 here, and it can be wrong in both
directions. `QueryCopy` keeps that reading of the words, and its header says where the layer differs. The tests do the
same: Step 10's edges follow the words, with no layer involved, and Step 11, which asks the layer, uses only cases
where the two agree.

## Step 5 · Measured: a copy, run {background}

The rules say where results may go; a run shows where they went. Four timestamps written, then copied into a buffer
whose every byte was `0xAB`, each copy with availability: 64-bit, 32-bit, and queries 1 and 2 alone, 64-bit. After each
run, the same four queries read the CPU's way, with `vkGetQueryPoolResults` (Lessons 80 and 81), 64-bit:

@terminal renders/make.out 71-116

@figure layout

Each query's value at dstOffset + i * stride, its availability, 1, straight after it, and every other byte as it was.
The 1 is lavapipe's choice. The specification asks only for a value that is not 0: "A value of zero indicates that the
results are not yet available, otherwise the query is complete and results are available" (version 1.4.357,
`chapters/queries.adoc`, `vkCmdCopyQueryPoolResults`).
The copy of queries 1 and 2 put query 1 at byte 8: firstQuery picks which query comes first, not where it goes.

A timestamp is the GPU's counter at the moment it was written, so a test cannot know its value beforehand. It can
read the same query a second way: each value copied was the one `vkGetQueryPoolResults` read. In 32 bits, each read
was over 32 bits, and the copy wrote its low 32 bits: it wrapped round, as Lesson 80, Step 3 saw
`vkGetQueryPoolResults` do. The specification allows either, on the reference page of `vkGetQueryPoolResults`: "If an
unsigned integer query's value overflows the result type, the value may either wrap or saturate." In version 1.4.357
the next sentence adds that with the `maintenance7` feature enabled the 32-bit value must be the low 32 bits; neither
the measurement nor the tests enable it, so both stay allowed here.

No two of the four timestamps were equal, in any of the three runs (the program compares all six pairs). That
matters: a copy from the wrong query shows only because the values differ. No rule says they must differ; on this GPU
they did. A copy recorded with the wrong first query, count, flags, offset or stride passes every check of its arguments
and puts other results, or the right ones somewhere else: only a run sees that.

## Step 6 · What one narrow test misses {background}

One test: for each broken case of Step 2, `QueryCopyProblems` must not be empty; the copy every case starts from must
give none. The other three tests empty. Judged (`renders/narrow.sh`, `renders/narrow-MyTests.cpp`,
`renders/narrow.txt`):

@terminal renders/narrow.txt 14-43

It finds five bugs: 01, 03, 07 and 13, where a broken case is not refused at all, and 04, where the copy every case
starts from is refused. It misses ten:

- Bug 05 refuses the short buffer, but names the offset's rule, 00819.
- Bugs 06 and 12 refuse too much; bug 02 refuses too much (the buffer of 96 bytes, an exact fit) and allows too much
  (one query with a stride of 0 in a buffer of 9 to 23 bytes, too small for its 16 bytes from byte 8). No broken case
  can show either.
- Bugs 10 and 11 get the size wrong only where no broken case looks: a stride too large to add up, and flags without
  availability.
- Bug 08 records what it refuses, and bugs 09, 14 and 15 record a copy other than the one checked, which no look at
  `QueryCopyProblems` can see.

A refusal is where a negative test starts, not all of it.

## Step 7 · Four tests {background}

- **each rule broken alone**: exactly one problem, with that rule's VUID. A rule left out, or named wrongly, shows.
- **each edge, allowed**: the allowed side of every rule, `QueryCopyEnd` against the specification's arithmetic, the
  bytes of one result for each choice of flags, and one byte short reported. A rule kept too strictly shows, and so do
  a size that counts what the flags did not ask for, and an end that wraps round past 2^64.
- **the layer**: each broken case refused by `RecordQueryCopy` with nothing recorded, then recorded directly, and the
  layer's VUID the one `QueryCopy` named. A check that records what it refuses, or names a rule the layer does not,
  shows.
- **a run**: three copies recorded by `RecordQueryCopy`, run, and every byte read: each value against
  `vkGetQueryPoolResults` of the query it should be, every other byte unchanged. A recording with the wrong first query,
  count, flags, offset or stride shows.

Which test fails on which bug, every test run on every bug (`renders/matrix.sh`, `renders/matrix.txt`):

@figure matrix

Every bug fails at least one test. Bugs 02, 06, 10, 11 and 12 fail only the edges, 08 only the layer, 09, 14 and 15
only the run: each of those three tests is the only one that catches something. The first test catches nothing the
third does not, on this machine (01, 03, 04, 05, 07 and 13 fail both); but the third needs a GPU and the validation
layer, and skips without them, where the first runs anywhere, on the CPU alone. The judge names only the first test
that catches a bug, so it is this table that shows each test's own reach.

Two checks of the third test catch no bug on their own: the VUID the layer names, and its count of exactly one error.
The reference tests without the two were run on every bug as well (`renders/lean-MyTests.cpp`,
`renders/matrix-lean.txt`): the third test then no longer fails on bugs 04 and 05, and nothing else in the table
changes. Both of those fail the first test (bug 05's wrong VUID is wrong in both). So the judge cannot tell whether you
wrote the two checks: without them it still said PASS (`renders/lean.sh`, `renders/lean.txt`). Write them all the same:
they
compare the VUIDs `QueryCopy` names, which the first test holds to the ones you wrote by hand, with a second reader's.

# Part 2 · Where the code goes

## Step 8 · Your file, and the judge as shipped {background}

Everything is in `testing/113-from-the-spec-to-a-test/`:

- `subject/QueryCopy.hpp`: the rules `QueryCopy` keeps, with their VUIDs, and where the results go. Read it.
  `QueryCopy.cpp`: the code.
- `MyTests.cpp`: yours. Four tests, each with its title, why it matters, and a hint, and an empty body. Keep the
  titles: the judge's report and this page name the tests by them. (No line of this lesson's `judge.txt` looks a title
  up, so nothing catches a changed one.)
- `judge.txt` and `planted/`: one world, this GPU, and fifteen bugs. Read them after the judge has named them.

As shipped, every test is empty, so every test passes, and the judge says what that misses:

```
REM Linux: ./JudgeTests.sh 113
JudgeTests.bat 113
```

@terminal sim/step-0.txt 6-32

No problem on the correct code, and no bug caught.

# Part 3 · Write the tests

## Step 9 · Each rule broken alone {think}

@job
The first test, "Each rule broken alone is reported once, with its own VUID", in `MyTests.cpp`: the copy every case
starts from gives no problem, and each of Step 2's twelve broken cases gives exactly one, ending with the VUID of the
rule it breaks. Before the first test, in an unnamed namespace, what Steps 10 to 12 use too: the flags `k64` and `k32`;
`Base()`, the copy every case starts from; `struct Broken` (a case's name, its copy, the VUID it must give) and
`BrokenCopies()`, the twelve cases; and `Lines(problems)`, the problems one a line, for a failure message. No GPU and
no Vulkan call: `QueryCopyProblems` reads only the `QueryCopy` it is given.

@idea
1. **Arithmetic over a struct, so no GPU.** `QueryCopyProblems` (`subject/QueryCopy.hpp`) gives the list of rules a
   `QueryCopy` breaks, each ending with its VUID in parentheses, or an empty list. It reads only the struct it is
   given: no device, no Vulkan call. So the test needs no `FRG_REQUIRE_GPU()` and no kit, and runs anywhere, on the CPU
   alone (Step 7).
2. **One copy that keeps every rule, checked first.** `Base()` is the copy Step 2's cases start from, which the layer
   passed with no report (Step 3): a timestamp pool of 4, all four queries, 64-bit values with availability, offset 8
   and stride 24 in a buffer of 128 bytes. A check that refused everything would pass every negative case for the
   wrong reason; the base giving no problem is what gives the twelve cases their meaning.
3. **Each case: the base with one change.** Then the one problem reported can only be that change's rule. Step 2
   measured each rule broken alone reported once, and Step 3 two broken reported twice. Twelve cases for the nine
   rules `QueryCopy` keeps (Step 1): its two alignment rules each have two places to get wrong, the offset and the
   stride, and the size rule two ways, a buffer one byte short and one that forgets the availability values.
4. **Match the VUID, not the words.** The words are the check's to choose; the VUID is the specification's, and the
   header promises each problem ends with it in parentheses. So the test asks for a problem ending with `(`, the VUID
   and `)`, the VUID written out in full by hand, from Step 1's table: `VUID-vkCmdCopyQueryPoolResults-` and then its
   VUID column (the header's list of nine gives the numbers only; for a stride, 00822 or 00823, as
   `QueryCopy` keeps 1.3.275's rules: not 1.4.357's 12254 or 12255). That holds `QueryCopy` to the specification's
   names; Step 11 then holds it to the layer's.
5. **Exactly one.** A check that reports a second, wrong rule beside the right one is wrong too, so the case asks for
   one problem, not "at least one".
6. **Above the first test, for all four.** The flags, `Base()`, the cases and `Lines` are used by Steps 10 to 12 as
   well, so they go before the first test, in an unnamed namespace (visible to this file only). A failure names the
   case, the VUID wanted and every problem that came, so that one case can be looked at alone
   ([Lesson 54, Step 6](lesson:54#step-6)).

@plan
1. Inside the suite, before the first test, open an unnamed namespace. In it, two sets of query flags: `k64`, the
   flags `VK_QUERY_RESULT_64_BIT`, `VK_QUERY_RESULT_WITH_AVAILABILITY_BIT` and `VK_QUERY_RESULT_WAIT_BIT` together;
   `k32`, the same without the 64-bit flag.
2. `Base()`: return a `QueryCopy` of a `VK_QUERY_TYPE_TIMESTAMP` pool of `4u` queries; first query `0u`, count `4u`;
   a buffer of `128u` bytes made with `VK_BUFFER_USAGE_TRANSFER_DST_BIT`; offset `8u`, stride `24u`; flags `k64`.
3. `Broken`: a struct of a case's name, its `QueryCopy` and the VUID it must give, both texts kept as `std::string`.
4. `BrokenCopies()`: the twelve cases the rules below list, in that order, each made from `Base()` with its change,
   each with a name and its VUID in full, such as `"VUID-vkCmdCopyQueryPoolResults-firstQuery-09436"`.
5. `Lines`: given a list of problems, each on a line of its own, or `" none"` when there are none.
6. In the first test: `CHECK_MESSAGE` that `QueryCopyProblems` of `Base()` is empty, the message its `Lines`.
7. For each case: ask `QueryCopyProblems` about its copy. It is right when there is exactly one problem and it ends
   with `"("`, the case's VUID and `")"`. `CHECK_MESSAGE` that, the message the case's name, the VUID wanted and the
   `Lines` of what came.

@rules
every test inside `TEST_SUITE("L113")` | the judge runs the suite `L113` and no other (`judge.txt`: "suite: L113"), so a test outside it is not run and catches nothing.
`Base()`: a timestamp pool of 4 queries; first 0, count 4; a buffer of 128 bytes with `VK_BUFFER_USAGE_TRANSFER_DST_BIT`; offset 8, stride 24; `k64` | the copy Step 2's cases start from, which the layer passed with no report (Step 3): 16 bytes a query, so its last result ends at byte 96, inside 128. The 64-bit flag is what the two 00823 cases need, and the availability what the 88-byte case needs (below).
the base gives no problem, checked first | a check that refuses the base refuses everything, and every negative case would then pass for the wrong reason. Bug 04 refuses it (its last query is the pool's last): the judge catches it with this test (What you see now).
09436: firstQuery 4, queryCount 0 | Step 2: with no queries, `firstQuery + queryCount` is 4, which 09437 allows, and there is nothing to store: 09436 is broken alone. No planted bug leaves 09436 unchecked: checked only by reading it.
09437: firstQuery 1, the count still 4 | the sum, 5, is over the pool's 4, while firstQuery 1 is inside it. No planted bug leaves 09437 unchecked: checked only by reading it.
09438: queryCount 2, stride 0 | two queries need a stride; the rest of the base is kept. No planted bug leaves 09438 unchecked: checked only by reading it.
09439: `VK_QUERY_RESULT_PARTIAL_BIT` added | the base's pool is a timestamp pool, the one kind 09439 is about. No planted bug leaves 09439 unchecked: checked only by reading it.
00819: dstOffset 128, queryCount 0 | the offset at the buffer's end; with no queries there is nothing to store, so the size rule does not apply (the header: "with no queries, there is none"). No planted bug leaves 00819 unchecked: checked only by reading it.
00822 twice, both with `k32`: dstOffset 2; stride 22 | the offset and the stride are each a separate place to forget the alignment. Both cases want 00822: the header lists the stride under 00822, as 1.3.275 does (Step 1), and `QueryCopy.cpp` names 00822 for both; a test that wanted 12254 here would fail on the correct code. Bug 13 checks the stride only for 64-bit values, so only the stride case shows it.
00823 twice: dstOffset 4; stride 20 | the same two places, for 64-bit values. Bug 01 checks against 4 even when the values are 64-bit, and lets both through.
00824 twice: a buffer of 95 bytes; a buffer of 88 | 95 is one short of 96. 88 is enough without the availability values: bug 03 leaves them out, and allows it. Bug 05 names 00819 for both.
00825: a buffer for `VK_BUFFER_USAGE_TRANSFER_SRC_BIT` only | a buffer that exists, with a usage, just not the one a copy's destination needs. Bug 07 does not check the usage.
each case gives exactly one problem, ending with `"("`, the VUID in full and `")"` | the header: every rule broken, "each ending with its VUID in parentheses". Bug 05's wrong VUID fails the ending. The one bug that adds a second problem, bug 04 (09437, to the nine cases whose firstQuery + queryCount is 4), refuses the base too: "exactly one" catches no bug alone, and is checked only by reading it.

@checks

@hint
`QueryCopy` is a plain struct: copy `Base()`, change a field or two, done. A lambda `add(name, vuid, change)` that
makes the copy, calls `change` on it and appends the case keeps each case to one line; give `change` the type `auto`,
and each case passes its own small lambda. `std::string::ends_with` (C++20) tests the ending. The stumble: a
`const char*` that comes first in a doctest message printed as 1 here, so keep the strings as `std::string`
(`renders/stumbles.cpp`, `renders/stumbles.out`).

@pseudo
before the first test, in an unnamed namespace:
    k64 = 64_BIT | WITH_AVAILABILITY_BIT | WAIT_BIT
    k32 = WITH_AVAILABILITY_BIT | WAIT_BIT
    Base(): type TIMESTAMP, poolQueries 4, firstQuery 0, queryCount 4,
            bufferSize 128, bufferUsage TRANSFER_DST, dstOffset 8,
            stride 24, flags k64
    struct Broken { std::string name; QueryCopy copy; std::string vuid; }
    BrokenCopies():
        add(name, vuid, change): c = Base(); change(c); append the case
        the twelve cases of Step 2, an add each, the VUID in full:
            "VUID-vkCmdCopyQueryPoolResults-firstQuery-09436", ...
    Lines(problems): each on a line of its own; " none" for none

test "Each rule broken alone is reported once, with its own VUID":
    CHECK_MESSAGE QueryCopyProblems(Base()) is empty, with Lines of it
    for each case b of BrokenCopies():
        problems = QueryCopyProblems(b.copy)
        one = exactly 1 problem, ending with "(" + b.vuid + ")"
        CHECK_MESSAGE one: b.name, "want only " b.vuid, Lines(problems)

@mine

@seen

## Step 10 · Each edge {think}

@job
The second test, "At each rule's edge the copy is allowed, and ends where the specification puts it": eight copies on
the allowed side of a rule's edge, each with no problem and with `QueryCopyEnd` equal to an end worked out by hand;
`QueryResultBytes` for four sets of flags; then two copies one byte short of an exact fit and one whose end does not
fit in 64 bits, each with exactly one problem, the size rule's, and the last one's end the largest `VkDeviceSize`. No
GPU.

@idea
1. **Only an allowed case shows a check that refuses too much.** Every case of Step 9 breaks a rule, so a check that
   refused more than the rules do would pass them all: bugs 02, 06, 10, 11 and 12 pass Step 9's test (Step 7's
   table). So, for each rule, the last thing it allows. Still arithmetic over a struct: no GPU.
2. **Two answers at each edge: no problem, and where the copy ends.** `QueryCopyEnd` (the subject's header) gives the
   first byte after what a copy writes: dstOffset + (queryCount - 1) × stride + one result; dstOffset when there are
   no queries; the largest `VkDeviceSize` when the sum does not fit in one. It follows the specification's words as
   the course reads them (Step 4 and its figure): query i at dstOffset + i × stride, the last one taking one result,
   not a whole stride.
3. **Each end worked out by hand.** The trap of the step: an end the test works out with the same formula as the
   subject agrees with any mistake in that formula. So each end is a number written in the test: the base's is
   8 + 3 × 24 + 16 = 96.
4. **The bytes of one result.** `QueryResultBytes` (the subject's header) gives one value and, when the flags ask for
   it, its availability, each 8 bytes with `VK_QUERY_RESULT_64_BIT` and 4 without. Every edge asks for availability,
   so four sets of flags, 64-bit and availability each on and off, are where a size that counts availability when it
   was not asked for shows.
5. **The other side of each exact fit.** A check that allows an exact fit must refuse one byte less: 95 bytes for the
   base, 23 for one query with a stride of 0. Each is exactly one problem, the size rule's.
6. **Where the sum itself does not fit.** A stride of 2^64 - 8 (a multiple of 8, so no alignment rule is broken)
   makes 8 + 3 × (2^64 - 8) + 16, which is 3 × 2^64: wrapped round in 64 bits, that is 0, inside any buffer. The header
   promises the largest `VkDeviceSize` instead, past the end of the buffer.

@plan
1. In the second test, a local struct `Edge`: a name, a `QueryCopy`, and the end wanted, a `VkDeviceSize`. Make a list
   of the eight edges the rules below list, each from `Base()` with its changes, and its end as a number you worked
   out by hand.
2. For each edge: `CHECK_MESSAGE` that `QueryCopyProblems` gives none, the message the edge's name and the `Lines` of
   what came; then `CHECK_MESSAGE` that `QueryCopyEnd` is the end wanted, the message the name, the end got and the
   end wanted.
3. `CHECK` four answers of `QueryResultBytes`: `16u` for `k64`, `8u` for `k32`, `8u` for `VK_QUERY_RESULT_64_BIT`
   alone, and `4u` for no flags at all.
4. Make three copies the results do not fit: `Base()` with a buffer of `95u` bytes; `Base()` with one query, a stride
   of `0u` and a buffer of `23u` bytes; and `Base()` with a stride of 2^64 - 8, which is the largest `VkDeviceSize`
   with its lowest three bits cleared.
5. For each of the three: `CHECK_MESSAGE` that `QueryCopyProblems` gives exactly one problem, ending with
   `"(VUID-vkCmdCopyQueryPoolResults-dstBuffer-00824)"`, the message its end, its buffer's size and its `Lines`.
6. Last, `CHECK` that `QueryCopyEnd` of the third copy is the largest `VkDeviceSize`, every bit set.

@rules
each edge: no problem, and `QueryCopyEnd` equal to an end written in the test, worked out by hand | the header gives the end's arithmetic; an end computed by the test with the subject's formula agrees with any mistake in it. Bug 02 works the end out as whole strides, 8 + 4 × 24 = 104 for the base: the judge catches it with this test (What you see now), and no other test sees it.
the base, end 96 | the copy every case starts from, at its own end. Bug 02 gives 104.
a buffer of exactly 96 bytes, end 96 | Steps 3 and 4: the layer reported 00824 for it, and for 103 bytes too, and the words, as the course reads them, allow it: this test is where the words are kept. Bug 02 refuses it.
firstQuery 2, queryCount 2, end 48 | 09437's edge, `<=`: the pool's last query copied. 8 + 1 × 24 + 16 = 48. Bug 04 refuses it (and the base, so Step 9's test catches it first).
firstQuery 3, queryCount 1, stride 0, end 24 | 09436's edge, the last query of the pool; and 09438 asks for a stride only for more than one query. Bug 06 asks it of one, and refuses this.
one query, stride 0, a buffer of 24 bytes, end 24 | an exact fit for one query; Step 4's other parting is just below it (23 bytes, for which the layer said nothing). Bug 06 refuses it; bug 02 gives an end of 8.
`k32`, dstOffset 4, stride 12, a buffer of 48 bytes, end 48 | aligned for 32-bit values; 00823 does not apply without `VK_QUERY_RESULT_64_BIT`. 4 + 3 × 12 + 8 = 48, an exact fit, for which the layer reported 00824 (Step 3: it counted 52). Bug 02 refuses it. No planted bug asks for 8 on a 32-bit copy: that half of the case is checked only by reading it.
queryCount 0, dstOffset 120, end 120 | 00819 asks only that the offset be inside the buffer; no queries need no storage, and the header says the end is then dstOffset. No planted bug is wrong here: checked only by reading it.
an occlusion pool (`VK_QUERY_TYPE_OCCLUSION`), `k64` with `VK_QUERY_RESULT_PARTIAL_BIT`, end 96 | 09439 is for timestamp pools only. Bug 12 refuses PARTIAL on every pool, and only this edge shows it.
`QueryResultBytes`: 16 for `k64`, 8 for `k32`, 8 for `VK_QUERY_RESULT_64_BIT` alone, 4 for no flags | the header: "one value, and its availability when flags asks for it; each 8 bytes with VK_QUERY_RESULT_64_BIT, 4 without". Bug 11 counts availability always: 16 and 8 where 8 and 4 are right.
the base with a buffer of 95 bytes, and one query, stride 0, in 23 bytes: each exactly one problem, ending `(VUID-vkCmdCopyQueryPoolResults-dstBuffer-00824)` | the other side of the two exact fits: a check that allows 96 must refuse 95, and one that allows 24 must refuse 23. Bug 02 lets the 23 through (its end is 8); the layer said nothing for it either (Step 4).
the base with a stride of 2^64 - 8: exactly one problem, 00824; and `QueryCopyEnd` the largest `VkDeviceSize` | the header: "the largest VkDeviceSize when the sum does not fit in one". Bug 10 wraps round to an end of 0 and sees no problem.

@checks

@hint
The same shape as Step 9: a local `struct Edge { std::string name; QueryCopy copy; VkDeviceSize end; }` and an `add`
lambda that takes the end in place of the VUID. `QueryCopyEnd` and `QueryResultBytes` are in `subject/QueryCopy.hpp`.
A plain `CHECK(a == b)` prints both sides when it fails, which is all the four `QueryResultBytes` checks need. The
largest `VkDeviceSize` is `~VkDeviceSize(0)`, and 2^64 - 8 is `~VkDeviceSize(7)`.

@pseudo
test "At each rule's edge the copy is allowed, and ends where the
      specification puts it":
    struct Edge { std::string name; QueryCopy copy; VkDeviceSize end; }
    add(name, end, change): c = Base(); change(c); append the edge
    the eight edges, each end worked out by hand:
        the base                                         96
        bufferSize 96                                    96
        firstQuery 2, queryCount 2                       48
        firstQuery 3, queryCount 1, stride 0             24
        queryCount 1, stride 0, bufferSize 24            24
        k32, dstOffset 4, stride 12, bufferSize 48       48
        queryCount 0, dstOffset 120                     120
        type OCCLUSION, flags k64 | PARTIAL              96
    for each edge e:
        CHECK_MESSAGE QueryCopyProblems(e.copy) is empty
        CHECK_MESSAGE QueryCopyEnd(e.copy) == e.end
    CHECK QueryResultBytes: k64 16, k32 8, 64_BIT alone 8, no flags 4
    shortOne  = Base(), bufferSize 95
    shortZero = Base(), queryCount 1, stride 0, bufferSize 23
    huge      = Base(), stride ~VkDeviceSize(7)            (2^64 - 8)
    for each of the three:
        CHECK_MESSAGE exactly 1 problem, ending with
            "(VUID-vkCmdCopyQueryPoolResults-dstBuffer-00824)"
    CHECK QueryCopyEnd(huge) == ~VkDeviceSize(0)

@mine

@seen

## Step 11 · Ask the layer {think}

@job
The third test, "A broken copy is refused and records nothing; recorded anyway, the layer names the same rule": with
the validation layer, a real timestamp pool of 4 and, for each of Step 9's broken cases, a real buffer of its size and
usage and a command buffer of its own, begun and never submitted. In it, `RecordQueryCopy` must refuse the copy with
the layer silent; then the same copy recorded directly with `vkCmdCopyQueryPoolResults` must give exactly one
validation error, naming the rule `QueryCopyProblems` named (for a stride, layer 1.4.357 names its own 12254 or
12255). Skipped, with its reason, where the layer is not installed.

@idea
1. **A device, and the layer.** `FRG_REQUIRE_GPU()` (`frg/tests/GpuSupport.hpp`; [Lesson 52, Step 8](lesson:52#step-8))
   records the test as skipped, and returns, where there is no GPU; `FRG_REQUIRE_GPU_SUPPORT`
   ([Lesson 52, Step 9](lesson:52#step-9)) does the same, with a reason, unless its condition holds. Its condition here
   is `FRG::Test::ValidationLayerAvailable()` ([Lesson 72, Step 10](lesson:72#step-10)), true when the Khronos
   validation layer is installed:
   without it there is no second reader, the direct recording gives no error to count, and the test would fail on
   correct code.
2. **Real objects, the ones each case describes.** The layer judges the real pool and buffer, not the `QueryCopy`:
   "the number of queries in queryPool" and "the size of dstBuffer" are the real ones'. So `FRG::Test::MakeKit()`
   (`frg/tests/GpuKit.hpp`; [Lesson 52, Step 8](lesson:52#step-8)) gives the kit, a device with an allocator and a
   command pool; one timestamp pool of 4 is made with `vkCreateQueryPool`; and each case gets a buffer of its own size
   and usage from `FRG::Test::MakeBuffer` (`GpuKit.hpp`; [Lesson 54, Step 11](lesson:54#step-11)), which returns the
   `Buffer`.
   The plain kit: these rules are the layer's core checks, made as a command is recorded (Step 2), so no
   synchronization validation is needed.
3. **Only the broken cases.** Step 2 measured the layer naming each of them as the words do. At the size rule's edges
   the two part (Steps 3 and 4: 96 bytes reported by the layer, allowed by the words), so an edge here could fail on
   correct code. On the broken cases only, a failure is the subject's.
4. **Recorded, never submitted, and stopped in the layer.** Each case gets a command buffer of its own from the kit's
   pool, begun, then ended and freed. The layer checks a command as it is recorded; a copy that breaks a rule must
   never run, since it could write past a buffer. It does not even reach the driver: the kit's device has a messenger
   of the tests' own (`frg/tests/GpuDevice.hpp`) whose callback returns `VK_TRUE`, and the layer then stops each call
   it reports as an error. Step 2's measurement returned `VK_FALSE`, and its broken copies went on to the driver.
5. **Two questions, two watches** (the figure). A `FRG::Test::ValidationWatch`
   ([Lesson 52, Step 8](lesson:52#step-8)) counts the validation errors from the moment it is made; `watch.New()`, for a watch called `watch`, is that count. First: `RecordQueryCopy` must refuse, and the layer must see nothing,
   because a refusal that still records the copy is no refusal, and only the layer can look inside a command buffer.
   Second: the same copy recorded directly must give exactly one error, this recording's.
6. **The same rule, by the layer's link.** The VUID `QueryCopyProblems` named is the text inside the last parentheses of
   its one problem. `LastValidationErrorOnThisThread()` ([Lesson 05, Step 17](lesson:5#step-17)) gives the text of the
   last error the layer reported. The trap:
   two versions of the layer lay that text out differently, so match the one part both share, the end of the link to
   the rule, `#`, the VUID and `)`. The `#` and the `)` also stop a VUID that is the start of another from matching.
7. **Twelve errors on purpose.** The direct recordings are errors the test makes itself, so this test ends without
   `FRG_CHECK_NO_VALIDATION_ERRORS`: the second watch has counted each one already.

@figure watches

@plan
1. In the third test: `FRG_REQUIRE_GPU()`; then `FRG_REQUIRE_GPU_SUPPORT` with `FRG::Test::ValidationLayerAvailable()`
   and a reason saying the validation layer is not installed.
2. Make the plain kit with `FRG::Test::MakeKit()`. Make a `VK_QUERY_TYPE_TIMESTAMP` query pool of `4u` queries with
   `vkCreateQueryPool`, and `REQUIRE` that it returned `VK_SUCCESS`.
3. For each case of `BrokenCopies()`: make a buffer of the case's size and usage with `FRG::Test::MakeBuffer`, in
   device-local memory. Allocate one primary command buffer from the kit's command pool with
   `vkAllocateCommandBuffers`, and begin it with `vkBeginCommandBuffer`, requiring each to succeed.
4. Make a `FRG::Test::ValidationWatch`. Call `RecordQueryCopy` with the command buffer, the pool, the buffer and the
   case's copy. `CHECK_MESSAGE` that it failed, and that the watch counts `0u` new errors; each message names the case.
5. Keep what `QueryCopyProblems` says of the case. Make a second watch, then record `vkCmdCopyQueryPoolResults`
   directly, with the pool, the buffer and the case's first query, count, offset, stride and flags: broken on purpose.
   End the command buffer with `vkEndCommandBuffer`, required, and free it with `vkFreeCommandBuffers`: never
   submitted.
6. Keep `LastValidationErrorOnThisThread()`. `CHECK_MESSAGE` that the second watch counts `1u` new error.
7. Take the VUID the subject named: in its one problem, what lies between the parenthesis of the last `"(VUID-"` and
   the final character. Where that is the VUID ending flags-00822, accept the one ending queryCount-12254 as well;
   where it ends flags-00823, the one ending queryCount-12255.
   `CHECK_MESSAGE` that the layer's text holds `"#"`, one of those VUIDs and `")"`, the message naming the case, the
   VUID named and what the layer said.
8. After the last case, destroy the pool with `vkDestroyQueryPool`.

@rules
`FRG_REQUIRE_GPU()`, then `FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), REASON)` | without the layer the direct recording gives no error, and the test would fail on correct code. This lesson's judge has one world, this GPU with the layer, so it never sees the skip: checked only by reading it.
a timestamp pool of 4 queries, and for each case a buffer of its own size and usage | the specification's rules are about the real objects: "the number of queries in queryPool", "the size of dstBuffer", and "dstBuffer must have been created with" its usage. With other objects, the layer judges another copy than the one `QueryCopy` describes.
the cases of Step 9, not the edges | Step 4: at the storage rule's edge the layer and the words part; Step 3 measured the layer reporting 00824 for the 96-byte exact fit, which the correct `QueryCopy` allows. On the broken cases both agree (Step 2), so a failure is the subject's.
for each case, a command buffer begun, then ended and freed, never submitted | the layer checks a command as it is recorded (Step 2 recorded every case and submitted none). The specification: the behavior of the core layer "to an application using the API incorrectly is undefined, and may include program termination" (version 1.4.357, `chapters/fundamentals.adoc`, Valid Usage). Recording a broken copy is already such a use, so two things keep it harmless here. The kit's messenger returns `VK_TRUE` (`frg/tests/GpuDevice.hpp`: it "stops, in the validation layer, every call the layer reports as an error, so no driver is handed one"), so the driver never records the copy; and the command buffer is never submitted, so nothing of it could run and write past a buffer. Step 2's measurement returned `VK_FALSE`: there lavapipe recorded every broken copy, came to no harm, and ran none. No planted bug submits anything: checked only by reading it.
a first watch, then `RecordQueryCopy`: it must fail, and the watch see 0 new errors | the header: on a broken copy it returns `InvalidArgument` "and nothing recorded". Bug 08 records the copy before it checks it: it still fails, and only this watch sees the copy it recorded. The judge catches it with this test (What you see now), and no other test sees it.
a second watch, then `vkCmdCopyQueryPoolResults` with the case's own arguments: exactly 1 new error | Step 2: each case broke one rule, and the layer reported one. Counting exactly one also makes the last error this recording's, not one left from an earlier case. Without this count and the VUID comparison below, the test stops failing on bugs 04 and 05 only (`renders/matrix-lean.txt`), and Step 9's test catches both (Step 7): checked only by reading it.
the layer's last error holds `"#"` + the VUID `QueryCopyProblems` named + `")"` | a core check's message ends with the link to its rule in the specification, the VUID after its `#`: on layer 1.4.357, into docs.vulkan.org, ending `queries.html#VUID-vkCmdCopyQueryPoolResults-dstBuffer-00824)` (Step 2's whole messages); on layer 1.3.275, into khronos.org, ending `vkspec.html#VUID-vkCmdCopyQueryPoolResults-dstBuffer-00824)` (`renders/make275.out`, the same measurement run with layer 1.3.275). The `[ VUID ]` near the start of 1.3.275's text is not in 1.4.357's ([Lesson 109, Step 6](lesson:109#step-6)), so the test does not look for it. Without this comparison and the count above, the test stops failing on bugs 04 and 05 only (`renders/matrix-lean.txt`), and Step 9's test catches both (bug 05's wrong VUID is wrong in both, Step 7): checked only by reading it.
for `flags-00822`, `queryCount-12254` is accepted in its place, and for `flags-00823`, `queryCount-12255` | the 1.4.357 registry gives a stride's alignment a VUID of its own, which applies only when more than one query is copied: "If queryCount is greater than 1 and VK_QUERY_RESULT_64_BIT is not set in flags then stride must be a multiple of 4" (12254; 12255 the same for 8), and 00822 and 00823 keep only `dstOffset`. `QueryCopy` names 1.3.275's, where both are in 00822 and 00823. For Step 9's two stride cases, layer 1.4.357 named 12254 and 12255 (Step 2), and layer 1.3.275 named 00822 and 00823 (`renders/make275.out`). The reference tests passed with each layer, and failed on the same bugs (`renders/matrix.txt`, layer 1.4.357; `renders/matrix275.txt`, layer 1.3.275).
no `FRG_CHECK_NO_VALIDATION_ERRORS` at the end | this test makes twelve validation errors on purpose, one a case; with that check it would fail on the correct code.

@checks Bugs 01, 03, 04, 05, 07 and 13 fail this test too (Step 7's table), but the judge names the first test that fails, Step 9's. The VUID comparison and the count of one error catch no bug on their own (Step 7); write them all the same.

@hint
`watch.New()`, for a `ValidationWatch` called `watch`, is the count of errors since it was made, and `LastValidationErrorOnThisThread()` the text
of the last one. A command buffer by hand: `vkAllocateCommandBuffers` from `kit->pool->Handle()`,
`vkBeginCommandBuffer`, and after the two recordings `vkEndCommandBuffer` and `vkFreeCommandBuffers`. To find
`named`, `rfind("(VUID-")` in the one problem and take what lies between that parenthesis and the last character.

@pseudo
test "A broken copy is refused and records nothing; recorded anyway,
      the layer names the same rule":
    FRG_REQUIRE_GPU()
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(),
                            the reason)
    kit = FRG::Test::MakeKit()
    pool = vkCreateQueryPool: TIMESTAMP, 4 queries; REQUIRE success
    for each case b of BrokenCopies():
        buffer = FRG::Test::MakeBuffer(*kit, b's bufferSize,
                                       b's bufferUsage, DeviceLocal)
        cmd = a primary command buffer from the kit's pool, begun
        refused = a ValidationWatch
        CHECK RecordQueryCopy(cmd, pool, buffer, b.copy) failed
        CHECK refused.New() == 0
        problems = QueryCopyProblems(b.copy)
        direct = a ValidationWatch
        vkCmdCopyQueryPoolResults(cmd, pool, b's own arguments)
        end cmd; free it                          (never submitted)
        said = LastValidationErrorOnThisThread()
        CHECK direct.New() == 1
        named = the VUID inside problems[0]'s last parentheses
        split = queryCount-12254 for flags-00822,
                queryCount-12255 for flags-00823, else named
        CHECK said holds "#" + named + ")" or "#" + split + ")"
    vkDestroyQueryPool(pool)

@mine

@seen

## Step 12 · A run, read byte by byte {think}

@job
The fourth test, "A copy run writes each query's value and availability where the specification says, and nothing
else": four timestamps written and copied by `RecordQueryCopy`, three times, each copy into a host-visible buffer
whose every byte was `0xAB`; then every byte read. Each query copied must hold, at its place, the value
`vkGetQueryPoolResults` reads for that query and an availability that is not 0, and every other byte must still be
`0xAB`. No validation error. Skipped where the graphics queue writes no timestamps.

@idea
1. **The check can be right while the recording is wrong.** Step 5: a copy recorded with the wrong first query, count,
   flags, offset or stride passes every look at its arguments. Bugs 09, 14 and 15 do exactly that, and pass the other
   three tests (Step 7's table): only the bytes a run writes show where the results went. So this test needs a device,
   in the frame of a GPU test ([Lesson 52, Step 8](lesson:52#step-8)): `FRG_REQUIRE_GPU()`, which skips where there is
   no GPU; a `FRG::Test::ValidationWatch`, which counts the validation errors from the moment it is made; then a block
   in which `FRG::Test::MakeKit()` gives the plain kit. The block is there to end the kit: at its closing brace the
   device is destroyed, and the watch, made before the kit and checked after the block, has counted what the kit's
   making and its destruction reported too (`GpuSupport.hpp`: "A GPU test makes one first, and checks it last").
2. **A queue that writes no timestamps has nothing to read.** `QueryTimestampProperties`
   ([Lesson 80, Step 8](lesson:80#step-8)) gives the timer of a queue family, or `FeatureUnsupported` when the family's
   queues write no timestamps. That is what the GPU can do, not a fault of `QueryCopy`, so the test skips there, with
   `FRG_REQUIRE_GPU_SUPPORT` ([Lesson 52, Step 9](lesson:52#step-9)), and says why.
3. **Values no one knows beforehand, read a second way.** Of the two kinds of pool `QueryCopy` is for, timestamps are
   the one a test can write with no draw. Their values are the GPU's counter, so the test reads the same four queries
   on the CPU too, with `vkGetQueryPoolResults` ([Lessons 80](lesson:80) and [81](lesson:81)), and compares. A copy
   from the wrong query shows only because the four values differ, as Step 5 measured on this GPU. No rule promises
   that, so the test looks, and warns where two are equal: `WARN_MESSAGE` prints its message and fails nothing
   (`renders/stumbles.out`), which is right for a GPU that does nothing wrong and a run that can show less.
4. **The run, in order.** In one `FRG::Test::Run` (`GpuKit.hpp`, [Lesson 54, Step 11](lesson:54#step-11): it records,
   submits and waits): reset the four queries, write a timestamp into each, copy them with `RecordQueryCopy`, then make
   the copy's writes available to the host with `RecordHostReadBarrier` ([Lesson 26, Step 15](lesson:26#step-15)). The
   copy's flags hold `VK_QUERY_RESULT_WAIT_BIT`, which is what orders the copy after the timestamps, with no barrier
   between them. Around the run, the buffer's own `Flush()` and `Invalidate()`
   ([Lesson 16, Step 13](lesson:16#step-13); each returns a `Result<void>`): in memory that is not coherent, the GPU
   sees the CPU's bytes only after a flush, and the CPU sees the GPU's only after an invalidate. The course's GPU's
   memory is coherent, and both then have nothing to do.
5. **Paint first, then mark.** Every byte of the buffer is `0xAB` before the run. After it, the bytes each result
   should take are marked, its value and its availability (which must not be 0: Step 5 read 1 here, and the
   specification asks only for a value that is not 0); every byte not marked must still be `0xAB`. A byte written
   where nothing should go is then a changed byte, whatever value it got. Step 5's figure is where each byte goes.
6. **Three copies, because two are not enough.** The base and a 32-bit copy both start at query 0 and copy all four,
   so a recording that ignored the first query or the count would write the same bytes. Queries 1 and 2 alone tell
   them apart. The 32-bit copy's buffer is 64 bytes, not Step 10's exact 48, because the layer counts a whole stride
   for every query (Step 4) and would report 48, failing the watch on correct code.
7. **32 bits: wrapped or saturated.** A timestamp over 32 bits does not fit a 32-bit result. The specification lets it
   "either wrap or saturate"; Step 5 measured wrapping here, and the test accepts either: its low 32 bits, or all
   ones.

@plan
1. In the fourth test: `FRG_REQUIRE_GPU()`; then a `FRG::Test::ValidationWatch`. Open a block, and in it make the plain
   kit with `FRG::Test::MakeKit()`.
2. Ask `QueryTimestampProperties` about the kit's physical device and its graphics queue's family; then
   `FRG_REQUIRE_GPU_SUPPORT` with whether that gave a value, the reason `"the graphics queue writes no timestamps"`.
3. Make a `VK_QUERY_TYPE_TIMESTAMP` pool of `4u` queries with `vkCreateQueryPool`, and `REQUIRE` success.
4. Three copies: `Base()`; `Base()` with `k32`, offset `4u`, stride `12u` and a buffer of `64u` bytes; `Base()` with
   first query `1u` and count `2u`.
5. For each copy: a host-visible buffer of its size and usage from `FRG::Test::MakeBuffer`, every byte of its mapping
   set to `0xAB` with `std::memset`; then `REQUIRE` the buffer's `Flush()`.
6. In one `FRG::Test::Run`: reset the pool's 4 queries with `vkCmdResetQueryPool`; write a timestamp into each with
   `vkCmdWriteTimestamp2` at `VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT`; record the copy with `RecordQueryCopy` and
   `REQUIRE_MESSAGE` that it succeeded, the message its error's detail; then `RecordHostReadBarrier` from
   `VK_PIPELINE_STAGE_2_COPY_BIT` and `VK_ACCESS_2_TRANSFER_WRITE_BIT`.
7. `REQUIRE` the buffer's `Invalidate()`. Read the 4 queries with `vkGetQueryPoolResults` into four `uint64_t`, 64-bit,
   with `VK_QUERY_RESULT_WAIT_BIT` and a stride of 8 bytes, and `REQUIRE` `VK_SUCCESS`. Compare every pair of the four
   readings, six pairs, and `WARN_MESSAGE` that no two are equal, the message saying that a copy from the wrong query
   would not show in this run.
8. The size of a value: 8 bytes when the copy's flags hold the 64-bit flag, 4 otherwise. A mark for every byte of the
   buffer, all unmarked.
9. For each query the copy took, the i-th: its place is the offset plus i strides. Read a value there and the
   availability just after it, each that size. The value wanted is the CPU's reading of query first + i, or its low
   32 bits for a 32-bit copy. `CHECK_MESSAGE` that the value is the one wanted, or, for a 32-bit copy of a reading over
   32 bits, `0xFFFFFFFFu`; `CHECK_MESSAGE` that the availability is not `0u`. Mark the two values' bytes.
10. Count the unmarked bytes that are not `0xAB`, keeping the first; `CHECK_MESSAGE` that there are none, the message
   how many and the first.
11. After the three copies, destroy the pool and close the block, which ends the kit. Then
   `FRG_CHECK_NO_VALIDATION_ERRORS` with the watch.

@rules
skip when `QueryTimestampProperties` of the kit's GPU and graphics queue family fails, with `FRG_REQUIRE_GPU_SUPPORT` | its header: `FeatureUnsupported` "when the family's timestampValidBits is 0: its queues write no timestamps"; there the test has nothing to read, and that is no fault of `QueryCopy`. The course's GPU writes them, and the judge has one world, so the skip is checked only by reading it.
a timestamp pool of 4 | `RecordQueryCopy`'s header: "The pool and the buffer must be the ones copy describes", and `Base()` describes a timestamp pool of 4.
three copies: the base; the base with `k32`, dstOffset 4, stride 12 and a buffer of 64 bytes; the base with firstQuery 1 and queryCount 2 | bug 09 records without the 64-bit flag, which the first copy shows; bug 14 copies from query 0 and bug 15 to the pool's last query, which only the third shows. The judge catches all three with this test (What you see now), and no other test sees them. 64 bytes, not 48: Step 3 measured the layer reporting 00824 for 48, and the watch would then fail on correct code.
for each, a host-visible buffer of its size and usage, every byte set to `0xAB` before the run | `RecordQueryCopy`'s header: the buffer must be the one the copy describes; the test reads it through its mapping. The paint is what shows bug 15's third result, written where nothing should be. `Buffer`'s header: "Write does not flush. In memory that is not coherent, call Flush after the writes the GPU is to see", and a `std::memset` through the mapping is such a write; `Invalidate` is its counterpart before the CPU reads what the GPU wrote. The course's GPU's memory is coherent, so the flush and the invalidate are checked only by reading them.
the 4 queries reset before their timestamps are written, in the same run | the specification: a query written must be unavailable first (VUID-vkCmdWriteTimestamp2-None-03864), which a reset makes it; and no query copied may be uninitialized when the copy runs (VUID-vkCmdCopyQueryPoolResults-None-09402).
a timestamp into each query with `vkCmdWriteTimestamp2`, at a stage the rules allow | the stage must be a single [[pipeline]] stage (VUID-vkCmdWriteTimestamp2-stage-03859), one valid for the command pool's queue family (-stage-03860), and not one whose feature is off (in registry 1.4.357: -stage-03929 to -03935, -04957, -04995, -07316, -07946, -10751, -10752 and -11541: geometry, tessellation, mesh, task, ray tracing, acceleration structures and the like; the last three are not in registry 1.3.275). `VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT`, the plan's choice, kept them here: layer 1.4.357 reported nothing for the three runs (`renders/make.out`, section 5), nor did layer 1.3.275 (`renders/make275.out`).
then the copy, by `RecordQueryCopy`, required to succeed | the run is of what `RecordQueryCopy` records; a refusal leaves nothing to read. Bug 04 refuses the base, and fails here too.
then `RecordHostReadBarrier` from the copy stage and the transfer write | its header: the barrier "makes writes the GPU made ... available to the CPU". The specification: the copy "is considered to be a transfer operation, and its writes to buffer memory must be synchronized using VK_PIPELINE_STAGE_TRANSFER_BIT and VK_ACCESS_TRANSFER_WRITE_BIT before using the results" (and `VK_PIPELINE_STAGE_2_COPY_BIT` covers "all copy commands, including vkCmdCopyQueryPoolResults"). Checked only by reading it: no planted bug leaves it out, and the plain kit has no synchronization validation to report its absence.
`VK_QUERY_RESULT_WAIT_BIT` in the copy's flags (`k64` and `k32` have it), and no barrier between the timestamps and the copy | the copy "defines an execution dependency between other query commands that reference the same query", and "If flags does not include VK_QUERY_RESULT_WAIT_BIT, vkCmdEndQuery, ... vkCmdWriteTimestamp2, and vkCmdWriteTimestamp are excluded from this scope" (version 1.4.357, `chapters/queries.adoc`, `vkCmdCopyQueryPoolResults`). With it, the writes are in the copy's first scope, the copy runs after them, and each query is available when it is copied: its availability is not 0. No planted bug drops the flag: checked only by reading it.
after the run, `vkGetQueryPoolResults` of the 4 queries, 64-bit, with `VK_QUERY_RESULT_WAIT_BIT`, and the i-th query copied compared at dstOffset + i × stride: its value that of query firstQuery + i, then its availability, any value but 0 | Step 5's [[layout]]: firstQuery picks which query comes first, not where it goes. Bug 14 puts query 0's value where query 1's must be. Bug 09 writes 32-bit results into a 64-bit copy: the 8 bytes read as a query's value then hold the low 32 bits of its timestamp and, above them, its 32-bit availability, which is not the value `vkGetQueryPoolResults` read, unless the upper 32 bits of the timestamp happen to equal that availability (`renders/why.txt`: here the value check failed for every query of both 64-bit copies). The availability: "A value of zero indicates that the results are not yet available, otherwise the query is complete and results are available" (version 1.4.357, `chapters/queries.adoc`, `vkCmdCopyQueryPoolResults`). This GPU writes 1 (Step 5); a test that asked for 1 would be a rule kept too strictly, and could fail on correct code on another GPU. No planted bug leaves a query unavailable: the availability check is checked only by reading it.
a warning, not a failure, where two of the four readings are equal | no rule says two timestamps differ, so equal ones are no fault; but only their difference shows a copy from the wrong query (bug 14), and a run that cannot show it should say so. The four differed here (Step 5), so the warning is checked only by reading it.
in 32 bits, the value is the low 32 bits of the one read, or `0xFFFFFFFF` when the read is over 32 bits | the specification lets a value too big for 32 bits "either wrap or saturate". Step 5 measured wrapping here, so accepting the saturated value is checked only by reading it.
every byte not marked must still be `0xAB` | the copy writes its results and nothing else. Bug 15 writes a third result, at byte 56 of the third copy.
a `ValidationWatch` made before the kit, the kit in a block, the pool destroyed inside it, then `FRG_CHECK_NO_VALIDATION_ERRORS(watch)` after the block | `GpuSupport.hpp`: "A GPU test makes one first, and checks it last"; made before the kit and checked after the block, it sees what the kit's making and the device's destruction report too. No planted bug makes the layer report anything here: checked only by reading it.

@checks Bug 04 fails this test too, as it fails every test (Step 7's table): it refuses the base, so `RecordQueryCopy` fails here.

@hint
`QueryTimestampProperties` is Lesson 80, Step 8's, and returns a `Result`; `HasValue()` is the skip's condition.
The commands: `vkCreateQueryPool`, `vkCmdResetQueryPool`, `vkCmdWriteTimestamp2` (at a stage the rules above allow; mine writes
at `VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT`, and the layer reported nothing for it here), `vkGetQueryPoolResults` with a stride of `sizeof(uint64_t)`, and
`vkDestroyQueryPool`. The watch goes before the kit, and the kit inside the block, as in Lesson 52, Step 8. `std::memcpy` of 4 or 8 bytes into a `uint64_t` that starts at 0 reads a value from any byte, on a little-endian CPU such
as this machine's x86-64. A
`std::vector<bool>` of the buffer's size marks the bytes written. A doctest stumble: arithmetic in a message needs
parentheses, `(w * 8u) << "-bit"`; without them doctest printed `88-bit` here, not `64-bit` (`renders/stumbles.cpp`,
`renders/stumbles.out`).

@pseudo
test "A copy run writes each query's value and availability where the
      specification says, and nothing else":
    FRG_REQUIRE_GPU(); watch = a ValidationWatch
    in a block:
        kit = FRG::Test::MakeKit()
        clock = QueryTimestampProperties(physical device,
                                         graphics queue's family)
        FRG_REQUIRE_GPU_SUPPORT(clock has a value, the reason)
        pool = vkCreateQueryPool: TIMESTAMP, 4 queries; REQUIRE success
        copies: Base(); Base() with k32, dstOffset 4, stride 12,
                bufferSize 64; Base() with firstQuery 1, queryCount 2
        for each copy c:
            buffer = FRG::Test::MakeBuffer(..., HostVisible)
            every byte of buffer = 0xAB; REQUIRE buffer.Flush()
            FRG::Test::Run(*kit, with cmd:
                vkCmdResetQueryPool(cmd, pool, 0, 4)
                each query q: vkCmdWriteTimestamp2(cmd, ALL_COMMANDS,
                                                   pool, q)
                RecordQueryCopy(cmd, pool, buffer, c); REQUIRE it
                RecordHostReadBarrier(cmd, COPY, TRANSFER_WRITE))
            REQUIRE buffer.Invalidate()
            stamps = vkGetQueryPoolResults(4 queries, 64_BIT | WAIT)
            WARN_MESSAGE no two of the four stamps are equal
            w = 8 if c is 64-bit, else 4
            for i = 0 to c.queryCount - 1:
                q = c.firstQuery + i; at = c.dstOffset + i * c.stride
                value = w bytes at at; available = w bytes at at + w
                want = stamps[q], or its low 32 bits when w is 4
                CHECK value == want, or w is 4, stamps[q] is over
                    32 bits and value is 0xFFFFFFFF
                CHECK available != 0
                mark the 2 * w bytes from at
            CHECK every unmarked byte is 0xAB: how many not, the first
        vkDestroyQueryPool(pool)
    FRG_CHECK_NO_VALIDATION_ERRORS(watch)                (after the block)

@mine

@seen

# Run the judge

## Step 13 · Run the judge {quick}

```
REM Linux: ./JudgeTests.sh 113
JudgeTests.bat 113
```

@tests
Each rule broken alone is reported once, with its own VUID | each rule; bugs 01, 03, 04, 05, 07, 13
At each rule's edge the copy is allowed, and ends where the specification puts it | each edge; bugs 02, 06, 10, 11, 12
A broken copy is refused and records nothing; recorded anyway, the layer names the same rule | the layer; bug 08
A copy run writes each query's value and availability where the specification says, and nothing else | a run; bugs 09, 14, 15

**Done when** the judge says PASS. Two of the tests need a GPU, and Step 11 the validation layer; elsewhere they skip,
and say so. This lesson's tests were judged here on lavapipe with validation layer 1.4.357, and run on every planted bug with
layer 1.3.275 as well, with the same results (`renders/matrix.txt`, `renders/matrix275.txt`; `renders/matrix275-layer.txt`
is that run's record of the layer library it opened); both versions counted the
storage rule as Step 4 measured. How another version of the layer behaves is not known here. JudgeTests was run here on Linux; on Windows, `JudgeTests.bat` has been run only on a course whose framework was still empty, where it stops before your tests (10 November).

@box At work
The validation layer's own test suite is written this way: for a VUID, a negative test that breaks it and expects that
VUID and no other, and positive tests that must give no error at all. Engines that wrap Vulkan calls in checks of
their own test the checks the same way, and keep the validation layer in the test runs as a second reader. When the two
disagree, the specification's words decide, and the disagreement is written down where the next person will look.
@end

# Where this shows up next

- [Lesson 114](lesson:114) is an engine lesson again: acceleration structure basics, in the framework's RayTracing module.
