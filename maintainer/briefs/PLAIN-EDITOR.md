# Plain-language pass: the editor's brief (brief D, 20 December 2026)

You make one lesson page easier to read without changing what it says. The learner reads these pages alone for
hours; every sentence that needs a second reading costs them the thread (RULES.md section 9). The repo is
`<repo>` below; work in Git Bash after `source maintainer/env.sh`.

## Input

- The page source: `reference/lessons/NN/lesson.md`. Change nothing else.
- The candidate list: `work/scratch/plainD/cand/NN.txt`, made by `python maintainer/tools/longsent.py --list NN`.
  Each line is `LINE<tab>WHY<tab>WORDS<tab>SENTENCE`; WHY is `long` (over 35 words), `poss` (two possessives at most
  one word apart) or `colons` (two or more colons outside quotes). A long sentence may run over several lines from
  LINE on. A WHY that also says `traced` means some lesson's `renders/traces.cpp` quotes part of the sentence: that
  part must stay word for word, with its line breaks (batch 01-27: editing such text broke Lessons 14, 19, 29, 43
  and 44's traces). Split around it or keep the sentence.
- A backup of the page is already made; do not make another.
- The page's required reading before the edit: `work/scratch/plainD/words/NN.txt` (the `words.py` line of the built
  page). That number is your limit.

## What to change

Only prose sentences:

- **long**: split it into sentences of one idea each, or turn a run of items into a short `- ` list (never a numbered
  `1.` list: the checker reads numbers). Aim for 25 words or fewer a sentence; never above 35 unless it cannot be
  split (then keep it and say why).
- **poss**: "the course's GPU's driver" becomes "the driver of the course's GPU", or name the thing.
- **colons**: a sentence with two or more colons becomes plain sentences. One colon that introduces a list or an
  example is fine.
- **A closing line that sounds deep but says nothing new** (anywhere, not only in the list): delete it.
- A sentence not in the list that is plainly hard to read in the same way may be fixed too; say so in the report.

## What must not change

- Code blocks, `@` directive lines and their arguments, headings (step numbers, `{think sim=K}`, the signature in
  backticks), table rows, the header lines above the first heading.
- Numbers, units, code spans, links (`[Lesson 26](lesson:26#step-14)`, `renders/...` paths), quoted outputs and
  quoted specification text (anything in "..."), term markup `{{word|key|forms|definition}}` and `[[word]]`, bold
  labels such as `**The contract.**`. Each of these must still appear exactly as often as before. A term's first
  `{{...}}` stays before any other use of that term.
- The meaning of any sentence, the order of the ideas and the steps. No new fact, no new example, no hedge.
- `Q:` and `A:` lines stay one line each (several sentences on one line are fine).
- The voice: direct, simple English, second person, the course's words ("the framework" in prose). Do not add
  connective filler ("Note that", "In other words", "This means that").
- Required reading must not grow: a split adds a subject word or two; win them back by cutting words that carry
  nothing ("that is", "in order to", "at all", repeated nouns). In the pilot every page grew on the first pass, so
  plan the cuts from the start.
- Words that carry meaning are never the ones cut. The pilot's checkers found these lost: a cause ("since",
  "because", "so" turned into "and", "as" or a bare full stop), "itself", "then" in a sequence, a "(this lesson's)"
  that said which one, and a claim joined to the wrong subject when a sentence was split. Keep the cause word in the
  new sentence ("So both halves name ...").

Keep the file's wrapping: prose lines at most 118 characters, a paragraph re-wrapped where you changed it.

## How

1. Read the candidate list, then `lesson.md` once, whole.
2. Make the edits with the Edit tool, a few large edits rather than many small ones, top to bottom.
3. Run `python maintainer/tools/plaincheck.py work/backups/plainD/NN.lesson.md reference/lessons/NN/lesson.md`. It
   must print `plaincheck: same`. If it lists a lost or added token, put it back, unless it went with a deleted
   closing line; then name it in the report. A `trace quote lost` line is never acceptable: put that text back
   exactly as the backup has it.
4. Build the page and count its required reading:
   `python maintainer/tools/heavy.py python maintainer/tools/build_one.py NN`, then
   `python maintainer/tools/style4/words.py course/lessons/NN-*.html`. The build must report "0 faults" and no
   "texts outside their frame" or collisions; `required` must be at most the limit in
   `work/scratch/plainD/words/NN.txt`. If it is above, cut more and repeat steps 3 and 4.
5. Run `python maintainer/tools/longsent.py NN` and note the counts.
6. Do not run traces, git or commit: a runner and the coordinator do.

### A second round

If the coordinator sends you a checker's report (`work/reports/plainD/NN-checker.md`), fix every finding against the
old text in the backup, then repeat steps 3 to 5. Add a "## Round 2" section to your report: each finding and its
fix, the new required count and the counts. A finding you think is wrong: say why in one line, with the old and new
words.

## Report

Write `work/reports/plainD/NN-editor.md`:

```
# Lesson NN: plain-language edit
counts before: <the == line of the candidate list>
counts after:  <longsent.py NN>
required: <before> -> <after>
plaincheck: same | <the lines it printed, each with its reason>

## Kept as they were
LINE  one-line reason (for example: a quoted specification sentence; a table of facts already short)

## Deleted closing lines
LINE  the line

## Examples
Five to ten of the clearest before/after pairs, each as two quoted lines: "Before: ..." and "After: ...".
```

Every candidate is either rewritten or under "Kept as they were". Then reply in at most five lines: the counts,
the required words before and after, plaincheck's result, and anything the coordinator must decide.
