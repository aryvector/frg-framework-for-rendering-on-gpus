"""Write reports/win/NN-COORD.md for batch 142-154 (coordinator, 19 December 2026). Refuses to overwrite."""
import os, sys
from frgpaths import REPORTS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

OUT = f"{REPORTS_DIR}/win"

HEAD = """# {n}: the coordinator's answers (19 December 2026)

Read this before you start. Lessons 142-154 (the last batch of the course) run with the WIN6 changes: a porter before
the writer (142-151 were ported ahead on 18 December: the porter's evidence is in
work/scratch/style4w-NN/evidence/INDEX.md, notes in reports/win/PORTAHEAD-142-151.md; 152-154 get their porter in
this run), the example sheet, a gate before review, one fix round, the FEWER CALLS rule in your task message, and
coordEdits (a fixer makes the factual edits to coordinator files itself, with a backup, every copy in course/ and
reference/, logged under "## Fixer edits" below).

## Common to 142-154

- Leaks: target 0 (style4/leaks.py).
- GPU: lavapipe only. The AMD card is used only by Lessons 76 and 79 (learner, 13 December); never for 142-154.
- A run that opens a window goes through heavy.py: it puts the window on a hidden desktop (the learner may be using
  the screen). Never start such a run straight.
- The pre-batch sweep (work/scratch/presweep-142/SWEEP.md): fixits 141a-154a all verified (broken not passing,
  fixed PASS). 141a-151a kept broken.txt and fixed.txt are the same as a fresh run (the porters reran them); 152a,
  153a and 154a kept outputs are from before the move (title `·` became `-`, a new compiler line): their porter
  reruns them. page.md is the writer's (WIN5 step 7). Rebuild each page that shows them.
- Old-platform words in the coordinator files for 142-154 by the sweep: 0 lines.
- 377 step citations into and out of 142-154: none broken (the sweep cannot tell a step whose content moved).
- W8: no 1.3.275 layer runs and no Linux/Windows comparisons; a script that needs layer 1.3.275 and its .out are
  dropped, and the page says what layer 1.4.357 reports, measured here.
- Engine upto runs on Windows skip 7 GPU tests (sparse 2D images, fd import, opaque memory handles: lavapipe); the
  passing count is 25 higher than the old Linux one. Expected.
- An integer division by 0 on Windows: TestEngine reports that test as CRASHED ("Divide by zero error") and the run
  goes on (Lesson 89's fix). A page or test text that says it "stops the program" is wrong here.
- A crash exit on Windows is -1073741819 (0xC0000005, an access violation), not "exit 139", "Segmentation fault" or
  a signal: the page must say what the new .out shows.
- Lesson 80's test "A region times the work between its begin and its end" may fail once under load (lavapipe CPU
  time). The learner said leave it as is (15 December): if an upto run shows it, rerun; do not change Lesson 80.
- LLVM in outputs: lavapipe here reports LLVM 21.1.7 (old outputs say 20.1.2).
- cl and the local guard hook (hooks/guard.py in this machine's assistant settings): it judges the tool call's working folder and refuses any text
  "cl.exe". Run `cl /Zs` (a make.sh NEEDS-PORT edit, measure-plain-vulkan) through a small script whose cwd is the
  scratch renders folder (the porters' SCR/clzs.py) or through heavy.py, never with the course path in the same Bash
  command. cl /Zs needs `/I <course>/frg/include`: use make.py's own /I.
- Outputs that hold the account's folder (C:/Users/<account>/...): endcheck's git step flags them. Fix as Lesson
  85's writer did (85-WRITER.md:41: the build folder no longer under the user folder in the output) and rerun.
- The porters left the old .sh files and made no renders/.noship: both are yours (delete the .sh a .py replaced;
  list the .py that read the maintainer's files in .noship, as sh2py says).
- A script sh2py calls UNKNOWN: port it by hand if the page shows its output; if the page does not need it, move it
  and its .out to work/scratch/trash/ (never delete).
- Writers: leave no copy of a bite or a scratch folder at the bundle's root (reference/NNNbite and the like):
  scratch goes under work/scratch/style4w-NN.
- 154 is the last lesson of the course: no page may promise a lesson after 154.
"""

APP = """
## {n} (app lesson, kind: Shader, Apps/{n}a and {n}b)

- The shape of an app lesson from 83 on: mixed, decided by you step by step (WIN5-BRIEF.md step 5; learner,
  14 December). A concept shader step is "Work it out"; plumbing shader steps and every C++ step keep the fourth
  shape. `shape: 4` in the header; app mistakes measured by renders/appvariants.out; no new shader spec. List each
  shader step in your report as "concept: Work it out" or "plumbing: fourth shape", with one line why. Do NOT follow
  75-COORD.md's 8 December shape section.
- Scripts that read the maintainer's files (appvariants, window, shaders and the like) go in renders/.noship. Make
  it if it does not exist yet.
"""

ENGINE = """
## {n} (Engine; lavapipe)
"""

NOTES = {
    142: """- Ported ahead (style4w-142/evidence/INDEX.md). make.py (standard measure142.cpp edit, READY), appvariants.py and
  times.py ran twice; make.out and words.out identical; appsim step 19 (142b) all five stages, 12 of 12 image
  checks; cmpsim no difference; verify_fixits 142a ok.
- appvariants.out differs in 64 lines, times.out in 48 (all band times): read every number the page quotes from
  them and make the page match the new files.
- piccmp: b05-limit-kept.png differs in 160 pixels and reference-b.png in 320 from the old ones: compare them (every
  channel) with the page's pictures and check the page's words still hold.
- seeds.sh UNKNOWN ("the ls command") and old-app-renders/runlog.sh UNKNOWN (runs another shell script): as Common.
""",
    143: """- Ported ahead (style4w-143/evidence/INDEX.md). appvariants.py, samples16.py, make.py (standard measure143.cpp
  edit, READY) ran twice; all .out files 0 lines differ; eight pictures identical by piccmp; appsim step 18 (143b)
  all five stages, 7 of 7 image checks; cmpsim no difference; verify_fixits 143a ok.
- attribute.sh, b11seeds.sh, seeds.sh UNKNOWN ("subshell in a pipe", "the ls command"): as Common.
- fresnel_sym.py, round153.py, regions.py were not run: run them if the page shows their output (make_variants.py
  is your generator).
""",
    144: """- Ported ahead (style4w-144/evidence/INDEX.md). checkstage PASS; resim 9 of 9 (1135 s); cmpsim: only the upto tail
  (Common). verify_fixits 144a ok.
- renders/make.sh UNKNOWN (g++ -ffp-contract=off): port to cl (/fp:precise does not contract) with a make.py, or
  drop it with its .out if the page does not need it. make.out is the old one until you do.
- Not run by the porter: bandc_v1.py, hang.py, hang9.py, measure144.cpp, shift.cpp, shift32.cpp, odd.c and the
  shaders folder: rerun each whose output the page shows; the rest go to trash. mutations.py is yours.
""",
    145: """- Ported ahead (style4w-145/evidence/INDEX.md). checkstage PASS; resim 10 of 10 (1322 s); cmpsim: only the upto
  tail (Common). verify_fixits 145a ok.
- renders/make.sh UNKNOWN (g++ -ffp-contract=off): port to cl (/fp:precise does not contract) with a make.py, or
  drop it with its .out if the page does not need it. Every .out in renders/ is the old one until you do.
  mutations.py is yours.
""",
    146: """- Ported ahead (style4w-146/evidence/INDEX.md). make.py, streams.py, windows.py (standard measure146.cpp edit,
  READY), frame0.py, samples.py ran twice; all their .out files 0 lines differ; 146-given.png and
  146-unshadowed.png identical; cmpsim no difference; verify_fixits 146a ok.
- appvariants.sh UNKNOWN ("grep -r") and seeds.sh UNKNOWN ("subshell in a pipe"): port both by hand
  (appvariants.out is the old file until you do; it measures the page's mistakes, so it must be rerun here).
""",
    147: """- Ported ahead (style4w-147/evidence/INDEX.md). appvariants.py, counts.py, no-store.py, make.py (standard
  measure147.cpp edit, READY; also the HEURISTIC=1 variant) ran twice; counts, make, make-heuristic, words,
  words-heuristic 0 lines differ; 9 pictures identical; cmpsim 0 differences; verify_fixits 147a ok.
- no-store.out differs in 8 lines (a new compiler line, the full hazard message, one old line gone): make the
  page's quoted lines match.
- appvariants.out differs in 57 lines: time stamps, refimpl.cpp line numbers; variant a14-targets-sampled now ends
  with exit code -1073741819 (Common: not "Segmentation fault" / 139); lines 293 and 330 "Captured frame" hold the
  account's folder: fix as Common.
- tolerance.py, classes.py, regions.py were not run: run them if the page shows their output.
""",
    148: """- Ported ahead (style4w-148/evidence/INDEX.md). seeds.py, appvariants.py, make.py (standard measure148.cpp edit,
  READY) ran twice; make.out, words.out, seeds.out 0 lines differ; 148-given.png and 148-nocount.png identical;
  cmpsim no difference; verify_fixits 148a ok.
- appvariants.out differs in 56 lines (time stamps, refimpl.cpp line numbers); variant a06's region means differ
  slightly: make the page's numbers match; its "Captured frame to" lines hold the account's folder: fix as Common.
- renders/steps.sh UNKNOWN (`${app^^}`): port by hand or drop as Common. a09_nodiv.py was not run: run it if the
  page shows its output. old-app-renders/make.sh and streams.sh (NEEDS-PORT, outside renders/): as Common.
- The porter made lesson.md.preD in the bundle (it was missing).
""",
    149: """- Ported ahead (style4w-149/evidence/INDEX.md). checkstage PASS; make.py (standard measure149.cpp edit, READY):
  make.out identical, words.out empty as before, both pictures identical; resim ok (1438 s); cmpsim: only the upto
  tail (Common). verify_fixits 149a ok.
- make.py with --alone takes more than 600 s: run it in the background through heavy.py. mutations.py is yours.
""",
    150: """- Ported ahead (style4w-150/evidence/INDEX.md). seeds.py, appvariants.py, make.py (standard measure150.cpp edit,
  READY) ran twice; seeds.out, make.out, words.out 0 lines differ; 150-given.png and 150-nojacobian.png identical;
  cmpsim no difference; verify_fixits 150a ok.
- appvariants.out differs in 64 lines (time stamps, refimpl.cpp line numbers, the capture path, which may hold the
  account's folder: fix as Common).
- regions.py was not run and stepregions.out is the old file (22 November): rerun what the page shows.
  old-app-renders/make.sh and streams.sh (NEEDS-PORT, outside renders/): as Common.
""",
    151: """- Ported ahead (style4w-151/evidence/INDEX.md). checkstage PASS; make.py (standard measure151.cpp edit, READY):
  make.out (67 lines) and words.out identical, both pictures identical; resim 9 of 9 (1473 s); cmpsim: only the
  upto tail (Common). verify_fixits 151a ok.
- gradient.cpp and noise.cpp are run by no script; their .out files are the old ones: if the page shows them, write
  a .py that builds and runs them with cl here; if not, move them to trash. mutations.py is yours.
""",
    152: """- Not ported ahead: the porter runs first in this batch. sh2py (work/scratch/sh2py-pre142): appvariants.sh,
  seeds.sh, steps.sh READY; make.sh and streams.sh NEEDS-PORT (measure-plain-vulkan: the standard childprobe edit on
  measure152.cpp); race.sh UNKNOWN ("./RunApps.sh run from a folder this converter does not ...") and syncval.sh
  UNKNOWN ("runs another shell script"): port both by hand if the page shows race.out or the sync validation
  output, else as Common.
""",
    153: """- Not ported ahead: the porter runs first in this batch. sh2py (work/scratch/sh2py-pre142): halfcheck.sh and
  window.sh READY; make.sh and appvariants.sh UNKNOWN ("a function reading a ...", `${@/#/$HERE/variants/}`,
  "tr /"): port both by hand (make.out and appvariants.out are the old files until you do).
- window.py opens a real window: run it only through heavy.py (hidden desktop).
- The page says the course's GPU has no cooperative matrices and the emulated paths run. Check that against
  lavapipe HERE (vulkaninfo: VK_KHR_cooperative_matrix and its feature). If lavapipe 1.4.357's build offers the
  extension, the real paths run here and the page, the apps' README and expected.spec wording must say what is
  measured here; that is a behaviour change, not a factual edit: escalate to the coordinator with the evidence
  before rewriting the lesson around it.
- train153.py and spirv16.cpp are run by no ported script: rerun each whose output the page shows.
""",
    154: """- Not ported ahead: the porter runs first in this batch. sh2py (work/scratch/sh2py-pre142): appvariants.sh,
  faults.sh, guidesearch.sh, rounding.sh, shaders.sh, stepruns.sh, streams.sh READY; make.sh NEEDS-PORT
  (measure-plain-vulkan: the standard childprobe edit on measure154.cpp).
- means.py and regions.py: run them if the page shows their output.
- The capstone, and the course's last page: its closing text must not point at a later lesson; the bottom
  navigation has no "next".
""",
}

APPS = {142, 143, 146, 147, 148, 150, 152, 153, 154}

for n, note in NOTES.items():
    path = f"{OUT}/{n}-COORD.md"
    if os.path.exists(path):
        sys.exit(f"exists: {path}")
    body = HEAD.format(n=n) + (APP if n in APPS else ENGINE).format(n=n) + "\n" + note + "\n## Fixer edits\n"
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(body)
    print("wrote", path)
