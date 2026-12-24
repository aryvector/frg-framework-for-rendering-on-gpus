lesson: 107
title: Debugging work the CPU never issued
emoji: 🔍
kind: Shader
time: about four hours: ten minutes of warm-up, forty of reading with measurements, then ten steps over two apps, each run.
shape: 4

# Warm-up

One fixit from Lesson 106, about ten minutes. A colleague's range merge never copies the last record after a merged gap.
Before you open a hint, say where a range that holds record 3 must end once record 5 joins it.

@fixit 106a

# Before you start

@outcome
Two apps that find what went wrong in work the GPU gave itself, on your framework, and `RunApps` checks both. App A
culls a field of shapes and writes its own draw commands on the GPU, then inspects them where they are. A compute pass
checks every command against three rules and writes a small report, drawn under the field. The same check is first
proven on a test card of eight commands known to be wrong. The commands are read back, and Lesson 93's check puts
them into words. Run with `--mistake count`, the generator writes one bad count, and the report must find it. App B
is a meadow of fireflies whose shader goes wrong at three pixels; the shader says so itself with `debugPrintfEXT`, and
the app marks the pixels it was told of. Measured first, on the course's GPU: the check over eight commands, against
the same rules worked out on the CPU, and with each of six mistakes. Also measured: the validation layer's debug
printf over the same commands, alone and with synchronization validation beside it.

**Time:** about four hours. Ten minutes of warm-up, forty of reading with measurements, then ten steps over two apps,
each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Commands no one on the CPU saw {background}

Lesson 93's culling pass wrote its draws on the GPU; the CPU recorded one indirect draw and never saw the commands.
When the picture is wrong, nothing on the CPU knows which command did it. A check of the commands where they are, in a
compute pass between the pass that writes them and the draw that reads them, can. It has three rules:

- **The range** lies inside the [[instance]] list: `firstInstance + instanceCount` at most the list's size. An empty
  draw reads nothing, wherever it starts.
- **No overlap**: no slot of the list is drawn by two commands, any two of them. Two ranges that only touch, one ending
  where the next starts, share none; an empty draw draws no slot, so it shares none, wherever it starts.
- **The [[ids]]** in the range, read only inside the list, are below the object count.

@figure ranges

The check writes its answer where a person can read it: a small image, a column for each command and a row for its
verdict and for each rule, one invocation for each pixel.

## Step 2 · Measured: the check, against the CPU {background}

A test card: eight commands as a culling pass might leave them, a list of 20 in a buffer with room for 24, and 64
objects (`renders/card.txt`; App A's README gives the same numbers). The four slots after the list hold
0xFFFFFFFF, which names no object: what the buffer was filled with before the pass wrote its 20. The check in a compute
pass writing an 8 by 4 report, and the same rules worked out on the CPU, in a program run with validation layer
1.4.357 on the course's GPU, lavapipe. Everything it printed is in `renders/make.out`:

@terminal renders/make.out 1-12

The report and the CPU agree on all 32 pixels. Five commands fail: 1 and 7 share slots 5 and 6, 2 and 4 share 18 and 19,
4 runs past the list, and 6 names object 70. Four commands are traps for a checker too eager:

- 0 ends at slot 4, exactly where command 1 starts
- 2 ends exactly at the list's end
- 3 is empty, starting past it
- 5 is empty, starting at slot 10, inside command 6's range.

## Step 3 · Measured: six mistakes {background}

The check changed one way at a time:

@terminal renders/make.out 13-42

@figure report

Each mistake is a few pixels:

- with `<` for `<=`, command 2's range is a false alarm
- with an empty draw's range checked, command 3 is
- with each command compared only with its neighbours, both overlaps go unreported, since neither is between
  neighbours
- with the [[ids]] compared with the list's size, 20, four commands are flagged, three of them wrongly.

With an empty draw tested for overlap like any other, commands 5 and 6 are flagged: an empty range that starts inside
another passes "each starts before the other ends", and draws no slot. With the [[ids]] read to the range's end,
command 4's are flagged: its last two slots are past the list, in the room that holds 0xFFFFFFFF. Only a check of the
checker against rules worked out another way shows any of these, so App A carries the test card with it.

## Step 4 · Measured: debug printf {background}

A shader can also say what it sees in words. `debugPrintfEXT` is a GLSL function (the GLSL [[extension]]
`GL_EXT_debug_printf`). It compiles to an instruction from a set SPIR-V calls non-semantic: it changes nothing the
shader computes, and without the layer nothing reads it. When its **debug printf** is on, the validation layer gives
the shader a buffer of the layer's own to store each call's values in. It reads the buffer when the work has run,
and hands each line to the program's messengers ([Lesson 10](lesson:10#step-24), Step 24).

The same check, with a `debugPrintfEXT` for each failing command, debug printf asked for in the instance's chain with
`VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT`, and a messenger that takes the information severity. Then the same
with synchronization validation asked for beside it. The program's own messenger hears validation layer 1.4.357 and
returns `VK_FALSE`, so the layer reports and the call goes on:

@terminal renders/make.out 43-74

Five messages, one a failing command, each of two lines: the layer's own, which says at which submission the shader
ran, and the shader's. The report says at a glance which commands fail and how; printf says the values the shader had,
which is what to look at once the report has said where.

Three things matter to App B; the layer said the first two as the instance was made.

- **The severity.** "DebugPrintf [[logs]] to the Information message severity": a messenger that asks only for warnings
  and errors never hears a shader's line. Your framework's own messenger is one: it asks for warnings and errors only
  (`messageSeverities`, `Devices/Instance.hpp`). So App B makes a second one.
- **What runs beside it.** With debug printf on, the core checks still run; asked for together, synchronization
  validation runs too. Printf is one more tool, not a mode that replaces the others.
- **When it is asked for.** As the instance is made, and never after. Your framework makes the instance inside
  `CreateDevice`, with its own chain, to which an app cannot add. But the layer also reads what to run from the
  environment, at that same moment: `VK_KHRONOS_VALIDATION_ENABLES` set to
  `VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT` switches printf on. App B sets it for itself (Step 15).

The same variable set from outside, on App A run without its barrier to the check (run a13 of Step 18): printf on,
and the framework's synchronization checks still report the missing barrier. That run used the reference apps, by hand;
everything it printed is in `renders/byhand.out`:

@terminal renders/byhand.out 45-58

{os|The first warning calls these settings deprecated, and its next lines (shown whole in
`renders/log-b23-no-int64-feature.txt`) name the new one:|The first warning is one message for all the layer has to say about its settings, and only its first line is shown. Such
a message, printed whole in [Lesson 109](lesson:109#step-6), Step 6, calls settings given this way deprecated and names
the new one. For printf the new one is} `"printf_enable" (VK_LAYER_PRINTF_ENABLE=1)`, which switches
printf on just as well (run b08, Step 18). To this layer `VK_KHRONOS_VALIDATION_ENABLES` and `VK_LAYER_ENABLES`
are one setting, and when both are set it reads `VK_LAYER_ENABLES` ([Lesson 109](lesson:109#step-6), Step 6 measures
it).

The layer's buffer is small. Case 10 is the measurement of case 8 with a line for every pixel of the report, 32 of
them:

@terminal renders/make.out 75-78

Seventeen lines came, and then the layer's own warning that the rest were cut off. Its buffer is 1024 bytes, the size
the warning names: the layer's default, since the program sets no size. The 480 it suggests, the warning does not
explain, and no run here tried it. A shader that prints at every pixel of a picture fills the buffer in its first few
pixels (run b03, Step 15). Print where something is wrong, not everywhere.

## Step 5 · Two apps: draws inspected, and fireflies {background}

Work the CPU never issued goes wrong in two places: what the GPU wrote for itself to read (draw commands, a list of
[[instances]]), and what a shader computed on the way to a pixel. The two apps take one each, and each uses the tool
that fits.

**App A, the draws inspected.** A field of 64 shapes on a grid, and a window over its middle. A compute pass, the
generator, keeps the shapes whose bounds touch the window ([Lesson 85](lesson:85#step-2), Step 2's test). It writes
one instanced draw command for each kind of shape, in three phases: count, prefix sum, place
([Lesson 93](lesson:93#step-1), Step 1). One `vkCmdDrawIndirect` draws whatever it wrote. The commands, the list's size
and the list itself sit in one buffer, the draws, laid out exactly as the test card: so the check can run over either.
It runs over both, every frame:

@figure frame_a

The test card is the checker's own test: its report is known (Step 2), and twelve of `RunApps`' checks read it. The
live report is the check doing its job, and `RunApps` gives it something to find. It runs the app with
`--mistake count`, which makes the generator write command 1 with one [[instance]] more than it counted.

A frame later the CPU reads the draws back, and Lesson 93's `ValidateGeneratedDraws`
([Lesson 93](lesson:93#step-9), Step 9) says what is wrong in words, which the app logs; a tile is lit for each
problem. The report is fast and on the GPU, every frame; the words come a frame late and cost a read-back.

@figure layout_a

**App B, fireflies.** A meadow at night: 48 fireflies, and every pixel lit by all of them in one fragment shader.
The fireflies are in no descriptor set: the shader is pushed their buffer's address and reads them through it
([Lesson 75](lesson:75#step-1), Step 1). Where a firefly sits exactly on a pixel's centre, the shader divides by a
distance of 0. On the course's GPU the pixel comes out black in the middle of the brightest light (Step 17). The CPU
does not know which pixels: it never computed a distance. So the shader prints, only where the light it added is no
number. The layer hands each line to the app's own messenger, and the next frame the app paints a marker round every
pixel it was told of:

@figure printf_path

Every run of this lesson is offscreen, as `RunApps` runs the apps; none opened a window.

# Part 2 · Where the code goes

## Step 6 · Two apps, their files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/107a/Source/` (new) | `main.cpp`, `Inspector.hpp`, `Inspector.cpp`, `Shaders/check.comp`, `Shaders/generate.comp`, `Shaders/shape.vert`, `Shaders/shape.frag` | 7 to 12 |
| `Apps/107b/Source/` (new) | `main.cpp`, `Fireflies.hpp`, `Fireflies.cpp`, `Shaders/meadow.vert`, `Shaders/meadow.frag` | 13 to 16 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its options, its checks), and
`expected.spec`, the checks. Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21). `Setup` makes what every frame uses,
`ExecuteIteration` records and submits one frame, and `Cleanup` gives back what the app made itself. `main.cpp` is the
one line that runs it. Each app uses two older lessons:

- App A uses [Lesson 93](lesson:93): one instanced command a mesh, made on the GPU by count, prefix sum and place;
  and `ValidateGeneratedDraws`, which says what is wrong with such draws. It uses [Lesson 85](lesson:85) too: an
  object kept when its bounds, a circle, touch the region.
- App B uses [Lesson 75](lesson:75): a buffer read through its address, pushed to the shader as a number. It uses
  [Lesson 10](lesson:10) too: a debug messenger (what it asks the layer for, its callback and user data, and its
  destruction before the instance goes).

`RunApps.bat 107` runs both apps, App A and then App B, each through the five stages of [Lesson 56](lesson:56#step-6),
Step 6; `RunApps.bat 107a` runs only App A. The spec of App A has `RunApps` pass the app `--frames 2 --mistake count`,
and App B `--frames 2`. Run `RunApps.bat 107a` before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · App A: the app, its option, and a field at night {quick sim=7}

App A's first form runs: the class, its one option, a device that can dispatch and can draw many commands from a
buffer, and each frame night with the window's water. By numbers:

```
VkClearColorValue night = Common::Colour::FromHex(0x0B1622u).AsClearColor();  // 0.043, 0.086, 0.133, 1: each byte over 255
VkClearRect window{{{64 + 88, 88}, {208u, 208u}}, 0u, 1u};                    // from (152, 88), 208 x 208, layer 0, 1 layer
uint32_t pushed = static_cast<uint32_t>(Inspector::Mistake::Count);           // 1: what the generator is pushed for count
```

**The contract.** `Setup` runs one step, `"device"`: a queue family that can dispatch, with `multiDrawIndirect` and
`drawIndirectFirstInstance` required. Each frame clears the target to night, paints the window's water, leaves the
target in `FinalLayout()`, and submits once.

`main.cpp` hands the class to `FRG::Framework::Run`, which parses the options, calls `Setup` once and
`ExecuteIteration` once a frame ([Lesson 37](lesson:37#step-21), Step 21). The spec passes `--mistake count` from the
first run, and an option the app has not declared is refused before anything is made
([Lesson 37](lesson:37#step-17), Step 17). So the constructor declares it now with `AddChoiceOption`
(`Framework/App.hpp`): a table of names and the value each stands for, a variable to write the choice into, and the
default's name. The values go to the generator as numbers (Step 9), so the enumeration `Mistake` lists `None`, `Count`
and `Late` in that order, as `uint32_t`.

`RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order and stops at the first that fails; the
first is `CreateDevice` given a `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16). `ComputeOperations()` asks
for a queue family that can also dispatch, for the check and the generator. `multiDrawIndirect` lets Step 11 draw five
commands with one call; `drawIndirectFirstInstance` lets a command start anywhere but slot 0 of the list
([Lesson 82](lesson:82#step-1), Step 1 has both). `Require` takes a pointer to a member,
`&VkPhysicalDeviceFeatures::multiDrawIndirect`.

The target is in `UNDEFINED` at the start of every frame. `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14)
takes it to `COLOR_ATTACHMENT_OPTIMAL`; a rendering clears it to night and stores it. Inside a rendering,
`vkCmdClearAttachments` paints a rectangle of an attachment one colour, with no pipeline and no vertices: the window's
water now, Step 12's tiles later. Its rectangle is in the target's pixels, and must lie inside the rendering's area.

@byhand
Q: The option `--mistake` never declared?
A: "InvalidArgument: unknown option --mistake", the app ends with exit code 2, and stage 4 stops (run a18).
Q: The device without `ComputeOperations()`?
A: All five stages pass here (run a40), so on the course's GPU the family the framework takes to draw can also dispatch. A GPU where it cannot was not run: checked only by reading.
Q: The device without `multiDrawIndirect`?
A: Once Step 11 draws, the layer reports "drawCount (5) must be 0 or 1 if multiDrawIndirect feature is not enabled" (`VUID-vkCmdDrawIndirect-drawCount-02718`), and stage 4 stops (run a36).
Q: The device without `drawIndirectFirstInstance`?
A: All five stages pass (run a37), and the framework's messenger heard nothing: the layer's core checks do not read commands the GPU wrote, and this GPU drew them. Its GPU-assisted validation (a tool [Lesson 109](lesson:109#step-3), Step 3 teaches) does read them: switched on by hand with `VK_LAYER_GPUAV_ENABLE=1`, it reports each command whose first [[instance]] is not 0 (Step 18's Deeper box).
Q: The water's rectangle 208 wide from x 152: does it lie inside a target of 512?
A: Yes: its last column is 359. A rectangle outside the render area is invalid (`VUID-vkCmdClearAttachments-pRects-00016`); no run here used a smaller `--width`: checked only by reading.

**Also required.** The class `Apps::Inspector` in `Source/Inspector.hpp` and `Source/Inspector.cpp`, `main.cpp` only
running it (the README's names; stage 2 builds every `.cpp` of `Source/`). The clear stored (`STORE`): the framework
reads the target after the frame. One `Submit` a frame: a second is refused by `Submit` itself (`Framework/App.hpp`).

**Write** `main.cpp`, `Inspector.hpp` and `Inspector.cpp`.

@details Need a reminder? std::move, and a type that cannot be copied
`std::move(x)` hands `x`'s contents to whatever takes it; `x` is left valid, but is not used again. A type that owns
something it cannot share, as `DeviceFeatureSet` owns its structures, has no copy: it can only be moved. So make it,
call its setters, then move it into the function that keeps it.
@end

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 8 writes.

## Step 8 · The check, proven on a test card {think sim=8}

A new shader, `Shaders/check.comp`, and in the app everything that runs it once a frame over the test card and shows
its report under the field.

**The maths, whole.** A range of slots starts at `firstInstance` and ends at `firstInstance + instanceCount`, the slot
after its last. With ends like that each rule is one comparison:

- the range: an empty command, `instanceCount` 0, keeps it; any other keeps it when its end is at most `listSize`;
- the overlap: an empty command keeps it; any other breaks it when another command, not itself and not empty, shares a
  slot with it (each one's `firstInstance` below the other's end). Every other command of the `commandCount` is asked,
  not only the neighbours;
- the [[ids]]: each slot from `firstInstance` up to the smaller of the end and `listSize` holds a number below
  `objectCount`. The slots after the list are room, or past the buffer.

One invocation for each pixel of the 8 by 4 report: its column `x` is the command, its row `y` the verdict (row 0) or a
rule (rows 1 to 3). Every invocation of a column works out the same three rules, so the column agrees with itself.
The pixel is the rule's colour where its row's rule is broken, the range's red in row 0 where any of the three is,
green otherwise. The empty range is the trap: the comparisons, asked anyway, say it overlaps (the figure's third row).

@figure overlap

The card's rules, worked out on the CPU:

```
Inspector::Draws<24> card = kCard;   // 8 commands, a list of 20 in room for 24, 64 objects: the README's card
size_t bytes = sizeof(card);         // 240: 16 + 8 x 16 + 24 x 4
bool range2 = RangeOk(card, 2);      // true: 15 + 5 = 20 ends at the list's end, inside it
bool range4 = RangeOk(card, 4);      // false: 18 + 4 = 22, past the list's 20
bool range3 = RangeOk(card, 3);      // true: empty, though it starts at 25
bool touch = OverlapOk(card, 0);     // true: it ends at 4, where command 1 starts: they only touch
bool shared = OverlapOk(card, 1);    // false: command 7, slots 5 and 6, shares both with it
bool inside = OverlapOk(card, 6);    // true: command 5 starts at 10, inside its slots 9 to 11, but is empty
bool past = IdsOk(card, 4);          // true: slots 18 and 19 are read; 20 and 21 are past the list
bool named = IdsOk(card, 6);         // false: slot 10 holds 70, and there are 64 objects
```

(`Draws<24>` is the shaders' block as a C++ struct, below; `kCard` is the README's card in it; `RangeOk`,
`OverlapOk` and `IdsOk(draws, c)` are the three rules for command `c`, in C++.)

@question 7 0
**Another range.** Command 7 has 2 [[instances]] from slot 5. Where does its range end?
@hint
The end is the slot after the last.
@worked
5 + 2 = 7: slots 5 and 6, which command 1, slots 4 to 6, holds too.
@end

@question 11 0
**The card's report.** How many of its 32 pixels are not green?
@hint
Each failing command has a red verdict and one pixel for each rule it breaks.
@worked
Commands 1, 2, 6 and 7 break one rule each: 2 pixels each. Command 4 breaks two, the range and the overlap: 3. 8 + 3 =
11, as `renders/make.out` prints them.
@end

@question 2 0
**A strict end.** The range rule written with `<` for `<=`: which command's range turns red that was green?
@hint
Which command ends exactly at the list's end?
@worked
Command 2: 15 + 5 = 20 is not below 20. Command 4 was red already (case 2 of `renders/make.out`).
@end

@question 2 0
**The [[ids]] read.** How many slots does the third rule read for command 4?
@hint
It stops at the smaller of the range's end and the list's size.
@worked
min(22, 20) = 20: slots 18 and 19.
@end

**Write** `check.comp` with the README's two declarations:

- the image `report` at set 0, binding 0 (`rgba8`, `writeonly`, an `image2D`)
- the block `Draws` at binding 1 (`std430`, `readonly`: four `uint`, then `uvec4 cmd[8]`, each vertexCount,
  instanceCount, firstVertex and firstInstance as `.x` to `.w`, then `uint instances[]`).

Version 450, a local size of 8 by 8, and the colours: fine (0, 0.8, 0, 1), range (0.9, 0, 0, 1), overlap
(0.9, 0.8, 0, 1) and [[ids]] (0.8, 0, 0.8, 1). Its edge cases:

- an empty command keeps the range and the overlap, wherever it starts
- an empty other command shares nothing
- an end equal to `listSize` is inside
- two ranges that only touch share nothing
- every other command is compared
- the [[ids]] loop stops at the list's end
- an invocation outside 8 by 4 returns
- every pixel of the report is written, with one `imageStore`.

**The contract.** A step `"check"` makes the card's buffer, the 8 by 4 report, the check's set and its pipeline.
Each frame, before the rendering, `RecordCheck` runs the check over a set; after it, `RecordReport` shows the report
under the field, 24 times larger, and the target ends in its `FinalLayout()`.

`Draws<uint32_t Room>` in `Inspector.hpp` is the block as a C++ struct: four `uint32_t` (`commandCount`, `listSize`,
`objectCount`, `pad`), eight `VkDrawIndirectCommand`, then `uint32_t instances[Room]`. The tools are older lessons':

- `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19)
- `ImageBuilder` ([Lesson 26](lesson:26#step-19), Step 19)
- a set layout ([Lesson 30](lesson:30#step-11), Step 11)
- an allocator ([Lesson 30](lesson:30#step-18), Step 18)
- `DescriptorWriter` ([Lesson 31](lesson:31#step-11), Step 11)
- `ComputePipelineBuilder` ([Lesson 55](lesson:55#step-13), Step 13).

A shader stores to an image in `VK_IMAGE_LAYOUT_GENERAL`. `vkCmdBlitImage` copies a region of one image onto a region
of another, of any size, scaling on the way with the filter it is given ([Lesson 29](lesson:29#step-1), Step 1). It
reads from `TRANSFER_SRC_OPTIMAL` and writes to `TRANSFER_DST_OPTIMAL`.

@byhand
Q: The range's end compared with `<`?
A: The card's command 2 and the live command 4 (Step 10), each ending exactly at its list's end, red: 21 of 23 (run a01).
Q: An empty draw's range checked?
A: The card's command 3 red: 22 of 23 (run a02).
Q: A touch counted as an overlap, `<=` in the comparison?
A: The card's command 0, which ends where command 1 starts, flagged: 22 of 23 (run a09).
Q: The command's own emptiness not tested in the overlap?
A: The card's command 5 and the live command 2 get red verdicts: 21 of 23 (run a07).
Q: The other command's emptiness not tested?
A: The card's command 6 is yellow: command 5 starts inside it. 22 of 23 (run a08).
Q: Each command compared with its neighbours only?
A: Neither of the card's overlaps, nor the live one, is between neighbours: all three go unreported, 18 of 23 (run a03).
Q: The [[ids]] compared with the list's size, 20?
A: The card's commands 0, 2 and 4 wrongly magenta (Step 3); the checks read 0 and 4: 21 of 23 (run a04).
Q: The [[ids]] read to the range's end?
A: The card's command 4 is magenta: its last two slots hold 0xFFFFFFFF, 22 of 23 (run a06). In a buffer with no room after the list the same read is past the buffer, and what it returns is undefined without the robustness features ([Lesson 78](lesson:78#step-2), Step 2).
Q: The verdict written only where a rule fails?
A: The report starts every frame in `UNDEFINED`: the card's commands 3 and 5 and the live command 2 read rgb(0, 0, 0), 20 of 23 (run a10).
Q: No `imageStore` at all?
A: Stage 3's check looks for `OpImageWrite`: "OpImageWrite does not appear in the compiled shader", and stage 3 stops (run a11).
Q: The blit with a linear filter?
A: The tiles would run into each other at their edges; no check reads an edge. Checked only by reading.

**Also required.** The card a constant `Draws<24>` in `Inspector.cpp` with the README's numbers, and a
`static_assert` that it is 240 bytes. The card's buffer of storage usage; the report `VK_FORMAT_R8G8B8A8_UNORM`, of
storage and transfer-source usage. The set layout the shader's two bindings, for the compute stage; the allocator room
for the three sets App A has by Step 10, each of two storage buffers and one storage image. The report onto the target's
(40, 400) to (232, 496) with `VK_FILTER_NEAREST`, a tile of 24 for each pixel. A layout that is not the image's, at the
dispatch or the blit, is a validation error, and stage 4 stops on it; no run of this lesson made that mistake: checked
only by reading.

**Write** `check.comp`, `Draws`, the card, the step `"check"`, `RecordCheck` and `RecordReport`, and the frame's new
commands.

@details Need a reminder? std::as_bytes and std::span
`std::span(&x, 1u)` views one object as a range of one element; `std::as_bytes` of a span views the same memory as
`std::byte`s, `sizeof(x)` of them. A function that copies bytes into a buffer takes that, whatever the object's type.
@end

@nudge
The group is 8 by 8 and the report 8 by 4. What must the invocations of rows 4 to 7 do?

@nudge
In the overlap rule, which of the two commands of a pair must be asked whether it is empty?

@nudge
The report is shown 24 times larger. Which filter keeps each of its pixels one colour?

@nudge
The report starts every frame in `UNDEFINED`, is stored to by a shader, then copied. Which layout must it be in for
each, and where does each change go?

@mine

@seen The card's report is under the field, and its twelve checks pass, with three that read night or water where nothing is drawn yet: the object past the window's corner, the one far outside, and the water under the triangle. The eight that fail wait for the generator, the live report, the shapes and the read-back.

## Step 9 · The objects, the draws, and the generator {think sim=9}

A new shader, `Shaders/generate.comp`, and in the app what it reads and writes: the 64 objects, the draws' buffer, a
set of the two, and the generator's pipeline, dispatched first in every frame.

**The maths, whole.** Object i is in column i % 8, row i / 8; its centre is (24 + 48 column, 24 + 48 row) in the
field's pixels, its radius 21. Its mesh is 2, a pentagon, on the grid's outer ring, and otherwise entry
(column + 2 row) % 4 of {0, 1, 3, 4}. So no pentagon is ever near the window, and the frame always has an empty
command.

The test is Lesson 85's. The window's nearest point to a centre is the centre clamped between the window's corners,
(88, 88) and (296, 296). The object is visible when the distance between the two is at most its radius
([Lesson 85](lesson:85#step-2), Step 2). Then Lesson 93's three phases, in one group of 64 invocations, one an object
([Lesson 93](lesson:93#step-1), Step 1):

1. **Count.** Five counts in memory the group shares, set to 0 by the first five invocations; `barrier()`; every
   visible object adds 1 to its mesh's count with `atomicAdd`.
2. **Prefix sum**, after a second `barrier()`, by invocation 0 alone. Mesh m's first [[instance]] is the total of the
   counts before it, an exclusive prefix sum. It writes all five commands, the empty one too, so that command m is
   always mesh m. It writes a cursor for each mesh, starting at its first [[instance]], and the header: 5 commands,
   the total as the list's size, 64 objects.
3. **Place**, after a third `barrier()`: every visible object takes the next slot of its mesh's range, the value
   `atomicAdd` of 1 on its mesh's cursor returns, and writes its own number there. Which object lands in which slot of
   a range, Vulkan does not say ([Lesson 93](lesson:93#step-2), Step 2); which objects a range holds, it does.

The two mistakes are in invocation 0's loop. `count`: command 1's count is written one higher than counted, and
nothing else changes. `late`: each first [[instance]], and each cursor with it, is the total after the mesh's own
count is added, an inclusive prefix sum.

@figure generate

By numbers:

```
Inspector::Object kept = ObjectAt(25);                     // column 1, row 3: centre (72, 168), radius 21, mesh 4
glm::vec2 nearest = glm::clamp(kept.centre, glm::vec2(88.f), glm::vec2(296.f));  // (88, 168): on the window's left edge
float gap = glm::distance(kept.centre, nearest);           // 16: at most 21, so object 25 is drawn
Inspector::Object corner = ObjectAt(9);                    // column 1, row 1: centre (72, 72)
float off = glm::distance(corner.centre, glm::clamp(corner.centre, glm::vec2(88.f), glm::vec2(296.f)));  // 22.6: culled
std::array<uint32_t, 5> counts = CountKept();              // 8, 8, 0, 8, 8: 32 objects kept, no pentagon
```

(`ObjectAt(i)` is object i by the rule above, an `Inspector::Object`; `CountKept()` counts each mesh's visible objects,
the first phase on the CPU.)

@question 16 0
**A first [[instance]].** From the counts above, where does mesh 3's range start?
@hint
The counts of meshes 0, 1 and 2.
@worked
8 + 8 + 0 = 16. Mesh 2's range starts at 16 too: it is empty.
@end

@question 32 0
**The header.** What `listSize` does invocation 0 write?
@hint
The total after the last mesh.
@worked
8 + 8 + 0 + 8 + 8 = 32.
@end

@question 17 0
**The bad count.** With `--mistake count`, where does command 1's range end?
@hint
Command 1 starts at 8, and is written with one more than its 8.
@worked
8 + 9 = 17: it takes slot 16, the first of the hexagons' range.
@end

@question 32 0
**Late.** With `--mistake late`, where does command 4's range start?
@hint
Its total after its own count: 24 + 8.
@worked
32, the list's end: its slots, 32 to 39, are past the list.
@end

@question 3 0
**A mesh.** Which mesh is object 28?
@hint
Column 4, row 3.
@worked
(4 + 2 × 3) % 4 = 2, and entry 2 of {0, 1, 3, 4} is 3: a hexagon.
@end

**Write** `generate.comp` as the README gives it:

- version 450, a local size of 64
- the structures `Object { vec2 centre; float radius; uint mesh; }` and `Command`, four `uint` in a draw command's
  order
- the objects at set 0, binding 0, `readonly`
- the draws at binding 1, `writeonly`, declared as the check's block but with `Command cmd[8]`
- the push block, `vec2 lo; vec2 hi; uint mistake;`
- the meshes' vertex counts 9, 12, 15, 18, 24 and first vertices 0, 9, 21, 36, 54.

Its edge cases:

- the counts set to 0 before anything is added
- all three `barrier()` outside any `if`, since every invocation of the group must reach each one
- all five commands written, an empty one with a count of 0
- mistake 1 changes command 1's count only, not its cursor
- mistake 2 [[moves]] each first [[instance]] and its cursor
- a slot never written keeps what the app put there.

**The contract.** Three steps after `"check"`: `"objects"`, the 64 objects in a buffer; `"draws"`, the draws' buffer
and a set of the two; `"generator"`, its pipeline. First in every frame, the generator is dispatched as one group,
pushed the window's corners, (88, 88) and (296, 296), and the mistake as a number.

@byhand
Q: The centre alone tested against the window?
A: Object 25's centre is 16 left of the window: it is not drawn, and a third problem is read back, 21 of 23 (run a20).
Q: The centre tested against the window grown by the radius?
A: Object 9, 22.6 from the window, is inside the grown square: it is drawn, and a third problem is read back, 21 of 23 (run a21).
Q: Every object kept?
A: The pentagons are drawn and their command is not empty: 18 of 23 (run a22).
Q: No `barrier()` between counting and the prefix sum?
A: 19 of 23 (run a32): the counts were read before every object had added to them. [Lesson 93](lesson:93#step-4), Step 4 measured the same on this GPU.
Q: The inclusive prefix sum, always?
A: The live command 4's range is red and more problems are read back: 21 of 23 (run a30).
Q: Every first [[instance]] 0? Every cursor from 0?
A: 19 of 23 (run a31); 20 of 23 (run a33).
Q: The list's size never written?
A: The live command 4's range is red, and more problems are read back: 21 of 23 (run a35).
Q: The option read but `--mistake count` doing nothing?
A: The live report is all green and no tile is lit: the three checks that expect the bad count found fail, 20 of 23 (run a16).
Q: The draws' buffer made without indirect usage?
A: Once Step 11 draws, the layer reports that it "was created with VK_BUFFER_USAGE_2_STORAGE_BUFFER_BIT but requires VK_BUFFER_USAGE_2_INDIRECT_BUFFER_BIT" (`VUID-vkCmdDrawIndirect-buffer-02709`), and stage 4 stops (run a38).
Q: The list's room left at 0 instead of 0xFFFFFFFF?
A: A slot never written would name object 0, which is one, so a range run on past its objects would read a real object. Checked only by reading: no run here made it.

**Also required.** In `Inspector.hpp`, `Object` is a `glm::vec2` centre, a `float` radius and a `uint32_t` mesh,
16 bytes, as the shader's. `Region` is two `glm::vec2`, the window's corners, and a `uint32_t` mistake, 20 bytes. Each
has a `static_assert` in the `.cpp`. The objects' buffer of storage usage. The draws' buffer a `Draws<64>` (400 bytes)
of storage and indirect usage, all 0 but its list, every slot `0xFFFFFFFFu`. Its set layout two storage buffers for
the compute and the vertex stages (Step 11's vertex shader reads both); its set from Step 8's allocator. The
generator's push-constant range for the compute stage, `sizeof(Region)`.

**Write** `generate.comp`, `Object`, `Region`, the three steps and the dispatch.

@details Need a reminder? std::fill
`std::fill(first, last, value)` (`<algorithm>`) writes `value` into every element from `first` up to `last`;
`std::begin(a)` and `std::end(a)` of an array are its first element and the one after its last.
@end

@nudge
Shared memory holds nothing defined before it is written. Which invocations write the counts first, and what must the
others wait for?

@nudge
`atomicAdd` returns the value before its add. What is that value, for the cursor of a mesh?

@nudge
The block is `writeonly`. Where does invocation 0 read the counts from?

@mine

@seen The picture is Step 8's: the generator runs every frame now, and nothing reads what it writes yet.

## Step 10 · The live report: the check over what the generator wrote {quick sim=10}

Step 8's check also runs over the draws the generator has just written, and its report is shown beside the card's. By
numbers, with `--mistake count`:

```
Inspector::Draws<64> live = Generated(Inspector::Mistake::Count);  // what the generator writes for --mistake count
VkDrawIndirectCommand one = live.cmd[1];                           // 9 instances from 8: its range ends at 17
VkDrawIndirectCommand three = live.cmd[3];                         // 8 instances from 16: slot 16 is in both
bool overlap1 = OverlapOk(live, 1);                                // false: command 1's overlap yellow, its verdict red
bool overlap2 = OverlapOk(live, 2);                                // true: command 2 is empty, though it starts at 16
bool range4 = RangeOk(live, 4);                                    // true: 24 + 8 = 32, the list's end
```

(`Generated(mistake)` is the generator's three phases on the CPU, its objects placed in their order of number.)

**The contract.** A step `"live"` makes a second report, as Step 8's, and a second set of the check's [[layout]]: that
report at binding 0, the generator's draws, whole, at binding 1. Each frame: a barrier between the generator's dispatch
and the checks, then the check over the card and over the live set; the live report shown from (280, 400).

The check does not know whose commands it reads: its set says, and the pipeline stays bound while the set changes. The
generator's dispatch stores to the draws, and the check loads from them. A barrier between the two makes the write
finish before the read starts, and what was written visible to it ([Lesson 68](lesson:68#step-1), Step 1).
`RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25) goes from `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` with
`VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to the same stage with `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`.

@byhand
Q: The live set given the card's buffer at binding 1?
A: The live report is a copy of the card's, and it looks plausible: three of its four checks fail, 20 of 23 (run a12).
Q: No barrier to the check?
A: The layer reports, at the check's dispatch, "vkCmdDispatch(): READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads VkBuffer 0x...[draws], which was previously written by another vkCmdDispatch command", and stage 4 stops (run a13; layer 1.4.357; the handle's number, 0x... here, differs from run to run).
Q: The live check recorded before the generator's dispatch?
A: It would read the frame before's commands; with the same scene and mistake every frame, no check can tell the two apart. Checked only by reading.

**Write** the step `"live"`, the barrier, the second check and the second report.

@mine

@seen The live report has found the bad count, in the frame that made it: commands 1 and 3, overlap yellow and verdict red, and the empty command 2 between them green. Nothing is drawn in the window yet.

## Step 11 · The shapes: five commands, one call {think sim=11}

Two new shaders, `Shaders/shape.vert` and `Shaders/shape.frag`, and in the app the pool of vertices, the shapes'
pipeline, and one `vkCmdDrawIndirect` of the generator's five commands. By numbers:

```
uint32_t hexagon = 3 * 6;                                     // 18 vertices: a fan of six triangles
uint32_t from = 3 * (3 + 4 + 5);                              // 36: after the triangle's 9, the square's 12, the pentagon's 15
Inspector::Object o = ObjectAt(28);                           // centre (216, 168), radius 21, mesh 3: a hexagon
glm::vec2 top = o.centre + o.radius * glm::vec2(0.f, -1.f);   // (216, 147): corner 0, straight up, with no turn
glm::vec2 clip = top / 192.f - 1.f;                           // (0.125, -0.234): in the field's own viewport
size_t offset = offsetof(Inspector::Draws<64>, cmd);          // 16: the first command, past the header
```

**The contract.** `shape.vert` finds [[instance]] `gl_InstanceIndex`'s object in the list. It turns its mesh's
position by the pushed turn (the other way for an odd object), and places it at the object's centre, scaled by its
radius. `shape.frag` writes the colour it is handed. Each frame, inside the rendering, one `vkCmdDrawIndirect` draws
the five commands in the field's viewport, and the barrier after the generator also reaches the draw's two reads.

`vkCmdDrawIndirect` reads its commands from a buffer when it runs ([Lesson 82](lesson:82#step-1), Step 1): here from the
draws, from byte 16, five of them, 16 bytes apart. Each says how many vertices from where in the pool (the shape), and
how many [[instances]] from where in the list (the objects). `gl_InstanceIndex` counts from the command's first
[[instance]]: it is the slot, and the list says which object it is.

The pool holds the five meshes one after another. Mesh m is a fan of 3, 4, 5, 6 or 8 triangles, for each side k
the centre (0, 0), corner k and corner k + 1. Corner k is at (sin a, -cos a) with a = 2 pi k / sides, so the first
corner is straight up, y being down. Each vertex is a `Common::Vertex2DColour` in its mesh's colour (the README's
five), so a shape's colour says which command drew it; `Common::Vertex2DColour::Layout()` gives the stride and each
attribute for the pipeline. The framework's `SetViewportAndScissor` covers the whole target. The field is 384 by 384
from (64, 0), so the app sets that viewport and scissor itself, and a point of the field becomes clip space as
point / 192 - 1.

The draw reads the draws twice: as commands, in the stage `DRAW_INDIRECT`, and as the list, in the vertex shader. So
the barrier's destination becomes the compute stage, `VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT` and
`VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT`, with storage reads and `VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT`.

@byhand
Q: The [[instance]]'s own number taken as the object, the list not read?
A: Objects 0 to 31 are drawn, the top half of the grid: 19 of 23 (run a39).
Q: The draw's offset 0?
A: The header is read as the first command, and the last command is not read: a shape lands over the water under object 20, 22 of 23 (run a43).
Q: The barrier's destination without the vertex shader's stage?
A: At `vkCmdDrawIndirect` the layer reports "READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_VERTEX_BIT reads VkBuffer 0x...[draws], which was previously written by vkCmdDispatch.", and stage 4 stops (run a34).
Q: With `--mistake count`, which object is drawn twice?
A: The object in slot 16, the first of the hexagons' range: on the course's GPU object 12, the hexagon above the window at (280, 72), with the corners of a square behind it. Which object it is, the GPU decides (Step 9); no check reads it.
Q: Frame 1's turn, 0.05 radians: does it move a pixel a check reads?
A: No: under 3 degrees. Checked only by reading.

**Also required.** `shape.vert` declares the objects and the draws at set 0, bindings 0 and 1, both `readonly`, as the
other shaders do. Its push block is one `float`, the turn, 0.05 times the frame's index; the position at location 0,
the colour at 1 and out at 0. The shapes' pipeline has no culling and the scene's set layout. Checked by the
picture.

**Write** `shape.vert`, `shape.frag`, the steps `"pool"` and `"shapes"`, the barrier's new destinations, and the draw.

@details Need a reminder? offsetof
`offsetof(Type, member)` (`<cstddef>`) is how many bytes into a `Type` its member starts. A buffer's offsets are in
bytes, so it turns a struct's [[layout]] into the number a Vulkan call wants.
@end

@nudge
`gl_InstanceIndex` of a command's first [[instance]] is its `firstInstance`. What does the list hold at that slot?

@nudge
A rotation by a takes (x, y) to (cos a x - sin a y, sin a x + cos a y). Which object turns which way?

@mine

@seen The shapes are there: 32 objects, and one of them twice. On the course's GPU it is object 12, the hexagon above the window at (280, 72), with the corners of a square behind it: commands 1 and 3 both drew it.

## Step 12 · The draws read back, and said in words {think sim=12}

At the start of every frame but the first, the app reads the draws as the frame before left them. It gives them to
Lesson 93's `ValidateGeneratedDraws`, logs what it lists, and lights a tile for each problem. By numbers:

```
Inspector::Draws<64> left = Generated(Inspector::Mistake::Count);  // the draws as frame 0 left them
GpuDriven::GeneratedDraws draws = ReadOf(left);                     // 5 commands, 32 slots: the header's two counts
std::vector<uint32_t> visible = VisibleObjects();                   // 32 numbers, from 10 to 53, by Step 9's test
std::vector<std::string> problems = GpuDriven::ValidateGeneratedDraws(draws, visible, MeshOfEach(), Ranges());
// problems: "instance 16: object 12 is mesh 3's, in command 1's range", "instance 16: in command 1's range and command 3's"
```

(`ReadOf` keeps the header's `commandCount` commands, at most 8, and its `listSize` slots, at most 64, in a
`GeneratedDraws` of [Lesson 93](lesson:93#step-8), Step 8. `MeshOfEach()` is each object's mesh, and `Ranges()` the
five meshes' places in the pool, each a `MeshRange`: 3 × sides vertices after the meshes before.)

**The contract.** `ReadBack` invalidates the draws, returning its error, copies their 400 bytes into a `Draws<64>`, and
gives the header's commands and slots to `ValidateGeneratedDraws` with the CPU's visible objects, each object's mesh
and the five ranges. It logs `the draws read back: N problems`, then each, indented by two spaces, when the list
differs from the last; the tiles show it every frame.

When the CPU may read is a chain of three. A fence says the work has run, not that its writes have reached the CPU
([Lesson 16](lesson:16#step-4), Step 4):

- first a barrier from the generator's writes to the host, `RecordHostReadBarrier`
  ([Lesson 26](lesson:26#step-15), Step 15), after the generator's dispatch
- then the fence, which the framework waits for after `ExecuteIteration` returns ([Lesson 37](lesson:37#step-19),
  Step 19)
- then, at the start of the next frame, `Invalidate` ([Lesson 16](lesson:16#step-13), Step 13) and the read from
  `MappedData()`.

The tiles of frame 1 are frame 0's draws; the report of Step 10 is the same frame's. One waits for the GPU and says
more, the other does not wait.

The tiles: for k from 0 to 7, a tile of 24 by 24 from (20, 72 + 32 k), painted with `vkCmdClearAttachments` inside the
rendering. Tile k is lit (`0xFFC94A`) when there are more than k problems, dark (`0x1F2A38`) otherwise.

@byhand
Q: The list read to the end of its room, 64 slots?
A: The 32 slots after the list hold 0xFFFFFFFF: two more problems, each said once, those slots in no command's range and 0xFFFFFFFF an object in the list that is not visible. Four problems, a third tile lit, 22 of 23 (run a15).
Q: The CPU's visible objects by the centre alone, the shader's by the bounds?
A: The objects the CPU leaves out are in the list: a third tile lit, 22 of 23 (run a23).
Q: No read-back?
A: No tile lit: 22 of 23 (run a14).
Q: No host-read barrier?
A: All five stages pass, 23 of 23 (run a17): no test can see this barrier missing ([Lesson 26](lesson:26#step-15), Step 15). Checked only by reading.
Q: `--mistake late`?
A: 11 problems, the first "command 4: [[instances]] 32 to 39, past the list's 32" (`renders/byhand.out`, Step 17).
Q: Why not read in the frame that writes?
A: The GPU has not run that frame's commands yet when `ExecuteIteration` returns; the framework has waited for the last frame's fence by the start of the next.

**Also required.** The log's wording, `the draws read back: N problems`, is the README's; no check reads the log:
checked only by reading.

**Write** `ReadBack`, the barrier to the host, the call at the start of the frame, and the tiles.

@details Need a reminder? std::vector::assign and std::min
`v.assign(first, last)` replaces a vector's contents with the elements from `first` up to `last`, pointers into an
array among them. `std::min(a, b)` (`<algorithm>`) is the smaller of two values of one type.
@end

@nudge
The GPU wrote `commandCount` and `listSize`. What keeps a wrong number from reading past the 400 bytes?

@nudge
Your list of problems is the same every frame. When should the log hear it?

@mine

@seen Two tiles are lit: "Read back: Lesson 93's check lists a second problem" and "and no third" pass. The log holds the two problems in words, as the trace above has them. The report said which commands; the words say which slot, and which object.

## Step 13 · App B: the app, a device for addresses, and the fireflies {think sim=13}

App B's first form: the class, the option `--seed`, a device on which a shader may read a buffer through its address,
and the 48 fireflies in one buffer. Each frame, for now, is a night of one colour. The first firefly, by numbers:

```
Common::CpuRandom random(110u);
float x = 24.f + 0.25f * static_cast<float>(random.Below(1856u));   // 481.75: firefly 0's x
float y = 24.f + 0.25f * static_cast<float>(random.Below(1856u));   // 447: its y
uint32_t entry = random.Below(4u);                                  // 1: (0.70, 1.00, 0.35), green-yellow
float power = 30.f + 10.f * static_cast<float>(random.Below(8u));   // 30
size_t bytes = sizeof(Fireflies::Firefly);                          // 32: the vec3 at byte 16, then 4 bytes unused
VkDeviceAddress first = 0x10004u;                                   // a buffer's address, 4 past a multiple of 16
VkDeviceAddress at = (first + 15u) / 16u * 16u;                     // 0x10010: the fireflies start 12 bytes in
```

**The contract.** `Setup` runs `"device"`, with `bufferDeviceAddress` and `shaderInt64` required, then
`"fireflies"`: the 48 fireflies of `--seed` (110) by the README's rule. They go in one host-visible buffer of storage
and shader-device-address usage, 15 bytes larger than they are, at its first address that is a multiple of 16, which
the member keeps. Each frame clears the target to night, `0x03050B`, and submits once.

`AddOption` ([Lesson 37](lesson:37#step-17), Step 17) declares `--seed` and writes it into a member before `Setup`.
The device is [Lesson 75](lesson:75#step-8), Step 8's: `bufferDeviceAddress`, a member of
`VkPhysicalDeviceVulkan12Features`, lets a buffer have an address, and `shaderInt64` lets the shader hold one, a 64-bit
number. `Common::CpuRandom` gives the same numbers for the same seed on every machine. `Below(n)` is a whole number
under n, and each call [[moves]] the generator on, so the four calls go in the README's order, x, y, colour, power, for
one firefly before the next. A place is on a quarter-pixel grid. A pixel is shaded at its centre, its whole numbers
plus a half. So a place whose two fractions are both .5 is a pixel's centre: with seed 110, those of fireflies 17, 42
and 47.

`Firefly` is a `glm::vec2` position, a `float` power, a `float` phase (0.37 k), a `glm::vec3` colour and a `float`
unused: 32 bytes, as the shader's `std430` structure. There a `vec3` starts on a multiple of 16
([Lesson 75](lesson:75#step-3), Step 3), and a structure is aligned as the most aligned of its members (the
specification's `std430` rules). So each firefly in the array starts on a multiple of 16 too. Run b20 below reads a
`Firefly` of 28 bytes out of step.

The buffer: `BufferBuilder` ([Lesson 15](lesson:15#step-10), Step 10), `GpuMemory::MemoryUsage::HostVisible`;
`DeviceAddress()` ([Lesson 15](lesson:15#step-18), Step 18) asks the device where it is. The shader will say its
fireflies are aligned to 16, and Vulkan does not promise that of a buffer's address
([Lesson 75](lesson:75#step-9), Step 9). So, as Lesson 75's pool does, the fireflies go at the first multiple of 16 in
the buffer. `Write` ([Lesson 15](lesson:15#step-15), Step 15) puts them at that address less the buffer's, 0 to 15
bytes in. This GPU starts every such buffer on a multiple of 64: the fireflies are always 0 bytes in here.

@byhand
Q: The device made without `bufferDeviceAddress`?
A: As the address is asked for, the layer reports "The bufferDeviceAddress feature must be enabled." (`VUID-vkGetBufferDeviceAddress-bufferDeviceAddress-03324`); from Step 14, at the shader's module, "SPIR-V Capability PhysicalStorageBufferAddresses was declared" without its feature (`VUID-VkShaderModuleCreateInfo-pCode-08740`); stage 4 stops (run b22).
Q: Without `shaderInt64`?
A: From Step 14, "SPIR-V Capability Int64 was declared, but one of the following requirements is required (VkPhysicalDeviceFeatures::shaderInt64)." (`VUID-VkShaderModuleCreateInfo-pCode-08740`), and stage 4 stops (run b23). The layer had switched the feature on for itself ("Warning that validation is adjusting settings: ... Forcing shaderInt64 to VK_TRUE", `renders/log-b23-no-int64-feature.txt`), and still held the app's shader to what the app asked for.
Q: A `Firefly` of 28 bytes, with no unused float?
A: Every firefly after the first is read out of step: 0 of 7 (run b20).
Q: The buffer without shader-device-address usage?
A: Your `DeviceAddress` refuses first and asks Vulkan nothing: `Setup` fails at `fireflies`, "this buffer was made without VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, so it has no device address", exit code 1 (run b21).
Q: The fireflies at the buffer's own address, not rounded (b28), or written at byte 0 while the address is rounded (b29)?
A: Both pass here, 7 of 7: the rounding skips 0 bytes on this GPU. Forced 4 bytes past a multiple of 64 (`renders/offset.out`: the app is told its buffer begins 4 bytes later), b29 reads every firefly from the wrong bytes, 0 of 7. There b28 still passes, read right 4 past a multiple of 16. The layer's GPU-assisted validation sees b28 there (Step 18's Deeper box).

**Write** `main.cpp`, `Fireflies.hpp` and `Fireflies.cpp`: the class `Apps::Fireflies`, its public `Firefly` with a
`static_assert` of 32 bytes, and the two steps.

@details Need a reminder? Integer division that rounds up
For whole numbers, `(a + 15) / 16` divides and drops the remainder after adding 15: it is a divided by 16, rounded up.
Times 16 again, it is the first multiple of 16 at or above a.
@end

@nudge
`DeviceAddress()` returns a `Result`. Where does the address go, and what must happen if there is none?

@nudge
`Write` takes the bytes and an offset into the buffer. What offset puts the fireflies at the rounded address?

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 14 writes.

## Step 14 · The meadow: every firefly's light, read by address {think sim=14}

Two new shaders, `Shaders/meadow.vert` and `Shaders/meadow.frag`, and in the app their pipeline and one draw.

**The maths, whole.** `meadow.vert` is plumbing. One triangle covers the target: corners (0, 0), (2, 0) and (0, 2) of
a unit square, from `gl_VertexIndex` alone (x `(gl_VertexIndex << 1) & 2`, y `gl_VertexIndex & 2`), stretched to clip
space as twice the corner minus 1. The part outside is clipped.

`meadow.frag` lights its pixel. Its place is `gl_FragCoord.xy`, the pixel's centre. The light starts as the night, the
README's `mix` of two colours by the pixel's y over 512. Then for each firefly:

- d is the pixel's place minus the firefly's
- r2 is d . d, the squared distance in pixels
- the pulse is 0.7 + 0.3 sin(phase + 0.35 time), so each one breathes at its own moment
- the firefly adds colour × (power × pulse / r2): bright close by, falling off fast.

The sum can be far above 1 near a firefly; the colour written is light / (1 + light), nearly light itself when it is
small and nearly 1 when it is large.

The fireflies are read through their address: the push block holds it as a `uint64_t`, and a block declared with
`buffer_reference` is a type whose values are addresses. Written like a constructor, `Fireflies(push.fireflies)` makes
the number a [[reference]] ([Lesson 75](lesson:75#step-10), Step 10); stage 3's check looks for that conversion.

Where it goes wrong: a firefly exactly on a pixel's centre makes r2 0, and power / 0 has no finite value. What it is,
the GPU decides. On the course's GPU the light added is infinite; the colour written is infinity over infinity,
which is no number. It is stored as 0: a black pixel in the heart of the light, rgb(0, 0, 0) at each of the
three (`renders/byhand.out`, Step 17).

@figure hot

By numbers, at frame 1, the frame `RunApps` checks (its time is 1):

```
std::array<Fireflies::Firefly, 48> all = MakeFireflies(110u);   // seed 110: the README's 48
glm::vec2 pixel{155.5f, 232.5f};                                // gl_FragCoord.xy of pixel (155, 232): its centre
glm::vec2 d = pixel - all[17].position;                         // (0, 0): firefly 17 sits on that centre
float r2 = glm::dot(d, d);                                      // 0: power x pulse / r2 has no finite value
float pulse = 0.7f + 0.3f * std::sin(all[0].phase + 0.35f * 1.f);  // 0.803: firefly 0 at time 1, the checked frame
glm::vec3 shown = glm::vec3(3.f) / (1.f + glm::vec3(3.f));      // 0.75: a light of 3, brought into 0 to 1
```

(`MakeFireflies(seed)` is Step 13's rule.)

@question 0.25 0
**Near, not on.** Firefly 27 is at (32.5, 87). What is r2 at pixel (32, 86)?
@hint
The pixel's centre is (32.5, 86.5).
@worked
d = (0, -0.5), r2 = 0.25: a large light, and still a number.
@end

@question 0.898 0.001
**Another pulse.** Firefly 1's phase is 0.37. What is its pulse at time 1?
@hint
0.7 + 0.3 sin(0.37 + 0.35).
@worked
sin(0.72) = 0.659: 0.7 + 0.198 = 0.898.
@end

@question 1 0
**The pixel beside.** What is r2 at pixel (156, 232) for firefly 17, at (155.5, 232.5)?
@hint
Its centre is (156.5, 232.5).
@worked
d = (1, 0): 1. Only the pixel whose centre the firefly is on divides by 0.
@end

@question 1312 0
**Where firefly 41 is read.** How many bytes into the fireflies does the shader read firefly 41?
@hint
32 bytes a firefly.
@worked
41 × 32 = 1312.
@end

@question 164 0
**A struct of 28.** If the app's `Firefly` were 28 bytes, how far from where the shader reads it would firefly 41 be?
@hint
4 bytes short for each firefly before it.
@worked
41 × 4 = 164 bytes: the spec's "The forty-second firefly keeps its colour" fails.
@end

**Write** `meadow.vert` and `meadow.frag` as the README gives them:

- version 450
- the GLSL [[extensions]] `GL_EXT_buffer_reference` and `GL_EXT_shader_explicit_arithmetic_types_int64` required
- the structure `Firefly` (a `vec2` position, a `float` power, a `float` phase, a `vec3` colour), declared before the
  block `Fireflies` (`buffer_reference`, `std430`, `buffer_reference_align = 16`, `readonly`, one unsized array of
  `Firefly`)
- the push block, `uint64_t` address, `uint` count, `float` time
- one `vec4` output.

Its edge cases:

- the light starts as the night
- every firefly below the count adds its light
- r2 is not guarded, as in the README's shader (Step 15 finds where it fails, Step 16 fixes it)
- the colour is light / (1 + light), alpha 1.

**The contract.** A step `"meadow"` makes the meadow's pipeline. Inside the rendering, each frame pushes the
fireflies' address, 48 and the frame's index, and draws the one triangle.

@byhand
Q: The push block holding a `Fireflies` reference itself?
A: The shader is right, but has no conversion: "OpConvertUToPtr does not appear in the compiled shader", and stage 3 stops (run b26).
Q: The push range declared for the vertex stage?
A: The layer reports the pipeline, "shader [VK_SHADER_STAGE_FRAGMENT_BIT] is using push constants, but VkPipelineLayout 0x... doesn't set any" for it (`VUID-VkGraphicsPipelineCreateInfo-layout-07987`), and each push; stage 4 stops (run b24).
Q: A count of 47 pushed?
A: The last firefly adds no light and prints no line: firefly 47's marker check fails, 6 of 7 (run b25).
Q: The address pushed one firefly on, plus 32?
A: Firefly 0's light is gone: 6 of 7 (run b27). The forty-eighth read is then the 32 bytes after the fireflies' 1536. Only 15 spare bytes follow them, so part of that read is past the buffer: undefined, and the framework's messenger heard nothing of it here.

**Also required.** `Push` of a `VkDeviceAddress`, a `uint32_t` count and a `float` time, 16 bytes with a
`static_assert`. The pipeline from `GraphicsPipelineBuilder` with the two shaders, the target's colour format, no
culling and a push-constant range for the fragment stage of `sizeof(Push)`. The frame's `SetViewportAndScissor`, and
`vkCmdDraw` of 3 vertices.

**Write** `meadow.vert`, `meadow.frag`, `Push`, the step `"meadow"` and the draw.

@nudge
A reference cannot be `const`. How do you declare the variable that holds `Fireflies(push.fireflies)`?

@nudge
`gl_FragCoord.xy` is already the pixel's centre. What do you add to it?

@mine

@seen Every stage runs. The meadow is there, and the four checks that read its light pass. The three hot pixels are black, and nothing marks them: the three checks of a marker fail, each reading the light where a marker's edge should be.

## Step 15 · The shader says where: printf, and a messenger to hear it {think sim=15}

One line more in `meadow.frag`, and in the app: printf switched on before the instance, a messenger of the app's own,
a callback that keeps what it hears, and `Cleanup`. What the callback is handed, and what it keeps:

```
const char* message = "vkQueueSubmit(): pSubmits[0] DebugPrintf:\nhot pixel (155, 232): firefly 17, r2 = 0.000000";
const char* line = std::strstr(message, "hot pixel (");   // the shader's line: the layer's own words come first
Fireflies::Report r{};
int read = std::sscanf(line, "hot pixel (%d, %d): firefly %u, r2 = %f", &r.x, &r.y, &r.firefly, &r.r2);  // 4
// r: x 155, y 232, firefly 17, r2 0
const char* other = std::strstr("vkCreateInstance(): DebugPrintf logs to the Information message severity", "hot pixel (");  // null
```

(The message is laid out as those of Step 4: the layer's words, a new line, the shader's. `Report` is two `int`, x and
y, a `uint32_t` firefly and a `float` r2, with a defaulted `==`.)

**The contract.** `meadow.frag` prints `hot pixel (%d, %d): firefly %u, r2 = %f` only where the light a firefly adds
has a component that is infinite or not a number. A step `"printf"`, before `"device"`, sets
`VK_KHRONOS_VALIDATION_ENABLES` to `VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT`. A step `"messenger"`, after it,
makes a messenger of the information severity and the validation type whose callback keeps each report in the app.
`Cleanup` destroys it. Each frame starts by logging the reports heard, when they differ from the last frame's, and
moving them to the marked list.

`any(isinf(add)) || any(isnan(add))` is true exactly where the light added is not a finite number, and
`debugPrintfEXT` takes a format like C's (the GLSL [[extension]] `GL_EXT_debug_printf`, enabled). Only there: the
layer's buffer holds 1024 bytes by default (Step 4), and a pixel that is merely bright is not wrong.

The layer decides what it runs as the instance is made, inside `CreateDevice` ([Lesson 37](lesson:37#step-14),
Step 14): so the variable is set in a step before `"device"`, for this process, with {os|`_putenv_s(name, value)`|`setenv(name, value, 1)`, the 1 replacing a value already there}
(`<stdlib.h>`). The layer then warns, in the framework's log, every run: {os|three warnings with layer 1.4.357|two warnings with layer 1.4.370}, shown in
Step 17. They are warnings, not errors, and `RunApps` does not stop for them.

The messenger is made on the same instance with `vkCreateDebugUtilsMessengerEXT`, as [Lesson 10](lesson:10#step-25),
Step 25 made the first. The function is an extension's: it is looked up by name with `vkGetInstanceProcAddr`. It is
there only when the instance has `VK_EXT_debug_utils`, which `Instance().HasExtension` says. With `--validation off`
it has not, and the app warns once and runs on, hearing nothing. The layer calls a plain function pointer,
not a member of an object: the callback is a static member function with Vulkan's calling convention
(`VKAPI_ATTR VkBool32 VKAPI_CALL`), given the app's `this` as the messenger's user data. That pointer must stay valid
as long as the messenger can call ([Lesson 10](lesson:10#step-9), Step 9): it does, since `Run` holds the app until
after `Cleanup`.
The callback returns `VK_FALSE`: a message is a report, not a veto ([Lesson 10](lesson:10#step-24), Step 24). The
framework destroys the instance after `Cleanup` ([Lesson 37](lesson:37#step-21), Step 21), so `Cleanup` destroys the
messenger, with `vkDestroyDebugUtilsMessengerEXT`, looked up the same way.

The lines of a frame reach the callback while the framework waits for that frame. At the start of the next frame the
heard list is exactly the last frame's: the app logs it as `the shader printed: hot pixel (155, 232): firefly 17,
r2 = 0` if it differs from the marked one, moves it there, and clears it.

@byhand
Q: A line for every firefly at every pixel?
A: The layer's buffer filled first: 18 lines reached the app, none of the three hot pixels. No marker: 4 of 7 (run b03; every line it printed is in `renders/log-b03-print-every-pixel.txt`). Which pixels' lines fit, the GPU's order of work decides.
Q: A line wherever r2 is below 1?
A: Again 18 lines, of seven fireflies near a pixel's centre, firefly 27 among them, and none of the three hot ones: a marker at firefly 27, 3 of 7 (run b04).
Q: No step `"printf"`? The variable set after `"device"`?
A: No line, no marker: 4 of 7 (run b01). The same after `"device"`: the instance exists, and the layer has already decided (run b02).
Q: `VK_LAYER_PRINTF_ENABLE` set to `1` instead?
A: Layer 1.4.357's own variable: 7 of 7 (run b08).
Q: The messenger asking for warnings and errors only? For the general type only?
A: No line heard: 4 of 7 (run b10); the same (run b11).
Q: Null for the user data?
A: No line kept: 4 of 7 (run b13).
Q: The callback returning `VK_TRUE`?
A: All five stages pass (run b14): this layer made nothing of it here. The specification asks an application always to return `VK_FALSE` and keeps `VK_TRUE` for layer development (`PFN_vkDebugUtilsMessengerCallbackEXT`; [Lesson 10](lesson:10#step-24), Step 24). Checked only by reading.
Q: The messenger never destroyed?
A: As the instance goes, "VkInstance 0x... has 1 leaked objects that have not been destroyed." (`VUID-vkDestroyInstance-instance-00629`), and stage 4 stops (run b12).
Q: The heard list cleared without being kept?
A: The lines are logged and no marker is drawn: 4 of 7 (run b07).

**Write** the shader's line, `Report`, `Heard`, the two steps, `Cleanup` and the start of the frame.

@details Need a reminder? std::strstr and std::sscanf
`std::strstr(text, word)` (`<cstring>`) points at the first place `word` occurs in `text`, or is null. `std::sscanf`
(`<cstdio>`) reads values out of text with a format like `printf`'s, each into the pointer given, and returns how many
it read.
@end

@nudge
The messenger hears everything the layer says at that severity. How does the callback tell the shader's lines from the
layer's own?

@nudge
The layer reads the variable once. In which step must it be set, and why not later?

@nudge
A messenger is a handle of the instance's. What must happen to it before the instance goes?

@mine

@seen The picture is Step 14's. The log, `Apps/107b/Output/RunApps/Fireflies.log`, now has the shader's three lines: "the shader printed: hot pixel (155, 232): firefly 17, r2 = 0", then (331, 320) for firefly 42 and (231, 476) for firefly 47. Each divided by 0; and the layer's {os|three|two} warnings are above them.

## Step 16 · The markers, and the fix the lines point to {quick sim=16}

A marker round every pixel the frame before reported, and the option `--guard`, the fix. By numbers, for the first
report:

```
Fireflies::Report r{155, 232, 17u, 0.f};                    // a pixel the frame before reported
VkClearRect top{{{r.x - 8, r.y - 8}, {17u, 2u}}, 0u, 1u};    // from (147, 224), 17 x 2: rows 224 and 225
VkClearRect left{{{r.x - 8, r.y - 6}, {2u, 13u}}, 0u, 1u};   // from (147, 226), 2 x 13: rows 226 to 238
VkClearRect bottom{{{r.x - 8, r.y + 7}, {17u, 2u}}, 0u, 1u}; // from (147, 239), 17 x 2: the frame is 17 high
size_t pushed = sizeof(Fireflies::Push);                     // 24: 20 bytes, padded to a multiple of 8
```

**The contract.** After the draw, inside the rendering, each marked report whose pixel is at least 8 from every edge
of the target gets one `vkCmdClearAttachments` of four rectangles in `0xFF2BD6`, the README's. `--guard` pushes a
fourth member, 1, and the shader's r2 is then never below 0.25.

A marker is App A's tiles again: a frame of 17 by 17 pixels, 2 thick, centred on the reported pixel, which leaves the
pixel and the light round it as the shader drew them. The right side is the left's at x + 7. A rectangle outside the
rendering's area is invalid, and a pixel within 8 of the target's edge would give one: such a marker is not drawn. The
three lines said `r2 = 0`: nothing is wrong with the fireflies or the address; the shader must not divide by a distance
of 0. The fix is one `max`, a floor of 0.25 under r2, the squared distance of half a pixel. `Push` gains a `uint32_t`
guard at byte 16; its `VkDeviceAddress` aligns it to 8, so its 20 bytes are padded to 24, and the range stays
`sizeof(Push)`. `RunApps` checks the run with the markers, because finding the pixels is the assignment.

@byhand
Q: The marker a filled patch?
A: "A marker is a frame around the pixel, not a patch over it" reads (151, 228), inside firefly 17's marker, and gets the marker's colour: 6 of 7 (run b06).
Q: The pixel read out of the line with x and y swapped?
A: The three markers are at (232, 155), (320, 331) and (476, 231): 4 of 7 (run b05).
Q: A hot pixel within 8 of an edge?
A: Its marker is not drawn. With seed 110 none is: checked only by reading.
Q: `--guard`?
A: No line from the shader, no marker, and the three pixels as bright as their neighbours (`renders/byhand.out`, Step 17).

**Write** the markers, the option `--guard`, `Push`'s fourth member and the guard in `meadow.frag`.

@mine

@seen Three markers, each round a black pixel in the heart of a firefly. All seven checks pass.

# Run it

## Step 17 · Run it {quick}

```
RunApps.bat 107
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here with the
course's reference framework in place of yours, on the course's GPU with validation layer 1.4.357.

Then run each app the ways `RunApps` does not, from the course's folder, and read the pictures and the logs
(`Apps/107a/Output/Inspector.log`, `Apps/107b/Output/Fireflies.log`):

```
Apps\107a\Build\app.exe --frames 2
Apps\107a\Build\app.exe --frames 2 --mistake late
Apps\107b\Build\app.exe --frames 2 --guard
```

`renders/byhand.out` holds what each gave here. App A with `--mistake count` comes first, then App A's two runs above,
then Step 4's run. Then App B, plain and with `--guard`, each with its three hot pixels' colours, and with
`--validation off`:

@terminal renders/byhand.out

App A with no mistake: every tile of the live report green and no tile lit, so the three checks that expect the bad
count found fail, as they should. With `late`, the generator's ranges each start one count late. The live report
shows command 4 running past the list, and Lesson 93's check lists 11 problems; not one pixel of the field differs
from the run with no mistake. Every draw read exactly the slots its objects were written to, eight slots further on
than they should be: the picture cannot say it, and the commands do. App B plain: the three pixels black,
rgb(0, 0, 0). With `--guard`: no line, no marker, and the three pixels as bright as their neighbours. With
`--validation off`: nothing is heard, and the app says so once and runs on.

Two things here are this GPU's own, and no other GPU was run:

- which hexagon App A's bad count draws twice (the order within a range is the GPU's)
- what a division by 0 gives in App B's shader, so whether its three pixels are black and whether the shader's test
  for a number that is not finite sees them.

@box At work
A GPU-driven renderer keeps a check like App A's in its debug builds, between the pass that writes the commands and
the draw that reads them. It often writes its findings into a buffer the CPU reads a frame later. The report
is read every frame. Printf is switched on once the report has said which command to look at, since a line for every
invocation of a large dispatch is more than anyone reads and the layer's buffer holds.
@end

## Step 18 · Measured: what each mistake looks like {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the reference framework and
validation layer 1.4.357 on the course's GPU. Each mistake is a patch in `renders/variants/`; what each run printed is
in `renders/appvariants.out`. When `RunApps` stops on your app, find what it says there. The build steps' By hand
answers name each run; the table has all of them.

@details Deeper: every run, by lesson
The lesson is the one each mistake belongs to: this lesson's (107), or an older one the apps use.

| Run | Lesson | The change | Where `RunApps` stops | What shows it |
|---|---|---|---|---|
| a01 | 107 | the range's end compared with `<` | stage 5, 21 of 23 | the card's command 2 and the live command 4: range red |
| a02 | 107 | an empty draw's range checked | stage 5, 22 of 23 | the card's command 3: verdict red |
| a41 | 107 | the range never broken | stage 5, 22 of 23 | the card's command 4: range green |
| a03 | 107 | each command compared with its neighbours only | stage 5, 18 of 23 | no overlap reported, on the card or live |
| a07 | 107 | an empty command tested for overlap | stage 5, 21 of 23 | the card's command 5 and the live command 2: verdict red |
| a08 | 107 | the other command of a pair not tested for being empty | stage 5, 22 of 23 | the card's command 6: overlap yellow |
| a09 | 107 | a touch counted as an overlap: `<=` in the overlap test | stage 5, 22 of 23 | the card's command 0: overlap yellow |
| a04 | 107 | the [[ids]] compared with the list's size | stage 5, 21 of 23 | the card's commands 0 and 4: [[ids]] magenta |
| a06 | 107 | the [[ids]] read to the range's end, past the list | stage 5, 22 of 23 | the card's command 4: [[ids]] magenta |
| a42 | 107 | the [[ids]] never broken | stage 5, 22 of 23 | the card's command 6: [[ids]] green |
| a05 | 107 | the verdict never red | stage 5, 21 of 23 | command 1's verdict green, in both reports |
| a10 | 107 | the verdict written only when a rule fails | stage 5, 20 of 23 | three verdicts rgb(0, 0, 0): never written |
| a11 | 107 | the report never written | stage 3 | "OpImageWrite does not appear in the compiled shader" |
| a12 | 107 | the live report's set given the card's buffer | stage 5, 20 of 23 | the live report is a copy of the card's |
| a13 | 107 | the barrier after the generator not reaching the check's stage | stage 4 | a hazard at the check's dispatch |
| a16 | 107 | `--mistake count` does nothing | stage 5, 20 of 23 | the live report all green; no tile lit |
| a18 | 107 | the option `--mistake` never declared | stage 4, exit code 2 | "unknown option --mistake" |
| a14 | 107 | the draws never read back | stage 5, 22 of 23 | no tile lit |
| a15 | 107 | the list read back to the end of its room | stage 5, 22 of 23 | a third tile lit |
| a17 | 107 | no barrier from the generator's writes to the CPU's read | passes, 23 of 23 | none |
| a20 | 85 | the centre alone tested against the window | stage 5, 21 of 23 | object 25 not drawn; a third tile lit |
| a21 | 85 | the centre tested against the window grown by the radius | stage 5, 21 of 23 | object 9 drawn; a third tile lit |
| a22 | 85 | every object kept | stage 5, 18 of 23 | the pentagons drawn, and their command not empty |
| a23 | 85 | the CPU's visible objects from the centre alone, the shader's from the bounds | stage 5, 22 of 23 | a third tile lit |
| a30 | 93 | each range started after its own count too: an inclusive prefix sum | stage 5, 21 of 23 | the live command 4: range red; a third tile lit |
| a31 | 93 | every command written with a first [[instance]] of 0 | stage 5, 19 of 23 | the edge object, the hexagon and the triangle; a third tile lit |
| a33 | 93 | every mesh's objects placed from slot 0 | stage 5, 20 of 23 | the edge object and the hexagon; a third tile lit |
| a32 | 93 | no `barrier()` between counting and the prefix sum | stage 5, 19 of 23 | the edge object, the hexagon and the live overlap; a third tile lit |
| a35 | 93 | the header never given the list's size | stage 5, 21 of 23 | the live command 4: range red; a third tile lit |
| a39 | 93 | the [[instance]]'s number taken as the object, the list not read | stage 5, 19 of 23 | objects 0 to 31 drawn, the top half of the grid |
| a43 | 93 | the draw's commands read from the buffer's first byte, the header | stage 5, 22 of 23 | a shape over the water under object 20 |
| a34 | 93 | the barrier after the generator not reaching the vertex shader | stage 4 | a hazard at the draw |
| a36 | 93 | the device made without `multiDrawIndirect` | stage 4 | a validation error at the draw |
| a37 | 93 | the device made without `drawIndirectFirstInstance` | passes, 23 of 23 | none |
| a38 | 93 | the draws' buffer made without indirect-buffer usage | stage 4 | a validation error at the draw |
| a40 | 93 | the device not asked for a queue family that can dispatch | passes, 23 of 23 | none |
| b01 | 107 | the layer's debug printf never switched on | stage 5, 4 of 7 | no marker |
| b02 | 107 | switched on after the device, and its instance, are made | stage 5, 4 of 7 | no marker |
| b08 | 107 | layer 1.4.357's own variable set instead, `VK_LAYER_PRINTF_ENABLE` | passes, 7 of 7 | none |
| b03 | 107 | a line printed for every firefly at every pixel | stage 5, 4 of 7 | no marker: 18 lines heard, none of a hot pixel |
| b04 | 107 | a line printed wherever the squared distance is below 1 | stage 5, 3 of 7 | a marker at firefly 27, none at the hot pixels |
| b05 | 107 | the pixel read out of the line with x and y swapped | stage 5, 4 of 7 | three markers, each in the wrong place |
| b06 | 107 | the marker a filled patch, not a frame | stage 5, 6 of 7 | the meadow inside the marker gone |
| b07 | 107 | the reports thrown away before they are kept for the frame | stage 5, 4 of 7 | no marker |
| b10 | 10 | the app's messenger asking for warnings and errors only | stage 5, 4 of 7 | no marker |
| b11 | 10 | the app's messenger asking for the general type, not validation | stage 5, 4 of 7 | no marker |
| b13 | 10 | the messenger made without the app as its user data | stage 5, 4 of 7 | no marker |
| b12 | 10 | the app's messenger never destroyed | stage 4 | "1 leaked objects" as the instance goes |
| b14 | 10 | the callback returning `VK_TRUE` | passes, 7 of 7 | none |
| b20 | 75 | the app's firefly 28 bytes, the shader's 32 | stage 5, 0 of 7 | every check of the picture |
| b21 | 75 | the buffer made without shader-device-address usage | stage 4 | `Setup` fails at `fireflies` |
| b22 | 75 | the device made without `bufferDeviceAddress` | stage 4 | validation errors as the address is asked for and at the shader's module |
| b23 | 75 | the device made without `shaderInt64` | stage 4 | a validation error at the shader's module |
| b24 | 75 | the push-constant range declared for the vertex stage | stage 4 | validation errors at the pipeline and the push |
| b25 | 75 | a count of 47 pushed | stage 5, 6 of 7 | firefly 47's marker |
| b26 | 75 | the push block holding the reference itself: no conversion | stage 3 | "OpConvertUToPtr does not appear in the compiled shader" |
| b27 | 75 | the address pushed one firefly on | stage 5, 6 of 7 | the first firefly's light |
| b28 | 75 | the fireflies at the buffer's own address, not rounded up to a multiple of 16 | passes, 7 of 7 | none |
| b29 | 75 | the fireflies written at the buffer's byte 0, the address the rounded one | passes, 7 of 7 | none |

Every check of both apps fails for at least one mistake aimed at it. Every older lesson has mistakes that are caught:
by a check of the picture, at stage 3, or at stage 4. Seven changes pass, each for a reason said where the code is
written. Runs a17 and b14 are checked only by reading; a40, a37, b08, b28 and b29 pass because of what this GPU and
this layer are.

Two of them are seen by the layer's GPU-assisted validation, a tool that adds checks to the work the GPU itself runs,
which `RunApps` does not switch on. Switched on by hand with `VK_LAYER_GPUAV_ENABLE=1` (everything it printed is in
`renders/gpuav.out`), it reports a37's commands, each whose first [[instance]] is not 0, in each of the
two frames, through the framework's messenger. The run ends with exit code 1 though the picture passes{os||. These runs
were made on an AMD Radeon RX 9070 XT with Mesa's RADV driver, because on Linux the program crashes when GPU-assisted
validation runs on lavapipe}:

@terminal renders/gpuav.out 1-17

And with App B's address forced 4 bytes past a multiple of 64, as `renders/offset.out` forces it, it sees b28's loads,
4 past a multiple of 16 where the shader says 16. It reports `VUID-RuntimeSpirv-PhysicalStorageBuffer64-06315`, at the
line of `meadow.frag` that reads a firefly. The layer reports one message at most 10 times by default (its
`duplicate_message_limit`), so the count of 10 is capped. With the fireflies rounded, it reports nothing:

@terminal renders/gpuav.out 26-41
@end

# Where this shows up next

- [Lesson 108](lesson:108) is device lost, device fault and debug labels: names and labels that the layer's messages
  then show, and the GPU's own account of a fault. Its warm-up, fixit 107a, returns to Step 8's overlap test.
- [Lesson 109](lesson:109) is the validation layer's other tools. It writes into your framework what App B did by
  hand. `RequestLayerTools` sets the layer's environment variable for a plan of tools; `LayerListener` is a messenger
  that hands on each message's ID with its text.
- [Lesson 111](lesson:111) sorts and batches after culling.
- [Lesson 112](lesson:112) is verifying GPU-driven results: the list a culling pass wrote, checked against a
  reference you trust.
