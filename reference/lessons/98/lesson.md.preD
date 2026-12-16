lesson: 98
title: Multi-pass orchestration
emoji: 🎼
kind: Engine
time: about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 97, about ten minutes. A colleague halves a G-buffer's normal into an RGBA8 UNORM target, and
every normal comes back wrong. Before you open a hint, say what a UNORM target holds of a value below 0.

@fixit 97a

# Before you start

@outcome
One plan for a whole frame: which passes run, each resource's life over them, and which resources share memory.
Measured first, on the course's GPU, lavapipe (a Vulkan driver that runs on the CPU): a frame of five compute passes on
storage images, planned, each image bound to its slot's memory and run; then the same plan with an output's life ending
at its last write. Then `FramePlan.cpp`: the passes that run, the plan, and a check of the plan that works its lives out
again.

**Time:** about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then three steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A whole frame {background}

Lesson 65 described a frame as passes and the resources each reads and writes, found the passes the frame's outputs
need, and each resource's life over an order; Lesson 94 put targets in memory by their lives. A frame's plan joins them,
with three things only the whole frame knows. A pass that must run for what it does outside the frame, a readback or a
query, runs whatever it writes. An output lives past the last pass: what reads it, a present or a readback, comes after
the frame. And a history resource, read next frame, keeps its memory. A readback has two places, then: declared as a
pass of the graph, it is a side-effect pass; done after the frame, it makes the image it reads an output.

@figure frame_intro

The memory is shared for real: each slot one allocation, and every image the plan puts in it bound at its offset 0.
Lesson 65, Step 6 measured what two images in one block of memory do; here a whole frame does it.

## Step 2 · Measured: the frame, planned and run {background}

Five compute passes on 128 by 128 RGBA8 storage images: a gradient, a mask, a debug [[view]] of the gradient that
nothing reads, the scene from the gradient and the mask, and a legend from both; the scene and the legend kept. The
plan is made by the measuring program's own copy of this lesson's planner, in plain C++, with no side-effect passes and
no history: the lines "the order" and "slots" show what that copy worked out. Each image is then bound to its slot and
the passes run, with a barrier after each. What is measured is the memory each image asks for, the pixels of the scene
read back, and what the layer reports: validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318),
its synchronization validation on, its check of shader reads and writes included, heard through the program's own
messenger, which takes the layer's errors only and lets every reported call go on. "The layer: nothing" means no error
(`renders/measure98.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-10

The debug pass was left out, and its [[view]] given no memory. The gradient and the mask are read until the last pass; the
scene and the legend, both outputs, live to the end: no two of the four can share, four slots, 262144 bytes. The scene
came out right: each of its 16384 pixels within 1 of 255 in every channel of what the combine pass should write.

The bytes are what lavapipe asked for each image. This was not run on a real GPU: another may ask for more bytes an
image, and its totals would then differ.

## Step 3 · Measured: an output dead at its last write {background}

The same plan with the scene's life ending at its last write, the combine pass:

@terminal renders/make.out 11-18

The legend, first used in the last pass, took the scene's slot: three slots, 196608 bytes, a quarter saved. It wrote
over the finished scene: every one of the 16384 pixels of the scene read back was the legend's, within 1 of 255 in every
channel: at (64, 64), 129 0 128 where the scene is 129 129 64.

The layer reported no error. The synchronization was right: a barrier after every pass. The legend's first use, from
the layout `VK_IMAGE_LAYOUT_UNDEFINED`, is allowed too. What is not allowed is reading the scene back after the legend
wrote its memory. The two images were made without `VK_IMAGE_CREATE_ALIAS_BIT`, and for such images the specification
(Vulkan-Docs 1.4.357, "Memory Aliasing") says: "writes via one alias make the contents of memory partially or
completely undefined to the other alias". Then: "If any image subresources are made undefined due to writes to an
alias, then each of those image subresources must have its layout transitioned from VK_IMAGE_LAYOUT_UNDEFINED to a
valid layout before it is used" (the sentence goes on with other starting layouts). The program took the scene from
`VK_IMAGE_LAYOUT_GENERAL` to `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL` and copied it: a "must" broken, and layer 1.4.357
reported no error for that either. On lavapipe the scene's bytes were the legend's; the specification promises nothing
about them.

The layer was watching: the same program run with the barrier after each pass left out
(`renders/control.out`) got, in each case, two reports from layer 1.4.357, `SYNC-HAZARD-READ-AFTER-WRITE`,
"READ_AFTER_WRITE hazard detected", at a dispatch that reads an image an earlier dispatch wrote. Only a check of the
plan can say the plan is wrong, and only one that works out the lives again: this plan's own lives agree with its
mistake.

## Step 4 · One rule again, one new {background}

The rule again, from Lesson 65 (its Step 10): the walk back from the outputs takes out of the set of resources still
needed what a pass writes with `Write`, then puts in what it reads (`Read` or `ReadWrite`). The order of those two decides one case: a pass that declares a read and a write of one resource, an in-place
[[filter]]. Writes out first, then reads in, and the resource is needed from before the [[filter]], so the pass that made it
runs; the other way round, that pass is culled and the [[filter]] reads garbage:

@figure walk

The new rule: a pass with side effects is live with nothing reading what it writes, and its reads keep their producers
live.

## Step 5 · What the framework decides {background}

- **The live passes**: Lesson 65's walk, side-effect passes live whatever they write, writes out before reads in; the
  live passes in declaration order, which Lesson 65 showed is a valid order.
- **The plan**: each used resource's life over that order; outputs to the end; history loading its contents; Lesson
  94's `PlanAliases`; unused resources no slot.
- **Its check**: the plan's shape (its lengths, the passes of its order); each used resource in a slot the plan has, and
  one large enough; a pass reading what no live pass before it wrote, not history; an output no live pass writes; two
  resources of one slot live in one pass, named with the pass; a history resource sharing. Every life worked out again
  from the passes, never taken from the plan. Two things are taken from the plan as they are: which resources it marks
  used, and its `totalBytes` (Step 9 measures what that means).

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/FrameGraph/FramePlan.cpp` (new) | the live passes; the plan; its check | 7 to 9 |

The file's functions go in the module's namespace, `FRG::FrameGraph`, like Lesson 65's and Lesson 94's, so it needs no
`using` line: it uses no other module. It starts with the module's `Pch.hpp`, then `FrameGraph/FramePlan.hpp`.
`FramePlan.hpp` is given, with `FramePlan`, and the messages the check gives. Run `TestEngine.bat 98` (Linux:
`./TestEngine.sh 98`) before writing anything. All 17 tests wait:

@terminal sim/step-0.txt 3-50

# Part 3 · Build it

## Step 7 · The live passes {think} `std::vector<uint32_t> LivePasses(const std::vector<PassDescription>& passes, const std::vector<uint32_t>& outputs, const std::vector<uint32_t>& sideEffectPasses);`

@job
`LivePasses` says which of the frame's passes must run: those whose writes reach an output or a side-effect pass, and
the side-effect passes themselves, named in `sideEffectPasses`, which must run whatever they write. It is given the
passes in declaration order, the outputs and the side-effect passes, and returns the live passes' numbers, in
declaration order. It cannot fail: a frame where nothing is live gives an empty list. It is the first function of the
new file `frg/src/FrameGraph/FramePlan.cpp`.

@idea
1. **A set of what is still needed, starting as the outputs.** The walk carries the resources whose value something
   still needs. It starts as `outputs`: what reads an output, a present or a readback, comes after the frame (Step 1),
   so no pass in the frame reads it, and it is needed all the same.
2. **From the last pass back.** A pass is needed for what comes after it. Walking backwards, everything after a pass
   has been decided by the time the walk reaches it. This is Lesson 65's walk (its Step 10, `PassesNeeded`, which gives
   one `bool` for each pass); it has no way to be told of side-effect passes, so the walk is written again here.
3. **Live: a side effect, or a write of something needed.** A pass named in `sideEffectPasses` is live without asking
   the set: a readback writes nothing the frame reads, and must run. Any other pass is live when one of its uses writes
   (`Write` or `ReadWrite`) a resource in the set. Only reading a needed resource adds nothing to it: the debug pass
   reads the gradient, which is needed, and is still culled.
4. **A pass that is not live changes nothing.** It will not run, so what it reads is not read. That is what makes
   culling reach back along a chain: a dead pass's reads keep no earlier pass alive.
5. **A live pass, first: out goes what it overwrites.** Each resource it uses with `Write` loses its earlier value at
   this pass, so no pass before it is needed for that value.
6. **Then: in goes what it reads.** Each resource it uses with `Read` or `ReadWrite` needs the value from before the
   pass. Out first, then in: an in-place [[filter]] that reads and writes one resource then still needs the pass that
   made it. Step 4's figure, below again, has both orders. A side-effect pass does this like any live pass, so its reads
   keep their producers live (Step 4's new rule).
7. **The answer, in declaration order.** Keep a verdict for each pass during the walk; at the end, list the live
   passes' numbers from the first pass to the last. Lesson 65 showed that declaration order is a valid order (its Steps
   2 and 3).

@figure walk_again

@plan
1. In `FramePlan.cpp`, in `LivePasses`: make the set of needed resources, holding the outputs, and a verdict for each
   pass, all "not live".
2. Walk the passes from the last back to the first.
3. The pass at hand is live if its number is among the side-effect passes, or if any of its uses that is not a `Read`
   names a resource in the set. If it is not live, go on to the pass before it.
4. Otherwise mark it live. Then take out of the set each resource it uses with `Access::Write`.
5. Then put into the set each resource it uses with `Access::Read` or `Access::ReadWrite`.
6. After the walk, return the numbers of the live passes, from the lowest up.

@rules
the needed set starts as the outputs | the header: "with the set of resources still needed, outputs at first". What reads an output comes after the frame (Step 1). Starting with an empty set is caught (renders/mutations.out, "7 live: the set starts empty").
the walk goes from the last pass back | the header: "The passes are judged from the last back". Walking from the first pass forward is caught ("7 live: first pass forward").
a pass is live when it is in `sideEffectPasses`, or when it writes (`Write` or `ReadWrite`) a resource in the set | the header: "a pass is live when it has side effects or writes (Write or ReadWrite) a needed resource". The test "A pass whose result nobody reads is culled" expects the lesson's frame to give 0, 1, 3, 4: the debug pass reads the needed gradient and is culled. A pass made live by a read is caught by six tests ("7 live: read-only pass live"); side-effect passes ignored is caught ("7 live: side effects ignored").
a side-effect pass's reads go into the set like any live pass's | the test's own words: "their reads keep their producers alive". The test has a readback of what a pass `produce` wrote, and expects both live. A side-effect pass that puts nothing in is caught ("7 live: a side-effect pass's reads not put in").
a live pass first takes out of the set each resource it uses with `Write`, then puts in each it uses with `Read` or `ReadWrite` | the header: "in that order: a pass that declares a Read and a Write of one resource reads what an earlier pass wrote". The test runs `render` (writes 0) then `filter` (reads 0, writes 0), output 0, and expects both. In first, then out, is caught ("7 live: reads before writes").
a `Write` takes the resource out | the header: a live pass "takes out of the set what it writes with Write". What it held before is overwritten, so an earlier write of it that nothing reads in between is dead: the test has two passes writing 0 before the one that reads it, and expects the first culled. Never taking out is caught ("7 live: writes never dropped").
`ReadWrite` counts as a read | the header: it "puts in what it reads (Read or ReadWrite)". Blending onto a target reads what is there. The test has a blend onto a cleared target, and an `accumulate` pass that read-modify-writes 0 and writes the output 1: in both, the producer of 0 must run. Putting in only `Read` is caught ("7 live: reads of read-writes ignored").
a pass that is not live changes nothing | the header makes this Lesson 65's `PassesNeeded` "with one more rule", and that walk's rule is "A pass that is not needed changes nothing". The test has a chain a, b, c whose last result nothing reads, and a pass `out`, and expects `out` alone. A pass not live that still changes the set is caught ("7 live: a pass not live changes the set").
the result is the live passes in declaration order | the header's brief: "in declaration order". Four of the six tests compare the whole list. The list as walked, last pass first, is caught ("7 live: the order as walked, last first").

@checks

@hint
A `std::set<uint32_t>` holds the needed resources, a `std::vector<bool>` the verdicts, and `std::find` says whether a
pass is in `sideEffectPasses`. The trap of a walk backwards with an unsigned index: it can never go below 0, so
`i >= 0` is always true. After 0 it wraps round to the largest `size_t` (unsigned arithmetic wraps; it does not go
negative), and the next pass reads far past the vector, which is undefined behaviour; an empty frame starts there. Step
down inside the test itself (`i-- > 0`).

@pseudo
needed = the set of the outputs
live   = false for every pass
for each pass i, from the last back to the first:
    isLive = i is in sideEffectPasses
    if a use of i that is not Read names a resource in needed:
        isLive = true
    if not isLive: go on to the pass before
    live[i] = true
    for each use of i that is Write: take its resource out of needed
    for each use of i that is not Write: put its resource into needed
return the numbers i with live[i], in increasing order

@mine

@seen

## Step 8 · The plan {think} `FramePlan PlanFrame(const std::vector<PassDescription>& passes, const std::vector<uint32_t>& outputs, const std::vector<uint32_t>& sideEffectPasses, const std::vector<uint32_t>& history, const std::vector<VkDeviceSize>& bytes);`

@job
`PlanFrame` makes the `FramePlan` for a frame: the passes that run (Step 7's), whether each resource is used, each used
resource's life over those passes with its size, and the memory: a slot for each used resource, each slot's bytes and
the total. `bytes` gives one size per resource, and so also says how many resources the frame has. It cannot fail.

@idea
1. **The live passes are the order.** `LivePasses` (Step 7) gives the numbers of the passes that run, in declaration
   order. That list is the plan's `order`, and every position below is a place in it.
2. **Each resource's life over the order.** Lesson 65's `ResourceLifetimes` (its Step 11) gives, for each resource
   number, a `Lifetime` with the first and last position in the order where a pass touches it, or nothing when no live
   pass does. Positions, not pass numbers: a culled pass between two live ones must not stretch a life. Its list ends
   at the largest number any pass uses, so it can be shorter than `bytes`: look before reading an entry.
3. **One entry per resource, unused until a life is found.** `bytes` has one size per resource, so it says how many
   there are. The plan's `used`, `lifetimes` and `slotOf` get one entry each: not used, an empty `TargetLifetime`, and
   `UINT32_MAX`. A resource with no life keeps them: the debug [[view]] is made by no pass that runs, and needs no
   memory at all.
4. **A used resource's lifetime, then the frame's two changes.** A resource with a life is used. Its `TargetLifetime`
   holds that first and last position, its bytes (the planner sizes the slots from them), and no load. Then what only
   the whole frame knows: an output lives to the last position of the order, because what reads it comes after the
   frame (Step 3 measured what happens otherwise); a history resource loads its previous contents.
5. **Memory from Lesson 94's planner, for the used resources only.** `PlanAliases` (Lesson 94, Step 9) takes a list
   of `TargetLifetime`s and gives an `AliasPlan`: a slot for each entry of the list, in the list's order, each slot's
   bytes and the total. It gives a target that loads its contents a slot of its own. It gives a slot to everything it
   is given, so give it the used resources only, from the lowest number up, and keep beside them which resource each
   entry is, to hand each slot back to its resource. The planner breaks a tie of first use by the order it is given,
   so a fixed order gives the same slots every time. The figure is the lesson's frame, planned.

@figure frame

@plan
1. In `PlanFrame`, set the plan's `order` to what `LivePasses` gives for the passes, the outputs and the side-effect
   passes.
2. Ask `ResourceLifetimes` for the lives of the passes over that order.
3. Give the plan's `used`, `lifetimes` and `slotOf` one entry for each entry of the sizes: not used, an empty
   `TargetLifetime`, and `UINT32_MAX`.
4. Work out the order's last position: one less than its length, or `0u` when the order is empty.
5. For each resource, from 0 up: if the lives have no entry for it, or an empty one, go on to the next. Otherwise mark
   it used, and make its `TargetLifetime` from the life's first and last positions, its size, and no load.
6. If the resource is an output, set that lifetime's last pass to the last position. If it is history, mark it as
   loading its previous contents.
7. Store the lifetime in the plan, and add it to a list for the planner, with the resource's number at the same place
   in a second list.
8. Call `PlanAliases` with the first list. For each of its entries, set the plan's slot of the resource the second list
   names to the planner's slot for that entry. Copy the planner's slot bytes and total into the plan, and return it.

@rules
the plan's `order` is what `LivePasses` gives | the header: "order is the live passes, in declaration order". The test "The plan runs the live passes and uses only what they touch" compares it with 0, 1, 3, 4, the debug pass left out. An order of every pass is caught (renders/mutations.out, "8 plan: every pass in the order").
`used`, `lifetimes` and `slotOf` have one entry per entry of `bytes` | the header: each is "Per resource", and `bytes` gives one size per resource. `ResourceLifetimes`'s list ends at the largest number a pass uses, so it can be shorter. The tests check that all three have one entry per resource before reading them; one plan has a single pass that writes 0, with two sizes, and expects two entries. Sizing the three by `ResourceLifetimes`'s list is caught there ("8 plan: lengths from the lifetimes").
lives are positions in the order, from `ResourceLifetimes` over the plan's order | the header: "Each used resource's life over that order is Lesson 65's ResourceLifetimes". A culled pass between two live ones must not stretch a life. The test checks the gradient lives from position 0 to 3 (the legend is the fourth live pass: position 3, not pass 4) and the scene starts at 2. Pass numbers in place of positions are caught ("8 plan: pass numbers for positions").
a resource with no life is unused: `used` false, `slotOf` `UINT32_MAX` | the header: "Unused resources: used false, slotOf UINT32_MAX". The test checks both for the debug [[view]]. Giving an unused resource a slot is caught ("8 plan: unused given a slot").
a used resource's lifetime carries its `bytes` | `PlanAliases` sizes each slot from its targets' bytes (Lesson 94), and Step 9's check reads them back. The test expects four slots and a total of 4 × 65536 bytes; lifetimes of 0 bytes are caught ("8 plan: bytes left 0").
an output's `lastPass` is the last position of the order | the header: "an output lives to the end of the frame". Step 3: dead at its last write, the scene gave the legend its memory and lost all 16384 pixels. The test checks the scene's `lastPass` is 3 and the legend's slot is not the scene's. Leaving an output's life at its last write is caught ("8 plan: output to its last write").
a history resource's `loadsPreviousContents` is true | the header: "a history resource loads its previous contents"; `PlanAliases` gives such a target a slot of its own (Lesson 94). The test checks the history resource is marked, and its slot is neither of the other two resources'. Not marking it is caught ("8 plan: history ignored").
the slots come from `PlanAliases` over the used resources only, handed back to their resources; `slotBytes` and `totalBytes` are `PlanAliases`'s | the header: the lives go "to Lesson 94's PlanAliases". The test expects the lesson's frame as slots 0, 1, none, 2, 3, four slots and 4 × 65536 bytes, Step 2's 262144. A total not copied is caught ("8 plan: total not copied").

@checks The lesson's frame test, "fits in four targets' memory", also runs Step 9's check on the plan: it passes at Step 9.

@hint
`ResourceLifetimes` returns a `std::vector<std::optional<Lifetime>>`, each with `first` and `last`; it may be shorter
than `bytes`, so check the index before reading an entry. `PlanAliases` takes a `std::vector<TargetLifetime>` and
returns an `AliasPlan` whose `slotOf` follows the list you gave it, not the resource numbers: keep a second list of
which resource each entry was. The last position is `order.size() - 1`, which an empty order would turn into a huge
number: make it 0 then.

@pseudo
plan.order = LivePasses(passes, outputs, sideEffectPasses)
lives      = ResourceLifetimes(passes, plan.order)
n          = bytes.size()
plan.used = n times false;  plan.lifetimes = n times {}
plan.slotOf = n times UINT32_MAX
end = the last position of plan.order (0 if it is empty)
targets, which = two empty lists
for each resource r below n:
    if lives has no entry r, or it is empty: go on to the next
    plan.used[r] = true
    t = { lives[r].first, lives[r].last, bytes[r], false }
    if r is an output:  t.lastPass = end
    if r is history:    t.loadsPreviousContents = true
    plan.lifetimes[r] = t;  append t to targets, r to which
aliases = PlanAliases(targets)
for each k: plan.slotOf[which[k]] = aliases.slotOf[k]
plan.slotBytes = aliases.slotBytes; plan.totalBytes = aliases.totalBytes
return plan

@mine

@seen

## Step 9 · Its check {think} `std::vector<std::string> ValidateFrame(const std::vector<PassDescription>& passes, const FramePlan& plan, const std::vector<uint32_t>& outputs, const std::vector<uint32_t>& history);`

@job
`ValidateFrame` checks a plan against the frame it is for, and returns every way it cannot run correctly, one sentence
each, in a fixed order; an empty list means it found none of the problems below. It is given the passes, the plan, the
outputs and the history, but no sizes and no side-effect passes. It must not take the plan's lives: it works them out
again from the passes (Step 3).

Two things it does take from the plan, unchecked: which resources are marked used, and `totalBytes`. Measured with my
code on Step 2's frame (`renders/used98.cpp`, run by `renders/used98.sh`, which uses no GPU; `renders/used98.out`): the
legend put in the scene's slot is reported; the same plan with the legend marked unused gives an empty list, and so
does a plan whose `totalBytes` is set to 1. So an empty list says this much: for the resources the plan marks used,
none of the problems below. `PlanFrame` (Step 8) marks used every resource a live pass touches, so its plans are
checked whole; a plan changed by hand is checked only as far as its used marks are right.

@idea
1. **The plan's shape first, and only that when it is wrong.** Everything after reads the plan resource by resource
   and pass by pass: its `slotOf` and `lifetimes` must have as many entries as its `used`, and every pass of its order
   must be one of the frame's. A plan made for another frame would read past a vector, so with any of these problems
   the check returns them and asks nothing more.
2. **The memory: a slot that exists, and is large enough.** Memory is one block a slot, each image bound at its offset
   0 (Step 1): a slot the plan does not have is no memory, and a smaller one cannot hold the image. The sizes are the
   bytes in the plan's lifetimes, since this check is given no sizes; they are the only part of the plan's lifetimes it
   reads.
3. **The reads, pass by pass in the order.** Walk the order, keeping the set of resources written so far. It starts
   with the history resources: they were written last frame, and reading them first is their point. At each pass, check
   its reads before its own writes count: an in-place [[filter]] that is the first pass reads what nothing wrote, and
   counting its own write first would hide it.
4. **The outputs.** After the walk, an output not in the written set is written by no live pass: the frame's result
   would be whatever its memory last held.
5. **The lives again, from the passes.** `ResourceLifetimes` (Lesson 65, Step 11) over the plan's order gives each
   resource's first and last position, with Step 8's two changes: an output to the last position, history marked.
   Never the plan's own lives: Step 3's plan was wrong in its lives, and its lives agreed with its mistake.
6. **Two resources of one slot, live together.** Two lives overlap when the later of the two first positions is at or
   before the earlier of the two last. That later first position is the first pass where both are live: the one to
   name, since it is where the reader should look. Both used in one pass counts: in that pass each holds a value something
   still needs, read or written there, or kept for after the frame.
7. **History that shares.** A history resource with any other resource in its slot loses what it held last frame,
   whichever of the two has the lower number.
8. **Every problem, in the order of the checks.** After the shape, nothing stops early: the reader fixes a plan once,
   not once per problem. The figure is that order.

@figure check

@plan
1. In `ValidateFrame`, start an empty list of problems.
2. If the plan's `slotOf` has another length than its `used`, add the line on the slots; if its `lifetimes` has,
   the line on the lifetimes; then, for each pass of the plan's order at or past the number of passes, the line on that
   pass. If any line was added, return the list.
3. For each resource the plan marks used, from 0 up: if its slot is at or past the number of the plan's slots, add the
   line on a missing slot; otherwise, if that slot's bytes are fewer than the bytes in the resource's lifetime in the
   plan, add the line on a slot too small.
4. Make a set of written resources holding the history resources. For each pass of the order, in order: for each of its
   uses that is not a `Write`, of a resource not in the set, add the line on an unwritten read; then put into the set
   each resource it uses that is not a `Read`.
5. For each output not in the set, add the line on an output nobody writes.
6. Ask `ResourceLifetimes` for the lives of the passes over the plan's order. For each resource the plan marks used and
   that has a life there, keep its first and last position; an output's last is the order's last position (`0u` when
   the order is empty), and a history resource is marked.
7. For each pair of those resources, the lower number first, in one slot: take the larger of their first positions and
   the smaller of their last. If the first is at or before the second, add the line on sharing, naming the pass at that
   first position of the order.
8. Then, for each marked history resource, and each other of those resources in its slot, add the line on history that
   shares. Return the list.

@rules
the shape first, in this order: `slotOf` of another length than `used`, "the plan has 4 resources' slots, used for 5"; `lifetimes` the same, "the plan has 4 resources' lifetimes, used for 5"; each pass of the order at or past `passes.size()`, "the plan runs pass 9, the frame has 5" | the header, "What to check, in this order", and its sentences. The tests remove the last slot, remove the last lifetime, and add pass 9 to the order, and expect exactly the one line each time. Leaving out each check is caught (renders/mutations.out, "9 check: lengths", "9 check: lifetimes length", "9 check: a pass past the frame").
with any of the shape's problems, return them and check nothing more | the header: "With any of these, nothing more is checked: the rest reads the plan resource by resource and pass by pass". Going on reads past the plan's vectors, which is undefined behaviour: the program may crash, or read whatever lies there and seem to work. Measured: with the early return taken out, every test still passed ("9 check: on past a wrong shape", MISSED), so no test can be relied on to see it: checked only by reading it.
each used resource, in increasing number: a slot at or past `slotBytes.size()` is "resource 4 is in slot 7, the plan has 4"; otherwise a slot whose bytes are below the resource's lifetime's `bytes` is "slot 2 holds 32768 bytes, resource 3 needs 65536" | the header: "Each used resource's slot, one the plan has", and "as large as the resource, by the bytes the plan's lifetimes carry (this check is given no sizes of its own)". The test puts the legend in slot 7, and shrinks slot 2 to 32768 bytes. Leaving out either check is caught ("9 check: a slot past the plan", "9 check: a slot too small").
the reads: `written` starts as the history resources; for each pass of the order, in order, each use that reads (`Read` or `ReadWrite`) a resource not in `written` is "pass 'combine' reads resource 1, which no live pass before it writes"; then the pass's uses that write (`Write` or `ReadWrite`) go into `written` | the header: "Each live pass, in the plan's order, reading a resource no live pass before it writes, not history". Its own writes are not before it. The test has a lone pass that reads 0 (and, with 0 as history, expects nothing), an in-place first pass, and a read-write first pass. Leaving out the check, leaving history out of `written`, and counting a pass's writes before its reads are each caught ("9 check: unwritten read", "9 check: history not written", "9 check: writes before reads").
each output not in `written` at the end is "output 3 is written by no live pass" | the header's sentence. The test asks for an output 1 that no pass writes. Leaving out the check is caught ("9 check: output").
the lives again: `ResourceLifetimes(passes, order)` for each resource the plan marks used that has a life there, an output's last position the end of the order, history marked | the header's warning: "The lives are derived again from passes, outputs and history, never taken from the plan". A test makes the scene's life end at 2 in the plan, puts the legend in the scene's slot, and expects the sharing found all the same. Taking the plan's lives is caught ("9 check: the plan's lives"), and so is an output's life left at its last use ("9 check: output not to end").
each pair of such resources, the lower number first, in one slot and live together, is "resources 3 and 4 share slot 2 and are both live in pass 'legend'": live together when the later of the two first positions is at or before the earlier of the two last, and the pass named is the one of the order at that later first position | the header: "Each pair of used resources in one slot, both live in a pass", "the first pass both are live in". The test puts the legend in the scene's slot and expects that line. Both used in one pass counts: requiring the first strictly before the last is caught ("9 check: overlap off by one"), and so is naming the frame's pass of that number, not the order's ("9 check: the pass named by its position").
then each history resource with each other resource of its slot, lower-numbered or higher: "history resource 5 shares slot 1 with resource 2: what it held last frame is lost" | the header: "Each history resource sharing its slot". A history resource may have the higher number of the two: the test numbers it both ways. Leaving out the check is caught ("9 check: history sharing"), and so is checking only the resources after it ("9 check: history against later only").
after the shape, every problem is reported, and the lines come in the order of these checks | the header: "What to check, in this order". The tests compare the whole list, line for line: for a history resource that shares, the pair's line first, then the history line. Returning before the history lines once any problem is found is caught ("9 check: stops at the first kind of problem"), and so are the history lines before the pairs' ("9 check: history lines before pairs").

@checks The GPU test plans four images of its own, checks the plan with your `ValidateFrame`, then binds each image to its slot's memory and copies through them: it runs on your GPU, and without a Vulkan device it is reported as skipped.

@hint
The same `ResourceLifetimes` and the same two changes as Step 8, with bytes 0: here only the positions matter.
`std::to_string` puts the numbers into the sentences. For a pair, `std::max` of the two first positions and `std::min`
of the two last say where they overlap, and the pass's name is `passes[order[that position]].name`. Mind two orders:
within a pass, check its reads before its writes count (or an in-place first pass hides its own unwritten read);
across the checks, the pairs' lines before the history lines, which the tests compare line for line.

@pseudo
problems = an empty list
if slotOf.size() != used.size():
    add "the plan has S resources' slots, used for U"
if lifetimes.size() != used.size():
    add "the plan has L resources' lifetimes, used for U"
for each pass p of order:
    if p >= passes.size(): add "the plan runs pass P, the frame has N"
if problems is not empty: return problems

for each resource r that plan.used marks:
    s = slotOf[r]
    if s >= slotBytes.size():
        add "resource R is in slot S, the plan has K"
    else if slotBytes[s] < lifetimes[r].bytes:
        add "slot S holds B bytes, resource R needs N"

written = the set of the history resources
for each pass p of order, in order:
    for each use of p that is not Write, of a resource not in written:
        add "pass 'NAME' reads resource R, which no live pass
             before it writes"                     (one line)
    then for each use of p that is not Read: put it into written
for each output o not in written:
    add "output O is written by no live pass"

lives = ResourceLifetimes(passes, order)
for each resource marked used that lives gives a life:
    its first and last position; an output's last = order's end;
    history marked
for each pair x < y, both with such a life, in one slot:
    from = the larger first; to = the smaller last
    if from <= to:
        add "resources X and Y share slot S and are both live in
             pass 'NAME'"                          (one line)
        NAME = the name of the pass at position from
for each history resource x with such a life:
    for each other resource y with such a life, in x's slot:
        add "history resource X shares slot S with resource Y:
             what it held last frame is lost"      (one line)
return problems

@mine

@seen

# Run the tests

## Step 10 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 98)
TestEngine.bat 98
REM this lesson and every one before it
TestEngine.bat 98 upto
```

@tests
A pass whose result nobody reads is culled | culled
Culling is transitive | transitive
A pass with side effects runs even if nothing reads it | side effects
A write that is overwritten before anyone reads it is dead | overwritten
An in-place pass keeps its producer alive | in place
A read-modify-write keeps its producer alive | ReadWrite
The plan runs the live passes and uses only what they touch | used
Lifetimes are positions in the live order | positions
An output lives to the end of the frame | outputs
A history resource never shares memory | history
The lesson's frame fits in four targets' memory | the frame
Reading something no pass wrote is reported | unwritten reads
Sharing the lesson's memory the wrong way is caught | sharing
A plan is checked against lifetimes derived again, not its own | lives again
An output no live pass writes, a history resource that shares, and a plan of the wrong length are reported | the rest
A slot the plan lacks, a slot too small, and a pass the frame lacks are reported | slots and passes
On the GPU: images placed by the frame's plan keep the outputs the passes wrote | on the GPU

**Done when** all 17 pass, and `TestEngine.bat 98 upto` passes too. One needs a GPU; elsewhere it is skipped, and says
so.

Of 36 small changes to the reference's code for this lesson, one aimed at each rule of Steps 7 to 9 or more, 35 were
caught by these tests. The one that was not, "9 check: on past a wrong shape", lets the check go on reading a plan of the
wrong shape past the end of its vectors: undefined behaviour, and in this run every test still passed, so that rule is
checked only by reading it (`renders/mutations.py`, `renders/mutations.out`).

@box At work
A renderer that plans its frame each time its passes change runs the check in its debug builds, every frame, because a
plan's mistake does not show in the layer and may not show in the picture until the memory is reused another way. The
plan and the check are small beside a frame: a few dozen passes and resources. How long they take was not measured here.
@end

# Where this shows up next

- [Lesson 99](lesson:99) is pipeline variants and permutations.
