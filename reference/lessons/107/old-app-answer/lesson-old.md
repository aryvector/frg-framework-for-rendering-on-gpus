lesson: 107
title: Debugging work the CPU never issued
emoji: 🔍
kind: Shader
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then two steps and a run.

# Warm-up

One fixit from Lesson 106, about ten minutes. A colleague's range merge never copies the last record after a merged gap.
Before you open a hint, say where a range that holds record 3 must end once record 5 joins it.

@fixit 106a

# Before you start

@outcome
A check that runs on the GPU over draw commands the GPU generated, and reports what is wrong with each one in a small
image: one column a command, one row a rule. Measured first, on the course's GPU: the check over eight commands a
culling pass left, against the same rules worked out on the CPU; the check with each of six mistakes; and the
validation layer's debug printf over the same commands. Then you write the app, `main.cpp`, and the check, `shader.comp`.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then two steps and a run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Commands no one on the CPU saw {background}

Lesson 93's culling pass wrote its draws on the GPU; the CPU recorded one indirect draw and never saw the commands.
When the picture is wrong, nothing on the CPU knows which command did it. A check of the commands where they are, in a
compute pass between the pass that writes them and the draw that reads them, can: three rules, worked out by one
invocation for each pixel of a small image, a column for each command and a row for its verdict and for each rule, and
the answer written where a person can read it.

- **The range** lies inside the [[instance]] list: `firstInstance + instanceCount` at most the list's size. An empty draw
  reads nothing, wherever it starts.
- **No overlap**: no slot of the list is drawn by two commands, any two of them. Two ranges that only touch, one ending
  where the next starts, share none; an empty draw draws no slot, so it shares none, wherever it starts.
- **The [[ids]]** in the range, read only inside the list, are below the object count.

@figure ranges

## Step 2 · Measured: the check, against the CPU {background}

`draws.bin` as a culling pass left it: eight commands, a list of 20 in a buffer with room for 24, and 64 objects. The four
slots after the list hold 0xFFFFFFFF, which names no object: what the buffer was filled with before the pass wrote its
20. The check in a compute pass writing an 8 by 4 report, and the same rules worked out on the CPU
(`renders/measure107.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`):

@terminal renders/make.out 1-12

The report and the CPU agree on all 32 pixels. Five commands fail: 1 and 7 share slots 5 and 6, 2 and 4 share 18 and 19,
4 runs past the list, and 6 names object 70. Three commands are traps for a checker too eager: 2 ends exactly at the
list's end; 3 is empty, starting past it; and 5 is empty, starting at slot 10, inside command 6's range.

## Step 3 · Measured: six mistakes {background}

The check changed one way at a time:

@terminal renders/make.out 13-42

@figure report

Each mistake is a few pixels: with `<` for `<=`, command 2's range is a false alarm; with an empty draw's range checked,
command 3 is; with each command compared only with its neighbours, both overlaps go unreported, since neither is between
neighbours; with the [[ids]] compared with the list's size, 20, four commands are flagged, three of them wrongly. With an
empty draw tested for overlap like any other, commands 5 and 6 are flagged: an empty range that starts inside another
passes "each starts before the other ends", and draws no slot. With the [[ids]] read to the range's end, command 4's are
flagged: its last two slots are past the list, in the room that holds 0xFFFFFFFF. A check of the checker against rules
worked out another way is what shows any of these.

## Step 4 · Measured: debug printf {background}

The same check with `debugPrintfEXT` for each failing command, the validation layer's debug printf switched on with
`VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT`, its messages taken at the `INFO` severity:

@terminal renders/make.out 43-48

One line a failing command, delivered by the layer at the submit that ran it. The report says at a glance which
commands fail and how; printf says the values the shader had, which is what to look at once the report has said where.
The layer's printf needs its extension, `VK_EXT_validation_features`, which the layer itself offers: the engine's
`InstanceBuilder` asks only for the extensions the loader lists, so the app of this lesson writes the report and leaves
printf to this measurement.

## Step 5 · What the app does, and its mistakes {background}

Lesson 103's app, with `draws.bin` in the storage buffer at binding 1 and an 8 by 4 RGBA8 image at binding 0, cleared to
red as Lesson 103's is: one group of 8 by 8 invocations, those outside the report returning at once. Stage 5 of `RunApps`
checks twelve pixels of the report, each named in `expected.spec` by what it shows: the defects found, the traps and the
correct commands not flagged, both commands of an overlap, and both verdicts; the table below says which mistake fails
which. Stage 3 checks that the shader writes with `imageStore`. The
finished app changed one way at a time, through `RunApps` with the reference engine (`renders/variants.py`, which needs
the maintainer's reference app, and `renders/variants.out`):

| The change | Where `RunApps` stops | What it shows |
|---|---|---|
| none | passes, 12 of 12 | |
| the range's end compared with `<` | stage 5, 11 of 12 | command 2's range red |
| an empty draw's range checked | stage 5, 11 of 12 | command 3's verdict red |
| each command compared with its neighbours only | stage 5, 9 of 12 | commands 7 and 1 not yellow, command 1's verdict green |
| the [[ids]] compared with the list's size | stage 5, 10 of 12 | command 0's and command 4's [[ids]] magenta |
| the verdict never red | stage 5, 11 of 12 | command 1's verdict green |
| the [[ids]] read to the range's end, past the list | stage 5, 11 of 12 | command 4's [[ids]] magenta |
| an empty command tested for overlap | stage 5, 11 of 12 | command 5's verdict red |
| the other command not tested for being empty | stage 5, 11 of 12 | command 6's overlap yellow |
| both: an empty draw's overlap tested | stage 5, 10 of 12 | both of the last two |
| a touch counted as overlap: `<=` in the overlap test | stage 5, 11 of 12 | command 0's overlap yellow |
| the verdict written only when a rule fails | stage 5, 10 of 12 | commands 3 and 5's verdicts rgb(255, 0, 0), the clear's red |
| no clear | passes, 12 of 12 | |
| no clear, and the verdict written only when a rule fails | stage 5, 10 of 12 | the same two verdicts rgb(0, 0, 0) |
| the image without transfer-destination usage | stage 4 | `VUID-vkCmdClearColorImage-image-00002` and `VUID-VkImageMemoryBarrier2-oldLayout-01213` |
| no return for the invocations outside the report | passes, 12 of 12 | |
| `draws.bin` without the room after the list, 224 bytes | passes, 12 of 12 | |
| the [[ids]] read to the range's end, `draws.bin` without the room | passes, 12 of 12, in each of five runs | |
| the size check of `draws.bin` left out | passes, 12 of 12 | |

Three things in `draws.bin` are there for the checks, and the last rows show one of them. The room after the list: without
it, command 4's last two slots are past the 224 bytes of the buffer, what a read there returns is undefined without the
robustness features (Lesson 78), and on the course's GPU the read changed no checked pixel, in five runs of five. With the
room, the read is of 0xFFFFFFFF, and command 4's [[ids]] show it. Command 5, empty inside command 6's range, is what shows
an empty draw tested for overlap; command 3, empty past the list, an empty draw's range checked.

Three other changes pass, and none is a mistake of the check. No clear: the shader writes every pixel of the report, so the
clear changes nothing; it is there for a pixel the shader forgets, which then shows the clear's red, and not cleared,
shows what a new image held on this GPU, 0, black (as Lesson 56, Step 9 said, a layout of `UNDEFINED` promises nothing
about the contents). Both fail the checks, since no check expects either colour. No return: a write outside the image
"has no effect" (the specification, "Texel Output Operations"), so the return saves the 32 invocations past the report
their work and changes no pixel. And the size check of `draws.bin`: the given file is long enough, so it never fires.
Every other change fails something.

# Part 2 · Where the code goes

## Step 6 · Two files of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `apps/lesson107/main.cpp` (new) | Lesson 103's app, the commands, the report | 7 |
| `apps/lesson107/shader.comp` (new) | the check | 8 |

Given: `README.md` (the assignment), `expected.spec` (the checks), `draws.bin` and `apps/common/WritePng.hpp`. Run
`RunApps.bat 107` (Linux: `./RunApps.sh 107`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · The app {think}

@job
`main.cpp`, new, from your Lesson 103 app: `draws.bin` read whole into a storage buffer, an 8 by 4 storage image cleared to
red, the check run over the image with one invocation a pixel, and the report read back and written to `--out`. Its
result is the report in that file and exit code 0; anything that fails is logged, saying what failed, and ends the
program with another code, a `draws.bin` shorter than its own header says among them. Until there is a shader `RunApps`
stops before it runs the app (Step 8 writes it), so for now it only has to build. `main.cpp` includes the engine headers
whose names it uses (`<Module/X.hpp>`, Lesson 05, Step 7), `../common/WritePng.hpp`, and the standard headers it uses,
since an app has no `Pch.hpp`.

@idea
Lesson 103's app already has all of it but the input and the sizes: a storage image cleared to red, a buffer the shader
reads, a dispatch over the image, a read-back. What changes is the buffer. Lesson 103 knew how many floats its triangles
were before it read them; here the buffer is whatever the culling pass left, so its size is the file's, and the shader's
list is a runtime array as long as the buffer holds. The one number the app checks before it hands the file to the GPU
is the list's length in the header: a file shorter than that would have the shader read past the buffer. The clear stays
as Lesson 103 has it: red, (255, 0, 0), is a colour the check never writes, so a pixel it forgets shows (Step 5).

@rules
== From your Lesson 103 app
your Lesson 103 app, renamed: the log category `Lesson107`, the program `lesson107`, the title "Debugging work the CPU never issued", the application name `lesson107`; the option `out` described as "Where to write the report", its default `report.png` | the log and `--help` then say which lesson's app this is, and what the picture is.
taken out: the triangles, their file and their buffer; the extension's log line, and what only it needed | this app reads `draws.bin` instead, and whether the rasterizer could cover conservatively has nothing to do with draw commands.
kept: the option `out` and the exit codes; the instance with the validation layer on; a device that need not present; the command pool for the graphics queue's family; `Take` and `Fail`; files read from the app's own folder; the group size read from the shader's SPIR-V, and `ValidateDispatch`; the pipeline's [[layout]] with the set's; the transitions, the copy, the host-read barrier and `Invalidate` | Lesson 103, Step 7: the same five stages judge it. Stage 4 fails on an exit code other than 0 and on any "Validation Error" in the app's output. The pool: `ImmediateSubmit` submits to the graphics queue (`VUID-vkQueueSubmit2-commandBuffer-03878`); this GPU has one queue family (Lesson 56, Step 8), so that is checked only by reading it.
the report: 8 wide, `W`, and 4 high, `H`, two sizes where Lesson 103 had one | a column a command, a row for the verdict and one for each rule. Stage 5 compares the picture's size with the spec's, 8 by 4, before it reads a pixel (Lesson 57, Step 9).
== draws.bin
`draws.bin`, from the app's folder, read whole in binary, however long it is | the buffer is whatever the culling pass wrote: the header, the eight commands, the list and the room after it (Step 2). The shader's `instances[]` is a runtime array, as long as the buffer it is bound to: the file's size sets it, not a struct's.
`listSize`: the header's second `uint32_t`, at byte 4, read only from a file of at least 144 bytes; a file shorter than 144 + 4 × `listSize` bytes, worked out in `size_t`, is refused, "draws.bin is shorter than its header, commands and instance list" | 144 is the header's 16 bytes and the eight commands' 128. The shader reads the header, the commands and `listSize` [[ids]]: a shorter file would leave it reading past the buffer. Measured: left out, all twelve checks still pass (`renders/variants.out`, lines 396 to 405), since the given file is long enough: no check can see it.
the draw buffer: the file's size, storage-buffer usage, host-visible, the bytes copied in through its mapping; "Creating the draw buffer" | the shader declares a `buffer` block of any length, so storage, not uniform, as Lesson 103's triangle buffer.
== The report and the set
the image: 8 by 4, `VK_FORMAT_R8G8B8A8_UNORM`, storage, transfer-source and transfer-destination usages; "Creating the report"; the read-back buffer 8 × 4 × 4 bytes | the shader's `rgba8` is this format, the copy reads it, and the clear writes it. Measured: without the transfer destination, stage 4 stops on `VUID-vkCmdClearColorImage-image-00002` and `VUID-VkImageMemoryBarrier2-oldLayout-01213` (`renders/variants.out`, lines 294 to 304).
set 0: binding 0 a storage image, binding 1 a storage buffer, both for the compute stage; written with the image's view, no sampler, `GENERAL`, and the whole draw buffer | the shader's two declarations (Step 8), the contract the README gives. The whole buffer, the list's room included: the shader's array is as long as the range written.
the groups: `DispatchFor` of 8 × 4 × 1 for the shader's 8 by 8, which is one group | the 32 invocations of the group past the report return at once (Step 8).
== The commands
in one `ImmediateSubmit`, "Running the check failed" on failure: Lesson 103's clear to red, (1, 0, 0, 1), with its transitions; the pipeline and the set bound at the compute bind point, the dispatch; the image to `TRANSFER_SRC_OPTIMAL`, copied into the read-back buffer, the host-read barrier; then `Invalidate`, "Reading the report back failed", and `frgapp::WritePng` of the 8 by 4 report to `--out`, "Could not write the report" | Lesson 103's, in its order. Red: measured, a shader that wrote the verdict only when a rule failed left (3, 0) and (5, 0) at rgb(255, 0, 0), 10 of 12 (lines 226 to 254). Not cleared, the same shader left them at rgb(0, 0, 0) and failed the same two (lines 265 to 293); with a shader that writes every pixel, no clear passed all twelve (lines 255 to 264). So here the clear may go, with its transfer-destination usage; Lesson 111, which copies this app, keeps it.

@checks `RunApps` stops at stage 3 after this step: there is no shader yet. The app first runs at Step 8.

@hint
`std::istreambuf_iterator<char>` (Lesson 21) reads a whole stream into a `std::vector<char>`, and `std::memcpy` takes the
`uint32_t` at byte 4 out of it. `BufferBuilder` (Lesson 15) and `MappedData` (Lesson 15, Step 15), as for Lesson 103's
triangles; `DispatchFor` (Lesson 55, Step 9). The trap: read `listSize` only once you know the file holds the header, and
work out 144 + 4 × `listSize` in `size_t`, since in `uint32_t` it wraps round for a `listSize` above about 2^30.

@pseudo
from your Lesson 103 app: rename to Lesson107 / "lesson107",
    Arguments("lesson107", "Debugging work the CPU never issued"),
    out: "Where to write the report", default "report.png", 'o'
    W = 8, H = 4 in place of N
    take out the triangles and the extension's log line
read folder / "draws.bin" whole, in binary, into a vector of char
listSize = 0; if the file holds at least 144 bytes:
    listSize = the uint32_t at byte 4
if the file is shorter than 144 + 4 * listSize bytes (in size_t):
Fail("draws.bin is shorter than its header, commands and instance list")
after the device and the pool:
drawBuffer = BufferBuilder: the file's size, STORAGE_BUFFER,
    HostVisible; "Creating the draw buffer"; copy the bytes in
image: W x H, R8G8B8A8_UNORM, STORAGE | TRANSFER_SRC | TRANSFER_DST;
    "Creating the report"
readback: W * H * 4 bytes, TRANSFER_DST, HostCached
the set layout, the allocator and the writes as Lesson 103's,
    binding 1 the draw buffer, 0, VK_WHOLE_SIZE
pipeline as Lesson 103's; groups = DispatchFor({W, H, 1}, local)

ImmediateSubmit, recording: Lesson 103's clear to red, then bind,
    dispatch, GENERAL -> TRANSFER_SRC_OPTIMAL, the copy of W x H,
    RecordHostReadBarrier
on failure: Fail("Running the check failed")
Invalidate: Fail("Reading the report back failed")
WritePng(out, the W * H * 4 bytes, W, H):
    Fail("Could not write the report"); return 0

@mine

@seen The shader is not there yet: stage 3 says so.

## Step 8 · The check {think}

@job
`shader.comp`, new, beside `main.cpp`: one invocation for each pixel of the 8 by 4 report. The pixel's column is a command
of `draws.bin`, its row the verdict (row 0) or one of Step 1's three rules (rows 1 to 3: the range, the overlap, the
[[ids]]). Each invocation works out its command's three rules and writes its pixel: the rule's colour where that rule is
broken, green where it holds, and in row 0 red where any of the three is broken. Its two inputs are the README's two
declarations, the contract with Step 7's set, so they are given: `layout(set = 0, binding = 0, rgba8) uniform writeonly
image2D report;` and `layout(std430, set = 0, binding = 1) readonly buffer Draws { uint commandCount; uint listSize;
uint objectCount; uint pad; uvec4 cmd[8]; uint instances[]; };`. Each `cmd` is vertexCount, instanceCount, firstVertex and
firstInstance, its `.x`, `.y`, `.z` and `.w`.

@idea
A range of slots is half-open: it starts at `firstInstance` and ends at `firstInstance + instanceCount`, the slot after its
last. With ends like that each rule is one comparison: a range is inside a list of `listSize` slots when its end is at
most `listSize`, and two ranges share a slot when each starts before the other ends. The empty range is the trap: it
draws nothing, so it is inside any list and shares no slot, but the comparisons, asked anyway, can say otherwise (the
figure's third row). The [[ids]] rule is the one that reads the list, so it is the one that must stay inside it: the
range of a broken command may run on past it (the fourth row). Every pixel of a column works out the same three rules,
so a column agrees with itself.

@figure overlap

@rules
== The shader's frame
the file `shader.comp`, beside `main.cpp`, `#version 450`; the group 8 by 8 | stage 3 checks `shader.comp`, and the app loads it by that name and reads its group size (Step 7): one group covers the report.
the two declarations of the job | Step 7's set. `std430` puts the four header words at bytes 0 to 15, each `uvec4` 16 bytes after the one before from byte 16, and `instances[]` from byte 144, as `draws.bin` holds them.
the pixel: the global invocation [[id]]'s x and y; outside 8 by 4, return without writing; the command, `c`, is the pixel's x | rows 4 to 7 of the group have no pixel. Measured: without the return all twelve checks still pass (`renders/variants.out`, lines 305 to 314), since a write outside the image "has no effect" (Step 5): the return saves the work, and no check can see it.
== The three rules
the range: an empty command, `instanceCount` 0, keeps it; any other keeps it when `firstInstance + instanceCount` is at most `listSize` | an empty draw reads nothing, wherever it starts (Step 1), and the end is the slot after the last, so an end equal to the list's size is inside. Measured: with `<`, command 2's range red; with an empty draw's range checked, command 3's verdict red; each 11 of 12 (Step 5).
the overlap: an empty command keeps it; any other breaks it when another command, not itself and not empty, shares a slot with it, each one's `firstInstance` below the other's end; every other command of the `commandCount`, not only the neighbours | an empty range that starts inside another passes "each starts before the other ends" and draws no slot (the figure), so both commands of a pair are tested for being empty. Below, not at most: a range's end is the slot after its last, so a range that starts there only touches it; measured with `<=`, command 0, which touches command 1, flagged, 11 of 12. Measured: the command's own emptiness not tested, command 5's verdict red; the other's not tested, command 6's overlap yellow; each 11 of 12. Neighbours only: both overlaps unreported, 9 of 12 (Step 5).
the [[ids]]: for each slot from `firstInstance` up to the smaller of the range's end and `listSize`, broken when the [[id]] there is at least `objectCount` | an [[id]] names an object when it is below the object count, 64, not the list's size, 20: against 20, 10 of 12, command 0's and command 4's [[ids]] magenta. Only inside the list: the slots after it are room, 0xFFFFFFFF, and reading them flagged command 4, 11 of 12 (Step 5). In a buffer with no room after the list the same read is past the buffer, and what it returns is undefined without the robustness features (Lesson 78, Step 2): on this GPU it passed, so only the room lets a check see it.
== The pixel
the colours: fine (0, 0.8, 0, 1), range (0.9, 0, 0, 1), overlap (0.9, 0.8, 0, 1), [[ids]] (0.8, 0, 0.8, 1) | the README's colours: the checks expect rgb(0, 204, 0), rgb(230, 0, 0), rgb(230, 204, 0) and rgb(204, 0, 204), each within 3.
row 0: the range's red when any of the three rules is broken; row 1: the range's red when the range is broken; row 2: the overlap's yellow when the overlap is; row 3: the [[ids]]' magenta when they are; fine otherwise | the verdict is what a person reads first. Measured: a verdict never red, command 1's green, 11 of 12 (Step 5).
one `imageStore` for every pixel of the report | the image is cleared to red, (255, 0, 0), which no check expects: a pixel not written shows (Step 7). Stage 3's one check, "The report is written with imageStore", looks for `OpImageWrite`.

@checks Stage 3 reads only the shader; with it, the app runs and all twelve of the picture's checks pass.

@hint
`gl_GlobalInvocationID.xy` is a `uvec2`: compare it with `8u` and `4u`. A function for each rule, taking the command's
index and returning a `bool`, keeps `main` short; GLSL's `min` of two `uint`s gives the slot the [[ids]] loop stops at.
`imageStore` takes an `ivec2`. The trap is the empty command: test its `instanceCount` for 0 in the range rule, and for
both commands of a pair in the overlap rule.

@pseudo
#version 450
the group: local size x 8, y 8
the two declarations of the job
the colours: fine (0, 0.8, 0, 1), range (0.9, 0, 0, 1),
    overlap (0.9, 0.8, 0, 1), ids (0.8, 0, 0.8, 1)

RangeOk(c):
    if cmd[c].y is 0: return true
    return cmd[c].w + cmd[c].y <= listSize

OverlapOk(c):
    if cmd[c].y is 0: return true
    for o from 0 while o < commandCount:
        if o is not c and cmd[o].y is not 0
           and cmd[c].w < cmd[o].w + cmd[o].y
           and cmd[o].w < cmd[c].w + cmd[c].y: return false
    return true

IdsOk(c):
    end = min(cmd[c].w + cmd[c].y, listSize)
    for i from cmd[c].w while i < end:
        if instances[i] >= objectCount: return false
    return true

main:
    p = the global invocation id's x and y
    if p.x >= 8 or p.y >= 4: return
    c = p.x; range, overlap, ids = RangeOk(c), OverlapOk(c), IdsOk(c)
    colour = fine
    if row 0 and not (range and overlap and ids): colour = range's red
    if row 1 and not range: colour = range's red
    if row 2 and not overlap: colour = overlap's yellow
    if row 3 and not ids: colour = ids' magenta
    imageStore(report, ivec2(p), colour)

@mine

@seen

# Run it

## Step 9 · Run it {quick}

```
RunApps.bat 107           # Linux: ./RunApps.sh 107
```

**Done when** all five stages pass. `RunApps` was run here on Linux, with the course's GPU: the reference app passed all
five stages, 12 of 12 (11 November). `RunApps.bat` was run on Windows, with an AMD Radeon RX 9070 XT, on 10 November, and
passed; that run predates the change of 11 November to the include lines, the clear to red, `draws.bin` (command 5 and the
room after the list) and the three checks added, so it has not been repeated on Windows.

@box At work
A GPU-driven renderer keeps a check like this in its debug builds, between the pass that writes the commands and the
draw that reads them, often writing its findings into a buffer the CPU reads a frame later. The report is read every
frame; printf is switched on when the report has said which command to look at, since a line for every invocation of a
large dispatch is more than anyone reads.
@end

# Where this shows up next

- [Lesson 108](lesson:108) is device lost, device fault and debug labels. Its warm-up, fixit 107a, returns to Step 8's
  overlap test.
- [Lesson 109](lesson:109) turns the layer's debug printf on through its environment variable, which needs no extension,
  and reads what each tool says: what Step 4 could not ask the engine for.
- [Lesson 111](lesson:111) copies this lesson's app; of this lesson's rules it checks the third, every [[id]] below the
  object count, on an order the GPU sorted (its commands keep the other two by the way they are made).
