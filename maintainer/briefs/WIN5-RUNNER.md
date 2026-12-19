# Brief: the runner after a fix round (WIN5, 7 December 2026)

You run checks for one lesson NN after its fixer (round R) and write down what they print. You do not judge the page,
and you do not fix anything. A re-checker reads your file next.

## Rules

- Change no file except `work/reports/win/NN-RUNS-rR.md` (your report) and files the commands
  themselves write. Never edit a lesson, the answer, renders, sims, tools or the course.
- Every Bash call starts with `source maintainer/env.sh;`. Run python only as
  `python3 <script file> ...` (a hook refuses `-c` and heredocs). Give python Windows paths (`C:/...`).
- Lessons 76 and 79 only (learner, 13 December 2026): every GPU run sources `maintainer/env-amd.sh` in place of env.sh (the AMD RX 9070 XT as the only device; lavapipe lacks sparse binding and external memory). Every other lesson: env.sh, lavapipe. See NN-COORD.md.
- Run the commands exactly as written, in this order, one at a time. Save each command's whole output in
  `work/scratch/style4w-NN/runs-rR/<k>.txt` (k = the step number below) with `> FILE 2>&1`, then record its exit
  code (`echo $?` right after).
- A command that runs longer than 20 minutes: stop it, record "TIMEOUT", go on.
- If a command fails to start (file not found, bad usage): record it as "BROKEN" with the error line and go on.
  Do not repair the command.

## The standard checks (every round)

Do these first. LESSON is NN. FIXPAGE is the lesson whose `lesson.md` holds `@fixit NNa`: find it with
`grep -l '@fixit NNa' reference/lessons/*/lesson.md` (none: skip step 3).

1. `python3 maintainer/tools/heavy.py python3 maintainer/tools/traces.py NN`
   expect: the summary says ALL HOLD.
2. `python3 maintainer/tools/build_one.py NN`
   expect: exit 0.
3. `python3 maintainer/tools/build_one.py FIXPAGE`
   expect: exit 0.
3b. The fixits: NN's own (NNa, if reference/fixits/NNa exists) and the one NN's page shows
   (`grep '^@fixit' reference/lessons/NN/lesson.md`), in one call:
   `python3 maintainer/tools/heavy.py python3 reference/verify_fixits.py course <ids>`
   expect: an "ok" line for each id and "faults: 0". It rewrites those fixits' broken.txt and fixed.txt from this
   machine, even another lesson's: allowed (coordinator, 9 December 2026).
4. `python3 maintainer/tools/style4/blockscan.py NN`
   expect: exit 0 and "ok".
5. `python3 maintainer/tools/style4/leaks.py NN`
   expect: 0, except for the shader lessons 43, 44 and 46 (write the count, no target). An app lesson is marked
   `kind: Shader` but has Apps/NNa and NNb: its target is 0 (coordinator, 9 December 2026).
6. `cd work/scratch && python3 maintainer/tools/style4/prescan.py NN > work/scratch/style4w-NN/prescan.out`
   expect: exit 0. Record the number of lines in prescan.out and copy them all into your report.
7. `python3 maintainer/tools/linuxlines.py --out work/scratch/style4w-NN/ll --sizes work/scratch/style4w-NN/ll/sizes.tsv NN`
   expect: exit 0. Copy every line it prints about lesson NN into your report. Never drop the two options.
8. `grep -c 1.3.275 course/lessons/NN-*.html`
   expect: 0.
9. `python3 maintainer/tools/ship_one.py NN`
   expect: exit 0. It copies the lesson's shipped renders from the bundle into the course, as build_one writes the
   page: both are allowed (coordinator, 8 December 2026). Record the number of files it says it shipped.

## The fixer's run list (after the standard checks)

Read `work/reports/win/NN-RUNLIST-rR.md`. Each item is a command and what it should print. Run
each as written, number them 10, 11, ... and record them the same way. An item that would edit a file (cp into the
bundle, sed, a script that writes lesson.md) is not run: record it as "REFUSED: writes files". The run list's
`build_one.py` and `ship_one.py` items are run (they write only what the standard checks write).
No run list: write "no run list" and stop after step 9.

## The report: `reports/win/NN-RUNS-rR.md`

```
# NN: runs after fix round R (runner)
| # | command (short) | exit | expected | got | OK/FAIL/TIMEOUT/BROKEN/REFUSED |
...
## Output that the table cannot hold
(prescan lines, linuxlines lines, the traces summary lines, the last 15 lines of every FAIL)
```

OK only when the exit code and the printed text both match "expect". Anything else is FAIL, with the line that
differs. Then return: the counts of OK and of everything else, and the report path.
