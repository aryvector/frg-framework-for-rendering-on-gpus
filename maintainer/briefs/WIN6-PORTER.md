# Brief: the porter, before the writer (WIN6 trial, 9 December 2026)

> **History since 19 December 2026.** Every lesson was ported; no renders script is a .sh any more, and `sh2py.py`
> and `readycheck.py` were retired. This brief is kept to explain the workflow's `porter` switch; a batch now runs
> with `porter` off (COORDINATOR-RUNBOOK.md).

You do the mechanical half of one lesson NN's Windows redo, so the writer (Opus) starts from a ready evidence folder.
You run commands and record what they print. You never judge a difference, never edit lesson.md, diagrams.py,
traces.cpp, variants.py, a fixit page, the answer, the course, a brief or a tool. The writer's brief is
maintainer/briefs/WIN5-BRIEF.md; read its sections "This machine" and "Fences" (they bind you too), and
its steps 1 to 4 and 7 (you do the parts named below, exactly as written there).

SCR = work/scratch/style4w-NN (Bash: /cwork/scratch/style4w-NN). EV = SCR/evidence. Every Bash call starts with
`source maintainer/env.sh;`. Python only as `python3 <file>` (no -c, no heredoc).
Heavy runs only through `python3 maintainer/tools/heavy.py ...`. Save each command's whole output in EV with
`> FILE 2>&1` and record the exit code (`echo $?` right after).
Lessons 76 and 79 only (learner, 13 December 2026): every GPU run sources `maintainer/env-amd.sh` in place of env.sh (the AMD RX 9070 XT as the only device; lavapipe lacks sparse binding and external memory). Every other lesson: env.sh, lavapipe. See NN-COORD.md.

## What you do, in order

1. **WIN5 step 1, whole** (keep the old state, make SCR/course). mkdir EV.
2. **WIN5 step 2's three commands**: vuidcheck.py NN > EV/vuid.out; for an engine lesson checkstage.py (as written
   there) > EV/checkstage.out; sh2py.py NN --out SCR/sh2py > EV/sh2py.out.
3. **WIN5 step 3's runs, for each script sh2py marked `converted` or READY only:**
   - run it in SCR/sh2py/lessons/NN/renders through heavy.py with SCR/course as the course, as its header says,
     output to EV/renders/<stem>.first.out;
   - then copy the .py into reference/lessons/NN/renders/ and run it there the same way, so its .out there is
     replaced (the Linux .out is kept by step 1 in work/backups/renders-linux/NN/);
   - `diff` the Linux .out with the new one > EV/renders/<stem>.diff.
   Do not delete any .sh, do not touch .noship, page links or any other file: the writer does that.
   A script marked UNKNOWN, and mutations.py: do not port them. List them for the writer.
   A script marked NEEDS-PORT (12 Dec): try maintainer/tools/winport/README.md's "The standard edit", exactly
   as written there, on the C++ program in SCR/sh2py/lessons/NN/renders (never the bundle's copy). Then
   `cl /nologo /std:c++20 /EHsc /W3 /Zs /I "$VULKAN_SDK/Include" /I SCR/course/frg/include <program>` in that renders
   folder (the engine headers a program includes; 18 Dec: 133-140 failed C1083 without it), run through a small Python
   script you write whose cwd is that folder (such as SCR/clzs.py) or through heavy.py: the guard hook refuses a bare `cl` here, and
   `python maintainer/tools/style4/readycheck.py <that renders folder> <script>.sh` (never sh2py.py again: a
   second run copies the bundle's lesson over SCR/sh2py and loses your edit). Only if cl prints no error and readycheck
   says READY for it: copy the edited program and childprobe.hpp into the bundle's renders/
   (the Linux original is kept by step 1) and run the script as above. Otherwise put the program back as it was and
   list it for the writer with cl's or sh2py's first line. A program README.md's "Programs that need a hand edit"
   names is the writer's: list it, do not try.
   A window run (`--window`) opens a window on the desktop: that is expected.
4. **WIN5 step 4's sim run** for the lesson's kind, into SCR/sim.win (engine: resim_one.py writes the bundle's sim
   itself; then cmpsim against SCR/sim.linux). Then `python maintainer/tools/cmpsim.py work/scratch/style4w-NN/sim.linux <the new sim>`
   > EV/cmpsim.out. Do not copy SCR/sim.win into the bundle: the writer does that once it has read cmpsim.
5. **WIN5 step 7's run**: `python reference/verify_fixits.py course NNa` (through heavy.py) > EV/fixit.out. It
   rewrites fixits/NNa/broken.txt and fixed.txt from this machine: expected. Then `diff` them with the kept Linux copies
   in work/backups/fixits-linux/NNa/ > EV/fixit.diff.
6. **EV/INDEX.md**: one row per command: `| # | command (short) | exit | output file | lines differing / note |`.
   Then: the scripts you did not run (NEEDS-PORT, UNKNOWN, mutations.py) with sh2py's reason; anything that failed to
   start or ran over 20 minutes (stop it, write TIMEOUT); any file you found that this list does not cover. Facts only:
   "differs in 6 lines", never "differs because ...".

## Rules

- A command that fails: record it and go on; do not repair a tool or a script. A script that fails in step 3's first
  run is not copied into the bundle.
- If a step's command is not what the writer's brief says for this lesson's kind, stop that step and say so in INDEX.md.
- Leave nothing in the live course (course) and give it to no script as its course or cwd.
- Hand back: the counts (run, failed, not run) and the path of INDEX.md.
