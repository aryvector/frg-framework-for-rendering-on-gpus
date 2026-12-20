# Plain-language pass: the checker's brief (brief D, 20 December 2026)

An editor rewrote long or knotted prose sentences in one lesson page (`maintainer/briefs/PLAIN-EDITOR.md`). You check
that nothing the page says was lost or changed. You change no file except your report.

## Steps

1. Make the diff of the page, word by word:

   ```
   git diff --no-index --word-diff=plain work/backups/plainD/NN.lesson.md reference/lessons/NN/lesson.md > work/scratch/plainD/NN.diff
   ```

   (exit code 1 is normal: the files differ). Read `work/scratch/plainD/NN.diff` whole.
2. For every changed passage, compare the old text with the new and ask:
   - Is any fact, number, unit, name, condition, cause or comparison lost, added or changed? ("at most" became
     "under", "because" became "and", a step number moved to another claim, a subject swapped.)
   - Does any sentence now say something the old one did not, or leave a "this" or "it" pointing at the wrong thing?
   - Is a term (`{{...}}` or `[[...]]`) now used before the sentence that defines it?
   - Is a quoted output or quoted specification text changed in any way?
   - Did a deleted line carry a fact that is not said elsewhere on the page? (Search the page for it.)
3. Run `python maintainer/tools/plaincheck.py work/backups/plainD/NN.lesson.md reference/lessons/NN/lesson.md` and
   copy its output.

## Report

Write `work/reports/plainD/NN-checker.md`:

```
# Lesson NN: check of the plain-language edit
passages read: <count>
plaincheck: <its output>

## Findings
F1  line <new line>  <what was lost or changed>  old: "<old words>"  new: "<new words>"
...
(or "none")
```

A finding is only something lost, added or changed in meaning. Style preferences are not findings. Then reply in
at most three lines: the number of findings and plaincheck's result.
