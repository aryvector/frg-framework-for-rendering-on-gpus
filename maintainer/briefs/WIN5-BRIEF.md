# Brief: one lesson of 41-101, rewritten in the fourth shape and run on Windows (WIN5, 6 December 2026)

> **Since 19 December 2026 the porting is finished.** All 154 lessons are done on Windows; no renders script is a .sh any more
> (`reference/lessons/*/renders/`), and `sh2py.py` and `readycheck.py` were retired. For a lesson reworked or added now, skip every
> sh2py step and the `linux-lines/NN.txt` list: rerun the lesson's renders .py scripts as they are (through
> heavy.py), and run `python maintainer/tools/linuxlines.py NN` (it writes work/scratch/linux-lines/NN.txt) to check that no line
> naming another system is left.

Your lesson is NN (given in your task). Its page is still the third shape, and every run behind it was made on Linux.
You do both: the fourth-shape rewrite and the Windows runs. The learner uses the course only on Windows (W8): pages say
nothing about Linux. For Lessons 41-101 this brief replaces WRITER-BRIEF.md, WIN-BRIEF.md, WIN4-BRIEF.md,
CORRECTIONS.md, PAGE-BRIEF.md, TEACHING-STYLE-BRIEF.md and SHADER-REVIEW-ADDENDUM.md: you need not read them. The
coordinator's task message overrides this brief; maintainer/RULES.md overrides both.

## Read first

1. maintainer/RULES.md: the learner's rules on verification, and the eight rules of the fourth shape.
2. The worked example, Lesson 01: reference/lessons/01/lesson.md.preD (before) and lesson.md (after), the built
   page course/lessons/01-unique-handle.html, renders/traces.cpp and variants.py. Then the finished
   page nearest yours: engine 30, 31, 32, 36 or 37; shader 33, 34, 35, 38, 39 or 40. Copy their manner.
3. The docstring of reference/lessonkit/lesson.py: every directive, and the fourth shape's paragraphs.
4. Your lesson: reference/lessons/NN/ (lesson.md, renders/, sim/, diagrams.py, answer/; shaders/ and turn/ for a
   shader lesson), its fixit reference/fixits/NNa/page.md, the course's frg/tests/TestNN*.cpp, Apps/NNa and NNb
   (README.md, expected.spec) for an app lesson, and the old reviews (reports/NN-REVIEW.md, the lesson folder's
   REVIEW*.txt).
5. maintainer/tools/style4/linux-lines/NN.txt: every line of your lesson that names Linux or carries a mark of a
   Linux run (page, fixits, renders, answer, specs), found by linuxlines.py on 6 December. It is your W8 list. It does
   not scan diagrams.py, turn/, shaders/, sim/ or the course's Apps/: grep those yourself.

maintainer/briefs/TERMS.md is a lookup table (every taught term with its lesson and step, every engine
function with the lesson that writes it, every lesson's title). Look terms up there; read an earlier lesson only for
the snippet you re-explain.

Kinds (the front matter's `kind:`). Engine: 35 lessons, each with answer/src or answer/include. Testing: 52, 53, 54, 72.
Of the 22 marked Shader, 43, 44 and 46 are shader lessons; the other 19 (56 57 58 62 63 64 68 70 71 75 76 77 83 85 86 90
95 96 97) are app lessons with two apps each, Apps/NNa and NNb. No testing or app lesson is in the fourth shape yet:
the first of each is a pilot, so tell the coordinator at once if lesson.py refuses something.

## This machine

- Windows 11; MSVC 19.51 (Visual Studio 2026 Build Tools: cl 19.51, link.exe 14.51); no g++. The course is cl-only.
- Vulkan SDK 1.4.357 in C:/VulkanSDK/1.4.357.0: validation layer 1.4.357, glslangValidator 16.4.0, shaderc.
- Mesa 25.2.8 lavapipe only, `llvmpipe (LLVM 21.1.7, 256 bits)`, Vulkan 1.4.318. No real GPU is ever used.
- Lavapipe here lacks VK_EXT_headless_surface and sparse binding, and keeps no shader cache. Lesson 80's timing test
  fails on lavapipe every time.
- Every Bash call starts with `source maintainer/env.sh` (shell state does not
  persist). It sets MSVC's variables, the venv's `python3` (Pillow, numpy), lavapipe, no implicit layers, PYTHONUTF8,
  MSYS_NO_PATHCONV and PYTHONDONTWRITEBYTECODE=1. Never another python.
- Lessons 76 and 79 only (learner, 13 December 2026): every GPU run sources `maintainer/env-amd.sh` in place of env.sh (the AMD RX 9070 XT as the only device; lavapipe lacks sparse binding and external memory). Every other lesson: env.sh, lavapipe. See NN-COORD.md.
- No junctions since 19 December 2026: every tool finds the repo's folders itself (maintainer/tools/frgpaths.py),
  paths in this brief are relative to the repo root.
  Give Python and Windows programs C:/... paths (/c/... is not converted).
- Write Python with the Write tool. Never a Bash heredoc (it turns `\\` into `\`), never `python3 -` (it hangs).
- Heavy work (traces.py, resim, mutations, a TestEngine or shadertool batch, a converted script that builds) runs only
  through `python3 maintainer/tools/heavy.py <command...>` (four slots shared by all agents; `--alone` takes all
  four, for any run whose output quotes a time).
- SCR = work/scratch/style4w-NN. Scratch only there. Never cd into work/scratch/traces (traces.py remakes it).
- A course .bat runs as the learner runs it: `cmd /c <course>\X.bat args` from Python with
  `subprocess.run(..., env=wintools.bat_env({'FRG_NO_RECORD': '1'}))` after `sys.path.insert(0,
  'maintainer/tools')`. bat_env takes Git's Unix tools off PATH, or `find` and `sort` in a .bat resolve wrongly.
- Never give a script, a .bat, cl or shadertool the live course (course) as its course or its cwd.
  The course's shadertool.bat builds shadertool/build in whatever course it sits in on its first run, so the live
  course grows a build folder. Give every script your course copy, SCR/course (step 1), which builds its own
  shadertool on first use. shadertool --check also writes .frg_check.png in its cwd: run it from SCR.

## Fences

Yours: reference/lessons/NN/ (lesson.md, lesson.md.preD, diagrams.py, renders/, sim/; shaders/ and turn/ of a
shader lesson), reference/fixits/NNa/ (page.md and what verify_fixits.py writes), the built pages and the course's
lessons/renders/NN (only through build_one.py and ship_one.py), SCR, your report.
The coordinator's: the answer (lessons/NN/answer), frg/include, frg/src, frg/tests, engine_reference, the course's
originals/fixit/ folders, Apps/, shader-specs/, shadertool/, tools/, docs/, reviews/, the .bat files, lesson.py, svgkit.py, every
other lesson, the briefs, the status files, the site-wide files. A change you need there goes in your report: the file,
the exact edit, and the run that shows it is needed. Then carry on with the rest.
Leave no file in the course except your pages and lessons/renders/NN. A stray shadertool/build or .frg_check.png in
the live course is a slip: say so in your report.
Since 14 December 2026 the course's fixits are in originals/fixit/NNx-*/ and the testing lessons' MyTests.cpp in
originals/testing/NN-*/: FixIt.bat and JudgeTests.bat run on the learner's copies, fixit/NNx-*/ and
testing/NN-*/MyTests.cpp, which tools/course/MyCopies.ps1 makes from them (git ignores the copies). Pages still name
fixit/NNx-*, the learner's path. In a scratch course, change a fixit in originals/fixit/ and delete fixit/ before the
run, so FixIt.bat makes a fresh copy silently; or let the first run make the copy and change the copy, as a learner.

## The steps

1. **Keep the old state.** mkdir SCR. Copy lesson.md to SCR/lesson.md.linux and, if it is not there yet, to
   reference/lessons/NN/lesson.md.preD. Copy the built page lessons/NN-*.html to SCR/old.html, renders/ to
   work/backups/renders-linux/NN/, sim/ to SCR/sim.linux, and fixits/NNa/ to
   work/backups/fixits-linux/NNa/. Make the course copy (everything but lessons/ and builds):
   `mkdir -p $SCR/course/lessons/images && tar -C /ccourse -cf - --exclude=./lessons --exclude=build
   --exclude=__pycache__ --exclude=.frg . | tar -C $SCR/course -xf -` (with SCR set to /cwork/scratch/style4w-NN).

2. **Look before you change.**
   - `python3 maintainer/tools/vuidcheck.py NN`: every VUID the lesson cites (lesson.md, diagrams.py, renders/,
     answer/, fixits, tests, specs), each checked against SDK 1.4.357's registry (validusage.json) and its installed
     layer (VkLayer_khronos_validation.dll). Registry "no" means stale: cite the 1.4.357 VUID it lists with the same
     number, or say what 1.4.357 has. Registry yes but layer no: a real rule no run here can show. It does not find
     short forms without `VUID-` (`pCode-08740`); grep those. Exit 1 if any VUID is missing from the registry.
   - Engine lesson: `python3 maintainer/tools/heavy.py python3 maintainer/tools/checkstage.py
     work/scratch/style4w-NN/cs reference/lessonkit NN`. It runs simulate.py's checks up to the first
     TestEngine run (10-35 s, against about 10 min for a resim) and prints PASS, or FAIL with simulate's message.
     After any change to the text of frg/tests or frg/include, the first run also rebuilds the function table (one
     line says so; about 3.5 min more), and each agent that runs it before the table is rebuilt does the same. A
     FAIL means resim will fail: report it to the coordinator before you resim. To try an answer fixed in a copy, set
     PB_LESSONS to a folder holding NN/answer.
   - `python3 maintainer/tools/sh2py.py NN --out work/scratch/style4w-NN/sh2py`: copies the lesson (and every
     lesson its scripts reach with ../../MM/) to SCR/sh2py/lessons/ and writes X.py beside each X.sh it knows. One line
     per script: `converted`; `NEEDS-PORT` (the .py is written, but its C++ program is POSIX-only: see DECIDED (c));
     `UNKNOWN` with the first reason (no .py: port it by hand in the same shape; never guess a construct).
     A line saying "add X.py to renders/.noship" means: add it. sh2py keeps bash-style `NAME=1 python ...` prefixes
     in docstring prose: rewrite each the Windows way (`set NAME=1` first) and check it by running it.

3. **Windows runs.** List every platform-bound statement in your report: linux-lines/NN.txt, plus compiler names and
   words, versions, "here", "this machine", "measured", and every size, count and quoted output from a run.
   - Each renders .sh becomes a .py of the same stem (sh2py's, or yours). Read it: its header says what it measures,
     how to run it (`python make.py <your course folder> > make.out`) and the machine. cl uses TestEngine.bat's flags
     (`/nologo /std:c++20 /EHsc /W3 /bigobj /D_CRT_SECURE_NO_WARNINGS /wd5046 /external:I third_party /external:W0`);
     course tools run through bat_env; the SDK's glslangValidator, spirv-dis and vulkaninfo; reference apps through
     maintainer/tools/refapp.py (the port of refapp.sh, which sh2py's app scripts import; its "[0/5] building
     the reference framework" line goes to standard error).
   - Run it first in SCR/sh2py/lessons/NN/renders, through heavy.py, with SCR/course as the course. Compare with the
     Linux .out and give each difference its cause: later sources (line numbers), LLVM 20.1.2 -> 21.1.7, time stamps,
     handles, paths, timing or a result undefined on purpose, a real platform difference. Then copy the .py into the
     bundle's renders/, run it there the same way (the new .out replaces the old), delete the .sh (step 1 kept it), and
     fix every page link and renders/.noship entry. Shell-only Linux output (`ls`, /proc, `nm`, `c++filt`) gets the
     Windows tool that shows the same thing (`dumpbin`, `undname`), or the claim goes.
   - mutations.py: port it, run it through heavy.py, keep its .out. Crash regexes and verdict parsers are
     case-insensitive (Windows prints "Divide by zero error").
   - A result that is undefined on purpose (a race, a missing barrier) differs per run: the page quotes this machine's
     numbers or none.
   - Pictures: compare only with `python3 maintainer/tools/piccmp.py A.png B.png` (more pairs, or two folders),
     never with ImageChops.difference(a, b).getbbox(): on RGBA it reads alpha only and misses a colour change. It prints
     `identical` or the count of differing pixels, the largest difference per channel and the box; exit 0, 1 or 2
     (usage). Keep its output as evidence in renders/ (in .noship if it reads maintainer files).
   - What ships (lessons/renders/NN, one click from the page): traces.cpp, variants.py and traces.out never ship. A
     script that reads lesson.md, the answer, turn/, shaders/, another lesson's folders, or imports maintainer/tools goes in
     renders/.noship with its reason, and only its .out ships. So does a file that holds the answer, or the answer with
     one line changed. Exceptions: mutations.py ships (it inlines bat_env, imports no maintainer/tools and says nothing of
     Linux), and so do app variants/*.patch. A shipped script names no maintainer path (write `<your course folder>`)
     and no maintainer/tools or heavy.py; if it needs files the learner lacks, it says "not in your copy" on one line within
     its first 8 lines. The page links an .out, never a .noship file.

4. **Sims.** Copy sim/ to SCR/sim.linux first (step 1). Then:
   - engine: `python3 maintainer/tools/heavy.py python3 maintainer/tools/resim_one.py NN`;
   - shader: copy work/scratch/style4w-39/run.py (lessonkit/shadersim.py in a scratch course SCR/shsim/course,
     compared with the kept sim and the course's picture) into SCR, then `python3 maintainer/tools/heavy.py
     python3 work/scratch/style4w-NN/run.py work/scratch/style4w-NN NN`; compare pictures with piccmp;
   - app: `python3 maintainer/tools/heavy.py python3 reference/lessonkit/appsim.py <SCR/course> NN
     reference/lessons/NN/answer <SCR/sim.win>`;
   - testing: `python3 maintainer/tools/heavy.py python3 reference/lessonkit/simulate_judge.py
     <SCR/course> NN reference/lessons/NN/answer/MyTests.cpp <SCR/sim.win>`.
   appsim and simulate_judge were each run once on Windows (Lessons 105 and 53, reports/win/END-C.md section 1.D); a
   new sim goes into lessons/NN/sim only once compared. Then `python3 maintainer/tools/cmpsim.py
   work/scratch/style4w-NN/sim.linux reference/lessons/NN/sim` (or the new sim's folder): explain every
   difference in passing, total and names, and make every page sentence that quotes the sim match it.

5. **Rewrite lesson.md** in the fourth shape (the rules under "The text" below). Engine, testing and app lessons get
   `shape: 4` in the header. A shader lesson keeps its shape (guided @write steps for 02-08, "Work it out" from 09)
   and applies rules 1, 3, 4 and 8 only, with no `shape:` line. App lessons from 83 on (learner, 14 December;
   maintainer/RULES.md): decide each shader step yourself, no coordinator call. A shader step that holds the lesson's concept
   (the maths or method the page is about) is "Work it out": the maths whole, `@question` steps answered with a
   number from the step's CPU trace, then the shader asked for with its edge cases named and no lines given,
   `@nudge`s, `@mine`. A plumbing shader step (pass-through vertex shader, fullscreen triangle, a plain texture read)
   and every C++ step keep the fourth shape. Mistakes stay measured by renders/appvariants.out; no new shader spec.
   List each shader step in your report as "concept: Work it out" or "plumbing: fourth shape", with one line why.
   A Work-it-out step is a think step, so lesson.py still wants its `@byhand` (one or two edge cases worked by hand
   from the trace), `@nudge`, `@mine` and `@seen`; put the `@question` blocks and the task before them. App lessons before 83: fourth shape (8 December). Keep the answer code and the tests exactly. Keep
   the sections docs/NOTES.md maps: "Part 1 · The problem", "Part 2 · Where the code goes", a Part whose name holds
   "Build" (or "Write the tests"), "Run the tests" (or the lesson's own run section), "Going deeper", "Where this shows
   up next"; keep "@box At work".
   - Keep step numbers. Each build step's heading carries `sim=K`. If a number must move, change no other file: list
     every citation in your report (search `lesson:NN#step-`, "Lesson NN, Step" and "Lesson NN Step" in every
     reference/lessons/*/lesson.md, reference/fixits/, the course's frg/include and frg/tests, and
     reference/engine_reference/). Do the same for a figure, table or step another page cites that you drop.
   - Figures: keep those that show a thing; drop any that draws the order of a function's checks. New figures go in
     diagrams.py through svgkit.

6. **Traces.** Every code block on the page is a trace in renders/traces.cpp (markers: maintainer/tools/
   trace_support.hpp) or is listed in renders/variants.py NOT_CODE with the reason it cannot run (GLSL is checked
   against the rendered file; arithmetic by a trace). Each trace comment, further case, By-hand answer and Deeper
   number has a check: CHECK for the answer, WRONG with a variant in VARIANTS for "a version that does X", COMPILES for
   what cl says (its C-number and words).
   - A wrong version of a function your lesson's answer defines changes the answer's file:
     `('name', 'answer:src/Core/Log.cpp', 'old text', 'new text')`; 'refimpl' only for earlier lessons' functions.
   - In a wrong-version build every CHECK line is skipped: a call the trace needs goes on its own line; CHECK only
     reads results.
   - Traces that need a GPU use lavapipe through the engine's own API; set-up lines the page introduces in words end
     in `//~`. A trace whose result depends on the messenger runs under the one the page names: "in the tests"
     (StopReportedCalls in frg/tests/GpuDevice.hpp returns VK_TRUE: the layer stops the call) or "in an app" (FRG's
     messenger returns VK_FALSE: the call goes on).
   - traces.cpp builds with cl: no POSIX calls (`_putenv_s`, `<io.h>`); a child process is CreateProcessA with a
     hand-built environment block, never `_spawnve` with an environment (the UCRT crashes about one run in two).
   - A 'clang++' fifth field in a COMPILES entry is backing only; no 'g++' entry.
   - Run `python3 maintainer/tools/heavy.py python3 maintainer/tools/traces.py NN` until ALL HOLD. If a
     comment is wrong, the page is wrong: fix the page. Every CHECK must bite: run it against a wrong version or the
     old text, keep the evidence as SCR/bite.out. The last traces run is on the final files, never a bite run. If your
     traces read another lesson's page or outputs, say so in the report.

7. **Fixit NNa.** `python3 maintainer/tools/heavy.py python3 reference/verify_fixits.py
   course NNa` must print ok (it works on its own copy of the course). Bring page.md to the Windows
   runs and to rules 1, 3, 4 of the fourth shape; write `TestEngine.bat N`, not `TestEngine N`. A fixit shows on the
   page whose lesson.md has `@fixit NNa` (usually NN+1): grep, and rebuild that page too.

8. **Build and check**, each as `python3 maintainer/tools/<tool> NN`:
   - `build_one.py NN`, and the same for the page that shows your fixit: fix every refusal.
   - `style4/blockscan.py NN`: ok.
   - `style4/leaks.py NN`: 0 for engine, testing and app lessons; a shader lesson reports its count, not a target.
   - `style4/shipscan.py NN`: judge each hit. Then `ship_one.py NN`, and read each shipped copy.
   - `python3 maintainer/tools/style4/words.py work/scratch/style4w-NN/old.html <the new page>`: required
     reading falls by about half for an engine, testing or app lesson; a shader lesson's by what rules 1 and 8 remove.
   - From work/scratch: `python3 maintainer/tools/style4/prescan.py NN >
     work/scratch/style4w-NN/prescan.out`.
   - `python3 maintainer/tools/linuxlines.py --out work/scratch/style4w-NN/ll --sizes
     work/scratch/style4w-NN/ll/sizes.tsv NN` (always both options: the defaults overwrite the shared lists).
   Fix each line prescan and linuxlines print, or justify it in one line in the report. The built page must not
   contain "1.3.275": lesson.py adds its LAYER_NOTE ("These messages are from validation layer 1.3.275, on Linux")
   under a block in that layer's layout.

9. **Report** in work/reports/win/NN-WRITER.md: words before -> after; scripts converted (old ->
   new, what each measures, the Linux-vs-Windows differences by cause); cmpsim differences; the traces.py summary
   (traces, checks, wrong versions, compile checks) and bite.out; step numbers moved and their citations; terms taught
   here from zero that a later lesson teaches fully; what cannot be verified here and how the page says so; prescan and
   linuxlines verdicts; what you need from the coordinator, with evidence. Hand back at most 8 lines: words before ->
   after, ALL HOLD or not, leaks, build ok, blockers. A reviewer who did not write your page reviews it next
   (style4/WIN5-REVIEW.md); you fix what they find.

## The text

Windows (W1, W3-W5, W8):
- This machine is named as above, only the parts the passage needs.
- Commands are the Windows ones. No `(Linux: ...)` line, no "Linux is no longer tested", no Linux/Windows comparison
  (localtime_r vs localtime_s, /proc, "argv is UTF-8 on Linux"): say what Windows does, measured. A sentence whose only
  point was a Linux difference goes. No layer-1.3.275 comparison of any kind: drop it.
- Compiler words on a page are cl's, with its C-number and "MSVC 19.51" named once nearby, from a COMPILES entry or an
  .out. GCC's words go. No page compares cl with Clang or g++. If cl does not do what the page said GCC did, the page
  says what cl does, measured; a point that rested on a GCC-only warning is kept only if something true here backs it
  (a test, a /W4 warning you measured), else say "checked only by reading".
- Every output, count and size comes from a Windows run (renders/*.out, sim/, fixits/NNa/broken.txt). A number you
  wrote by hand from a sim you check against the new sim/*.txt.
- What cannot be verified here (a real GPU, another compiler, `--headless_surface`: see DECIDED (a)) is said
  plainly, once, where a claim needs it.

The fourth shape, as the reviews of 01-40 enforced it:
- A definition agrees with the lesson that defines the thing fully (TERMS.md names it). A thing an earlier lesson
  taught is named as taught there, never presented as new. A name is used only after it is introduced.
- Every Vulkan, GPU or C++ word in required reading is taught, re-explained, or given the minimum with a pointer to the
  lesson that teaches it; a hover definition alone is not teaching. A C++ tool gets a "Need a reminder?" box of three
  or four lines, which never gives part of the step's answer.
- Every build step, quick ones included, has its two-line contract; more detail goes in a further case, a By-hand
  question or a Deeper box (shader lessons: no contract, no rule 7).
- Every claim of behaviour has a run behind it, and its check tests the whole sentence ("handle 1 leaks" checks that
  handle 1 is never destroyed). A By-hand answer is checked at the exact point its question names. "Only X follows
  from a test": find the test (file:line) for X and the absence of one for the other.
- Every requirement a test or spec checks is visible in the task, a trace, a further case or a By-hand question. Before
  you cut a sentence as a repeat, check the other place says all of it.
- Say only what the learner sees: a warning TestEngine does not print is "in build/build.log", with the compiler named.
- "Measured" only when a kept run measured it; arithmetic is called arithmetic. A Deeper-box number needs a kept run
  too. Say which tool measured each number (shadertool, or a numpy script). shadertool's `--strict` only turns a
  validation error into a non-zero exit; it checks no picture.
- Before you say what another lesson is about, or cite its step, open it.
- Name every table column and every parameter. Nothing unexplained in a trace: no bare test macros, no test-only types
  not introduced in code just before. Each sentence of a story narrows one level. A step holding several ideas is split.
- Quote a message whole, not "..." in front of it. A bare <word> in prose vanishes as an HTML tag: read the built page.
- lesson.md prose lines stay within 120 characters (front matter, @image, table rows and code aside).
- Two facts four lessons got wrong: the push-constant block declares the members up to the last one it reads, in order,
  never "every member" (point at Lesson 04, Step 1). Coherent memory removes only the flush and the invalidate; the
  GPU's writes still need a barrier to VK_PIPELINE_STAGE_2_HOST_BIT with VK_ACCESS_2_HOST_READ_BIT, then the fence and
  the wait (point at Lesson 16, Step "order").

Shader lessons (43, 44, 46) also: every @question's number is measured or derived by a trace; every @practice spec
holds against the answer shader (re-render in SCR); every mistake an answer names is measured by turn/variants.py and
its .out; every cited engine or app lesson step is checked against that lesson as it is now.

The validation layer 1.4.357 (facts pages got wrong):
- Name the layer version beside any quoted layer output. One message ID is reported at most 10 times by default, so a
  count of exactly 10 may be capped. A message may be lavapipe's, not the layer's; FRG files every messenger message
  under "Validation" (refimpl.cpp:3702).
- Under the tests' messenger a reported create returns VK_ERROR_VALIDATION_FAILED_EXT and makes nothing; a measuring
  program's VK_FALSE messenger lets the call reach the driver. Any "made it anyway", "drew anyway" or "the layer said
  nothing" names the messenger and matches that run.
- Synchronization validation reports no shader-access hazard unless `syncval_shader_accesses_heuristic` is on (FRG
  sets it; a plain-Vulkan measure program must set it itself). It judges a shader by its loads and stores, never by
  `readonly`/`writeonly`.
- A reason a mutation fails ("the layer reports ...") is in that mutation's own kept output.
- Specification quotes are the 1.4.357 text (Vulkan-Docs tag v1.4.357), or the page names the version (some pages cite
  1.4.367 on purpose).
- Test descriptions and header comments that say what the layer or GPU did are checked against a 1.4.357 run; a wrong
  one goes to the coordinator with the exact replacement and the run line.

Found by earlier reviews; check each before you hand back:
- Say which check catches a mistake: a test, a .noship run, or sanitize. If nothing the learner runs checks it, say
  "checked only by reading".
- Evidence never stays in SCR: move it to renders/ (or fixits/NNa/) and cite it there. A page or hint cites only files
  the learner has.
- Measure in the learner's state at that step, not with the whole engine: later functions are missing and TestEngine
  isolates each test, so a crash shows as one CRASHED test (Lesson 15's renders/stepstate.py makes such a state).
- Crash words: say what the learner sees and gloss it once. doctest prints `SIGSEGV - Segmentation violation signal`
  for an access violation (0xC0000005); 0xC0000374 is heap corruption; a division by zero is "Divide by zero error"
  (0xC0000094). MSVC's std::mutex locked twice on one thread throws: a crash, not a hang.
- std::source_location::file_name() and argv[0] hold backslash paths (C:\...\x.cpp) on Windows: examples use them.
- Outputs a learner opens: no Python True/False (print yes/no or a sentence), no maintainer path, no account name
  (C:\Users\<name>, AppData), no maintainer/tools or heavy.py names.
- Timings: run with heavy.py --alone, say how many runs, and word a comparison so it holds across sessions. Never claim
  what a cached shader does; never set MESA_SHADER_CACHE_DISABLE.
- Lavapipe prints its machine code (GALLIVM_DEBUG=asm) only when shadertool has a console window of its own
  (reports/win/13-WRITER.md).

## Known for 41-101 (line numbers as logged; they may have moved)

- 41: the page's Linux lines (`Run TestEngine.bat 41 (Linux: ./TestEngine.sh 41)`, a g++ warning at :190).
- 45: lesson.md:105 says the `sample` qualifier needs sampleRateShading "(not measured)": now measured
  (reports/p40/P40.md: the old tool gave 08740 "Capability SampleRateShading"; the current one passes): DECIDED (b).
- 47: lesson.md:134 and make.out:43-56 describe a Linux shader cache folder: this lavapipe keeps none. Remeasure.
- 48: lesson.md:152 cites VUID-VkImageViewCreateInfo-image-01762, a 1.3.275 comparison: it goes (1.4.357: image-12397).
- 59: answer Command.cpp:149 and lesson.md:552 `~VkCommandPoolCreateFlags{bit}` give cl error C2397 (narrowing), so
  resim fails; `VkCommandPoolCreateFlags(bit)` passes checkstage (reports/prep/B.md). The answer is the coordinator's.
- 62: the "no barrier" sums are undefined on purpose: quote this machine's or none.
- 66: lesson.md 109-116, 127, 131-132, 145-147 contradict Lesson 36 Step 7 (a NONE destination with an ALL_COMMANDS
  signal is enough: reports/win/36-REVIEW.md) and cite a 1.3.275 run; frg/tests/Test66Barriers.cpp:70-74 says the same
  (coordinator's: read the test before proposing).
- 66a, 67a, 68a, 70a: the course's fixit main.cpp comment "Layer 1.4.357 checks ... ; 1.3.275 always checks them."
  (coordinator's: give the exact edit). Apps/56a/README.md:83, 57a:89, 57b:109 name layer 1.3.275 (coordinator's).
- 74: measure74.cpp reads /proc/meminfo: NEEDS-PORT (`using childprobe::Meminfo;`, winport/README.md).
- 76: no sparse binding on this lavapipe: its apps cannot run here. 80: the timing test fails on lavapipe.
- 78 (:168), 79 (Step 11; :160, 163, 573, 616-633, 640-685, 722, 724-731; mutations.py's 'win32: export/import off
  Windows'; renders/mutations.out:30-31 old test title; reports/win/END-B-REVIEW.md "Re-check" S3, S4, S7), 88 (:258):
  pages out of step with the engine since END-B. 79 needs a Windows resim.
- maintainer/tools/evidence/ keeps Linux-era outputs that some pages quote (l59b, l60b, l61b, l72b, l73B,
  l74b, l78b, l79b, l80B, l81, l88, l101b, review*): each one your page quotes is rerun here into renders/, or the
  claim goes.
- VUIDs: vuidcheck.py finds one VUID missing from the registry in 48, 78 and 87 (6 December); VUID-TODO.md says what
  each became (78: Robustness2 EXT -> KHR; 87: 1.4.357 has no pSizes rule). Its 76, 95 and 101 items show none now.

## DECIDED BY THE LEARNER (6 December 2026)

(a) **Window renders: a real window.** window.sh is in 56 57 58 62 68 70 71 75 76 77 83 85 86 90 95 96 97. This
machine's lavapipe has no VK_EXT_headless_surface (the Windows loader offers VK_KHR_win32_surface), so
`--headless_surface` cannot run here. Instead:
- sh2py.py converts window.sh to runs with `--window` in a GLFW build (refapp.py `glfw=True`: GLFW 3.4 compiled from
  the course's shadertool/third_party/glfw). Each run opens a window on the desktop for its frames; the capture is
  taken from the frame's swapchain image before the present, and shadertool checks it as before (reports/prep/W.md:
  62, 85 and 120 pass their specs, 0 validation errors).
- The learner's command is `RunApps.bat NNx window` (the course's RunApps.bat, 6 December): it builds GLFW once into
  Apps\.frg\glfw, builds the framework and the app with it, and runs the app with `--window`. Without the word
  `window` the build has no GLFW and `--window` is refused with "this build has no window support: it was built
  without GLFW (RunApps.bat NNx window, or RunProject.bat NAME window, builds one with it)". A page that shows a
  window run gives that command.
- Every number from a window run is measured here: a Win32 surface on lavapipe gave 3 swapchain images where the old
  Linux runs gave 4, so no image count, present mode or surface format is copied from an old output.
- `--headless_surface` stays in the engine; a page says once, where it needs it, that it cannot run on this machine.

(b) **shadertool turns on sampleRateShading.** The course's shadertool (shadertool/src/main.cpp, 6 December) enables
sampleRateShading when the GPU offers it; lavapipe does. A shader with interpolateAtOffset, interpolateAtSample,
interpolateAtCentroid, gl_SampleID or a `sample` input now passes --strict (reports/p40/P40.md: exit 0, 0 validation
errors; every 02-40 render unchanged). A shadertool.exe built before 6 December lacks it: build it fresh in your course
copy. Lessons 39 and 40 keep their first-order shift (it was measured before the change, and their pages describe
what was run).

(c) **fork/waitpid programs: winport/childprobe.hpp.** 96 render programs in 59-154 run each probe in a fork()ed child
under alarm() and waitpid it; 74's reads /proc/meminfo. Port each with maintainer/tools/winport/childprobe.hpp
and the standard edit in winport/README.md (copy the header into renders/; sh2py.py then says READY). Its output
words differ where the platform differs (README "What changes in the output": an access violation is "exception
0xC0000005", not "signal 11"); a page quotes the Windows line. "the process never ran the probe" is a port fault,
never a measurement: fix the port.

## Not for writers

maintainer/tools/endcheck/endcheck.py runs a batch's end checks: the coordinator's tool.
