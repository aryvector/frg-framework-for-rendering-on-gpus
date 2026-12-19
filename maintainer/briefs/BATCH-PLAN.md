# Batch plan for Lessons 41-101 (prep item E, 6 December 2026)

Nothing here starts until the learner says "Start working on x-x lessons", and then only that range.
App lessons 102-154: shape decided by the learner on 14 December (maintainer/RULES.md, WIN5-BRIEF.md step 5); a batch still starts only on "Start working on x-x lessons".

Source: style4/page-sizes.tsv (words in lesson.md today, before the rewrite).

| Range | Lessons | Words now | Avg | Shader lessons | .sh files | Pages over 15,000 words |
|---|---|---|---|---|---|---|
| 21-40 (after rewrite) | 20 | 164,408 | 8,220 | 9 | 0 | none |
| 41-101 | 61 | 646,844 | 10,604 | 22 | 185 | 57 58 59 64 71 77 83 85 86 90 95 96 97 |
| 102-154 | 53 | 651,872 | 12,299 | 32 | 179 | 20 pages |

## Batches and commits

The repo tracks course/ (the live course; course is a
junction to it) and reference/ (the bundle; reference is a junction to it). No zips, no batches/ folder.

| Batch | Lessons | Words now | Tag |
|---|---|---|---|
| 5 | 41-50 | 74k | lessons-41-50 |
| 6 | 51-60 | 107k | lessons-51-60 |
| 7 | 61-70 | 116k | lessons-61-70 |
| 8 | 71-80 | 118k | lessons-71-80 |
| 9 | 81-90 | 119k | lessons-81-90 |
| 10 | 91-101 | 112k | lessons-91-101 |

Each finished batch: one commit and one annotated tag. endcheck's git step checks that what git would commit under
course/ is the checked snapshot, byte for byte, and that reference/ holds no .tmp and no account name, and prints
the commands; the coordinator runs them after reading the summary. Between `git add` (and any `restore --staged`)
and `git commit`, the coordinator runs `endcheck.py ... --steps staged` (read-only): what is staged under course/
must be the snapshot, a later lesson's file may be staged as HEAD has it, and page B+1 must show fixit Ba. The tag
message is the batch's STATUS file (item 9): `git tag -a lessons-AA-BB --cleanup=verbatim -F STATUS-AA-BB.md`, so
its '#' headings survive. Nobody else commits, tags or pushes.

## Rules

- Six agents at once. One writer per lesson; queue order inside a batch: biggest page first, so the long ones do
  not finish last. A page over 15,000 words keeps its writer for the whole lesson (no second lesson queued on it).
- Overlap: start the next batch's writers only after endcheck's snap and rebuild steps are done (about 35 s), while
  the other end checks run. The site step leaves out the pages, renders/NN and fixit/NN of later lessons. The git
  step does not: if a new writer has already written into the course, it lists those files and says NOT OK. If it
  lists only later lessons' files, the coordinator may commit with them unstaged (`git restore --staged -- PATH`
  after `git add`) and say so in the STATUS file. reference/ is not compared: unstage there, the same way, what the
  next batch changed. The coordinator's own edits for the next batch (frg/, engine_reference/, Apps/ and the rest
  of "The coordinator's" list in WIN5-BRIEF) wait until the git step and the staged step are done: item1 and verify
  read the live frg/include and the live bundle, and the git step has no rule for those files (TR2 G2).
- Reviewers: engine lessons one reviewer each, as before. Shader lessons: TWO shared shader reviewers (41-101 has
  22 shader lessons; one shared reviewer made 33-40 queue), each keeping its own lessons for re-checks.
- Before a batch starts: `checkstage.py work/scratch/style4w-NN/cs reference/lessonkit NN` for its engine
  lessons, `linuxlines.py` lists (style4/linux-lines/NN.txt) handed to each writer, sh2py.py for its .sh files
  (see the writer brief).
- 48 also: with Image::Create missing, `TestEngine.bat 27` to `47` name the lesson asked for and `48` on name Lesson
  48 as the lesson to write it, but Lesson 26 writes it (page Step 19, answer Image.cpp:450): every.tsv gives it to the first test that calls it
  (reports/prep/TF-B.md). Fix with Lesson 48: a Lesson 26 test that calls Image::Create, or an override in
  frg/tests/MissingReport.cpp; then rerun `TestEngine.bat 48` with Image::Create removed.
- Known items waiting for their lesson's writer: 48 (page :152 VUID only in 1.3.275), 59 (Command.cpp:149 and
  lesson.md:552 `~VkCommandPoolCreateFlags{bit}`: MSVC C2397), 66 (and frg/tests/Test66Barriers.cpp:70-74 vs Lesson
  36 Step 7), 66a 67a 68a 70a (comment comparing with layer 1.3.275), 41 (page's Linux lines), 45 (:105 `sample` needs
  sampleRateShading "not measured": now measured, P40), 47 (cache folder),
  76 (sparse binding), 80 (timing), 78 79 88 (pages out of step with the engine), 104 109 (answers print 1.3.275),
  55 (lesson.md:563 says the shader cache keeps compiled code; on lavapipe here it keeps nothing: Lesson 47 Step 6,
  47-WRITER.md), 95 96 (95/lesson.md:140-142 and 898-901, 96/lesson.md:140-141 say Lesson 42's Create refuses a
  device a DeviceFeatureSet made; it accepts one: 42 answer BindlessTable.cpp:71-72, traces.cpp:381-385, 42-REVIEW G9).
  72 113 (8 Dec, batch 6: Lesson 52's test frame is taught in Step 7 now, FRG_REQUIRE_GPU_SUPPORT in Step 1: change
  "Lesson 52, Step 8" -> Step 7 and Step 9 -> Step 1, links `lesson:52#step-8` -> `#step-7`: 72/lesson.md:227;
  113/lesson.md:490, 492 (Step 9), 499, 514, 612, 620 (Step 9), 698. 52-COORD.md). 112 (Apps/112a/README.md:105,
  112b:86 say no window was opened on this machine; window runs work: fix as Apps/56a/README.md:62, 56-COORD.md).
- Engine lines naming layer or registry 1.3.275 (P41, 6 Dec; Lessons 01-40's were fixed then), one line per lesson:
  - 49: frg/include/Formats/Formats.hpp:83 (the format table "from the 1.3.275 registry": a source fact; keep if true).
  - 50: frg/include/Formats/FormatTable.hpp:4-5 (generated from the 1.3.275 registry: a source fact; keep or regenerate).
  - 61: frg/tests/Test61Secondary.cpp:312 ("No output is kept from layer 1.3.275").
  - 66: frg/tests/Test66Barriers.cpp:72 (layer 1.3.275 reported a hazard at every present).
  - 67: frg/include/FrameGraph/RenderPass.hpp:153; frg/tests/Test67RenderPass.cpp:85, 329.
  - 87: frg/include/Rasterizer/TransformFeedback.hpp:79; frg/tests/Test87TransformFeedback.cpp:332 (02362, 1.3.275's name).
  - 92: frg/tests/Test92MeshletStats.cpp:288 (layer 1.4.357 reports it, 1.3.275 does not).
  - 104: frg/include/Rasterizer/ConservativeRasterization.hpp:49, 60; frg/tests/Test104ConservativeRasterization.cpp:144.
  - 106: frg/include/GpuDriven/SceneUpdate.hpp:95; frg/tests/Test106SceneUpdate.cpp:205 (the 1.3.275 and 1.4.357 registries).
  - 109: frg/include/Debug/LayerTools.hpp:14, 19, 121-123, 125, 132; frg/tests/Test109LayerTools.cpp:31, 38, 65, 187, 229,
    255, 278, 342, 346, 363.
  - 114: frg/include/RayTracing/AccelerationInputs.hpp:50; frg/tests/Test114AccelerationInputs.cpp:41 (a quote of the
    1.3.275 specification: check it against 1.4.357's).
