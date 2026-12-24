# The course's rules

These are the rules every lesson page, test, app and tool of the course follows. The owner of the course (called
"the learner" below, because the course was written for them first) agreed each one. Each rule gives its date and its
reason. Where an older brief in `maintainer/briefs/` disagrees with this file, this file wins.

How to work on the repo (backups, commits, tests in a scratch copy) is in `WORKING-RULES.md`. How to build and check
everything is in `README.md`.

## 1. Who the course is for

- The learner learns from small steps, pictures and clear reasoning. A long wall of text, a fact said
  twice, or a step that hides its "why" loses them.
- Their goals (11 November 2026): C++, the Vulkan API, and GPU programming with shaders. The course teaches by doing,
  not by typing lines someone dictates.
- The app lessons are practice for real work (14 December): it must be clear what the task is and what must be done,
  and then the learner writes it. "At work" boxes tie a lesson to the learner's job: GPU driver verification, and
  Vulkan or D3D12 test apps built from Setup, ExecuteIteration and Cleanup.
- The learner knows many graphics words only from copied code. A word is never assumed (26 November).
- The learner never deals with an AI while taking the course. Nothing a learner sees may tell them to ask one, and
  nothing in the course needs one (19 December).

## 2. Verify everything (3 November 2026)

The learner's words, which they asked to be kept:

> Verify and validate your work, NO MISTAKES WHAT SO EVER - neither in text, code, explanations, etc. NOTHING.
> Everything should be checked before you give me anything.

What that means, every time:

1. Nothing is sent, committed or called done until it has been checked by running it, not by reading it.
2. Every code block on a page comes from a file that was compiled and run against the real tests. A trace on a page
   is a code block too: it lives in the lesson's `renders/traces.cpp` and `maintainer/tools/traces.py NN` must end
   "ALL HOLD".
3. Every output on a page (compiler messages, test lines, crash logs, counts, sizes) is pasted from a real run.
4. Every claim about another lesson (its number, what it teaches, what it defines) is looked up in that lesson.
   `maintainer/briefs/TERMS.md` lists every taught term with its lesson and step.
5. Every name on a page exists in the framework's headers, or is listed with its reason in
   `course/tools/api_names_allow.txt`.
6. Every lesson gets an independent review, by someone who did not write it, before it counts as done.
7. What cannot be verified here (another compiler, a real GPU's behaviour, a window on a real display) is said
   plainly on the page, once, where a claim needs it.

Why: early pages held errors that reading alone had missed. The learner studies alone and cannot tell a wrong page
from a hard one.

## 3. The lesson page: the fourth shape (26 and 27 November 2026)

The learner chose each of these rules from side-by-side samples. They replaced the earlier "no thin text, explain
fully" rule because the pages had grown bloated: one fact was said up to six times (a background step, "The job",
"The idea", "What to write", "The rules", the pseudocode), "What to write" dictated each line in words, and each
thing was still a black box. The learner's words: "bloated", "I am reading more than understanding/coding", the build
part was "not helpful at all", and "everything feels blackbox hence my brain does not accept". Do not soften these
rules back.

A page in this shape has `shape: 4` in its `lesson.md` header. The directives are in the docstring of
`reference/lessonkit/lesson.py`. Lesson 01 is the worked example (`reference/lessons/01/lesson.md.preD` is the page
before, `lesson.md` after); copy its manner.

1. **Explain once.** "Explain fully" means every new word is defined and every "why" is given, once, where it is
   needed. It never means saying a thing twice.
2. **Open the box before building.** An idea is taught in this order, each part short: what it is for (a real use),
   where it sits (a small map), then one unit followed through with numbers (one handle, one pixel, one word).
3. **One new word at a time**: its own sentence and a tiny example before the next new word appears.
4. **Lean only on what was taught.** A thing from an earlier lesson gets a short re-explanation (three or four
   sentences, its snippet shown again). A thing the course teaches later gets the minimum needed here, from zero, and
   one line saying where the full story is. C++ tools (references, shifts, std::span, initialiser lists) get a closed
   "Need a reminder?" box of three or four lines.
5. **Show before telling**: a picture, a table, a trace or real bytes first, sentences after.
6. **One step, one idea.** Idea steps and the build steps that use them alternate. Code with nothing to work out gets
   two lines, with no table and no questions.
7. **Never dictate the code.** No "What to write", no pseudocode, no "The rules". A build step is, in order:
   - a short intro (what the function is for);
   - a trace: ordinary code that calls the function, with a comment after each line giving the state once that line
     has finished. It is a view from outside, one snapshot per line, never the steps inside the function, and nothing
     in it is unexplained (no bare test macros);
   - the contract in two lines;
   - any further cases;
   - "By hand": questions on other inputs, answered on paper, each answer held;
   - requirements with no visible result, one line each;
   - "When you are stuck": questions that point the way, then my code, each behind its own press-and-hold;
   - "What you see now".

   Every edge case a test checks is in a trace, a further case or a By-hand question.
8. **Deeper goes in a box.** True details not needed to write the code go in a closed "Deeper" box, not in the main
   text.

What the reviews of the first lessons added, each from something the learner rejected (26 November to 3 December):

- Name every column of a table and every parameter. (A table with unnamed columns: "what is the second `at`?")
- Nothing unexplained goes in a trace. (Raw test lines as an example: "what are these random lines?") Whatever a trace
  uses is introduced just before it, in code, with a comment.
- Check each term against the lessons before it. (An opening used GPU ideas not yet taught.)
- Each sentence of a story narrows one level. (A story jumped from a visible bug straight to bytes.)
- The first example is not repeated. Where an idea step's trace already is the function's first example, the build
  step says so and adds only further cases.
- Several By-hand questions ask what a specific wrong version would do. That is how the learner finds the order of
  the checks without being told it. So figures never draw the order of a function's checks.
- The further cases follow the kind of step: a pure function shows inputs and outputs; a builder's setter shows the
  calls made and the state afterwards; a Vulkan object shows what bad input is refused with, and what exists after
  good input.
- A step that holds several ideas is split (Lesson 21's old Step 15 held eight setters and became three steps).
- A hover definition alone is not teaching.
- Required reading (prose and tables outside closed boxes, counted by `maintainer/tools/style4/words.py`) about
  halves against the third shape. If it does not, something is still said twice.

Keep step numbers where you can. Other lessons, fixits and header comments cite steps by number. Where a number must
move, the build step gets `sim=K`, and every `lesson.md`, fixit, `frg/include`, `frg/tests` and engine reference that
cites it is corrected.

The page's parts, top to bottom (3 November, kept by the fourth shape): a warm-up (0 to 2 fixits from about two
sessions earlier; Lesson 01 has none), "Before you start" (the outcome, a time estimate, the route), "Part 1 · The
problem", "Part 2 · Where the code goes" (only when not obvious), the build Part (its name holds "Build"), "Run the
tests" (with "Done when" and "At work"), "Going deeper", "Where this shows up next". The notebook guide
(`course/docs/NOTES.md`) maps these names, so they stay. The steps are ordered so tests turn green as early as
possible. Removed everywhere, and not to come back: "Check yourself" questions, the "Harder problems" block, "Try it"
steps (fixits cover them), the "What you already have" box (the learner declined it, 12 November).

## 4. Shader lessons (11 November 2026)

Shader lessons are the plain shader lessons (02-04, 07-09, 12-14, 18-20, 27-29, 33-35, 38-40, 43, 44, 46). Rules 1, 3,
4 and 8 of the fourth shape apply to them: say it once, one new word at a time, lean only on what was taught, fold
what is not needed. Their own shape:

- Lessons 02 to 08 keep the guided steps and end with "Your turn" (`@practice`): a new shader, no lines given, judged
  by its own spec (`course/shader-specs/lessonNN-*.spec`), a hint, then the answer, each behind press-and-hold.
- From Lesson 09 on, Part 3 is "Work it out": the maths whole, then questions answered with a number (`@question`,
  checked on the page), then the shader asked for with its edge cases named and no lines given (`@practice`). The
  former lines are the answer, kept behind press-and-hold. Every mistake an answer names is measured
  (`turn/variants.py` and its `.out`).

Why: the learner asked to learn by doing, not by typing dictated lines. Piloted in Lessons 04 and 09 before the rest.

## 5. App lessons (8 and 14 December 2026)

- 8 December: in the app lessons up to 97, every build step, shader steps included, has the fourth shape (a CPU
  trace of the arithmetic, contract, By hand, nudges, my code), not "Work it out". This holds for Lessons 56-77 as
  they were redone.
- 14 December, replacing the 8 December rule for every app lesson from 83 on: mixed, decided step by step by the
  writer, with no call to the coordinator.
  - A shader step that holds the lesson's concept (the maths or method the page is about: the lighting, filter,
    noise, culling test) is "Work it out": the maths whole, questions answered with a number (`@question`, numbers
    from the step's CPU trace), then the shader asked for with its edge cases named and no lines given, nudges, my
    code behind press-and-hold.
  - A plumbing shader step (pass-through vertex shader, fullscreen triangle, a plain texture read) and every C++ step
    keep the fourth shape.
  - Mistakes stay measured by `renders/appvariants.out` (RunApps judges them). No new shader spec, no
    `turn/variants.py`.

Why (the learner): the app lessons are practice for real work. Clear what it is and what must be done, then write it.

The apps themselves (12 November, `FRG-SPEC.md` section 6):

- Two apps per app lesson, `Apps/NNa` and `Apps/NNb`, both using the lesson's new topic.
- Each app also uses 2 or 3 older topics it genuinely needs (4 to 6 per lesson), chosen on a spacing schedule (about
  3, 8, 15 and 30 lessons back), each with its own check that fails when that topic is done wrong.
- Every app is new and written from scratch on the framework. Nothing says "start from Lesson N's app". Each README
  states its whole task itself: scene, camera, numbers, rules, options, checks.
- Each app makes something worth looking at. The learner asked that writing them be fun.
- Apps use no macros and include no standard headers (25 November): the framework gives them functions instead, and
  `Common` brings the standard headers.
- The framework takes ceremony, never the topic. Queries, clears, the stage and access choices of barriers,
  dispatches, draws, traces and inheritance settings stay in the app.

## 6. Practice items: fixits, reviews and workshops (3 November 2026)

- Four kinds, all compilable, run with `FixIt.bat NNx`:
  - Debug: broken code and its real symptom; fix until PASS.
  - Test: buggy code whose own tests pass; write the test that catches it (it must fail on the buggy code and pass
    on the right one).
  - Build: something new to write, with tests.
  - Judge: a measuring program; decide, write why in `NOTEBOOK/`, then read the course's take.
- Each has three hidden hints: where to look, what it means, the answer.
- About half are other people's code (a colleague's classes, test frameworks, shaders); the rest build on the
  learner's framework. A fixit that uses the learner's framework first runs the tests it depends on, and says "fix
  Lesson NN first" if they fail.
- Spacing: a lesson's warm-up brings back 1 or 2 items from about two sessions back. Workshops (Build and Judge, every
  2 to 4 lessons, 30 to 45 minutes, their own page in the reading order). Chapter reviews (Debug and Test from the
  chapter plus 1 older). 2 to 4 chapters later, the idea returns in disguise inside a lesson that uses it.
- Performance items measure on the learner's GPU, so they go to workshops.
- New fixits and `MyTests.cpp` files go in `course/originals/` (14 December). The learner's own copies
  (`course/fixit/`, `course/testing/*/MyTests.cpp`) are git-ignored and made by `course/tools/course/MyCopies.ps1`,
  so pulling a new lesson never collides with the learner's work.

Why: the learner remembers what they use again at spaced times, and fixing or catching a bug teaches more than
reading about it.

## 7. Windows and Linux (3 December 2026; both systems since 24 December 2026)

The learner uses the course on Windows and on Linux. A page is written once, for Windows, and shows each reader their own
system's commands and outputs. These rules came from the first Windows batch (W1 to W8).

- W8 (changed 24 December): write the Windows command. On Linux the page's own script turns `TestEngine.bat 5` into
  `./TestEngine.sh 5`, so never write both. An output is kept twice: `renders/X.out` and `renders/X.linux.out`, `sim/` and
  `sim.linux/`, a fixit's `broken.txt` and `broken-linux.txt`. `lesson.py` shows each reader theirs where they differ,
  finds the Linux lines for a cited range, and prints "check by eye" where it is unsure; `@terminal FILE A-B linux C-D`
  names them. Where the two systems differ in what a sentence says: `{os|on Windows|on Linux}`, or `@windows ... @end`
  and `@linux [TITLE] ... @end`. Each half says what that system does, measured there.
- Every `.bat` in the course has its `.sh` (`course/tools/check_scripts.py`). Change both together.
- W1: the machine is named only as far as a passage needs (Linux's is in the box at the top of each page): Windows 11, MSVC 19.51 (Visual Studio 2026 Build Tools),
  the Vulkan SDK 1.4.357, and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, Vulkan 1.4.318.
- W3: compiler words on a page are cl's, with its C-number and "MSVC 19.51" named once nearby, from a measured run.
  GCC's words for the same mistake come from `renders/gcc.out` (`maintainer/tools/linux/gccwords.py`), in that box. If cl does not do what a page said another compiler did, the page says
  what cl does, measured. A point that rested on another compiler's warning stays only if something true here backs
  it (a test, a /W4 warning you measured); otherwise the page says "checked only by reading".
- W4: every output, count and size on a page comes from a run on the system it is shown for (`renders/*.out`, `sim/`, a
  fixit's `broken.txt`, and their Linux twins). Numbers in the prose are Windows'.
- W5: what cannot be verified here is said plainly, once, where a claim needs it.
- W7: a renders script that reads the maintainer's files (lesson.md, the answer, turn/, shaders/, another lesson's
  folders, `maintainer/tools`) cannot run in the learner's copy. It goes in `renders/.noship` with its reason, and
  only its `.out` ships. One exception: `mutations.py` ships though it reads `../answer` (the learner agreed earlier;
  `course/lessons/renders/README.md` warns that it holds answer lines). A shipped `mutations.py` imports nothing from
  `maintainer/tools`.
- No validation-layer 1.3.275 comparison of any kind (17 December, from Lesson 109): the course is on 1.4.357 only.

Why: the learner wants outputs that match what they see.

## 8. One GPU: lavapipe (3 December 2026), and two exceptions (13 December 2026)

- Every run behind a page uses lavapipe, Mesa's software Vulkan device (mesa-dist-win 25.2.8, set by
  `maintainer/env.sh` through `VK_DRIVER_FILES`). The machine's real GPU, an AMD Radeon RX 9070 XT, is never used.
  Why: lavapipe gives the same results on every run and on every machine, so a page's outputs can be checked again.
- Lessons 76 (sparse residency) and 79 (external memory with Windows NT handles) run on the AMD card, through
  `maintainer/env-amd.sh`. Lavapipe has no sparse residency and no external memory, and an app lesson whose app never
  runs teaches little. Offered and turned down by the learner: teaching them from the specification with the tests
  skipped, a fallback without sparse resources, skipping Lesson 76. Ask before using the card for any other lesson.
  End checks run those two lessons under `env-amd.sh`.
- What lavapipe here cannot do: inherited queries, conservative rasterization, device fault, sample locations, ASTC,
  ETC2, a non-coherent host-visible memory type, sparse binding of images, external memory, cooperative matrices. A
  lesson on one of these tests the parts that need no GPU, skips the GPU parts with the reason, and says plainly that
  the GPU parts were not run here.
- A window cannot be shown during a run (12 December): the learner may be using the screen. Every window run goes
  through `maintainer/tools/heavy.py`, which runs it on a hidden desktop.

- On Linux (24 December): the system's own Mesa, its lavapipe chosen with `VK_DRIVER_FILES`. Lavapipe there has external
  memory and headless surfaces. Lessons 76 and 79, and the GPU-assisted validation of 107 (it crashes lavapipe there), run on the AMD card (Mesa's RADV driver).

## 9. Simple English

- Short sentences, one idea each. Plain words. A term is defined the first time it is used, in its own sentence.
- Labels in sentence case, never all capitals (3 November).
- No colon chains and no long sentences that need a second reading (19 December: the plain-language pass the learner
  approved).
- Say "the framework" in prose and "FRG" in code (12 November).

Why: every second reading costs the learner the thread.

## 10. The framework: FRG (12 November 2026, as built 13 November)

The full specification is `FRG-SPEC.md` beside this file. Its main decisions:

- The engine is FRG, the Framework for Rendering on GPUs. Code is in `course/frg/` (`include/<Module>/X.hpp`,
  `src/<Module>/X.cpp`, `tests/`). Namespaces are `FRG::<Module>`, named as the folders.
- 21 modules, each answering one question. "Devices", not "Device", because `FRG::Device::Device` would make a plain
  `Device` ambiguous. "GpuMemory", not "Memory": a folder `Memory/` on the include path collides with
  `#include <memory>` on Windows, whose file names ignore case.
- Umbrella headers sit beside their folders (`<RayTracing.hpp>`, not `<RayTracing/RayTracing.hpp>`); `Frg.hpp`
  includes them all. Each module's `src` folder has a `Pch.hpp` with the standard headers its answers use.
- Code style (`course/docs/STYLE.md`): Allman braces; includes in the order framework, third-party, standard.
  `using namespace` only in `.cpp` files, never in headers.
- Vulkan: desire 1.4, accept 1.3 (`kApiDesired`, `kApiFloor`). Headers, loader and layers are SDK 1.4.357.
- `Result<void>` is constructible from bool and has an explicit `operator bool`, so `return A() && B();` works and
  stops at the first failure. Functions log their own failure once, where it is found.
- An app is three files: `main.cpp` (only `return FRG::Framework::Run<Apps::Name>(argc, argv);`), `Name.hpp`,
  `Name.cpp`. The class derives from `FRG::Framework::App` and overrides `Setup()`, `ExecuteIteration(Frame&)` and
  `Cleanup()`.
- Every app has the standard options (`--frames`, `--output_folder`, `--output_image`, `--capture_frame`, `--width`,
  `--height`, `--window`, `--gpu`, `--list_gpus`, `--validation`, `--sync_validation`, `--help`). Each run overwrites
  the previous run's log, run summary and captures (the learner's choice).
- RunApps judges an app in stages: the framework builds, the app builds, shader method checks, the run (headless,
  exit 0, a capture, no validation error or sync hazard line), the image checks.
- `Common` (maths on glm, colours, random numbers, vertex types, shapes, PNG) ships ready-made, with no lesson.

## 11. Numbering and the reading order (3 November 2026)

- The reading order is `reference/syllabus-new.txt`: 154 lessons in parts and chapters. Lesson numbers always follow
  it. A learner never sees Lesson 126 between 51 and 52.
- New lessons go where they belong in the order, and everything is renumbered with `reference/tools/renumber.py`.
- Workshops and chapter reviews are pages without numbers.

## 12. The site (3 November and 7 December 2026)

- Behaviour (3 November): a lesson reads like a capture in a frame debugger. The steps are a list down the left (the
  step rail: number, title, kind, tests passing after it, a tick the learner clicks, remembered in the browser).
  Every term links to where it was taught, and following one leaves a "Back to ..." button. Keys: j/k next and
  previous step, / find on the page, Ctrl+K search and site map. Light and dark; phone width works.
- Look (7 December, chosen by the learner from mockups): the theme of the learner's own site. Georgia for reading,
  JetBrains Mono for code and labels, cream `#f6f4ee` and near-black `#0e0e0e`, one accent colour, sharp corners.
  It is a layer at the end of `course/assets/course.css`. Keep the cream theme and the side bars.
- Colour shows state only (green, amber, red); links are the one accent colour.

## 13. The review loop (3 December 2026)

For each lesson: a writer, then an independent reviewer who did not write it, then the writer (or a fixer) fixes
every E and G finding, then a re-check by a reviewer, until no E or G is open. Findings: E means wrong, G means a gap
(true but not backed by a run, or missing), S is a suggestion. The briefs for each role are in `maintainer/briefs/`
(`WIN5-BRIEF.md` writer, `WIN5-REVIEW.md` reviewer, `WIN5-RUNNER.md` runner, `WIN6-PORTER.md` porter), and
`maintainer/pipeline/frg-lesson-batch.js` runs the loop.

## 14. Left as they are, on purpose

- Lesson 80's timing test (one group against 65,535 groups, one sample each) can flip under load on lavapipe. The
  learner said leave it as it is (15 December).
- New lessons on loading models (OBJ, glTF, KTX2, JPEG, a bake, a viewer) were proposed and parked by the learner on
  19 December. Do not start them unless the learner asks.
