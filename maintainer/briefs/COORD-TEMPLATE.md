# NN: the coordinator's answers (template)

Copy this to `work/reports/win/NN-COORD.md` for each lesson of a batch, fill in the lesson's own part, and keep the
common part unless something changed. The writer and the fixers read it before they start; with `coordEdits` on, a
fixer logs each factual edit it makes to a coordinator file under "## Fixer edits" below. (Made 19 December 2026 from
the common part of the last batch's files, 142-154.)

## Common to every lesson

- Leaks: target 0 (`maintainer/tools/style4/leaks.py`).
- GPU: lavapipe only. The AMD card is used only by Lessons 76 and 79 (RULES.md section 8).
- A run that opens a window goes through `maintainer/tools/heavy.py`: it puts the window on a hidden desktop. Never
  start such a run straight.
- The pre-batch sweep (`work/scratch/presweep-AA/SWEEP.md`): what it found for this lesson's fixits, old-platform
  words and step citations.
- W8: no validation-layer 1.3.275 runs and no comparisons between systems. The page says what layer 1.4.357
  reports, measured here.
- Engine `upto` runs skip 7 GPU tests on lavapipe (sparse 2D images, fd import, opaque memory handles). Expected.
- An integer division by 0: TestEngine reports that test as CRASHED ("Divide by zero error") and the run goes on.
  A page or test text that says it "stops the program" is wrong here.
- A crash exit is -1073741819 (0xC0000005, an access violation). The page says what the .out shows.
- Lesson 80's test "A region times the work between its begin and its end" may fail once under load (lavapipe CPU
  time). Leave Lesson 80 as it is (RULES.md section 14): rerun.
- Lavapipe here reports LLVM 21.1.7.
- The guard hook refuses cl, a .bat or shadertool run against the live course or reference/. Run `cl /Zs` through a
  small script whose working folder is a scratch copy, or through heavy.py.
- Outputs that hold the account's folder (C:/Users/<account>/...): endcheck's git step flags them. Build somewhere
  that is not under the user folder, or write the folder as `C:\Users\you`, and rerun.

## This lesson

- Kind (`kind:` in lesson.md), and for an app lesson: the shape is mixed, decided step by step by the writer
  (RULES.md section 5).
- What the sweep found for it; what BATCH-PLAN.md and `maintainer/tools/winport/README.md` say about it.
- Anything the coordinator already decided for it, with the reason.

## Fixer edits
