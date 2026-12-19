# Example sheet: the fourth shape in excerpts (replaces WIN5-BRIEF "Read first" items 2 and 3)

Every excerpt names its file and lines: open the original only when you need more. `[...]` marks a cut. L01 = reference/lessons/01/, L70 =
reference/lessons/70/.

## 1. The eight rules (maintainer/RULES.md:24-45)

1. Explain once: every new word defined, every "why" given, once, where needed. Never say a thing twice.
2. Open the box before building: what it is for (a real use), where it sits (a small map), then one unit followed
   through with numbers (one handle, one pixel, one word). Each part short.
3. One new word at a time: its own sentence and a tiny example before the next new word. Never assume a word.
4. Lean only on what was taught. An earlier lesson's thing: 3-4 sentences of re-explanation, its snippet shown again.
   A later lesson's thing: the minimum from zero plus one line saying where the full story is. C++ tools get a closed
   "Need a reminder?" box of 3-4 lines.
5. Show before telling: picture, table, trace or real bytes first, sentences after.
6. One step, one idea; idea steps and build steps alternate. Code with nothing to work out: two lines, no table, no
   questions.
7. Never dictate the code (no "What to write", no pseudocode, no "The rules"). A build step: intro (what it is for);
   trace (calling code, a comment per line giving the state after it, seen from outside, nothing unexplained, no bare
   test macros); contract in two lines; further cases; "By hand" (Q/A, each answer held); requirements with no visible
   result, one line each; "When you are stuck" (nudges, then my code, each behind press-and-hold); "What you see now".
   Every edge case a test checks is in a trace, a further case or a By-hand question.
8. True details not needed to write the code go in a closed "Deeper" box.
Shader lessons keep "Work it out"; rules 1, 3, 4, 8 apply to them.

## 2. One build step, before and after (Lesson 01, Step 5)

BEFORE, third shape (L01/lesson.md.preD:167-233). Every directive here is now refused by lesson.py:

```
## Step 5 · The owning constructor and the destructor {quick} `explicit UniqueHandle(HandleT handle, DeleterT deleter) noexcept;   ~UniqueHandle() noexcept;`

@job
The owning constructor, `UniqueHandle(HandleT handle, DeleterT deleter)`, is the moment ownership passes from Vulkan to
you: [... 6 lines ...]
@idea
1. **The constructor stores, and only stores.** [... 5 numbered stations, 18 lines ...]
@plan
1. In `UniqueHandle.hpp`, below the marker line, define the owning constructor in Step 4's shape: [... 4 items ...]
@rules
the constructor keeps the handle and the deleter it is given | the header's "What must hold": [... 4 long lines ...]
@checks
@hint
[...]
@pseudo
destructor, noexcept:
    if handle_ != HandleT{}: call deleter_(handle_)
[... @mine, @seen ...]
```

AFTER, fourth shape (L01/lesson.md:215-278). Intro, new word, trace, contract, further cases, By hand, Also required,
Write, reminders, nudges, mine, seen:

```
## Step 5 · The owning constructor and the destructor {quick sim=5} `explicit UniqueHandle(HandleT handle, DeleterT deleter) noexcept;   ~UniqueHandle() noexcept;`

The constructor is the moment a raw handle gets an owner. The destructor is the moment that owner ends and takes the
handle with it.

One new thing: the **empty value**, written `HandleT{}`. It means "no handle" for whatever type fills the blank: `0` for
the tests' `int`, `VK_NULL_HANDLE` for a Vulkan handle. [...]

    int count = 0;
    CountingDeleter counting{&count};   // each call of counting adds 1 to count
    {
        Handle h{42, counting};         // h: [handle 42, deleter counting]     count 0
    }                                   // h's scope ends: counting(42)         count 1

**The contract.** The constructor keeps the handle and the deleter, and destroys nothing. The destructor calls the
deleter with the handle, once, and only if a handle is held.

Two more cases:

| The wrapper | Count while it lives | Count after its scope ends | Why |
|---|---|---|---|
| `Handle h;` | 0 | 0 | empty from the start: nothing to destroy |
| `Handle h{0, counting};` | 0 | 0 | 0 is the empty value. A working deleter with nothing to destroy must not be called |

@byhand
Q: `{ Handle a{3, counting}; Handle b{4, counting}; }` Both use the same `counting`. What is `count` afterwards?
A: 2. Each wrapper destroys its own handle, once.
Q: Suppose the destructor calls the deleter without asking anything first. Which row of the table gives the wrong count?
A: The second: 1 where it should be 0. [...]

**Also required.** Step 4's rules: `noexcept` again on both definitions, and no `explicit`.

**Write** the owning constructor and the destructor.

@details Need a reminder? The member initialiser list
Step 1's `LogFile(const char* path) : f_(std::fopen(path, "w")) {}` has one. The part after the colon gives each member
its value before the body runs, so the body can be empty.
@end

@nudge
The class has two members, declared at its bottom. After the constructor, what should each one hold?

@nudge
Your destructor also runs for an empty wrapper. What must it ask before it calls the deleter?

@mine The constructor's body is empty because the initialiser list did all the work.

@seen
```

(The trace is a normal ``` fence in lesson.md; it is indented here only to nest it.) Each old @rules "why" became a further-case row or a
By-hand answer; compiler words sit in a By-hand answer backed by COMPILES (L01/lesson.md:344, `MSVC 19.51 says ...`). A requirement no test shows says so: "No test asks ... so the
`true` on the third line is checked only by reading your code." (L01/lesson.md:298-299).

## 3. One idea step (Lesson 01, Step 2; L01/lesson.md:73-97)

```
## Step 2 · A Vulkan handle is a ticket {background}

**What it is for.** Vulkan is the interface your program uses to talk to the graphics card. Suppose you want a place on
the graphics card to keep data. Vulkan calls it a *buffer* ([Lesson 11](lesson:11) shows that its memory is a separate
thing you attach to it). Vulkan does not give you the buffer. It gives you a {{handle|handle|handles|A number that names an object the driver keeps in its own memory; copying the number does not copy the object.}}:
a number that names the buffer, of the type `VkBuffer`. [...]

**Where it sits.** The real buffer is kept by the *driver*: the graphics card maker's software, which nearly every
Vulkan call ends up in. Your program only ever holds the number, like a cloakroom ticket: the coat stays behind the
counter.

@figure ticket

**One handle, by numbers.** Say the driver hands back 7.

| You write | Your variables | What the driver has for 7 |
|---|---|---|
| create a buffer, keep the handle in `a` | `a` is 7 | a buffer, alive |
| `VkBuffer b = a;` | `a` is 7, `b` is 7 | still one buffer |
| destroy `a` | `a` is 7, `b` is 7 | nothing: the buffer is gone |
| destroy `b` | `a` is 7, `b` is 7 | 7 is destroyed again: undefined behaviour |

The table holds the two facts this lesson exists for: **copying a handle copies the ticket, not the object**, and
**nothing keeps count**. [...]
```

Step 3 (L01/lesson.md:118-151) is the map: four words one at a time, then a table of which build step does what.

## 4. The checks behind a step (L01/renders/)

Markers (maintainer/tools/trace_support.hpp:3-11): `TRACE(name)` a page trace, run; `TRACE(byhand_x)` a By-hand
answer or table row, run, not on the page; `CHECK(cond)` the comment's claim with the answer's code; `WRONG("variant",
cond)` what a wrong version does; a line ending `//~` is set-up the page gives in words; `//== block name ... //== end`
page code outside a function. traces.py drops CHECK, WRONG and `//~` lines and matches the rest, one indent removed,
to a page block character for character.

traces.cpp:101-111 and 123-137 (Step 5's trace and its table rows):

```
TRACE(step5)
{
    int count = 0;
    CountingDeleter counting{&count};   // each call of counting adds 1 to count
    CHECK(count == 0);
    {
        Handle h{42, counting};         // h: [handle 42, deleter counting]     count 0
        CHECK(h.Get() == 42 && count == 0);
    }                                   // h's scope ends: counting(42)         count 1
    CHECK(count == 1);
}
[... TRACE(byhand_step5) ...]
    {
        Handle h{0, CountingDeleter{&count}};
        CHECK(count == 0);
    }
    CHECK(count == 0);
    WRONG("destructor_no_check", count == 1);   // the second row is wrong: 1 where it should be 0
```

variants.py:5-8, 12-13 and 18-21 (H = 'answer:Core/UniqueHandle.hpp'):

```
NOT_CODE = {
    'cd frg': 'commands for the terminal',
}
VARIANTS = [
    ('destructor_no_check', H, '~UniqueHandle() noexcept\n{\n    if (handle_ != HandleT{})\n        deleter_(handle_);',
     '~UniqueHandle() noexcept\n{\n    deleter_(handle_);'),
[...]
COMPILES = [
    # Step 7: `h.Release();` on its own line
    ('release_dropped_warns', PRELUDE + 'void f() { Handle h{13, D{}}; h.Release(); }\n', 'warning',
     'warning C4858: discarding return value: ownership is transferred; dropping this leaks the handle'),
```

A VARIANTS entry is (name, file, old text, new text). A COMPILES entry is (name, source, 'ok' | 'warning' | 'error',
the words cl must print, or ''). NOT_CODE maps the block's first line to the reason it cannot run.

## 5. An app lesson: Lesson 70 (closest to 71)

L70/lesson.md:1-31: `kind: Shader`, `shape: 4`; `# Warm-up` with `@fixit 69a`; `# Before you start` with `@outcome`,
`@figure route`, `@labels` (app lessons get their own labels).

Where the code goes (L70/lesson.md:203-224): a table "Folder | What goes in it | Steps" (`Apps/70a/Source/` (new) with
`main.cpp`, `Clouds.hpp`, `Clouds.cpp`, `Shaders/clouds.comp` ... | 7 to 11), then:

```
Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its checks) and `expected.spec` (the
checks). [...]
`RunApps.bat 70` runs both apps, App A then App B, each through the five stages of [Lesson 56](lesson:56#step-6),
Step 6; `RunApps.bat 70a` runs App A alone. [...] Run it before writing anything:

@terminal sim/step-0.txt 1-5
```

An app build step (L70/lesson.md:228-264, Step 7): intro, a trace of the numbers, contract, By hand naming the run:

```
## Step 7 · App A: the app, a device with timelines, and the sea {quick sim=7}

App A's first form runs and clears the target to the deep sea's colour, `0D1F40`, [...]

    Colour deep = Colour::FromHex(0x0D1F40);        // deep: r 0.051, g 0.122, b 0.251: each byte over 255
    VkClearColorValue clear = deep.AsClearColor();  // clear.float32: 0.051, 0.122, 0.251, 1

**The contract.** `Setup` makes, in one named step `"device"`, a device that draws, dispatches, has timeline semaphores
and asks for a compute queue of its own. Each frame, in one step `"target"`, clears the target to `0D1F40`, leaves it in
`FinalLayout()`, and submits once.
[...]
@byhand
Q: The device made without the `timelineSemaphore` feature. Where does `RunApps` stop, once Step 8 makes the semaphore?
A: Stage 4. The layer reports "vkCreateSemaphore(): pCreateInfo->semaphoreType is VK_SEMAPHORE_TYPE_TIMELINE, but timelineSemaphore feature was not enabled." and names VUID 03252 under it (run a08; the whole message is in `renders/layerwords.out`). The framework's messenger lets the call go on, so the app runs to its end and fails on the count of errors.
Q: The device made without `AsyncCompute()`?
A: All five stages pass here (run a18): the course's GPU has no other family, [...] Checked only by reading.

**Also required.** The class `Apps::Clouds` in `Source/Clouds.hpp` and `Source/Clouds.cpp`; [...]
```

App steps carry `@seen` notes on the stages: "The framework and the app build (stages 1 and 2). Stage 3 needs the
shader the spec names, which Step 9 writes." (:274). Steps 7 and 12 have no @nudge (quick); think steps do.

Appvariants (the app's wrong versions). Each mistake is a patch, `renders/variants/a08-no-timeline-feature.patch`, with
two header lines (`Mistake: the device made without the timelineSemaphore feature`, `Topic: Lesson 59`) then a diff of
`Source/Clouds.cpp`. `renders/appvariants.py` (.noship: it reads the answer and maintainer/tools) builds and runs each with the
reference framework through the five stages; its output ships as `appvariants.out` (`==== a08-no-timeline-feature`,
the stage lines, the layer's line, `exit: 1`). The page cites runs by name in By-hand answers, explains in one idea step
how a mistake shows (L70/lesson.md:129-144, Step 5: stops at a frame's step, or fails at the end on the error count),
and lists all of them in a Deeper table (:146-199):

```
| Run | Lesson | The change | Where `RunApps` stops | What fails, or what the layer says |
| a08 | 59 | the device without `timelineSemaphore` | stage 4 | "timelineSemaphore feature was not enabled" |
| a05 | 70 | no wait: a barrier at the start of the sky's command buffer | passes, 3 of 3 | none: one queue (Step 10) |
```

Shader parts (L70/lesson.md:345-361, 394-397). No GLSL block on the page. The shader's numbers are worked as C++ in a
trace (lattice cells, octave sum, groups) that traces.cpp checks; the GLSL is a requirement line, checked by the
picture and stage 3:

```
**Also required.** `clouds.comp` as the README gives it: version 450, local size 8 by 8, binding 0 an `rgba8 writeonly
image2D`, the push constant block of one `float`, its `Hash` and its wrap. Only the picture checks them.

**Write** the steps `"images"`, `"set"`, `"pipelines"` and `"clouds"`, and `clouds.comp`.
```

L70/renders/traces.cpp:1-7: the answer is two apps, so traces call the reference engine (`Colour`, `QueueFamily` ...)
and work the shaders' arithmetic; mistakes are measured by appvariants.py, not by WRONG. So L70/renders/variants.py has
`VARIANTS = []`, `COMPILES = []` and one NOT_CODE entry:
`'RunApps.bat 70': 'a command for the course folder; its output is sim/final.txt'`.

The run section (L70/lesson.md:835-858):

```
# Run it

## Step 18 · Run it {quick}

    RunApps.bat 70

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here with the
course's reference framework in place of yours. In a window, `RunApps.bat 70a window` and `RunApps.bat 70b window`;
both finished apps ran so here, each capture checked against its spec (`renders/window.out`):

@terminal renders/window.out 1-16

The runs here cannot show a second queue, or a transfer of ownership between two families (Step 4). [...]
```

Then `@box At work ... @end` and `# Where this shows up next`. window.out (from .noship window.py) holds per app
`==== 70a --window --frames 3`, `exit code 0`, `validation errors and hazards: 0`, `3 of 3 passing.`
Also see 68 (pictures: `@image 68a-...png,68b-...png caption`) and 63.

## 6. Directives (reference/lessonkit/lesson.py:2-61, @terminal at :203, @image at :537)

- Header lines `key: value` (lesson, title, emoji, kind, time, `shape: 4`), a blank line, then the body.
- `# Heading`: a page section. `## Step N · Title {kind sim=K} \`sig\``: kind background, quick or think; `sim=K` on
  every build step (the sim step it shows); the signature is optional.
- `@byhand`: lines `Q: ...` then `A: ...`, each answer behind press-and-hold.
- `@nudge` (one or more): a question that points the way, each behind its own press-and-hold. A think step needs
  @byhand and @nudge; a quick one may leave them out.
- `@mine [note]`: my code, from sim/chunks.json, as compiled. `@seen [note]`: What you see now, from sim/ (for an app
  step, also the expected.spec checks that start passing).
- `@figure NAME`: diagrams.NAME(), an svgkit figure. `@image FILE[,FILE] caption`: pictures in lessons/images/.
- `@terminal FILE [FIRST-LAST]`: real output kept beside the lesson (sim/step-0.txt, renders/x.out, broken.txt). A
  variants file is cited one whole `==` run at a time.
- `@outcome`: the lesson's last line from sim/final.txt. `@labels`: the step-label paragraph. `@fixit ID`: a fixit
  from fixits/ID/. `@tests`: lines `test name | what it proves`.
- `@box TITLE ... @end`, `@details SUMMARY ... @end`: a box, or a closed part ("Deeper: ...", "Need a reminder? ...").
  Inside them only @terminal and @image expand. The page needs `@box At work`.
- `@practice ... @hint ... @answer ... @end`, `@question ANSWER TOL ... @hint ... @worked ... @end`: shader-lesson tasks.
- Refused in shape 4: @job, @idea, @plan, @rules, @checks, @hint (outside @practice/@question), @pseudo.
- Inline: `{{word|key|form,form|one-sentence definition}}` teaches a term; `[[word]]` stops a false term link;
  `[text](lesson:10#step-5)`, `(maths:3)`, `(review:1-2)`, `(fixit:11a)` link pages (each target checked).

## 7. What reviewers flagged most (E findings of work/reports/win/NN-REVIEW.md, NN 41-70)

- A count in the prose disagrees with the output under it: "Six kinds" over seven rows (50), "Fourteen runs pass" with
  twelve listed (70), "46 functions in five files" over four (59). Count from the .out.
- A "Need a reminder?" box gives the step's own expression (61, 66): the box re-explains a C++ tool, never the answer.
- A Linux-era output shown as this machine's, often through `@fixit` or a fixit's broken.txt (`LLVM 20.1.2`; 42, 62,
  67). Read the built page, including the warm-up fixit.
- A cross-lesson citation that does not teach what it is cited for (42 "the six features of Step 2", 55
  "specialization constant", 59 "Lesson 15 Steps 12 and 13", 69 "Lesson 26's"). Open the cited step.
- Claims about checks that do not hold: "checked only by reading" where a test or run does check it, or the reverse
  (56, 58, 65, 67); a By-hand answer that is false for the exact version it describes (52, 55, 60).
- Pointers the learner cannot follow: "(lines 14 and 15)", "line 6 above" (@terminal prints bare lines; 45, 54), or
  "(only this page's check)" (65).
- VUID, test-comment or messenger words that differ from the 1.4.357 registry text or from the run (42 pool_flag.out
  as "FRG's messenger", 45 VUID 06130, 47 UUID comment, 52 VUID 02251).
